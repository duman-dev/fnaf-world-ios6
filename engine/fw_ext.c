// fw_ext.c - extension objects: INI storage (kcini), MultipleTouch, Layer and inert platform objects.
#include "fw_ev.h"

#define P(e, i) (&(e)->params[i])

// ---------------------------------------------------------------- INI store
typedef struct { char *group, *item, *value; } IniEntry;
typedef struct { char *name; IniEntry *e; int n, cap; int dirty; } IniFile;
static IniFile iniFiles[8]; static int nIni;

typedef struct { IniFile *file; char *curGroup, *curItem; int fileIdx; } IniObj;

static char *dupstr(const char *s) { return strdup(s ? s : ""); }
static IniFile *ini_open(Run *r, const char *name) {
    for (int i = 0; i < nIni; i++) if (!strcmp(iniFiles[i].name, name)) return &iniFiles[i];
    if (nIni >= 8) return &iniFiles[0];
    IniFile *f = &iniFiles[nIni++]; memset(f, 0, sizeof *f); f->name = dupstr(name);
    uint8_t *data = NULL; size_t n = 0;
    if (r->host->read_file && r->host->read_file(name, &data, &n) == 0 && data) {
        char *txt = malloc(n + 1); memcpy(txt, data, n); txt[n] = 0; free(data);
        char group[256] = "";
        for (char *line = strtok(txt, "\r\n"); line; line = strtok(NULL, "\r\n")) {
            if (line[0] == '[') { char *c = strchr(line, ']'); if (c) { *c = 0; strncpy(group, line + 1, 255); } continue; }
            char *eq = strchr(line, '='); if (!eq) continue; *eq = 0;
            if (f->n >= f->cap) { f->cap = f->cap ? f->cap * 2 : 32; f->e = realloc(f->e, f->cap * sizeof(IniEntry)); }
            f->e[f->n++] = (IniEntry){ dupstr(group), dupstr(line), dupstr(eq + 1) };
        }
        free(txt);
    }
    return f;
}
static IniEntry *ini_find(IniFile *f, const char *g, const char *i) {
    for (int k = 0; k < f->n; k++) if (!strcasecmp(f->e[k].group, g) && !strcasecmp(f->e[k].item, i)) return &f->e[k];
    return NULL;
}
static void ini_set(IniFile *f, const char *g, const char *i, const char *v) {
    if (FWENV("FWINI")) fprintf(stderr, "INI set [%s] %s = %s\n", g, i, v);
    IniEntry *e = ini_find(f, g, i);
    if (e) { if (strcmp(e->value, v)) { free(e->value); e->value = dupstr(v); f->dirty = 1; } return; }
    if (f->n >= f->cap) { f->cap = f->cap ? f->cap * 2 : 32; f->e = realloc(f->e, f->cap * sizeof(IniEntry)); }
    f->e[f->n++] = (IniEntry){ dupstr(g), dupstr(i), dupstr(v) }; f->dirty = 1;
}
// Repair tools for a save slot damaged by older builds (debug menu): party back to characters 1..8, or wipe the slot completely.
void ext_reset_party(Run *r) {
    char g[16]; snprintf(g, sizeof g, "fnafw%d", v_int(&r->gvals[0]));
    for (int k = 0; k < nIni; k++) { if (!ini_find(&iniFiles[k], g, "s1")) continue;
        for (int n = 1; n <= 8; n++) { char it[8], v[8]; snprintf(it, sizeof it, "s%d", n); snprintf(v, sizeof v, "%d", n); ini_set(&iniFiles[k], g, it, v); } }
}
void ext_wipe_slot(Run *r) {
    int slot = v_int(&r->gvals[0]); char g[16]; snprintf(g, sizeof g, "fnafw%d", slot);
    for (int k = 0; k < nIni; k++) { IniFile *f = &iniFiles[k];
        for (int j = 0; j < f->n; ) { int kill = !strcasecmp(f->e[j].group, g);
            if (!kill && !strcasecmp(f->e[j].group, "info")) { size_t L = strlen(f->e[j].item); char suf[4]; snprintf(suf, sizeof suf, "%d", slot); if (L > 1 && f->e[j].item[L - 1] == suf[0]) kill = 1; }
            if (kill) { memmove(&f->e[j], &f->e[j + 1], (f->n - j - 1) * sizeof(IniEntry)); f->n--; f->dirty = 1; } else j++; } }
}
// Removes the slot-screen trophy flags ([info] beatgameN) from every INI file; used by the debug menu (cheat runs of older builds wrote some of them back).
void ext_reset_trophies(void) {
    for (int k = 0; k < nIni; k++) { IniFile *f = &iniFiles[k];
        for (int j = 0; j < f->n; ) { if (!strcasecmp(f->e[j].group, "info") && !strncasecmp(f->e[j].item, "beatgame", 8)) { memmove(&f->e[j], &f->e[j + 1], (f->n - j - 1) * sizeof(IniEntry)); f->n--; f->dirty = 1; } else j++; } }
}
// Cheats - all OFF by default; switched on/off from the debug menu and remembered in the Documents file "fw6cheats" (3 flag characters).
int g_cheatChars, g_cheatTokens, g_cheatTrophies; extern int g_joyMode; Host *g_cheatHost; static int cheatsLoaded;
void cheats_save(void) {
    if (!g_cheatHost || !g_cheatHost->write_file) return;
    char b[5] = { (char)('0' + g_cheatChars), (char)('0' + g_cheatTokens), (char)('0' + g_cheatTrophies), (char)('0' + g_joyMode), 0 };
    g_cheatHost->write_file("fw6cheats", (const uint8_t *)b, 4);
}
static void cheats_load(void) {
    cheatsLoaded = 1; uint8_t *d = NULL; size_t n = 0;
    if (g_cheatHost && g_cheatHost->read_file && g_cheatHost->read_file("fw6cheats", &d, &n) == 0 && n >= 3) { g_cheatChars = d[0] == '1'; g_cheatTokens = d[1] == '1'; g_cheatTrophies = d[2] == '1'; if (n >= 4 && d[3] >= '0' && d[3] <= '3') g_joyMode = d[3] - '0'; }
    free(d);
}
void cheats_init(void) { if (!cheatsLoaded) cheats_load(); }
static int cheat_item(const char *g, const char *i, char *out) {
    if (!cheatsLoaded) cheats_load();
    if (!g_cheatChars && !g_cheatTokens && !g_cheatTrophies) return 0;
    if (g_cheatTrophies && !strcmp(g, "info") && !strncmp(i, "beatgame", 8)) { strcpy(out, "1"); return 1; }   // slot screen trophies
    if (strncmp(g, "fnafw", 5)) return 0;
    if (g_cheatTokens && !strcmp(i, "tokens")) { strcpy(out, "999999"); return 1; }                               // Faz Tokens never run out
    const char *p = i; if (*p < '0' || *p > '9') return 0;
    while (*p >= '0' && *p <= '9') p++;
    if (g_cheatChars && !strcmp(p, "have")) { int n = atoi(i); if (n >= 1 && n <= 48) { strcpy(out, "1"); return 1; } }   // every character owned
    return 0;
}
const char *g_lastIni = ""; 
static const char *ini_get(IniFile *f, const char *g, const char *i) {
    { static char b[128]; snprintf(b, sizeof b, "[%s] %s", g, i); g_lastIni = b; }
    { static char cb[16]; if (cheat_item(g, i, cb)) return cb; }
    if (FWENV("FWINI")) { IniEntry *e2 = ini_find(f, g, i); fprintf(stderr, "INI get [%s] %s = %s\n", g, i, e2 ? e2->value : "(none)"); }
    IniEntry *e = ini_find(f, g, i); return e ? e->value : "";
}
static void ini_flush(Run *r) {
    for (int i = 0; i < nIni; i++) {
        IniFile *f = &iniFiles[i]; if (!f->dirty || !r->host->write_file) continue;
        size_t cap = 4096, len = 0; char *buf = malloc(cap);
        char last[256] = "\x01";
        for (int k = 0; k < f->n; k++) {   // group entries together in first-seen order
            int seen = 0; for (int j = 0; j < k; j++) if (!strcasecmp(f->e[j].group, f->e[k].group)) { seen = 1; break; }
            if (seen) continue;
            size_t need = strlen(f->e[k].group) + 8; if (len + need > cap) { cap = (len + need) * 2; buf = realloc(buf, cap); }
            len += snprintf(buf + len, cap - len, "[%s]\n", f->e[k].group);
            for (int j = k; j < f->n; j++) if (!strcasecmp(f->e[j].group, f->e[k].group)) {
                size_t nd = strlen(f->e[j].item) + strlen(f->e[j].value) + 4; if (len + nd > cap) { cap = (len + nd) * 2; buf = realloc(buf, cap); }
                len += snprintf(buf + len, cap - len, "%s=%s\n", f->e[j].item, f->e[j].value);
            }
        }
        (void)last; r->host->write_file(f->name, (uint8_t *)buf, len); free(buf); f->dirty = 0;
    }
}
void ev_ext_flush(Run *r) { ini_flush(r); }

