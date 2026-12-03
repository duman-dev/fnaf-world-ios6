#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, atoi(argv[1]) - 1); v_set_int(&r->gvals[24], 1);
    int last = r->frameIndex;
    for (int i = 0; i < 1500; i++) { run_step(r, 33); if (r->frameIndex != last) { printf("step %d -> frame %d gv24=%d\n", i, r->frameIndex + 1, v_int(&r->gvals[24])); last = r->frameIndex; if (r->frameIndex == 4) break; } }
    for (int i = 0; i < 200; i++) run_step(r, 33);
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def->name && strstr(o->def->name, "joy")) printf("%s pos=%d,%d hidden=%d alpha=%.2f\n", o->def->name, o->x, o->y, o->rsFlags & 1, o->alphaCoef); }
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "plr character")) printf("plr at %d,%d win=%d,%d\n", o->x, o->y, r->winX, r->winY); }
    run_touch(r, 0, 128, 368, 1); for (int i = 0; i < 3; i++) run_step(r, 33);
    run_touch(r, 0, 190, 368, 1); for (int i = 0; i < 60; i++) run_step(r, 33);
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "plr character")) printf("plr after at %d,%d win=%d,%d\n", o->x, o->y, r->winX, r->winY); if (o && o->def->name && !strcmp(o->def->name, "obj joy stick")) printf("stick at %d,%d\n", o->x, o->y); }
    run_draw(r); hl_save_ppm("/tmp/ow3.ppm");
    return 0;
}
