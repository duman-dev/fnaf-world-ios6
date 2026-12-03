#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,3);
 for(int s=0;s<100;s++)run_step(R,33);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(strstr(o->def->name,"icon")||strstr(o->def->name,"avail")){printf("#%d %s %d,%d hid=%d alpha=%.2f anim=%d fr=%d vals:",i,o->def->name,o->x,o->y,o->rsFlags&1,o->alphaCoef,o->raAnimOn,o->raAnimFrame); for(int k=0;k<o->nVals&&k<5;k++)printf(" %d",val_toint(o->vals[k])); printf("\\n");}}
 run_draw(R); hl_save_ppm("/tmp/p.ppm");
}
