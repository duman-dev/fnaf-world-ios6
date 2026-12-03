// fw_events.c - event program execution: groups, OR logic, child events, fast loops, timers, group (de)activation.
#include "fw_ev.h"
#include "fw_codes.h"
void ev_exec_children_fwd(void);

#define CODE_NEVER_A (-65537)
#define CODE_NEVER_B (-2686977)
#define CODE_GROUP (-589825)
#define CODE_ENDGROUP (-655361)
#define CODE_OR (-1507329)
#define CODE_ORLOGICAL (-1572865)
#define CODE_ONLOOP (-983041)

static int is_never(const Event *e) { return e->code == CODE_NEVER_A || e->code == CODE_NEVER_B; }

Value *ev_global_value(Run *r, int n) { static Value zero; if (n < 0) return &zero; if (n >= r->nGvals) { r->gvals = realloc(r->gvals, (n + 8) * sizeof(Value)); memset(r->gvals + r->nGvals, 0, (n + 8 - r->nGvals) * sizeof(Value)); r->nGvals = n + 8; } return &r->gvals[n]; }
const char *ev_global_string(Run *r, int n) { if (n < 0 || n >= r->nGstrs) return ""; return r->gstrs[n] ? r->gstrs[n] : ""; }
int ev_frame_number(Run *r) { return r->frameIndex + 1; }
int ev_instance_value(Run *r, Obj *o) { if (!o || o->hfii == -1) return 0; for (int i = 0; i < r->frame->nLOs; i++) if (r->frame->los[i].handle == o->hfii) return r->frame->los[i].value; return 0; }
int mvt_num(Obj *o);

// ---------------------------------------------------------------- program preparation (CEventProgram.prepareProgram)
#define DEFMASK 0xA1C0

static int inactive_group(Run *r, int evg) {
    EventProg *ep = r->ev; Group *g = &ep->groups[evg];
    g->flags &= DEFMASK; g->flags |= EVG_INACTIVE;
    evg++;
    for (;;) {
        if (evg >= ep->nGroups) return evg;
        Group *q = &ep->groups[evg];
        q->flags &= DEFMASK; q->flags |= EVG_INACTIVE;
        int code = q->nCond ? q->ev[0].code : 0;
        if (code == CODE_ENDGROUP) return evg + 1;
        if (code == CODE_GROUP) { q->ev[0].params[0].v[0] |= 4; evg = inactive_group(r, evg); continue; }
        evg++;
    }
}

int ev_map_oi(Run *r, int oi, int type) {            // OI handle (or qualifier id) -> frame oiList index
    if (oi == -1) return -1;
    if (oi & 0x8000) {
        EventProg *ep = r->ev; int first = -1;
        for (int q = 0; q < ep->nQualifiers; q++) if ((int16_t)ep->qualifiers[q].oi == (int16_t)oi) { if (first < 0) first = q; if (type < 0 || ep->qualifiers[q].type == type) return (int16_t)(0x8000 | q); }
        return first >= 0 ? (int16_t)(0x8000 | first) : -1;
    }
    if (oi < 0 || oi >= r->game->oiMaxHandle) return -1;
    return r->oiToOil[oi];
}

static void relocate(Run *r, Event *e) {
    int type = (e->code & 0xffff); if (type > 0x7fff) type = -1; if (type < 2) type = -1;
    e->oiList = (int16_t)ev_map_oi(r, e->oi, type);
    for (int pi = 0; pi < e->nparams; pi++) {
        Param *p = &e->params[pi];
        switch (p->code) {
        case 1: p->v[0] = ev_map_oi(r, p->v[1], p->v[2] >= 2 ? p->v[2] : -1); break;
        case 9: case 21: case 16: case 18: p->v[8] = ev_map_oi(r, p->v[0], p->v[7] >= 2 ? p->v[7] : -1); break;
        case 69: for (int n = 0; n < p->nois; n++) p->ois[n * 2 + 1] = (int16_t)ev_map_oi(r, p->ois[n * 2], -1); break;
        default: break;
        }
    }
}

