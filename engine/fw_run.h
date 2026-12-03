// fw_run.h - runtime state for the Fusion port (objects, frame, events, host interface).
#ifndef FW_RUN_H
#define FW_RUN_H
#ifdef FW_DEBUG
#include <stdlib.h>
#define FWENV(n) getenv(n)
#else
#define FWENV(n) ((const char *)0)
#endif
#include "fw.h"

// ---------------------------------------------------------------- host interface (implemented per platform)
typedef struct { int16_t w, h, hx, hy, ax, ay; } ImgInfo;      // original-resolution image info
typedef struct {
    int image;                      // image handle
    float x, y;                     // position of the image's hotspot in screen pixels (game coords - window)
    float scaleX, scaleY, angle;    // angle in degrees (counter-clockwise like Fusion)
    int ink;                        // ink effect (low bits)
    int inkParam;
    float alpha;                    // 0..1 (alpha coefficient)
    uint32_t tint;                  // 0xRRGGBB multiply (0xFFFFFF = none)
} DrawImg;

typedef struct {
    ImgInfo *(*img_info)(int handle);                       // NULL if unknown
    void (*draw_image)(const DrawImg *d);
    void (*fill_rect)(float x, float y, float w, float h, uint32_t rgb, float alpha);
    void (*draw_text)(const char *text, float x, float y, float w, float h, const FontDef *font, uint32_t rgb, int flags, float alpha);
    void (*play_sound)(int handle, int channel, int loops, int volume);   // channel<0 : no channel
    void (*stop_channel)(int channel);
    void (*stop_all_sounds)(void);
    void (*pause_channel)(int channel, int pause);
    void (*set_channel_vol)(int channel, int vol);
    int  (*channel_playing)(int channel);
    int  (*channel_paused)(int channel);
    void (*set_main_vol)(int vol);
    uint32_t (*ticks_ms)(void);
    int  (*read_file)(const char *name, uint8_t **data, size_t *n);
    int  (*write_file)(const char *name, const uint8_t *data, size_t n);
    int  (*read_asset)(const char *name, uint8_t **data, size_t *n);          // read-only bundled data (masks.bin)
    int  (*mask_hit)(int imageA, int ax, int ay, int imageB, int bx, int by);  // optional pixel-precise collision
    int  (*prefetch)(int image);                                            // optional: load an image's texture ahead of use; returns 1 when resident, 0 = try again later
    int  (*mask_point)(int image, int px, int py);                         // image alpha at pixel (original res), -1 unknown
    int  (*text_size)(const char *text, int font, int maxw, int *w, int *h);
    void *user;
} Host;

// ---------------------------------------------------------------- values
typedef struct { int type; int32_t i; double d; char *s; } Value;      // type 0=int, 1=double, 2=string

// ---------------------------------------------------------------- runtime objects
#define MAXOBJ 2000
#define HOF_DESTROYED 1
#define RS_HIDDEN 1
#define RS_INACTIVE 2
#define RS_SLEEPING 4
#define RS_VISIBLE 32

typedef struct ObjInfo ObjInfo;
typedef struct Obj Obj;
typedef struct Mvt Mvt;

struct Obj {
    int number; int16_t creationId; int oi; int type;
    OIDef *def; ObjCommon *oc; ObjInfo *oil;
    int x, y, calcX, calcY;
    int layer, z;
    uint32_t oeFlags; uint16_t flags;
    int hfii; int identifier;
    int imgW, imgH, imgHX, imgHY, imgAX, imgAY;
    int numNext, numPrev;                       // per-OI list links (-1 = none)
    int selNext;                                // selection list link
    int selectedInOr;
    int callRoutine; int destroyed;
    // roc
    int hasRoc; int rcAnim, rcDir, rcSpeed, rcMinSpeed, rcMaxSpeed;
    int rcImage, rcOldImage; float rcAngle, rcOldAngle, rcScaleX, rcScaleY;
    int rcOldX, rcOldY, rcOldX1, rcOldY1, rcOldX2, rcOldY2;
    int rcChanged, rcCheckCollides, rcMovementType, rcPlayer;
    // rom
    Mvt *mvt;
    // roa (animation)
    int hasAni; int raRoutine; int raAnimOn, raAnimDir, raAnimDirForced, raAnimForced, raAnimSpeedForced, raAnimFrameForced;
    int raAnimStopped, raAnimCounter, raAnimFrame, raAnimNumFrames, raAnimRepeat, raAnimRepeatLoop;
    int raAnimMinSpeed, raAnimMaxSpeed, raAnimDeltaSpeed, raAnimDelta, raAnimSpeed, raAnimPrevDir;
    Anim *raAnim; AnimDir *raDir; float raOldAngle;
    // ros (sprite)
    int hasSpr; int rsFlags; int rsEffect, rsEffectParam; float alphaCoef; uint32_t rgbCoef; int flashPeriod, flashCpt;
    // rov (values)
    int nVals; Value *vals; int valFlags; int nStrs; char **strs;
    // text / counter
    char *text; int textMini; int textFont; uint32_t textColor; int boxW, boxH; int textFlags;
    Value counter; int cMini, cMaxi; int cFrame;
    int ctrColor1, ctrColor2;
    // extension objects
    int extKind; void *ext;
    int counterDirty;
    int extra; int evAnimEnd, evAnimEndAnim;
};

