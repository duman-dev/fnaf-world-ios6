// fw_mvt.c - movements: static, ball (bounce), path, bullet. (Port of CMove*.java)
#include "fw_run.h"
#include "fw_internal.h"
#include <strings.h>

static const int Cos32[32] = {256,251,236,212,181,142,97,49,0,-49,-97,-142,-181,-212,-236,-251,-256,-251,-236,-212,-181,-142,-97,-49,0,49,97,142,181,212,236,251};
static const int Sin32[32] = {0,-49,-97,-142,-181,-212,-236,-251,-256,-251,-236,-212,-181,-142,-97,-49,0,49,97,142,181,212,236,251,256,251,236,212,181,142,97,49};

typedef enum { MV_STATIC = 0, MV_BALL = 4, MV_PATH = 5, MV_BULLET = 13, MV_EXT = 14, MV_INOUT = 15, MV_PINBALL = 16 } MvKind;

struct Mvt {
    int kind; int mvtNum; MoveDef *def;
    int moveFlag; int bouncing; int stopSpeed; int decValue;
    // ball
    int bSpeed, bBounce, bAngles, bMaskBounce, bSecuCpt, bSecurite, bLastBounce, bBlocked;
    // path
    int tCalculs, tCos, tSin, tLen, tMoveNum, tPause, tSpeed, tXDest, tYDest, tXOrigin, tYOrigin, tXStart, tYStart, tDirection, tFlagBranch;
    MoveDef *tMove;
    int mark1, mark2;
    // bullet
    int blWait; Obj *blShooter;
    uint16_t collisionCount;
    // InAndOut extension
    double pb_x, pb_y, pb_grav, pb_dec, pb_xv, pb_yv; int pb_flags, pb_dflags;
    int io_type, io_dir, io_speed, io_flags, io_destX, io_destY, io_startX, io_startY, io_status; uint32_t io_timerStart, io_stopTimer; double io_angle, io_maxPente;
};

static const int MaskBounce[3] = { -4, -2, -1 };
static const int PlusAngles[6] = { -4, 4, -2, 2, -1, 1 };
static const int PlusAnglesTry[6] = { -4, 4, -4, 4, -4, 4 };
static const int accelerators[] = {2,3,4,6,8,10,12,16,20,24,48,56,64,72,80,88,96,104,112,120,144,160,176,192,208,224,240,256,288,320,352,384,416,448,480,512,544,576,608,640,672,704,736,768,800,832,864,896,928,960,992,1024,1152,1280,1408,1536,1664,1792,1920,2048,2176,2304,2432,2560,2688,2816,2944,3072,3200,3328,3456,3584,3712,3840,3968,4096,4224,4352,4480,4608,4736,4864,4992,5120,5248,5376,5504,5632,5760,5888,6016,6144,6272,6400,6528,6656,6784,6912,7040,7168,7296};

// rebond table (from CMoveBall.rebond_List)
static const int rebond_list[16][32] = {
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31},
  {30,31,0,1,4,3,2,1,0,31,30,29,28,27,26,25,24,23,22,21,20,24,25,26,27,27,28,28,28,28,29,29},
  {24,23,22,21,20,19,18,17,16,15,14,13,12,16,17,18,19,19,20,20,20,20,21,21,22,23,24,25,28,27,26,25},
  {0,31,30,29,28,27,26,25,24,23,22,21,20,19,18,17,16,20,21,22,22,23,24,24,24,24,25,26,27,28,29,30},
  {8,7,6,5,4,8,9,10,11,11,12,12,12,12,13,13,14,15,16,17,20,19,18,17,16,15,14,13,12,11,10,9},
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31},
  {16,15,14,13,12,11,10,9,8,12,13,14,15,15,16,16,16,16,17,17,18,19,20,21,24,23,22,21,20,19,18,17},
  {16,17,18,19,20,21,22,23,24,23,22,21,20,19,18,17,16,17,18,19,20,21,22,23,24,23,22,21,20,19,18,17},
  {3,3,4,4,4,4,5,5,6,7,8,9,12,11,10,9,8,7,6,5,4,3,2,1,0,31,30,29,28,0,1,2},
  {0,0,1,1,2,3,4,5,8,7,6,5,4,3,2,1,0,31,30,29,28,27,26,25,24,28,29,30,31,31,0,0},
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31},
  {0,31,30,29,28,27,26,25,24,25,26,27,28,29,30,31,0,31,30,29,28,27,25,25,24,25,26,27,28,29,30,31},
  {0,4,5,6,7,7,8,8,8,8,9,9,10,11,12,13,16,15,14,13,12,11,10,9,8,7,6,5,4,3,2,1},
  {0,1,2,3,4,5,6,7,8,7,6,5,4,3,2,1,0,1,2,3,4,5,6,7,8,7,6,5,4,3,2,1},
  {16,15,14,13,12,11,10,9,8,9,10,11,12,13,14,15,16,15,14,13,12,11,10,9,8,9,10,11,12,13,14,15},
  {0,1,2,3,4,5,6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,23,24,25,26,27,28,29,30,31}
};
static void rebond_init(void) {}

static int get_accelerator(int a) { if (a <= 100) return accelerators[a]; return a << 8; }

static int tst_position(Run *r, Obj *o, int x, int y, int flag) { (void)flag; return mvt_collision_test_position(r, o, x, y); }