void ev_prepare(Run *r) {
    EventProg *ep = r->ev;
    for (int i = 0; i < ep->nGroups; i++) for (int k = 0; k < ep->groups[i].nCond + ep->groups[i].nAct; k++) relocate(r, &ep->groups[i].ev[k]);
    for (int i = 0; i < ep->nGroups; i++) {
        Group *g = &ep->groups[i]; g->flags &= DEFMASK; g->inhibit = 0; g->inhibitCpt = 0; g->started = 0;
        if (g->nCond && g->ev[0].code == CODE_GROUP) {
            Param *p = &g->ev[0].params[0]; p->v[0] &= ~12; if (p->v[0] & 1) p->v[0] |= 8;
            g->groupId = p->v[1];
        }
        for (int k = 0; k < g->nCond + g->nAct; k++) {
            Event *e = &g->ev[k];
            e->flags = (int8_t)(e->code < 0 ? (e->flags & 61) : (e->flags & ~17));
            for (int pi = 0; pi < e->nparams; pi++) { Param *p = &e->params[pi]; if (p->code == 13) p->counter = p->v[0]; if (p->code == 25) p->state = 0; }
        }
    }
    for (int i = 0; i < ep->nGroups; i++) {
        Group *g = &ep->groups[i];
        if (g->nCond && g->ev[0].code == CODE_GROUP) { g->ev[0].params[0].v[0] &= ~4; if (g->ev[0].params[0].v[0] & 8) i = inactive_group(r, i) - 1; }
    }
    // group pointers (PARAM_GROUPOINTER id -> index)
    for (int i = 0; i < ep->nGroups; i++) {
        Group *g = &ep->groups[i];
        for (int k = 0; k < g->nCond + g->nAct; k++) for (int pi = 0; pi < g->ev[k].nparams; pi++) {
            Param *p = &g->ev[k].params[pi];
            if (p->code == 39) { p->v[1] = -1; for (int j = 0; j < ep->nGroups; j++) if (ep->groups[j].nCond && ep->groups[j].ev[0].code == CODE_GROUP && ep->groups[j].ev[0].params[0].v[1] == p->v[0]) { p->v[1] = j; break; } }
        }
    }
}

void ev_frame_start(Run *r) {
    r->curEpoch = 1; r->actionCount = 1; r->actionLoopCount = 0; r->nTimers = 0; r->nLoops = 0;
    for (int i = 0; i < r->nOil; i++) { r->oil[i].selEpoch = 0; r->oil[i].eventCountOR = 0; }
    for (int i = 0; i < 256; i++) r->keysPressedThisLoop[i] = 0;
}

// ---------------------------------------------------------------- actions
static void grp_activate(Run *r, int evg);
static void grp_deactivate(Run *r, int evg);

static void call_actions(Run *r, Group *g) {
    Param *childParam = NULL; r->childParam = NULL; int myIdx = r->curGroupIdx;
    if (g->flags & 30) {
        if ((g->flags & EVG_NOTALWAYS)) {
            int w = r->loopCount, d = g->inhibit; g->inhibit = w;
            if (w == d || w - 1 == d) return;
        }
        if (g->flags & EVG_REPEAT) { if (g->inhibitCpt) g->inhibitCpt--; else return; }
        if (g->flags & EVG_NOMORE) {
            int dwt = (int)r->timer / 10, dwmax = g->inhibitCpt;
            if (dwmax != 0 && dwt < dwmax) return; else g->inhibitCpt = g->inhibit + dwt;
        }
    }
    if (FWENV("FWTRACE")) fprintf(stderr, "run G%d (frame %d loop %d)\n", r->curGroupIdx, r->frameIndex + 1, r->loopCount);
    r->actionCount++; r->actionLoop = 0; r->actionLoopCount = 0; r->actionOn = 1;
    for (int i = 0; i < g->nAct; i++) {
        Event *a = &g->ev[g->nCond + i];
        if ((a->flags & (int8_t)0x88) == 0) { a->flags &= ~1; ev_act(r, g, a); }
    }
    if (r->actionLoop) {
        do {
            r->actionLoop = 0; r->actionLoopCount++;
            for (int i = 0; i < g->nAct; i++) {
                Event *a = &g->ev[g->nCond + i];
                if (a->flags & 1) { a->flags &= ~1; ev_act(r, g, a); }
            }
        } while (r->actionLoop);
    }
    childParam = r->childParam; r->childParam = NULL;
    if (FWENV("FWTRACE")) fprintf(stderr, "  children? %p end=%d\n", (void*)childParam, g->childEnd);
    r->actionOn = 0;
    if (r->callEndForEach) ev_run_foreach(r);
    r->curGroupIdx = myIdx; r->curGroup = g;
    if (childParam) ev_exec_children(r, g, childParam);
}

