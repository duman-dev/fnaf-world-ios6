#include "fw_run.h"
#include "fw_internal.h"
#include <time.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern unsigned long g_drawCount,g_fillCount;
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,atoi(argv[1]));
 double ts=0,mx=0; unsigned long maxd=0; int cnt=0; srand(5); for(int k=0;k<2500;k++){ if(k%40==0){ run_touch(R,0,rand()%800,rand()%480,1); } if(k%40==10)run_touch(R,0,rand()%800,rand()%480,0); if(k%7==0&&k>200){run_touch(R,1,700,400,k%14==0);} struct timespec a,b; clock_gettime(CLOCK_MONOTONIC,&a); run_step(R,33); clock_gettime(CLOCK_MONOTONIC,&b); double s=(b.tv_sec-a.tv_sec)*1e3+(b.tv_nsec-a.tv_nsec)/1e6; ts+=s; if(s>mx)mx=s; g_drawCount=0; run_draw(R); if(g_drawCount>maxd)maxd=g_drawCount; if(k%250==0){int live=0;for(int i=0;i<R->maxObjs;i++)if(R->objs[i])live++; printf("k=%d step=%.2fms draws=%lu live=%d\n",k,s,g_drawCount,live);} cnt++; }
 printf("avg step %.3f max %.2f maxdraws %lu\n",ts/cnt,mx,maxd); }
