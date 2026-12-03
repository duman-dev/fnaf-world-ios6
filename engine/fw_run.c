// fw_run.c - frame setup, object lifecycle, animation, drawing. (Port of CRun/CRAni/CRSpr essentials.)
#include "fw_run.h"
#include "fw_internal.h"
extern void destroy_add(Run *r, int number);
#define extern_destroy_add destroy_add

// ---------------------------------------------------------------- small helpers
OIDef *run_oidef(Run *r, int oiHandle) { int i = r->game->oiByHandle[oiHandle]; return i >= 0 ? &r->game->ois[i] : NULL; }

const FontDef *run_font(Run *r, int handle) { for (int i = 0; i < r->game->nFonts; i++) if (r->game->fonts[i].handle == handle) return &r->game->fonts[i]; return NULL; }

Value val_int(int32_t i) { Value v = { 0, i, 0, NULL }; return v; }
Value val_dbl(double d) { Value v = { 1, 0, d, NULL }; return v; }
Value val_str(const char *s) { Value v = { 2, 0, 0, strdup(s ? s : "") }; return v; }
int val_toint(Value v) { return v.type == 1 ? (int)v.d : (v.type == 2 ? atoi(v.s ? v.s : "") : v.i); }
double val_todbl(Value v) { return v.type == 1 ? v.d : (v.type == 2 ? atof(v.s ? v.s : "") : (double)v.i); }

// ---------------------------------------------------------------- image info
static void upd_image_info(Run *r, Obj *o) {
    ImgInfo *ii = r->host->img_info ? r->host->img_info(o->rcImage) : NULL;
    if (!ii) return;
    int w = ii->w, h = ii->h, hx = ii->hx, hy = ii->hy, ax = ii->ax, ay = ii->ay;
    float sx = o->rcScaleX, sy = o->rcScaleY;
    if (sx != 1.0f || sy != 1.0f || o->rcAngle != 0.0f) {
        // scaled/rotated bounding box (CObject.setBoundingBoxFromWidth)
        int cx = (int)(w * sx), cy = (int)(h * sy), hsx = (int)(hx * sx), hsy = (int)(hy * sy);
        if (o->rcAngle == 0.0f) { w = cx; h = cy; hx = hsx; hy = hsy; ax = (int)(ax * sx); ay = (int)(ay * sy); }
        else {
            float a = o->rcAngle * 3.14159265f / 180.0f, cs = cosf(a), sn = sinf(a);
            int nx2, ny4, ny2, nx4;
            nx2 = (int)(cy * sn + (sn >= 0 ? 0.5f : -0.5f)); ny4 = -(int)(cx * sn + (sn >= 0 ? 0.5f : -0.5f));
            if (cs == 0) { ny2 = 0; nx4 = 0; } else { ny2 = (int)(cy * cs + (cs > 0 ? 0.5f : -0.5f)); nx4 = (int)(cx * cs + (cs > 0 ? 0.5f : -0.5f)); }
            int nx3 = nx2 + nx4, ny3 = ny2 + ny4;
            int x1 = 0; if (nx2 < x1) x1 = nx2; if (nx3 < x1) x1 = nx3; if (nx4 < x1) x1 = nx4;
            int x3 = 0; if (nx2 > x3) x3 = nx2; if (nx3 > x3) x3 = nx3; if (nx4 > x3) x3 = nx4;
            int y1 = 0; if (ny2 < y1) y1 = ny2; if (ny3 < y1) y1 = ny3; if (ny4 < y1) y1 = ny4;
            int y3 = 0; if (ny2 > y3) y3 = ny2; if (ny3 > y3) y3 = ny3; if (ny4 > y3) y3 = ny4;
            int nhx = -(x1 - (int)(hsx * cs + hsy * sn)), nhy = -(y1 - (int)(hsy * cs - hsx * sn));
            w = x3 - x1; h = y3 - y1; hx = nhx; hy = nhy;
            // the action point turns with the sprite (the joystick stick is placed at the end of the rotated "radius" sprite's action point)
            { float asx = ax * sx, asy = ay * sy, vx = asx - hsx, vy = asy - hsy;
              ax = nhx + (int)(vx * cs + vy * sn); ay = nhy + (int)(vy * cs - vx * sn); }
        }
    }
    o->imgW = w; o->imgH = h; o->imgHX = hx; o->imgHY = hy; o->imgAX = ax; o->imgAY = ay;
}
void obj_update_image(Run *r, Obj *o) { upd_image_info(r, o); }

