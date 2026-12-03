#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33);
 for(int gi=0;gi<R->ev->nGroups;gi++){ Group*G=&R->ev->groups[gi]; for(int i=G->nCond;i<G->nCond+G->nAct;i++){Event*e=&G->ev[i]; for(int p=0;p<e->nparams;p++){ Param*P=&e->params[p]; if(P->code==16){ int oi=P->v[0]; int oil=(oi>=0&&oi<4000)?R->oiToOil[oi]:-1; printf("G%d act%d pos oi=%d(%s) flags=%d x=%d y=%d\n",gi,(e->code>>16)&0xffff,oi,oil>=0?R->oil[oil].name:"-",P->v[1],P->v[2],P->v[3]); } } } } }
