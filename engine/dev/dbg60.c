#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf");
 int fr=atoi(argv[1]); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,fr); for(int k=0;k<60;k++)run_step(R,33);

 Obj*hb=0,*sp=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(!strcmp(o->def->name,"plr hitbox"))hb=o; if(!strcmp(o->def->name,"plr sprite"))sp=o;}
 int cx=128,cy=368; int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};

 run_touch(R,0,cx,cy,1); for(int k=0;k<3;k++)run_step(R,33); run_touch(R,0,cx+55,cy,1);
 for(int k=0;k<40;k++){ run_step(R,33); {Obj*jr=0,*js=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"obj joy radius"))jr=o; if(o&&o->def->name&&!strcmp(o->def->name,"obj joy stick"))js=o;} printf("jr ang=%.0f pos=%d,%d stick=%d,%d mouse=%d,%d\n",jr->rcAngle,jr->x,jr->y,js->x,js->y,R->mouseX,R->mouseY);} printf("k=%d hb=%d,%d spd=%d dir=%d mvt=%d sp=%d,%d\n",k,hb->x,hb->y,hb->rcSpeed,hb->rcDir,hb->rcMovementType,sp->x,sp->y); }
}