// ---------------------------------------------------------------- animation (CRAni)
static int anim_exists(Obj *o, int id) { AnimHeader *h = o->oc->anims; return h && id < h->n && h->exists[id]; }

void ani_force(Run *r, Obj *o, int anim);
static int anim_in(Run *r, Obj *o, int vbl);

static void ani_init_animation(Run *r, Obj *o, int anim) {
    o->rcAnim = anim; o->raAnimStopped = 0; o->raAnimForced = 0; o->raAnimDirForced = 0; o->raAnimSpeedForced = 0; o->raAnimFrameForced = 0;
    o->raAnimCounter = 0; o->raAnimFrame = 0; o->raAnim = NULL; o->raDir = NULL; o->raAnimOn = -1; o->raAnimMinSpeed = -1; o->raAnimPrevDir = -1;
}

static void ani_save_old(Run *r, Obj *o) {
    o->rcOldX = o->x; o->rcOldX1 = o->x - o->imgHX; o->rcOldX2 = o->rcOldX1 + o->imgW;
    o->rcOldY = o->y; o->rcOldY1 = o->y - o->imgHY; o->rcOldY2 = o->rcOldY1 + o->imgH;
    o->rcOldImage = o->rcImage; o->rcOldAngle = o->rcAngle;
}

int ani_animations(Run *r, Obj *o) { ani_save_old(r, o); return anim_in(r, o, 1); }
void ani_check(Run *r, Obj *o) { anim_in(r, o, 0); }

void ani_force(Run *r, Obj *o, int anim) { o->raAnimForced = anim + 1; anim_in(r, o, 0); }
void ani_restore(Run *r, Obj *o) { o->raAnimForced = 0; anim_in(r, o, 0); }
void ani_dir_force(Run *r, Obj *o, int dir) { o->raAnimDirForced = (dir & 31) + 1; anim_in(r, o, 0); }
void ani_dir_restore(Run *r, Obj *o) { o->raAnimDirForced = 0; anim_in(r, o, 0); }
void ani_speed_force(Run *r, Obj *o, int sp) { if (sp < 0) sp = 0; if (sp > 100) sp = 100; o->raAnimSpeedForced = sp + 1; anim_in(r, o, 0); }
void ani_speed_restore(Run *r, Obj *o) { o->raAnimCounter = 0; o->raAnimSpeedForced = 0; anim_in(r, o, 0); }
void ani_restart(Run *r, Obj *o) { o->raAnimOn = -1; anim_in(r, o, 0); }
void ani_frame_force(Run *r, Obj *o, int fr) { if (fr >= o->raAnimNumFrames) fr = o->raAnimNumFrames - 1; if (fr < 0) fr = 0; o->raAnimFrameForced = fr + 1; anim_in(r, o, 0); }
void ani_frame_restore(Run *r, Obj *o) { o->raAnimFrameForced = 0; anim_in(r, o, 0); }
void ani_one_loop(Run *r, Obj *o) { if (o->raAnimRepeat == 0) o->raAnimRepeat = 1; }
int ani_exists(Obj *o, int id) { return anim_exists(o, id); }

