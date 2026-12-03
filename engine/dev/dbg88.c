#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,23);
 srand(3);
 for(int k=0;k<900;k++){ if(k%30==0)run_touch(R,0,200+rand()%400,100+rand()%250,1); if(k%30==10)run_touch(R,0,200+rand()%400,100+rand()%250,0); steps(1);
  if(k==300||k==600||k==899){ char fn[64]; snprintf(fn,64,"/tmp/fx%d.ppm",k); run_draw(R); hl_save_ppm(fn);
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!(o->rsFlags&1)&&o->type==2&&o->imgW>60&&o->layer<6)printf("k=%d %s #%d pos=%d,%d z=%d layer=%d %dx%d\n",k,o->def->name,i,o->x,o->y,o->z,o->layer,o->imgW,o->imgH);} } } }
