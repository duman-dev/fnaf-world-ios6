#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19);
 for(int i=0;i<200;i++)run_step(R,33);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o)continue; printf("#%d %s type=%d pos=%d,%d hid=%d txt=%s\n",i,o->def->name?o->def->name:"?",o->type,o->x,o->y,o->rsFlags&1,o->text?o->text:"-");}
}
