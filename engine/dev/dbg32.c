#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run *R;
static void steps(int n) { for (int i = 0; i < n; i++) run_step(R, 33); }
static int tapname(const char *nm) {
    for (int i = R->maxObjs - 1; i >= 0; i--) { Obj *o = R->objs[i]; if (!o || !o->def->name || strcmp(o->def->name, nm)) continue; if (o->rsFlags & 1) continue;
        int x = o->x - o->imgHX + o->imgW / 2, y = o->y - o->imgHY + o->imgH / 2; if (x < 0 || x > 800 || y < 0 || y > 480) continue;
        int fr=R->frameIndex; run_touch(R, 0, x, y, 1); steps(1); run_touch(R, 0, x, y, 0); int k; for(k=0;k<300&&R->frameIndex==fr;k++)steps(1); printf("tap %s -> frame %d after %.2fs\n", nm, R->frameIndex + 1,(k+1)*0.033); steps(60); return 1; }
    printf("no visible %s\n", nm); return 0;
}
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    R = run_create(g, hl_host()); run_begin(R, 1); v_set_int(&R->gvals[24], 1); steps(200); printf("gv24=%d\n", v_int(&R->gvals[24]));
    tapname("btt start"); steps(100);
    tapname("btt slot"); steps(30); tapname("btt new game"); steps(30); tapname("btt yes"); steps(60);
    tapname("btt adventure"); steps(60); tapname("btt normal"); steps(200);
    return 0;
}
