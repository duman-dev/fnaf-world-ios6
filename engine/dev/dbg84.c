#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run*R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,atoi(argv[1])); steps(60);
 Frame*F=R->frame; for(int i=0;i<F->nLOs;i++){ LevObj*lo=&F->los[i]; OIDef*dd=run_oidef(R,lo->oi); if(dd&&dd->obstacle&&dd->type==1){ ImgInfo*ii=R->host->img_info(dd->image); printf("OBST %s at %d,%d %dx%d layer=%d\n",dd->name?dd->name:"?",lo->x,lo->y,ii?ii->w:0,ii?ii->h:0,lo->layer);} }
 Obj*hb=0,*ch=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name){ if(!strcmp(o->def->name,"plr ymovement"))hb=o; if(!strcmp(o->def->name,"plr chica"))ch=o;}} printf("hb layer=%d chica layer=%d\n",hb->layer,ch->layer);
 extern int col_background(Run*,Obj*,int,int);
 for(int x=290;x<=1500;x+=100){ int ytop=-1; for(int y=0;y<480;y++) if(col_background(R,hb,x,y)){ytop=y;break;} printf("x=%d first colliding y=%d\n",x,ytop); } }
