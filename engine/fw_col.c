// fw_col.c - collision queries (bounding box + optional pixel mask through the host). Event-style collision
// triggering is replaced by state queries evaluated from conditions.
#include "fw_ev.h"

typedef struct { int x, y, w, h; int image; int layer; int type; Obj *obj; } Obst;
static Obst *obst; static int nObst, capObst;
static int gridW, gridH; static int *cellHead; static int *cellNext_; static int *cellObst;   // simple per-cell lists
#define CELL 256

static void obst_add(Obst o) { if (nObst >= capObst) { capObst = capObst ? capObst * 2 : 256; obst = realloc(obst, capObst * sizeof(Obst)); } obst[nObst++] = o; }

// 1-bit collision masks of obstacle backdrops (build/masks.bin), original resolution
typedef struct { int w, h; const uint8_t *bits; } Mask;
static Mask *masks; static int maskCap; static uint8_t *maskBlob; static int masksTried;
static void masks_load(Run *r) {
    if (masksTried) return; masksTried = 1;
    uint8_t *d = NULL; size_t n = 0;
    if (!r->host->read_asset || r->host->read_asset("masks.bin", &d, &n) != 0 || n < 4) return;
    maskBlob = d; uint32_t cnt = *(uint32_t *)d; const uint8_t *e = d + 4; const uint8_t *data = d + 4 + cnt * 16;
    for (uint32_t i = 0; i < cnt; i++, e += 16) {
        uint16_t h = *(const uint16_t *)e, w = *(const uint16_t *)(e + 2), hh = *(const uint16_t *)(e + 4); uint32_t off = *(const uint32_t *)(e + 8);
        if (h >= maskCap) { int nc = h + 256; masks = realloc(masks, nc * sizeof(Mask)); memset(masks + maskCap, 0, (nc - maskCap) * sizeof(Mask)); maskCap = nc; }
        masks[h].w = w; masks[h].h = hh; masks[h].bits = data + off;
    }
}
static const Mask *mask_for(int img) { return (img >= 0 && img < maskCap && masks[img].bits) ? &masks[img] : NULL; }
// any solid mask pixel inside the (absolute) rectangle, for the mask placed with its top-left at (mx,my)
static int mask_rect_hit(const Mask *m, int mx, int my, int rx, int ry, int rw, int rh) {
    int x0 = rx > mx ? rx : mx, y0 = ry > my ? ry : my, x1 = rx + rw < mx + m->w ? rx + rw : mx + m->w, y1 = ry + rh < my + m->h ? ry + rh : my + m->h;
    if (x0 >= x1 || y0 >= y1) return 0;
    int stride = (m->w + 7) >> 3;
    for (int y = y0; y < y1; y++) { const uint8_t *row = m->bits + (y - my) * stride; for (int x = x0; x < x1; x++) { int px = x - mx; if (row[px >> 3] & (0x80 >> (px & 7))) return 1; } }
    return 0;
}