void mvt_init_object(Run *r, Obj *o, int nMove, int dir, int cobFlags) {
    Mvt *m = calloc(1, sizeof(Mvt)); o->mvt = m;
    ObjCommon *oc = o->oc;
    o->rcMovementType = -1;
    if (cobFlags & 1) { free(m); o->mvt = NULL; return; }
    if (oc->nMoves > nMove) {
        MoveDef *d = &oc->moves[nMove]; m->def = d; m->mvtNum = nMove;
        o->rcMovementType = d->type;
        switch (d->type) { case 4: m->kind = MV_BALL; break; case 5: m->kind = MV_PATH; break; case 14: m->kind = (d->module && !strcasecmp(d->module, "InAndOut")) ? MV_INOUT : ((d->module && !strcasecmp(d->module, "pinball")) ? MV_PINBALL : MV_STATIC); break; default: m->kind = MV_STATIC; break; }
        // direction at start
        int das = d->dirStart;
        if (dir < 0 || dir >= 32) {
            int cpt = 0, t = das; for (int n = 0; n < 32; n++) { if (t & 1) cpt++; t >>= 1; }
            if (cpt == 0) dir = 0;
            else { int pick = run_random(r, cpt); t = das; int dd = 0; for (;;) { int b = t & 1; t >>= 1; if (!b || --pick >= 0) dd++; else break; if (dd > 64) { dd = 0; break; } } dir = dd; }
        }
        o->rcDir = dir;
        switch (m->kind) {
        case MV_STATIC: o->rcSpeed = 0; o->rcCheckCollides = 1; o->rcChanged = 1; break;
        case MV_PINBALL: {
            const uint8_t *b = d->extData; int p = 1;
            #define RI2() ({ int v = (int)(b[p] | (b[p+1] << 8) | (b[p+2] << 16) | ((uint32_t)b[p+3] << 24)); p += 4; v; })
            int sp = RI2(), dc = RI2(), gr = RI2(), idir = RI2(), fl = RI2();
            m->pb_x = o->x; m->pb_y = o->y; o->rcSpeed = sp;
            int cpt = 0, t = idir; for (int n = 0; n < 32; n++) { if (t & 1) cpt++; t >>= 1; }
            int dd = 0; if (cpt) { int pick = run_random(r, cpt); t = idir; for (;;) { int bb = t & 1; t >>= 1; if (!bb || --pick >= 0) dd++; else break; if (dd > 64) { dd = 0; break; } } }
            o->rcDir = dd; double ang = o->rcDir * 2 * 3.141592653589793 / 32.0;
            m->pb_grav = gr; m->pb_dec = dc; m->pb_xv = sp * cos(ang); m->pb_yv = -sp * sin(ang);
            m->pb_flags = (fl & 1) ? 0 : 1; o->rcCheckCollides = 1; o->rcChanged = 1; break; }
        case MV_INOUT: {
            const uint8_t *b = d->extData; int p = 1;
            #define RI() ({ int v = (int)(b[p] | (b[p+1] << 8) | (b[p+2] << 16) | ((uint32_t)b[p+3] << 24)); p += 4; v; })
            m->io_type = RI(); m->io_dir = RI(); m->io_speed = RI(); m->io_flags = RI(); m->io_destX = RI(); m->io_destY = RI();
            m->io_angle = m->io_dir * 3.141592653589793 / 180.0; m->io_maxPente = 0;
            if (m->io_flags & 2) { m->io_status = (m->io_flags & 1) ? 3 : 0; m->io_flags &= ~4; } else m->io_status = (m->io_flags & 1) ? 2 : 5;
            o->rcCheckCollides = 1; o->rcChanged = 1; break; }
        case MV_BALL: {
            rebond_init();
            o->calcX = o->calcY = 0; o->rcSpeed = o->rcMaxSpeed = o->rcMinSpeed = d->speed; m->bSpeed = d->speed << 8;
            int dec = d->decel; if (dec) { dec = get_accelerator(dec); o->rcMinSpeed = 0; }
            m->decValue = dec; m->bBounce = d->bounce; m->bAngles = d->angles; m->bMaskBounce = MaskBounce[d->angles < 3 ? d->angles : 0];
            m->bBlocked = 0; m->bLastBounce = -1; m->bSecurite = (100 - d->security) / 8; m->bSecuCpt = m->bSecurite;
            if (d->move == 0) { /* stop at start */ m->stopSpeed = o->rcSpeed | 32768; o->rcSpeed = 0; m->bSpeed = 0; m->moveFlag = 1; }
            o->rcChanged = 1; break; }
        case MV_PATH: {
            m->tMove = d; m->tXStart = o->x; m->tYStart = o->y; m->tDirection = 0; m->tPause = 0; m->mark1 = 0;
            o->rcMinSpeed = d->minSpeed; o->rcMaxSpeed = d->maxSpeed; m->tCalculs = 0;
            // mtGoAvant(0)
            if (d->nSteps > 0) {
                PathStep *s = &d->steps[0]; m->tMoveNum = 0; m->tPause = s->pause; m->tCos = s->cosinus; m->tSin = s->sinus;
                m->tXOrigin = o->x; m->tYOrigin = o->y; m->tXDest = o->x + s->dx; m->tYDest = o->y + s->dy; o->rcDir = s->dir;
                m->tLen = s->length; int speed = s->speed;
                if (m->tPause) { m->tPause *= 20; speed |= 32768; m->stopSpeed = speed; }
                if (m->stopSpeed) speed = 0;
                if (speed != m->tSpeed || speed != 0) { m->tSpeed = speed & 255; m->moveFlag = 1; m->tFlagBranch = 1; }
                o->rcSpeed = m->tSpeed;
            }
            if (d->move == 0 && m->tSpeed) { m->stopSpeed = m->tSpeed | 32768; m->tSpeed = 0; m->moveFlag = 1; }
            o->rcSpeed = m->tSpeed; o->rcChanged = 1;
            if (d->nSteps == 0) { m->stopSpeed = m->stopSpeed ? m->stopSpeed : (m->tSpeed | 32768); m->tSpeed = 0; }
            break; }
        }
    }
    if (o->rcMovementType == -1) { o->rcMovementType = 0; m->kind = MV_STATIC; o->rcDir = 0; o->rcSpeed = 0; o->rcCheckCollides = 1; o->rcChanged = 1; }
}

