#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,23);
 Obj*pl=0,*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name){ if(!strcmp(o->def->name,"spr plane foxy"))pl=o; if(!strcmp(o->def->name,"plr hitbox"))hb=o;}}
 MoveDef*md=&hb->oc->moves[0]; printf("move type=%d speed=%d decel=%d accel=%d bounce=%d angles=%d move=%d security=%d dirStart=%x\n",md->type,md->speed,md->decel,md->acc,md->bounce,md->angles,md->move,md->security,md->dirStart);
 for(int k=0;k<70;k++){ steps(1); if(k<12||k%10==0)printf("  k=%d hb=%d spd=%d\n",k,hb->x,hb->rcSpeed);  if(k%50==0)printf("k=%d plane=%d,%d hb=%d,%d hbspd=%d hbmvt=%d\n",k,pl->x,pl->y,hb->x,hb->y,hb->rcSpeed,hb->rcMovementType);
  if(k>=100&&k<500&&k%40==0){ run_touch(R,0,500,200,1); steps(1); run_touch(R,0,500,200,0);} if(k==520){ run_touch(R,0,128,368,1); } if(k==530) run_touch(R,0,200,330,1); if(k==650) run_touch(R,0,128,368,0); } }
