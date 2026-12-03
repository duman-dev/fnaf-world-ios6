// fw_load.c - parser for (image-stripped) Fusion 2.5 PAMU .ccn files.
// Mirrors the Android runtime loaders (CRunApp.load, CRunFrame.loadFullFrame, COIList.preLoad,
// CObjectCommon.load, CEventProgram.load, CParam.create ...).
#include "fw.h"

char *rd_str(Rd *r) {
    size_t s = r->p;
    while (r->p + 1 < r->n && (r->d[r->p] || r->d[r->p + 1])) r->p += 2;
    size_t nch = (r->p - s) / 2;
    char *out = malloc(nch * 3 + 1); size_t o = 0;
    for (size_t i = 0; i < nch; i++) {
        unsigned c = r->d[s + 2*i] | (r->d[s + 2*i + 1] << 8);
        if (c >= 0xD800 && c < 0xDC00 && i + 1 < nch) {          // surrogate pair
            unsigned c2 = r->d[s + 2*i + 2] | (r->d[s + 2*i + 3] << 8); i++;
            c = 0x10000 + ((c - 0xD800) << 10) + (c2 - 0xDC00);
        }
        if (c < 0x80) out[o++] = (char)c;
        else if (c < 0x800) { out[o++] = 0xC0 | (c >> 6); out[o++] = 0x80 | (c & 63); }
        else if (c < 0x10000) { out[o++] = 0xE0 | (c >> 12); out[o++] = 0x80 | ((c >> 6) & 63); out[o++] = 0x80 | (c & 63); }
        else { out[o++] = 0xF0 | (c >> 18); out[o++] = 0x80 | ((c >> 12) & 63); out[o++] = 0x80 | ((c >> 6) & 63); out[o++] = 0x80 | (c & 63); }
    }
    out[o] = 0;
    r->p += 2;
    return out;
}

typedef struct { int id, flags; size_t start, size; } Chunk;
static int chunk_next(Rd *r, Chunk *c) {            // reads a chunk header; r->p ends at chunk data start
    c->id = rd_u16(r); c->flags = rd_u16(r); c->size = rd_u32(r);
    c->start = r->p;
    return c->id != 0x7f7f;
}

// ---------------------------------------------------------------- movements / animations
static void parse_movements(Rd *r, ObjCommon *oc) {
    size_t debut = r->p;
    int n = rd_s32(r);
    oc->nMoves = n; oc->moves = calloc(n ? n : 1, sizeof(MoveDef));
    for (int i = 0; i < n; i++) {
        MoveDef *m = &oc->moves[i];
        r->p = debut + 4 + (size_t)i * 16;
        uint32_t modname = rd_u32(r); int32_t mvtid = rd_s32(r); uint32_t doff = rd_u32(r); uint32_t dlen = rd_u32(r);
        r->p = debut + doff;
        m->control = rd_s16(r); m->type = rd_s16(r); m->move = rd_s8(r); m->opt = rd_s8(r); rd_skip(r, 2); m->dirStart = rd_s32(r);
        switch (m->type) {
        case 1: m->dx = rd_s16(r); m->fx = rd_s16(r); m->dy = rd_s16(r); m->fy = rd_s16(r); m->flags = rd_s16(r); break;
        case 2: m->speed = rd_s16(r); m->acc = rd_s16(r); m->dec = rd_s16(r); m->rot = rd_s16(r); m->bounce = rd_s16(r); m->angles = rd_s16(r); m->okReverse = rd_s16(r); break;
        case 3: m->speed = rd_s16(r); m->acc = rd_s16(r); m->dec = rd_s16(r); m->bounce = rd_s16(r); m->dir = rd_s32(r); break;
        case 4: m->speed = rd_s16(r); m->bounce = rd_s16(r); m->angles = rd_s16(r); m->security = rd_s16(r); m->decel = rd_s16(r); break;
        case 5: {
            m->nSteps = rd_s16(r); m->minSpeed = rd_s16(r); m->maxSpeed = rd_s16(r); m->loop = rd_s8(r); m->repos = rd_s8(r); m->reverse = rd_s8(r); rd_skip(r, 1);
            m->steps = calloc(m->nSteps ? m->nSteps : 1, sizeof(PathStep));
            for (int k = 0; k < m->nSteps; k++) {
                size_t st = r->p; rd_u8(r); int next = rd_u8(r);
                PathStep *s = &m->steps[k];
                s->speed = rd_s8(r); s->dir = rd_s8(r); s->dx = rd_s16(r); s->dy = rd_s16(r); s->cosinus = rd_s16(r); s->sinus = rd_s16(r); s->length = rd_s16(r); s->pause = rd_s16(r);
                r->p = st + next;
            }
            break; }
        case 9: m->speed = rd_s16(r); m->acc = rd_s16(r); m->dec = rd_s16(r); m->jumpControl = rd_s16(r); m->gravity = rd_s16(r); m->jump = rd_s16(r); break;
        case 14: {
            int len = (int)dlen - 12 - 14;
            rd_skip(r, 14);
            m->extLen = len > 0 ? len : 0; m->extData = malloc(m->extLen + 1); memcpy(m->extData, r->d + r->p, m->extLen);
            r->p = debut + modname; char *nm = rd_str(r); size_t l = strlen(nm); if (l > 4) nm[l - 4] = 0; m->module = nm; m->mvtId = mvtid;
            break; }
        default: break;
        }
    }
}

