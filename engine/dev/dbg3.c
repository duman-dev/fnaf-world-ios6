#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static void (*orig)(const DrawImg *);
static int ndraw;
static void wrap(const DrawImg *d) { ndraw++; if (ndraw < 8) printf("draw img=%d x=%.0f y=%.0f a=%.2f ink=%d\n", d->image, d->x, d->y, d->alpha, d->ink); orig(d); }
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    Host *h = hl_host(); orig = h->draw_image; h->draw_image = wrap;
    Run *r = run_create(g, h); run_begin(r, atoi(argv[1]) - 1);
    int steps = atoi(argv[2]); for (int i = 0; i < steps; i++) run_step(r, 33);
    run_draw(r); printf("ndraw=%d\n", ndraw); hl_save_ppm("/tmp/x.ppm");
    return 0;
}
