#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern int col_background(Run*,Obj*,int,int);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33);
 Obj*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;}

 int W=R->levelW/35+2,H=R->levelH/35+2; char*seen=calloc(W*H,1); int*qx=malloc(sizeof(int)*W*H*2);

 { memset(seen,0,W*H); int qh=0,qt=0; int sx=hb->x,sy=hb->y; qx[0]=sx;qx[1]=sy;qt=1; seen[(sy/35)*W+(sx/35)]=1;
   while(qh<qt){ int x=qx[qh*2],y=qx[qh*2+1]; qh++; int dx[4]={35,-35,0,0},dy[4]={0,0,35,-35}; for(int k=0;k<4;k++){int nx=x+dx[k],ny=y+dy[k]; if(nx<0||ny<0||nx>=R->levelW||ny>=R->levelH)continue; int c=(ny/35)*W+(nx/35); if(seen[c])continue; if(col_background(R,hb,nx,ny))continue; seen[c]=1; qx[qt*2]=nx;qx[qt*2+1]=ny;qt++; } }
   const char*names[]={"spr entrance","spr exit","spr glitch"}; for(int nm=0;nm<3;nm++){ int tot=0,ext=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name||strcmp(o->def->name,names[nm]))continue; tot++; if(seen[(o->y/35)*W+(o->x/35)]||seen[((o->y+17)/35)*W+((o->x+17)/35)])ext++; } printf("%s: %d total, %d in the exterior region\n",names[nm],tot,ext);} }
}
