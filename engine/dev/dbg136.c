#include "fw_run.h"
#include "fw_internal.h"
#include <math.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern int col_background(Run*,Obj*,int,int); extern void mvt_set_x(Run*,Obj*,int); extern void mvt_set_y(Run*,Obj*,int);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,4); steps(200); v_set_int(&R->gvals[27],99999);
 Obj*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;}
 srand(7); double sum=0; int cnt=0, stuck=0; int tests=0;
 for(int t=0;t<120;t++){ int x=1200+rand()%2500, y=700+rand()%1500; if(col_background(R,hb,x,y)) continue; int a=(rand()%32); double rad=a*3.14159265/16;
   run_touch(R,0,128,368,0); steps(3); mvt_set_x(R,hb,x); mvt_set_y(R,hb,y); steps(3);
   run_touch(R,0,128,368,1); steps(3); run_touch(R,0,128+(int)(70*cos(rad)),368-(int)(70*sin(rad)),1); int x0=hb->x,y0=hb->y; for(int k=0;k<40;k++){ steps(1); if(tests<3&&k%4==0)printf("t%d a=%d k=%d hb=%d,%d spd=%d dir=%d\n",tests,a,k,hb->x,hb->y,hb->rcSpeed,hb->rcDir);}
   double dist=hypot(hb->x-x0,hb->y-y0); double expect=40*3.4; tests++; sum+=dist/expect; if(dist<expect*0.2)stuck++; }
 if(0)printf("tests=%d avg progress=%.2f stuck(<20%%)=%d\n",tests,sum/tests,stuck); }
