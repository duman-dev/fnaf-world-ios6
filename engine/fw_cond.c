// fw_cond.c - conditions (ports of the Conditions/*.java classes used by FNaF World).
#include "fw_ev.h"
#include "fw_codes.h"

#define P(e, i) (&(e)->params[i])
extern int col_obj_obj(Run *r, Obj *a, int ax, int ay, Obj *b);
extern int col_background(Run *r, Obj *o, int x, int y);
extern int col_point_in_obj(Run *r, Obj *o, int px, int py);
void ev_restore_selection(Run *r, Param *p);

static int global_cmp(Run *r, Event *e, int op) {         // CND_COMPAREGINT_xx
    Value *g = ev_global_value(r, P(e, 0)->v[0]);
    int v = ev_expr_int(r, P(e, 1));
    if (g->type == 1) { double d = g->d; switch (op) { case 0: return d == v; case 1: return d != v; case 2: return d <= v; case 3: return d < v; case 4: return d >= v; default: return d > v; } }
    int a = v_int(g);
    switch (op) { case 0: return a == v; case 1: return a != v; case 2: return a <= v; case 3: return a < v; case 4: return a >= v; default: return a > v; }
}

// generic "filter selected objects with a predicate"
static int mv_eval(Run *r, Param *p, Obj *o, int noGlobal) {
    if (!(o->oeFlags & 256)) return 0;
    if (FWENV("FWMV") && r->curGroupIdx == atoi(FWENV("FWMV"))) fprintf(stderr, "MVEVAL G%d %s valFlags=%#x mask=%#x want=%#x nmv=%d\n", r->curGroupIdx, o->def->name, o->valFlags, p->v[1], p->v[2], p->nmv);
    if (p->v[1] != 0 && (o->valFlags & p->v[1]) != p->v[2]) return 0;
    for (int i = 0; i < p->nmv; i++) {
        struct MultiVar *m = &p->mv[i]; Value *v;
        if (m->global && !noGlobal) v = ev_global_value(r, m->index);
        else { if (m->index >= o->nVals) { int nn = m->index + 10; o->vals = realloc(o->vals, nn * sizeof(Value)); memset(o->vals + o->nVals, 0, (nn - o->nVals) * sizeof(Value)); o->nVals = nn; } v = &o->vals[m->index]; }
        Value rhs = {0}; if (m->isDouble) v_set_dbl(&rhs, m->dval); else v_set_int(&rhs, m->ival);
        int ok = v_cmp(v, &rhs, m->op); if (FWENV("FWMV") && r->curGroupIdx == atoi(FWENV("FWMV"))) fprintf(stderr, "  MV idx=%d global=%d op=%d rhs=%d lhs=%d ok=%d\n", m->index, m->global, m->op, v_int(&rhs), v_int(v), ok); if (!ok) return 0;
    }
    return 1;
}
typedef int (*Pred)(Run *r, Obj *o, Event *e, int value, double dvalue, int comp);

static int eva_filter(Run *r, Event *e, Pred pred, int mode /*0 none,1 int expr,2 double expr*/) {
    IdList sel = {0}; sel_gather(r, e->oiList, &sel);
    if (sel.n == 0) { idl_free(&sel); return 0; }
    int comp = mode && e->nparams ? P(e, 0)->cmp : 0;
    int value = 0; double dv = 0;
    int constant = (e->flags2 & 32) != 0;
    if (mode && constant) { if (mode == 1) value = ev_expr_int(r, P(e, 0)); else dv = ev_expr_dbl(r, P(e, 0)); }
    IdList keep = {0};
    for (int i = 0; i < sel.n; i++) {
        Obj *o = r->objs[sel.ids[i]]; if (!o) continue;
        if (mode && !constant) { if (mode == 1) value = ev_expr_int(r, P(e, 0)); else dv = ev_expr_dbl(r, P(e, 0)); }
        if (pred(r, o, e, value, dv, comp)) idl_add(&keep, sel.ids[i]);
    }
    sel_commit(r, e->oiList, keep.ids, keep.n);
    int ok = keep.n != 0;
    idl_free(&sel); idl_free(&keep);
    return ok;
}

