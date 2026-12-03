#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19);
 for(int s=0;s<3000;s++){ int fr=R->frameIndex; run_step(R,33); if(R->frameIndex!=fr)printf("s=%d frame %d\n",s,R->frameIndex+1);
  if(R->frameIndex==19&&s%30==10){ Obj*b=R->objs[12]; int x=400,y=240; if(b&&!(b->rsFlags&1)){x=b->x-b->imgHX+b->imgW/2;y=b->y-b->imgHY+b->imgH/2; printf("s=%d tap btt done %d,%d\n",s,x,y);} run_touch(R,0,x,y,1); run_step(R,33); run_touch(R,0,x,y,0);} }
}