static AnimHeader *parse_anims(Rd *r) {
    size_t debut = r->p;
    rd_skip(r, 2);
    int mx = rd_s16(r);
    AnimHeader *h = calloc(1, sizeof(AnimHeader));
    h->n = mx; h->anims = calloc(mx ? mx : 1, sizeof(Anim *)); h->exists = calloc(mx ? mx : 1, 1);
    int16_t *offs = malloc(sizeof(int16_t) * (mx ? mx : 1));
    for (int i = 0; i < mx; i++) offs[i] = rd_s16(r);
    for (int i = 0; i < mx; i++) {
        if (offs[i] == 0) continue;
        Anim *an = calloc(1, sizeof(Anim));
        size_t ad = debut + (uint16_t)offs[i];
        r->p = ad;
        int16_t doffs[32];
        for (int k = 0; k < 32; k++) doffs[k] = rd_s16(r);
        for (int k = 0; k < 32; k++) {
            if (doffs[k] == 0) continue;
            r->p = ad + (uint16_t)doffs[k];
            AnimDir *d = calloc(1, sizeof(AnimDir));
            d->minSpeed = rd_s8(r); d->maxSpeed = rd_s8(r); d->repeat = rd_s16(r); d->repeatFrame = rd_s16(r); d->nFrames = rd_s16(r);
            d->frames = malloc(sizeof(int16_t) * (d->nFrames > 0 ? d->nFrames : 1));
            for (int f = 0; f < d->nFrames; f++) d->frames[f] = rd_s16(r);
            an->dirs[k] = d;
        }
        h->anims[i] = an; h->exists[i] = 1;
    }
    free(offs);
    // fill missing animations from table (CAnimHeader.load)
    static const short tableApprox[16][4] = {{3,1,2,0},{2,0,0,0},{1,0,0,0},{0,1,2,0},{0,0,0,0},{0,1,2,0},{0,1,2,0},{1,2,0,0},{0,1,2,0},{1,2,0,0},{0,1,2,0},{0,1,2,0},{0,0,0,0},{0,0,0,0},{0,0,0,0},{0,0,0,0}};
    static const uint8_t twoSpeeds[16] = {0,1,1,0,0,1,0,1,1,1,1,1,1,1,1,1};
    uint8_t *ex = h->exists; Anim **an = h->anims;
    for (int c = 0; c < mx; c++) {
        if (!ex[c]) {
            int found = 0;
            if (c < 12) for (int n3 = 0; n3 < 4; n3++) { short s = tableApprox[c][n3]; if (s < mx && ex[s]) { an[c] = an[s]; found = 1; break; } }
            if (!found) for (int n4 = 0; n4 < mx; n4++) if (ex[n4]) { an[c] = an[n4]; break; }
        } else if (an[c]) {
            Anim *a = an[c];            // Anim.approximate(nAnim)
            for (int d = 0; d < 32; d++) {
                if (!a->dirs[d]) {
                    int d2 = 0, cpt1 = d + 1;
                    while (d2 < 32) { cpt1 &= 31; if (!a->dirs[cpt1]) { d2++; cpt1++; } else { a->trigo[d] = (uint8_t)cpt1; break; } }
                    int d3 = 0, cpt2 = d - 1;
                    while (d3 < 32) { cpt2 &= 31; if (!a->dirs[cpt2]) { d3++; cpt2--; } else { a->antiTrigo[d] = (uint8_t)cpt2; break; } }
                    if (cpt1 == cpt2 || d2 < d3) a->trigo[d] |= 0x40;
                    else if (d3 < d2) a->antiTrigo[d] |= 0x40;
                } else if (c < 16 && twoSpeeds[c] == 0) a->dirs[d]->minSpeed = a->dirs[d]->maxSpeed;
            }
        }
    }
    return h;
}

