#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, atoi(argv[1]) - 1);
    int last = -999;
    for (int i = 0; i < 80; i++) {
        int fr = r->frameIndex; run_step(r, 33);
        Obj *fade = NULL; for (int k = 0; k < r->maxObjs; k++) if (r->objs[k] && r->objs[k]->oi == 4) fade = r->objs[k];
        if (fade) printf("step %d frame %d fade vals: %d %d %d %d alpha=%.2f\n", i, r->frameIndex + 1, v_int(&fade->vals[0]), v_int(&fade->vals[1]), v_int(&fade->vals[2]), v_int(&fade->vals[3]), fade->alphaCoef);
        if (r->frameIndex != fr) break;
    }
    return 0;
}
