// fw_joy.c - overworld joystick modes (debug menu cycles them; the choice is remembered in "fw6cheats"):
//   0 Smooth  (default) fixed stick bottom-left, any touch in the left strip works; real finger angle (32 directions), constant walking speed
//   1 Classic the game's own sector state machine with a stick that appears under the thumb and follows it when it strays far
//   2 Analog  like the Foxy-fighters plane: stick under the thumb, speed grows with the distance from the centre
//   3 D-pad   fixed stick used as four arrow keys (up/down/left/right); sliding the thumb switches between them
#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
#include <math.h>

int g_joyMode;
extern void cheats_init(void);
static int joyTouch = -1;
static int floating(void) { return g_joyMode == 1 || g_joyMode == 2; }

#define ZONE_RIGHT 340                      // left strip of the screen (game coords)
#define ZONE_TOP 105
#define SPEED_CONST 16                      // the overworld's own walking speed
#define DEAD_SMOOTH 9.0f
#define DEAD_DPAD 14.0f

static Obj *find_obj(Run *r, const char *name) {
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def && o->def->name && !strcmp(o->def->name, name)) return o; }
    return NULL;
}

void joy_float(Run *r, int id, int x, int y) {
    cheats_init();
    if (!r->frame || r->frameIndex < 4 || r->frameIndex > 8) { joyTouch = -1; return; }
    if (joyTouch >= 0 && joyTouch < 8 && r->touch[joyTouch].down) return;            // joystick already held by another finger
    Obj *body = find_obj(r, "obj joy body"), *sp = find_obj(r, "obj joy bsprite");
    if (!body || !sp || (sp->rsFlags & 1)) return;                                    // joystick not on screen (battle, menus)
    if (!floating()) { if (x < ZONE_RIGHT && y >= ZONE_TOP) joyTouch = id; return; }  // fixed stick: stays bottom-left, the hit zone is widened (joy_touch_zone)
    if (x > 460 || y < 110 || y > 470) return;                                        // floating: left half, below the HUD buttons
    int cx = x < 90 ? 90 : x, cy = y > 410 ? 410 : y;
    if (cx > 440) cx = 440;
    if (cy < 130) cy = 130;
    static const char *names[4] = { "obj joy body", "obj joy radius", "obj joy bsprite", "obj joy stick" };
    for (int n = 0; n < 4; n++) { Obj *o = find_obj(r, names[n]); if (!o) continue; o->x = r->winX + cx; o->y = r->winY + cy; o->rcChanged = 1; }
    joyTouch = id;
}

// While the thumb is down the touch zone follows it so it never loses the finger. Floating modes also drag the stick base along once the thumb is more
// than FOLLOW_R away; fixed modes keep the base where it is.
#define FOLLOW_R 100.0f
void joy_follow(Run *r, int id, int x, int y) {
    if (id != joyTouch || !r->frame || r->frameIndex < 4 || r->frameIndex > 8) return;
    Obj *body = find_obj(r, "obj joy body"); if (!body) return;
    if (!floating()) return;
    float bx = (float)(body->x - r->winX), by = (float)(body->y - r->winY);
    float dx = x - bx, dy = y - by, d2 = dx * dx + dy * dy;
    if (d2 <= FOLLOW_R * FOLLOW_R) return;
    float d = sqrtf(d2), k = (d - FOLLOW_R) / d;
    float nx = bx + dx * k, ny = by + dy * k;
    if (nx < 90) nx = 90; if (nx > 440) nx = 440; if (ny < 130) ny = 130; if (ny > 410) ny = 410;
    int sx = (int)(nx - bx), sy = (int)(ny - by); if (!sx && !sy) return;
    static const char *names[3] = { "obj joy body", "obj joy radius", "obj joy bsprite" };      // the stick itself is placed by the game from the angle
    for (int n = 0; n < 3; n++) { Obj *o = find_obj(r, names[n]); if (!o) continue; o->x += sx; o->y += sy; o->rcChanged = 1; }
}

// Fixed modes: the invisible 240 px "body" hit area counts the whole left strip of the screen (below the HUD) as being on the stick. -1 = rule not applicable.
int joy_touch_zone(Run *r, const Obj *o, int px, int py) {
    if (floating() || r->frameIndex < 4 || r->frameIndex > 8 || !o->def || !o->def->name || strcmp(o->def->name, "obj joy body")) return -1;
    int sx = px - r->winX, sy = py - r->winY;
    return sx >= 0 && sx < ZONE_RIGHT && sy >= ZONE_TOP && sy < 480;
}

// Drives the player hitbox straight from the thumb (modes 0, 2, 3), after the game's events of each step so the next movement step uses it. Only while
// the game itself reports the stick as pressed (flag 0 of the hitbox), so menus and dialogues are never affected.
void joy_drive(Run *r) {
    if (g_joyMode == 1 || r->frameIndex != 4 || joyTouch < 0 || joyTouch >= 8 || !r->touch[joyTouch].down) return;
    Obj *hb = find_obj(r, "plr hitbox"), *rad = find_obj(r, "obj joy radius"); if (!hb || !rad || !hb->mvt || !(hb->valFlags & 1)) return;
    float bx = (float)(rad->x - r->winX), by = (float)(rad->y - r->winY);
    float dx = r->touch[joyTouch].x - bx, dy = r->touch[joyTouch].y - by, dist = sqrtf(dx * dx + dy * dy);
    if (g_joyMode == 3) {                                                               // D-pad: four arrow keys, the dominant axis wins (sliding switches)
        static int lastDir = -1;
        if (dist < DEAD_DPAD) { lastDir = -1; mvt_set_speed(r, hb, 0); return; }
        int cur = fabsf(dx) >= fabsf(dy) ? (dx > 0 ? 0 : 16) : (dy < 0 ? 8 : 24);       // right / left / up / down (32-direction numbers)
        if (lastDir >= 0 && cur != lastDir) {                                           // small hysteresis near the diagonals
            float a = fabsf(dx), b = fabsf(dy); if (a > b ? (a < b * 1.25f) : (b < a * 1.25f)) cur = lastDir;
        }
        lastDir = cur; mvt_set_dir(r, hb, cur); mvt_set_speed(r, hb, SPEED_CONST); return;
    }
    float dead = g_joyMode == 2 ? 7.0f : DEAD_SMOOTH;
    if (dist < dead) { mvt_set_speed(r, hb, 0); return; }
    float ang = atan2f(-dy, dx); if (ang < 0) ang += 6.2831853f;
    int dir = (int)(ang * 32.0f / 6.2831853f + 0.5f) & 31;
    int sp = SPEED_CONST;
    if (g_joyMode == 2) { sp = (int)(dist * 0.32f + 0.5f); if (sp < 2) sp = 2; if (sp > 22) sp = 22; }
    mvt_set_dir(r, hb, dir); mvt_set_speed(r, hb, sp);
}
