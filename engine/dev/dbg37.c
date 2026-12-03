#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,4); Frame*F=R->frame; int hist[8]={0}, qd=0;
 for(int i=0;i<F->nLOs;i++){LevObj*lo=&F->los[i]; OIDef*d2=run_oidef(R,lo->oi); if(!d2)continue; if(d2->obstacle){hist[d2->obstacle&7]++; if(d2->type==0)qd++; if(lo->x==1400&&lo->y==550)printf("LO %d,%d type=%d obstacle=%d col=%d shape=%d fill=%d %dx%d layer %d\\n",lo->x,lo->y,d2->type,d2->obstacle,d2->colMode,d2->shape,d2->fill,d2->cx,d2->cy,lo->layer);}}
 printf("obstacle hist 1:%d 2:%d 3:%d 4:%d 5:%d  quick=%d\\n",hist[1],hist[2],hist[3],hist[4],hist[5],qd);
}
