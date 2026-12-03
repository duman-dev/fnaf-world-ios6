// fw_egg.c - start-screen easter egg: a border collie peeks in from the top-left corner. Tap = squeak, 3 quick taps = credits line.
#include "fw_run.h"
#include "fw_internal.h"
#include <math.h>
#include <string.h>

#define EGG_IMG 8772
#define EGG_SND 9999
#define EGG_FRAME 1
#define EGG_CX 134.0f
#define EGG_CY 262.0f
#define EGG_SCALE 0.55f           // about as tall as the little characters
#define EGG_ANGLE 26.0f           // degrees, Fusion CCW => leans to the left

static uint32_t lastTap, creditsUntil; static int taps;

// the intro slides the character art up from below; the dog rides along with it (final resting y of "spr mm characters" is 340)
static float egg_dy(Run *r) {
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def && o->def->name && o->type == 2 && !strcmp(o->def->name, "spr mm characters")) { float dy = (float)(o->y - 340); return dy > 0 ? dy : 0; } }
    return 0;
}
static int egg_ok(Run *r) { return r->frame && r->frameIndex == EGG_FRAME && r->host->img_info && r->host->img_info(EGG_IMG); }

void egg_click(Run *r, int x, int y) {
    if (!egg_ok(r)) return;
    float dx = x - EGG_CX, dy = y - EGG_CY - egg_dy(r);
    if (dx * dx + dy * dy > 62.0f * 62.0f) return;
    uint32_t now = r->timer ? r->timer : 1;
    int fresh = !(lastTap && now - lastTap < 1500);
    taps = fresh ? 1 : taps + 1; lastTap = now;
    if (r->host->play_sound) r->host->play_sound(EGG_SND, -1, 1, 100);
    if (taps >= 3) { taps = 0; creditsUntil = now + 4500; }
}

void egg_draw_dog(Run *r) {
    if (!egg_ok(r)) return;
    uint32_t now = r->timer;
    float pulse = EGG_SCALE;
    if (lastTap && now - lastTap < 260) { float t = (now - lastTap) / 260.0f; pulse = EGG_SCALE * (1.0f + 0.16f * (1.0f - t) * (1.0f - t)); }
    DrawImg d = { EGG_IMG, EGG_CX, EGG_CY + egg_dy(r), pulse, pulse, EGG_ANGLE, 0, 0, 1.0f, 0xFFFFFF };
    r->host->draw_image(&d);
}

void egg_draw_popup(Run *r) {
    if (!egg_ok(r)) { taps = 0; creditsUntil = 0; return; }
    uint32_t now = r->timer;
    if (creditsUntil && now < creditsUntil) {          // centre-screen popup, like the chest pick-up message
        float left = (float)(creditsUntil - now), age = 4500.0f - left;
        float a = left < 500 ? left / 500.0f : (age < 250 ? age / 250.0f : 1.0f);
        float bx = 190, by = 196, bw = 420, bh = 88;
        r->host->fill_rect(bx - 4, by - 4, bw + 8, bh + 8, 0xFFFFFF, 0.92f * a);
        r->host->fill_rect(bx, by, bw, bh, 0x0E3A44, 0.96f * a);
        r->host->fill_rect(bx + 6, by + 6, bw - 12, 3, 0x2F7F8A, 0.8f * a);
        r->host->draw_text("Ported by Duman dev :3", bx, by + 4, bw, bh - 8, run_font(r, 1), 0xFFFFFF, 1 | 4, a);
    }
}