void mvt_free(Obj *o) { free(o->mvt); o->mvt = NULL; }

extern int col_background(Run *r, Obj *o, int x, int y);
// obstacle-aware wrapper: a ball-moving object that collides with a backdrop obstacle is not allowed to enter it (slides along the wall)
static int new_make_move_raw(Run *r, Obj *o, int speed, int angle);
static int new_make_move(Run *r, Obj *o, int speed, int angle) {
    Mvt *m = o->mvt;
    if (speed == 0 || m->kind != MV_BALL || !o->oil || !(o->oil->limitFlags & 16) || o->imgW <= 0) return new_make_move_raw(r, o, speed, angle);
    { int bx = o->x - o->imgHX, by = o->y - o->imgHY;      // flying in from outside the playfield (e.g. the Foxy fighters plane): border walls must not stop it
      if (bx < 0 || by < 0 || bx + o->imgW > r->levelW || by + o->imgH > r->levelH) return new_make_move_raw(r, o, speed, angle); }
    int ox = o->x, oy = o->y, ocx = o->calcX, ocy = o->calcY;
    int wasFree = !col_background(r, o, ox, oy);
    int res = new_make_move_raw(r, o, speed, angle);
    if (FWENV("FWSTEER")) fprintf(stderr, "MOVE %s speed=%d ang=%d from %d,%d to %d,%d wasFree=%d nowFree=%d\n", o->def->name, speed, angle, ox, oy, o->x, o->y, wasFree, !col_background(r, o, o->x, o->y));
    if (!wasFree || !col_background(r, o, o->x, o->y)) return res;
    // blocked: steer around the obstacle - try the neighbouring directions (up to +-45 degrees) from the starting spot, smallest turn first
    for (int k = 1; k <= 4; k++) for (int sg = -1; sg <= 1; sg += 2) {
        o->x = ox; o->y = oy; o->calcX = ocx; o->calcY = ocy;
        new_make_move_raw(r, o, speed, (angle + sg * k) & 31);
        if (!col_background(r, o, o->x, o->y)) { o->rcChanged = 1; return res; }
    }
    o->x = ox; o->y = oy; o->calcX = ocx; o->calcY = ocy;
    int nx, ny, ncx, ncy; { o->x = ox; o->y = oy; o->calcX = ocx; o->calcY = ocy; new_make_move_raw(r, o, speed, angle); nx = o->x; ny = o->y; ncx = o->calcX; ncy = o->calcY; o->x = ox; o->y = oy; o->calcX = ocx; o->calcY = ocy; }
    if (!col_background(r, o, nx, oy)) { o->x = nx; o->y = oy; o->calcX = ncx; o->calcY = ocy; }         // slide horizontally
    else if (!col_background(r, o, ox, ny)) { o->x = ox; o->y = ny; o->calcX = ocx; o->calcY = ncy; }    // slide vertically
    else { o->x = ox; o->y = oy; o->calcX = ocx; o->calcY = ocy; }                                      // blocked
    o->rcChanged = 1;
    return res;
}
static int new_make_move_raw(Run *r, Obj *o, int speed, int angle) {
    Mvt *m = o->mvt; m->moveFlag = 0;
    if (speed == 0) { col_handle(r, o); return 0; }
    int shift;
    if (r->frame->flags & 32768) shift = (int)(speed * r->mvtTimerCoef * 32.0); else shift = speed << 5;
    angle &= 31;
    while (shift > 2048) {
        int64_t x = ((int64_t)o->x * 65536) | (o->calcX & 65535), y = ((int64_t)o->y * 65536) | (o->calcY & 65535);
        x += (int64_t)Cos32[angle] * 2048; y += (int64_t)Sin32[angle] * 2048;
        o->calcX = (int)x & 65535; o->x = (int)(x >> 16); o->calcY = (int)y & 65535; o->y = (int)(y >> 16);
        col_handle(r, o);
        if (m->moveFlag) break;
        shift -= 2048;
    }
    if (!m->moveFlag) {
        int64_t x = ((int64_t)o->x * 65536) | (o->calcX & 65535), y = ((int64_t)o->y * 65536) | (o->calcY & 65535);
        x += (int64_t)Cos32[angle] * shift; y += (int64_t)Sin32[angle] * shift;
        o->calcX = (int)x & 65535; o->x = (int)(x >> 16); o->calcY = (int)y & 65535; o->y = (int)(y >> 16);
        col_handle(r, o);
    }
    o->rcChanged = 1;
    return m->moveFlag;
}

