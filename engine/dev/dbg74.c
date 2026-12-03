#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1);
 for(int k=0;k<200;k++){ run_step(R,33);
  if(k%12==0){ printf("k=%d winXY=%d,%d layers:",k,R->winX,R->winY); for(int l=0;l<R->nLayers;l++)printf(" L%d(%.2f,%.2f)",l,R->layers[l].xCoef,R->layers[l].yCoef); printf("\n");
   for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&o->type>=2&&!(o->rsFlags&1)&&o->imgW>150&&o->layer<8)printf("   %s #%d layer=%d pos=%d,%d %dx%d mvt=%d\n",o->def->name,i,o->layer,o->x,o->y,o->imgW,o->imgH,o->rcMovementType);}
   char fn[64]; snprintf(fn,64,"/tmp/in%02d.ppm",k/12); run_draw(R); hl_save_ppm(fn);} } }
