#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19);
 for(int s=0;s<1400;s++){ run_step(R,33); if(s%30==10){ run_touch(R,0,400,240,1); run_step(R,33); run_touch(R,0,400,240,0);} }
 printf("timer=%d frame=%d\n",(int)R->timer,R->frameIndex+1);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; printf("#%d %s hid=%d anim=%d pos=%d,%d vals:",i,o->def->name,o->rsFlags&1,o->raAnimOn,o->x,o->y); for(int k=0;k<o->nVals&&k<6;k++)printf(" %d",val_int(&o->vals[k])); printf("\n");}
 for(int k=0;k<40;k++)printf("g%d=%d ",k,val_int(&R->gvals[k])); printf("\n");
}
