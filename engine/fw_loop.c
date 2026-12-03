#include <math.h>
// fw_loop.c - main game loop: object handling, destroy list, input, frame transitions, global objects, for-each.
#include "fw_ev.h"
#include "fw_codes.h"

extern void obj_show_pub(Run *r, Obj *o); extern void destroy_add(Run *r, int number);
extern void ev_ext_flush(Run *r);
void col_build_obstacles(Run *r);
extern void ani_animate(Run *r, Obj *o);

int ev_sound_by_name(Run *r, const char *name) {
    for (int i = 0; i < r->game->nSoundHandles; i++) { SoundDef *s = &r->game->sounds[i]; if (s->name && !strcasecmp(s->name, name)) return i; }
    return -1;
}
int ev_channel_volume(Run *r, int ch) { (void)r; (void)ch; return 100; }
int ev_expr_param_int(Run *r, int *cur, const Tok *toks);

// ---------------------------------------------------------------- for-each lists
typedef struct { char *name; int oiList; int *ids; int n, cap; int index; int stop; } ForEach;
static ForEach feList[16]; static int nFe;
void ev_foreach_add(Run *r, const char *name, Obj *o, int oiList) {
    char *lname = strdup(name); for (char *p = lname; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
    for (int i = 0; i < nFe; i++) if (feList[i].oiList == oiList && !strcmp(feList[i].name, lname)) {
        if (feList[i].n >= feList[i].cap) { feList[i].cap = feList[i].cap ? feList[i].cap * 2 : 16; feList[i].ids = realloc(feList[i].ids, feList[i].cap * sizeof(int)); }
        feList[i].ids[feList[i].n++] = o->number; free(lname); r->callEndForEach = 1; return;
    }
    if (nFe >= 16) { free(lname); return; }
    ForEach *f = &feList[nFe++]; memset(f, 0, sizeof *f); f->name = lname; f->oiList = oiList; f->cap = 16; f->ids = malloc(16 * sizeof(int)); f->ids[f->n++] = o->number; f->index = -1;
    r->callEndForEach = 1;
}
static ForEach *curFe;
void ev_run_foreach(Run *r) {
    r->callEndForEach = 0;
    ForEach *save = curFe;
    while (nFe > 0) {
        ForEach f = feList[0]; memmove(&feList[0], &feList[1], (nFe - 1) * sizeof(ForEach)); nFe--;
        f.stop = 0; if (FWENV("FWTRACE")) fprintf(stderr, "FOREACH name=%s oiList=%d n=%d\n", f.name, f.oiList, f.n);
        for (f.index = 0; f.index < f.n; f.index++) {
            curFe = &f; r->actionOn = 0;
            ev_run_groups_of_kind(r, K_CND_EXTONLOOP);
            if (f.stop) break;
        }
        free(f.name); free(f.ids);
    }
    curFe = save;
}
int ev_foreach_cond(Run *r, Event *e) {                                // CND_EXTONLOOP
    if (!curFe) return 0;
    char *nm = strdup(ev_expr_str(r, &e->params[0])); for (char *p = nm; *p; p++) if (*p >= 'A' && *p <= 'Z') *p += 32;
    int match = !strcmp(nm, curFe->name) && curFe->oiList == e->oiList; free(nm);
    if (!match) return 0;
    extern int mv_eval_pub(Run *, Param *, Obj *);
    int id = curFe->ids[curFe->index % curFe->n]; Obj *o = r->objs[id]; if (!o) return 0;
    if (e->nparams > 1 && e->params[1].code == 68 && !mv_eval_pub(r, &e->params[1], o)) return 0;
    sel_force_one(r, e->oiList, o); return 1;
}

// ---------------------------------------------------------------- global objects (preserved across frames)
typedef struct { char *name; int n; struct { Value *vals; int nv; char **strs; int ns; int flags; char *text; int mini; Value counter; int cmini, cmaxi; } *objs; } GlobalSave;
static GlobalSave *gsaves; static int nGsaves;
static void save_globals(Run *r) {
    for (int oil = 0; oil < r->nOil; oil++) {
        ObjInfo *oi = &r->oil[oil]; if (!(oi->def->flags & 4) || oi->head < 0) continue;
        if (oi->type != 3 && oi->type != 7 && !(r->objs[oi->head]->oeFlags & 256)) continue;
        char name[300]; snprintf(name, sizeof name, "%s::%d", oi->name ? oi->name : "", oi->type);
        GlobalSave *gs = NULL; for (int i = 0; i < nGsaves; i++) if (!strcmp(gsaves[i].name, name)) gs = &gsaves[i];
        if (!gs) { gsaves = realloc(gsaves, (nGsaves + 1) * sizeof *gsaves); gs = &gsaves[nGsaves++]; memset(gs, 0, sizeof *gs); gs->name = strdup(name); }
        else { for (int k = 0; k < gs->n; k++) { for (int v = 0; v < gs->objs[k].nv; v++) v_clear(&gs->objs[k].vals[v]); free(gs->objs[k].vals); for (int s = 0; s < gs->objs[k].ns; s++) free(gs->objs[k].strs[s]); free(gs->objs[k].strs); free(gs->objs[k].text); } free(gs->objs); gs->objs = NULL; gs->n = 0; }
        int cnt = 0; for (int id = oi->head; id >= 0; id = r->objs[id]->numNext) cnt++;
        gs->objs = calloc(cnt, sizeof *gs->objs); gs->n = cnt; int k = 0;
        for (int id = oi->head; id >= 0; id = r->objs[id]->numNext, k++) {
            Obj *o = r->objs[id];
            if (oi->type == 3) { gs->objs[k].text = strdup(o->text ? o->text : ""); gs->objs[k].mini = o->textMini; }
            else if (oi->type == 7) { v_set(&gs->objs[k].counter, &o->counter); gs->objs[k].cmini = o->cMini; gs->objs[k].cmaxi = o->cMaxi; }
            else { gs->objs[k].nv = o->nVals; gs->objs[k].vals = calloc(o->nVals ? o->nVals : 1, sizeof(Value)); for (int v = 0; v < o->nVals; v++) v_set(&gs->objs[k].vals[v], &o->vals[v]);
                   gs->objs[k].ns = o->nStrs; gs->objs[k].strs = calloc(o->nStrs ? o->nStrs : 1, sizeof(char *)); for (int s = 0; s < o->nStrs; s++) gs->objs[k].strs[s] = strdup(o->strs[s]); gs->objs[k].flags = o->valFlags; }
        }
    }
}
static void load_globals(Run *r) {
    for (int oil = 0; oil < r->nOil; oil++) {
        ObjInfo *oi = &r->oil[oil]; if (!(oi->def->flags & 4) || oi->head < 0) continue;
        char name[300]; snprintf(name, sizeof name, "%s::%d", oi->name ? oi->name : "", oi->type);
        GlobalSave *gs = NULL; for (int i = 0; i < nGsaves; i++) if (!strcmp(gsaves[i].name, name)) gs = &gsaves[i];
        if (!gs) continue; int k = 0;
        for (int id = oi->head; id >= 0 && k < gs->n; id = r->objs[id]->numNext, k++) {
            Obj *o = r->objs[id];
            if (oi->type == 3) { free(o->text); o->text = strdup(gs->objs[k].text); o->textMini = gs->objs[k].mini; }
            else if (oi->type == 7) { v_set(&o->counter, &gs->objs[k].counter); o->cMini = gs->objs[k].cmini; o->cMaxi = gs->objs[k].cmaxi; ctr_zone_info(r, o); }
            else if (o->oeFlags & 256) {
                if (gs->objs[k].nv > o->nVals) { o->vals = realloc(o->vals, gs->objs[k].nv * sizeof(Value)); memset(o->vals + o->nVals, 0, (gs->objs[k].nv - o->nVals) * sizeof(Value)); }
                o->nVals = gs->objs[k].nv; for (int v = 0; v < o->nVals; v++) v_set(&o->vals[v], &gs->objs[k].vals[v]);
                if (gs->objs[k].ns > o->nStrs) { o->strs = realloc(o->strs, gs->objs[k].ns * sizeof(char *)); for (int s = o->nStrs; s < gs->objs[k].ns; s++) o->strs[s] = strdup(""); }
                o->nStrs = gs->objs[k].ns; for (int s = 0; s < o->nStrs; s++) { free(o->strs[s]); o->strs[s] = strdup(gs->objs[k].strs[s]); } o->valFlags = gs->objs[k].flags;
            }
        }
    }
}

// ---------------------------------------------------------------- object handling
static void handle_object(Run *r, Obj *o) {
    if (o->flags & HOF_DESTROYED && o->raRoutine != 2) {}
    // sprite flash (display during)
    if (o->hasSpr) {
        if (o->flashPeriod) {
            o->flashCpt -= r->timerDelta;
            if (o->flashCpt < 0) {
                o->flashCpt = o->flashPeriod;
                if (!(o->rsFlags & RS_VISIBLE)) { o->rsFlags |= RS_VISIBLE; o->rsFlags &= ~RS_HIDDEN; } else { o->rsFlags &= ~RS_VISIBLE; o->rsFlags |= RS_HIDDEN; }
            }
        }
    }
    if (o->type == 2 || o->type >= 2) {
        if (o->hasRoc && o->mvt) mvt_move(r, o);
        else if (o->hasAni) { ani_animate(r, o); }
        if (o->hasRoc && o->rcChanged) o->rcChanged = 0;
    }
    // kill zone
    if (o->hasSpr && o->hasRoc && (o->oeFlags & 8192) == 0) {
        int x1 = o->x - o->imgHX, y1 = o->y - o->imgHY, x2 = x1 + o->imgW, y2 = y1 + o->imgH;
        if (!(o->oeFlags & 16384)) {
            if (x2 < -480 || x1 > r->levelW + 480 || y2 < -300 || y1 > r->levelH + 300) { if (!(o->flags & HOF_DESTROYED)) destroy_add(r, o->number); }
        }
    }
}

static void destroy_list(Run *r) {
    for (int i = 0; i < r->nDestroy; i++) { Obj *o = r->objs[r->destroyList[i]]; if (o) run_destroy_object(r, o); }
    r->nDestroy = 0;
    for (int i = 0; i < r->nGrave % 256 && i < 256; i++) {}
    for (int i = 0; i < 256; i++) if (r->graveyard[i]) { free(r->graveyard[i]); r->graveyard[i] = NULL; }
    r->nGrave = 0;
}

// ---------------------------------------------------------------- frame transitions
static uint32_t g_frameStart;
int g_hotSerial;
static uint8_t *hotData; static size_t hotLen; static int hotTried;
static void hot_select(Run *r, int fi) {           // images this frame is known to draw (build/hot.bin) are warmed up a few per frame
    r->hotList = NULL; r->hotN = r->hotPos = 0;
    if (!r->host->prefetch) return;
    if (!hotTried) { hotTried = 1; if (r->host->read_asset) r->host->read_asset("hot.bin", &hotData, &hotLen); }
    if (!hotData || hotLen < 4) return;
    uint32_t nf; memcpy(&nf, hotData, 4); size_t p = 4;
    for (uint32_t f = 0; f < nf && p + 8 <= hotLen; f++) {
        uint32_t idx, cnt; memcpy(&idx, hotData + p, 4); memcpy(&cnt, hotData + p + 4, 4); p += 8;
        if (p + (size_t)cnt * 2 > hotLen) return;
        if ((int)idx == fi) { r->hotList = (const uint16_t *)(hotData + p); r->hotN = (int)cnt; return; }
        p += (size_t)cnt * 2;
    }
}
// Underground 1: the editor start (111,211) lies in the walkable void *outside* the maze, which is sealed off from every entrance/exit,
// so the player could never get in. Start in the first room instead (next to its entrance).
static void underground_spawn(Run *r, int fi) {
    if (fi != 5) return;
    Obj *hb = NULL, *en = NULL;
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (!o || !o->def || !o->def->name) continue;
        if (!hb && !strcmp(o->def->name, "plr hitbox")) hb = o; else if (!en && !strcmp(o->def->name, "spr entrance")) en = o; }
    if (!hb || !en) return;
    extern int col_background(Run *r, Obj *o, int x, int y); extern void mvt_set_x(Run *r, Obj *o, int x); extern void mvt_set_y(Run *r, Obj *o, int y);
    int tx = en->x, ty = en->y;                                  // stand beside the entrance (not on it: touching it starts its teleport)
    static const int off[8][2] = { {0, 80}, {0, -80}, {80, 0}, {-80, 0}, {80, 80}, {-80, 80}, {80, -80}, {-80, -80} };
    for (int k = 0; k < 8; k++) { int x = en->x - en->imgHX + en->imgW / 2 + off[k][0], y = en->y - en->imgHY + en->imgH / 2 + off[k][1]; if (!col_background(r, hb, x, y)) { tx = x; ty = y; break; } }
    if (hb->mvt) { mvt_set_x(r, hb, tx); mvt_set_y(r, hb, ty); } else { hb->x = tx; hb->y = ty; }
    hb->rcChanged = 1;
    r->dispPending = 0;
}
static void begin_frame(Run *r, int fi) {
    save_globals(r);
    run_start_frame(r, fi);
    load_globals(r);
    col_build_obstacles(r);
    r->frameBegan = r->timer; r->heldQuit = 0;
    underground_spawn(r, fi);
    hot_select(r, fi); g_hotSerial++;
    if (FWENV("FWIMGLOG")) fprintf(stderr, "FRAME %d\n", fi);
}

