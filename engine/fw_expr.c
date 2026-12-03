// fw_expr.c - Fusion expression evaluator (port of CRun.getExpression + CExp token classes used by this game).
#include "fw_run.h"
#include "fw_internal.h"
#include "fw_ev.h"

// ---------------------------------------------------------------- Value ops
static void v_free(Value *v) { if (v->s) { free(v->s); v->s = NULL; } }
void v_set_int(Value *v, int32_t i) { v_free(v); v->type = 0; v->i = i; }
void v_set_dbl(Value *v, double d) { v_free(v); v->type = 1; v->d = d; }
void v_set_str(Value *v, const char *s) { char *n = strdup(s ? s : ""); v_free(v); v->type = 2; v->s = n; }
void v_set(Value *dst, const Value *src) {
    if (dst == src) return;
    if (src->type == 2) { char *n = strdup(src->s ? src->s : ""); v_free(dst); dst->type = 2; dst->s = n; }
    else { v_free(dst); dst->type = src->type; dst->i = src->i; dst->d = src->d; }
}
void v_clear(Value *v) { v_free(v); v->type = 0; v->i = 0; v->d = 0; }
int v_int(const Value *v) { return v->type == 0 ? v->i : (v->type == 1 ? (int)v->d : 0); }
double v_dbl(const Value *v) { return v->type == 0 ? (double)v->i : (v->type == 1 ? v->d : 0.0); }
const char *v_str(const Value *v) { return v->type == 2 && v->s ? v->s : ""; }

void v_add(Value *a, const Value *b) {
    if (a->type == 0) { if (b->type == 0) a->i += b->i; else if (b->type == 1) { double d = a->i; a->type = 1; a->d = d + b->d; } }
    else if (a->type == 1) { if (b->type == 1) a->d += b->d; else if (b->type == 0) a->d += b->i; }
    else if (a->type == 2) { const char *bs = b->type == 2 ? b->s : ""; size_t n = strlen(a->s) + strlen(bs); char *t = malloc(n + 1); strcpy(t, a->s); strcat(t, bs); free(a->s); a->s = t; }
}
void v_sub(Value *a, const Value *b) {
    if (a->type == 0) { if (b->type == 0) a->i -= b->i; else if (b->type == 1) { double d = a->i; a->type = 1; a->d = d - b->d; } }
    else if (a->type == 1) { if (b->type == 1) a->d -= b->d; else if (b->type == 0) a->d -= b->i; }
}
void v_mul(Value *a, const Value *b) {
    if (a->type == 0) { if (b->type == 0) a->i *= b->i; else if (b->type == 1) { double d = a->i; a->type = 1; a->d = d * b->d; } }
    else if (a->type == 1) { if (b->type == 1) a->d *= b->d; else if (b->type == 0) a->d *= b->i; }
}
void v_div(Value *a, const Value *b) {
    if (a->type == 0) {
        if (b->type == 0) { if (b->i) a->i /= b->i; else a->i = 0; }
        else if (b->type == 1) { double d = a->i; a->type = 1; a->d = b->d != 0 ? d / b->d : 0; }
    } else if (a->type == 1) {
        if (b->type == 1) { a->d = b->d != 0 ? a->d / b->d : 0; } else if (b->type == 0) { a->d = b->i ? a->d / b->i : 0; }
    }
}
void v_mod(Value *a, const Value *b) {
    if (a->type == 0) { if (b->type == 0) { if (b->i) a->i %= b->i; else a->i = 0; } else if (b->type == 1) { double d = a->i; a->type = 1; a->d = b->d != 0 ? fmod(d, b->d) : 0; } }
    else if (a->type == 1) { double bd = v_dbl(b); a->d = bd != 0 ? fmod(a->d, bd) : 0; }
}
void v_pow(Value *a, const Value *b) {
    double r = pow(v_dbl(a), v_dbl(b));
    if (a->type == 0 && b->type == 0) { a->i = (int)r; } else { a->type = 1; a->d = r; }
}
void v_neg(Value *a) { if (a->type == 0) a->i = -a->i; else if (a->type == 1) a->d = -a->d; }

