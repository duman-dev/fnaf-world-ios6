#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); static char seen[8000];
 for(int fr=0;fr<g->nFramesLoaded;fr++){ run_begin(R,fr); Frame*F=R->frame; for(int i=0;i<F->nLOs;i++){LevObj*lo=&F->los[i]; OIDef*d2=run_oidef(R,lo->oi); if(d2&&d2->obstacle){static int h[8];h[d2->obstacle&7]++; if(i==F->nLOs-1&&fr==4)fprintf(stderr,"obstacle values: 1:%d 2:%d 3:%d 4:%d 5:%d\n",h[1],h[2],h[3],h[4],h[5]);} if(d2&&d2->type==1&&d2->obstacle&&d2->image>=0&&d2->image<8000)seen[d2->image]=1;} }
 int c=0; for(int i=0;i<8000;i++)if(seen[i]){printf("%d\\n",i);c++;} fprintf(stderr,"%d obstacle images\\n",c);
}