void run_restart_game(Run *r) {
    for (int i = 0; i < r->nGvals; i++) { v_clear(&r->gvals[i]); if (i < r->game->nGlobalValues) v_set_int(&r->gvals[i], r->game->globalValues[i]); }
    for (int i = 0; i < nGsaves; i++) { free(gsaves[i].name); }
    nGsaves = 0;
    begin_frame(r, 0);
}

int run_begin(Run *r, int fi) { return (begin_frame(r, fi), 0); }

extern int col_background(Run *r, Obj *o, int x, int y);
void mvt_set_x(Run *r, Obj *o, int x); void mvt_set_y(Run *r, Obj *o, int y);
// move the overworld player out of any "map *" trigger object it overlaps (shop doors etc.) so that returning does not re-enter it
static int overlaps_trigger(Run *r, Obj *hb, int x, int y) {
    int bx = x - hb->imgHX, by = y - hb->imgHY;
    for (int i = 0; i < r->maxObjs; i++) {
        Obj *p = r->objs[i]; if (!p || p == hb || !p->def->name || strncmp(p->def->name, "map ", 4)) continue;
        int px = p->x - p->imgHX, py = p->y - p->imgHY;
        if (bx < px + p->imgW + 12 && px < bx + hb->imgW + 12 && by < py + p->imgH + 12 && py < by + hb->imgH + 12) return 1;
    }
    return 0;
}
void nudge_player_from_triggers(Run *r) {
    Obj *hb = NULL; for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "plr hitbox")) { hb = o; break; } }
    if (!hb || !overlaps_trigger(r, hb, hb->x, hb->y)) return;
    // direction pointing away from the nearest trigger object
    double ax = 0, ay = 1, best = 1e18;
    for (int i = 0; i < r->maxObjs; i++) { Obj *p = r->objs[i]; if (!p || !p->def->name || strncmp(p->def->name, "map ", 4)) continue;
        double cx = p->x - p->imgHX + p->imgW / 2.0, cy = p->y - p->imgHY + p->imgH / 2.0, dx = hb->x - cx, dy = hb->y - cy, d = dx * dx + dy * dy;
        if (d < best) { best = d; ax = dx; ay = dy; } }
    double L = sqrt(ax * ax + ay * ay); if (L < 1) { ax = 0; ay = 1; L = 1; } ax /= L; ay /= L;
    static const int dxs[8] = {1, 1, 0, -1, -1, -1, 0, 1}, dys[8] = {0, 1, 1, 1, 0, -1, -1, -1};
    int order[8]; double score[8]; for (int k = 0; k < 8; k++) { order[k] = k; double l2 = sqrt((double)(dxs[k] * dxs[k] + dys[k] * dys[k])); score[k] = (dxs[k] * ax + dys[k] * ay) / l2; }
    for (int i = 0; i < 8; i++) for (int j = i + 1; j < 8; j++) if (score[order[j]] > score[order[i]]) { int t = order[i]; order[i] = order[j]; order[j] = t; }
    for (int dist = 60; dist <= 360; dist += 20) for (int q = 0; q < 8; q++) { int k = order[q];
        double l2 = sqrt((double)(dxs[k] * dxs[k] + dys[k] * dys[k]));
        int nx = hb->x + (int)(dxs[k] / l2 * dist), ny = hb->y + (int)(dys[k] / l2 * dist);
        if (col_background(r, hb, nx, ny) || overlaps_trigger(r, hb, nx, ny)) continue;
        int ddx = nx - hb->x, ddy = ny - hb->y;
        static const char *names[] = { "plr overworld", "plr hitbox", "plr top", "plr bottom", "plr left", "plr right", "plr area trigger checker", NULL };
        for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (!o || !o->def->name) continue;
            for (int n = 0; names[n]; n++) if (!strcmp(o->def->name, names[n])) { if (o->mvt) { mvt_set_x(r, o, o->x + ddx); mvt_set_y(r, o, o->y + ddy); } else { o->x += ddx; o->y += ddy; } o->rcChanged = 1; } }
        return;
    }
}