void col_build_obstacles(Run *r) {
    masks_load(r);
    nObst = 0;
    Frame *f = r->frame;
    for (int i = 0; i < f->nLOs; i++) {
        LevObj *lo = &f->los[i]; OIDef *d = run_oidef(r, lo->oi); if (!d) continue;
        if (d->type == 1 && d->obstacle) {
            ImgInfo *ii = r->host->img_info ? r->host->img_info(d->image) : NULL; if (!ii) continue;
            obst_add((Obst){ lo->x, lo->y, ii->w, ii->h, d->image, lo->layer, 1, NULL });
        } else if (d->type == 0 && d->obstacle) {
            obst_add((Obst){ lo->x, lo->y, d->cx, d->cy, -1, lo->layer, 0, NULL });
        }
    }
    if (FWENV("FWOBST")) for (int i = 0; i < nObst; i++) fprintf(stderr, "OBST %d at %d,%d %dx%d layer=%d img=%d\n", i, obst[i].x, obst[i].y, obst[i].w, obst[i].h, obst[i].layer, obst[i].image);
    free(cellHead); free(cellObst); free(cellNext_);
    gridW = f->width / CELL + 2; gridH = f->height / CELL + 2;
    cellHead = malloc(sizeof(int) * gridW * gridH); for (int i = 0; i < gridW * gridH; i++) cellHead[i] = -1;
    // pass 1: how many (obstacle, cell) pairs; pass 2: fill
    long need = 16;
    for (int i = 0; i < nObst; i++) {
        Obst *o = &obst[i];
        int cx0 = o->x / CELL, cx1 = (o->x + o->w) / CELL, cy0 = o->y / CELL, cy1 = (o->y + o->h) / CELL;
        if (o->x < 0) cx0 = 0; if (o->y < 0) cy0 = 0; if (cx0 < 0) cx0 = 0; if (cy0 < 0) cy0 = 0; if (cx1 >= gridW) cx1 = gridW - 1; if (cy1 >= gridH) cy1 = gridH - 1;
        if (cx1 >= cx0 && cy1 >= cy0) need += (long)(cx1 - cx0 + 1) * (cy1 - cy0 + 1);
    }
    int cap = (int)need; cellObst = malloc(sizeof(int) * cap); cellNext_ = malloc(sizeof(int) * cap); int n = 0;
    for (int i = 0; i < nObst; i++) {
        Obst *o = &obst[i];
        int cx0 = o->x / CELL, cx1 = (o->x + o->w) / CELL, cy0 = o->y / CELL, cy1 = (o->y + o->h) / CELL;
        if (o->x < 0) cx0 = 0; if (o->y < 0) cy0 = 0; if (cx0 < 0) cx0 = 0; if (cy0 < 0) cy0 = 0; if (cx1 >= gridW) cx1 = gridW - 1; if (cy1 >= gridH) cy1 = gridH - 1;
        for (int cy = cy0; cy <= cy1; cy++) for (int cx = cx0; cx <= cx1; cx++) {
            if (n >= cap) break;
            cellObst[n] = i; cellNext_[n] = cellHead[cy * gridW + cx]; cellHead[cy * gridW + cx] = n; n++;
        }
    }
}

static int rect_ov(int ax, int ay, int aw, int ah, int bx, int by, int bw, int bh) { return ax < bx + bw && bx < ax + aw && ay < by + ah && by < ay + ah + 0 && ay + ah > by && by + bh > ay; }

// does object o placed with hotspot at (x,y) overlap an obstacle on its layer?
int col_background(Run *r, Obj *o, int x, int y) {
    int bx = x - o->imgHX, by = y - o->imgHY, bw = o->imgW, bh = o->imgH;
    if (bw <= 0 || bh <= 0) return 0;
    int cx0 = bx / CELL, cx1 = (bx + bw) / CELL, cy0 = by / CELL, cy1 = (by + bh) / CELL;
    if (cx0 < 0) cx0 = 0; if (cy0 < 0) cy0 = 0; if (cx1 >= gridW) cx1 = gridW - 1; if (cy1 >= gridH) cy1 = gridH - 1;
    int simple = (o->rcAngle == 0.0f && o->rcScaleX == 1.0f && o->rcScaleY == 1.0f);
    for (int cy = cy0; cy <= cy1; cy++) for (int cx = cx0; cx <= cx1; cx++) {
        for (int k = cellHead[cy * gridW + cx]; k >= 0; k = cellNext_[k]) {
            Obst *ob = &obst[cellObst[k]];
            if (ob->layer != o->layer) continue;
            if (!(bx < ob->x + ob->w && ob->x < bx + bw && by < ob->y + ob->h && ob->y < by + bh)) continue;
            if (FWENV("FWCOL")) fprintf(stderr, "BKD-OBST img=%d at %d,%d %dx%d\n", ob->image, ob->x, ob->y, ob->w, ob->h);
            if (ob->image < 0) return 1;
            { const Mask *mk = mask_for(ob->image); if (mk) { if (mask_rect_hit(mk, ob->x, ob->y, bx, by, bw, bh)) return 1; continue; } }
            if (!simple || !r->host->mask_hit || o->rcImage < 0) return 1;
            ImgInfo *ii = r->host->img_info(ob->image);
            if (r->host->mask_hit(o->rcImage, x, y, ob->image, ob->x + ii->hx, ob->y + ii->hy)) return 1;
        }
    }
    // active objects acting as obstacles (OEFLAG_BACKGROUND with solid obstacle type)
    for (int i = 0; i < r->maxObjs; i++) {
        Obj *p = r->objs[i]; if (!p || p == o || p->type != 2 || p->layer != o->layer) continue;
        if (!(p->oeFlags & 2) || ((p->oc->flags2 & 48) >> 4) != 1) continue;
        int px = p->x - p->imgHX, py = p->y - p->imgHY;
        if (bx < px + p->imgW && px < bx + bw && by < py + p->imgH && py < by + bh) {
            if (FWENV("FWCOL")) fprintf(stderr, "OBJ-OBST %s at %d,%d %dx%d\n", p->def->name, p->x, p->y, p->imgW, p->imgH);
            if (!simple || !r->host->mask_hit || o->rcImage < 0 || p->rcImage < 0) return 1;
            if (r->host->mask_hit(o->rcImage, x, y, p->rcImage, p->x, p->y)) return 1;
        }
    }
    return 0;
}

