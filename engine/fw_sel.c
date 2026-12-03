// fw_sel.c - object selection for events (port of CEventProgram evt_* / get_CurrentObject logic).
// Selection model: each ObjInfo has a selection list valid while selEpoch == r->curEpoch.
// If an OI was not touched by the conditions of the current group, "selected" means all objects.
#include "fw_ev.h"

void idl_clear(IdList *l) { l->n = 0; }
void idl_add(IdList *l, int id) { if (l->n >= l->cap) { l->cap = l->cap ? l->cap * 2 : 16; l->ids = realloc(l->ids, l->cap * sizeof(int)); } l->ids[l->n++] = id; }
void idl_free(IdList *l) { free(l->ids); l->ids = NULL; l->n = l->cap = 0; }

// oil members of an oiList (single OI index, or qualifier)
int oiList_members(Run *r, int oiList, int *out, int max) {
    if (oiList == -1) return 0;
    if (oiList >= 0) { if (oiList >= r->nOil) return 0; out[0] = oiList; return 1; }
    int q = oiList & 0x7fff; if (q >= r->nQuals) return 0;
    QualList *ql = &r->quals[q]; int n = 0;
    for (int i = 0; i < ql->n && n < max; i++) out[n++] = ql->oils[i];
    return n;
}

static void all_objects(Run *r, ObjInfo *oi, IdList *out) {
    for (int id = oi->head; id >= 0; ) { Obj *o = r->objs[id]; if (!o) break; idl_add(out, id); id = o->numNext; }
}

void sel_gather(Run *r, int oiList, IdList *out) {
    idl_clear(out);
    int mem[256]; int n = oiList_members(r, oiList, mem, 256);
    for (int i = 0; i < n; i++) {
        ObjInfo *oi = &r->oil[mem[i]];
        if (oi->selEpoch == r->curEpoch) { for (int k = 0; k < oi->nSel; k++) if (r->objs[oi->sel[k]]) idl_add(out, oi->sel[k]); }
        else if (r->conditionsFalse) { oi->selEpoch = r->curEpoch; oi->nSel = 0; }
        else {
            // first touch of this OI in this event: select everything (and remember it)
            IdList tmp = {0}; all_objects(r, oi, &tmp);
            oi->selEpoch = r->curEpoch;
            if (oi->selCap < tmp.n) { oi->selCap = tmp.n + 8; oi->sel = realloc(oi->sel, oi->selCap * sizeof(int)); }
            if (tmp.n) memcpy(oi->sel, tmp.ids, tmp.n * sizeof(int)); oi->nSel = tmp.n;
            for (int k = 0; k < tmp.n; k++) idl_add(out, tmp.ids[k]);
            idl_free(&tmp);
        }
    }
}

void sel_commit(Run *r, int oiList, const int *ids, int n) {
    int mem[256]; int m = oiList_members(r, oiList, mem, 256);
    for (int i = 0; i < m; i++) {
        ObjInfo *oi = &r->oil[mem[i]];
        oi->selEpoch = r->curEpoch; oi->nSel = 0;
        for (int k = 0; k < n; k++) {
            Obj *o = r->objs[ids[k]]; if (!o || o->oil != oi) continue;
            if (oi->nSel >= oi->selCap) { oi->selCap = oi->selCap ? oi->selCap * 2 : 16; oi->sel = realloc(oi->sel, oi->selCap * sizeof(int)); }
            oi->sel[oi->nSel++] = ids[k];
        }
    }
}

void sel_deselect(Run *r, int oiList) { sel_commit(r, oiList, NULL, 0); }

void sel_force_one(Run *r, int oiList, Obj *o) {
    if (oiList != -1) sel_commit(r, oiList, NULL, 0);
    int id = o->number; ObjInfo *oi = o->oil;
    if (oi->selCap < 1) { oi->selCap = 16; oi->sel = realloc(oi->sel, oi->selCap * sizeof(int)); }
    oi->selEpoch = r->curEpoch; oi->nSel = 1; oi->sel[0] = id;
}

// evt_AddCurrentObject: add o to its OI selection for this event
void sel_add_object(Run *r, Obj *o) {
    ObjInfo *oi = o->oil;
    if (oi->selEpoch != r->curEpoch) { oi->selEpoch = r->curEpoch; oi->nSel = 0; }
    for (int i = 0; i < oi->nSel; i++) if (oi->sel[i] == o->number) return;
    if (oi->nSel >= oi->selCap) { oi->selCap = oi->selCap ? oi->selCap * 2 : 16; oi->sel = realloc(oi->sel, oi->selCap * sizeof(int)); }
    oi->sel[oi->nSel++] = o->number;
}

int oil_count(Run *r, int oiList) {
    int mem[256]; int n = oiList_members(r, oiList, mem, 256); int c = 0;
    for (int i = 0; i < n; i++) c += r->oil[mem[i]].nObjects;
    return c;
}

