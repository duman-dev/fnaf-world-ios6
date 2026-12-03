#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); run_begin(R,4);
 for(int s=0;s<atoi(argv[1]);s++)run_step(R,33);
 printf("frame %d win=%d,%d\n",R->frameIndex+1,R->winX,R->winY);
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; int dup=0; for(int k=0;k<i;k++){Obj*p=R->objs[k]; if(p&&p->def->name&&!strcmp(p->def->name,o->def->name))dup=1;} if(!dup){int c=0; for(int k=0;k<R->maxObjs;k++){Obj*p=R->objs[k]; if(p&&p->def->name&&!strcmp(p->def->name,o->def->name))c++;} printf("%s x%d (%d,%d) hid=%d\n",o->def->name,c,o->x,o->y,o->rsFlags&1);}}
 run_draw(R); hl_save_ppm("/tmp/g.ppm");
}
