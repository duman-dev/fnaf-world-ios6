// fw_act.c - actions (ports of the Actions/*.java classes used by FNaF World) and position helpers.
#include "fw_ev.h"
#include "fw_codes.h"

#define P(e, i) (&(e)->params[i])
extern int col_background(Run *r, Obj *o, int x, int y);
void ev_exec_children_mark(Run *r, Param *p);
void ev_start_loop(Run *r, const char *name, int number);
void ev_add_timer(Run *r, const char *name, int delay);
void ev_group_activate(Run *r, int evg); void ev_group_deactivate(Run *r, int evg);
void ev_foreach_add(Run *r, const char *name, Obj *o, int oiList);

typedef struct { int x, y, dir, layer; int repeat; } PosInfo;
static const int CosSurSin32[18] = {2599, 0, 844, 31, 479, 30, 312, 29, 210, 28, 137, 27, 78, 26, 25, 25, 0, 24};
static const int Cos32[32] = {256,251,236,212,181,142,97,49,0,-49,-97,-142,-181,-212,-236,-251,-256,-251,-236,-212,-181,-142,-97,-49,0,49,97,142,181,212,236,251};
static const int Sin32[32] = {0,-49,-97,-142,-181,-212,-236,-251,-256,-251,-236,-212,-181,-142,-97,-49,0,49,97,142,181,212,236,251,256,251,236,212,181,142,97,49};

int get_dir_from_pente(int x, int y) {
    if (x == 0) return y < 0 ? 8 : 24;
    if (y == 0) return x >= 0 ? 0 : 16;
    int fx = 0, fy = 0;
    if (x < 0) { fx = 1; x = -x; } if (y < 0) { fy = 1; y = -y; }
    int d = (x * 256) / y, idx = 0;
    while (d < CosSurSin32[idx]) idx += 2;
    int dir = CosSurSin32[idx + 1];
    if (fy) dir = ((-dir) + 32) & 31;
    if (fx) return (((-((dir - 8) & 31)) & 31) + 8) & 31;
    return dir;
}
static int get_direction(Run *r, int dir) {
    if (dir == 0 || dir == -1) return run_random(r, 32);
    int found = 0, count = 0; unsigned sh = (unsigned)dir;
    for (int l = 0; l < 32; l++) { if (sh & 1) { count++; found = l; } sh >>= 1; }
    if (count == 1) return found;
    int c2 = run_random(r, count); sh = (unsigned)dir;
    for (int l = 0; l < 32; l++) { if ((sh & 1) && --c2 < 0) return l; sh >>= 1; }
    return 0;
}

static int read_position(Run *r, Param *p, int getDir, PosInfo *pi) {
    int parentOi = p->v[0], flags = p->v[1], px = p->v[2], py = p->v[3], slope = p->v[4], angle = p->v[5], pdir = p->v[6], oiList = p->v[8], layer = p->v[9];
    pi->layer = -1; pi->repeat = 0; pi->dir = -1;
    if (parentOi == -1) {
        if (getDir) { pi->dir = -1; if (!(flags & 8)) pi->dir = get_direction(r, pdir); }
        pi->x = px; pi->y = py;
        if (layer > r->nLayers - 1) layer = r->nLayers - 1;
        pi->layer = layer; pi->repeat = 0;
    } else {
        int rep = 0; Obj *o = cur_object(r, oiList, 0, &rep);
        pi->repeat = rep;
        if (!o) return 0;
        pi->x = o->x; pi->y = o->y; pi->layer = o->layer;
        if ((flags & 2) && (o->oeFlags & 32) && o->rcImage >= 0) { pi->x += o->imgAX - o->imgHX; pi->y += o->imgAY - o->imgHY; }
        if (flags & 1) {
            int dir = (angle + o->rcDir) & 31;
            pi->x += (Cos32[dir] * slope) / 256; pi->y += (Sin32[dir] * slope) / 256;
        } else { pi->x += px; pi->y += py; }
        if (getDir & 1) {
            if (flags & 8) pi->dir = -1; else if (flags & 4) pi->dir = o->rcDir; else pi->dir = get_direction(r, pdir);
        }
    }
    if ((getDir & 2)) return pi->x >= -480 && pi->x <= r->levelW + 480 && pi->y >= -300 && pi->y <= r->levelH + 300;
    return 1;
}

