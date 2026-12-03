#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33);
 for(int q=0;q<R->nQuals;q++){ QualList*ql=&R->quals[q]; if(q==0||1){ printf("QUAL %d (id %d):",q,0x8000|q); for(int k=0;k<ql->n;k++)printf(" %s",R->oil[ql->oils[k]].name); printf("\n"); } }
 int gi=atoi(argv[2]); Group*G=&R->ev->groups[gi]; for(int i=0;i<G->nCond;i++){Event*e=&G->ev[i]; int l=e->oiList; printf("C %d oiList=%d %s nparams=%d",(e->code>>16)&0xffff,l,(l>=0&&l<R->nOil)?R->oil[l].name:"-",e->nparams); for(int p=0;p<e->nparams;p++){ Param*P=&e->params[p]; printf(" [code=%d v0=%d]",P->code,P->v[0]); if(P->code==1){int ol=P->v[0]; printf("->%s",(ol>=0&&ol<R->nOil)?R->oil[ol].name:"?");}} printf("\n"); } }
