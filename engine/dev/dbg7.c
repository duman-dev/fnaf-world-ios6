#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_begin(r, 3);
    for (int i = 0; i < 3; i++) run_step(r, 33);
    EventProg *ep = r->ev; printf("gv24=%d\n", v_int(&r->gvals[24]));
    for (int i = 0; i < ep->nGroups; i++) { Group *q = &ep->groups[i]; if (q->nCond && q->ev[0].code == -589825) printf("GROUP marker G%d id=%d pflags=%d flags=%#x\n", i, q->ev[0].params[0].v[1], q->ev[0].params[0].v[0], q->flags); if (q->nCond && q->ev[0].code == -655361) printf("ENDGROUP G%d\n", i); }
    for (int i = 10; i < 26; i++) printf("G%d flags=%#x\n", i, ep->groups[i].flags);
    return 0;
}
