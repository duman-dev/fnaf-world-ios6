#include "fw_run.h"
#include "fw_internal.h"
#include <math.h>
extern int hl_init(const char *, const char *); extern Host *hl_host(void); extern void hl_save_ppm(const char*);
static Run *R;
static void steps(int n) { for (int i = 0; i < n; i++) run_step(R, 33); }
static int tapname(const char *nm) {
    for (int i = R->maxObjs - 1; i >= 0; i--) { Obj *o = R->objs[i]; if (!o || !o->def->name || strcmp(o->def->name, nm)) continue; if (o->rsFlags & 1) continue;
        int x = o->x - o->imgHX + o->imgW / 2, y = o->y - o->imgHY + o->imgH / 2; if (x < 0 || x > 800 || y < 0 || y > 480) continue;
        run_touch(R, 0, x, y, 1); steps(1); run_touch(R, 0, x, y, 0); steps(40); printf("tapped %s at %d,%d -> frame %d\n", nm, x, y, R->frameIndex + 1); return 1; }
    printf("no visible %s\n", nm); return 0;
}
static Run*RR; static Obj*js2(){for(int i=0;i<RR->maxObjs;i++){Obj*o=RR->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"obj joy stick"))return o;}return 0;}
void mvt_debug(Obj*);
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    R = run_create(g, hl_host()); RR=R; run_begin(R, 1); v_set_int(&R->gvals[24], 1); steps(200); printf("gv24=%d\n", v_int(&R->gvals[24]));
    tapname("btt start"); steps(100);
    tapname("btt slot"); steps(30); tapname("btt new game"); steps(30); tapname("btt yes"); steps(60);
    tapname("btt adventure"); steps(60); tapname("btt normal"); steps(200);
    printf("now frame %d\n", R->frameIndex + 1);
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && o->type == 2 && !(o->rsFlags & 1)) { static char seen[64][40]; static int ns; int dup = 0; for (int k = 0; k < ns; k++) if (!strcmp(seen[k], o->def->name)) dup = 1; if (!dup && ns < 64) { strcpy(seen[ns++], o->def->name); printf("  visible: %s (%d,%d) flags=%d\n", o->def->name, o->x, o->y, o->valFlags); } } }
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "spr select")) printf("select#%d x=%d vars: %d %d %d %d %d\n", i, o->x, v_int(&o->vals[0]), v_int(&o->vals[1]), v_int(&o->vals[2]), v_int(&o->vals[3]), v_int(&o->vals[4])); }
    printf("gv24 before done=%d\n", v_int(&R->gvals[24])); tapname("btt done"); steps(120); printf("gv24 after=%d\n", v_int(&R->gvals[24])); printf("after DONE frame %d\n", R->frameIndex + 1); run_draw(R); hl_save_ppm("/tmp/p5.ppm");
    { int last=R->frameIndex;
      for (int k=0;k<1900;k++){ int fr=R->frameIndex; steps(1); if(R->frameIndex!=fr)printf("t=%d -> frame %d\n",k,R->frameIndex+1);
        if(R->frameIndex==19&&k%30==10){ Obj*bd=R->objs[12]; int x=400,y=240; if(bd&&!(bd->rsFlags&1)){x=bd->x-bd->imgHX+bd->imgW/2;y=bd->y-bd->imgHY+bd->imgH/2;} run_touch(R,0,x,y,1); steps(1); run_touch(R,0,x,y,0);} 
        if(R->frameIndex==4){ char fn[64]; static int c; if(c<6 && k%8==0){ snprintf(fn,64,"/tmp/f5_%d.ppm",c++); run_draw(R); hl_save_ppm(fn);} } }
      (void)last; }
    printf("final frame %d\n",R->frameIndex+1);

    steps(60);
    extern void mvt_set_x(Run*,Obj*,int); extern void mvt_set_y(Run*,Obj*,int); extern int col_background(Run*,Obj*,int,int); extern int g_joyFloating; g_joyFloating=getenv("FLOAT")?1:0;
    Obj*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;}
    int FX=hb->x,FY=hb->y,found=0;
    for(int y=300;y<2400&&!found;y+=40)for(int x=300;x<3600&&!found;x+=40){ int ok=1; for(int k=0;k<16&&ok;k++){ double a=k*3.14159265/8; if(col_background(R,hb,x+(int)(90*cos(a)),y+(int)(90*sin(a))))ok=0;} if(ok&&!col_background(R,hb,x,y)){FX=x;FY=y;found=1;} }
    printf("free spot %d,%d found=%d\n",FX,FY,found);
    int bx=128,by=368;
    for(int a=90;a<=90;a+=15){ run_touch(R,0,bx,by,0); steps(5); mvt_set_x(R,hb,FX); mvt_set_y(R,hb,FY); steps(3);
      run_touch(R,0,bx,by,1); steps(3); double rad=a*3.14159265/180; run_touch(R,0,bx+(int)(100*cos(rad)),by-(int)(100*sin(rad)),1); int x0=hb->x,y0=hb->y; printf("after teleport hb=%d,%d (wanted %d,%d)\n",x0,y0,FX,FY); for(int k=0;k<10;k++){steps(1); Obj*sp=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"obj joy stick"))sp=o;} printf(" k=%d hb=%d,%d spd=%d stick=%d,%d win=%d,%d mouse=%d,%d\n",k,hb->x,hb->y,hb->rcSpeed,sp->x-R->winX,sp->y-R->winY,R->winX,R->winY,R->mouseX,R->mouseY);}
      int dx=hb->x-x0,dy=hb->y-y0; double ang=atan2(-dy,dx)*180/3.14159265; if(ang<0)ang+=360; printf("finger %3d deg -> moved dx=%d dy=%d (%5.1f deg) dir=%d speed=%d\n",a,dx,dy,(dx||dy)?ang:-1,hb->rcDir,hb->rcSpeed); }
    return 0; }
