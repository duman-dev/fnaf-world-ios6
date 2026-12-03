// host_linux.c - software-rendering test host (Linux): renders frames to PPM for visual checks.
#include "fw_run.h"
#include "fw_internal.h"
#include <zlib.h>
#include <time.h>

typedef struct __attribute__((packed)) { uint16_t handle, w, h; int16_t ox, oy; uint16_t ow, oh; int16_t hx, hy, ax, ay; uint32_t off, csize; uint16_t flags; } PakEntry;
static uint8_t *pak; static size_t pakN; static const PakEntry *pidx; static uint32_t pcount; static const uint8_t *pdata; static uint16_t *byHandle; static float pscale = 0.6f;
static ImgInfo *infTab; static int infN;
static uint8_t *fb; static int FW = 800, FH = 480;       // RGBA framebuffer
static uint32_t cacheKeys[1]; 

static uint8_t *slurp(const char *p, size_t *n) { FILE *f = fopen(p, "rb"); if (!f) return NULL; fseek(f, 0, SEEK_END); *n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(*n); if (fread(d, 1, *n, f) != *n) {} fclose(f); return d; }

int hl_init(const char *pakPath, const char *infPath) {
    pak = slurp(pakPath, &pakN); if (!pak) return -1;
    uint32_t hdr[4]; memcpy(hdr, pak + 4, 16); pcount = hdr[1]; pscale = hdr[2] / 1000.0f;
    pidx = (const PakEntry *)(pak + hdr[3]); pdata = pak + hdr[3] + 32 * (size_t)pcount;
    byHandle = calloc(65536, 2); for (uint32_t i = 0; i < pcount; i++) byHandle[pidx[i].handle] = (uint16_t)(i + 1);
    size_t n; uint8_t *inf = slurp(infPath, &n); if (!inf) return -2;
    infN = *(uint32_t *)inf; infTab = (ImgInfo *)(inf + 4);
    fb = calloc(FW * FH, 4);
    return 0;
}
static ImgInfo *hl_img_info(int h) { if (h < 0 || h >= infN) return NULL; return &infTab[h]; }

typedef struct { int h; uint16_t *px; int w, hh; } CacheE;
static CacheE cache[512]; static int cacheN;
static const PakEntry *entry_for(int h) { uint16_t k = (h >= 0 && h < 65536) ? byHandle[h] : 0; return k ? &pidx[k - 1] : NULL; }
static uint16_t *decode(const PakEntry *e) {
    for (int i = 0; i < cacheN; i++) if (cache[i].h == e->handle) return cache[i].px;
    uint16_t *px = malloc((size_t)e->w * e->h * 2); uLongf out = (uLongf)e->w * e->h * 2;
    if (uncompress((Bytef *)px, &out, pdata + e->off, e->csize) != Z_OK) { free(px); return NULL; }
    if (cacheN < 512) { cache[cacheN].h = e->handle; cache[cacheN].px = px; cacheN++; }
    return px;
}

static void blend(int x, int y, float r, float g, float b, float a, int add) {   // premultiplied src
    if (x < 0 || y < 0 || x >= FW || y >= FH) return;
    uint8_t *d = fb + (y * FW + x) * 4;
    if (add) { for (int c = 0; c < 3; c++) { float v = d[c] + (c == 0 ? r : c == 1 ? g : b) * 255.0f; d[c] = v > 255 ? 255 : (uint8_t)v; } return; }
    d[0] = (uint8_t)(r * 255.0f + d[0] * (1 - a)); d[1] = (uint8_t)(g * 255.0f + d[1] * (1 - a)); d[2] = (uint8_t)(b * 255.0f + d[2] * (1 - a)); d[3] = 255;
}

