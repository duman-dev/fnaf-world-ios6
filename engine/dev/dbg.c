#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Run *r = run_create(g, hl_host()); run_start_frame(r, atoi(argv[1]) - 1);
    Frame *fr = r->frame;
    printf("bg=%06x layers=%d\n", fr->background, fr->nLayers);
    for (int i = 0; i < fr->nLayers; i++) printf(" layer %d '%s' opt=%#x\n", i, fr->layers[i].name, fr->layers[i].options);
    for (int i = 0; i < fr->nLOs; i++) { LevObj *l = &fr->los[i]; OIDef *o = run_oidef(r, l->oi); printf(" LO %d oi=%d type=%d layer=%d pos=%d,%d name=%s img=%d ink=%#x\n", i, l->oi, l->type, l->layer, l->x, l->y, o->name, o->type < 2 ? o->image : -1, o->ink); }
    for (int i = 0; i < r->maxObjs; i++) if (r->objs[i]) { Obj *o = r->objs[i]; printf(" obj %d type=%d oi=%d pos=%d,%d img=%d flags=%d spr=%d\n", i, o->type, o->oi, o->x, o->y, o->rcImage, o->rsFlags, o->hasSpr); }
    return 0;
}