static int anim_in(Run *r, Obj *o, int vbl) {
    ObjCommon *oc = o->oc;
    if (!oc->anims) return 0;
    int speed = o->rcSpeed;
    int anim = o->rcAnim;
    if (o->raAnimSpeedForced) speed = o->raAnimSpeedForced - 1;
    if (anim == 1) { if (speed == 0) anim = 0; if (speed >= 75) anim = 2; }
    if (o->raAnimForced) anim = o->raAnimForced - 1;
    if (anim != o->raAnimOn) {
        o->raAnimOn = anim;
        if (anim >= oc->anims->n) anim = oc->anims->n - 1;
        Anim *an = oc->anims->anims[anim];
        if (an != o->raAnim) {
            o->raAnim = an; o->raAnimDir = -1; o->raAnimFrame = 0;
            if (!(o->oeFlags & 1048576)) o->raAnimCounter = 0;
        }
    }
    if (!o->raAnim) return 0;
    int dir = o->rcDir % 32; int bAngle = 0;
    if (dir < 0) dir += 32;
    if (o->raAnimDirForced) dir = o->raAnimDirForced - 1;
    if (o->raAnimDir != dir) {
        o->raAnimDir = dir;
        AnimDir *ad;
        if (!o->raAnim->dirs[dir]) {
            int d;
            if (o->raAnim->antiTrigo[dir] & 0x40) d = o->raAnim->antiTrigo[dir] & 63;
            else if (o->raAnim->trigo[dir] & 0x40) d = o->raAnim->trigo[dir] & 63;
            else {
                int prev = o->raAnimPrevDir;
                if (prev < 0) d = o->raAnim->trigo[dir] & 63;
                else if (((dir - prev) & 31) > 15) d = o->raAnim->trigo[dir] & 63;
                else d = o->raAnim->antiTrigo[dir] & 63;
            }
            ad = o->raAnim->dirs[d & 31];
        } else { o->raAnimPrevDir = dir; ad = o->raAnim->dirs[dir]; }
        if (o->raAnim->dirs[0] && (oc->flags2 & 64)) {
            ad = o->raAnim->dirs[0]; o->rcAngle = (float)((o->raAnimDir * 360) / 32); o->raDir = NULL; bAngle = 1;
        }
        if (ad && o->raDir != ad) {
            o->raDir = ad; o->raAnimRepeat = ad->repeat; o->raAnimRepeatLoop = ad->repeatFrame;
            int mn = ad->minSpeed, mx = ad->maxSpeed;
            if (mn != o->raAnimMinSpeed || mx != o->raAnimMaxSpeed) {
                o->raAnimMinSpeed = mn; o->raAnimMaxSpeed = mx; o->raAnimDeltaSpeed = mx - mn; o->raAnimDelta = mn; o->raAnimSpeed = -1;
            }
            o->raAnimNumFrames = ad->nFrames;
            if (o->raAnimFrameForced && o->raAnimFrameForced - 1 >= ad->nFrames) o->raAnimFrameForced = 0;
            if (o->raAnimFrame >= ad->nFrames) o->raAnimFrame = 0;
            if (ad->nFrames > 0) {
                int img = ad->frames[o->raAnimFrame];
                if (!o->raAnimStopped) { o->rcImage = img; upd_image_info(r, o); o->rcChanged = 1; o->rcCheckCollides = 1; }
            }
            if (o->raAnimNumFrames == 1) {
                if (o->raAnimMinSpeed == 0) o->raAnimNumFrames = 0;
                if (o->rcImage == 0) return 0;
                upd_image_info(r, o);
                return 0;
            }
        }
    }
    if (vbl == 0 && o->raAnimFrameForced == 0) return 0;
    if (!bAngle && o->raAnimNumFrames == 0 && anim != 4) return 0;
    int delta = o->raAnimDeltaSpeed;
    if (speed != o->raAnimSpeed) {
        o->raAnimSpeed = speed;
        if (delta == 0) {
            o->raAnimDelta = o->raAnimMinSpeed;
            if (o->raAnimSpeedForced) o->raAnimDelta = o->raAnimSpeedForced - 1;
        } else {
            int ds = o->rcMaxSpeed - o->rcMinSpeed;
            if (ds == 0) {
                if (o->raAnimSpeedForced) { int d2 = ((delta * speed) / 100) + o->raAnimMinSpeed; if (d2 > o->raAnimMaxSpeed) d2 = o->raAnimMaxSpeed; o->raAnimDelta = d2; }
                else o->raAnimDelta = (delta / 2) + o->raAnimMinSpeed;
            } else {
                int d3 = ((delta * speed) / ds) + o->raAnimMinSpeed; if (d3 > o->raAnimMaxSpeed) d3 = o->raAnimMaxSpeed; o->raAnimDelta = d3;
            }
        }
    }
    AnimDir *ad2 = o->raDir; if (!ad2) return 0;
    int frame;
    if (o->raAnimFrameForced) frame = o->raAnimFrameForced - 1;
    else {
        if (o->raAnimDelta == 0 || o->raAnimStopped) return 0;
        int counter = o->raAnimCounter; frame = o->raAnimFrame; int aDelta = o->raAnimDelta;
        if ((r->frame->flags & 32768) && r->eventCount > 0) aDelta = (int)(aDelta * r->mvtTimerCoef);
        counter += aDelta;
        while (counter > 100) {
            counter -= 100; frame++;
            if (frame >= o->raAnimNumFrames) {
                frame = o->raAnimRepeatLoop;
                if (o->raAnimRepeat) {
                    if (--o->raAnimRepeat == 0) {
                        o->raAnimFrame = o->raAnimNumFrames - 1; if (o->raAnimFrame < 0) o->raAnimFrame = 0;
                        o->raAnimNumFrames = 0;
                        if (o->raAnimForced) { o->raAnimForced = 0; o->raAnimDirForced = 0; o->raAnimSpeedForced = 0; }
                        if (o->raAnimFrame < ad2->nFrames) { int img = ad2->frames[o->raAnimFrame]; if (img != o->rcImage) { o->rcImage = img; o->rcChanged = 1; o->rcCheckCollides = 1; } }
                        o->raAnimCounter = counter;
                        if (r->gameFlags & 512) return 0;
                        if (bAngle) { o->rcChanged = 1; o->rcCheckCollides = 1; upd_image_info(r, o); }
                        // animation-ended event (code (-131072) | type)
                        r->evCurParam0 = o->raAnimOn;
                        return ev_handle_object_event(r, o, (-131072) | (o->type & 0xffff));
                    }
                }
            }
        }
        o->raAnimCounter = counter;
    }
    o->raAnimFrame = frame; o->rcChanged = 1; o->rcCheckCollides = 1;
    int img = ad2->frames[frame];
    if (img != o->rcImage || o->raOldAngle != o->rcAngle) { o->rcImage = img; o->raOldAngle = o->rcAngle; upd_image_info(r, o); return 0; }
    return 0;
}