static ObjCommon *parse_object_common(Rd *r, int type) {
    ObjCommon *oc = calloc(1, sizeof(ObjCommon));
    size_t debut = r->p;
    rd_skip(r, 4);
    int o_mov = rd_s16(r), o_val = rd_s16(r); rd_skip(r, 2);
    int o_cnt = rd_s16(r), o_data = rd_s16(r), o_ext = rd_s16(r);
    oc->oeFlags = rd_s32(r);
    for (int i = 0; i < 8; i++) oc->quals[i] = rd_s16(r);
    int o_anim = rd_s16(r); rd_skip(r, 2); int o_str = rd_s16(r);
    oc->flags2 = rd_s16(r); oc->prefs = rd_s16(r); oc->identifier = rd_s32(r); oc->backColor = rd_color(r);
    rd_s32(r); rd_s32(r);   // fade in/out offsets (unused)
    oc->oeFlags &= ~4096;
    if (o_mov) { r->p = debut + (uint16_t)o_mov; parse_movements(r, oc); }
    if (o_val) {
        r->p = debut + (uint16_t)o_val; oc->hasValues = 1; oc->nValues = rd_s16(r);
        oc->values = malloc(sizeof(int32_t) * (oc->nValues ? oc->nValues : 1));
        for (int i = 0; i < oc->nValues; i++) oc->values[i] = rd_s32(r);
        if (oc->flags2 & 128) oc->valueFlags = rd_s32(r);
    }
    if (o_str) {
        r->p = debut + (uint16_t)o_str; oc->nStrings = rd_s16(r);
        oc->strings = calloc(oc->nStrings ? oc->nStrings : 1, sizeof(char *));
        for (int i = 0; i < oc->nStrings; i++) oc->strings[i] = rd_str(r);
    }
    if (o_anim) { r->p = debut + (uint16_t)o_anim; oc->anims = parse_anims(r); }
    if (o_cnt) { r->p = debut + (uint16_t)o_cnt; rd_skip(r, 2); oc->hasCounter = 1; oc->ctInit = rd_s32(r); oc->ctMini = rd_s32(r); oc->ctMaxi = rd_s32(r); }
    if (o_ext) {
        r->p = debut + (uint16_t)o_ext; int size = rd_s32(r); rd_skip(r, 4);
        oc->hasExt = 1; oc->extVersion = rd_s32(r); oc->extId = rd_s32(r); oc->extPrivate = rd_s32(r);
        oc->extLen = size - 20 > 0 ? size - 20 : 0; oc->extData = malloc(oc->extLen + 1); memcpy(oc->extData, r->d + r->p, oc->extLen);
    }
    if (o_data) {
        r->p = debut + (uint16_t)o_data;
        if (type == 3 || type == 4) {
            size_t d0 = r->p; rd_skip(r, 4); oc->hasText = 1; oc->tcx = rd_s32(r); oc->tcy = rd_s32(r);
            int n = rd_s32(r); oc->nTexts = n; oc->texts = calloc(n ? n : 1, sizeof(DefText));
            uint32_t *offs = malloc(4 * (n ? n : 1));
            for (int i = 0; i < n; i++) offs[i] = rd_u32(r);
            for (int i = 0; i < n; i++) {
                r->p = d0 + offs[i]; DefText *t = &oc->texts[i];
                t->font = rd_s16(r); t->flags = rd_s16(r); t->color = rd_color(r); t->text = rd_str(r);
            }
            free(offs);
        } else if (type >= 5 && type <= 7) {
            rd_skip(r, 4); oc->hasCounters = 1; oc->ccx = rd_s32(r); oc->ccy = rd_s32(r);
            oc->cPlayer = rd_s16(r); oc->cDispType = rd_s16(r); oc->cDispFlags = rd_s16(r); oc->cFont = rd_s16(r);
            int dt = oc->cDispType;
            if (dt == 1 || dt == 4) { oc->nFrames = rd_s16(r); oc->frames = malloc(2 * (oc->nFrames ? oc->nFrames : 1)); for (int i = 0; i < oc->nFrames; i++) oc->frames[i] = rd_s16(r); }
            else if (dt == 2 || dt == 3 || dt == 5) {
                oc->cBorderSize = rd_s16(r); oc->cBorderColor = rd_color(r); oc->cShape = rd_s16(r); oc->cFill = rd_s16(r);
                if (oc->cShape == 1) oc->cLineFlags = rd_s16(r);
                else if (oc->cFill == 1) oc->cColor1 = rd_color(r);
                else if (oc->cFill == 2) { oc->cColor1 = rd_color(r); oc->cColor2 = rd_color(r); oc->cGradFlags = rd_s32(r); }
            }
        }
    }
    return oc;
}