// ---- path helpers
static void mt_branche(Run *r, Obj *o) {
    Mvt *m = o->mvt; PathStep *s = &m->tMove->steps[m->tMoveNum];
    m->tLen = s->length; int speed = s->speed; int pause = m->tPause;
    if (pause) { m->tPause = pause * 20; speed |= 32768; m->stopSpeed = speed; }
    if (m->stopSpeed) speed = 0;
    if (speed != m->tSpeed || speed != 0) { m->tSpeed = speed & 255; m->moveFlag = 1; m->tFlagBranch = 1; }
    o->rcSpeed = m->tSpeed;
}
static void mt_go_avant(Run *r, Obj *o, int n) {
    Mvt *m = o->mvt;
    if (n >= m->tMove->nSteps) { if (!m->stopSpeed) m->stopSpeed = m->tSpeed | 32768; m->tSpeed = 0; m->moveFlag = 1; return; }
    PathStep *s = &m->tMove->steps[n];
    m->tDirection = 0; m->tMoveNum = n; m->tPause = s->pause; m->tCos = s->cosinus; m->tSin = s->sinus;
    m->tXOrigin = o->x; m->tYOrigin = o->y; m->tXDest = o->x + s->dx; m->tYDest = o->y + s->dy; o->rcDir = s->dir;
    mt_branche(r, o);
}
static void mt_go_arriere(Run *r, Obj *o, int n) {
    Mvt *m = o->mvt;
    if (n >= m->tMove->nSteps) { if (!m->stopSpeed) m->stopSpeed = m->tSpeed | 32768; m->tSpeed = 0; m->moveFlag = 1; return; }
    PathStep *s = &m->tMove->steps[n];
    m->tDirection = 1; m->tMoveNum = n; m->tCos = -s->cosinus; m->tSin = -s->sinus;
    m->tXOrigin = o->x; m->tYOrigin = o->y; m->tXDest = o->x - s->dx; m->tYDest = o->y - s->dy; o->rcDir = (s->dir + 16) & 31;
    mt_branche(r, o);
}
static int mt_the_end(Run *r, Obj *o) { Mvt *m = o->mvt; m->tSpeed = 0; m->stopSpeed = 0; m->moveFlag = 1; return 1; }
static void mt_repos(Run *r, Obj *o) { Mvt *m = o->mvt; if (m->tMove->repos) { o->x = m->tXStart; o->y = m->tYStart; o->rcChanged = 1; } }
static void mt_messages(Run *r, Obj *o) {
    Mvt *m = o->mvt;
    if (m->mark1 == r->loopCount) { r->evCurParam0 = 0; ev_handle_object_event(r, o, (o->type & 0xffff) | (-1310720)); ev_handle_object_event(r, o, (o->type & 0xffff) | (-2293760)); }
    if (m->mark2 == r->loopCount) { r->evCurParam0 = 0; ev_handle_object_event(r, o, (o->type & 0xffff) | (-1376256)); }
}

static int mt_move(Run *r, Obj *o, int step) {
    Mvt *m = o->mvt;
    int step2 = step + m->tCalculs; int step3 = (step2 >> 16) & 65535; int y = m->tLen;
    if (step3 < y) {
        m->tCalculs = step2;
        o->x = ((m->tCos * step3) / 16384) + m->tXOrigin; o->y = ((m->tSin * step3) / 16384) + m->tYOrigin;
        o->rcChanged = 1; col_handle(r, o); return m->moveFlag;
    }
    int step4 = ((step3 - y) << 16) | (step2 & 65535);
    if (m->tSpeed) step4 /= m->tSpeed;
    r->mtVblCount = (short)(r->mtVblCount + (short)(65535 & (step4 >> 5)));
    o->x = m->tXDest; o->y = m->tYDest; o->rcChanged = 1; col_handle(r, o);
    if (m->moveFlag) return 1;
    m->mark1 = r->loopCount; int number = m->tMoveNum; m->tCalculs = 0;
    if (!m->tDirection) {
        int n2 = number + 1;
        if (n2 < m->tMove->nSteps) { mt_go_avant(r, o, n2); mt_messages(r, o); return m->moveFlag; }
        m->mark2 = r->loopCount; m->tMoveNum = n2;
        if (m->tMove->reverse) { m->tDirection = 1; mt_go_arriere(r, o, n2 - 1); mt_messages(r, o); return m->moveFlag; }
        mt_repos(r, o);
        if (m->tMove->loop == 0) { mt_the_end(r, o); mt_messages(r, o); return m->moveFlag; }
        mt_go_avant(r, o, 0); mt_messages(r, o); return m->moveFlag;
    }
    m->tPause = m->tMove->steps[number].pause;
    int n4 = number - 1;
    if (n4 >= 0) { mt_go_arriere(r, o, n4); mt_messages(r, o); return m->moveFlag; }
    mt_repos(r, o);
    if (!m->tDirection) { mt_messages(r, o); return m->moveFlag; }
    if (m->tMove->loop == 0) { mt_the_end(r, o); mt_messages(r, o); return m->moveFlag; }
    m->tDirection = 0; mt_go_avant(r, o, 0); mt_messages(r, o); return m->moveFlag;
}