void ani_animate(Run *r, Obj *o) {
    switch (o->raRoutine) {
    case 0: ani_animations(r, o); break;
    case 1: {   // appear
        anim_in(r, o, 1);
        if (o->raAnimForced != 4) {
            if (anim_exists(o, 0) || anim_exists(o, 1) || anim_exists(o, 2)) { o->raRoutine = 0; ani_restore(r, o); }
            else { o->raRoutine = 2; if (anim_exists(o, 4)) { ani_force(r, o, 4); ani_one_loop(r, o); } else extern_destroy_add(r, o->number); }
        }
        break; }
    case 2:
        anim_in(r, o, 1);
        if (o->raAnimForced != 5) extern_destroy_add(r, o->number);
        break;
    }
}
static void ani_init(Run *r, Obj *o) {
    o->raRoutine = 0;
    ani_init_animation(r, o, 1);
    anim_in(r, o, 1);
    static const short defined[] = { 0, 1, 2, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, -1 };
    if (anim_exists(o, 3)) { o->raRoutine = 1; ani_force(r, o, 3); ani_one_loop(r, o); ani_animations(r, o); return; }
    int i = 0; while (defined[i] >= 0 && !anim_exists(o, defined[i])) i++;
    if (defined[i] < 0 && anim_exists(o, 4)) { o->raRoutine = 2; ani_force(r, o, 4); ani_one_loop(r, o); ani_animations(r, o); }
}

