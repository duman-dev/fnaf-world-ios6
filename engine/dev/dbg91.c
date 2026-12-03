#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,23);
 Obj*pl=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr plane foxy"))pl=o;}
 steps(150);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strncmp(o->def->name,"obj joy",7)||!strncmp(o->def->name,"btt",3)))printf("JOY %s #%d %d,%d hid=%d %dx%d\n",o->def->name,i,o->x,o->y,o->rsFlags&1,o->imgW,o->imgH);}
 run_touch(R,0,128,368,1); steps(3); run_touch(R,0,128+55,368,1);
 for(int k=0;k<40;k++){ steps(1); if(k%5==0)printf("k=%d plane=%d,%d\n",k,pl->x,pl->y);} }