static int p_x(Run *r, Obj *o, Event *e, int v, double d, int c) { return cmp_int(o->x, v, c); }
static int p_y(Run *r, Obj *o, Event *e, int v, double d, int c) { return cmp_int(o->y, v, c); }
static int p_speed(Run *r, Obj *o, Event *e, int v, double d, int c) { return cmp_int(o->rcSpeed, v, c); }
static int p_layer(Run *r, Obj *o, Event *e, int v, double d, int c) { return cmp_int(o->layer + 1, v, c); }
static int p_fixed(Run *r, Obj *o, Event *e, int v, double d, int c) { return cmp_int((o->creationId << 16) | (o->number & 0xffff), v, c); }
static int p_instance(Run *r, Obj *o, Event *e, int v, double d, int c) { return cmp_int(ev_instance_value(r, o), v, c); }
static int p_flagset(Run *r, Obj *o, Event *e, int v, double d, int c) { return (o->oeFlags & 256) && ((o->valFlags >> (v & 31)) & 1); }
static int p_flagreset(Run *r, Obj *o, Event *e, int v, double d, int c) { return !((o->oeFlags & 256) && ((o->valFlags >> (v & 31)) & 1)); }
static int p_angle(Run *r, Obj *o, Event *e, int v, double d, int c) {
    float a = o->rcAngle, b = (float)d;
    switch (c) { case 0: return a == b; case 1: return a != b; case 2: return a <= b; case 3: return a < b; case 4: return a >= b; default: return a > b; }
}
static int p_shown(Run *r, Obj *o, Event *e, int v, double d, int c) { return o->hasSpr ? !(o->rsFlags & RS_HIDDEN) : 1; }
static int p_hidden(Run *r, Obj *o, Event *e, int v, double d, int c) { return o->hasSpr ? (o->rsFlags & RS_HIDDEN) != 0 : 0; }
static int p_stopped(Run *r, Obj *o, Event *e, int v, double d, int c) { return o->rcSpeed == 0 ? NEG_TRUE(e) : NEG_FALSE(e); }
static int g_first_flag;
static int p_animend(Run *r, Obj *o, Event *e, int v, double d, int c) { if (g_first_flag) return o->evAnimEnd == r->loopCount && o->evAnimEndAnim == v; return o->hasAni && v == o->raAnimOn && o->raAnimNumFrames == 0; }
static int p_animplaying(Run *r, Obj *o, Event *e, int v, double d, int c) { if (!o->hasAni || v != o->raAnimOn) return NEG_FALSE(e); return o->raAnimNumFrames != 0 ? NEG_TRUE(e) : NEG_FALSE(e); }
static int p_facing(Run *r, Obj *o, Event *e, int v, double d, int c) { return o->rcDir == (v & 31) ? NEG_TRUE(e) : NEG_FALSE(e); }
static int p_nearborders(Run *r, Obj *o, Event *e, int bord, double d, int c) {
    int xw = r->winX + bord, x = o->x - o->imgHX;
    if (x <= xw) return NEG_TRUE(e);
    if (x + o->imgW >= r->winX + r->winW - bord) return NEG_TRUE(e);
    int yw = r->winY + bord, y = o->y - o->imgHY;
    if (y <= yw) return NEG_TRUE(e);
    return y + o->imgH >= r->winY + r->winH - bord ? NEG_TRUE(e) : NEG_FALSE(e);
}
static int p_colback(Run *r, Obj *o, Event *e, int v, double d, int c) {
    int ax = o->x, ay = o->y; if (e->nparams >= 2) { ax = ev_expr_int(r, P(e, 0)); ay = ev_expr_int(r, P(e, 1)); }   // test at (x,y)
    int hit = col_background(r, o, ax, ay);
    if (!hit && e->nparams >= 2) {          // playfield border blocks - but only for objects that are inside it now (things flying in from off-screen must not be stopped)
        int cx0 = o->x - o->imgHX, cy0 = o->y - o->imgHY, inside = cx0 >= 0 && cy0 >= 0 && cx0 + o->imgW <= r->levelW && cy0 + o->imgH <= r->levelH;
        int x0 = ax - o->imgHX, y0 = ay - o->imgHY;
        if (inside && (x0 < 0 || y0 < 0 || x0 + o->imgW > r->levelW || y0 + o->imgH > r->levelH)) hit = 1; }
    return hit ? NEG_TRUE(e) : NEG_FALSE(e); }
