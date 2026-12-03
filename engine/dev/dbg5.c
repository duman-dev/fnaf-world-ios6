#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, 1);
    for (int i = 0; i < 400; i++) run_step(r, 33);
    for (int i = 0; i < r->maxObjs; i++) if (r->objs[i] && r->objs[i]->def->name && !strcmp(r->objs[i]->def->name, "btt start")) { Obj *o = r->objs[i]; printf("btt start at %d,%d size %dx%d flags=%d\n", o->x, o->y, o->imgW, o->imgH, o->rsFlags); 
        run_touch(r, 0, o->x, o->y, 1); run_step(r, 33); run_touch(r, 0, o->x, o->y, 0); }
    for (int i = 0; i < 300; i++) { run_step(r, 33); if (r->frameIndex != 1) { printf("moved to frame %d at step %d\n", r->frameIndex + 1, i); break; } }
    return 0;
}
