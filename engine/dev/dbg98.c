#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,26); steps(60);
 Obj*ch=0,*hb=0,*rar=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name){ if(!strcmp(o->def->name,"plr chica"))ch=o; if(!strcmp(o->def->name,"btt rarrow"))rar=o; }}
 int rx=rar->x-rar->imgHX+rar->imgW/2, ry=rar->y-rar->imgHY+rar->imgH/2; printf("rarrow at %d,%d\n",rx,ry);
 run_touch(R,0,rx,ry,1);
 int lastfr=R->frameIndex; int lastx=-1;
 for(int k=0;k<3000;k++){ steps(1); if(k>=118&&k<=130){ printf("k=%d chica=%d,%d:",k,ch->x,ch->y); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr petal"))printf(" [%d,%d v=%d s=%d hid=%d]",o->x,o->y,o->rcDir,o->rcSpeed,o->rsFlags&1);} printf("\n"); } if(k%25==0){printf("k=%d chica x=%d y=%d hid=%d win=%d frame=%d\n",k,ch->x,ch->y,ch->rsFlags&1,R->winX,R->frameIndex+1);} if(R->frameIndex!=lastfr){printf("frame change -> %d at k=%d\n",R->frameIndex+1,k);break;} if(ch->rsFlags&1){printf("chica hidden (dead?) at k=%d x=%d y=%d\n",k,ch->x,ch->y); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&abs(o->x-ch->x)<260&&abs(o->y-ch->y)<300&&o!=ch)printf("   near %s #%d %d,%d %dx%d hid=%d mvt=%d layer=%d\n",o->def->name,i,o->x,o->y,o->imgW,o->imgH,o->rsFlags&1,o->rcMovementType,o->layer);} run_draw(R); hl_save_ppm("/tmp/dead.ppm"); break;} } }
