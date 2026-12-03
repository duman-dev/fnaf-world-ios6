// fw.h - Clickteam Fusion 2.5 runtime port (data model). Portable C99.
#ifndef FW_H
#define FW_H
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <stdio.h>
#include <math.h>

#define FW_MAX_PATH 256

// ---------------------------------------------------------------- reader
typedef struct { const uint8_t *d; size_t p, n; } Rd;
static inline int rd_u8(Rd *r)   { return r->d[r->p++]; }
static inline int rd_s8(Rd *r)   { return (int8_t)r->d[r->p++]; }
static inline int rd_u16(Rd *r)  { int v = r->d[r->p] | (r->d[r->p+1] << 8); r->p += 2; return v; }
static inline int rd_s16(Rd *r)  { return (int16_t)rd_u16(r); }
static inline uint32_t rd_u32(Rd *r) { uint32_t v = r->d[r->p] | (r->d[r->p+1] << 8) | (r->d[r->p+2] << 16) | ((uint32_t)r->d[r->p+3] << 24); r->p += 4; return v; }
static inline int32_t  rd_s32(Rd *r) { return (int32_t)rd_u32(r); }
static inline int rd_color(Rd *r) { int v = (r->d[r->p] << 16) | (r->d[r->p+1] << 8) | r->d[r->p+2]; r->p += 4; return v; }
static inline void rd_skip(Rd *r, size_t n) { r->p += n; }
char *rd_str(Rd *r);            // UTF-16LE null-terminated -> malloc'd UTF-8

// ---------------------------------------------------------------- parameters / events
typedef struct { int32_t code; int32_t size; const uint8_t *data; } Tok;   // size = payload bytes

struct MultiVar { int global, index, op; int isDouble; double dval; int32_t ival; };
typedef struct {
    int16_t code;
    int32_t v[16];              // parsed integer fields (meaning depends on code; see fw_load.c)
    char *str;                  // PARAM_STRING
    int16_t cmp;                // PARAM_EXPRESSION comparison
    Tok *toks; int ntoks;       // PARAM_EXPRESSION tokens (last one is END)
    int16_t *ois; int nois;     // PARAM_CHILDEVENT
    const uint8_t *raw; int rawlen;
    struct MultiVar *mv; int nmv;                // PARAM_MULTIPLEVAR entries
    int32_t counter;            // PARAM_EVERY running counter (runtime state)
    int32_t state;              // runtime scratch
} Param;

typedef struct {
    int32_t code;
    int16_t oi, oiList;
    int8_t flags, flags2, nparams, defType;
    int16_t identifier;
    Param *params;
    int8_t isCond;
} Event;

#define EVG_ONCE 1
#define EVG_NOTALWAYS 2
#define EVG_REPEAT 4
#define EVG_NOMORE 8
#define EVG_SHUFFLE 16
#define EVG_HASCHILDREN 64
#define EVG_BREAK 128
#define EVG_ORINGROUP 1024
#define EVG_STOPINGROUP 2048
#define EVG_ORLOGICAL 4096
#define EVG_GROUPED 8192
#define EVG_INACTIVE 16384
#define EVG_HASPARENT 0x8000

typedef struct {
    int nCond, nAct;
    uint16_t flags;
    int line;
    int32_t inhibit, inhibitCpt;
    Event *ev;                  // nCond conditions followed by nAct actions
    int childEnd;               // for HASCHILDREN groups: index one past the last child group
    int groupId;                // for CND_GROUP marker groups
    int started;                // CND_START groups run once per frame
} Group;

typedef struct { int16_t oi, type; } Qualifier;

typedef struct {
    int nGroups; Group *groups;
    int nQualifiers; Qualifier *qualifiers;
    int maxObjects, maxOi, nPlayers;
    int options;
} EventProg;

