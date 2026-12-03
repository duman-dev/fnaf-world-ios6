#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void ext_reset_trophies(void);
static int vis(Run*R){int n=0;for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr trophy")&&!(o->rsFlags&1))n++;}return n;}
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,2); for(int k=0;k<60;k++)run_step(R,33);
 printf("trophies visible with INI beatgame1/2=1: %d\n",vis(R));
 ext_reset_trophies(); extern void ev_ext_flush(Run*); ev_ext_flush(R); R->quitFlag=3; R->gotoFrame=1; for(int k=0;k<10;k++)run_step(R,33); R->quitFlag=3; R->gotoFrame=2; for(int k=0;k<60;k++)run_step(R,33);
 printf("after reset: frame %d visible %d\n",R->frameIndex+1,vis(R)); }