static int p_outplayfield(Run *r, Obj *o, Event *e, int v, double d, int c) {
    int x0 = o->x - o->imgHX, y0 = o->y - o->imgHY, out = 0;
    if (x0 < 0) out |= 1; if (y0 < 0) out |= 4; if (x0 + o->imgW > r->levelW) out |= 2; if (y0 + o->imgH > r->levelH) out |= 8;
    return out ? NEG_TRUE(e) : NEG_FALSE(e);
}
static int p_pathnode(Run *r, Obj *o, Event *e, int v, double d, int c) { if (o->rcMovementType != 5) return 0; int m = mvt_get_mark(o, e->code >> 16 == (int16_t)((-1376256) >> 16) ? 2 : 1); return m != 0 && m == r->loopCount; }

static int obj_matches_oi(Run *r, int oiHandle, int oiList, Obj *o) {   // does object o belong to (oi,oiList)?
    if (oiList >= 0) return o->oil->index == oiList;
    if (oiList == -1) return 0;
    int mem[256]; int n = oiList_members(r, oiList, mem, 256);
    for (int i = 0; i < n; i++) if (mem[i] == o->oil->index) return 1;
    return 0;
}

// EXTISCOLLIDING: objects in oiList (selected) overlapping any object of the OBJECT param
static int is_colliding(Run *r, Event *e) {
    if (r->conditionsFalse) { IdList t = {0}; sel_gather(r, e->oiList, &t); idl_free(&t); sel_deselect(r, P(e, 0)->v[0]); return 0; }
    int negate = (e->flags2 & 1) != 0;
    IdList sel = {0}; sel_gather(r, e->oiList, &sel);
    if (sel.n == 0) { idl_free(&sel); return negate; }
    IdList other = {0}; sel_gather(r, P(e, 0)->v[0], &other);          // other side objects (only those still selected)
    IdList keep1 = {0}, keep2 = {0};
    for (int i = 0; i < sel.n; i++) {
        Obj *a = r->objs[sel.ids[i]]; if (!a) continue;
        int ax = a->x, ay = a->y; if (e->nparams >= 3) { ax = ev_expr_int(r, P(e, 1)); ay = ev_expr_int(r, P(e, 2)); }
        int hit = 0;
        for (int j = 0; j < other.n; j++) {
            Obj *b = r->objs[other.ids[j]]; if (!b || b == a) continue;
            if (b->flags & HOF_DESTROYED) continue;
            if (col_obj_obj(r, a, ax, ay, b)) {
                hit = 1;
                int dup = 0; for (int k = 0; k < keep2.n; k++) if (keep2.ids[k] == other.ids[j]) { dup = 1; break; }
                if (!dup) idl_add(&keep2, other.ids[j]);
            }
        }
        if (negate ? !hit : hit) idl_add(&keep1, sel.ids[i]);
    }
    int ok = keep1.n != 0;
    sel_commit(r, e->oiList, keep1.ids, keep1.n);
    if (!negate) sel_commit(r, P(e, 0)->v[0], keep2.ids, keep2.n);
    idl_free(&sel); idl_free(&other); idl_free(&keep1); idl_free(&keep2);
    return ok;
}

static Obj *rand_pick(Run *r, int oiList, int idx) {
    IdList all = {0}; int mem[256]; int m = oiList_members(r, oiList, mem, 256);
    for (int i = 0; i < m; i++) for (int id = r->oil[mem[i]].head; id >= 0; id = r->objs[id]->numNext) idl_add(&all, id);
    Obj *o = idx >= 0 && idx < all.n ? r->objs[all.ids[idx]] : NULL; int n = all.n; idl_free(&all); (void)n; return o;
}