static void path_move(Run *r, Obj *o) {
    Mvt *m = o->mvt; m->mark1 = 0; o->rcAnim = 1;
    if (o->hasAni) ani_animate(r, o);
    if (m->tSpeed == 0) {
        int pause = m->tPause;
        if (pause == 0) { o->rcSpeed = 0; col_handle(r, o); return; }
        pause -= r->timerDelta;
        if (pause > 0) { m->tPause = pause; o->rcSpeed = 0; col_handle(r, o); return; }
        m->tPause = 0; m->tSpeed = m->stopSpeed & 255; m->stopSpeed = 0; o->rcSpeed = m->tSpeed;
    }
    int calculs = 256;
    if (r->frame->flags & 32768) calculs = (int)(r->mvtTimerCoef * 256.0);
    r->mtVblCount = (short)calculs;
    if (FWENV("FWPATH") && o->number == atoi(FWENV("FWPATH"))) fprintf(stderr, "PATH #%d tSpeed=%d coef=%f calc=%d moveNum=%d\n", o->number, m->tSpeed, r->mvtTimerCoef, m->tCalculs, m->tMoveNum);
    int brk;
    do {
        brk = 0; r->mtVblStep = (short)calculs;
        int calculs2 = (calculs * m->tSpeed) << 5;
        if (calculs2 <= 524288) { calculs = calculs2 & 8388607; r->mtMoveStep = calculs; }
        else { calculs = m->tSpeed ? 16384 / m->tSpeed : 0; r->mtVblStep = (short)calculs; r->mtMoveStep = 524288; }
        m->tFlagBranch = 0;
        int flag = mt_move(r, o, r->mtMoveStep);
        if (flag && !m->tFlagBranch) brk = 1;
        else if (r->mtVblCount == r->mtVblStep) brk = 1;
        else if (r->mtVblCount > r->mtVblStep) { r->mtVblCount = (short)(r->mtVblCount - r->mtVblStep); calculs = r->mtVblCount; }
        else { calculs = (r->mtVblCount * m->tSpeed) << 5; mt_move(r, o, calculs); brk = 1; }
    } while (!brk);
}

// ---- ball
static int mvb_test(Run *r, Obj *o, int dir) {
    int64_t cx = ((int64_t)o->x * 65536) | (o->calcX & 65535), cy = ((int64_t)o->y * 65536) | (o->calcY & 65535);
    int64_t x = (int64_t)(Cos32[dir & 31] * 2048) + cx, y = (int64_t)(Sin32[dir & 31] * 2048) + cy;
    return tst_position(r, o, (int)((uint64_t)x >> 16), (int)((uint64_t)y >> 16), 0);
}

void mvt_bounce(Run *r, Obj *o) {
    Mvt *m = o->mvt; if (m && m->kind == MV_PINBALL) { m->pb_xv = -m->pb_xv; m->pb_yv = -m->pb_yv; return; }
    if (!m || m->kind != MV_BALL) return;
    if (m->stopSpeed || r->loopCount == m->bLastBounce) return;
    m->bLastBounce = r->loopCount;
    if (FWENV("FWBOUNCE")) fprintf(stderr, "BOUNCE %s at %d,%d dir=%d\n", o->def->name, o->x, o->y, o->rcDir);
    int rebond = 0; int x = o->x - 8, y = o->y - 8;
    if (!tst_position(r, o, x, y, m->bBlocked)) rebond |= 1;
    x += 16; if (!tst_position(r, o, x, y, m->bBlocked)) rebond |= 2;
    y += 16; if (!tst_position(r, o, x, y, m->bBlocked)) rebond |= 4;
    if (!tst_position(r, o, x - 16, y, m->bBlocked)) rebond |= 8;
    int dir = rebond_list[rebond][o->rcDir & 31] & m->bMaskBounce;
    if (FWENV("FWBOUNCE")) fprintf(stderr, "  rebond=%d -> dir %d mask=%#x test=%d\n", rebond, dir, m->bMaskBounce, mvb_test(r, o, dir));
    if (!mvb_test(r, o, dir)) {
        int angles = PlusAnglesTry[m->bAngles * 2 + 1]; int ok = 0;
        do {
            dir = (dir - angles) & 31; if (mvb_test(r, o, dir)) { ok = 1; break; }
            dir = (dir + angles * 2) & 31; if (mvb_test(r, o, dir)) { ok = 1; break; }
            dir = (dir - angles) & 31; angles += angles;
        } while (angles <= 16);
        if (!ok) { m->bBlocked = 1; o->rcDir = run_random(r, 32) & m->bMaskBounce; m->bouncing = 1; m->moveFlag = 1; return; }
    }
    m->bBlocked = 0; o->rcDir = dir;
    int rn = run_random(r, 100);
    if (rn < m->bBounce) { int rr = rn >> 2; if (rr < 25) { int d = (rr - 12) & 31 & m->bMaskBounce; if (mvb_test(r, o, d)) { o->rcDir = d; m->bouncing = 1; m->moveFlag = 1; return; } } }
    int d2 = o->rcDir & 7;
    if (m->bSecuCpt != 12) {
        if (d2 == 0) {
            if (--m->bSecuCpt < 0) { int d3 = (o->rcDir + PlusAngles[run_random(r, 2) + m->bAngles * 2]) & 31; if (mvb_test(r, o, d3)) { o->rcDir = d3; m->bSecuCpt = m->bSecurite; } }
        } else m->bSecuCpt = m->bSecurite;
    }
    m->bouncing = 1; m->moveFlag = 1;
}