// ---------------------------------------------------------------- object definitions
typedef struct { int8_t minSpeed, maxSpeed; int16_t repeat, repeatFrame, nFrames; int16_t *frames; } AnimDir;
typedef struct { AnimDir *dirs[32]; uint8_t trigo[32], antiTrigo[32]; } Anim;
typedef struct { int n; Anim **anims; uint8_t *exists; } AnimHeader;

typedef struct { int8_t speed, dir; int16_t dx, dy, cosinus, sinus, length, pause; } PathStep;
typedef struct {
    int16_t type, control; int8_t move, opt; int32_t dirStart;
    int16_t speed, acc, dec, bounce, angles, rot, okReverse, security, decel;
    int16_t dx, fx, dy, fy, flags;                 // mouse
    int32_t dir;                                   // generic
    int16_t jumpControl, gravity, jump;            // platform
    int16_t nSteps, minSpeed, maxSpeed; int8_t loop, repos, reverse; PathStep *steps;
    char *module; int32_t mvtId; uint8_t *extData; int extLen;
} MoveDef;

typedef struct { int16_t font, flags; int color; char *text; } DefText;

typedef struct {
    int oeFlags; int16_t quals[8]; int16_t flags2, prefs; int32_t identifier; int backColor;
    int nMoves; MoveDef *moves;
    int nValues; int32_t *values; int valueFlags; int hasValues;
    int nStrings; char **strings;
    AnimHeader *anims;
    int hasCounter; int32_t ctInit, ctMini, ctMaxi;
    // text object
    int hasText; int tcx, tcy; int nTexts; DefText *texts;
    // counter display
    int hasCounters; int ccx, ccy, cPlayer, cDispType, cDispFlags, cFont; int nFrames; int16_t *frames;
    int cBorderSize, cBorderColor, cShape, cFill, cColor1, cColor2, cGradFlags, cLineFlags;
    // extension object
    int hasExt; int32_t extVersion, extId, extPrivate; uint8_t *extData; int extLen;
} ObjCommon;

typedef struct {
    int16_t handle, type, flags; int32_t ink, inkParam;
    char *name;
    // backdrop / quick backdrop
    int16_t obstacle, colMode; int cx, cy; int16_t image;
    int16_t borderSize; int borderColor; int16_t shape, fill; int color1, color2, gradFlags; int16_t lineFlags;
    ObjCommon *oc;              // type >= 2
} OIDef;

typedef struct { int16_t handle, oi; int32_t x, y; int16_t parentType, value, layer; int type; } LevObj;
typedef struct { int options; float xCoef, yCoef; int nBkd, firstLO; char *name; } Layer;

typedef struct {
    int width, height, background, flags;
    char *name;
    int nLayers; Layer *layers;
    int nLOs; LevObj *los;
    EventProg ev;
    int randomSeed; int mvtTimerBase; int joystick, iphoneOptions;
    int vx0, vy0, vx1, vy1;     // virtual rect
} Frame;

typedef struct { int16_t handle, flags; int32_t length, freq; char *name; } SoundDef;
typedef struct { char *name; } ExtDef;
typedef struct { int handle; int height, width, weight; int italic, underline, strike; char *face; } FontDef;

typedef struct {
    char *name;
    int gaFlags, gaNewFlags, gaMode, gaOtherFlags, width, height, scoreInit, livesInit, nFrames, frameRate;
    int nOI; OIDef *ois; int16_t *oiByHandle; int oiMaxHandle;
    int nFrameHandles; int16_t *frameHandleToIndex;
    int nGlobalValues; int32_t *globalValues; uint8_t *globalTypes;
    int nGlobalStrings; char **globalStrings;
    int nExt; ExtDef *ext;
    int nSounds; SoundDef *sounds; int nSoundHandles;
    FontDef *fonts; int nFonts;
    Frame *frames; int nFramesLoaded;
} Game;

Game *fw_load(const uint8_t *data, size_t n);
void fw_dump_summary(Game *g);
#endif
