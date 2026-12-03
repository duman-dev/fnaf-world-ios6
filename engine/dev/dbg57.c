#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf");
 for(int fr=0;fr<32;fr++){ Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,fr); for(int k=0;k<60;k++)run_step(R,33); char fn[64]; snprintf(fn,64,"/tmp/fr%02d.ppm",fr); run_draw(R); hl_save_ppm(fn); printf("frame %d ok objs=%d\n",fr,R->maxObjs);} }