static void obj_show(Run *r, Obj *o) {
    if (!o->hasSpr) return;
    if (o->rsFlags & RS_HIDDEN) {
        if ((r->layers[o->layer].dwOptions & 131088) == 16 || (r->layers[o->layer].dwOptions & 16)) { o->rsFlags &= ~RS_HIDDEN; o->flags &= ~8192; o->rcChanged = 1; }
    }
    o->rsFlags |= RS_VISIBLE; o->flashPeriod = 0;
}
static void obj_hide(Run *r, Obj *o) {
    if (!o->hasSpr) return;
    if (!(o->rsFlags & RS_HIDDEN)) { o->rsFlags |= RS_HIDDEN; o->rcChanged = 1; }
    o->rsFlags &= ~RS_VISIBLE; o->flashPeriod = 0;
}
void obj_show_pub(Run *r, Obj *o) { obj_show(r, o); }
void obj_hide_pub(Run *r, Obj *o) { obj_hide(r, o); }

void destroy_add(Run *r, int number) { if (FWENV("FWCREATE") && r->objs[number]) fprintf(stderr, "DESTROY #%d %s (group %d loop %d)\n", number, r->objs[number]->def->name, r->curGroupIdx, r->loopCount); for (int i = 0; i < r->nDestroy; i++) if (r->destroyList[i] == number) return; if (r->nDestroy < MAXOBJ) r->destroyList[r->nDestroy++] = number; }

static void init_disappear(Run *r, Obj *o) {
    if ((o->oeFlags & 32) && ani_exists(o, 4)) {
        if (o->mvt || o->hasRoc) { o->rcSpeed = 0; }
        ani_force(r, o, 4); ani_one_loop(r, o); o->raRoutine = 2;
        return;
    }
    o->callRoutine = 0; destroy_add(r, o->number);
}

static void set_x(Run *r, Obj *o, int x) { if (o->mvt) { mvt_set_x(r, o, x); return; } if (o->x != x) { o->x = x; if (o->hasRoc) { o->rcChanged = 1; o->rcCheckCollides = 1; } } }
static void set_y(Run *r, Obj *o, int y) { if (o->mvt) { mvt_set_y(r, o, y); return; } if (o->y != y) { o->y = y; if (o->hasRoc) { o->rcChanged = 1; o->rcCheckCollides = 1; } } }

static void create_visibility(Run *r, Obj *o, int layer) {
    if (layer != -1 && (o->oeFlags & 512) && o->hasSpr) { if ((r->layers[layer].dwOptions & 131088) != 16 && !(r->layers[layer].dwOptions & 16)) o->rsFlags |= RS_HIDDEN; }
}

static int sound_handle(Run *r, Param *p) { return p->code == 45 ? ev_sound_by_name(r, ev_expr_str(r, p)) : p->v[0]; }

// counters (CCounter.cpt_*)
static void ctr_set(Run *r, Obj *o, double d, int isInt, int op /*0 set,1 add,2 sub*/) {
    Value *c = &o->counter;
    if (c->type == 0) {
        int v = v_int(c);
        int nv = op == 0 ? (int)d : (op == 1 ? v + (int)d : v - (int)d);
        if (nv < o->cMini) nv = o->cMini; if (nv > o->cMaxi) nv = o->cMaxi;
        if (nv != v) { v_set_int(c, nv); o->rcChanged = 1; ctr_zone_info(r, o); }
    } else {
        double v = v_dbl(c); double nv = op == 0 ? d : (op == 1 ? v + d : v - d);
        v_set_dbl(c, nv); o->rcChanged = 1; ctr_zone_info(r, o);
    }
}
static void ctr_apply(Run *r, Obj *o, Value *v, int op) {
    if (v->type == 1 && o->counter.type == 0) { v_set_dbl(&o->counter, (double)v_int(&o->counter)); o->rcChanged = 1; }
    ctr_set(r, o, v_dbl(v), v->type == 0, op);
}

static void text_set_string(Run *r, Obj *o, const char *s) { if (!o->text || strcmp(o->text, s)) { free(o->text); o->text = strdup(s); o->rcChanged = 1; } }
static int text_change(Run *r, Obj *o, int num) {
    if (num < -1) num = -1; int mx = o->oc->nTexts; if (num >= mx) num = mx - 1;
    if (num == o->textMini) return 0;
    o->textMini = num;
    if (num >= 0) { free(o->text); o->text = strdup(o->oc->texts[num].text ? o->oc->texts[num].text : ""); }
    return !(o->rsFlags & RS_HIDDEN);
}

