#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run *R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,0); steps(200);
 run_begin(R,3); v_set_int(&R->gvals[24],1); steps(150);
 // list icons & tap one character, see what happens
  int pick[8][2]={{23,23},{96,23},{169,23},{242,23},{315,23},{388,23},{461,23},{534,23}};
  for(int c=0;c<3;c++){ fprintf(stderr,"=== pick %d\n",c); Obj*ic=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr character icon")&&o->x==pick[c][0]&&o->y==pick[c][1])ic=o;}
    int x=ic->x+30,y=ic->y+30; run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0); steps(4); run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0); steps(40);
    int sel=0,av=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr select")&&o->x>=0)sel++; if(o&&o->def->name&&!strcmp(o->def->name,"spr available")&&o->x>=0)av++;} printf("pick %d: select=%d available=%d | ",c,sel,av); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr available"))printf("(%d,%d v%d,%d) ",o->x,o->y,val_toint(o->vals[0]),val_toint(o->vals[1]));} printf("\n");
    if(c==1||c==7){char fn[32];snprintf(fn,32,"/tmp/pk%d.ppm",c);run_draw(R);hl_save_ppm(fn);} }
  fprintf(stderr,"=== DONE\n"); { Obj*bd=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btt done")&&!(o->rsFlags&1))bd=o;} int x=bd->x+30,y=bd->y+20; run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0); steps(200); printf("after done frame %d\n",R->frameIndex+1);} 
}