// ---------------------------------------------------------------- child events
typedef struct { IdList *lists; uint8_t *valid; int n; } ChildSel;
static ChildSel childStack[16]; static int childDepth;

static void childsel_alloc(ChildSel *c, int n) { c->lists = calloc(n + 1, sizeof(IdList)); c->valid = calloc(n + 1, 1); c->n = n; }
static void childsel_free(ChildSel *c) { for (int i = 0; i <= c->n; i++) idl_free(&c->lists[i]); free(c->lists); free(c->valid); c->lists = NULL; c->valid = NULL; }

void ev_restore_selection(Run *r, Param *p) {
    if (!p->nois || childDepth == 0) return;
    ChildSel *cs = &childStack[childDepth - 1];
    for (int n = 0; n < p->nois; n++) {
        int oil = p->ois[n * 2 + 1]; if (oil < 0 || oil >= r->nOil || !cs->valid[oil]) continue;
        ObjInfo *oi = &r->oil[oil]; oi->selEpoch = r->curEpoch; oi->nSel = 0;
        IdList *l = &cs->lists[oil];
        for (int k = 0; k < l->n; k++) if (r->objs[l->ids[k]]) { if (oi->nSel >= oi->selCap) { oi->selCap = oi->selCap ? oi->selCap * 2 : 16; oi->sel = realloc(oi->sel, oi->selCap * sizeof(int)); } oi->sel[oi->nSel++] = l->ids[k]; }
    }
}

static int eval_group(Run *r, Group *g, int gi);

void ev_exec_children(Run *r, Group *parent, Param *p) {
    if (FWENV("FWTRACE")) fprintf(stderr, "  exec_children depth=%d cur=%d end=%d\n", childDepth, r->curGroupIdx, parent->childEnd);
    if (childDepth >= 15) return;
    ChildSel *cs = &childStack[childDepth];
    childsel_alloc(cs, r->nOil);
    if (childDepth > 0) { ChildSel *prev = &childStack[childDepth - 1]; for (int i = 0; i < r->nOil; i++) if (prev->valid[i]) { cs->valid[i] = 1; for (int k = 0; k < prev->lists[i].n; k++) idl_add(&cs->lists[i], prev->lists[i].ids[k]); } }
    for (int n = 0; n < p->nois; n++) {                         // evt_SaveSelectedObjects
        int oil = p->ois[n * 2 + 1]; if (oil < 0 || oil >= r->nOil) continue;
        ObjInfo *oi = &r->oil[oil];
        if (oi->selEpoch == r->curEpoch) { cs->valid[oil] = 1; idl_clear(&cs->lists[oil]); for (int k = 0; k < oi->nSel; k++) if (r->objs[oi->sel[k]]) idl_add(&cs->lists[oil], oi->sel[k]); }
    }
    childDepth++;
    int start = r->curGroupIdx + 1, end = parent->childEnd;
    int savedIdx = r->curGroupIdx; Group *savedG = r->curGroup; int savedActionOn = r->actionOn;
    EventProg *ep = r->ev;
    for (int gi = start; gi < end; gi++) {
        Group *g = &ep->groups[gi];
        if (g->flags & EVG_INACTIVE) { if (g->flags & EVG_HASCHILDREN) gi = g->childEnd - 1; continue; }
        if (FWENV("FWTRACE")) fprintf(stderr, "   child eval G%d\n", gi);
        eval_group(r, g, gi);
        if (g->flags & EVG_HASCHILDREN) gi = g->childEnd - 1;                      // nested children handled by their own parent
        if (r->quitFlag && r->quitFlag != 0) {}
    }
    r->curGroupIdx = savedIdx; r->curGroup = savedG; r->actionOn = savedActionOn;
    childDepth--;
    childsel_free(cs);
}

