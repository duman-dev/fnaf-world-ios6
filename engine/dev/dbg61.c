#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf");
 int fr=atoi(argv[1]); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,fr); for(int k=0;k<60;k++)run_step(R,33);

 Obj*hb=0,*sp=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(!strcmp(o->def->name,"plr hitbox"))hb=o; if(!strcmp(o->def->name,"plr sprite"))sp=o;}
 int cx=128,cy=368; int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};


 extern int col_background(Run*,Obj*,int,int);
 run_touch(R,0,cx,cy,1); for(int k=0;k<3;k++)run_step(R,33); run_touch(R,0,cx+55,cy,1);
 for(int k=0;k<60;k++) run_step(R,33);
 printf("hb=%d,%d size=%dx%d hot=%d,%d  col here=%d\n",hb->x,hb->y,hb->imgW,hb->imgH,hb->imgHX,hb->imgHY,col_background(R,hb,hb->x,hb->y));
 for(int dy=-40;dy<=40;dy+=10){ for(int dx=-40;dx<=40;dx+=10) printf("%d",col_background(R,hb,hb->x+dx,hb->y+dy)?1:0); printf("\n"); }
 printf("flags: vals "); for(int k=0;k<hb->nVals&&k<8;k++)printf("%d ",val_toint(hb->vals[k])); printf(" flagsw=%x rcSpeed=%d\n",hb->valFlags,hb->rcSpeed);
 extern void mvt_debug(Obj*); mvt_debug(hb); printf("\n"); run_touch(R,0,cx,cy,0); for(int k=0;k<5;k++)run_step(R,33); run_touch(R,0,cx,cy,1); for(int k=0;k<3;k++)run_step(R,33); run_touch(R,0,cx-55,cy,1); for(int k=0;k<12;k++){ run_step(R,33); printf("L k=%d hb=%d,%d ",k,hb->x,hb->y); mvt_debug(hb); printf("\n"); }
 // list backdrops overlapping
 int nn=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||o->type!=1)continue; if(abs(o->x-hb->x)<80&&abs(o->y-hb->y)<80&&nn++<10)printf("BD %s #%d %d,%d %dx%d\n",o->def->name,i,o->x,o->y,o->imgW,o->imgH);}
}