// ---------------------------------------------------------------- events
static void parse_param(Rd *r, Param *p) {
    size_t debut = r->p;
    int size = rd_s16(r); int code = rd_s16(r);
    p->code = (int16_t)code;
    p->raw = r->d + r->p; p->rawlen = size - 4;
    switch (code) {
    case 1: p->v[0] = rd_s16(r); p->v[1] = rd_s16(r); p->v[2] = rd_s16(r); break;                 // OBJECT oiList, oi, type
    case 2: p->v[0] = rd_s32(r); p->v[1] = rd_s32(r); break;                                       // TIME timer, loops
    case 3: case 4: case 10: case 11: case 12: case 17: case 26: case 31: case 32: case 37: case 43:
    case 49: case 50: case 57: case 58: case 60: case 61: case 67: p->v[0] = rd_s16(r); break;     // SHORT
    case 5: case 25: case 29: case 34: case 48: case 56: p->v[0] = rd_s32(r); break;              // INT
    case 6: case 7: case 35: case 36: p->v[0] = rd_s16(r); p->v[1] = rd_s16(r); break;            // SAMPLE handle, flags
    case 9: case 21: case 16: case 18:                                                             // CREATE / POSITION / SHOOT
        for (int i = 0; i < 6; i++) p->v[i] = rd_s16(r);   // parent oinum, flags, x, y, slope, angle
        p->v[6] = rd_s32(r);                                // dir
        p->v[7] = rd_s16(r); p->v[8] = rd_s16(r); p->v[9] = rd_s16(r);   // typeParent, oiList, layer
        if (code != 16) { p->v[10] = rd_s16(r); p->v[11] = rd_s16(r); }   // hfii, oi
        if (code == 18) { rd_skip(r, 4); p->v[12] = rd_s16(r); }          // speed
        break;
    case 13: p->v[0] = rd_s32(r); p->v[1] = rd_s32(r); p->counter = p->v[0]; break;                // EVERY delay, counter
    case 14: case 44: p->v[0] = rd_s16(r); break;                                                  // KEY (windows vk)
    case 15: case 22: case 23: case 27: case 28: case 45: case 46: case 52: case 53: case 54: case 59: case 62: {   // EXPRESSION
        p->cmp = (int16_t)rd_s16(r);
        size_t s = r->p; int count = 0;
        for (;;) { count++; int32_t c = rd_s32(r); if (c == 0) break; int sz = rd_s16(r); if (sz > 6) rd_skip(r, sz - 6); }
        r->p = s; p->toks = calloc(count, sizeof(Tok)); p->ntoks = count;
        for (int i = 0; i < count; i++) {
            size_t ts = r->p; int32_t c = rd_s32(r); p->toks[i].code = c;
            if (c == 0) { p->toks[i].size = 0; p->toks[i].data = r->d + r->p; break; }
            int sz = rd_s16(r); p->toks[i].size = sz > 6 ? sz - 6 : 0; p->toks[i].data = r->d + r->p;
            r->p = ts + (sz > 6 ? sz : 6);
        }
        break; }
    case 19: case 72: for (int i = 0; i < 4; i++) p->v[i] = rd_s16(r); break;                      // ZONE
    case 24: p->v[0] = rd_color(r); break;                                                         // COLOUR
    case 38: p->v[0] = rd_s16(r); p->v[1] = rd_s16(r); break;                                      // GROUP flags, id
    case 39: rd_skip(r, 4); p->v[0] = rd_s16(r); break;                                            // GROUPOINTER id
    case 40: case 41: case 63: case 64: p->str = rd_str(r); break;                                  // STRING
    case 42: p->v[0] = rd_s32(r); p->v[1] = rd_s32(r); p->v[2] = rd_s16(r); break;                 // CMPTIME
    case 47: case 51: p->v[0] = rd_s16(r); p->v[1] = rd_s16(r); break;                              // 2SHORTS
    case 55: { int sz = rd_s16(r); rd_skip(r, 4); p->v[0] = sz > 6 ? sz - 6 : 0; break; }           // EXTENSION (raw kept)
    case 68: {                                                                                      // MULTIPLEVAR
        p->v[0] = rd_s32(r); p->v[1] = rd_s32(r); p->v[2] = rd_s32(r);
        int mask = 1, nv = 0; while (nv < 4 && (p->v[0] & mask)) { mask <<= 4; nv++; }
        p->nmv = nv; p->mv = calloc(nv ? nv : 1, sizeof(struct MultiVar));
        int mg = 2, md = 4;
        for (int i = 0; i < nv; i++) {
            struct MultiVar *m = &p->mv[i]; m->index = rd_s32(r); m->op = rd_s32(r); m->global = (p->v[0] & mg) != 0; m->isDouble = (p->v[0] & md) != 0;
            if (m->isDouble) { int64_t lo = rd_u32(r), hi = rd_u32(r); int64_t t = (int64_t)(((uint64_t)hi << 32) | (uint64_t)lo); m->dval = ((double)t / 65536.0) / 65536.0; }
            else { m->ival = rd_s32(r); rd_skip(r, 4); }
            mg <<= 4; md <<= 4;
        }
        break; }
    case 69: {                                                                                      // CHILDEVENT
        int n = rd_s32(r); p->nois = n; p->ois = malloc(sizeof(int16_t) * (n * 2 + 1));
        for (int i = 0; i < n * 2; i++) p->ois[i] = rd_s16(r);
        break; }
    case 70: p->v[0] = rd_s32(r); break;                                                            // extra-action sub id
    default: break;
    }
    r->p = debut + size;
}

