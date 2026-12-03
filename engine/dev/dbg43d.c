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
    int stuck=0; int lx=0,ly=0; int started=0; for(int round=0;round<60&&R->frameIndex==4&&!started;round++){ for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spw player")&&o->x<1200&&o->x>0){} } int trace=0; int d=(round*3+round/8)%8; run_touch(R,0,cx,cy,1); steps(3); run_touch(R,0,cx+dx[d]*55,cy+dy[d]*55,1); if(trace){ Obj*hb=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;} Obj*sn[5]={0}; const char*nm[5]={"plr top","plr bottom","plr left","plr right","plr overworld"}; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; for(int q=0;q<5;q++)if(!strcmp(o->def->name,nm[q]))sn[q]=o;} for(int k=0;k<70;k++){ steps(1); if(k>=52){printf("k=%d hb=%d,%d spd=%d dir=%d |",k,hb->x,hb->y,hb->rcSpeed,hb->rcDir); for(int q=0;q<4;q++)printf(" %s %d,%d %dx%d col=%d;",nm[q]+4,sn[q]->x,sn[q]->y,sn[q]->imgW,sn[q]->imgH,col_background(R,sn[q],sn[q]->x,sn[q]->y)); printf("\n");} }  } else steps(70); run_touch(R,0,cx,cy,0); steps(5); { Obj*bc=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr character"))bc=o;} if(bc){started=1; printf("BATTLE STARTED round=%d\n",round);} }
       Obj*pl2=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr overworld"))pl2=o;}
       if(pl2->x==lx&&pl2->y==ly)stuck++; else stuck=0; lx=pl2->x; ly=pl2->y; if(round%5==0)printf("round %d dir %d plr %d,%d stuckrounds=%d\n",round,d,pl2->x,pl2->y,stuck);}
    steps(200);
    { Obj*rb=NULL,*sw=NULL; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"spr run button"))rb=o; if(o&&o->def->name&&!strcmp(o->def->name,"hud switch party"))sw=o;}
      if(getenv("TAPSW")){ int x=sw->x-R->winX-sw->imgHX+sw->imgW/2,y=sw->y-R->winY-sw->imgHY+sw->imgH/2; printf("tap SWITCH %d,%d\n",x,y); run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0); }
      else { int x=rb->x-R->winX-rb->imgHX+rb->imgW/2,y=rb->y-R->winY-rb->imgHY+rb->imgH/2; printf("hold RUN %d,%d\n",x,y); for(int gi=424;gi<=436;gi++){Group*G=&R->ev->groups[gi]; printf("G%d flags=%#x code=%d\n",gi,G->flags,(int)(G->ev[0].code>>16));} run_touch(R,0,x,y,1); for(int q=0;q<40;q++){ steps(5); if(q%4==0){ {int na=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr attack"))na++;} printf("PLRATTACK count=%d ",na);} printf("RUNSTATE q=%d:",q); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"spr run button")||!strcmp(o->def->name,"btl run")||!strcmp(o->def->name,"hud hold button")))printf(" [%s#%d hid=%d pos=%d,%d v0=%d v1=%d]",o->def->name,i,o->rsFlags&1,o->x,o->y,o->nVals>0?val_toint(o->vals[0]):-9,o->nVals>1?val_toint(o->vals[1]):-9);} printf("\n"); } } run_touch(R,0,x,y,0); } }
    for(int k=0;k<12;k++){ steps(60); char fn[64]; snprintf(fn,64,"/tmp/bt%d.ppm",k); run_draw(R); hl_save_ppm(fn); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")){printf("  ENEMY #%d pos=%d,%d hid=%d mvt=%d spd=%d dir=%d hp=%d anim=%d\n",i,o->x,o->y,o->rsFlags&1,o->rcMovementType,o->rcSpeed,o->rcDir,val_toint(o->vals[1]),o->raAnimOn);}} printf("kk=%d frame=%d p173=%d,%d mvt=%d spd=%d win=%d,%d\n",k,R->frameIndex+1,0,0,0,0,R->winX,R->winY); }
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name||(o->rsFlags&1))continue; if(o->type<2)continue; int sx=o->x-R->winX,sy=o->y-R->winY; if(sx>-300&&sx<1100&&sy>-300&&sy<800&&o->layer<5)printf("VIS %s #%d scr=%d,%d %dx%d layer=%d alpha=%.2f anim=%d\n",o->def->name,i,sx,sy,o->imgW,o->imgH,o->layer,o->alphaCoef,o->raAnimOn);}
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(!strcmp(o->def->name,"spw player")||!strcmp(o->def->name,"plr character")){printf("OBJ %s #%d hid=%d pos=%d,%d vals:",o->def->name,i,o->rsFlags&1,o->x,o->y); for(int k=0;k<o->nVals&&k<8;k++)printf(" %d",val_toint(o->vals[k])); printf(" flags=%#x mvt=%d call=%d hasRoc=%d ofl=%#x",o->valFlags,o->rcMovementType,o->callRoutine,o->hasRoc,o->flags); mvt_debug(o); printf("\n");}}
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(strstr(o->def->name,"enemy")||strstr(o->def->name,"btl")){printf("EN %s #%d hid=%d pos=%d,%d size=%dx%d layer=%d anim=%d\n",o->def->name,i,o->rsFlags&1,o->x,o->y,o->imgW,o->imgH,o->layer,o->raAnimOn);}}
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name||(o->rsFlags&1)||o->layer<7)continue; printf("TOP img=%d eff=%#x %s #%d scr=%d,%d %dx%d layer=%d alpha=%.2f\n",o->rcImage,o->rsEffect,o->def->name,i,o->x-R->winX,o->y-R->winY,o->imgW,o->imgH,o->layer,o->alphaCoef);}
    for(int i=560;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; printf("NEW #%d %s hid=%d pos=%d,%d %dx%d layer=%d\n",i,o->def->name,o->rsFlags&1,o->x,o->y,o->imgW,o->imgH,o->layer);}
    printf("GV: "); for(int g=0;g<40;g++)printf("%d=%d ",g,val_toint(R->gvals[g])); printf("\n");
    return 0;
}