struct ObjInfo {
    int oi; int type; int index;
    OIDef *def; ObjCommon *oc;
    int head;                                   // first object (index), -1 none (newest first)
    int nObjects;
    int hfii;
    int16_t quals[8];
    // selection
    int selEpoch; int nSel; int *sel; int selCap;       // when selEpoch==curEpoch the selection list is valid
    int eventCount, eventCountOR;
    char *name;
    int limitFlags;
    int *qualIdx; int nQual;                    // qualifier ids this OI belongs to
};

typedef struct { int n; int *oils; } QualList;      // oil indexes belonging to a qualifier

typedef struct { int dwOptions; float xCoef, yCoef; int zMax; int x, y, dx, dy; } RLayer;

typedef struct {
    char *name; int active; int index; int stop; int count;    // fast loops
} FastLoop;

typedef struct Run Run;
struct Run {
    Game *game; Host *host;
    Frame *frame; int frameIndex;
    int winW, winH;                              // application window size (800x480)
    int levelW, levelH, winX, winY; int dispPending, dispX, dispY, prevFrame; int mouseDouble; uint32_t lastDownTime; int fromShop, nudgePending; uint32_t frameBegan; int heldQuit, heldGoto; int *clickHits; int nClickHits, capClickHits; const uint16_t *hotList; int hotN, hotPos;
    Obj **objs; int nObjs; int maxObjs;
    ObjInfo *oil; int nOil;                      // frame object infos (type >= 2)
    int *oiToOil;                                // OI handle -> oil index (-1)
    QualList *quals; int nQuals;
    RLayer *layers; int nLayers;
    // global state
    Value *gvals; int nGvals; char **gstrs; int nGstrs;
    // timing
    uint32_t timerBase, timer, timerOld; int loopCount; int timerDelta; double mvtTimerCoef; int fps;
    int eventCount;                              // rh2EventCount
    int quitFlag; int quitParam; int gotoFrame;
    int gameFlags; int firstLoop;
    uint16_t creationCount;
    int lastCreatedFixed;
    // input
    uint8_t keys[256]; uint8_t keysPressedThisLoop[256];
    int mouseX, mouseY, mouseDown, mouseClicked; int anyKeyThisLoop;
    int rh2CurrentClick;
    // events
    int curEpoch;
    int conditionsFalse;
    EventProg *ev;
    int *groupInactive;
    int pushedCount; struct { int code; int param; } pushed[64];
    int userEvents[64]; int nUserEvents;
    FastLoop loops[32]; int nLoops;
    struct { char *name; uint32_t time; int loops; int index; uint32_t period; int type; uint32_t pos; } timers[32]; int nTimers;
    int destroyList[MAXOBJ]; int nDestroy;
    uint32_t rand; int randomSeed;
    int curPos; int curDir;
    int frameLoopStarted;
    int muted;
    char *curLoopName; int curLoopIndex;
    int tempSel[2];
    int randSeedSet;
    int evCurParam0, evCurParam1; char *evCurParamStr;
    Obj *graveyard[256]; int nGrave;
    int evGroupIndex;
    int mtVblCount, mtVblStep, mtMoveStep;
    int rh3Graine;
    int actionOn, actionCount, actionLoopCount, actionLoop;
    Group *curGroup; int curGroupIdx; int doStop; int orCount;
    char *curParamStr;
    int loopQuit; int inQuitEvents; int callEndForEach; Param *childParam;
    uint32_t lastTick;
    int touchN; struct { int id, down, x, y, sx, sy; } touch[8]; int lastTouchEvt; int newTouchLoop, endTouchLoop; int lastNewTouch, lastEndTouch;
};

// ---------------------------------------------------------------- api
Run *run_create(Game *g, Host *h);
int  run_start_frame(Run *r, int frameIndex);      // 0-based
int  run_step(Run *r, uint32_t dtMs);             // one game loop; returns quit code (0 = continue)
void run_draw(Run *r);
void run_key(Run *r, int vk, int down);
void run_mouse(Run *r, int x, int y, int down);
void run_touch(Run *r, int id, int x, int y, int down);
int run_begin(Run *r, int frameIndex);
void run_restart_game(Run *r);

Obj *run_create_object(Run *r, int loHandle, int oi, int x, int y, int dir, int flags, int layer);
void run_destroy_object(Run *r, Obj *o);

#endif
