#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33); int target=atoi(argv[2]);
 int cur=-1,depth=0; int stack[16];
 for(int gi=0;gi<R->ev->nGroups;gi++){ Group*G=&R->ev->groups[gi]; if(G->nCond&&G->ev[0].code==(-589825)){ printf("GROUPSTART G%d id=%d flags=%#x\\n",gi,G->ev[0].params[0].v[1],G->ev[0].params[0].v[0]); }
   for(int i=G->nCond;i<G->nCond+G->nAct;i++){Event*e=&G->ev[i]; if(e->nparams&&e->params[0].code==39){ if(e->params[0].v[0]==target||target<0) printf("ACTIVATE G%d -> id %d (v1=%d) flag=%d\\n",gi,e->params[0].v[0],e->params[0].v[1],e->params[0].v[0]);} } }
}
