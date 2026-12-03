#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33);
 for(int gi=0;gi<R->ev->nGroups;gi++){ Group*G=&R->ev->groups[gi]; for(int i=G->nCond;i<G->nCond+G->nAct;i++){Event*e=&G->ev[i]; int l=e->oiList; if(l>=0&&l<R->nOil&&R->oil[l].name&&strstr(R->oil[l].name,argv[2]))printf("G%d flags=%#x act code=%d (%#x)\n",gi,G->flags,(e->code>>16)&0xffff,e->code);} } }
