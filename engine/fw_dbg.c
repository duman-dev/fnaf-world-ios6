// fw_dbg.c - hidden debug menu. Open: 5 quick taps in the top-left corner (anywhere).
// While open the game is paused and all touches go to the menu.
#include "fw_run.h"
#include "fw_internal.h"
#include "fw_ev.h"
#include <string.h>

typedef struct { const char *label; int kind; int arg; } Item;
enum { K_FRAME, K_NOENC, K_FORCE, K_KILL, K_FPS, K_CHARS, K_TOKENS, K_TROPHY, K_JOY, K_RESETTROPHY, K_RESETPARTY, K_WIPESLOT, K_CLOSE };
static const Item items[] = {
    { "Start", K_FRAME, 1 }, { "Slots", K_FRAME, 2 }, { "Party", K_FRAME, 3 }, { "Overworld", K_FRAME, 10 },
    { "Underground 1", K_FRAME, 5 }, { "Underground 2", K_FRAME, 6 }, { "Underground 3", K_FRAME, 7 }, { "Underground 4", K_FRAME, 8 },
    { "Shop", K_FRAME, 12 }, { "Fishing", K_FRAME, 14 }, { "Clock room", K_FRAME, 20 }, { "Foxy fighters", K_FRAME, 23 },
    { "Chica rainbow", K_FRAME, 26 }, { "No encounters", K_NOENC, 0 }, { "Force battle", K_FORCE, 0 }, { "Kill enemies", K_KILL, 0 },
    { "Show FPS", K_FPS, 0 }, { "All characters", K_CHARS, 0 }, { "Unlimited tokens", K_TOKENS, 0 }, { "All trophies", K_TROPHY, 0 }, { "Joystick mode", K_JOY, 0 }, { "Reset trophies", K_RESETTROPHY, 0 }, { "Reset party 1-8", K_RESETPARTY, 0 }, { "Wipe this save", K_WIPESLOT, 0 }, { "Close", K_CLOSE, 0 }, { 0 }
};
#define NITEMS 25
extern void ext_reset_party(Run *r); extern void ext_wipe_slot(Run *r);
extern void ext_reset_trophies(void); extern void ev_ext_flush(Run *r);
extern int g_joyMode;
extern int g_cheatChars, g_cheatTokens, g_cheatTrophies; extern void cheats_save(void);
#define COLS 4
#define BX0 42
#define BW 170
#define BH 40
#define GAP 8
#define BY0 70

static int open_, noEnc, toast, showFps; static uint32_t fpsLast; static int fpsFrames; static float fpsValue; static uint32_t toastUntil; static const char *toastMsg = ""; static uint8_t downState[8];
static uint32_t cornerLast; static int cornerTaps;

int dbg_is_open(void) { return open_; }
void dbg_open(Run *r) {
    open_ = 1; for (int i = 0; i < 8; i++) r->touch[i].down = 0; r->mouseDown = 0; r->keys[1] = 0; r->mouseClicked = 0;
}
static uint32_t clock_ms(Run *r) { return r->host->ticks_ms ? r->host->ticks_ms() : r->timer; }     // real time: the game timer restarts on every frame change
static void say(Run *r, const char *m) { toastMsg = m; toastUntil = clock_ms(r) + 3000; (void)toast; }

static void item_rect(int i, int *x, int *y) { *x = BX0 + (i % COLS) * (BW + GAP); *y = BY0 + (i / COLS) * (BH + GAP); }

static void activate(Run *r, const Item *it) {
    switch (it->kind) {
    case K_FRAME: if (it->arg < r->game->nFramesLoaded) { if (r->host->stop_all_sounds) r->host->stop_all_sounds(); r->quitFlag = 3; r->gotoFrame = it->arg; open_ = 0; } break;
    case K_NOENC: noEnc = !noEnc; say(r, noEnc ? "Random encounters OFF" : "Random encounters ON"); break;
    case K_FORCE: noEnc = 0; v_set_int(&r->gvals[27], 3); say(r, "Walk around: a battle starts soon"); open_ = 0; break;
    case K_KILL: { int n = 0; for (int i = 0; i < r->maxObjs; i++) { Obj *o = r->objs[i]; if (o && o->def && o->def->name && !strcmp(o->def->name, "btl enemy") && !(o->rsFlags & 1) && o->nVals > 1) { v_set_int(&o->vals[1], 0); n++; } }
        say(r, n ? "Enemies defeated" : "No enemies on screen"); if (n) open_ = 0; break; }
    case K_FPS: showFps = !showFps; say(r, showFps ? "FPS counter ON" : "FPS counter OFF"); fpsLast = 0; break;
    case K_CHARS: g_cheatChars = !g_cheatChars; cheats_save(); say(r, g_cheatChars ? "All characters ON (restart the party screen)" : "All characters OFF"); break;
    case K_TOKENS: g_cheatTokens = !g_cheatTokens; cheats_save(); say(r, g_cheatTokens ? "Unlimited tokens ON" : "Unlimited tokens OFF"); break;
    case K_TROPHY: g_cheatTrophies = !g_cheatTrophies; cheats_save(); say(r, g_cheatTrophies ? "All trophies ON (reopen the slot screen)" : "All trophies OFF"); break;
    case K_JOY: { static const char *nm[4] = { "Joystick: Smooth (fixed, left strip)", "Joystick: Classic (game logic, under thumb)", "Joystick: Analog (Foxy style, under thumb)", "Joystick: D-pad (4 arrows, slide to switch)" };
        g_joyMode = (g_joyMode + 1) & 3; cheats_save(); say(r, nm[g_joyMode]); break; }
    case K_RESETTROPHY: ext_reset_trophies(); ev_ext_flush(r); say(r, "Trophies cleared (reopen the slot screen)"); break;
    case K_RESETPARTY: ext_reset_party(r); ev_ext_flush(r); say(r, "Party reset to characters 1-8 (reopen the party screen)"); break;
    case K_WIPESLOT: ext_wipe_slot(r); ev_ext_flush(r); say(r, "Save wiped - go back to the start screen"); break;
    case K_CLOSE: open_ = 0; break;
    }
}