// ---------------------------------------------------------------- group evaluation
static int branch_true(Run *r, Group *g, int from, int to, int ogIndex) {
    r->conditionsFalse = 0;
    for (int i = from; i < to; i++) if (!ev_cond(r, g, &g->ev[i], i == from)) return 0;
    return 1;
}

static void mark_selected(Run *r) {            // evt_MarkSelectedObjects
    for (int oil = 0; oil < r->nOil; oil++) {
        ObjInfo *oi = &r->oil[oil];
        if (oi->selEpoch == r->curEpoch) {
            if (oi->eventCountOR != r->orCount) { oi->eventCountOR = r->orCount; for (int id = oi->head; id >= 0; id = r->objs[id]->numNext) r->objs[id]->selectedInOr = 0; }
            for (int k = 0; k < oi->nSel; k++) if (r->objs[oi->sel[k]]) r->objs[oi->sel[k]]->selectedInOr = 1;
        }
    }
}
static void branch_selected(Run *r) {          // evt_BranchSelectedObjects
    for (int oil = 0; oil < r->nOil; oil++) {
        ObjInfo *oi = &r->oil[oil];
        if (oi->eventCountOR == r->orCount) {
            oi->selEpoch = r->curEpoch; oi->nSel = 0;
            for (int id = oi->head; id >= 0; id = r->objs[id]->numNext) if (r->objs[id]->selectedInOr) {
                if (oi->nSel >= oi->selCap) { oi->selCap = oi->selCap ? oi->selCap * 2 : 16; oi->sel = realloc(oi->sel, oi->selCap * sizeof(int)); }
                oi->sel[oi->nSel++] = id;
            }
        }
    }
}

static int eval_group(Run *r, Group *g, int gi) {
    r->curGroup = g; r->curGroupIdx = gi; r->doStop = 0;
    if (g->nCond && cnd_class(g->ev[0].code) == K_CND_START) { if (g->started) return 0; g->started = 1; }
    int hasOr = 0;
    for (int i = 0; i < g->nCond; i++) if (g->ev[i].code == CODE_OR || g->ev[i].code == CODE_ORLOGICAL) { hasOr = 1; break; }
    if (!hasOr) {
        r->curEpoch++; r->conditionsFalse = 0;
        for (int i = 0; i < g->nCond; i++) if (!ev_cond(r, g, &g->ev[i], i == 0)) { if (FWENV("FWCOND") && atoi(FWENV("FWCOND")) == gi) fprintf(stderr, "G%d cond %d false (loop %d)\n", gi, i, r->loopCount); return 0; }
        if (r->doStop) return 0;
        call_actions(r, g);
        return 1;
    }
    r->orCount++;
    int any = 0, start = 0;
    for (int i = 0; i <= g->nCond; i++) {
        if (i == g->nCond || g->ev[i].code == CODE_OR || g->ev[i].code == CODE_ORLOGICAL) {
            if (i > start) {
                r->curEpoch++;
                if (branch_true(r, g, start, i, 0)) { any = 1; mark_selected(r); }
            }
            start = i + 1;
        }
    }
    if (!any) return 0;
    r->curEpoch++; branch_selected(r);
    call_actions(r, g);
    return 1;
}

static int is_main_group(Group *g) {
    if (g->flags & (EVG_HASPARENT | EVG_INACTIVE)) return 0;
    if (g->nCond == 0) return 0;
    int c = g->ev[0].code;
    if (c == CODE_GROUP || c == CODE_ENDGROUP || c == CODE_NEVER_A || c == CODE_NEVER_B) return 0;
    int k = cnd_class(c);
    if (k == K_CND_ONLOOP || k == K_CND_EXTONLOOP || k == K_CND_ONEVENT) return 0;
    return 1;
}

