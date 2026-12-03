#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf");
 for(int fr=0;fr<32;fr++){ Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,fr); run_step(R,33);
  for(int gi=0;gi<R->ev->nGroups;gi++){ Group*G=&R->ev->groups[gi]; for(int i=0;i<G->nCond+G->nAct;i++){Event*e=&G->ev[i]; for(int p=0;p<e->nparams;p++){ Param*P=&e->params[p]; if(P->str&&strstr(P->str,"shut this"))printf("frame %d group %d ev %d param %d code %d\n",fr,gi,i,p,P->code); if(P->toks) for(int t=0;t<P->ntoks;t++){ if(P->toks[t].data && P->toks[t].size>20){ /* utf16 search */ const uint8_t*b=P->toks[t].data; for(int q=0;q+20<P->toks[t].size;q++) if(b[q]=='s'&&b[q+2]=='h'&&b[q+4]=='u'&&b[q+6]=='t'&&b[q+8]==' ')printf("frame %d group %d tok text\n",fr,gi);} } } } } } }
