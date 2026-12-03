#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,3);
 for(int h=44;h<60;h++){ int l=R->oiToOil[h]; printf("handle %d -> oil %d name=%s defname=%s type=%d\\n",h,l,l>=0?R->oil[l].name:"-", run_oidef(R,h)?run_oidef(R,h)->name:"-", run_oidef(R,h)?run_oidef(R,h)->type:-1);}
 for(int i=0;i<R->nOil;i++) if(R->oil[i].def && R->oil[i].def->type==32) printf("INI oil %d name=%s handle?\\n",i,R->oil[i].name);
}
