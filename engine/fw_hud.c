// fw_hud.c - touch-friendly buttons: the top HUD buttons (PARTY / CHIPS / BYTES / OPTIONS) are drawn bigger and centred
// on the screen (clear of the HP bars); back/done/reset/... buttons are drawn bigger too. Every button gets a padded hit area.
#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>

int hud_btn(Run *r, const Obj *o, float *dx, float *sc) {
    if (o->type != 2 || !o->def || !o->def->name) return 0;
    const char *n = o->def->name;
    *dx = 0;
    if (n[0] == 'h' && n[1] == 'u' && n[2] == 'd' && n[3] == ' ') {
        int ow = !strcmp(n + 4, "options");
        if (r->frameIndex == 4) {                                   // overworld: four buttons centred (centres 190/330/470/610)
            *sc = 1.18f;
            if (!strcmp(n + 4, "party")) { *dx = -132; return 1; }
            if (!strcmp(n + 4, "chips")) { *dx = -108; return 1; }
            if (!strcmp(n + 4, "bytes")) { *dx = -84; return 1; }
            if (ow) { *dx = -60; return 1; }
        } else if (ow) { *sc = 1.2f; return 1; }
        return 0;
    }
    if (n[0] == 'b' && n[1] == 't' && n[2] == 't' && n[3] == ' ') {
        if (!strcmp(n + 4, "return")) { *sc = 1.28f; return 1; }      // only the small back arrow: the other buttons (done/reset/apply...) are already big and sit flush against the screen edge / each other
    }
    return 0;
}

// hit test used for clicks/hover: scaled rect + padding (finger-sized)
int hud_hit(const Obj *o, float dx, float sc, int px, int py) {
    float cx = o->x - o->imgHX + o->imgW * 0.5f + dx, cy = o->y - o->imgHY + o->imgH * 0.5f;
    float hw = o->imgW * sc * 0.5f + 4, hh = o->imgH * sc * 0.5f + 6;
    return px >= cx - hw && px < cx + hw && py >= cy - hh && py < cy + hh;
}

// where to draw so the scaled image stays centred on the same point
void hud_draw_off(const Obj *o, float dx, float sc, float *ox, float *oy) {
    *ox = dx - (o->imgW * 0.5f - o->imgHX) * (sc - 1.0f);
    *oy = -(o->imgH * 0.5f - o->imgHY) * (sc - 1.0f);
}
