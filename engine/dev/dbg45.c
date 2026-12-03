#include "fw_run.h"
#include "fw_internal.h"
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run *R; static void steps(int n){for(int i=0;i<n;i++)run_step(R,33);}
static int tapname(const char *nm) {
    for (int i = R->maxObjs - 1; i >= 0; i--) { Obj *o = R->objs[i]; if (!o || !o->def->name || strcmp(o->def->name, nm)) continue; if (o->rsFlags & 1) continue;
        int x = o->x - R->winX - o->imgHX + o->imgW / 2, y = o->y - R->winY - o->imgHY + o->imgH / 2; if (x < 0 || x > 800 || y < 0 || y > 480) continue;
        int fr=R->frameIndex; run_touch(R, 0, x, y, 1); steps(2); run_touch(R, 0, x, y, 0); steps(90); printf("tapped %s at %d,%d -> frame %d\\n", nm, x, y, R->frameIndex + 1); return 1; }
    printf("no visible %s\\n", nm); return 0;
}
int main(int argc,char**argv){ FILE *f=fopen("../build/game.ccn","rb"); fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET); uint8_t*d=malloc(n); if(fread(d,1,n,f)!=(size_t)n)return 1;
 Game*g=fw_load(d,n); hl_init("../build/assets.pak","../build/images.inf"); R=run_create(g,hl_host()); run_begin(R,1); v_set_int(&R->gvals[24],1); steps(200);
 tapname("btt start"); steps(60); run_draw(R); hl_save_ppm("/tmp/c1.ppm"); tapname("btt slot"); steps(200); run_draw(R); hl_save_ppm("/tmp/c2.ppm");
 for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&o->type==2&&!(o->rsFlags&1)&&strstr(o->def->name,"btt"))printf("BTN %s %d,%d alpha=%.2f eff=%#x/%#x anim=%d img=%d\\n",o->def->name,o->x,o->y,o->alphaCoef,o->rsEffect,o->rsEffectParam,o->raAnimOn,o->rcImage);}
  tapname("btt continue"); steps(300); printf("after continue frame %d\n",R->frameIndex+1); run_draw(R); hl_save_ppm("/tmp/c3.ppm");
  for(int k=0;k<8&&R->frameIndex!=4;k++){ Obj*bd=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btt done")&&!(o->rsFlags&1))bd=o;} if(bd){int x=bd->x-bd->imgHX+bd->imgW/2,y=bd->y-bd->imgHY+bd->imgH/2; run_touch(R,0,x,y,1);steps(2);run_touch(R,0,x,y,0);} steps(100); printf("frame %d\n",R->frameIndex+1);}
  run_draw(R); hl_save_ppm("/tmp/c4.ppm");
}
