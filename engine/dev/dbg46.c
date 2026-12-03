#include "fw_run.h"
#include "fw_internal.h"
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
    steps(100);
    Obj *pl=NULL; for (int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr overworld"))pl=o;}
    extern int col_background(Run*,Obj*,int,int);
    int cx=128,cy=368; int dx[8]={1,1,0,-1,-1,-1,0,1},dy[8]={0,1,1,1,0,-1,-1,-1};
    { Obj*pl=NULL,*lb=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr overworld"))pl=o; if(o&&o->def->name&&!strcmp(o->def->name,"map lolbit")&&!lb&&o->x>1700&&o->x<1900)lb=o;}
      printf("player %d,%d lolbit %d,%d\n",pl->x,pl->y,lb->x,lb->y);
      int last=R->frameIndex;
      for(int step=0;step<30;step++){
        int dxv=lb->x-pl->x, dyv=lb->y-pl->y; double L=sqrt((double)dxv*dxv+dyv*dyv); if(L<1)L=1; int tx=cx+(int)(55.0*dxv/L), ty=cy+(int)(55.0*dyv/L);
        run_touch(R,0,cx,cy,1); steps(3); run_touch(R,0,tx,ty,1); steps(20);
        if(R->frameIndex!=last){printf("FRAME CHANGE -> %d at step %d pl=%d,%d\n",R->frameIndex+1,step,pl->x,pl->y); break;}
        if(step%3==0)printf("step %d pl=%d,%d\n",step,pl->x,pl->y);
      }
      run_touch(R,0,cx,cy,0); steps(150); run_draw(R); hl_save_ppm("/tmp/s1.ppm");
      for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&o->type==2&&!(o->rsFlags&1)&&(strstr(o->def->name,"btt")||strstr(o->def->name,"hud")))printf("SHOPBTN %s %d,%d %dx%d\n",o->def->name,o->x,o->y,o->imgW,o->imgH);}
    }

    for(int k=0;k<0;k++){ if(k==45){ run_touch(R,0,400,240,1); steps(2); run_touch(R,0,400,240,0);} steps(60); char fn[64]; snprintf(fn,64,"/tmp/bt%d.ppm",k); run_draw(R); hl_save_ppm(fn); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")){printf("  ENEMY #%d pos=%d,%d hid=%d mvt=%d spd=%d dir=%d hp=%d anim=%d\n",i,o->x,o->y,o->rsFlags&1,o->rcMovementType,o->rcSpeed,o->rcDir,val_toint(o->vals[1]),o->raAnimOn);}} printf("k=%d frame=%d p173=%d,%d mvt=%d spd=%d win=%d,%d\n",k,R->frameIndex+1,0,0,0,0,R->winX,R->winY); }
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name||(o->rsFlags&1))continue; if(o->type<2)continue; int sx=o->x-R->winX,sy=o->y-R->winY; if(sx>-300&&sx<1100&&sy>-300&&sy<800&&o->layer<5)printf("VIS %s #%d scr=%d,%d %dx%d layer=%d alpha=%.2f anim=%d\n",o->def->name,i,sx,sy,o->imgW,o->imgH,o->layer,o->alphaCoef,o->raAnimOn);}
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(!strcmp(o->def->name,"spw player")||!strcmp(o->def->name,"plr character")){printf("OBJ %s #%d hid=%d pos=%d,%d vals:",o->def->name,i,o->rsFlags&1,o->x,o->y); for(int k=0;k<o->nVals&&k<8;k++)printf(" %d",val_toint(o->vals[k])); printf(" flags=%#x mvt=%d call=%d hasRoc=%d ofl=%#x",o->valFlags,o->rcMovementType,o->callRoutine,o->hasRoc,o->flags); mvt_debug(o); printf("\n");}}
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(strstr(o->def->name,"enemy")||strstr(o->def->name,"btl")){printf("EN %s #%d hid=%d pos=%d,%d size=%dx%d layer=%d anim=%d\n",o->def->name,i,o->rsFlags&1,o->x,o->y,o->imgW,o->imgH,o->layer,o->raAnimOn);}}
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name||(o->rsFlags&1)||o->layer<7)continue; printf("TOP img=%d eff=%#x %s #%d scr=%d,%d %dx%d layer=%d alpha=%.2f\n",o->rcImage,o->rsEffect,o->def->name,i,o->x-R->winX,o->y-R->winY,o->imgW,o->imgH,o->layer,o->alphaCoef);}
    for(int i=560;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; printf("NEW #%d %s hid=%d pos=%d,%d %dx%d layer=%d\n",i,o->def->name,o->rsFlags&1,o->x,o->y,o->imgW,o->imgH,o->layer);}
    printf("GV: "); for(int g=0;g<40;g++)printf("%d=%d ",g,val_toint(R->gvals[g])); printf("\n");
    { for(int rep=0;rep<2;rep++){ run_touch(R,0,193,107,1); steps(2); run_touch(R,0,193,107,0); steps(90);} run_draw(R); hl_save_ppm("/tmp/s2.ppm"); }
    { Obj*bd=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btt done")&&!(o->rsFlags&1))bd=o;}
      int x=bd->x-bd->imgHX+bd->imgW/2,y=bd->y-bd->imgHY+bd->imgH/2; printf("before tap: down=%d newTouchLoop=%d loop=%d\n",R->touch[0].down,R->newTouchLoop,R->loopCount); run_touch(R,0,x,y,1); printf("after down: newTouchLoop=%d loop=%d tap at %d,%d\n",R->newTouchLoop,R->loopCount,x,y); steps(2); run_touch(R,0,x,y,0);
      for(int k=0;k<12;k++){ steps(6); {Obj*pp=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr overworld"))pp=o;} printf("post-tap step: frame=%d loop=%d pl=%d,%d\n",R->frameIndex+1,R->loopCount,pp?pp->x:-1,pp?pp->y:-1);} steps(54); Obj*pl=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr overworld"))pl=o;} printf("after done k=%d frame=%d pl=%d,%d\n",k,R->frameIndex+1,pl?pl->x:-1,pl?pl->y:-1);} }
    return 0;
}
