#include "fw_run.h"
#include "fw_internal.h"
#include <math.h>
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
void mvt_debug(Obj*);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    R = run_create(g, hl_host()); RR=R; run_begin(R, 1); v_set_int(&R->gvals[24], 1); steps(200); printf("gv24=%d\n", v_int(&R->gvals[24]));
    tapname("btt start"); steps(100);
    tapname("btt slot"); steps(30); tapname("btt continue"); steps(300);
    printf("now frame %d\n", R->frameIndex + 1);
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && o->type == 2 && !(o->rsFlags & 1)) { static char seen[64][40]; static int ns; int dup = 0; for (int k = 0; k < ns; k++) if (!strcmp(seen[k], o->def->name)) dup = 1; if (!dup && ns < 64) { strcpy(seen[ns++], o->def->name); printf("  visible: %s (%d,%d) flags=%d\n", o->def->name, o->x, o->y, o->valFlags); } } }
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "spr select")) printf("select#%d x=%d vars: %d %d %d %d %d\n", i, o->x, v_int(&o->vals[0]), v_int(&o->vals[1]), v_int(&o->vals[2]), v_int(&o->vals[3]), v_int(&o->vals[4])); }
    printf("gv24 before done=%d\n", v_int(&R->gvals[24])); if(0){ tapname("btt reset"); steps(20); const char*p=getenv("SEL"); int xs[8]={58,131,204,277,350,423,496,569}; while(*p){ int idx=*p-'0'; p++; if(*p==',')p++; int x=xs[idx],y=58; run_touch(R,0,x,y,1); steps(1); run_touch(R,0,x,y,0); steps(4); run_touch(R,0,x,y,1); steps(1); run_touch(R,0,x,y,0); steps(20);} } tapname("btt done"); steps(120); printf("gv24 after=%d\n", v_int(&R->gvals[24])); printf("after DONE frame %d\n", R->frameIndex + 1); run_draw(R); hl_save_ppm("/tmp/p5.ppm");
    { int last=R->frameIndex;
      for (int k=0;k<1900;k++){ int fr=R->frameIndex; steps(1); if(R->frameIndex!=fr)printf("t=%d -> frame %d\n",k,R->frameIndex+1);
        if(R->frameIndex==19&&k%30==10){ Obj*bd=R->objs[12]; int x=400,y=240; if(bd&&!(bd->rsFlags&1)){x=bd->x-bd->imgHX+bd->imgW/2;y=bd->y-bd->imgHY+bd->imgH/2;} run_touch(R,0,x,y,1); steps(1); run_touch(R,0,x,y,0);} 
        if(R->frameIndex==4){ char fn[64]; static int c; if(c<6 && k%8==0){ snprintf(fn,64,"/tmp/f5_%d.ppm",c++); run_draw(R); hl_save_ppm(fn);} } }
      (void)last; }
    printf("final frame %d\n",R->frameIndex+1);

    steps(60);

    int dxs[4]={55,0,-55,0},dys[4]={0,-55,0,55}; int started=0;
    for(int k=0;k<4000&&!started;k++){ if(k%50==0){ v_set_int(&R->gvals[27],3); run_touch(R,0,128,368,0); steps(2); run_touch(R,0,128,368,1); steps(2); run_touch(R,0,128+dxs[(k/50)%4],368+dys[(k/50)%4],1);} steps(1);
      for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1)){started=1;break;}} if(R->frameIndex!=4){printf("left forest to frame %d\n",R->frameIndex+1);return 0;} }
    run_touch(R,0,128,368,0); printf("battle started=%d\n",started); extern unsigned long g_pxCount,g_drawCount;
    int phase=0; for(int k=0;k<1400;k++){ if(k==880)setenv("FWDRAWC","1",1); steps(1); g_pxCount=0; g_drawCount=0; run_draw(R); static unsigned long sp[3],sd[3]; static int sn[3]; int ph=(k<250)?0:(k<500?1:2); if(k==300||k==900){ for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1)&&o->nVals>1)v_set_int(&o->vals[1],0);} } sp[ph]+=g_pxCount; sd[ph]+=g_drawCount; sn[ph]++; if(k==1399||k==249||k==499) for(int q=0;q<3;q++) if(sn[q]&&(k==249&&q==0||k==499&&q==1||k==1399&&q==2)) printf("phase %d: avg %.2f screens overdraw (%lu px/frame, %lu quads)\n",q,(double)sp[q]/sn[q]/384000.0,sp[q]/sn[q],sd[q]/sn[q]);
      if(k%50==0){ printf("k=%d life:",k); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"cnt life player"))printf(" %d",val_toint(o->counter)); if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1))printf(" E%d",val_toint(o->vals[1]));} printf("  frame=%d\n",R->frameIndex+1); } }
    return 0; }
