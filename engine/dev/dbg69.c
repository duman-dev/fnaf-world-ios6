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
    steps(300);
    { Obj*hb=0,*en=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||!o->def->name)continue; if(!strcmp(o->def->name,"plr hitbox"))hb=o; if(!strcmp(o->def->name,"map endo"))en=o;}
      printf("hb %d,%d endo %d,%d\n",hb->x,hb->y,en->x,en->y);
      int vics=0,lv=0;
      for(int k=0;k<2500;k++){
        if(k==0||k%400==0){ extern void mvt_set_x(Run*,Obj*,int); extern void mvt_set_y(Run*,Obj*,int); mvt_set_x(R,hb,en->x); mvt_set_y(R,hb,en->y);} 
        steps(1);
        { Obj*v2=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl victory"))v2=o;} if(v2&&!(v2->rsFlags&1)&&k%7==0){ run_touch(R,0,100+(k*37)%600,100+(k*53)%300,1); steps(1); run_touch(R,0,100+(k*37)%600,100+(k*53)%300,0);} }
        Obj*vic=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl victory"))vic=o;}
        int mb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"spr move")||strstr(o->def->name,"mov button"))&&!(o->rsFlags&1)&&o->imgW>60){ if(k%10==0){int x=o->x-R->winX-o->imgHX+o->imgW/2,y=o->y-R->winY-o->imgHY+o->imgH/2; run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0);} break;} }
        int vis=vic&&!(vic->rsFlags&1); if(vis&&!lv){vics++;printf("k=%d VICTORY #%d frame=%d endo hid=%d\n",k,vics,R->frameIndex+1,en->rsFlags&1);} lv=vis; }
      printf("victories=%d\n",vics); }
    return 0; }
