#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, 3);
    for (int i = 0; i < 60; i++) run_step(r, 33);
    int px = 58, py = 35;
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (!o) continue; int x0 = o->x - o->imgHX, y0 = o->y - o->imgHY;
        if (px >= x0 && py >= y0 && px < x0 + o->imgW && py < y0 + o->imgH) printf("obj %d oi=%d '%s' type=%d pos=%d,%d size=%dx%d spr=%d flags=%d layer=%d\n", i, o->oi, o->def->name, o->type, o->x, o->y, o->imgW, o->imgH, o->hasSpr, o->rsFlags, o->layer); }
    return 0;
}