static void parse_event(Rd *r, Event *e, int isCond) {
    size_t debut = r->p;
    int size = rd_s16(r);                                   // positive for conds/acts
    e->isCond = (int8_t)isCond;
    e->code = rd_s32(r); e->oi = rd_s16(r); e->oiList = rd_s16(r);
    e->flags = rd_s8(r); e->flags2 = rd_s8(r); e->nparams = rd_s8(r); e->defType = rd_s8(r);
    if (isCond) e->identifier = rd_s16(r);
    int n = e->nparams;
    e->params = calloc(n > 0 ? n : 1, sizeof(Param));
    for (int i = 0; i < n; i++) parse_param(r, &e->params[i]);
    r->p = debut + size;
}

static void parse_events(Rd *r, size_t start, size_t size, EventProg *ep) {
    r->p = start; size_t end = start + size;
    int cap = 0;
    while (r->p < end) {
        char code[5]; memcpy(code, r->d + r->p, 4); code[4] = 0; r->p += 4;
        if (!memcmp(code, "ER>>", 4)) {
            ep->maxObjects = rd_s16(r); ep->maxOi = rd_s16(r); ep->nPlayers = rd_s16(r);
            for (int i = 0; i < 17; i++) rd_s16(r);
            ep->nQualifiers = rd_s16(r);
            ep->qualifiers = calloc(ep->nQualifiers ? ep->nQualifiers : 1, sizeof(Qualifier));
            for (int i = 0; i < ep->nQualifiers; i++) { ep->qualifiers[i].oi = rd_s16(r); ep->qualifiers[i].type = rd_s16(r); }
        } else if (!memcmp(code, "ERes", 4)) {
            rd_s32(r); int n = rd_s32(r); cap = n; ep->groups = calloc(n ? n : 1, sizeof(Group)); ep->nGroups = 0;
        } else if (!memcmp(code, "ERev", 4)) {
            rd_s32(r); int number = rd_s32(r);
            for (int i = 0; i < number && ep->nGroups < cap; i++) {
                Group *g = &ep->groups[ep->nGroups++];
                size_t debut = r->p; int sz = rd_s16(r);
                g->nCond = rd_u8(r); g->nAct = rd_u8(r); g->flags = (uint16_t)rd_s16(r); g->line = rd_s16(r);
                g->inhibit = rd_s32(r); g->inhibitCpt = rd_s32(r);
                g->ev = calloc(g->nCond + g->nAct ? g->nCond + g->nAct : 1, sizeof(Event));
                for (int k = 0; k < g->nCond; k++) parse_event(r, &g->ev[k], 1);
                for (int k = 0; k < g->nAct; k++) parse_event(r, &g->ev[g->nCond + k], 0);
                r->p = debut - sz;                          // size is stored negative
                // NB: debut - sz with sz<0 advances; parse as size_t arithmetic
                if (sz < 0) r->p = debut + (size_t)(-sz);
            }
        } else if (!memcmp(code, "ERop", 4)) {
            ep->options = rd_s32(r);
        } else if (!memcmp(code, "<<ER", 4)) {
            break;
        } else {
            fprintf(stderr, "bad event marker at %zu\n", r->p - 4); break;
        }
    }
}

