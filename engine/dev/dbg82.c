#include "fw_run.h"
#include "fw_internal.h"
#include <string.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf");
 for(int fr=0;fr<32;fr++){ Run*R=run_create(g,hl_host()); run_begin(R,1); run_begin(R,fr); run_step(R,33);
  for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->oc)continue; for(int t=0;t<o->oc->nTexts;t++){ const char*s=o->oc->texts[t].text; if(s&&strstr(s,"shut this"))printf("frame %d obj %s #%d text %d: %s\n",fr,o->def->name,i,t,s);} } } }
