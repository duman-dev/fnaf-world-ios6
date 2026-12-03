#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[3])); run_step(R,33);
 for(int gi=atoi(argv[1]);gi<=atoi(argv[2]);gi++){ Group*G=&R->ev->groups[gi]; printf("G%d nCond=%d:",gi,G->nCond); for(int i=0;i<G->nCond+G->nAct;i++){Event*e=&G->ev[i]; int l=e->oiList; char b[64]; if(l>=0&&l<R->nOil)snprintf(b,64,"%s",R->oil[l].name?R->oil[l].name:"?"); else snprintf(b,64,"Q%d",l&0x7fff); printf(" %s%d:%s",i<G->nCond?"c":"a",e->code>>16&0xffff,b);} printf("\n"); }
}
