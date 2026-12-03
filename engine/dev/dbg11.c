#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, 0);
    int last = -1, lv = -1;
    for (int i = 0; i < 4000; i++) { run_step(r, 33); int gv = v_int(&r->gvals[24]); if (r->frameIndex != last || gv != lv) { printf("step %d frame %d gv24=%d\n", i, r->frameIndex + 1, gv); last = r->frameIndex; lv = gv; } }
    return 0;
}