static int pick_by_value(Run *r, Event *e, int wantMax) {
    IdList sel = {0}; sel_gather(r, e->oiList, &sel);
    if (sel.n == 0) { idl_free(&sel); return 0; }
    IdList best = {0}; Value bv = {0};
    for (int i = 0; i < sel.n; i++) {
        Obj *o = r->objs[sel.ids[i]]; if (!o || (o->flags & HOF_DESTROYED)) continue;
        // evaluate expression with this object as the only selection of its OI
        ObjInfo *oi = o->oil; int se = oi->selEpoch, sn = oi->nSel; int *ssel = oi->sel; int scap = oi->selCap;
        int one = o->number; oi->selEpoch = r->curEpoch; oi->sel = &one; oi->nSel = 1; oi->selCap = 1;
        Value *v = ev_expr(r, P(e, 0)); Value cur = {0}; v_set(&cur, v);
        oi->selEpoch = se; oi->sel = ssel; oi->nSel = sn; oi->selCap = scap;
        if (best.n == 0) { v_set(&bv, &cur); idl_add(&best, sel.ids[i]); }
        else if (v_cmp(&cur, &bv, wantMax ? 4 : 2)) {
            if (v_cmp(&cur, &bv, 0)) idl_add(&best, sel.ids[i]); else { v_set(&bv, &cur); idl_clear(&best); idl_add(&best, sel.ids[i]); }
        }
        v_clear(&cur);
    }
    v_clear(&bv);
    int ok = best.n != 0;
    if (ok) sel_commit(r, e->oiList, best.ids, best.n);
    idl_free(&sel); idl_free(&best);
    return ok;
}

// objects under the mouse at the moment of the click (Fusion resolves click events before the groups run)
void ev_click_snapshot(Run *r) {
    r->nClickHits = 0; int mx = r->mouseX + r->winX, my = r->mouseY + r->winY;
    for (int i = 0; i < r->maxObjs; i++) {
        Obj *o = r->objs[i]; if (!o) continue;
        if (o->hasSpr && (o->rsFlags & RS_HIDDEN)) continue;
        if (!col_point_in_obj(r, o, mx, my)) continue;
        if (r->nClickHits >= r->capClickHits) { r->capClickHits = r->capClickHits ? r->capClickHits * 2 : 64; r->clickHits = realloc(r->clickHits, r->capClickHits * sizeof(int)); }
        r->clickHits[r->nClickHits++] = i;
    }
}
static int click_on_objects(Run *r, int oiList) {
    IdList sel = {0}; sel_gather(r, oiList, &sel); IdList keep = {0};
    for (int i = 0; i < sel.n; i++) for (int k = 0; k < r->nClickHits; k++) if (r->clickHits[k] == sel.ids[i]) { idl_add(&keep, sel.ids[i]); break; }
    sel_commit(r, oiList, keep.ids, keep.n);
    int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok;
}
static int mouse_on_objects(Run *r, int oiList, int negate) {
    IdList sel = {0}; sel_gather(r, oiList, &sel);
    IdList keep = {0};
    for (int i = 0; i < sel.n; i++) {
        Obj *o = r->objs[sel.ids[i]]; if (!o) continue;
        int mx = r->mouseX + r->winX, my = r->mouseY + r->winY;
        int under = !(o->hasSpr && (o->rsFlags & RS_HIDDEN)) && col_point_in_obj(r, o, mx, my);
        if (negate ? !under : under) idl_add(&keep, sel.ids[i]);
    }
    sel_commit(r, oiList, keep.ids, keep.n);
    int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok;
}

static int cond_key(Run *r, Event *e, int needEdge) {
    int vk = P(e, 0)->v[0] & 0xff;
    if (!r->keys[vk]) return NEG_FALSE(e);
    if (needEdge) {
        Group *g = r->curGroup; int inh = g->inhibit; g->inhibit = r->loopCount;
        if (r->loopCount == inh || r->loopCount - 1 == inh) return NEG_FALSE(e);
    }
    return NEG_TRUE(e);
}

