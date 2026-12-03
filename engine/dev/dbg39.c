#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33); int code=atoi(argv[2]);
 for(int gi=0;gi<R->ev->nGroups;gi++){ Group*G=&R->ev->groups[gi]; for(int i=G->nCond;i<G->nCond+G->nAct;i++){Event*e=&G->ev[i]; if((e->code>>16&0xffff)!=code)continue; int l=e->oiList; char b[200]; if(l>=0&&l<R->nOil)snprintf(b,200,"%s",R->oil[l].name); else {int q=l&0x7fff; int c=0; b[0]=0; if(q<R->nQuals){ for(int k=0;k<R->quals[q].n&&c<4;k++){strcat(b,R->oil[R->quals[q].oils[k]].name);strcat(b,"|");c++;} } char t[32]; snprintf(t,32,"Q%d:",q); memmove(b+strlen(t),b,strlen(b)+1); memcpy(b,t,strlen(t));} printf("G%d a%d on %s\\n",gi,code,b);} }
}
