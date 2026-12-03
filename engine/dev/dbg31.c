#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,0); int last=0; uint32_t t0=0;
 for(int s=0;s<900;s++){ run_step(R,33); if(R->frameIndex!=last){printf("t=%.1fs -> frame %d (prev lasted %.1fs)\\n",s*0.033,R->frameIndex+1,(s*33-t0)/1000.0);last=R->frameIndex;t0=s*33;} }
 printf("end frame %d\\n",R->frameIndex+1);
}
