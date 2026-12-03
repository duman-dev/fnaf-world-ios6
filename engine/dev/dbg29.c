#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,4);
 for(int s=0;s<12;s++){ run_step(R,33); printf("s=%d win=%d,%d:",s,R->winX,R->winY); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(strstr(o->def->name,"joy")||!strcmp(o->def->name,"plr overworld")))printf(" [%s %d,%d%s]",o->def->name+4,o->x,o->y,(o->rsFlags&1)?"h":"");} printf("\\n"); }
}
