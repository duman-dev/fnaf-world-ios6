#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,4);
 const char*want[]={"plr map icon","walker","spr player","spr icon","freddy","spr character icon","plr overworld","plr sprite","spr freddy","spr foxy",0};
 for(int k=0;k<R->nOil;k++){ ObjInfo*oi=&R->oil[k]; if(!oi->name||!oi->oc||!oi->oc->anims)continue; for(int w=0;want[w];w++) if(!strcmp(oi->name,want[w])){ AnimHeader*ah=oi->oc->anims; int cnt=0,fr=0; for(int a=0;a<ah->n;a++) if(ah->exists[a]&&ah->anims[a]){cnt++; for(int dd=0;dd<32;dd++) if(ah->anims[a]->dirs[dd]) fr+=ah->anims[a]->dirs[dd]->nFrames;} printf("%s: %d anims with data, %d frames total (table size %d)\n",oi->name,cnt,fr,ah->n);} }
 // plr character: frames per anim summary
 for(int k=0;k<R->nOil;k++){ ObjInfo*oi=&R->oil[k]; if(oi->name&&!strcmp(oi->name,"plr character")&&oi->oc&&oi->oc->anims){ AnimHeader*ah=oi->oc->anims; int dirsMax=0; for(int a=0;a<ah->n;a++) if(ah->exists[a]&&ah->anims[a]){ int dc=0; for(int dd=0;dd<32;dd++) if(ah->anims[a]->dirs[dd]&&ah->anims[a]->dirs[dd]->nFrames)dc++; if(dc>dirsMax)dirsMax=dc; } printf("plr character: max dirs with frames in one anim = %d\n",dirsMax); } } }