// ---------------------------------------------------------------- creation
void ext_create(Run *r, Obj *o) {
    g_cheatHost = r->host;
    o->extKind = o->type;
    if (o->type == 32 && o->oc->hasExt) {                    // ini: flags(2) + 260 wide chars
        IniObj *io = calloc(1, sizeof(IniObj));
        Rd rd = { o->oc->extData, 2, (size_t)o->oc->extLen }; char *fn = rd_str(&rd);
        char *base = strrchr(fn, '\\'); const char *name = base ? base + 1 : fn; if (!name[0]) name = "save.ini";
        io->file = ini_open(r, name); io->curGroup = dupstr("Group"); io->curItem = dupstr("Item"); free(fn);
        o->ext = io;
    }
}
void ext_destroy(Run *r, Obj *o) { (void)r; if (o->type == 32 && o->ext) { IniObj *io = o->ext; free(io->curGroup); free(io->curItem); free(io); o->ext = NULL; } }

static Obj *first_of_type(Run *r, int type) { for (int i = 0; i < r->maxObjs; i++) if (r->objs[i] && r->objs[i]->type == type) return r->objs[i]; return NULL; }
static int touch_under(Run *r, Obj *o, int px, int py);

// ---------------------------------------------------------------- actions / conditions / expressions
void ev_ext_action(Run *r, Group *g, Event *e) {
    int type = e->code & 0xffff, num = (e->code >> 16) - 80;
    Obj *o = act_object(r, e);
    if (type == 32 && o && o->ext) {
        IniObj *io = o->ext; IniFile *f = io->file;
        switch (num) {
        case 0: free(io->curGroup); io->curGroup = dupstr(ev_expr_str(r, P(e, 0))); break;
        case 1: free(io->curItem); io->curItem = dupstr(ev_expr_str(r, P(e, 0))); break;
        case 2: { char b[32]; snprintf(b, sizeof b, "%d", ev_expr_int(r, P(e, 0))); ini_set(f, io->curGroup, io->curItem, b); break; }
        case 5: ini_set(f, io->curGroup, io->curItem, ev_expr_str(r, P(e, 0))); break;
        case 6: { const char *nm = ev_expr_str(r, P(e, 0)); const char *b = strrchr(nm, '\\'); io->file = ini_open(r, b ? b + 1 : nm); break; }
        case 7: { char item[256]; strncpy(item, ev_expr_str(r, P(e, 0)), 255); item[255] = 0; char b[32]; snprintf(b, sizeof b, "%d", ev_expr_int(r, P(e, 1))); ini_set(f, io->curGroup, item, b); break; }
        case 8: { char grp[256], item[256]; strncpy(grp, ev_expr_str(r, P(e, 0)), 255); grp[255] = 0; strncpy(item, ev_expr_str(r, P(e, 1)), 255); item[255] = 0; char b[32]; snprintf(b, sizeof b, "%d", ev_expr_int(r, P(e, 2))); ini_set(f, grp, item, b); break; }
        case 9: { char item[256]; strncpy(item, ev_expr_str(r, P(e, 0)), 255); item[255] = 0; ini_set(f, io->curGroup, item, ev_expr_str(r, P(e, 1))); break; }
        case 10: { char grp[256], item[256]; strncpy(grp, ev_expr_str(r, P(e, 0)), 255); grp[255] = 0; strncpy(item, ev_expr_str(r, P(e, 1)), 255); item[255] = 0; ini_set(f, grp, item, ev_expr_str(r, P(e, 2))); break; }
        case 11: { const char *it = ev_expr_str(r, P(e, 0)); for (int k = 0; k < f->n; k++) if (!strcasecmp(f->e[k].group, io->curGroup) && !strcasecmp(f->e[k].item, it)) { memmove(&f->e[k], &f->e[k + 1], (f->n - k - 1) * sizeof(IniEntry)); f->n--; f->dirty = 1; break; } break; }
        case 13: { const char *gr = ev_expr_str(r, P(e, 0)); for (int k = 0; k < f->n; ) { if (!strcasecmp(f->e[k].group, gr)) { memmove(&f->e[k], &f->e[k + 1], (f->n - k - 1) * sizeof(IniEntry)); f->n--; f->dirty = 1; } else k++; } break; }
        default: break;
        }
        return;
    }
    if (type == 36 && o) {                                   // layer object actions (num = code>>16 - 80)
        int l;
        switch (num) {
        case 31: l = ev_expr_int(r, P(e, 0)) - 1; if (l >= 0 && l < r->nLayers) r->layers[l].dwOptions = (r->layers[l].dwOptions | 16) & ~131072; return;
        case 32: l = ev_expr_int(r, P(e, 0)) - 1; if (l >= 0 && l < r->nLayers) r->layers[l].dwOptions &= ~16; return;
        default: return;
        }
    }
    // everything else (window control, android embedder, cursor, fullscreen, drpc, list ...) is inert here
    (void)g;
}


