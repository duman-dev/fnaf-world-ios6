#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1]));
 for(int k=0;k<6;k++){ for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"plr hitbox")||!strcmp(o->def->name,"spr entrance")||!strcmp(o->def->name,"spr exit")||!strcmp(o->def->name,"spr glitch"))){printf("k=%d %s #%d pos=%d,%d vals:",k,o->def->name,i,o->x,o->y); for(int q=0;q<o->nVals&&q<6;q++)printf(" %d",val_toint(o->vals[q])); printf(" flags=%d\n",o->valFlags);} } run_step(R,33);} }