// ---------------------------------------------------------------- object creation
int run_random(Run *r, int max) {   // CRun.random: LCG seeded per frame
    int m = max & 65535; int c = ((r->rh3Graine * 31415) + 1) & 65535; r->rh3Graine = c; return 65535 & (((uint32_t)c * (uint32_t)m) >> 16);
}

static int dir_at_start(Run *r, int dirAtStart, int dir) {
    if (dir < 0 || dir >= 32) {
        int cpt = 0, das = dirAtStart;
        for (int n = 0; n < 32; n++) { if (das & 1) cpt++; das >>= 1; }
        if (cpt == 0) return 0;
        int pick = run_random(r, cpt); das = dirAtStart; int d = 0;
        for (;;) { int b = das & 1; das >>= 1; if (!b || --pick >= 0) d++; else return d; if (d > 64) return 0; }
    }
    return dir;
}

Obj *run_create_object(Run *r, int loHandle, int oi, int cx, int cy, int dir, int flags, int layer) {
    if (FWENV("FWCREATE")) { OIDef *dd = run_oidef(r, oi); fprintf(stderr, "CREATE oi=%d %s at %d,%d (group %d loop %d)\n", oi, dd && dd->name ? dd->name : "?", cx, cy, r->curGroupIdx, r->loopCount); }
    LevObj *lo = NULL;
    if (loHandle != -1) for (int i = 0; i < r->frame->nLOs; i++) if (r->frame->los[i].handle == loHandle) { lo = &r->frame->los[i]; break; }
    OIDef *def = run_oidef(r, oi);
    if (!def || !def->oc) return NULL;
    ObjCommon *oc = def->oc;
    if (!(oc->flags2 & 8)) flags |= 2;
    int slot = 0; while (slot < r->maxObjs && r->objs[slot]) slot++;
    if (slot >= r->maxObjs) return NULL;
    int oil = r->oiToOil[oi]; if (oil < 0) return NULL;
    Obj *o = calloc(1, sizeof(Obj));
    r->objs[slot] = o; r->nObjs++;
    o->number = slot; o->type = def->type; o->def = def; o->oc = oc; o->oi = oi;
    o->identifier = oc->identifier; o->oeFlags = oc->oeFlags;
    if (o->oeFlags & 128) o->oeFlags |= 512;
    if (++r->creationCount == 0) r->creationCount = 1;
    o->creationId = (int16_t)r->creationCount;
    o->hfii = loHandle; o->callRoutine = 1;
    // insert in OI list (newest first)
    ObjInfo *oi_ = &r->oil[oil]; o->oil = oi_;
    o->numPrev = -1; o->numNext = oi_->head;
    if (oi_->head >= 0) r->objs[oi_->head]->numPrev = slot;
    oi_->head = slot; oi_->nObjects++;
    if (o->hfii == -1) o->hfii = oi_->hfii; else if (oi_->hfii == -1) oi_->hfii = o->hfii;
    o->x = cx == INT32_MIN ? lo->x : cx; o->y = cy == INT32_MIN ? lo->y : cy;
    o->layer = layer != -1 ? layer : (lo ? lo->layer : 0);
    if (o->layer >= r->nLayers) o->layer = r->nLayers - 1;
    o->z = ++r->layers[o->layer].zMax;
    o->selNext = -1;
    // roc
    if (o->oeFlags & 560) { o->hasRoc = 1; o->rcScaleX = o->rcScaleY = 1.0f; o->rcAngle = 0; o->rcMovementType = -1; o->rcImage = -1; o->rcOldImage = -1; }
    o->alphaCoef = 1.0f; o->rgbCoef = 0xFFFFFF;
    o->rcDir = dir;
    if (o->oeFlags & 16) { mvt_init_object(r, o, 0, dir, flags); }
    else if (o->hasRoc) { o->rcMovementType = -1; }
    if (o->oeFlags & 32) { o->hasAni = 1; ani_init(r, o); }
    if (o->oeFlags & 512) {                                  // sprite
        o->hasSpr = 1;
        o->rsFlags = (flags & 2) ? RS_HIDDEN : RS_VISIBLE;
        o->rsEffect = def->ink; o->rsEffectParam = def->inkParam;
        if (o->rcMovementType == 0) o->rsFlags |= RS_INACTIVE;
    }
    if (o->oeFlags & 256) {                                  // values
        o->nVals = oc->hasValues ? oc->nValues : 0;
        o->vals = calloc(o->nVals ? o->nVals : 1, sizeof(Value));
        for (int i = 0; i < o->nVals; i++) {
            o->vals[i] = val_int(oc->values[i]);
            if (i < 32 && ((oc->valueFlags >> i) & 1)) o->vals[i] = val_dbl(*(float *)&oc->values[i] * 0 + (double)oc->values[i]);   // flagged doubles are rare
        }
        o->valFlags = oc->valueFlags;
        o->nStrs = oc->nStrings; o->strs = calloc(o->nStrs ? o->nStrs : 1, sizeof(char *));
        for (int i = 0; i < o->nStrs; i++) o->strs[i] = strdup(oc->strings[i] ? oc->strings[i] : "");
    }
    obj_type_init(r, o, flags);
    r->lastCreatedFixed = (o->creationId << 16) | (o->number & 0xffff);
    return o;
}

