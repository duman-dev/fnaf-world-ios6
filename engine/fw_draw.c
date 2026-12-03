// fw_draw.c - frame rendering: layers, backdrops, sprites, text, counters via the Host interface.
#include "fw_run.h"
#include "fw_internal.h"
#include <math.h>

static int layer_visible(Run *r, int l) { return (r->layers[l].dwOptions & 131088) == 16 || ((r->layers[l].dwOptions & 16) && !(r->layers[l].dwOptions & 131072)); }

static void draw_image(Run *r, int img, float x, float y, Obj *o, float lx, float ly) {
    if (img < 0) return;
    DrawImg d = { img, x, y, 1, 1, 0, 0, 0, 1.0f, 0xFFFFFF };
    if (o) {
        d.scaleX = o->rcScaleX; d.scaleY = o->rcScaleY; d.angle = o->rcAngle;
        d.ink = o->rsEffect & 0xfff; d.inkParam = o->rsEffectParam; d.alpha = o->alphaCoef; d.tint = o->rgbCoef;
        if (d.ink == 1) { float a = 1.0f - o->rsEffectParam / 128.0f; if (a < 0) a = 0; d.alpha *= a; }
        if (o->rsEffect & 0x1000) {                                   // RGBA filter: alpha byte + BGR tint
            uint32_t p = (uint32_t)o->rsEffectParam; float a = ((p >> 24) & 255) / 255.0f; if (a <= 0) return;
            d.alpha *= a; d.tint = ((p & 255) << 16) | (p & 0xff00) | ((p >> 16) & 255);
        }
    }
    if (d.alpha <= 0.0f) return;
    r->host->draw_image(&d);
}

static void draw_counter(Run *r, Obj *o, float x, float y) {
    ObjCommon *oc = o->oc; if (!oc->hasCounters) return;
    if (FWENV("FWDRAWC")) fprintf(stderr, "CNT %s %.0f,%.0f dt=%d\n", o->def->name ? o->def->name : "?", x, y, oc->cDispType);
    int dt = oc->cDispType; int v = val_toint(o->counter);
    if (dt == 1) {
        char buf[64]; snprintf(buf, sizeof buf, "%d", v);
        float px = x - o->imgHX;
        for (const char *p = buf; *p; p++) {
            int img = -1; char c = *p;
            if (c == '-') img = oc->frames[10]; else if (c == '.') img = oc->frames[12]; else if (c == '+') img = oc->frames[11]; else if (c >= '0' && c <= '9') img = oc->frames[c - '0'];
            ImgInfo *ii = img >= 0 ? r->host->img_info(img) : NULL;
            if (ii) { draw_image(r, img, px + ii->hx, y - o->imgHY + ii->hy, NULL, 0, 0); px += ii->w; }
        }
    } else if (dt == 4) {
        if (o->cFrame >= 0 && o->cFrame < oc->nFrames) draw_image(r, oc->frames[o->cFrame], x, y, NULL, 0, 0);
    } else if (dt == 2 || dt == 3) {
        r->host->fill_rect(x - o->imgHX, y - o->imgHY, (float)o->imgW, (float)o->imgH, (uint32_t)o->ctrColor1, 1.0f);
    } else if (dt == 0 || dt == 5) {
        char buf[64]; snprintf(buf, sizeof buf, "%d", v);
        r->host->draw_text(buf, x - o->imgHX, y - o->imgHY, (float)o->boxW, (float)o->boxH, run_font(r, oc->cFont), (uint32_t)o->ctrColor1, 0, 1.0f);
    }
}

static void draw_obj(Run *r, Obj *o, float ox, float oy) {
    if (o->hasSpr && (o->rsFlags & (RS_HIDDEN))) return;
    if (o->def && o->def->name && o->def->name[0] == 'b' && !strncmp(o->def->name, "box ", 4)) return;   // 'box *' helper objects (shader-source overlays) are never drawn
    float x = (float)(o->x) - ox, y = (float)(o->y) - oy;
    switch (o->type) {
    case 2: {
        float rad = sqrtf((float)o->imgW * o->imgW + (float)o->imgH * o->imgH); float sc = fmaxf(fabsf(o->rcScaleX), fabsf(o->rcScaleY)); if (sc < 1.0f) sc = 1.0f; rad = rad * sc + 8.0f;
        if (x + rad < 0 || y + rad < 0 || x - rad > (float)r->winW || y - rad > (float)r->winH) break;      // fully off-screen: skip (big saver in the overworld/battle frame)
        if (FWENV("FWDRAWC")) fprintf(stderr, "OBJ %s layer=%d %.0f,%.0f %dx%d\n", o->def->name ? o->def->name : "?", o->layer, x, y, o->imgW, o->imgH);
        { extern int hud_btn(Run *r, const Obj *o, float *dx, float *sc); extern void hud_draw_off(const Obj *o, float dx, float sc, float *ox, float *oy); float bdx, bsc;
          if (hud_btn(r, o, &bdx, &bsc)) { float ox, oy, sx = o->rcScaleX, sy = o->rcScaleY; hud_draw_off(o, bdx, bsc, &ox, &oy);
              ((Obj *)o)->rcScaleX = sx * bsc; ((Obj *)o)->rcScaleY = sy * bsc; draw_image(r, o->rcImage, x + ox, y + oy, o, 0, 0); ((Obj *)o)->rcScaleX = sx; ((Obj *)o)->rcScaleY = sy; break; } }
        draw_image(r, o->rcImage, x, y, o, 0, 0); leader_done: break; }
    case 3: case 4:
        if (o->text && o->text[0]) r->host->draw_text(o->text, x, y, (float)o->boxW, (float)o->boxH, run_font(r, o->textFont >= 0 ? o->textFont : (o->oc->nTexts ? o->oc->texts[0].font : 0)), o->textColor, o->textFlags, o->alphaCoef);
        break;
    case 5: case 6: case 7: draw_counter(r, o, x, y); break;
    default: break;
    }
}

