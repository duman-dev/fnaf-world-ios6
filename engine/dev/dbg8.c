#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
static void tap(Run *r, int x, int y) { run_touch(r, 0, x, y, 1); run_step(r, 33); run_touch(r, 0, x, y, 0); for (int i = 0; i < 6; i++) run_step(r, 33); }
static void dump(Run *r) {
    int nsel = 0, flagged = 0;
    for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (!o || !o->def->name) continue;
        if (!strcmp(o->def->name, "spr select")) { nsel++; if (nsel <= 3) printf("  select#%d pos=%d,%d vars:%d %d %d flags=%d hidden=%d\n", i, o->x, o->y, v_int(&o->vals[0]), v_int(&o->vals[1]), v_int(&o->vals[2]), o->valFlags, o->rsFlags & 1); }
        if (!strcmp(o->def->name, "spr character icon") && (o->valFlags & 1)) flagged++; }
    printf("  nselect=%d unlockedIcons=%d\n", nsel, flagged);
}
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, 3);
    for (int i = 0; i < 60; i++) run_step(r, 33);
    dump(r);
    for (int k = 0; k < 8; k++) { int x = 58 + 72 * k; tap(r, x, 35); tap(r, x, 35); }
    dump(r);
    tap(r, 705, 441); for (int i = 0; i < 100; i++) run_step(r, 33);
    printf("frame now %d\n", r->frameIndex + 1);
    return 0;
}