static void io_anim(Run *r, Obj *o, int anm) { o->rcAnim = anm; if (o->hasAni) ani_animate(r, o); }
static void inout_move(Run *r, Obj *o) {
    Mvt *m = o->mvt;
    if (m->io_maxPente == 0.0) {
        m->io_startX = o->x; m->io_startY = o->y; double maxp;
        if (m->io_destX != 0 || m->io_destY != 0) {
            int vX = m->io_destX - m->io_startX, vY = m->io_destY - m->io_startY;
            maxp = sqrt((double)vX * vX + (double)vY * vY);
            if (maxp == 0.0) m->io_angle = 0.0; else { double a = acos(vX / maxp); m->io_angle = a; if (m->io_destY > m->io_startY) m->io_angle = 6.283185307179586 - a; }
        } else {
            int x = 0, y = 0; maxp = 0.0;
            while (maxp < 100000.0) {
                x = (int)(cos(m->io_angle) * maxp + m->io_startX); y = (int)((-sin(m->io_angle)) * maxp + m->io_startY);
                if (x > r->levelW || y > r->levelH || o->imgW + x < 0 || o->imgH + y < 0) break; maxp += 5.0;
            }
            m->io_destX = x; m->io_destY = y;
        }
        if (maxp == 0.0) maxp = 5.0; m->io_maxPente = maxp;
    }
    if (m->io_flags & 1) { m->io_flags &= ~1; o->x = m->io_destX; o->y = m->io_destY; }
    if (m->io_flags & 4) { io_anim(r, o, 0); return; }
    int dt;
    switch (m->io_status) {
    case 0: o->x = m->io_startX; o->y = m->io_startY; m->io_timerStart = r->timer; m->io_status = 1; break;
    case 1:
        dt = (int)(r->timer - m->io_timerStart);
        if (dt >= m->io_speed) { o->x = m->io_destX; o->y = m->io_destY; m->io_status = 2; }
        else {
            double pente = m->io_type == 0 ? m->io_maxPente * ((double)dt / m->io_speed) : m->io_maxPente - cos(((double)dt / m->io_speed) * 1.5707963267948966) * m->io_maxPente;
            o->x = (int)(cos(m->io_angle) * pente + m->io_startX); o->y = (int)((-sin(m->io_angle)) * pente + m->io_startY);
        }
        o->rcDir = (m->io_dir * 32) / 360; o->rcSpeed = 100; io_anim(r, o, 1); break;
    case 2: io_anim(r, o, 0); break;
    case 3: o->x = m->io_destX; o->y = m->io_destY; m->io_timerStart = r->timer; m->io_status = 4; break;
    case 4:
        dt = (int)(r->timer - m->io_timerStart);
        if (dt >= m->io_speed) { o->x = m->io_startX; o->y = m->io_startY; m->io_status = 5; }
        else {
            double pente = m->io_type == 0 ? m->io_maxPente - ((double)dt / m->io_speed) * m->io_maxPente : m->io_maxPente - sin(((double)dt / m->io_speed) * 1.5707963267948966) * m->io_maxPente;
            o->x = (int)(cos(m->io_angle) * pente + m->io_startX); o->y = (int)((-sin(m->io_angle)) * pente + m->io_startY);
        }
        o->rcDir = (((m->io_dir * 32) / 360) + 16) % 32; o->rcSpeed = 100; io_anim(r, o, 1); break;
    case 5: io_anim(r, o, 0); break;
    case 6: o->x = m->io_startX; o->y = m->io_startY; m->io_status = 5; break;
    case 7: o->x = m->io_destX; o->y = m->io_destY; m->io_status = 2; break;
    }
    o->rcChanged = 1;
}

