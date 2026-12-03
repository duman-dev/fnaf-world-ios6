#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);} static void tap(int x,int y){run_touch(R,0,x,y,1);steps(1);run_touch(R,0,x,y,0);steps(2);}
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); steps(120);
 for(int i=0;i<7;i++){tap(110,260);} run_draw(R); hl_save_ppm("/tmp/dbgm.ppm"); extern int dbg_is_open(void); printf("open=%d frame=%d\n",dbg_is_open(),R->frameIndex+1);
 tap(42+3*182+20,78+20); steps(40); printf("after Overworld: open=%d frame=%d\n",dbg_is_open(),R->frameIndex+1);
 steps(300); printf("frame=%d\n",R->frameIndex+1); for(int i=0;i<5;i++)tap(20,20); printf("corner open=%d\n",dbg_is_open()); tap(42+20,78+4*62+20); printf("closed open=%d mouseDown=%d\n",dbg_is_open(),R->mouseDown); }
