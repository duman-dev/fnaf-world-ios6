#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host());
 for(int fr=0;fr<g->nFramesLoaded;fr++){ run_begin(R,fr);
  for(int gi=0;gi<R->ev->nGroups;gi++){ Group*G=&R->ev->groups[gi]; for(int i=0;i<G->nCond+G->nAct;i++){ Event*e=&G->ev[i]; for(int p=0;p<e->nparams;p++){ Param*P=&e->params[p]; if(!P->toks)continue; for(int t=0;t<P->ntoks;t++){ if(P->toks[t].code==0x3ffff){ uint8_t*b=P->toks[t].data; char s[128]; int k=0; for(int q=0;q+1<P->toks[t].size&&k<120;q+=2){ if(b[q]==0&&b[q+1]==0)break; s[k++]=b[q]; } s[k]=0; printf("%d:G%d:%s\\n",fr+1,gi,s);} } } } } }
}