void mvt_move(Run *r, Obj *o) {
    Mvt *m = o->mvt;
    if (!m) { if (o->hasAni) ani_animate(r, o); return; }
    switch (m->kind) {
    case MV_BALL: {
        m->bouncing = 0; o->rcAnim = 1;
        if (o->hasAni) ani_animate(r, o);
        if (m->decValue && m->bSpeed > 0) {
            int d = m->decValue; if (r->frame->flags & 32768) d = (int)(d * r->mvtTimerCoef);
            int sp = m->bSpeed - d; if (sp < 0) sp = 0; m->bSpeed = sp; o->rcSpeed = sp >> 8;
        }
        new_make_move(r, o, o->rcSpeed, o->rcDir); break; }
    case MV_PATH: path_move(r, o); break;
    case MV_INOUT: inout_move(r, o); break;
    case MV_PINBALL: {
        double dt = (r->frame->flags & 32768) ? r->mvtTimerCoef : 1.0;
        if (m->pb_flags & 1) { o->rcAnim = 0; if (o->hasAni) ani_animate(r, o); break; }
        m->pb_yv += (m->pb_grav / 10.0) * dt;
        double ang; { double vx = m->pb_xv, vy = m->pb_yv; double vec = sqrt(vx * vx + vy * vy); ang = vec == 0 ? 0 : acos(vx / vec); if (vy > 0) ang = 6.283185307179586 - ang; }
        double vec = sqrt(m->pb_xv * m->pb_xv + m->pb_yv * m->pb_yv) - (m->pb_dec / 50.0) * dt; if (vec < 0) vec = 0;
        m->pb_xv = cos(ang) * vec; m->pb_yv = -vec * sin(ang);
        m->pb_x += (m->pb_xv / 10.0) * dt; m->pb_y += (m->pb_yv / 10.0) * dt;
        o->rcSpeed = (int)vec; if (o->rcSpeed > 250) o->rcSpeed = 250;
        o->rcDir = (int)((32.0 * ang) / 6.283185307179586) & 31;
        o->rcAnim = 1; if (o->hasAni) ani_animate(r, o);
        o->x = (int)m->pb_x; o->y = (int)m->pb_y; o->rcChanged = 1; break; }
    case MV_BULLET: {
        if (o->hasAni) ani_animate(r, o);
        new_make_move(r, o, o->rcSpeed, o->rcDir); break; }
    default:
        if (o->hasAni) ani_animate(r, o);
        if (o->rcCheckCollides) { o->rcCheckCollides = 0; col_handle(r, o); }
        break;
    }
}

