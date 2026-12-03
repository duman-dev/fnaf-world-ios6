#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,4);
 for(int s=0;s<200;s++)run_step(R,33);
 Obj*pl=NULL,*js=NULL,*jb=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(!strcmp(o->def->name,"plr overworld"))pl=o; if(!strcmp(o->def->name,"obj joy stick"))js=o; if(!strcmp(o->def->name,"obj joy body"))jb=o;}
 printf("pl %d,%d js %d,%d body %d,%d hid=%d\\n",pl->x,pl->y,js->x,js->y,jb->x,jb->y,jb->rsFlags&1);
int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};
 for(int dd=0;dd<10;dd++){ int d=(dd*3)%8; int x0=pl->x,y0=pl->y; run_touch(R,0,128,368,1); for(int s=0;s<3;s++)run_step(R,33); run_touch(R,0,128+dx[d]*50,368+dy[d]*50,1); for(int s=0;s<20;s++)run_step(R,33);
   printf("drag dir (%d,%d): moved %d,%d  js=%d,%d body hid=%d\n",dx[d],dy[d],pl->x-x0,pl->y-y0,js->x,js->y,jb->rsFlags&1);
   run_touch(R,0,128+dx[d]*50,368+dy[d]*50,0); for(int s=0;s<15;s++)run_step(R,33); printf("  after release: js=%d,%d body=%d,%d hid=%d\n",js->x,js->y,jb->x,jb->y,jb->rsFlags&1);}
}
