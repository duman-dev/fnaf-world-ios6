#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf");
 int fr=atoi(argv[1]); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,fr); for(int k=0;k<60;k++)run_step(R,33);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(o->type<2)continue; static char seen[200][40]; static int ns; int dup=0; for(int q=0;q<ns;q++)if(!strcmp(seen[q],o->def->name))dup=1; if(!dup&&ns<200){strcpy(seen[ns++],o->def->name); printf("%s #%d %d,%d %dx%d hid=%d mvt=%d\n",o->def->name,i,o->x,o->y,o->imgW,o->imgH,o->rsFlags&1,o->rcMovementType);}}
}
