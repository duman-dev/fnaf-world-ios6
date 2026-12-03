#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); Run*R=run_create(g,hl_host()); for(int i=0;i<12;i++){const FontDef*F=run_font(R,i); if(F)printf("%d: %s h=%d w=%d weight=%d\n",i,F->face,F->height,F->width,F->weight);} }