// type specific init (text, counters, extensions)
void obj_type_init(Run *r, Obj *o, int flags) {
    ObjCommon *oc = o->oc;
    switch (o->type) {
    case 3: case 4:
        o->boxW = oc->tcx; o->boxH = oc->tcy; o->imgW = oc->tcx; o->imgH = oc->tcy;
        o->textMini = 0; o->textFont = -1;
        o->textColor = oc->nTexts > 0 ? oc->texts[0].color : 0;
        o->text = strdup(oc->nTexts > 0 && oc->texts[0].text ? oc->texts[0].text : "");
        o->textFlags = oc->nTexts > 0 ? oc->texts[0].flags : 0;
        if (flags & 4) {}                                    // first-text flag
        if (flags & 2) o->rsFlags |= RS_HIDDEN;
        break;
    case 5: case 6: case 7:
        o->boxW = oc->ccx; o->boxH = oc->ccy;
        o->cMini = oc->ctMini; o->cMaxi = oc->ctMaxi; o->counter = val_int(oc->ctInit);
        o->ctrColor1 = oc->cColor1; o->ctrColor2 = oc->cColor2;
        if (o->type == 5) o->counter = val_int(r->game->scoreInit);
        if (o->type == 6) o->counter = val_int(r->game->livesInit);
        ctr_zone_info(r, o);
        break;
    default:
        if (o->type >= 32) ext_create(r, o);
        break;
    }
}