void mvt_stop(Run *r, Obj *o) {
    Mvt *m = o->mvt; if (!m) return;
    if (FWENV("FWSPD")) fprintf(stderr, "STOP %s#%d G%d t=%u\n", o->def->name, o->number, r->curGroupIdx, (unsigned)r->timer);
    if (m->kind == MV_PINBALL) { m->pb_flags |= 1; return; }
    if (m->kind == MV_INOUT) { m->io_flags |= 4; m->io_stopTimer = r->timer; return; }
    if (m->kind == MV_BALL) { if (m->stopSpeed == 0) { m->stopSpeed = o->rcSpeed | 32768; o->rcSpeed = 0; m->bSpeed = 0; m->moveFlag = 1; } }
    else if (m->kind == MV_PATH) { if (!m->stopSpeed) m->stopSpeed = m->tSpeed | 32768; m->tSpeed = 0; m->moveFlag = 1; }
    else if (m->kind == MV_BULLET) { m->moveFlag = 1; }
}
void mvt_start(Run *r, Obj *o) {
    Mvt *m = o->mvt; if (!m) return;
    if (m->kind == MV_PINBALL) { m->pb_flags &= ~1; return; }
    if (m->kind == MV_INOUT) { if (m->io_flags & 4) { m->io_flags &= ~4; m->io_timerStart += r->timer - m->io_stopTimer; } if (m->io_status == 2) m->io_status = 3; else if (m->io_status == 5) m->io_status = 0; return; }
    if (m->kind == MV_BALL) { int sp = m->stopSpeed; if (sp) { sp &= 32767; o->rcSpeed = sp; m->bSpeed = sp << 8; m->stopSpeed = 0; m->moveFlag = 1; } }
    else if (m->kind == MV_PATH) { if (m->stopSpeed & 32768) { m->tSpeed = m->stopSpeed & 32767; m->tPause = 0; m->stopSpeed = 0; m->moveFlag = 1; } }
}
void mvt_reverse(Run *r, Obj *o) {
    Mvt *m = o->mvt; if (!m) return;
    if (m->kind == MV_PINBALL) { m->pb_xv = -m->pb_xv; m->pb_yv = -m->pb_yv; return; }
    if (m->kind == MV_BALL) { if (!m->stopSpeed) { m->moveFlag = 1; o->rcDir = (o->rcDir + 16) & 31; } }
    else if (m->kind == MV_PATH && !m->stopSpeed) {
        m->moveFlag = 1; int number = m->tMoveNum;
        if (m->tCalculs == 0) {
            m->tDirection = !m->tDirection;
            if (m->tDirection) { if (number == 0) { m->tDirection = 0; return; } mt_go_arriere(r, o, number - 1); }
            else mt_go_avant(r, o, number);
            return;
        }
        m->tDirection = !m->tDirection; m->tCos = -m->tCos; m->tSin = -m->tSin;
        int t = m->tXOrigin; m->tXOrigin = m->tXDest; m->tXDest = t; t = m->tYOrigin; m->tYOrigin = m->tYDest; m->tYDest = t;
        o->rcDir = (o->rcDir + 16) & 31;
        int calc = (m->tCalculs >> 16) & 65535; m->tCalculs = (m->tCalculs & 65535) | ((m->tLen - calc) << 16);
    }
}
void mvt_set_speed(Run *r, Obj *o, int sp) {
    Mvt *m = o->mvt; if (!m) return;
    if (FWENV("FWSPD")) fprintf(stderr, "SPD %s#%d sp=%d G%d t=%u\n", o->def->name, o->number, sp, r->curGroupIdx, (unsigned)r->timer);
    if (FWENV("FWPB") && m->kind == MV_PINBALL) fprintf(stderr, "PB speed=%d dir=%d vx=%.1f vy=%.1f G%d\n", sp, o->rcDir, m->pb_xv, m->pb_yv, r->curGroupIdx); if (sp < 0) sp = 0; if (sp > 250) sp = 250;
    if (m->kind == MV_PINBALL) { o->rcSpeed = sp; double vx = m->pb_xv, vy = m->pb_yv, vec = sqrt(vx * vx + vy * vy), ang = vec == 0 ? (o->rcDir & 31) * 6.283185307179586 / 32.0 : acos(vx / vec); if (vec != 0 && vy > 0) ang = 6.283185307179586 - ang; m->pb_xv = sp * cos(ang); m->pb_yv = -sp * sin(ang); return; }
    if (m->kind == MV_BALL) { o->rcSpeed = sp; m->bSpeed = sp << 8; m->stopSpeed = 0; m->moveFlag = 1; }
    else if (m->kind == MV_PATH) { m->tSpeed = sp; o->rcSpeed = sp; m->moveFlag = 1; }
    else if (m->kind == MV_BULLET) { o->rcSpeed = sp; }
}
void mvt_set_x(Run *r, Obj *o, int x) {
    Mvt *m = o->mvt;
    if (m && m->kind == MV_PINBALL) { m->pb_x -= o->x - x; o->x = x; o->rcChanged = 1; return; }
    if (m && m->kind == MV_PATH) {
        int x2 = o->x; o->x = x; int x3 = x - (x2 - m->tXOrigin); m->tXDest = (m->tXDest - m->tXOrigin) + x3; int old = m->tXOrigin; m->tXOrigin = x3; m->tXStart -= old - x3;
        m->moveFlag = 1; o->rcChanged = 1; o->rcCheckCollides = 1; return;
    }
    if (o->x != x) { o->x = x; if (m) m->moveFlag = 1; o->rcChanged = 1; }
    o->rcCheckCollides = 1;
}
void mvt_set_y(Run *r, Obj *o, int y) {
    Mvt *m = o->mvt;
    if (m && m->kind == MV_PINBALL) { m->pb_y -= o->y - y; o->y = y; o->rcChanged = 1; return; }
    if (m && m->kind == MV_PATH) {
        int y2 = o->y; o->y = y; int y3 = y - (y2 - m->tYOrigin); m->tYDest = (m->tYDest - m->tYOrigin) + y3; int old = m->tYOrigin; m->tYOrigin = y3; m->tYStart -= old - y3;
        m->moveFlag = 1; o->rcChanged = 1; o->rcCheckCollides = 1; return;
    }
    if (o->y != y) { o->y = y; if (m) m->moveFlag = 1; o->rcChanged = 1; }
    o->rcCheckCollides = 1;
}
void mvt_set_dir(Run *r, Obj *o, int d) { if (FWENV("FWPB") && o->mvt && o->mvt->kind == MV_PINBALL) fprintf(stderr, "PB setdir=%d G%d\n", d, r->curGroupIdx); if (o->mvt && o->mvt->kind == MV_PINBALL) { Mvt *m = o->mvt; double vec = sqrt(m->pb_xv * m->pb_xv + m->pb_yv * m->pb_yv), ang = (d * 2.0 * 3.141592653589793) / 32.0; o->rcDir = d & 31; m->pb_xv = cos(ang) * vec; m->pb_yv = -vec * sin(ang); return; } (void)r; if (o->mvt && o->mvt->kind != MV_STATIC) o->rcDir = d & 31; else o->rcDir = d & 31; }
void mvt_select(Run *r, Obj *o, int n) { if (!o->hasRoc) return; if (o->mvt) { free(o->mvt); o->mvt = NULL; } mvt_init_object(r, o, n, o->rcDir, 0); }
void mvt_next(Run *r, Obj *o) { int cur = o->mvt ? o->mvt->mvtNum : 0; if (o->oc->nMoves > cur + 1) mvt_select(r, o, cur + 1); }
int mvt_get_speed(Obj *o) { return o->rcSpeed; }
int mvt_get_dir(Obj *o) { return o->rcDir; }

void mvt_init_bullet(Run *r, Obj *o, Obj *shooter, int speed) {
    if (!o->mvt) o->mvt = calloc(1, sizeof(Mvt));
    Mvt *m = o->mvt; m->kind = MV_BULLET; o->rcMovementType = 13; o->rcSpeed = speed; m->blShooter = shooter; m->blWait = 0;
    o->rcMinSpeed = o->rcMaxSpeed = speed; o->rcChanged = 1;
}

int mvt_get_mark(Obj *o, int which) { return o->mvt ? (which == 2 ? o->mvt->mark2 : o->mvt->mark1) : 0; }
int mvt_num(Obj *o) { return o->mvt ? o->mvt->mvtNum : 0; }
void mvt_debug(Obj *o) { Mvt *m = o->mvt; if (!m) { printf(" nomvt"); return; } printf(" kind=%d tSpeed=%d stopSpeed=%d pause=%d moveNum=%d len=%d nSteps=%d calc=%d", m->kind, m->tSpeed, m->stopSpeed, m->tPause, m->tMoveNum, m->tLen, m->tMove ? m->tMove->nSteps : -1, m->tCalculs); }
void mvt_clear_moveflag(Obj *o) { if (o->mvt) o->mvt->moveFlag = 0; }
