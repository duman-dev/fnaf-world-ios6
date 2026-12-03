#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
static int calls, firstH=-1; static int pf(int h){ calls++; if(firstH<0)firstH=h; return calls%3!=0; }   // pretend every 3rd call is "not ready"
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Host H=*hl_host(); H.prefetch=pf; Run*R=run_create(g,&H); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,23);
 printf("hot list: n=%d\n",R->hotN); for(int k=0;k<100;k++){ run_step(R,33); run_draw(R); } printf("prefetch calls=%d pos=%d/%d first=%d\n",calls,R->hotPos,R->hotN,firstH); }
