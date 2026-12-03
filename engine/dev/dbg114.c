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
static int cx2(){return 128;} static int cy2(){return 368;}
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    R = run_create(g, hl_host()); RR=R; run_begin(R, 1); v_set_int(&R->gvals[24], 1); steps(200); printf("gv24=%d\n", v_int(&R->gvals[24]));
    tapname("btt start"); steps(100);
    tapname("btt slot"); steps(30); tapname("btt continue"); steps(300);
    printf("now frame %d\n", R->frameIndex + 1);
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && o->type == 2 && !(o->rsFlags & 1)) { static char seen[64][40]; static int ns; int dup = 0; for (int k = 0; k < ns; k++) if (!strcmp(seen[k], o->def->name)) dup = 1; if (!dup && ns < 64) { strcpy(seen[ns++], o->def->name); printf("  visible: %s (%d,%d) flags=%d\n", o->def->name, o->x, o->y, o->valFlags); } } }
    for (int i = 0; i < R->maxObjs; i++) { Obj *o = R->objs[i]; if (o && o->def->name && !strcmp(o->def->name, "spr select")) printf("select#%d x=%d vars: %d %d %d %d %d\n", i, o->x, v_int(&o->vals[0]), v_int(&o->vals[1]), v_int(&o->vals[2]), v_int(&o->vals[3]), v_int(&o->vals[4])); }
    printf("gv24 before done=%d\n", v_int(&R->gvals[24])); if(getenv("MODE")){ int m=atoi(getenv("MODE")); if(m>=1){tapname("btt reset");steps(20);} if(m>=2){ int n=m-1; int xs[8]={58,131,204,277,350,423,496,569}; for(int q=0;q<n;q++){ int x=xs[q%8], y=58; run_touch(R,0,x,y,1); steps(1); run_touch(R,0,x,y,0); steps(4); run_touch(R,0,x,y,1); steps(1); run_touch(R,0,x,y,0); steps(20);} printf("selected %d icons\n",n);} }  tapname("btt done"); steps(120); printf("gv24 after=%d\n", v_int(&R->gvals[24])); printf("after DONE frame %d\n", R->frameIndex + 1); run_draw(R); hl_save_ppm("/tmp/p5.ppm");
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

    extern void mvt_set_x(Run*,Obj*,int); extern void mvt_set_y(Run*,Obj*,int);
    Obj*hb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr hitbox"))hb=o;}
    int areas[64][2],na=0; for(int i=0;i<R->maxObjs&&na<64;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"map area")){areas[na][0]=o->x;areas[na][1]=o->y;na++;}}
    printf("areas=%d\n",na);
    int bad=0,battles=0;
    for(int a=0;a<na&&a<40;a++){
      // go to the area
      if(R->frameIndex!=4){ printf("not in forest (frame %d)\n",R->frameIndex+1); break; }
      mvt_set_x(R,hb,areas[a][0]+100); mvt_set_y(R,hb,areas[a][1]+100); v_set_int(&R->gvals[27],3); steps(20);
      int started=0, firstK=-1;
      for(int k=0;k<700&&!started;k++){ if(k%45==0){ run_touch(R,0,cx2(),cy2(),0); run_touch(R,0,cx2(),cy2(),1); steps(2); run_touch(R,0,cx2()+(k%90?55:-55),cy2()+30,1);} steps(1); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1)){started=1;break;}} }
      run_touch(R,0,cx2(),cy2(),0);
      if(!started){ printf("area %d (%d,%d): no battle\n",a,areas[a][0],areas[a][1]); continue; }
      battles++;
      int early=0; printf("area %d battle: ",a);
      for(int k=0;k<120;k++){ steps(1); if(k%30==0){ for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1)){ int hp=v_int(&o->vals[1]); printf(" hp=%d",hp); if(hp<=0)early=1; }} printf(" |"); } }
      printf(" %s\n",early?"EARLY DEATH":"ok"); if(early)bad++;
      // finish battle: kill with run? wait until back in forest
      for(int k=0;k<2500&&R->frameIndex==4;k++){ steps(1); int inb=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"btl enemy")&&!(o->rsFlags&1))inb=1; if(o&&o->def->name&&(!strcmp(o->def->name,"spr move")||strstr(o->def->name,"mov button"))&&!(o->rsFlags&1)&&o->imgW>60&&k%10==0){int x=o->x-R->winX-o->imgHX+o->imgW/2,y=o->y-R->winY-o->imgHY+o->imgH/2; run_touch(R,0,x,y,1); steps(2); run_touch(R,0,x,y,0);} } if(!inb&&k>200)break; }
    }
    printf("battles=%d earlyDeaths=%d\n",battles,bad); return 0; }
