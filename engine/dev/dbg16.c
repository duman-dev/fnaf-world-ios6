#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19);
 for(int s=0;s<300;s++)run_step(R,33);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(strstr(o->def->name,"dialogue")||strstr(o->def->name,"arrow")||strstr(o->def->name,"fredbear")))printf("%s hid=%d anim=%d txt=%.30s\n",o->def->name,o->rsFlags&1,o->raAnimOn,o->text?o->text:"");}
 fprintf(stderr,"=== TAP\n"); run_touch(R,0,400,240,1); run_step(R,33); run_touch(R,0,400,240,0); for(int s=0;s<5;s++)run_step(R,33);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(strstr(o->def->name,"dialogue")||strstr(o->def->name,"arrow")))printf("%s hid=%d txt=%.30s\n",o->def->name,o->rsFlags&1,o->text?o->text:"");}
}