// returns 0 continue, -2 quit app
int run_step(Run *r, uint32_t dt) {
    if (!r->frame) return 0;
    { extern int dbg_is_open(void); extern void dbg_tick(Run *r); if (dbg_is_open()) { r->timer += dt; r->mouseClicked = 0; r->mouseDown = 0; r->keys[1] = 0; for (int i = 0; i < 8; i++) r->touch[i].down = 0; return 0; } dbg_tick(r); }
    r->timerDelta = (int)dt; r->timer += dt; r->loopCount++;
    int base = r->frame->mvtTimerBase ? r->frame->mvtTimerBase : 50;
    r->mvtTimerCoef = (double)dt * base / 1000.0;
    r->anyKeyThisLoop = r->keysPressedThisLoop[0];
    ev_expr_reset();
    if (r->mouseClicked) { extern void ev_click_snapshot(Run *r); ev_click_snapshot(r); }
    // objects
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->callRoutine) handle_object(r, o); }
    ev_loop(r);
    { extern void joy_drive(Run *r); joy_drive(r); }
    if (r->callEndForEach) ev_run_foreach(r);
    destroy_list(r);
    if (r->dispPending) {                                         // scrolling: scroll-independent objects follow the window
        r->dispPending = 0; int ddx = r->dispX - r->winX, ddy = r->dispY - r->winY;
        if (ddx || ddy) {
            r->winX = r->dispX; r->winY = r->dispY;
            for (int i = 0; i < r->maxObjs; i++) { Obj *q = r->objs[i]; if (q && (q->oeFlags & 2048)) { q->x += ddx; q->y += ddy; q->rcChanged = 1; } }
        }
    }
    r->rh2CurrentClick = -1; r->mouseClicked = 0; r->mouseDouble = 0; memset(r->keysPressedThisLoop, 0, sizeof r->keysPressedThisLoop); r->anyKeyThisLoop = 0;
    ev_ext_flush(r);
    r->eventCount++;
    if (r->nudgePending && r->frameIndex == 4) {                 // returning from a shop: keep the player next to the door, but outside its trigger
        if (r->quitFlag == 3 && r->gotoFrame == 12) r->quitFlag = 0;
        if (--r->nudgePending == 0) nudge_player_from_triggers(r);
    }
    int q = r->quitFlag;
    if (q) {
        if (FWENV("FWQUIT")) fprintf(stderr, "QUIT q=%d goto=%d frame=%d prev=%d\n", q, r->gotoFrame, r->frameIndex, r->prevFrame);
        r->loopQuit = q; r->inQuitEvents = 1;
        ev_run_groups_of_kind(r, K_CND_END);
        if (q == -2) ev_run_groups_of_kind(r, K_CND_QUITAPPLICATION);
        r->inQuitEvents = 0; r->loopQuit = 0;
        r->quitFlag = 0;
        switch (q) {
        case 1: if (r->frameIndex + 1 < r->game->nFramesLoaded) { r->prevFrame = r->frameIndex; begin_frame(r, r->frameIndex + 1); } break;
        case 2: {   // previous frame: the frame we came from (the original returns to the overworld from the party/chips/bytes screens)
            int dst = r->frameIndex - 1;
            if (r->prevFrame >= 0 && r->prevFrame != r->frameIndex && r->prevFrame < r->game->nFramesLoaded && r->frameIndex >= 3 && r->prevFrame >= 4) dst = r->prevFrame;
            if (dst >= 0) { r->prevFrame = r->frameIndex; begin_frame(r, dst); }
            break; }
        case 3: if (r->gotoFrame >= 0 && r->gotoFrame < r->game->nFramesLoaded) {
                int dst = r->gotoFrame;
                if (r->frameIndex == 2 && dst == 3) { extern int ev_party_created(Run *r); if (ev_party_created(r)) dst = 10; }   // Continue: the party already exists, go straight into the game
                // the party screen opened from the overworld returns to the overworld (the original relies on a saved flag we do not persist)
                if (r->frameIndex == 3 && dst == 0 && r->prevFrame == 4) dst = 4;
                if (r->frameIndex == 12) r->fromShop = 1;                 // leaving a shop: the overworld must not re-trigger it
                else if (r->frameIndex != 10 && dst != 10) r->fromShop = 0;
                if (dst == 4 && r->fromShop) { r->fromShop = 0; r->nudgePending = 4; }
                r->prevFrame = r->frameIndex; begin_frame(r, dst);

            } break;
        case 4: run_restart_game(r); break;
        case 101: begin_frame(r, r->frameIndex); break;
        case -2: return -2;
        default: break;
        }
    }
    return 0;
}