int col_obj_obj(Run *r, Obj *a, int ax, int ay, Obj *b) {
    int aw = a->imgW, ah = a->imgH, bw = b->imgW, bh = b->imgH;
    int a0x = ax - a->imgHX, a0y = ay - a->imgHY, b0x = b->x - b->imgHX, b0y = b->y - b->imgHY;
    if (!(a0x < b0x + bw && b0x < a0x + aw && a0y < b0y + bh && b0y < a0y + ah)) return 0;
    int simple = (a->rcAngle == 0.0f && a->rcScaleX == 1.0f && a->rcScaleY == 1.0f && b->rcAngle == 0.0f && b->rcScaleX == 1.0f && b->rcScaleY == 1.0f);
    if (a->type == 2 && b->type == 2 && simple && r->host->mask_hit && a->rcImage >= 0 && b->rcImage >= 0) return r->host->mask_hit(a->rcImage, ax, ay, b->rcImage, b->x, b->y);
    return 1;
}

int hud_btn(Run *r, const Obj *o, float *dx, float *sc); int hud_hit(const Obj *o, float dx, float sc, int px, int py);
int col_point_in_obj(Run *r, Obj *o, int px, int py) {
    { float bdx, bsc; if (hud_btn(r, o, &bdx, &bsc)) return hud_hit(o, bdx, bsc, px, py); }
    { extern int joy_touch_zone(Run *r, const Obj *o, int px, int py); int jz = joy_touch_zone(r, o, px, py); if (jz >= 0) return jz; }
    int x0 = o->x - o->imgHX, y0 = o->y - o->imgHY;
    if (px < x0 || py < y0 || px >= x0 + o->imgW || py >= y0 + o->imgH) return 0;
    if (o->type == 2 && o->rcAngle == 0.0f && o->rcScaleX == 1.0f && o->rcScaleY == 1.0f && r->host->mask_point && o->rcImage >= 0) {
        int a = r->host->mask_point(o->rcImage, px - x0, py - y0); if (a >= 0) return a > 0;
    }
    return 1;
}

void mvt_clear_moveflag(Obj *o);
void col_handle(Run *r, Obj *o) { (void)r; mvt_clear_moveflag(o); }   // newHandle_Collisions resets rmMoveFlag
int mvt_collision_test_position(Run *r, Obj *o, int x, int y) {
    // free (1) unless it would leave the playfield (if bounded) or hit an obstacle
    if (o->oil && (o->oil->limitFlags & 15) != 0 && (o->oil->limitFlags != -1)) {
        int x0 = x - o->imgHX, y0 = y - o->imgHY; int out = 0;
        if (x0 < 0) out |= 1; if (y0 < 0) out |= 4; if (x0 + o->imgW > r->levelW) out |= 2; if (y0 + o->imgH > r->levelH) out |= 8;
        if (out & o->oil->limitFlags) return 0;
    }
    if (o->oil && (o->oil->limitFlags & 16)) return !col_background(r, o, x, y);
    return 1;
}