// ---------------------------------------------------------------- frame
static void parse_frame(Rd *r, size_t start, size_t size, Frame *f) {
    r->p = start;
    Chunk c;
    while (chunk_next(r, &c)) {
        size_t next = c.start + c.size;
        switch (c.id) {
        case 0x3334: f->width = rd_s32(r); f->height = rd_s32(r); f->background = rd_color(r); f->flags = rd_s32(r); break;
        case 0x3335: f->name = rd_str(r); break;
        case 0x3338: {
            int n = rd_s32(r); f->nLOs = n; f->los = calloc(n ? n : 1, sizeof(LevObj));
            for (int i = 0; i < n; i++) {
                LevObj *l = &f->los[i];
                l->handle = rd_s16(r); l->oi = rd_s16(r); l->x = rd_s32(r); l->y = rd_s32(r);
                l->parentType = rd_s16(r); l->value = rd_s16(r); l->layer = rd_s16(r); rd_skip(r, 2);
            }
            break; }
        case 0x333d: parse_events(r, c.start, c.size, &f->ev); break;
        case 0x3341: {
            int n = rd_s32(r); f->nLayers = n; f->layers = calloc(n ? n : 1, sizeof(Layer));
            for (int i = 0; i < n; i++) {
                Layer *l = &f->layers[i];
                l->options = rd_s32(r); l->xCoef = rd_s32(r) / 65536.0f; l->yCoef = rd_s32(r) / 65536.0f;
                l->nBkd = rd_s32(r); l->firstLO = rd_s32(r); l->name = rd_str(r);
            }
            break; }
        case 0x3342: f->vx0 = rd_s32(r); f->vy0 = rd_s32(r); f->vx1 = rd_s32(r); f->vy1 = rd_s32(r); break;
        case 0x3344: f->randomSeed = rd_s16(r); break;
        case 0x3347: f->mvtTimerBase = rd_s32(r); break;
        case 0x334a: f->joystick = rd_s16(r); f->iphoneOptions = rd_s16(r); break;
        default: break;
        }
        r->p = next;
    }
}

// ---------------------------------------------------------------- app
static OIDef *parse_oi_props(Rd *r, OIDef *o, size_t off) {
    r->p = off;
    int t = o->type;
    if (t == 0) {
        rd_skip(r, 4); o->obstacle = rd_s16(r); o->colMode = rd_s16(r); o->cx = rd_s32(r); o->cy = rd_s32(r);
        o->borderSize = rd_s16(r); o->borderColor = rd_color(r); o->shape = rd_s16(r); o->fill = rd_s16(r);
        if (o->shape == 1) o->lineFlags = rd_s16(r);
        else if (o->fill == 1) o->color1 = rd_color(r);
        else if (o->fill == 2) { o->color1 = rd_color(r); o->color2 = rd_color(r); o->gradFlags = rd_s32(r); }
        else if (o->fill == 3) o->image = rd_s16(r);
    } else if (t == 1) {
        rd_skip(r, 4); o->obstacle = rd_s16(r); o->colMode = rd_s16(r); o->cx = rd_s32(r); o->cy = rd_s32(r); o->image = rd_s16(r);
    } else o->oc = parse_object_common(r, t);
    return o;
}