static void obj_set_var(Run *r, Obj *o, int num, Value *v, int op) {
    if (num < 0 || !(o->oeFlags & 256)) return;
    if (num >= o->nVals) { int nn = num + 10; o->vals = realloc(o->vals, nn * sizeof(Value)); memset(o->vals + o->nVals, 0, (nn - o->nVals) * sizeof(Value)); o->nVals = nn; }
    Value *dst = &o->vals[num];
    if (op == 0) v_set(dst, v); else if (op == 1) v_add(dst, v); else v_sub(dst, v);
}

static void shoot(Run *r, Obj *o, Param *p, int x, int y, int dir) {
    Obj *b = run_create_object(r, p->v[10], p->v[11], x, y, dir, 3, o->layer);
    if (!b) return;
    mvt_init_bullet(r, b, o, p->v[12]); b->rcDir = dir; b->rcSpeed = p->v[12];
    obj_show(r, b);                                                  // shot objects appear straight away (they are created hidden only while the shooter plays its shoot animation)
    sel_add_object(r, b);
    if (o->hasAni && ani_exists(o, 6)) { ani_force(r, o, 6); ani_one_loop(r, o); }
}

void ev_act(Run *r, Group *g, Event *e) {
    int k = act_class(e->code);
    Obj *o;
    switch (k) {
    case K_ACT_SKIP: case K_ACT_EXTADDTODEBUGGER: return;
    case K_ACT_EXECUTECHILDEVENTS: r->childParam = P(e, 0); return;
    case K_ACT_SETVARGINT: case K_ACT_SETVARG: { int num = P(e, 0)->code == 52 ? ev_expr_int(r, P(e, 0)) - 1 : P(e, 0)->v[0]; Value *v = ev_expr(r, P(e, 1)); v_set(ev_global_value(r, num), v); if (FWENV("FWGV")) { extern const char *g_lastIni; fprintf(stderr, "SETGV f%d G%d gv%d := %d (last ini %s)\n", r->frameIndex + 1, r->curGroupIdx, num, val_toint(*v), g_lastIni); } return; }
    case K_ACT_ADDVARGINT: case K_ACT_ADDVARG: { int num = P(e, 0)->code == 52 ? ev_expr_int(r, P(e, 0)) - 1 : P(e, 0)->v[0]; Value *v = ev_expr(r, P(e, 1)); Value *t = ev_global_value(r, num); v_add(t, v); return; }
    case K_ACT_SUBVARGINT: case K_ACT_SUBVARG: { int num = P(e, 0)->code == 52 ? ev_expr_int(r, P(e, 0)) - 1 : P(e, 0)->v[0]; Value *v = ev_expr(r, P(e, 1)); Value *t = ev_global_value(r, num); v_sub(t, v); return; }
    case K_ACT_SETGLOBALSTRING: { int num = P(e, 0)->code == 59 ? ev_expr_int(r, P(e, 0)) - 1 : P(e, 0)->v[0]; const char *s = ev_expr_str(r, P(e, 1)); if (num >= 0 && num < r->nGstrs) { free(r->gstrs[num]); r->gstrs[num] = strdup(s); } return; }
    case K_ACT_EXTSETVAR: case K_ACT_EXTADDVAR: case K_ACT_EXTSUBVAR: {
        o = act_object(r, e); if (!o) return;
        int num = P(e, 0)->code == 53 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0];
        Value v = {0}; v_set(&v, ev_expr(r, P(e, 1)));
        if (FWENV("FWSETVAR")) fprintf(stderr, "SETVAR G%d %s#%d var%d := %d (k=%d)\n", r->curGroupIdx, o->def->name, o->number, num, val_toint(v), k == K_ACT_EXTSETVAR);
        obj_set_var(r, o, num, &v, k == K_ACT_EXTSETVAR ? 0 : (k == K_ACT_EXTADDVAR ? 1 : 2)); v_clear(&v); return; }
    case K_ACT_EXTSETVARSTRING: {
        o = act_object(r, e); if (!o) return;
        int num = P(e, 0)->code == 62 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0];
        if (num >= 0 && (o->oeFlags & 256)) {
            if (num >= o->nStrs) { int nn = num + 10; o->strs = realloc(o->strs, nn * sizeof(char *)); for (int i = o->nStrs; i < nn; i++) o->strs[i] = strdup(""); o->nStrs = nn; }
            char *s = strdup(ev_expr_str(r, P(e, 1))); free(o->strs[num]); o->strs[num] = s;
        }
        return; }
    case K_ACT_EXTSETFLAG: o = act_object(r, e); if (o && (o->oeFlags & 256)) { int n = ev_expr_int(r, P(e, 0)); o->valFlags |= 1 << n; } return;
    case K_ACT_EXTCLRFLAG: o = act_object(r, e); if (o && (o->oeFlags & 256)) { int n = ev_expr_int(r, P(e, 0)); o->valFlags &= ~(1 << n); } return;
    case K_ACT_EXTCHGFLAG: o = act_object(r, e); if (o && (o->oeFlags & 256)) { int n = ev_expr_int(r, P(e, 0)); o->valFlags ^= 1 << n; } return;
    case K_ACT_EXTEXTRA: {
        o = act_object(r, e);
        if (o && e->nparams >= 3 && P(e, 0)->code == 70 && P(e, 0)->v[0] == 1 && (o->oeFlags & 256)) {
            int n = ev_expr_int(r, P(e, 1)); int v = ev_expr_int(r, P(e, 2)); o->valFlags &= ~(1 << n); if (v) o->valFlags |= 1 << n;
        }
        return; }
    case K_ACT_EXTDESTROY: {
        o = act_object(r, e); if (!o) return;
        if (o->type == 3) { if (o->textFlags & 0) {} if (o->flags & 4) { obj_hide(r, o); return; } o->flags |= HOF_DESTROYED; destroy_add(r, o->number); return; }
        if (!(o->flags & HOF_DESTROYED)) {
            o->flags |= HOF_DESTROYED;
            if ((o->oeFlags & 32) || (o->oeFlags & 512)) init_disappear(r, o); else { o->callRoutine = 0; destroy_add(r, o->number); }
        }
        return; }
    case K_ACT_CREATE: case K_ACT_CREATEBYNAME: {
        Param *pp; int oi, hfii; PosInfo pi;
        if (k == K_ACT_CREATE) { pp = P(e, 0); if (!read_position(r, pp, 17, &pi)) return; hfii = pp->v[10]; oi = pp->v[11]; }
        else {
            const char *nm = ev_expr_str(r, P(e, 0)); pp = P(e, 1); if (!read_position(r, pp, 17, &pi)) return; hfii = -1; oi = -1;
            for (int i = 0; i < r->game->nOI; i++) if (r->game->ois[i].type >= 2 && r->game->ois[i].name && !strcasecmp(r->game->ois[i].name, nm)) { oi = r->game->ois[i].handle; break; }
            if (oi < 0) return;
        }
        if (pi.repeat) { e->flags |= 1; r->actionLoop = 1; } else e->flags &= ~1;
        o = run_create_object(r, hfii, oi, pi.x, pi.y, pi.dir, 0, pi.layer);
        if (o) { sel_add_object(r, o); create_visibility(r, o, pi.layer); }
        return; }
    case K_ACT_CREATEEXP: {
        int oi = P(e, 0)->v[1]; int x = ev_expr_int(r, P(e, 1)), y = ev_expr_int(r, P(e, 2)), layer = ev_expr_int(r, P(e, 3)) - 1;
        if (oi < 0) return;
        o = run_create_object(r, -1, oi, x, y, -1, 0, layer);
        if (o) { sel_add_object(r, o); create_visibility(r, o, layer); }
        return; }
    case K_ACT_EXTHIDE: o = act_object(r, e); if (o) obj_hide(r, o); return;
    case K_ACT_EXTSHOW: o = act_object(r, e); if (o) obj_show(r, o); return;
    case K_ACT_EXTSETPOS: {
        o = act_object(r, e); if (!o) return; PosInfo pi;
        if (read_position(r, P(e, 0), 1, &pi)) {
            if (FWENV("FWPOS")) fprintf(stderr, "SETPOS G%d %s#%d (oiList %d) -> %d,%d\n", r->curGroupIdx, o->def->name, o->number, e->oiList, pi.x, pi.y);
            set_x(r, o, pi.x); set_y(r, o, pi.y);
            if (pi.dir != -1) { int d = pi.dir & 31; if (o->rcDir != d) { o->rcDir = d; o->rcChanged = 1; if (o->type == 2 && o->hasAni) ani_check(r, o); } }
        }
        return; }
    case K_ACT_EXTSETX: o = act_object(r, e); if (o) set_x(r, o, ev_expr_int(r, P(e, 0))); return;
    case K_ACT_EXTSETY: o = act_object(r, e); if (o) set_y(r, o, ev_expr_int(r, P(e, 0))); return;
    case K_ACT_EXTSTART: o = act_object(r, e); if (o && o->mvt) mvt_start(r, o); return;
    case K_ACT_EXTSTOP: o = act_object(r, e); if (o && o->mvt) mvt_stop(r, o); return;
    case K_ACT_EXTSPEED: o = act_object(r, e); if (o) { int s = ev_expr_int(r, P(e, 0)); if (o->mvt) mvt_set_speed(r, o, s); } return;
    case K_ACT_EXTREVERSE: o = act_object(r, e); if (o && o->mvt) mvt_reverse(r, o); return;
    case K_ACT_EXTBOUNCE: o = act_object(r, e); if (o && o->mvt) mvt_bounce(r, o); return;
    case K_ACT_EXTSELMOVE: { o = act_object(r, e); if (!o) return; int n = P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; if (o->mvt) mvt_select(r, o, n); return; }
    case K_ACT_EXTNEXTMOVE: o = act_object(r, e); if (o && o->mvt) mvt_next(r, o); return;
    case K_ACT_EXTSETDIR: {
        o = act_object(r, e); if (!o) return;
        int d = P(e, 0)->code == 29 ? get_direction(r, P(e, 0)->v[0]) : ev_expr_int(r, P(e, 0)); d &= 31;
        if (o->rcDir != d || (o->mvt && o->rcMovementType == 14)) { o->rcDir = d; o->rcChanged = 1; if (o->mvt && o->rcMovementType == 14) mvt_set_dir(r, o, d); if (o->type == 2 && o->hasAni) ani_check(r, o); }
        return; }
    case K_ACT_EXTLOOKAT: {
        o = act_object(r, e); if (!o) return; PosInfo pi;
        if (read_position(r, P(e, 0), 0, &pi)) { int d = get_dir_from_pente(pi.x - o->x, pi.y - o->y) & 31; if (o->rcDir != d) { o->rcDir = d; o->rcChanged = 1; } }
        return; }
    case K_ACT_EXTFORCEFRAME: o = act_object(r, e); if (o && o->hasAni) { int f = ev_expr_int(r, P(e, 0)); ani_frame_force(r, o, f); o->rcChanged = 1; } return;
    case K_ACT_EXTRESTFRAME: o = act_object(r, e); if (o && o->hasAni) { ani_frame_restore(r, o); o->rcChanged = 1; } return;
    case K_ACT_EXTFORCEANIM: { o = act_object(r, e); if (!o || !o->hasAni) return; int a = P(e, 0)->code == 10 ? P(e, 0)->v[0] : ev_expr_int(r, P(e, 0)); if (a < 0) a = 0; ani_force(r, o, a); o->rcChanged = 1; return; }
    case K_ACT_EXTFORCESPEED: o = act_object(r, e); if (o && o->hasAni) ani_speed_force(r, o, ev_expr_int(r, P(e, 0))); return;
    case K_ACT_EXTFORCEDIR: { o = act_object(r, e); if (!o || !o->hasAni) return; int d = P(e, 0)->code == 29 ? get_direction(r, P(e, 0)->v[0]) : ev_expr_int(r, P(e, 0)); ani_dir_force(r, o, d); o->rcChanged = 1; return; }
    case K_ACT_EXTSTOPANIM: o = act_object(r, e); if (o && o->hasAni) o->raAnimStopped = 1; return;
    case K_ACT_EXTSTARTANIM: o = act_object(r, e); if (o && o->hasAni) o->raAnimStopped = 0; return;
    case K_ACT_EXTSPRFRONT: o = act_object(r, e); if (o && o->hasSpr) o->z = ++r->layers[o->layer].zMax; return;
    case K_ACT_EXTSPRBACK: o = act_object(r, e); if (o && o->hasSpr) { int mn = 0; for (int i = 0; i < r->maxObjs; i++) if (r->objs[i] && r->objs[i]->layer == o->layer && r->objs[i]->z < mn) mn = r->objs[i]->z; o->z = mn - 1; } return;
    case K_ACT_EXTMOVETOLAYER: {
        o = act_object(r, e); if (!o || !o->hasSpr) return; int l = ev_expr_int(r, P(e, 0)) - 1;
        if (l >= 0 && l < r->nLayers && o->layer != l) { o->layer = l; o->z = ++r->layers[l].zMax; if ((r->layers[l].dwOptions & 131088) != 16 && !(r->layers[l].dwOptions & 16)) obj_hide(r, o); }
        return; }
    case K_ACT_EXTSETALPHACOEF: {                                   // port of ACT_EXTSETALPHACOEF: RGBA filter effect (4096)
        o = act_object(r, e); if (!o) return; int a = 255 - ev_expr_int(r, P(e, 0)); if (a < 0) a = 0; if (a > 255) a = 255;
        uint32_t rgb = (o->rsEffect & 4096) ? ((uint32_t)o->rsEffectParam & 0xFFFFFF) : 0xFFFFFF;
        if ((o->rsEffect & 0xfff) == 1) o->rsEffect = (o->rsEffect & ~0xffff) | 4096; else o->rsEffect |= 4096;
        o->rsEffectParam = (int)(((uint32_t)a << 24) | rgb); o->rcChanged = 1; return; }
    case K_ACT_EXTSETRGBCOEF: { o = act_object(r, e); if (!o) return; uint32_t c = (uint32_t)ev_expr_int(r, P(e, 0)) & 0xFFFFFF;
        uint32_t al = (o->rsEffect & 4096) ? ((uint32_t)o->rsEffectParam & 0xFF000000u) : 0xFF000000u;
        if ((o->rsEffect & 0xfff) == 1) o->rsEffect = (o->rsEffect & ~0xffff) | 4096; else o->rsEffect |= 4096;
        o->rsEffectParam = (int)(al | c); o->rcChanged = 1; return; }
    case K_ACT_EXTSETEFFECT: { o = act_object(r, e); if (!o) return; const char *nm = P(e, 0)->str ? P(e, 0)->str : ""; int ef = 0;
        if (!strcasecmp(nm, "Add")) ef = 9; else if (!strcasecmp(nm, "Invert")) ef = 2; else if (!strcasecmp(nm, "Sub")) ef = 11; else if (!strcasecmp(nm, "Blend")) ef = 1; else if (!strcasecmp(nm, "Mono") || !strcasecmp(nm, "Mno")) ef = 10;
        o->rsEffect = (o->rsEffect & ~0xfff) | ef; return; }
    case K_ACT_EXTSETEFFECTPARAM: o = act_object(r, e); return;
    case K_ACT_SETFRAMEEFFECT: case K_ACT_SETFRAMEEFFECTPARAM: return;
    case K_ACT_SPRSETANGLE: { o = act_object(r, e); if (!o) return; float a = fmodf((float)ev_expr_dbl(r, P(e, 0)), 360.0f); if (a < 0) a += 360.0f; if (o->rcAngle != a) { o->rcAngle = a; o->rcChanged = 1; obj_update_image(r, o); } return; }
    case K_ACT_SPRSETSCALE: case K_ACT_SPRSETSCALEX: case K_ACT_SPRSETSCALEY: {
        o = act_object(r, e); if (!o) return; float s = (float)ev_expr_dbl(r, P(e, 0)); if (s < 0) s = 0;
        float sx = o->rcScaleX, sy = o->rcScaleY; if (k == K_ACT_SPRSETSCALE) { sx = sy = s; } else if (k == K_ACT_SPRSETSCALEX) sx = s; else sy = s;
        if (o->rcScaleX != sx || o->rcScaleY != sy) { o->rcScaleX = sx; o->rcScaleY = sy; o->rcChanged = 1; obj_update_image(r, o); }
        return; }
    case K_ACT_SPRPASTE: return;
    case K_ACT_EXTSHOOT: case K_ACT_EXTSHOOTTOWARD: {
        o = act_object(r, e); if (!o) return; PosInfo pi;
        if (read_position(r, P(e, 0), 17, &pi)) {
            if (k == K_ACT_EXTSHOOT) shoot(r, o, P(e, 0), pi.x, pi.y, pi.dir);
            else { PosInfo d; if (read_position(r, P(e, 1), 0, &d)) shoot(r, o, P(e, 0), pi.x, pi.y, get_dir_from_pente(d.x - pi.x, d.y - pi.y)); }
        }
        return; }
    case K_ACT_EXTDISPLAYDURING: { o = act_object(r, e); if (!o || !o->hasSpr) return; obj_hide(r, o); o->rsFlags &= ~RS_VISIBLE; o->flashPeriod = P(e, 0)->code == 2 ? P(e, 0)->v[0] : ev_expr_int(r, P(e, 0)); o->flashCpt = o->flashPeriod; return; }
    case K_ACT_EXTDISPATCHVAR: {
        o = act_object(r, e); if (!o) return; int num = P(e, 0)->code == 53 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; Param *pb = P(e, 2);
        if (r->actionLoopCount == 0) pb->v[0] = ev_expr_int(r, P(e, 1)); else pb->v[0]++;
        Value v = {0}; v_set_int(&v, pb->v[0]); obj_set_var(r, o, num, &v, 0); return; }
    case K_ACT_EXTFOREACH: { o = act_object(r, e); if (!o) return; ev_foreach_add(r, ev_expr_str(r, P(e, 0)), o, e->oiList); return; }
    case K_ACT_STARTLOOP: {
        char *nm = strdup(ev_expr_str(r, P(e, 0))); for (char *p = nm; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        int n = ev_expr_int(r, P(e, 1)); if (nm[0] && n != 0) ev_start_loop(r, nm, n); free(nm); return; }
    case K_ACT_GRPACTIVATE: ev_group_activate(r, P(e, 0)->v[1]); return;
    case K_ACT_GRPDEACTIVATE: ev_group_deactivate(r, P(e, 0)->v[1]); return;
    case K_ACT_EVENTAFTER: {
        int t = P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; const char *nm = ev_expr_str(r, P(e, 1)); ev_add_timer(r, nm, t); return; }
    case K_ACT_GOLEVEL: { if (FWENV("FWDBG")) fprintf(stderr, "GOLEVEL frame=%d group=%d line=%d\n", r->frameIndex + 1, r->curGroupIdx, g->line);
        int level;
        if (P(e, 0)->code == 26) { int h = P(e, 0)->v[0]; if (h < 0 || h >= r->game->nFrameHandles || r->game->frameHandleToIndex[h] == -1) return; level = r->game->frameHandleToIndex[h]; }
        else { level = ev_expr_int(r, P(e, 0)) - 1; if (level < 0 || level >= 4096) return; }
        r->quitFlag = 3; r->gotoFrame = level; return; }
    case K_ACT_NEXTLEVEL: if (FWENV("FWDBG")) fprintf(stderr, "NEXTLEVEL frame=%d group=%d\n", r->frameIndex + 1, r->curGroupIdx); r->quitFlag = 1; return;
    case K_ACT_PREVLEVEL: r->quitFlag = 2; return;
    case K_ACT_RESTARTGAME: if (FWENV("FWDBG")) fprintf(stderr, "RESTARTGAME frame=%d group=%d\n", r->frameIndex + 1, r->curGroupIdx); r->quitFlag = 4; return;
    case K_ACT_RESTARTLEVEL: r->quitFlag = 101; return;
    case K_ACT_ENDGAME: r->quitFlag = -2; return;
    case K_ACT_PAUSEANYKEY: return;
    case K_ACT_SETFRAMERATE: { int v = ev_expr_int(r, P(e, 0)); if (v >= 1 && v <= 1000) r->fps = v; return; }
    case K_ACT_SETSTRETCHRESAMPLING: ev_expr_int(r, P(e, 0)); return;
    case K_ACT_CDISPLAY: { PosInfo pi; if (read_position(r, P(e, 0), 0, &pi)) {
        float xf = (float)(pi.x - r->winW / 2), yf = (float)(pi.y - r->winH / 2);
        if (pi.layer != -1 && pi.layer < r->nLayers) {
            RLayer *L = &r->layers[pi.layer];
            if (L->xCoef > 1.0f) xf = r->winX + (xf - r->winX) / L->xCoef;
            if (L->yCoef > 1.0f) yf = r->winY + (yf - r->winY) / L->yCoef;
        }
        int x3 = (int)xf, y3 = (int)yf;
        if (x3 < 0) x3 = 0; if (y3 < 0) y3 = 0;
        if (x3 + r->winW > r->levelW) { x3 = r->levelW - r->winW; if (x3 < 0) x3 = 0; }
        if (y3 + r->winH > r->levelH) { y3 = r->levelH - r->winH; if (y3 < 0) y3 = 0; }
        r->dispPending = 1; r->dispX = x3; r->dispY = y3;          // applied at the end of the loop (like rh3DisplayX)
    } return; }
    // ---- text
    case K_ACT_STRSETSTRING: { o = act_object(r, e); if (!o) return; const char *s = ev_expr_str(r, P(e, 0)); text_set_string(r, o, s); o->textMini = -1; return; }
    case K_ACT_STRSET: { o = act_object(r, e); if (!o) return; int t = P(e, 0)->code == 31 ? P(e, 0)->v[0] : ev_expr_int(r, P(e, 0)) - 1; if (text_change(r, o, t)) o->rcChanged = 1; return; }
    case K_ACT_STRNEXT: { o = act_object(r, e); if (!o) return; if (text_change(r, o, o->textMini + 1)) o->rcChanged = 1; return; }
    case K_ACT_EXTSETTEXTCOLOR: { o = act_object(r, e); if (!o) return; int rgb; if (P(e, 0)->code == 22) { int v = ev_expr_int(r, P(e, 0)); rgb = ((v & 255) << 16) | (v & 0xff00) | ((v >> 16) & 255); } else rgb = P(e, 0)->v[0]; o->textColor = rgb; return; }
    // ---- counters
    case K_ACT_CSETVALUE: { o = act_object(r, e); if (!o) return; Value *v = ev_expr(r, P(e, 0)); if (v->type == 1 && o->counter.type == 0) v_set_dbl(&o->counter, v_dbl(&o->counter)); ctr_apply(r, o, v, 0); return; }
    case K_ACT_CADDVALUE: { o = act_object(r, e); if (!o) return; ctr_apply(r, o, ev_expr(r, P(e, 0)), 1); return; }
    case K_ACT_CSUBVALUE: { o = act_object(r, e); if (!o) return; ctr_apply(r, o, ev_expr(r, P(e, 0)), 2); return; }
    case K_ACT_CSETMAX: { o = act_object(r, e); if (!o) return; Value *v = ev_expr(r, P(e, 0)); o->cMaxi = v_int(v); ctr_set(r, o, v_dbl(&o->counter), 1, 0); return; }
    // ---- sound
    case K_ACT_PLAYSAMPLE: { int h = sound_handle(r, P(e, 0)); if (h >= 0 && r->host->play_sound) r->host->play_sound(h, -1, 1, 100); return; }
    case K_ACT_PLAYCHANNEL: { int ch = ev_expr_int(r, P(e, 1)); int h = sound_handle(r, P(e, 0)); if (h >= 0 && r->host->play_sound) r->host->play_sound(h, ch - 1, 1, 100); return; }
    case K_ACT_PLAYLOOPCHANNEL: { int ch = ev_expr_int(r, P(e, 1)); int n = ev_expr_int(r, P(e, 2)); int h = sound_handle(r, P(e, 0)); if (h >= 0 && r->host->play_sound) r->host->play_sound(h, ch - 1, n, 100); return; }
    case K_ACT_STOPCHANNEL: { int ch = ev_expr_int(r, P(e, 0)); if (r->host->stop_channel) r->host->stop_channel(ch - 1); return; }
    case K_ACT_PAUSECHANNEL: { int ch = ev_expr_int(r, P(e, 0)); if (r->host->pause_channel) r->host->pause_channel(ch - 1, 1); return; }
    case K_ACT_RESUMECHANNEL: { int ch = ev_expr_int(r, P(e, 0)); if (r->host->pause_channel) r->host->pause_channel(ch - 1, 0); return; }
    case K_ACT_PAUSEALLCHANNELS: if (r->host->pause_channel) r->host->pause_channel(-1, 1); return;
    case K_ACT_RESUMEALLCHANNELS: if (r->host->pause_channel) r->host->pause_channel(-1, 0); return;
    case K_ACT_STOPSAMPLE: if (r->host->stop_all_sounds) r->host->stop_all_sounds(); return;
    case K_ACT_STOPSPESAMPLE: { int h = sound_handle(r, P(e, 0)); if (h >= 0 && r->host->stop_channel) r->host->stop_channel(-1000 - h); return; }
    case K_ACT_SETCHANNELVOL: { int ch = ev_expr_int(r, P(e, 0)); int v = ev_expr_int(r, P(e, 1)); if (r->host->set_channel_vol) r->host->set_channel_vol(ch - 1, v); return; }
    case K_ACT_SETSAMPLEMAINVOL: { int v = ev_expr_int(r, P(e, 0)); if (r->host->set_main_vol) r->host->set_main_vol(v); return; }
    default: break;
    }
    ev_ext_action(r, g, e);
}
