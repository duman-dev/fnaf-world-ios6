#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void);
int main(){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); Run*R=run_create(g,hl_host()); run_begin(R,19); int last=19;
 for(int s=0;s<2600;s++){ run_step(R,33); if(R->frameIndex!=last){printf("s=%d -> frame %d\n",s,R->frameIndex+1);last=R->frameIndex;}
  static int stop; if(s%300==0){Obj*fb=R->objs[10]; printf("s=%d t=%d fb v0=%d v1=%d anim=%d hidden dlg1=%d\n",s,(int)R->timer,val_int(&fb->vals[0]),val_int(&fb->vals[1]),fb->raAnimOn,R->objs[14]->rsFlags&1);}  for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->text&&strstr(o->text,"But you don"))stop=1;} if(!stop&&s%30==10&&R->frameIndex==19){ run_touch(R,0,400,240,1); run_step(R,33); run_touch(R,0,400,240,0);
   for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&strstr(o->def->name,"dialogue")&&!(o->rsFlags&1))printf("s=%d shown %s: %.40s\n",s,o->def->name,o->text);} } }
}
