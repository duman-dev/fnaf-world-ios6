#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); for(int k=0;k<120;k++)run_step(R,33);
 run_draw(R); hl_save_ppm("/tmp/egg0.ppm");
 for(int t=0;t<5;t++){ run_touch(R,0,50,60,1); run_step(R,33); run_touch(R,0,50,60,0); for(int k=0;k<8;k++)run_step(R,33); if(t==1){run_draw(R);hl_save_ppm("/tmp/egg1.ppm");} }
 run_draw(R); hl_save_ppm("/tmp/egg2.ppm"); printf("frame %d\n",R->frameIndex+1); }