// ---------------------------------------------------------------- input
void run_key(Run *r, int vk, int down) { vk &= 0xff; if (down && !r->keys[vk]) { r->keysPressedThisLoop[vk] = 1; r->keysPressedThisLoop[0] = 1; } r->keys[vk] = (uint8_t)down; }
void egg_click(Run *r, int x, int y);
void run_mouse(Run *r, int x, int y, int down) {
    if (down && !r->mouseDown) { egg_click(r, x, y); r->mouseClicked = 1; r->rh2CurrentClick = 0; r->mouseDouble = (r->lastDownTime && r->timer - r->lastDownTime < 900); r->lastDownTime = r->timer ? r->timer : 1; }
    r->mouseX = x; r->mouseY = y; r->mouseDown = down; r->keys[1] = (uint8_t)down;
}
int dbg_input(Run *r, int id, int x, int y, int down); int dbg_is_open(void); void dbg_tick(Run *r);
void run_touch(Run *r, int id, int x, int y, int down) {
    if (id < 0 || id >= 8) return;
    if (dbg_input(r, id, x, y, down)) return;
    if (down && r->touch[id].down) { extern void joy_follow(Run *r, int id, int x, int y); joy_follow(r, id, x, y); }
    if (down && !r->touch[id].down) { extern void joy_float(Run *r, int id, int x, int y); joy_float(r, id, x, y); r->touch[id].sx = x; r->touch[id].sy = y; r->newTouchLoop = r->loopCount + 1; r->lastNewTouch = id; }
    if (!down && r->touch[id].down) { r->endTouchLoop = r->loopCount + 1; r->lastEndTouch = id; }
    r->touch[id].down = down; r->touch[id].x = x; r->touch[id].y = y; r->lastTouchEvt = id;
    if (id == 0) run_mouse(r, x, y, down);
}
