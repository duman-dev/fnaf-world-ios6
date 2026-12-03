#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, 4); v_set_int(&r->gvals[24], 1);
    for (int i = 0; i < 400; i++) run_step(r, 33);
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (!o || !o->def->name) continue; const char *nm = o->def->name;
        if (strstr(nm, "joy") || strstr(nm, "button") || strstr(nm, "hud")) printf("%s pos=%d,%d hidden=%d layer=%d alpha=%.2f vals=%d %d\n", nm, o->x, o->y, o->rsFlags & 1, o->layer, o->alphaCoef, o->nVals > 0 ? v_int(&o->vals[0]) : -1, o->nVals > 1 ? v_int(&o->vals[1]) : -1); }
    run_draw(r); hl_save_ppm("/tmp/ow.ppm");
    return 0;
}
