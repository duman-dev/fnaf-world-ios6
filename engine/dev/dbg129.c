#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,4); ImgInfo*dummy=0;
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr character")){ printf("nAnims=%d nVals=%d\n",o->oc->anims->n,o->nVals); for(int a=0;a<o->oc->anims->n&&a<80;a++){ { Anim*A=o->oc->anims->exists[a]?o->oc->anims->anims[a]:0; printf(" anim %d: %s",a,A?"":"(none)"); if(A){ for(int dd=0;dd<32;dd++) if(A->dirs[dd]&&A->dirs[dd]->nFrames){ printf(" dir%d:%df(img %d)",dd,A->dirs[dd]->nFrames,A->dirs[dd]->frames[0]); break;} } printf("\n"); } } printf("\n"); } } }