int ev_cond(Run *r, Group *g, Event *e, int first) {
    int k = cnd_class(e->code); g_first_flag = first;
    switch (k) {
    case K_CND_ALWAYS: return 1;
    case K_CND_NEVER: case K_CND_GROUP: case K_CND_ENDGROUP: case K_CND_OR: case K_CND_ORLOGICAL: return 0;
    case K_CND_START: return r->loopCount <= 2;
    case K_CND_END: return r->inQuitEvents;
    case K_CND_QUITAPPLICATION: return r->inQuitEvents && r->loopQuit == -2;
    case K_CND_STARTCHILDEVENT: ev_restore_selection(r, P(e, 0)); return NEG_TRUE(e);
    case K_CND_ONCE: if (g->flags & EVG_ONCE) return 0; g->flags |= EVG_ONCE; return 1;
    case K_CND_NOTALWAYS: {
        if (g->flags & EVG_NOTALWAYS) return 1;
        if (g->flags & EVG_NOMORE) return 0;
        g->inhibit = -2; g->flags |= EVG_NOTALWAYS; return 1; }
    case K_CND_NOMORE: {
        if (g->flags & EVG_NOMORE) { if (P(e, 0)->code == 22) g->inhibit = ev_expr_int(r, P(e, 0)) / 10; return 1; }
        if (g->flags & 6) return 0;
        g->inhibit = (P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]) / 10; g->inhibitCpt = 0; g->flags |= EVG_NOMORE; return 1; }
    case K_CND_COMPARE: { Value a = {0}; v_set(&a, ev_expr(r, P(e, 0))); Value *b = ev_expr(r, P(e, 1)); int rv = v_cmp(&a, b, P(e, 1)->cmp); v_clear(&a); return rv; }
    case K_CND_COMPAREGINT_EQ: return global_cmp(r, e, 0);
    case K_CND_COMPAREGINT_NE: return global_cmp(r, e, 1);
    case K_CND_COMPAREGINT_LE: return global_cmp(r, e, 2);
    case K_CND_COMPAREGINT_LT: return global_cmp(r, e, 3);
    case K_CND_COMPAREGINT_GE: return global_cmp(r, e, 4);
    case K_CND_COMPAREGINT_GT: return global_cmp(r, e, 5);
    case K_CND_COMPAREGSTRING: {
        int num = P(e, 0)->code == 59 ? ev_expr_int(r, P(e, 0)) - 1 : P(e, 0)->v[0];
        const char *s = ev_global_string(r, num); Value *v = ev_expr(r, P(e, 1));
        Value a = {0}; v_set_str(&a, s); int rv = v_cmp(&a, v, P(e, 1)->cmp); v_clear(&a); return rv; }
    case K_CND_RUNNINGAS: { int num = P(e, 0)->code == 67 ? P(e, 0)->v[0] : ev_expr_int(r, P(e, 0)); return num == 3 ? NEG_TRUE(e) : NEG_FALSE(e); }
    case K_CND_KBPRESSKEY: return cond_key(r, e, 1);
    case K_CND_KBKEYDEPRESSED: case K_CND_MKEYDEPRESSED: return cond_key(r, e, 0);
    case K_CND_ANYKEY: return r->anyKeyThisLoop;
    case K_CND_TIMEREQUALS: {
        int time = P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0];
        Param *p2 = P(e, 1);
        if ((int)r->timer < time) return 0;
        if (p2->v[0] == r->loopCount) { p2->v[0] = r->loopCount + 1; return 0; }
        p2->v[0] = r->loopCount + 1; return 1; }
    case K_CND_TIMERSUP: { int t = P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; return (int)r->timer > t; }
    case K_CND_TIMERINF: { int t = P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; return (int)r->timer <= t; }
    case K_CND_EVERY2: {
        Param *p2 = P(e, 1);
        if (p2->state == 0) { p2->v[0] = P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; p2->state = -1; return 0; }
        p2->v[0] -= r->timerDelta;
        if (p2->v[0] <= 0) { p2->v[0] += P(e, 0)->code == 22 ? ev_expr_int(r, P(e, 0)) : P(e, 0)->v[0]; return 1; }
        return 0; }
    case K_CND_SPCHANNELPAUSED: { int ch = ev_expr_int(r, P(e, 0)); return (r->host->channel_paused && r->host->channel_paused(ch - 1)) ? NEG_TRUE(e) : NEG_FALSE(e); }
    case K_CND_NOSPCHANNELPLAYING: { int ch = ev_expr_int(r, P(e, 0)); return !(r->host->channel_playing && r->host->channel_playing(ch - 1)) ? NEG_TRUE(e) : NEG_FALSE(e); }
    case K_CND_NOSPSAMPLAYING: {
        int h = P(e, 0)->code == 45 ? ev_sound_by_name(r, ev_expr_str(r, P(e, 0))) : P(e, 0)->v[0];
        int playing = h >= 0 && r->host->channel_playing && r->host->channel_playing(-1000 - h);
        return !playing ? NEG_TRUE(e) : NEG_FALSE(e); }
    case K_CND_ONLOOP: {
        if (!r->curLoopName) return 0;
        char *nm = strdup(ev_expr_str(r, P(e, 0))); for (char *p = nm; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
        int eq = !strcmp(nm, r->curLoopName); free(nm); return eq; }
    case K_CND_ONEVENT: { if (!r->curParamStr) return 0; const char *s = ev_expr_str(r, P(e, 0)); return !strcasecmp(s, r->curParamStr); }
    case K_CND_GROUPACTIVATED: { int gi = P(e, 0)->v[1]; if (gi < 0 || gi >= r->ev->nGroups) return NEG_FALSE(e); return (r->ev->groups[gi].flags & EVG_INACTIVE) ? NEG_FALSE(e) : NEG_TRUE(e); }
    case K_CND_MCLICKONOBJECT: {
        if (!r->mouseClicked) return 0;
        { int want = P(e, 0)->v[0]; if (want & 256) { if (!r->mouseDouble) return 0; want &= ~256; } if (r->rh2CurrentClick != want) return 0; }
        return click_on_objects(r, P(e, 1)->v[0]); }
    case K_CND_MONOBJECT: return mouse_on_objects(r, P(e, 0)->v[0], (e->flags2 & 1) != 0);
    case K_CND_CCOUNTER: {
        IdList sel = {0}; sel_gather(r, e->oiList, &sel); IdList keep = {0};
        for (int i = 0; i < sel.n; i++) { Obj *o = r->objs[sel.ids[i]]; if (!o) continue; Value *v = ev_expr(r, P(e, 0)); if (v_cmp(&o->counter, v, P(e, 0)->cmp)) idl_add(&keep, sel.ids[i]); }
        sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok; }
    // ---- object conditions
    case K_CND_EXTCMPX: return eva_filter(r, e, p_x, 1);
    case K_CND_EXTCMPY: return eva_filter(r, e, p_y, 1);
    case K_CND_EXTCMPSPEED: return eva_filter(r, e, p_speed, 1);
    case K_CND_EXTCMPLAYER: return eva_filter(r, e, p_layer, 1);
    case K_CND_EXTCMPVARFIXED: return eva_filter(r, e, p_fixed, 1);
    case K_CND_EXTCMPINSTANCEDATA: return eva_filter(r, e, p_instance, 1);
    case K_CND_EXTFLAGSET:
        if (P(e, 0)->code == 68) {
            IdList sel = {0}; sel_gather(r, e->oiList, &sel); IdList keep = {0};
            for (int i = 0; i < sel.n; i++) { Obj *o = r->objs[sel.ids[i]]; if (o && mv_eval(r, P(e, 0), o, 1)) idl_add(&keep, sel.ids[i]); }
            sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok;
        }
        return eva_filter(r, e, p_flagset, 1);
    case K_CND_EXTFLAGRESET: return eva_filter(r, e, p_flagreset, 1);
    case K_CND_CMPANGLE: return eva_filter(r, e, p_angle, 2);
    case K_CND_EXTSHOWN: return eva_filter(r, e, p_shown, 0);
    case K_CND_EXTHIDDEN: return eva_filter(r, e, p_hidden, 0);
    case K_CND_EXTSTOPPED: return eva_filter(r, e, p_stopped, 0);
    case K_CND_EXTISCOLBACK: return eva_filter(r, e, p_colback, 0);
    case K_CND_EXTCOLBACK: return eva_filter(r, e, p_colback, 0);
    case K_CND_EXTOUTPLAYFIELD: return eva_filter(r, e, p_outplayfield, 0);
    case K_CND_EXTPATHNODE: case K_CND_EXTENDPATH: return eva_filter(r, e, p_pathnode, 0);
    case K_CND_EXTNEARBORDERS: return eva_filter(r, e, p_nearborders, 1);
    case K_CND_EXTFACING: {
        if (P(e, 0)->code == 29) {
            int mask = P(e, 0)->v[0];
            IdList sel = {0}; sel_gather(r, e->oiList, &sel); IdList keep = {0};
            for (int i = 0; i < sel.n; i++) { Obj *o = r->objs[sel.ids[i]]; if (!o) continue; int hit = 0; for (int d = 0; d < 32; d++) if (((1 << d) & mask) && o->rcDir == d) hit = 1; if (hit ? NEG_TRUE(e) : NEG_FALSE(e)) idl_add(&keep, sel.ids[i]); }
            sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok;
        }
        return eva_filter(r, e, p_facing, 1); }
    case K_CND_EXTANIMENDOF:
        if (P(e, 0)->code == 10) {
            IdList sel = {0}; sel_gather(r, e->oiList, &sel); IdList keep = {0};
            for (int i = 0; i < sel.n; i++) { Obj *o = r->objs[sel.ids[i]]; if (o && o->hasAni && (g_first_flag ? (o->evAnimEnd == r->loopCount && o->evAnimEndAnim == P(e, 0)->v[0]) : (P(e, 0)->v[0] == o->raAnimOn && o->raAnimNumFrames == 0))) idl_add(&keep, sel.ids[i]); }
            sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok;
        }
        return eva_filter(r, e, p_animend, 1);
    case K_CND_EXTANIMPLAYING:
        if (P(e, 0)->code == 10) {
            IdList sel = {0}; sel_gather(r, e->oiList, &sel); IdList keep = {0};
            for (int i = 0; i < sel.n; i++) { Obj *o = r->objs[sel.ids[i]]; if (!o || !o->hasAni) continue; int pl = (P(e, 0)->v[0] == o->raAnimOn) && o->raAnimNumFrames != 0; if (pl ? NEG_TRUE(e) : NEG_FALSE(e)) idl_add(&keep, sel.ids[i]); }
            sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok;
        }
        return eva_filter(r, e, p_animplaying, 1);
    case K_CND_EXTCMPVARINT: case K_CND_EXTCMPVAR: {
        IdList sel = {0}; sel_gather(r, e->oiList, &sel); if (sel.n == 0) { idl_free(&sel); return 0; }
        IdList keep = {0}; Param *pn = P(e, 0), *pv = P(e, 1);
        Value rhs = {0}; int constant = (e->flags2 & 32) != 0 || k == K_CND_EXTCMPVARINT;
        if (constant) v_set(&rhs, ev_expr(r, pv));
        for (int i = 0; i < sel.n; i++) {
            Obj *o = r->objs[sel.ids[i]]; if (!o) continue;
            int num = pn->code == 53 ? ev_expr_int(r, pn) : pn->v[0];
            if (num < 0 || !(o->oeFlags & 256)) continue;
            Value *lhs = num < o->nVals ? &o->vals[num] : &(Value){0, 0, 0, NULL};
            if (!constant) { v_clear(&rhs); v_set(&rhs, ev_expr(r, pv)); }
            if (FWENV("FWVAR") && r->curGroupIdx == atoi(FWENV("FWVAR"))) fprintf(stderr, "VARCND G%d %s#%d var%d lhs=%d rhs=%d cmp=%d (k=%d)\n", r->curGroupIdx, o->def->name, o->number, num, v_int(lhs), v_int(&rhs), pv->cmp, k);
            if (v_cmp(lhs, &rhs, pv->cmp)) idl_add(&keep, sel.ids[i]);
        }
        v_clear(&rhs);
        sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok; }
    case K_CND_EXTNUMOFOBJECT: {
        int count = oil_count(r, e->oiList); int v = ev_expr_int(r, P(e, 0)); return cmp_int(count, v, P(e, 0)->cmp); }
    case K_CND_EXTISCOLLIDING: case K_CND_EXTCOLLISION: return is_colliding(r, e);
    case K_CND_EXTCHOOSE: {
        IdList sel = {0}; sel_gather(r, e->oiList, &sel);              // random pick among the currently selected objects
        if (sel.n == 0) { idl_free(&sel); return 0; }
        int rnd = run_random(r, sel.n); Obj *o = r->objs[sel.ids[rnd < sel.n ? rnd : 0]]; idl_free(&sel); if (!o) return 0;
        if (e->nparams > 0 && P(e, 0)->code == 68 && !mv_eval(r, P(e, 0), o, 0)) return 0;
        sel_force_one(r, e->oiList, o); return 1; }
    case K_CND_EXTPICKCLOSEST: {
        IdList sel = {0}; sel_gather(r, e->oiList, &sel); if (sel.n == 0) { idl_free(&sel); return 0; }
        IdList others = {0}; sel_gather(r, P(e, 0)->v[0], &others);
        IdList best = {0}; double md = 0;
        for (int i = 0; i < sel.n; i++) { Obj *a = r->objs[sel.ids[i]]; if (!a) continue;
            for (int j = 0; j < others.n; j++) { Obj *b = r->objs[others.ids[j]]; if (!b || b == a) continue;
                double d = (double)(b->x - a->x) * (b->x - a->x) + (double)(b->y - a->y) * (b->y - a->y);
                if (best.n == 0) { md = d; idl_add(&best, sel.ids[i]); } else if (d <= md) { if (d == md) idl_add(&best, sel.ids[i]); else { md = d; idl_clear(&best); idl_add(&best, sel.ids[i]); } } } }
        int ok = best.n != 0; if (ok) sel_commit(r, e->oiList, best.ids, best.n);
        idl_free(&sel); idl_free(&others); idl_free(&best); return ok; }
    case K_CND_EXTPICKMAXVALUE: return pick_by_value(r, e, 1);
    case K_CND_EXTPICKMINVALUE: return pick_by_value(r, e, 0);
    case K_CND_EXTCOMPARE: {
        IdList sel = {0}; sel_gather(r, e->oiList, &sel); if (sel.n == 0) { idl_free(&sel); return 0; }
        IdList keep = {0};
        for (int i = 0; i < sel.n; i++) {
            Obj *o = r->objs[sel.ids[i]]; if (!o) continue;
            ObjInfo *oi = o->oil; int se = oi->selEpoch, sn = oi->nSel; int *ssel = oi->sel; int scap = oi->selCap; int one = o->number;
            oi->selEpoch = r->curEpoch; oi->sel = &one; oi->nSel = 1; oi->selCap = 1;
            Value a = {0}; v_set(&a, ev_expr(r, P(e, 0))); Value *b = ev_expr(r, P(e, 1)); int ok = v_cmp(&a, b, P(e, 1)->cmp); v_clear(&a);
            oi->selEpoch = se; oi->sel = ssel; oi->nSel = sn; oi->selCap = scap;
            if (ok) idl_add(&keep, sel.ids[i]);
        }
        sel_commit(r, e->oiList, keep.ids, keep.n); int ok = keep.n != 0; idl_free(&sel); idl_free(&keep); return ok; }
    case K_CND_EXTONLOOP: {
        return ev_foreach_cond(r, e); }
    default: break;
    }
    return ev_ext_condition(r, g, e);
}

int mv_eval_pub(Run *r, Param *p, Obj *o) { return mv_eval(r, p, o, 0); }
