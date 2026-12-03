#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run *R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,0); steps(200);
 run_begin(R,3); v_set_int(&R->gvals[24],1); steps(150);
 // list icons & tap one character, see what happens
  Obj*ic=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr character icon")&&o->x==96&&o->y==23)ic=o;}
  int x=ic->x+30,y=ic->y+30;
  fprintf(stderr,"=== TAP1\n"); run_touch(R,0,x,y,1); steps(1); fprintf(stderr,"=== TAP1 up\n"); run_touch(R,0,x,y,0); steps(5);
  { for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"spr available")||!strcmp(o->def->name,"spr select")))printf("%s #%d %d,%d v%d,%d\n",o->def->name,i,o->x,o->y,val_toint(o->vals[0]),val_toint(o->vals[1]));} }
  fprintf(stderr,"=== TAP2\n"); run_touch(R,0,x,y,1); steps(1); fprintf(stderr,"=== TAP2 up\n"); run_touch(R,0,x,y,0); steps(5);
  printf("--after tap2\n"); { for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"spr available")||!strcmp(o->def->name,"spr select")))printf("%s #%d %d,%d v%d,%d\n",o->def->name,i,o->x,o->y,val_toint(o->vals[0]),val_toint(o->vals[1]));} }
  steps(20); fprintf(stderr,"=== SINGLE TAP3\n"); run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0); steps(20);
  printf("--after single tap3\n"); { for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"spr available")||!strcmp(o->def->name,"spr select")))printf("%s #%d %d,%d v%d,%d\n",o->def->name,i,o->x,o->y,val_toint(o->vals[0]),val_toint(o->vals[1]));} }
}
