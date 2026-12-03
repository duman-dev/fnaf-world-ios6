#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,26); steps(60);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strncmp(o->def->name,"plr",3)||!strncmp(o->def->name,"spr chica",9)||strstr(o->def->name,"chica")))printf("%s #%d pos=%d,%d %dx%d hid=%d mvt=%d type=%d\n",o->def->name,i,o->x,o->y,o->imgW,o->imgH,o->rsFlags&1,o->rcMovementType,o->type);}
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->oc&&o->oc->nMoves>0&&o->oc->moves[0].type==14)printf("MOD %s #%d module=%s\n",o->def->name,i,o->oc->moves[0].module?o->oc->moves[0].module:"(null)");}
 for(int k=0;k<200;k++){ if(k==20){run_touch(R,0,752,416,1);} if(k==30)run_touch(R,0,752,416,0); steps(1);
  if(k%8==0){ for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"plr ymovement")||!strcmp(o->def->name,"spr chica")||!strcmp(o->def->name,"plr chica")))printf("k=%d %s y=%d x=%d win=%d,%d\n",k,o->def->name,o->y,o->x,R->winX,R->winY);} } }
}