int ev_ext_condition(Run *r, Group *g, Event *e) {
    int type = e->code & 0xffff;
    int num = (-(int)(e->code >> 16)) - 81;                   // condition numbers are offset by 81
    if (FWENV("FWDBG") && type == 33) fprintf(stderr, "touchcond num=%d newTouchLoop=%d loop=%d\n", num, r->newTouchLoop, r->loopCount);
    if (type == 33 && e->code < 0) {                          // MultipleTouch
        switch (num) {
        case 0: { int id = e->nparams ? ev_expr_int(r, P(e, 0)) : -1; return (id < 0 || r->lastNewTouch == id) && r->newTouchLoop == r->loopCount; }
        case 1: { int id = e->nparams ? ev_expr_int(r, P(e, 0)) : -1; return (id < 0 || r->lastEndTouch == id) && r->endTouchLoop == r->loopCount; }
        case 2: return r->newTouchLoop == r->loopCount;
        case 3: return r->endTouchLoop == r->loopCount;
        case 5: { int id = ev_expr_int(r, P(e, 0)); int dn = id >= 0 && id < 8 && r->touch[id].down; return dn != ((e->flags2 & 1) != 0); }
        case 6: case 7: {                                     // new touch on object / touch id on object
            int id, oiList;
            if (num == 6) { if (r->newTouchLoop != r->loopCount) return 0; id = r->lastNewTouch; oiList = P(e, 0)->v[0]; }
            else { id = ev_expr_int(r, P(e, 0)); oiList = P(e, 1)->v[0]; }
            if (id < 0 || id >= 8) return 0;
            if (num == 7 && !r->touch[id].down) return 0;
            IdList sel = {0}; sel_gather(r, oiList, &sel); IdList keep = {0};
            int neg = (e->flags2 & 1) != 0;                     // negated condition: keep the objects the touch is NOT on
            for (int i = 0; i < sel.n; i++) { Obj *o = r->objs[sel.ids[i]]; if (o && (touch_under(r, o, r->touch[id].x + r->winX, r->touch[id].y + r->winY) != neg)) idl_add(&keep, sel.ids[i]); }
            sel_commit(r, oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok; }
        default: return 0;
        }
    }
    (void)g; return 0;
}

static int touch_under(Run *r, Obj *o, int px, int py) {
    { extern int joy_touch_zone(Run *r, const Obj *o, int px, int py); int jz = joy_touch_zone(r, o, px, py); if (jz >= 0) return jz; }
    { extern int hud_btn(Run *r, const Obj *o, float *dx, float *sc); extern int hud_hit(const Obj *o, float dx, float sc, int px, int py); float bdx, bsc; if (hud_btn(r, o, &bdx, &bsc)) return hud_hit(o, bdx, bsc, px, py); }   // drawn (enlarged/shifted) buttons: hit where they are drawn
    int x0 = o->x - o->imgHX, y0 = o->y - o->imgHY;
    return px >= x0 && py >= y0 && px < x0 + o->imgW && py < y0 + o->imgH;
}

void ev_ext_expression(Run *r, Obj *o, int32_t code, const Tok *t, Value *res, int *cur, const Tok *toks) {
    int type = code & 0xffff, num = ((code >> 16) & 0xffff) - 80;
    extern int ev_expr_param_int(Run *r, int *cur, const Tok *toks);
    extern const char *ev_expr_param_str(Run *r, int *cur, const Tok *toks);
    if (FWENV("FWEXT") && type == 32) fprintf(stderr, "EXTEXPR G%d code=%#x o=%s ext=%p\n", r->curGroupIdx, code, o ? o->def->name : "NULL", o ? o->ext : 0);
    if (type == 32 && o && o->ext) {
        IniObj *io = o->ext; IniFile *f = io->file;
        switch (num) {
        case 0: v_set_int(res, atoi(ini_get(f, io->curGroup, io->curItem))); return;
        case 1: v_set_str(res, ini_get(f, io->curGroup, io->curItem)); return;
        case 2: { (*cur)++; const char *it = ev_expr_param_str(r, cur, toks); v_set_int(res, atoi(ini_get(f, io->curGroup, it))); return; }
        case 3: { (*cur)++; char grp[256]; strncpy(grp, ev_expr_param_str(r, cur, toks), 255); grp[255] = 0; (*cur)++; const char *it = ev_expr_param_str(r, cur, toks); v_set_int(res, atoi(ini_get(f, grp, it))); return; }
        case 4: { (*cur)++; const char *it = ev_expr_param_str(r, cur, toks); v_set_str(res, ini_get(f, io->curGroup, it)); return; }
        case 5: { (*cur)++; char grp[256]; strncpy(grp, ev_expr_param_str(r, cur, toks), 255); grp[255] = 0; (*cur)++; const char *it = ev_expr_param_str(r, cur, toks); v_set_str(res, ini_get(f, grp, it)); return; }
        default: break;
        }
    }
    if (type == 33) {                                         // MultipleTouch expressions
        switch (num) {
        case 0: { int n = 0; for (int i = 0; i < 8; i++) n += r->touch[i].down; v_set_int(res, n); return; }
        case 1: v_set_int(res, r->lastTouchEvt); return;
        case 2: { (*cur)++; int id = ev_expr_param_int(r, cur, toks); v_set_int(res, id >= 0 && id < 8 ? r->touch[id].x + r->winX : 0); return; }
        case 3: { (*cur)++; int id = ev_expr_param_int(r, cur, toks); v_set_int(res, id >= 0 && id < 8 ? r->touch[id].y + r->winY : 0); return; }
        case 4: v_set_int(res, r->lastNewTouch); return;
        case 5: v_set_int(res, r->lastEndTouch); return;
        case 6: { (*cur)++; int id = ev_expr_param_int(r, cur, toks); v_set_int(res, id >= 0 && id < 8 ? r->touch[id].sx + r->winX : 0); return; }
        case 7: { (*cur)++; int id = ev_expr_param_int(r, cur, toks); v_set_int(res, id >= 0 && id < 8 ? r->touch[id].sy + r->winY : 0); return; }
        default: break;
        }
    }
    v_set_int(res, 0);
}

// leaving a shop/sub-screen: move the saved overworld position south so the door trigger is not entered again
void ev_ini_nudge_position(Run *r, int dy) {
    IniFile *f = NULL; for (int i = 0; i < nIni; i++) if (strstr(iniFiles[i].name, ".cfg")) f = &iniFiles[i];
    if (!f) return;
    for (int i = 0; i < f->n; i++) if (!strncmp(f->e[i].group, "fnafw", 5) && !strcmp(f->e[i].item, "y")) {
        char b[32]; snprintf(b, sizeof b, "%d", atoi(f->e[i].value) + dy); free(f->e[i].value); f->e[i].value = dupstr(b); f->dirty = 1;
    }
}

// has the save slot currently selected by the INI object already created its party?
int ev_party_created(Run *r) {
    for (int i = 0; i < r->maxObjs; i++) {
        Obj *o = r->objs[i]; if (!o || o->type != 32 || !o->ext) continue;
        IniObj *io = o->ext; if (!io->file || !io->curGroup || strncmp(io->curGroup, "fnafw", 5)) continue;
        const char *v = ini_get(io->file, io->curGroup, "partycreated"); if (v && atoi(v) == 1) return 1;
    }
    return 0;
}