static void run_main_pass(Run *r) {
    EventProg *ep = r->ev;
    for (int gi = 0; gi < ep->nGroups; gi++) {
        Group *g = &ep->groups[gi];
        if (g->flags & EVG_HASPARENT) continue;
        if (!is_main_group(g)) continue;
        eval_group(r, g, gi);
        if ((g->flags & EVG_BREAK) && 0) return;
        if (r->quitFlag == -100) return;
    }
}

// fast loops: groups whose first condition is ONLOOP with this name
void ev_run_groups_of_kind(Run *r, int kind) {
    EventProg *ep = r->ev;
    for (int gi = 0; gi < ep->nGroups; gi++) {
        Group *g = &ep->groups[gi];
        if (g->flags & (EVG_HASPARENT | EVG_INACTIVE)) continue;
        if (!g->nCond) continue;
        int k = cnd_class(g->ev[0].code);
        if (k == kind) eval_group(r, g, gi);
    }
}

int ev_loop_index(Run *r, const char *name) { for (int i = 0; i < r->nLoops; i++) if (!strcmp(r->loops[i].name, name)) return r->loops[i].index; return 0; }
FastLoop *ev_find_loop(Run *r, const char *name) { for (int i = 0; i < r->nLoops; i++) if (!strcmp(r->loops[i].name, name)) return &r->loops[i]; return NULL; }
FastLoop *ev_add_loop(Run *r, const char *name) {
    FastLoop *f = ev_find_loop(r, name); if (f) return f;
    if (r->nLoops >= 32) return &r->loops[31];
    f = &r->loops[r->nLoops++]; f->name = strdup(name); f->index = 0; f->stop = 0; return f;
}

void ev_start_loop(Run *r, const char *name, int number) {
    FastLoop *l = ev_add_loop(r, name); l->stop = 0;
    int infinite = 0; if (number < 0) { infinite = 1; number = 10; }
    char *saveName = r->curLoopName; int saveIdx = r->curLoopIndex;
    int saveActionLoop = r->actionLoop, saveActionLoopCount = r->actionLoopCount; Group *saveG = r->curGroup; int saveGi = r->curGroupIdx;
    l->index = 0;
    while (l->index < number) {
        r->curLoopName = l->name; r->curLoopIndex = l->index; r->actionOn = 0;
        ev_run_groups_of_kind(r, K_CND_ONLOOP);
        if (l->stop) break;
        if (infinite) number = l->index + 10;
        l->index++;
    }
    r->curGroup = saveG; r->curGroupIdx = saveGi; r->actionLoopCount = saveActionLoopCount; r->actionLoop = saveActionLoop; r->curLoopName = saveName; r->curLoopIndex = saveIdx; r->actionOn = 1;
}

// ---------------------------------------------------------------- timers (ACT_EVENTAFTER / user events)
void ev_add_timer(Run *r, const char *name, int delay) {
    if (r->nTimers >= 32) return;
    r->timers[r->nTimers].name = strdup(name); r->timers[r->nTimers].time = r->timer + delay; r->timers[r->nTimers].type = 0; r->nTimers++;
}
static void handle_timers(Run *r) {
    for (int i = 0; i < r->nTimers; i++) {
        if (r->timer >= r->timers[i].time) {
            char *nm = r->timers[i].name; r->timers[i].name = NULL;
            // remove first, then fire (events may add new timers)
            memmove(&r->timers[i], &r->timers[i + 1], (r->nTimers - i - 1) * sizeof(r->timers[0])); r->nTimers--; i--;
            r->curParamStr = nm;
            ev_run_groups_of_kind(r, K_CND_ONEVENT);
            r->curParamStr = NULL; free(nm);
        }
    }
}

// ---------------------------------------------------------------- per-loop entry
int ev_handle_object_event(Run *r, Obj *o, int code) {           // object-originated events recorded on the object
    if ((code & 0xffff0000) == (int)0xFFFE0000) { o->evAnimEnd = r->loopCount; o->evAnimEndAnim = r->evCurParam0; }   // animation finished (-131072|type)
    return 0;
}

