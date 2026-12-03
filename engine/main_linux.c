// Linux test driver: ./fwtest <frame> <script...>   script words: sN (N steps of 33ms), cX,Y (click), kVK (key tap), pfile (snapshot ppm), gN (goto frame)
#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char *);
int main(int argc, char **argv) {
    const char *ccn = "../build/game.ccn", *pak = "../build/assets.pak", *inf = "../build/images.inf";
    int frame = argc > 1 ? atoi(argv[1]) : 1;
    FILE *f = fopen(ccn, "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d, 1, n, f) != (size_t)n) return 1; fclose(f);
    Game *g = fw_load(d, n); if (!g) return 1;
    if (hl_init(pak, inf)) { fprintf(stderr, "host init failed\n"); return 2; }
    Run *r = run_create(g, hl_host());
    if (run_begin(r, frame - 1)) return 3;
    int sn = 0;
    for (int a = 2; a < argc; a++) {
        const char *w = argv[a];
        if (w[0] == 's') { int k = atoi(w + 1); for (int i = 0; i < k; i++) { int q = run_step(r, 33); if (q) { printf("quit %d\n", q); return 0; } } }
        else if (w[0] == 'c') { int x, y; sscanf(w + 1, "%d,%d", &x, &y); run_touch(r, 0, x, y, 1); run_step(r, 33); run_touch(r, 0, x, y, 0); run_step(r, 33); }
        else if (w[0] == 'k') { int vk = atoi(w + 1); run_key(r, vk, 1); run_step(r, 33); run_key(r, vk, 0); run_step(r, 33); }
        else if (w[0] == 'p') { run_draw(r); hl_save_ppm(w + 1); }
        else if (w[0] == 'g') { run_begin(r, atoi(w + 1) - 1); }
        else if (w[0] == 'i') { printf("frame %d '%s' objs=%d loop=%d gv[0..5]=%d %d %d %d %d %d gv24=%d gv34=%d\n", r->frameIndex + 1, r->frame->name, r->nObjs, r->loopCount, v_int(&r->gvals[0]), v_int(&r->gvals[1]), v_int(&r->gvals[2]), v_int(&r->gvals[3]), v_int(&r->gvals[4]), v_int(&r->gvals[5]), v_int(&r->gvals[24]), v_int(&r->gvals[34])); }
        sn++;
    }
    return 0;
}
