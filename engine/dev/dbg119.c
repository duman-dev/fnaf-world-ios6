#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);} static void tap(int x,int y){run_touch(R,0,x,y,1);steps(1);run_touch(R,0,x,y,0);steps(2);}
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); steps(60);
 for(int i=0;i<5;i++)tap(20,20); extern int dbg_is_open(void); printf("open=%d\n",dbg_is_open());
 run_draw(R); hl_save_ppm("/tmp/dbgm2.ppm");
 extern int g_cheatChars,g_cheatTokens,g_cheatTrophies;
 int bx0=42,bw=170,gap=12,by0=70,bh=46; int idx=17; tap(bx0+(idx%4)*(bw+gap)+20, by0+(idx/4)*(bh+gap)+20); printf("chars=%d tokens=%d trophies=%d\n",g_cheatChars,g_cheatTokens,g_cheatTrophies);
 idx=18; tap(bx0+(idx%4)*(bw+gap)+20, by0+(idx/4)*(bh+gap)+20); idx=19; tap(bx0+(idx%4)*(bw+gap)+20, by0+(idx/4)*(bh+gap)+20); printf("chars=%d tokens=%d trophies=%d\n",g_cheatChars,g_cheatTokens,g_cheatTrophies);
 run_draw(R); hl_save_ppm("/tmp/dbgm3.ppm"); }