void ev_loop(Run *r) {
    if (r->firstLoop) r->firstLoop = 0;
    run_main_pass(r);
    handle_timers(r);
}

// ---------------------------------------------------------------- group activation
// port of ACT_GRPDEACTIVATE.grpDeactivate (returns the index of the group's ENDGROUP)
static int grp_deact_rec(Run *r, int evg) {
    EventProg *ep = r->ev; ep->groups[evg].flags |= EVG_INACTIVE;
    int i = evg + 1, cpt = 1;
    while (i < ep->nGroups) {
        Group *q = &ep->groups[i]; int code = q->nCond ? q->ev[0].code : 0;
        if (code == CODE_ENDGROUP) { cpt--; if (cpt == 0) { q->flags |= EVG_INACTIVE; return i; } }
        else if (code == CODE_GROUP) {
            Param *pp = &q->ev[0].params[0]; int z2 = !(pp->v[0] & 4);
            if (cpt == 1) pp->v[0] |= 4;
            if (z2 && !(pp->v[0] & 8)) i = grp_deact_rec(r, i); else cpt++;
        } else if (cpt == 1) q->flags |= EVG_INACTIVE;
        i++;
    }
    return i;
}
static void grp_deactivate(Run *r, int evg) {
    Param *gpar = &r->ev->groups[evg].ev[0].params[0];
    int z = !(gpar->v[0] & 8); gpar->v[0] |= 8;
    if (z && !(gpar->v[0] & 4)) grp_deact_rec(r, evg);
}
// port of ACT_GRPACTIVATE.grpActivate: activates the group's own events, recursing into nested groups that were not explicitly deactivated
static int grp_activate_rec(Run *r, int evg) {
    EventProg *ep = r->ev; Group *gp = &ep->groups[evg]; Param *gpar = &gp->ev[0].params[0];
    int i = evg + 1;
    if (!(gpar->v[0] & 4)) {
        gp->flags &= ~EVG_INACTIVE;
        int cpt = 1;
        while (i < ep->nGroups) {
            Group *q = &ep->groups[i]; int code = q->nCond ? q->ev[0].code : 0;
            if (code == CODE_NEVER_B) { q->flags |= EVG_INACTIVE; i++; }
            else if (code == -1441793) { if (cpt == 1) { q->flags &= ~EVG_INACTIVE; q->flags &= ~1; } i++; }
            else if (code == CODE_ENDGROUP) { cpt--; if (cpt == 0) { q->flags &= ~EVG_INACTIVE; return i + 1; } i++; }
            else if (code == CODE_GROUP) {
                Param *pp = &q->ev[0].params[0];
                if (cpt == 1) pp->v[0] &= ~4;
                if (pp->v[0] & 8) { cpt++; i++; } else i = grp_activate_rec(r, i);
            } else { if (cpt == 1) q->flags &= ~EVG_INACTIVE; i++; }
        }
        return i;
    }
    int cpt = 1;
    while (i < ep->nGroups) {
        Group *q = &ep->groups[i]; int code = q->nCond ? q->ev[0].code : 0;
        if (code == CODE_NEVER_B) q->flags |= EVG_INACTIVE;
        else if (code == CODE_ENDGROUP) { cpt--; if (cpt == 0) return i + 1; }
        else if (code == CODE_GROUP) cpt++;
        i++;
    }
    return i;
}
static void grp_activate(Run *r, int evg) {
    EventProg *ep = r->ev; Group *gp = &ep->groups[evg];
    Param *gpar = &gp->ev[0].params[0];
    int bFlag = (gpar->v[0] & 8) != 0; gpar->v[0] &= ~8;
    if (bFlag) grp_activate_rec(r, evg);
}
void ev_group_activate(Run *r, int evg) { if (evg >= 0 && evg < r->ev->nGroups) grp_activate(r, evg); }
void ev_group_deactivate(Run *r, int evg) { if (evg >= 0 && evg < r->ev->nGroups) grp_deactivate(r, evg); }
