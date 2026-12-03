#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);} static void tap(int x,int y){run_touch(R,0,x,y,1);steps(1);run_touch(R,0,x,y,0);steps(2);}
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); steps(60);
 for(int i=0;i<5;i++)tap(20,20); extern int g_joyMode; printf("mode before %d\n",g_joyMode);
 int idx=20; int bx=42+(idx%4)*178+20, by=70+(idx/4)*48+20; tap(bx,by); tap(bx,by); printf("mode after 2 taps %d\n",g_joyMode);
 run_draw(R); hl_save_ppm("/tmp/menu_final.ppm"); }