// compute extent of counters (image digits)
void ctr_zone_info(Run *r, Obj *o) {
    ObjCommon *oc = o->oc;
    o->imgW = 1; o->imgH = 1;
    if (!oc->hasCounters) return;
    int dt = oc->cDispType; int vInt = val_toint(o->counter);
    if (dt == 1) {
        char buf[64]; snprintf(buf, sizeof buf, "%d", vInt);
        int dx = 0, dy = 0;
        for (const char *p = buf; *p; p++) {
            int img = 0; char c = *p;
            if (c == '-') img = oc->frames[10]; else if (c == '.') img = oc->frames[12]; else if (c == '+') img = oc->frames[11];
            else if (c >= '0' && c <= '9') img = oc->frames[c - '0'];
            ImgInfo *ii = r->host->img_info ? r->host->img_info(img) : NULL;
            if (ii) { dx += ii->w; if (ii->h > dy) dy = ii->h; }
        }
        o->imgW = dx; o->imgH = dy; o->imgHX = dx; o->imgHY = dy;
    } else if (dt == 2 || dt == 3) {
        int nbl = dt == 2 ? o->boxH : o->boxW; int mx = o->cMaxi, mn = o->cMini;
        int fr = mx > mn ? ((vInt - mn) * nbl) / (mx - mn) : 0; o->cFrame = fr;
        if (dt == 3) { o->imgHY = 0; o->imgH = o->boxH; o->imgW = fr; o->imgHX = (oc->cDispFlags & 256) ? fr - o->boxW : 0; }
        else { o->imgHX = 0; o->imgW = o->boxW; o->imgH = fr; o->imgHY = (oc->cDispFlags & 256) ? fr - o->boxH : 0; }
    } else if (dt == 4) {
        int n = oc->nFrames - 1; int mx = o->cMaxi, mn = o->cMini;
        int fr = mx > mn ? ((vInt - mn) * n) / (mx - mn) : 0; if (fr >= oc->nFrames) fr = oc->nFrames - 1; if (fr < 0) fr = 0; o->cFrame = fr;
        ImgInfo *ii = r->host->img_info ? r->host->img_info(oc->frames[fr]) : NULL;
        if (ii) { o->imgW = o->boxW = ii->w; o->imgH = o->boxH = ii->h; o->imgHX = ii->hx; o->imgHY = ii->hy; }
    } else { o->imgW = o->boxW; o->imgH = o->boxH; }
}

void run_destroy_object(Run *r, Obj *o) {
    if (!o || o->destroyed) return;
    o->destroyed = 1;
    ObjInfo *oi_ = o->oil;
    if (o->numPrev >= 0) r->objs[o->numPrev]->numNext = o->numNext; else oi_->head = o->numNext;
    if (o->numNext >= 0) r->objs[o->numNext]->numPrev = o->numPrev;
    oi_->nObjects--;
    r->objs[o->number] = NULL; r->nObjs--;
    // drop from any selection
    if (oi_->selEpoch == r->curEpoch) for (int i = 0; i < oi_->nSel; i++) if (oi_->sel[i] == o->number) { memmove(&oi_->sel[i], &oi_->sel[i + 1], (oi_->nSel - i - 1) * sizeof(int)); oi_->nSel--; break; }
    if (o->type >= 32) ext_destroy(r, o);
    mvt_free(o);
    for (int i = 0; i < o->nVals; i++) free(o->vals[i].s);
    free(o->vals); for (int i = 0; i < o->nStrs; i++) free(o->strs[i]); free(o->strs); free(o->text);
    o->destroyed = 2;
    // objects are leaked-free'd lazily: keep struct alive until end of loop (events may still reference it)
    r->graveyard[r->nGrave++ % 256] = o;
}

// ---------------------------------------------------------------- frame start
Run *run_create(Game *g, Host *h) {
    Run *r = calloc(1, sizeof(Run));
    r->game = g; r->host = h; r->winW = g->width; r->winH = g->height;
    r->maxObjs = MAXOBJ; r->objs = calloc(r->maxObjs, sizeof(Obj *));
    r->nGvals = g->nGlobalValues; r->gvals = calloc(r->nGvals ? r->nGvals : 1, sizeof(Value));
    for (int i = 0; i < r->nGvals; i++) r->gvals[i] = val_int(g->globalValues[i]);
    r->nGstrs = g->nGlobalStrings + 8; r->gstrs = calloc(r->nGstrs, sizeof(char *));
    for (int i = 0; i < r->nGstrs; i++) r->gstrs[i] = strdup(i < g->nGlobalStrings && g->globalStrings[i] ? g->globalStrings[i] : "");
    r->rand = 12345;
    return r;
}

static int frame_obj_cmp_dummy;

