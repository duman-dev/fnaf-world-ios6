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
int main(int argc, char **argv) {
    FILE *f = fopen("../build/game.ccn", "rb"); fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET); uint8_t *d = malloc(n); if (fread(d,1,n,f)!=(size_t)n) return 1;
    Game *g = fw_load(d, n); hl_init("../build/assets.pak", "../build/images.inf");
    R = run_create(g, hl_host()); run_begin(R, 1); v_set_int(&R->gvals[24], 1); steps(200); printf("gv24=%d\n", v_int(&R->gvals[24]));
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
        if(R->frameIndex==4&&k%40==0){printf("k=%d win=%d,%d:",k,R->winX,R->winY); for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&(!strcmp(o->def->name,"obj joy stick")||!strcmp(o->def->name,"plr overworld")))printf(" [%s %d,%d]",o->def->name,o->x,o->y);} printf("\n");} if(R->frameIndex==4){ char fn[64]; static int c; if(c<6 && k%8==0){ snprintf(fn,64,"/tmp/f5_%d.ppm",c++); run_draw(R); hl_save_ppm(fn);} } }
      (void)last; }
    printf("final frame %d\n",R->frameIndex+1);
    Obj *pl=NULL; for (int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->def->name&&!strcmp(o->def->name,"plr overworld"))pl=o;}
    if(pl)printf("plr %d,%d win=%d,%d\n",pl->x,pl->y,R->winX,R->winY); else printf("no plr\n");
    run_touch(R,0,128,368,1); steps(3); run_touch(R,0,200,368,1); steps(60);
    if(pl)printf("plr after %d,%d win=%d,%d\n",pl->x,pl->y,R->winX,R->winY);
    for(int l=0;l<R->nLayers;l++)printf("layer %d opt=%#x x=%d y=%d coef=%.2f,%.2f nBkd=%d\n",l,R->layers[l].dwOptions,R->layers[l].x,R->layers[l].y,R->layers[l].xCoef,R->layers[l].yCoef,R->game?0:0);
    {int vis=0; for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||(o->rsFlags&1)||!o->hasSpr)continue; int sx=o->x-R->winX,sy=o->y-R->winY; if(sx>-100&&sx<900&&sy>-100&&sy<580){ if(vis++<25)printf("vis %s (%d,%d) img=%d layer=%d\n",o->def->name,sx,sy,o->rcImage,o->layer);} } printf("visible sprites on screen: %d\n",vis);
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(!o||(o->rsFlags&1))continue; if(!(o->rsFlags&1)&&o->x-R->winX<200&&o->x-R->winX>-300&&o->y-R->winY>-50&&o->y-R->winY<500&&(o->imgW>=60||o->imgH>=200)) printf("LEFT %s #%d scr=%d,%d size=%dx%d layer=%d type=%d img=%d\n",o->def->name,i,o->x-R->winX,o->y-R->winY,o->imgW,o->imgH,o->layer,o->type,o->rcImage);if(0)if(strstr(o->def->name,"perspective"))printf("PERSP img=%d anim=%d dir=%d nfr=%d\n",o->rcImage,o->raAnimOn,o->raAnimDir,o->raAnimNumFrames); printf("BIG %s #%d pos=%d,%d size=%dx%d layer=%d eff=%d/%d alpha=%.2f flags=%#x type=%d\n",o->def->name,i,o->x,o->y,o->imgW,o->imgH,o->layer,o->rsEffect,o->rsEffectParam,o->alphaCoef,o->oeFlags,o->type);}}
    
    for(int i=0;i<R->maxObjs;i++){Obj*o=R->objs[i]; if(o&&o->layer==3&&!(o->rsFlags&1)&&o->type>=2){int sx=o->x-R->winX,sy=o->y-R->winY; if(sx<200&&sx>-200)printf("L3 obj %s scr=%d,%d %dx%d eff=%d\n",o->def->name,sx,sy,o->imgW,o->imgH,o->rsEffect);}}
    { Frame*f=R->frame; for(int i=0;i<f->nLOs;i++){LevObj*lo=&f->los[i]; if(lo->layer==3&&lo->type<=1){OIDef*d=run_oidef(R,lo->oi); int sx=lo->x-R->winX,sy=lo->y-R->winY; if(d&&sx<200&&sx>-2000&&sy>-500&&sy<600)printf("img=%d ink=%#x/%d ",d->image,d->ink,d->inkParam);printf("L3 bkd type=%d shape=%d fill=%d at %d,%d size %dx%d col=%#x\n",d->type,d->shape,d->fill,sx,sy,d->cx,d->cy,d->color1);}}}
    { Frame*f=R->frame; static int seen[64][3]; int ns=0; for(int i=0;i<f->nLOs;i++){LevObj*lo=&f->los[i]; if(lo->type>1)continue; OIDef*d=run_oidef(R,lo->oi); if(!d)continue; int k; for(k=0;k<ns;k++)if(seen[k][0]==lo->layer&&seen[k][1]==d->ink&&seen[k][2]==d->type)break; if(k==ns&&ns<64){seen[ns][0]=lo->layer;seen[ns][1]=d->ink;seen[ns][2]=d->type;ns++;printf("BKDINK layer=%d ink=%#x type=%d ex img=%d\n",lo->layer,d->ink,d->type,d->image);}}}
    run_draw(R); hl_save_ppm("/tmp/fin.ppm");
    return 0;
}