// comparison: 0 ==, 1 !=, 2 <=, 3 <, 4 >=, 5 >
int v_cmp(const Value *a, const Value *b, int comp) {
    if (a->type == 2 || b->type == 2) {
        int c = strcmp(v_str(a), v_str(b));
        switch (comp) { case 0: return c == 0; case 1: return c != 0; case 2: return c <= 0; case 3: return c < 0; case 4: return c >= 0; case 5: return c > 0; }
        return 0;
    }
    if (a->type == 0 && b->type == 0) return cmp_int(a->i, b->i, comp);
    double x = v_dbl(a), y = v_dbl(b);
    switch (comp) { case 0: return x == y; case 1: return x != y; case 2: return x <= y; case 3: return x < y; case 4: return x >= y; case 5: return x > y; }
    return 0;
}
int cmp_int(int a, int b, int comp) {
    switch (comp) { case 0: return a == b; case 1: return a != b; case 2: return a <= b; case 3: return a < b; case 4: return a >= b; case 5: return a > b; }
    return 0;
}

// ---------------------------------------------------------------- evaluator state
#define PILE 128
typedef struct { Value res[PILE + 2]; int ops[PILE + 2]; const Tok *toks; int cur; int pile; int bOperande; } ExprState;
static ExprState X;

int ev_map_oi(Run *r, int oi, int type);
static double rd_fixdouble(const uint8_t *p) {      // CFile.readADouble
    int64_t lo = (uint32_t)(p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t)p[3] << 24));
    int64_t hi = (uint32_t)(p[4] | (p[5] << 8) | (p[6] << 16) | ((uint32_t)p[7] << 24));
    int64_t total = (int64_t)(((uint64_t)hi << 32) | (uint64_t)lo);
    return ((double)total / 65536.0) / 65536.0;
}
static int tok_s16(const Tok *t, int off) { return (int16_t)(t->data[off] | (t->data[off + 1] << 8)); }
static int32_t tok_s32(const Tok *t, int off) { return (int32_t)(t->data[off] | (t->data[off + 1] << 8) | (t->data[off + 2] << 16) | ((uint32_t)t->data[off + 3] << 24)); }
static char *tok_str(const Tok *t) {
    Rd r = { t->data, 0, (size_t)t->size }; return rd_str(&r);
}

static void eval_token(Run *r, const Tok *t);
static Value *getExpression(Run *r);
static int get_int(Run *r);

static int is_operator(int32_t code) { return code > 0 && code < 1310720 && (code & 0xffff) == 0; }

static Value *getExpression(Run *r) {
    int pileStart = X.pile;
    X.ops[X.pile] = 0;
    int r4;
    do {
        X.pile++;
        X.bOperande = 1;
        eval_token(r, &X.toks[X.cur]);
        X.bOperande = 0;
        X.cur++;
        for (;;) {
            const Tok *ope = &X.toks[X.cur];
            if (is_operator(ope->code)) {
                if (ope->code > X.ops[X.pile - 1]) {
                    X.ops[X.pile] = ope->code;
                    X.cur++; X.pile++;
                    X.bOperande = 1;
                    eval_token(r, &X.toks[X.cur]);
                    X.bOperande = 0;
                    X.cur++;
                } else {
                    X.pile--;
                    Tok fake = { X.ops[X.pile], 0, NULL };
                    eval_token(r, &fake);
                }
            } else {
                r4 = X.pile - 1; X.pile = r4;
                if (r4 == pileStart) break;
                Tok fake = { X.ops[r4], 0, NULL };
                eval_token(r, &fake);
            }
        }
    } while (r4 > pileStart + 1);
    return &X.res[pileStart + 1];
}
#define RES (&X.res[X.pile])
#define NEXTRES (&X.res[X.pile + 1])
static int get_int(Run *r) { return v_int(getExpression(r)); }
static double get_dbl(Run *r) { return v_dbl(getExpression(r)); }
static const char *get_str(Run *r) { return v_str(getExpression(r)); }

