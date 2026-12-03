#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); srand(atoi(argv[1]));
    int total = atoi(argv[2]);
    for (int fr = 0; fr < 32; fr++) {
        run_begin(r, fr);
        for (int i = 0; i < total; i++) {
            if (i % 15 == 0) { int x = rand() % 800, y = rand() % 480; run_touch(r, 0, x, y, 1); run_step(r, 33); run_touch(r, 0, x, y, 0); }
            if (i % 40 == 0) { int vk = (int[]){13, 32, 37, 38, 39, 40, 65, 90}[rand() % 8]; run_key(r, vk, 1); run_step(r, 33); run_key(r, vk, 0); }
            if (run_step(r, 33)) break;
            if (r->frameIndex != fr) { printf("frame %d -> %d at %d\n", fr + 1, r->frameIndex + 1, i); fr = r->frameIndex; i = 0; if (fr >= 31) break; }
        }
    }
    printf("fuzz ok\n"); return 0;
}
