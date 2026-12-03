#include "fw_run.h"
#include "fw_internal.h"
#include <math.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,23); steps(150);
 Obj*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;}
 int dists[]={4,10,20,30,45,60,80,110}; double angs[]={0,45,90,200};
 for(int ai=0;ai<4;ai++) for(int di=0;di<8;di++){ run_touch(R,0,128,368,0); steps(8);
   run_touch(R,0,128,368,1); steps(3); double rad=angs[ai]*3.14159265/180; run_touch(R,0,128+(int)(dists[di]*cos(rad)),368-(int)(dists[di]*sin(rad)),1); steps(3);
   int x0=hb->x,y0=hb->y; steps(10); double mv=hypot(hb->x-x0,hb->y-y0)/10; printf("ang=%3.0f dist=%3d -> %.2f px/step spd=%d dir=%d\n",angs[ai],dists[di],mv,hb->rcSpeed,hb->rcDir); }
}