static int dir_of(Obj *o) { return o->rcDir; }

static void eval_token(Run *r, const Tok *t) {
    int32_t c = t->code;
    // operators and structural tokens
    switch (c) {
    case 0: return;
    case -1: { X.cur++; Value *v = getExpression(r); v_set(RES, v); return; }       // PARENTH1
    case -65537: case -131073: return;                                                // PARENTH2 / VIRGULE
    case 65535: v_set_int(RES, tok_s32(t, 0)); return;                                // LONG
    case 262143: { char *s = tok_str(t); v_set_str(RES, s); free(s); return; }        // STRING
    case 1572863: v_set_dbl(RES, rd_fixdouble(t->data)); return;                      // DOUBLE
    case 1638399: { int n = tok_s16(t, 4); v_set(RES, ev_global_value(r, n)); return; }// global value by number
    case 3342335: { int n = tok_s16(t, 4); v_set_str(RES, ev_global_string(r, n)); return; }
    case 0x20000: v_add(RES, NEXTRES); return;
    case 0x40000: if (X.bOperande) { X.cur++; eval_token(r, &X.toks[X.cur]); v_neg(RES); } else v_sub(RES, NEXTRES); return;
    case 0x60000: v_mul(RES, NEXTRES); return;
    case 0x80000: v_div(RES, NEXTRES); return;
    case 0xa0000: v_mod(RES, NEXTRES); return;
    case 0xc0000: v_pow(RES, NEXTRES); return;
    case 0xe0000: if (RES->type == 0) RES->i &= v_int(NEXTRES); return;               // AND
    case 0x100000: if (RES->type == 0) RES->i |= v_int(NEXTRES); return;              // OR
    case 0x120000: if (RES->type == 0) RES->i ^= v_int(NEXTRES); return;              // XOR
    default: break;
    }
    int16_t type = (int16_t)(c & 0xffff);
    // function-like tokens: dispatch on full code
    switch (c) {
    case 131071: X.cur++; v_set_int(RES, run_random(r, get_int(r))); return;          // RANDOM
    case 65532: v_set_int(RES, (int)r->timer); return;                                 // TIMVALUE
    case 196604: v_set_int(RES, (int)(r->timer / 1000) % 60); return;                  // TIMSECONDS
    case 327676: v_set_int(RES, (int)(r->timer / 60000) % 60); return;                 // TIMMINITS
    case 262140: v_set_int(RES, (int)(r->timer / 3600000)); return;                    // TIMHOURS
    case 327679: { X.cur++; Value *v = getExpression(r); char b[64];
        if (v->type == 0) snprintf(b, sizeof b, "%d", v->i); else if (v->type == 1) snprintf(b, sizeof b, "%g", v->d); else b[0] = 0; v_set_str(RES, b); return; }   // STR$
    case 393215: { X.cur++; const char *s = get_str(r); if (strchr(s, '.') || strchr(s, 'e')) v_set_dbl(RES, atof(s)); else v_set_int(RES, atoi(s)); return; }   // VAL
    case 1310719: { X.cur++; char *s = strdup(get_str(r)); X.cur++; int p = get_int(r); int l = (int)strlen(s); if (p < 0) p = 0; if (p > l) p = l; s[p] = 0; v_set_str(RES, s); free(s); return; }  // LEFT$
    case 1376255: { X.cur++; char *s = strdup(get_str(r)); X.cur++; int p = get_int(r); int l = (int)strlen(s); if (p < 0) p = 0; if (p > l) p = l; v_set_str(RES, s + l - p); free(s); return; } // RIGHT$
    case 1441791: { X.cur++; char *s = strdup(get_str(r)); X.cur++; int st = get_int(r); X.cur++; int ln = get_int(r); int l = (int)strlen(s);
        if (st < 0) st = 0; if (st > l) st = l; if (ln < 0) ln = 0; if (st + ln > l) ln = l - st; s[st + ln] = 0; v_set_str(RES, s + st); free(s); return; }   // MID$
    case 1507327: { X.cur++; v_set_int(RES, (int)strlen(get_str(r))); return; }       // LEN
    case 1900543: { X.cur++; v_set_int(RES, (int)get_dbl(r)); return; }                // INT
    case 1966079: { X.cur++; v_set_dbl(RES, fabs(get_dbl(r))); return; }               // ABS
    case 2031615: { X.cur++; v_set_int(RES, (int)ceil(get_dbl(r))); return; }          // CEIL
    case 2097151: { X.cur++; v_set_int(RES, (int)floor(get_dbl(r))); return; }         // FLOOR
    case 3211263: { X.cur++; double v = get_dbl(r); double f = floor(v); if (v - f > 0.5) f += 1.0; v_set_int(RES, (int)f); return; }   // ROUND
    case 2686975: case 2752511: {                                                      // MIN / MAX
        int isMin = (c == 2686975);
        X.cur++; Value a = {0}; v_set(&a, getExpression(r)); X.cur++;
        if (a.type == 1) { double d1 = a.d, d2 = get_dbl(r); v_set_dbl(RES, isMin ? fmin(d1, d2) : fmax(d1, d2)); v_clear(&a); return; }
        int ai = a.i; Value *b = getExpression(r);
        if (b->type == 1) v_set_dbl(RES, isMin ? fmin(ai, b->d) : fmax(ai, b->d));
        else { int bi = b->i; v_set_int(RES, isMin ? (ai < bi ? ai : bi) : (ai > bi ? ai : bi)); }
        v_clear(&a); return; }
    case 3932159: { X.cur++; double a = get_dbl(r); X.cur++; double b = get_dbl(r); if (FWENV("FWATAN")) fprintf(stderr, "ATAN2 a=%f b=%f G%d\n", a, b, r->curGroupIdx); v_set_dbl(RES, atan2(a, b) * 57.29577951308232); return; }   // ATAN2
    case 2818047: { X.cur++; int rr = get_int(r); X.cur++; int g = get_int(r); X.cur++; int b = get_int(r); v_set_int(RES, ((b & 255) << 16) + ((g & 255) << 8) + (rr & 255)); return; }  // RGB
    case 4063231: v_set_str(RES, ""); return;                                          // EMPTY$ (0x3E0000|0xFFFF)
    case 589821: v_set_int(RES, ev_frame_number(r)); return;                           // GAMLEVEL
    case 3080191: {                                                                    // LOOPINDEX
        X.cur++; char *nm = strdup(get_str(r)); for (char *p = nm; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        v_set_int(RES, ev_loop_index(r, nm)); free(nm); return; }
    default: break;
    }
    if (c == 65529 || c == 65530 || c == 65531 || c == 65533 || c == 65534) { v_set_int(RES, r->mouseX + r->winX); return; }
    if (c == 131066) { v_set_int(RES, r->mouseY + r->winY); return; }
    if (c == 196605) { int x = r->winX; if (x < 0) x = 0; v_set_int(RES, x); return; }                        // PLAYXLEFT
    if (c == 262141) { int x = r->winX + r->winW; if (x > r->levelW) x = r->levelW; v_set_int(RES, x); return; }  // PLAYXRIGHT
    if (c == 327677) { int y = r->winY; if (y < 0) y = 0; v_set_int(RES, y); return; }
    if (c == 393213) { int y = r->winY + r->winH; if (y > r->levelH) y = r->levelH; v_set_int(RES, y); return; }
    if (c == 196606) { X.cur++; int ch = get_int(r); v_set_int(RES, ev_channel_volume(r, ch - 1)); return; }
    // object / extension tokens: code = (number<<16) | objecttype (type >= 2, or -7)
    if (type >= 2 || type == -7) {
        int oiList = ev_map_oi(r, tok_s16(t, 0), type >= 2 ? type : -1);
        int hi = c & 0xffff0000; if (c < 0) hi = (int)((uint32_t)c & 0xffff0000u);
        Obj *o = ev_expr_object(r, oiList);
        if (FWENV("FWEXT") && type == 32) fprintf(stderr, "EXTOBJ tokoi=%d oiList=%d -> %s\n", tok_s16(t, 0), oiList, o ? o->def->name : "NULL");
        switch (c) {                                       // type-specific tokens (full code)
        case 5242887: v_set(RES, o ? &o->counter : &(Value){0, 0, 0, NULL}); return;            // CVALUE
        case 5242883: v_set_int(RES, o ? o->textMini + 1 : 0); return;                           // STRNUMBER
        case 5308419: v_set_str(RES, o && o->text ? o->text : ""); return;                       // STRGETCURRENT
        case 5373955: { X.cur++; int n = get_int(r); if (!o) { v_set_str(RES, ""); return; } if (n < 0) { v_set_str(RES, o->text ? o->text : ""); return; }
            if (n >= o->oc->nTexts) n = o->oc->nTexts - 1; v_set_str(RES, n >= 0 ? o->oc->texts[n].text : ""); return; }
        case 5439490: v_set_dbl(RES, o ? o->rcAngle : 0.0); return;                              // GETANGLE
        case 5308418: v_set_dbl(RES, o ? o->rcScaleX : 0.0); return;
        case 5373954: v_set_dbl(RES, o ? o->rcScaleY : 0.0); return;
        default: break;
        }
        switch ((uint32_t)hi) {
        case 0x10000: v_set_int(RES, o ? o->y : 0); return;                           // EXTYSPR? (0x10000 = Y position)
        case 0x20000: v_set_int(RES, o ? o->raAnimFrame : 0); return;                  // EXTISPR (image/frame number)
        case 0x30000: v_set_int(RES, o && o->mvt ? mvt_get_speed(o) : (o ? o->rcSpeed : 0)); return;   // EXTSPEED
        case 0x40000: case 0x50000: case 0x60000: case 0x110000: v_set_int(RES, o ? dir_of(o) : 0); return;  // EXTDIR
        case 0x70000: v_set_int(RES, o ? o->x - o->imgHX : 0); return;                  // XLEFT
        case 0x80000: v_set_int(RES, o ? o->x - o->imgHX + o->imgW : 0); return;       // XRIGHT
        case 0x90000: v_set_int(RES, o ? o->y - o->imgHY : 0); return;                  // YTOP
        case 0xa0000: v_set_int(RES, o ? o->y - o->imgHY + o->imgH : 0); return;       // YBOTTOM
        case 0xb0000: v_set_int(RES, o ? o->x : 0); return;                             // XSPR
        case 0xc0000: v_set_int(RES, o ? ((o->creationId << 16) | (o->number & 0xffff)) : 0); return;   // IDENTIFIER
        case 0xd0000: { X.cur++; int n = get_int(r) & 31; v_set_int(RES, o && o->nVals >= 0 && ((o->valFlags >> n) & 1) ? 1 : 0); return; }   // FLAG
        case 0xe0000: v_set_int(RES, o && o->hasAni ? o->raAnimOn : 0); return;       // NANI
        case 0xf0000: v_set_int(RES, ev_count_objects(r, oiList)); return;              // NOBJECTS
        case 0x100000: { int n = tok_s16(t, 4); if (FWENV("FWEXPR") && r->curGroupIdx == atoi(FWENV("FWEXPR"))) fprintf(stderr, "EXTVAR G%d oi=%d obj=%s#%d n=%d val=%d actionOn=%d\n", r->curGroupIdx, tok_s16(t, 0), o ? o->def->name : "NULL", o ? o->number : -1, n, o && o->nVals > n && n >= 0 ? val_toint(o->vals[n]) : -999, r->actionOn); v_set(RES, o && o->nVals > n && n >= 0 ? &o->vals[n] : &(Value){0, 0, 0, NULL}); return; }   // EXTVAR
        case 0x120000: v_set_int(RES, o && o->mvt ? mvt_num(o) : 0); return;           // NMOVE
        case 0x130000: { int n = tok_s16(t, 4); v_set_str(RES, o && n >= 0 && n < o->nStrs ? o->strs[n] : ""); return; }   // EXTVARSTRING
        default: break;
        }
        // remaining object tokens are identified by their full masked codes:
        switch ((uint32_t)hi) {
        case 1507328: v_set_int(RES, o ? o->layer + 1 : 0); return;                       // GETLAYER
        case 1572864: v_set_int(RES, 0); return;                                            // GETGRAVITY
        case 1638400: v_set_int(RES, o ? o->x + (o->hasAni ? o->imgAX - o->imgHX : 0) : 0); return;   // XAP
        case 1703936: v_set_int(RES, o ? o->y + (o->hasAni ? o->imgAY - o->imgHY : 0) : 0); return;   // YAP
        case 1769472: {                                                                    // ALPHACOEF
            if (!o) { v_set_int(RES, 0); return; }
            int a = (o->rsEffect & 4096) ? (int)(((uint32_t)o->rsEffectParam) >> 24) : 255; v_set_int(RES, 255 - a >= 0 ? 255 - a : 0); return; }
        case 1966080: { X.cur++; int n = get_int(r); v_set(RES, o && n >= 0 && n < o->nVals ? &o->vals[n] : &(Value){0, 0, 0, NULL}); return; }   // EXTVARBYINDEX
        case 2031616: { X.cur++; int n = get_int(r); v_set_str(RES, o && n >= 0 && n < o->nStrs ? o->strs[n] : ""); return; }
        case 2097152: { X.cur++; int x2 = get_int(r); X.cur++; int y2 = get_int(r); if (!o) { v_set_int(RES, 0); return; } int dx = x2 - o->x, dy = y2 - o->y; v_set_int(RES, (int)floor(sqrt((double)(dx * dx + dy * dy)))); return; }
        case 2621440: v_set_int(RES, o ? o->imgW : 0); return;                              // WIDTH
        case 2686976: v_set_int(RES, o ? o->imgH : 0); return;                              // HEIGHT
        case 3014656: v_set_int(RES, ev_instance_value(r, o)); return;                      // INSTANCEDATA
        default: break;
        }
        ev_ext_expression(r, o, c, t, X.res + X.pile, &X.cur, X.toks);
        return;
    }
    v_set_int(RES, 0);
}

// public API -----------------------------------------------------------------
static void begin(Run *r, Param *p) { if (!p->toks) { static int w; if (w++ < 5) fprintf(stderr, "expr on non-expression param code=%d\n", p->code); static Tok z[2]; X.toks = z; X.cur = 0; return; } X.toks = p->toks; X.cur = 0; if (X.pile > PILE - 8) X.pile = 0; if (FWENV("FWTOK") && r->curGroupIdx == atoi(FWENV("FWTOK"))) { fprintf(stderr, "TOKS:"); for (int i = 0; i < p->ntoks; i++) { fprintf(stderr, " %#x/%d[", (unsigned)p->toks[i].code, p->toks[i].size); for (int k = 0; k < p->toks[i].size && k < 40; k++) fprintf(stderr, "%02x", p->toks[i].data[k]); fprintf(stderr, "]"); } fprintf(stderr, "\n"); } }
Value *ev_expr(Run *r, Param *p) { begin(r, p); int saved = X.pile; Value *v = getExpression(r); (void)saved; return v; }
int ev_expr_int(Run *r, Param *p) { return v_int(ev_expr(r, p)); }
double ev_expr_dbl(Run *r, Param *p) { return v_dbl(ev_expr(r, p)); }
const char *ev_expr_str(Run *r, Param *p) { return v_str(ev_expr(r, p)); }
int ev_expr_is_const(Param *p) { return p->ntoks == 2 && p->toks[0].code == 65535; }
void ev_expr_reset(void) { X.pile = 0; X.cur = 0; X.bOperande = 0; }

int ev_expr_param_int(Run *r, int *cur, const Tok *toks) { (void)cur; (void)toks; return get_int(r); }
const char *ev_expr_param_str(Run *r, int *cur, const Tok *toks) { (void)cur; (void)toks; return get_str(r); }
