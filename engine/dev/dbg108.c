#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run *R;
static void steps(int n) { for (int i = 0; i < n; i++) run_step(R, 33); }
static int tapname(const char *nm) {
    for (int i = R->maxObjs - 1; i >= 0; i--) { Obj *o = R->objs[i]; if (!o || !o->def->name || strcmp(o->def->name, nm)) continue; if (o->rsFlags & 1) continue;
        int x = o->x - o->imgHX + o->imgW / 2, y = o->y - o->imgHY + o->imgH / 2; if (x < 0 || x > 800 || y < 0 || y > 480) continue;
        run_touch(R, 0, x, y, 1); steps(1); run_touch(R, 0, x, y, 0); steps(40); printf("tapped %s at %d,%d -> frame %d\n", nm, x, y, R->frameIndex + 1); return 1; }
    printf("no visible %s\n", nm); return 0;
}
static Run*RR; static Obj*js2(){for(int i=0;i<RR->maxObjs;i++){Obj*o=RR->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"obj joy stick"))return o;}return 0;}
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    R = run_create(g, hl_host()); RR=R; run_begin(R, 1); v_set_int(&R->gvals[24], 1); steps(200); printf("gv24=%d\n", v_int(&R->gvals[24]));
    tapname("btt start"); steps(100);
    tapname("btt slot"); steps(30); tapname("btt new game"); steps(30); tapname("btt yes"); steps(60);
    tapname("btt adventure"); steps(60); tapname("btt normal"); steps(200);
    printf("now frame %d\n", R->frameIndex + 1);
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && o->type == 2 && !(o->rsFlags & 1)) { static char seen[64][40]; static int ns; int dup = 0; for (int k = 0; k < ns; k++) if (!strcmp(seen[k], o->def->name)) dup = 1; if (!dup && ns < 64) { strcpy(seen[ns++], o->def->name); printf("  visible: %s (%d,%d) flags=%d\n", o->def->name, o->x, o->y, o->valFlags); } } }
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "spr select")) printf("select#%d x=%d vars: %d %d %d %d %d\n", i, o->x, v_int(&o->vals[0]), v_int(&o->vals[1]), v_int(&o->vals[2]), v_int(&o->vals[3]), v_int(&o->vals[4])); }

    int mode=atoi(getenv("MODE")?getenv("MODE"):"0");
    if(mode==1){ tapname("btt reset"); steps(20); }
    printf("party icons selected:"); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr select"))printf(" [#%d x=%d vals %d %d %d]",i,o->x,v_int(&o->vals[0]),v_int(&o->vals[1]),v_int(&o->vals[2]));} printf("\n");
    tapname("btt done"); steps(200);
    for(int k=0;k<900&&R->frameIndex!=4;k++)steps(1);
    printf("frame %d\n",R->frameIndex+1); steps(100);
    int cx=128,cy=368; int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1}; int started=0;
    for(int round=0;round<80&&!started;round++){ int d=(round*3+round/8)%8; run_touch(R,0,cx,cy,1); steps(3); run_touch(R,0,cx+dx[d]*55,cy+dy[d]*55,1); steps(70); run_touch(R,0,cx,cy,0); steps(5);
       for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1))started=1;} }
    steps(150); printf("battle started=%d\n",started);
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr character")&&!(o->rsFlags&1))printf("  CHAR #%d img=%d pos=%d,%d vals %d %d %d %d\n",i,o->rcImage,o->x-R->winX,o->y-R->winY,v_int(&o->vals[0]),v_int(&o->vals[1]),v_int(&o->vals[2]),v_int(&o->vals[3]));}
    run_draw(R); hl_save_ppm("/tmp/bparty.ppm"); return 0; }
