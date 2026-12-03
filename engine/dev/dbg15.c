#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19);
 for(int s=0;s<400;s++){ run_step(R,33); if(s%20==0){ Obj*o=R->objs[2]; Obj*t=R->objs[14]; Obj*u=R->objs[17]; printf("s=%d chat anim=%d nfr=%d frame=%d stopped=%d hidT=%d | v0=%d v1=%d v2=%d\n",s,o->raAnimOn,o->raAnimNumFrames,o->raAnimFrame,o->raAnimStopped,t->rsFlags&1, v_int(&o->vals[0]),v_int(&o->vals[1]), o->nVals>2?v_int(&o->vals[2]):-1);} }
}