// ---------------------------------------------------------------- action cursor (get_CurrentObject)
typedef struct { int actionCount; int actionLoop; int *list; int n, cap; int pos; } AcState;
static AcState *acStates; static int nAcStates;
static AcState *ac_state(Run *r, int oiList) {
    int idx = oiList >= 0 ? oiList : r->nOil + (oiList & 0x7fff);
    int need = r->nOil + r->nQuals + 1;
    if (nAcStates < need) { acStates = realloc(acStates, need * sizeof(AcState)); memset(acStates + nAcStates, 0, (need - nAcStates) * sizeof(AcState)); nAcStates = need; }
    return &acStates[idx];
}

static Obj *cur_object_raw(Run *r, int oiList, int enablePick, int *repeat) {
    *repeat = 0;
    if (oiList == -1) return NULL;
    AcState *st = ac_state(r, oiList);
    if (st->actionCount != r->actionCount) {
        st->actionCount = r->actionCount; st->actionLoop = r->actionLoopCount;
        // build list
        st->n = 0;
        int mem[256]; int m = oiList_members(r, oiList, mem, 256); int selectedAny = 0;
        for (int i = 0; i < m; i++) {
            ObjInfo *oi = &r->oil[mem[i]];
            if (oi->selEpoch == r->curEpoch) {
                selectedAny = 1;
                for (int k = 0; k < oi->nSel; k++) if (r->objs[oi->sel[k]]) { if (st->n >= st->cap) { st->cap = st->cap ? st->cap * 2 : 16; st->list = realloc(st->list, st->cap * sizeof(int)); } st->list[st->n++] = oi->sel[k]; }
            }
        }
        if (st->n == 0 && selectedAny && enablePick) { st->pos = -1; return NULL; }
        if (st->n == 0) {
            for (int i = 0; i < m; i++) {
                ObjInfo *oi = &r->oil[mem[i]];
                if (oi->selEpoch == r->curEpoch) continue;
                for (int id = oi->head; id >= 0; ) { Obj *o = r->objs[id]; if (!o) break; if (st->n >= st->cap) { st->cap = st->cap ? st->cap * 2 : 16; st->list = realloc(st->list, st->cap * sizeof(int)); } st->list[st->n++] = id; id = o->numNext; }
            }
        }
        if (st->n == 0) { st->pos = -1; return NULL; }
        st->pos = 0; *repeat = st->n > 1;
        return r->objs[st->list[0]];
    }
    if (st->pos < 0) return NULL;
    if (st->actionLoop != r->actionLoopCount) {
        st->actionLoop = r->actionLoopCount;
        if (st->pos < st->n - 1) st->pos++;
        *repeat = st->pos < st->n - 1;
        return r->objs[st->list[st->pos]];
    }
    *repeat = st->pos < st->n - 1;
    return r->objs[st->list[st->pos]];
}

Obj *cur_object(Run *r, int oiList, int enablePick, int *repeat) {
    Obj *o = cur_object_raw(r, oiList, enablePick, repeat);
    if (!o) return o;
    // the cached cursor list may hold slot ids that were destroyed and reused by another object type: validate membership, else rebuild
    int mem[256]; int m = oiList_members(r, oiList, mem, 256);
    for (int i = 0; i < m; i++) if (o->oil == &r->oil[mem[i]]) return o;
    ac_state(r, oiList)->actionCount = -1;
    o = cur_object_raw(r, oiList, enablePick, repeat);
    if (!o) return NULL;
    for (int i = 0; i < m; i++) if (o->oil == &r->oil[mem[i]]) return o;
    return NULL;
}

Obj *act_object(Run *r, Event *e) {
    e->flags &= ~16;
    int repeat = 0;
    Obj *o = cur_object(r, e->oiList, 1, &repeat);
    if (o) { if (repeat) { e->flags |= 1; r->actionLoop = 1; } return o; }
    e->flags |= 16;
    return NULL;
}

// objects referenced by expressions
Obj *ev_expr_object(Run *r, int oiList) {
    if (oiList == -1) return NULL;
    if (r->actionOn) { int rep; return cur_object(r, oiList, 0, &rep); }
    int mem[256]; int m = oiList_members(r, oiList, mem, 256);
    for (int i = 0; i < m; i++) {                                   // first selected
        ObjInfo *oi = &r->oil[mem[i]];
        if (oi->selEpoch == r->curEpoch && oi->nSel > 0) { for (int k = 0; k < oi->nSel; k++) if (r->objs[oi->sel[k]]) return r->objs[oi->sel[k]]; }
    }
    for (int i = 0; i < m; i++) {                                   // else first object
        ObjInfo *oi = &r->oil[mem[i]]; if (oi->head >= 0) return r->objs[oi->head];
    }
    return NULL;
}
int ev_count_objects(Run *r, int oiList) { return oil_count(r, oiList); }