int run_start_frame(Run *r, int fi) {
    if (fi < 0 || fi >= r->game->nFramesLoaded) return -1;
    // free previous frame objects
    for (int i = 0; i < r->maxObjs; i++) if (r->objs[i]) { run_destroy_object(r, r->objs[i]); }
    r->nObjs = 0;
    Frame *f = &r->game->frames[fi]; r->frame = f; r->frameIndex = fi; r->ev = &f->ev;
    r->levelW = f->width; r->levelH = f->height; r->winX = r->winY = 0; r->dispPending = 0;
    free(r->oil); r->nOil = 0;
    // current OIs: those used by LOs of type >= 2, in OIList order
    uint8_t *cur = calloc(r->game->nOI ? r->game->nOI : 1, 1);
    for (int i = 0; i < f->nLOs; i++) { int idx = r->game->oiByHandle[f->los[i].oi]; if (idx >= 0 && r->game->ois[idx].type >= 2) cur[idx] = 1; }
    r->oiToOil = realloc(r->oiToOil, sizeof(int) * (r->game->oiMaxHandle ? r->game->oiMaxHandle : 1));
    for (int i = 0; i < r->game->oiMaxHandle; i++) r->oiToOil[i] = -1;
    int n = 0; for (int i = 0; i < r->game->nOI; i++) if (cur[i]) n++;
    r->oil = calloc(n ? n : 1, sizeof(ObjInfo)); r->nOil = 0;
    for (int i = 0; i < r->game->nOI; i++) {
        if (!cur[i]) continue;
        OIDef *d = &r->game->ois[i]; ObjInfo *o = &r->oil[r->nOil];
        o->oi = d->handle; o->type = d->type; o->index = r->nOil; o->def = d; o->oc = d->oc; o->head = -1; o->hfii = -1; o->name = d->name;
        int q = 0; while (q < 8 && !(d->oc->quals[q] & 0x8000 ? 0 : 0)) { if (d->oc->quals[q] & (int16_t)0x8000) break; o->quals[q] = d->oc->quals[q]; q++; }
        while (q < 8) o->quals[q++] = -1;
        o->limitFlags = -1;
        r->oiToOil[d->handle] = r->nOil++;
    }
    free(cur);
    // qualifiers
    r->nQuals = f->ev.nQualifiers; r->quals = calloc(r->nQuals ? r->nQuals : 1, sizeof(QualList));
    for (int qi = 0; qi < r->nQuals; qi++) {
        int qn = f->ev.qualifiers[qi].oi & 0x7fff;
        QualList *ql = &r->quals[qi]; ql->oils = calloc(r->nOil + 1, sizeof(int)); ql->n = 0;
        for (int k = 0; k < r->nOil; k++) {
            if (r->oil[k].type != f->ev.qualifiers[qi].type) continue;
            for (int q = 0; q < 8 && r->oil[k].quals[q] != -1; q++) if (r->oil[k].quals[q] == qn) { ql->oils[ql->n++] = k; break; }
        }
    }
    // layers
    r->nLayers = f->nLayers; r->layers = calloc(r->nLayers ? r->nLayers : 1, sizeof(RLayer));
    for (int i = 0; i < r->nLayers; i++) { r->layers[i].dwOptions = f->layers[i].options; r->layers[i].xCoef = f->layers[i].xCoef; r->layers[i].yCoef = f->layers[i].yCoef; r->layers[i].zMax = 1; }
    // groups: inactive flags
    ev_prepare(r);
    // create objects
    for (int i = 0; i < f->nLOs; i++) {
        LevObj *lo = &f->los[i]; if (lo->type < 2) continue;
        OIDef *d = run_oidef(r, lo->oi); if (!d || !d->oc) continue;
        ObjCommon *oc = d->oc; int cf = 8;
        if (lo->parentType == 0) {
            if (lo->type == 3) cf |= 4;
            if (!(oc->flags2 & 8)) { if (lo->type != 4) cf |= 2; }
            if (!(oc->oeFlags & 131072)) run_create_object(r, lo->handle, lo->oi, INT32_MIN, INT32_MIN, -1, cf, -1);
        }
    }
    r->loopCount = 0; r->timer = 0; r->firstLoop = 1; r->gotoFrame = -1; r->quitFlag = 0; r->eventCount = 0; r->nDestroy = 0;
    r->mvtTimerCoef = 0;
    ev_frame_start(r);
    return 0;
}
