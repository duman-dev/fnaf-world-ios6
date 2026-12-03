#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); srand(11);
 for(int fr=0;fr<32;fr++){ if(fr==4||fr==10||fr==12||fr==19)continue; Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,fr);
  for(int k=0;k<900;k++){ if(k%25==0)run_touch(R,0,rand()%800,rand()%480,1); if(k%25==8)run_touch(R,0,rand()%800,rand()%480,0); run_step(R,33); if(k%4==0)run_draw(R); if(R->frameIndex!=fr)break; } } }