void run_draw(Run *r) {
    Frame *f = r->frame; if (!f) return;
    r->host->fill_rect(0, 0, (float)r->winW, (float)r->winH, (uint32_t)f->background, 1.0f);
    int *order = malloc(sizeof(int) * (r->maxObjs + 1));
    for (int l = 0; l < r->nLayers; l++) {
        if (!layer_visible(r, l)) continue;
        if (FWENV("FWLAYERS") && !((atoi(FWENV("FWLAYERS")) >> l) & 1)) continue;
        if (l == 2) { extern void egg_draw_dog(Run *r); egg_draw_dog(r); }   // start-screen easter egg sits behind the character art
        RLayer *ly = &r->layers[l];
        float ox = r->winX * (ly->xCoef), oy = r->winY * (ly->yCoef);
        // backdrops in LO order
        for (int i = 0; i < f->nLOs; i++) {
            LevObj *lo = &f->los[i]; if (lo->layer != l || lo->type > 1) continue;
            OIDef *d = run_oidef(r, lo->oi); if (!d) continue;
            float x = lo->x - ox, y = lo->y - oy;
            if (x > r->winW + 4096 || y > r->winH + 4096) continue;
            if (d->type == 1) {
                ImgInfo *ii = r->host->img_info(d->image); if (!ii) continue;
                if (x + ii->w < 0 || y + ii->h < 0 || x > r->winW || y > r->winH) continue;
                if ((d->ink & 0xffff) == 0x1000 && (((uint32_t)d->inkParam) >> 24) == 0) continue;     // RGBA filter with alpha 0: invisible
                DrawImg dr = { d->image, x + ii->hx, y + ii->hy, 1, 1, 0, d->ink & 0xfff, d->inkParam, 1.0f, 0xFFFFFF };
                if ((d->ink & 0xffff) == 0x1000) { dr.alpha = (((uint32_t)d->inkParam) >> 24) / 255.0f; dr.tint = (uint32_t)d->inkParam & 0xFFFFFF; dr.ink = 0; }
                if (dr.ink == 1) { dr.alpha = 1.0f - d->inkParam / 128.0f; if (dr.alpha < 0) dr.alpha = 0; }
                if (FWENV("FWDRAWC")) fprintf(stderr, "BD layer=%d img=%d ink=%d %.0f,%.0f %dx%d %s\n", l, d->image, d->ink & 0xffff, x, y, ii->w, ii->h, d->name ? d->name : "");
                r->host->draw_image(&dr);
            } else if (d->type == 0) {
                if (d->shape == 1 && d->fill == 0) continue;
                if (d->fill == 3 && d->image >= 0) {            // image fill (tiled) - draw once
                    ImgInfo *ii = r->host->img_info(d->image); if (!ii) continue;
                    if (FWENV("FWDRAWC")) fprintf(stderr, "TILE layer=%d img=%d at %.0f,%.0f size %dx%d tile %dx%d\n", l, d->image, x, y, d->cx, d->cy, ii->w, ii->h);
                    int yy0 = 0, xx0 = 0; if (ii->h > 0 && y < 0) yy0 = ((int)(-y) / ii->h) * ii->h; if (ii->w > 0 && x < 0) xx0 = ((int)(-x) / ii->w) * ii->w;
                    for (int yy = yy0; yy < d->cy && y + yy < r->winH; yy += ii->h) for (int xx = xx0; xx < d->cx && x + xx < r->winW; xx += ii->w) { DrawImg dr = { d->image, x + xx + ii->hx, y + yy + ii->hy, 1, 1, 0, 0, 0, 1.0f, 0xFFFFFF }; r->host->draw_image(&dr); }
                } else r->host->fill_rect(x, y, (float)d->cx, (float)d->cy, (uint32_t)d->color1, 1.0f);
            }
        }
        // objects by z
        int n = 0;
        for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->layer == l && o->type >= 2) order[n++] = i; }
        for (int a = 1; a < n; a++) { int k = order[a]; int b = a - 1; while (b >= 0 && (r->objs[order[b]]->z > r->objs[k]->z)) { order[b + 1] = order[b]; b--; } order[b + 1] = k; }
        {   // battle party: members lower on screen are drawn in front (stops sprites stacking in the wrong order after SWITCH)
            int slots[16], ns = 0;
            for (int a = 0; a < n && ns < 16; a++) { Obj *o = r->objs[order[a]]; if (o->def && o->def->name && o->type == 2 && !(o->rsFlags & RS_HIDDEN) && !strcmp(o->def->name, "plr character")) slots[ns++] = a; }
            for (int a = 1; a < ns; a++) { int v = order[slots[a]]; int b = a - 1; while (b >= 0 && r->objs[order[slots[b]]]->y > r->objs[v]->y) { order[slots[b + 1]] = order[slots[b]]; b--; } order[slots[b + 1]] = v; }
        }
        for (int a = 0; a < n; a++) draw_obj(r, r->objs[order[a]], ox, oy);
    }
    free(order);
    if (r->hotList && r->host->prefetch) { int tries = 0; while (r->hotPos < r->hotN && tries++ < 64) { if (!r->host->prefetch(r->hotList[r->hotPos])) break; r->hotPos++; } }
    { extern void egg_draw_popup(Run *r); egg_draw_popup(r); extern void dbg_draw(Run *r); dbg_draw(r); }
}