Game *fw_load(const uint8_t *data, size_t n) {
    if (n < 16 || memcmp(data, "PAMU", 4)) return NULL;
    Game *g = calloc(1, sizeof(Game));
    Rd rr = { data, 16, n }, *r = &rr;
    typedef struct { size_t start, size; } Span;
    Span frameSpans[256]; int nf = 0;
    Span oiSpan = {0, 0};
    Chunk c;
    while (chunk_next(r, &c)) {
        size_t next = c.start + c.size;
        switch (c.id) {
        case 0x2223:
            rd_skip(r, 4); g->gaFlags = rd_s16(r); g->gaNewFlags = rd_s16(r); g->gaMode = rd_s16(r); g->gaOtherFlags = rd_s16(r);
            g->width = rd_s16(r); g->height = rd_s16(r); g->scoreInit = rd_s32(r); g->livesInit = rd_s32(r);
            rd_skip(r, 8 + 64 + 4); g->nFrames = rd_s32(r); g->frameRate = rd_s32(r);
            break;
        case 0x2224: g->name = rd_str(r); break;
        case 0x2229: case 0x223f: oiSpan.start = c.start; oiSpan.size = c.size; break;
        case 0x222b: g->nFrameHandles = (int)(c.size / 2); g->frameHandleToIndex = malloc(2 * (g->nFrameHandles ? g->nFrameHandles : 1)); for (int i = 0; i < g->nFrameHandles; i++) g->frameHandleToIndex[i] = rd_s16(r); break;
        case 0x2232: {
            g->nGlobalValues = rd_s16(r); g->globalValues = calloc(g->nGlobalValues ? g->nGlobalValues : 1, 4);
            for (int i = 0; i < g->nGlobalValues; i++) g->globalValues[i] = rd_s32(r);
            g->globalTypes = calloc(g->nGlobalValues ? g->nGlobalValues : 1, 1);
            for (int i = 0; i < g->nGlobalValues; i++) g->globalTypes[i] = rd_u8(r);
            break; }
        case 0x2233: {
            g->nGlobalStrings = (int16_t)rd_s32(r); g->globalStrings = calloc(g->nGlobalStrings ? g->nGlobalStrings : 1, sizeof(char *));
            for (int i = 0; i < g->nGlobalStrings; i++) g->globalStrings[i] = rd_str(r);
            break; }
        case 0x2234: {
            int cnt = rd_s16(r); rd_s16(r);
            g->nExt = cnt; g->ext = calloc(cnt ? cnt : 1, sizeof(ExtDef));
            for (int i = 0; i < cnt; i++) {
                size_t debut = r->p; int sz = abs(rd_s16(r)); rd_s16(r); rd_skip(r, 12);
                g->ext[i].name = rd_str(r); r->p = debut + sz;
            }
            break; }
        case 0x3333: if (nf < 256) { frameSpans[nf].start = c.start; frameSpans[nf].size = c.size; nf++; } break;
        case 0x6667: {                                                          // font bank
            int number = rd_s32(r); g->fonts = calloc(number ? number : 1, sizeof(FontDef)); int mx = 0;
            size_t pos = r->p;
            for (int i = 0; i < number; i++) {
                size_t rec = pos + (size_t)i * 108;
                r->p = rec; FontDef *f = &g->fonts[i];
                f->handle = (int16_t)rd_s32(r); rd_skip(r, 12);
                size_t debut = r->p;
                int h = rd_s32(r); f->height = h < 0 ? -h : h; f->width = rd_s32(r); rd_s32(r); rd_s32(r); f->weight = rd_s32(r);
                f->italic = rd_u8(r); f->underline = rd_u8(r); f->strike = rd_u8(r); rd_skip(r, 5);
                f->face = rd_str(r); (void)debut;
                if (f->handle + 1 > mx) mx = f->handle + 1;
            }
            g->nFonts = number; break; }
        case 0x6668: {
            g->nSoundHandles = rd_s16(r); int cnt = rd_s16(r);
            g->nSounds = g->nSoundHandles; g->sounds = calloc(g->nSoundHandles ? g->nSoundHandles : 1, sizeof(SoundDef));
            for (int i = 0; i < cnt; i++) {
                int h = rd_s16(r); SoundDef *s = &g->sounds[h];
                s->handle = (int16_t)h; s->flags = rd_s16(r); s->length = rd_s32(r); s->freq = rd_s32(r);
                if (s->flags & 256) {
                    int l = rd_s16(r); char *tmp = malloc(l * 3 + 4); size_t o = 0;
                    for (int k = 0; k < l; k++) { unsigned ch = rd_u16(r); if (!ch) { rd_skip(r, 2 * (l - k - 1)); break; } tmp[o++] = ch < 128 ? (char)ch : '?'; }
                    tmp[o] = 0; s->name = tmp;
                }
            }
            break; }
        default: break;
        }
        r->p = next;
    }
    // object infos
    if (oiSpan.size) {
        r->p = oiSpan.start;
        int cnt = (int16_t)rd_s32(r);
        g->nOI = cnt; g->ois = calloc(cnt ? cnt : 1, sizeof(OIDef));
        size_t *props = calloc(cnt ? cnt : 1, sizeof(size_t));
        for (int i = 0; i < cnt; i++) {
            OIDef *o = &g->ois[i]; Chunk k;
            while (chunk_next(r, &k)) {
                size_t nx = k.start + k.size;
                switch (k.id) {
                case 0x4444: o->handle = rd_s16(r); o->type = rd_s16(r); o->flags = rd_s16(r); rd_skip(r, 2); o->ink = rd_s32(r); o->inkParam = rd_s32(r); break;
                case 0x4445: o->name = rd_str(r); break;
                case 0x4446: props[i] = k.start; break;
                default: break;
                }
                r->p = nx;
            }
        }
        int mh = 0; for (int i = 0; i < cnt; i++) if (g->ois[i].handle + 1 > mh) mh = g->ois[i].handle + 1;
        g->oiMaxHandle = mh; g->oiByHandle = malloc(2 * (mh ? mh : 1));
        for (int i = 0; i < mh; i++) g->oiByHandle[i] = -1;
        for (int i = 0; i < cnt; i++) g->oiByHandle[g->ois[i].handle] = (int16_t)i;
        for (int i = 0; i < cnt; i++) if (props[i]) parse_oi_props(r, &g->ois[i], props[i]);
        free(props);
    }
    // frames
    g->nFramesLoaded = nf; g->frames = calloc(nf ? nf : 1, sizeof(Frame));
    for (int i = 0; i < nf; i++) {
        parse_frame(r, frameSpans[i].start, frameSpans[i].size, &g->frames[i]);
        Frame *f = &g->frames[i];
        for (int k = 0; k < f->nLOs; k++) { int idx = g->oiByHandle[f->los[k].oi]; f->los[k].type = idx >= 0 ? g->ois[idx].type : 0; }
        // child-event ranges: a HASCHILDREN group's children run until the matching CND_NEVER/ACT_SKIP marker group
        EventProg *ep = &f->ev;
        for (int gi = 0; gi < ep->nGroups; gi++) {
            Group *gr = &ep->groups[gi];
            gr->childEnd = gi + 1;
            if (!(gr->flags & EVG_HASCHILDREN)) continue;
            int depth = 1;
            for (int j = gi + 1; j < ep->nGroups; j++) {
                Group *q = &ep->groups[j];
                if (!(q->flags & EVG_HASPARENT)) { gr->childEnd = j; break; }
                if (q->nCond >= 1 && (q->ev[0].code == -65537 || q->ev[0].code == -2686977) && q->nCond == 1) {
                    if (--depth == 0) { gr->childEnd = j + 1; break; }          // terminator marker (CND_NEVER + ACT_SKIP)
                } else if (q->flags & EVG_HASCHILDREN) depth++;
                gr->childEnd = j + 1;
            }
        }
    }
    return g;
}

void fw_dump_summary(Game *g) {
    printf("game '%s' %dx%d fps=%d frames=%d OIs=%d ext=%d globals=%d strings=%d sounds=%d\n", g->name, g->width, g->height,
           g->frameRate, g->nFramesLoaded, g->nOI, g->nExt, g->nGlobalValues, g->nGlobalStrings, g->nSoundHandles);
    for (int i = 0; i < g->nFramesLoaded; i++) {
        Frame *f = &g->frames[i];
        printf(" frame %2d '%s' %dx%d LOs=%d layers=%d groups=%d\n", i + 1, f->name ? f->name : "", f->width, f->height, f->nLOs, f->nLayers, f->ev.nGroups);
    }
}