// returns 1 if the event was consumed
int dbg_input(Run *r, int id, int x, int y, int down) {
    if (id < 0 || id >= 8) return 0;
    int edge = down && !downState[id]; downState[id] = (uint8_t)down;
    if (open_) {
        if (edge) for (int i = 0; i < NITEMS; i++) { int bx, by; item_rect(i, &bx, &by); if (x >= bx && x < bx + BW && y >= by && y < by + BH) { activate(r, &items[i]); break; } }
        return 1;
    }
    if (edge && id == 0 && x < 50 && y < 50) {
        uint32_t now = r->timer ? r->timer : 1;
        cornerTaps = (cornerLast && now - cornerLast < 1500) ? cornerTaps + 1 : 1; cornerLast = now;
        if (cornerTaps >= 5) { cornerTaps = 0; dbg_open(r); return 1; }
    }
    return 0;
}

void dbg_tick(Run *r) { if (noEnc && r->frameIndex == 4) v_set_int(&r->gvals[27], 5000); }

void dbg_draw(Run *r) {
    uint32_t now = clock_ms(r);
    if (showFps) {                                                  // average over ~0.5 s of real time
        uint32_t t = r->host->ticks_ms ? r->host->ticks_ms() : now;
        if (!fpsLast) { fpsLast = t; fpsFrames = 0; } else { fpsFrames++; if (t - fpsLast >= 500) { fpsValue = fpsFrames * 1000.0f / (float)(t - fpsLast); fpsLast = t; fpsFrames = 0; } }
        char fb[24]; snprintf(fb, sizeof fb, "FPS %.0f", fpsValue);
        r->host->fill_rect(700, 4, 94, 24, 0x000000, 0.6f);
        r->host->draw_text(fb, 700, 4, 94, 24, run_font(r, 8), fpsValue >= 25 ? 0x80FF80 : (fpsValue >= 15 ? 0xFFE060 : 0xFF6060), 1 | 4, 1.0f);
    }
    if (!open_ && now >= toastUntil) return;
    const FontDef *f = run_font(r, 1);
    if (open_) {
        r->host->fill_rect(0, 0, 800, 480, 0x000000, 0.78f);
        r->host->draw_text("DEBUG MENU", 0, 20, 800, 40, run_font(r, 0), 0xFFFFFF, 1, 1.0f);
        for (int i = 0; i < NITEMS; i++) {
            int bx, by; item_rect(i, &bx, &by);
            int on = (items[i].kind == K_NOENC && noEnc) || (items[i].kind == K_FPS && showFps) || (items[i].kind == K_CHARS && g_cheatChars) || (items[i].kind == K_TOKENS && g_cheatTokens) || (items[i].kind == K_TROPHY && g_cheatTrophies) ;
            r->host->fill_rect(bx - 2, by - 2, BW + 4, BH + 4, 0xFFFFFF, 0.9f);
            r->host->fill_rect(bx, by, BW, BH, on ? 0x1E7A3C : (items[i].kind == K_CLOSE ? 0x7A1E2A : 0x0E3A44), 1.0f);
            { static const char *jl[4] = { "Joy: Smooth", "Joy: Classic", "Joy: Analog", "Joy: D-pad" }; r->host->draw_text(items[i].kind == K_JOY ? jl[g_joyMode & 3] : items[i].label, bx, by, BW, BH, f, 0xFFFFFF, 1 | 4, 1.0f); }
        }
        char buf[96]; snprintf(buf, sizeof buf, "frame %d   gv27=%d", r->frameIndex + 1, v_int(&r->gvals[27]));
        r->host->draw_text(buf, 42, 448, 700, 24, run_font(r, 8), 0xB0D8E0, 0, 1.0f);
    }
    if (now < toastUntil) {
        r->host->fill_rect(200, 400, 400, 40, 0x000000, 0.85f);
        r->host->draw_text(toastMsg, 200, 400, 400, 40, f, 0xFFFFFF, 1 | 4, 1.0f);
    }
}
