#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); for(int k=0;k<150;k++)run_step(R,33);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"txt title")||!strcmp(o->def->name,"spr mm characters")||!strcmp(o->def->name,"spr mm background")||!strcmp(o->def->name,"fx glow")))printf("%s img=%d pos=%d,%d %dx%d\n",o->def->name,o->rcImage,o->x,o->y,o->imgW,o->imgH);}
 for(int i=0;i<R->frame->nLOs;i++){LevObj*lo=&R->frame->los[i]; OIDef*dd=run_oidef(R,lo->oi); if(dd&&dd->type==1)printf("BD %s img=%d at %d,%d\n",dd->name?dd->name:"?",dd->image,lo->x,lo->y);} }
