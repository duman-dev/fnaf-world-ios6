#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, atoi(argv[1]) - 1);
    int steps = atoi(argv[2]); for (int i = 0; i < steps; i++) run_step(r, 33);
    for (int i = 0; i < r->maxObjs; i++) if (r->objs[i]) { Obj *o = r->objs[i]; if (o->type != 2 && o->type != 3) continue; printf(" obj %d type=%d '%s' pos=%d,%d img=%d rsflags=%d layer=%d z=%d alpha=%.2f anim=%d dir=%d\n", i, o->type, o->def->name, o->x, o->y, o->rcImage, o->rsFlags, o->layer, o->z, o->alphaCoef, o->rcAnim, o->rcDir); }
    return 0;
}
