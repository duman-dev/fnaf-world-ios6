#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern int col_background(Run*,Obj*,int,int);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,atoi(argv[1])); run_step(R,33);
 Obj*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;}
 int W=R->levelW/35+2,H=R->levelH/35+2; char*seen=calloc(W*H,1); int*qx=malloc(sizeof(int)*W*H*2); int qh=0,qt=0;
 int sx=hb->x,sy=hb->y; qx[qt*2]=sx; qx[qt*2+1]=sy; qt++; seen[(sy/35)*W+(sx/35)]=1; int cnt=0;
 while(qh<qt){ int x=qx[qh*2],y=qx[qh*2+1]; qh++; cnt++; int dx[4]={35,-35,0,0},dy[4]={0,0,35,-35}; for(int k=0;k<4;k++){int nx=x+dx[k],ny=y+dy[k]; if(nx<0||ny<0||nx>=R->levelW||ny>=R->levelH)continue; int c=(ny/35)*W+(nx/35); if(seen[c])continue; if(col_background(R,hb,nx,ny))continue; seen[c]=1; qx[qt*2]=nx;qx[qt*2+1]=ny;qt++; } }
{ FILE*o=fopen("/tmp/reach.pgm","wb"); fprintf(o,"P5\n%d %d\n255\n",W,H); for(int y=0;y<H;y++)for(int x=0;x<W;x++){ int cx=x*35+17,cy=y*35+17; int wall=col_background(R,hb,cx,cy); fputc(seen[y*W+x]?255:(wall?60:140),o);} fclose(o);} printf("level %dx%d reachable cells=%d (of %d) bbox: ",R->levelW,R->levelH,cnt,W*H); int minx=99999,maxx=0,miny=99999,maxy=0; for(int y=0;y<H;y++)for(int x=0;x<W;x++)if(seen[y*W+x]){if(x<minx)minx=x;if(x>maxx)maxx=x;if(y<miny)miny=y;if(y>maxy)maxy=y;} printf("%d-%d x %d-%d (cells of 35px)\n",minx,maxx,miny,maxy); }