unsigned long g_drawCount, g_fillCount, g_pxCount;
static void hl_draw_image(const DrawImg *d) {
    g_drawCount++;
    const PakEntry *e = entry_for(d->image); ImgInfo *ii = hl_img_info(d->image); if (!e || !ii) return;
    { static unsigned char seenimg[65536]; static int lastSerial = -1; extern int g_hotSerial; if (lastSerial != g_hotSerial) { memset(seenimg, 0, sizeof seenimg); lastSerial = g_hotSerial; } if (getenv("FWIMGLOG") && !seenimg[d->image & 0xffff]) { seenimg[d->image & 0xffff] = 1; fprintf(stderr, "IMG %d %d %d\n", d->image, e->w, e->h); } }
    if (getenv("FWFAST")) return;
    uint16_t *px = decode(e); if (!px) return;
    float inv = 1.0f / pscale;
    // orig-resolution placement: image top-left = hotspot - hot; trimmed rect starts at (ox,oy)*inv
    float cs = cosf(d->angle * 3.14159265f / 180.0f), sn = sinf(d->angle * 3.14159265f / 180.0f);
    int add = d->ink == 9;
    float tr = ((d->tint >> 16) & 255) / 255.0f, tg = ((d->tint >> 8) & 255) / 255.0f, tb = (d->tint & 255) / 255.0f;
    // iterate destination bbox
    float hw = e->w * inv * d->scaleX, hh = e->h * inv * d->scaleY;
    g_pxCount += (unsigned long)(fabsf(hw * hh));          // destination area in game pixels (fill-rate estimate)
    float lx0 = (e->ox * inv - ii->hx) * d->scaleX, ly0 = (e->oy * inv - ii->hy) * d->scaleY;   // trimmed top-left relative to hotspot
    float xs[4] = { lx0, lx0 + hw, lx0, lx0 + hw }, ys[4] = { ly0, ly0, ly0 + hh, ly0 + hh };
    float minx = 1e9, maxx = -1e9, miny = 1e9, maxy = -1e9;
    for (int i = 0; i < 4; i++) { float rx = xs[i] * cs + ys[i] * sn + d->x, ry = -xs[i] * sn + ys[i] * cs + d->y; if (rx < minx) minx = rx; if (rx > maxx) maxx = rx; if (ry < miny) miny = ry; if (ry > maxy) maxy = ry; }
    int x0 = (int)floorf(minx), x1 = (int)ceilf(maxx), y0 = (int)floorf(miny), y1 = (int)ceilf(maxy);
    for (int y = y0; y < y1; y++) for (int x = x0; x < x1; x++) {
        float dx = x + 0.5f - d->x, dy = y + 0.5f - d->y;
        float lx = dx * cs - dy * sn, ly = dx * sn + dy * cs;                 // inverse rotate
        float u = (lx - lx0) / d->scaleX * pscale, v = (ly - ly0) / d->scaleY * pscale;
        int ux = (int)u, vy = (int)v; if (u < 0 || v < 0 || ux >= e->w || vy >= e->h) continue;
        uint16_t p = px[vy * e->w + ux];
        float a = (p & 15) / 15.0f; if (a <= 0) continue;
        float r = ((p >> 12) & 15) / 15.0f, g = ((p >> 8) & 15) / 15.0f, b = ((p >> 4) & 15) / 15.0f;   // premultiplied
        float k = d->alpha; r *= k * tr; g *= k * tg; b *= k * tb; a *= k;
        blend(x, y, r, g, b, a, add);
    }
}
static void hl_fill_rect(float x, float y, float w, float h, uint32_t rgb, float alpha) { g_fillCount++;
    // Fusion colors are stored as BGR in a COLORREF; ccn.color() returns (b1<<16|b2<<8|b3) of the raw bytes R,G,B
    float r = ((rgb >> 16) & 255) / 255.0f, g = ((rgb >> 8) & 255) / 255.0f, b = (rgb & 255) / 255.0f;
    for (int yy = (int)y; yy < (int)(y + h); yy++) for (int xx = (int)x; xx < (int)(x + w); xx++) blend(xx, yy, r * alpha, g * alpha, b * alpha, alpha, 0);
}
static void hl_draw_text(const char *t, float x, float y, float w, float h, const FontDef *font, uint32_t rgb, int flags, float alpha) {
    // placeholder: underline marker so layout can be checked
    float r = ((rgb >> 16) & 255) / 255.0f, g = ((rgb >> 8) & 255) / 255.0f, b = (rgb & 255) / 255.0f;
    int len = (int)strlen(t); float ww = len * 7.0f; if (ww > w) ww = w;
    for (int xx = (int)x; xx < (int)(x + ww); xx++) for (int yy = (int)y; yy < (int)(y + 2); yy++) blend(xx, yy, r, g, b, 1, 0);
}
static void nop_sound(int a, int b, int c, int d) {} 
static uint32_t hl_ticks(void) { struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts); return (uint32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000); }

static int hl_read_file(const char *name, uint8_t **data, size_t *n) {
    char path[256]; snprintf(path, sizeof path, "/tmp/fwdocs_%s", name); FILE *f = fopen(path, "rb"); if (!f) return -1;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET); *data = malloc(sz + 1); if (fread(*data, 1, sz, f) != (size_t)sz) { fclose(f); return -1; } fclose(f); *n = sz; return 0;
}
static int hl_write_file(const char *name, const uint8_t *data, size_t n) {
    char path[256]; snprintf(path, sizeof path, "/tmp/fwdocs_%s", name); FILE *f = fopen(path, "wb"); if (!f) return -1; fwrite(data, 1, n, f); fclose(f); return 0;
}
static int hl_read_asset(const char *name, uint8_t **data, size_t *n) {
    char path[256]; snprintf(path, sizeof path, "../build/%s", name); FILE *f = fopen(path, "rb"); if (!f) return -1;
    fseek(f, 0, SEEK_END); long sz = ftell(f); fseek(f, 0, SEEK_SET); *data = malloc(sz); if (fread(*data, 1, sz, f) != (size_t)sz) { fclose(f); return -1; } fclose(f); *n = sz; return 0;
}
Host *hl_host(void) {
    static Host h;
    h.img_info = hl_img_info; h.draw_image = hl_draw_image; h.fill_rect = hl_fill_rect; h.draw_text = hl_draw_text; h.ticks_ms = hl_ticks; h.read_asset = hl_read_asset; h.read_file = hl_read_file; h.write_file = hl_write_file;
    return &h;
}
void hl_save_ppm(const char *path) {
    FILE *f = fopen(path, "wb"); fprintf(f, "P6\n%d %d\n255\n", FW, FH);
    for (int i = 0; i < FW * FH; i++) { fputc(fb[i * 4], f); fputc(fb[i * 4 + 1], f); fputc(fb[i * 4 + 2], f); }
    fclose(f); memset(fb, 0, FW * FH * 4);
}
