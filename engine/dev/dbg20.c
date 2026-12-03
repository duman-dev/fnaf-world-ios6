#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19);
 int prev[32]={0};
 for(int s=0;s<1400;s++){ run_step(R,33); if(s%30==10){ run_touch(R,0,400,240,1); run_step(R,33); run_touch(R,0,400,240,0);}
  for(int i=0;i<20;i++){ Obj*o=R->objs[i]; int st=o?1+(o->rsFlags&1)*2:0; if(st!=prev[i]){ printf("s=%d #%d %s -> %s pos=%d,%d\n",s,i,o&&o->def->name?o->def->name:"?",st==0?"GONE":st==1?"visible":"hidden",o?o->x:0,o?o->y:0); prev[i]=st; } } }
}
