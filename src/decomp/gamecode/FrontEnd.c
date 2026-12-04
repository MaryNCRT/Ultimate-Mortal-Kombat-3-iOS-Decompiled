/*
 * FrontEnd.c — src/gamecode/FrontEnd.cpp (menus and screens)
 *
 * 125 functions in the original. These three are the coordinate scalers every
 * other one goes through, which makes them worth having first: they are the
 * front end's whole relationship with the screen it is drawn on.
 *
 * Hand-written from the disassembly of the armv7 slice and verified against the
 * oracle by tests/test_frontend_diff.c.
 */

#include <stdint.h>
#include <math.h>     /* port: the ONLINE screen (sinf, atan2f...) */
#include "lime_glapi.h"   /* the GL calls' calling convention */
#include <string.h>
#include "../../runtime/fatal_trainer.h"  /* port: the FATALITY TRAINER */
#include "logic/port_tag.h"         /* port: TAG TEAM */
#include "logic/port_simul.h"       /* port: SIMUL */
#include <stdlib.h>
#include <time.h>
#include "mp_net.h"     /* port: ONLINE */
#include "mp_eos.h"     /* port: ONLINE, LOBBIES */
#include "online_rules.h"
#include "../../runtime/mods.h"        /* port: EXTRAS > MODS, TEXTURE PACKS */
#include "../../runtime/rollback.h"    /* port: EXTRAS > REPLAYS */
#include "lobby_queue.h"   /* port: a lobby's line */
#include "profiles.h"

/* port: KING OF THE HILL and the PROFILE's record, below */
static void PortRecordFight(const char *res);
static void PortKothCalled(const struct mplobby_member *m, int n, const char *mine, const char *ga,
                           const char *gb);
static void PortKothTick(void);
static void PortOnlineRecord(float cx, float cw, float y0, float a);
static void PortOnlineKoth(float cx, float cw, float a);
static void PortKothRespectWin(float vw, float a);
static void PortKothScoresWin(const struct mplobby_member *m, int n, const lq_line *l, float vw, float a);
int  rb_local_p1(void);                 /* rollback.c */

/* port: TAG TEAM / SIMUL online, below (beside the palettes) */
int  PortOnlineMode(void);
void PortOnlineTeams(int fight);
extern long PortNetPartner[2];
void sendPartnerPacket(long who);

/* Both live in the slice's data and both hold 1.0f as shipped. */
extern float FE_WidthScale;             /* 0x000ff9b8 */
extern float FE_HeightScale;            /* 0x000ff9bc */

/* Ten words as far as resetKodeSelector reaches; it writes six of them. */
extern int  KodeSelector[10];           /* 0x000ff8f8 */
extern char Stats[0x98];                /* 0x00183c84 */

/* Reached through a pointer slot at 0x000f3608 holding its address. */
extern int CurrentTask;                 /* 0x00150590 */

/* Menu tables, each terminated by -1. Only their addresses matter here. */
extern int Menu_Task_Rematch[], Menu_Task_Lobby[], Menu_Task_Wifi_Bluetooth[];
extern int Menu_Task_Credits[], Menu_Task_About_Terms_of_Service[];
extern int Menu_Task_About_Privacy_Policy[], Menu_Task_About_Eula[];
extern int Menu_Task_Manage_Profile[], Menu_Task_Get_More_Games[];

extern int   lastTimerTimestamp;        /* 0x000ff8d8 */
extern float vsScreenTimer;             /* 0x000ff8dc */

long BasicMenuWithWidth(const long *items, int width);
void PopFETaskDeferred(void);

int  getMenuItemNum(const int *menu);
int  BasicMenu(int *menu);
void resetCountersBeforeMP(void);

void PushFETaskDeferred(int task);

void switchToTask(int task);
void switchToFETask(int task);
void resetKodeSelector(void);
void Reset_Stats(void);

float FE_X(float v);
float FE_W(float v);
float FE_H(float v);


/* ------------------------------------------------- the front end's scalers
 *
 * armv7 0x00002e84, 0x00002ecc and 0x00002ee8, 28 bytes each. Identical shape:
 *
 *      ldr   r3, [pc, #0x14]
 *      vmov  s12, r0            ; the argument -- soft-float, so it arrives
 *      add   r3, pc             ;   in a core register and is moved across
 *      vldr  s14, [r3]
 *      vmul.f32 s14, s12, s14
 *      vmov  r0, s14            ; and leaves the same way
 *      bx    lr
 *
 * **`FE_X` and `FE_W` resolve to the SAME global**, 0x000ff9b8, which the
 * symbol table calls `_FE_WidthScale`. `FE_H` uses `_FE_HeightScale` at
 * 0x000ff9bc. So horizontal positions and widths share one multiplier and
 * heights have their own — two numbers, not three.
 *
 * ## Why this is the widescreen hook
 *
 * Both scales hold **1.0f** in the shipped binary, so the front end draws at
 * its authored size and these functions are pass-throughs on the device. They
 * exist for the case where it does not.
 *
 * That makes them the place a widescreen port changes the menus, and it makes
 * the split matter: X and W move together because stretching horizontally has
 * to move a thing and its width by the same factor or the layout tears. A port
 * that gave positions and widths separate scales would look right on one
 * element and wrong on the next.
 *
 * `_CreatePerspectiveMatrix` is the corresponding hook for the game itself.
 * This is the other half of it.
 */
/* Port, not in the binary: on a surface wider than 3:2 (launcher aspect=
 * 16:9 or 21:9, PortWideMenus) SetupFEScale scales the menus by their
 * height -- nothing is zoomed -- and leaves PortFEExtraX, the width left
 * over, here. Every screen keeps its layout centred in it (the select
 * screen's grid must stay whole) but for its edges: from x 390 a position
 * goes to the right edge and up to x 90 to the left edge, so the BACK / QUIT
 * / NEXT buttons and their labels sit in the corners (not on the two select
 * screens, tasks 27 and 42, whose grid starts at x 60). The main menu's
 * buttons (front-
 * end task 0: the slabs at x 0 and their texts up to x 218 -- everything
 * left of the logo, which starts at 220): they stay on the left edge, the
 * logo stays centred. 0 on 3:2 and 4:3. */
int   PortWideMenus;
/* Port, not in the binary: 1 with the launcher's interface size IPAD
 * (ui_size=ipad), which then takes the iPad build's layout (UMK3 for iPad
 * 1.2.56): the functions whose code differs between the two binaries use
 * the iPad's constants and paths. PortIPadTall is that on a 4:3 screen, the
 * iPad's own shape; the iPad changes that need its extra height or its
 * narrower view take it, so nothing leaves a 3:2 or wider screen. */
int   PortIPad;
int   PortIPadTall;
/* The iPad build's screen is 1024 points wide (landscape), and a few of its
 * screens use that width or add raw points to a position. On the port's 4:3
 * surface those become the same fraction of limeScreenWidth. */
#define IPAD_SCREEN_W  1024.0f
#define IPAD_PT(v)     ((v) * (float)limeScreenWidth / IPAD_SCREEN_W)
float PortFEExtraX;
/* Port, not in the binary: set around the select screens' BACK button and
 * label, so they go to the right edge like on every other screen while the
 * grid stays centred. */
static int PortFERightEdge;
/* Port, not in the binary: each touch test also names its button for the
 * pad (runtime/pad_nav.c); 1 marks a screen's BACK. */
void PortNavTarget(float x, float y, float w, float h, int kind);
/* Set while a page tests the main menu's entries still showing beside it:
 * those are its tabs, and the pad keeps to the page's own buttons; its own
 * entry (PortNavTabSelf, counted in PortNavTabN) closes it, so it is the
 * page's BACK for the pad's east button. */
static int PortNavTab, PortNavTabN, PortNavTabSelf;
/* Set around a touch area that is its screen's BACK (the continue
 * screen's GAME OVER): the pad's east taps it. Port. */
static int PortNavAreaKind;
/* Port: a button the pad's highlight does not stop on (the select screen's
 * PLAY / OK, which START presses). */
static int PortNavSkip;
int  PortStartPress(void);              /* game_main.c, port */
int  PortStartGlyph(char *out, int n);
static float nav_glyph(const char *file, float x, float y, float h);
void PortNavDual(void);
int  pad_nav_back(float *x, float *y, float *w, float *h);
int  pad_nav_ok(float *x, float *y, float *w, float *h);
/* Port, not in the binary (runtime/game_main.c sets them): the player whose
 * pad made the tap in flight (0 a finger), the pad's resting finger is
 * this frame's touch, and a right-stick turn of each side's palette. */
int PortNavPick;
/* Set around a button drawn with BACK's picture that is not BACK (the moves
 * list's NEXT): it is the pad's ACCEPT; 2, a plain button (the moves list's
 * page back, so the pad's east still closes the list). Port. */
int PortNavAsOk;
extern int PortHideControls;            /* GameCode.c: hide_controls=1 */
int  PortMovesTurn(void);                /* game_main.c, port */
int  PortPagesExit(void);
void PortPagesLine(char *line, int n, int sel);
void PortBackLine(char *line, int n);
int PortPagesExit(void);
void PortNavDrawLine(const char *s, int right);
void set_menu_open_controls(void);      /* runtime/settings_menu.c */
void set_menu_open_video(void);         /* runtime/settings_menu.c */
void set_menu_open_audio(void);
int PortNavHover;
int PortPadPalette[2];
/* the same for the moves list's NEXT, drawn from GameCode.c */
void PortFERightEdgeSet(int on) { PortFERightEdge = on; }
/* the centring offset for the sites that scale a position by
 * FE_WidthScale themselves instead of calling FE_X */
#define FE_XC (PortFEExtraX * 0.5f)
extern int FE_CurrentTask;

int Port16x9Centred(void);

float FE_X(float v)
{
    if (PortFEExtraX > 0.0f) {
        float off = PortFEExtraX * 0.5f;

        if (PortFERightEdge) {
            /* 2: the left edge (the moves list's BACK) */
            off = PortFERightEdge == 2 ? 0.0f : PortFEExtraX;
        } else if (FE_CurrentTask == 0) {
            if (v < 220.0f)
                off = 0.0f;
        } else if (Port16x9Centred()) {
            /* the continue screens on 16:9: centred with their sheets,
             * BACK still at the edge */
            if (v >= 390.0f)
                off = PortFEExtraX;
        } else if (FE_CurrentTask != 27 && FE_CurrentTask != 42) {
            /* the edge buttons (BACK, QUIT, NEXT: x 38-82 and 398-442 in
             * DrawButtonNew) and their labels go to the edges; the select
             * screens keep their grid whole */
            if (v <= 90.0f)
                off = 0.0f;
            else if (v >= 390.0f)
                off = PortFEExtraX;
        }
        return v * FE_WidthScale + off;
    }
    return v * FE_WidthScale;
}

/* Port, not in the binary: on 16:9 and 21:9 the bottom rows of the Help and
 * About and the Extras pages come up this much, clear of the pad's hints at
 * the bottom edge. */
static float PortWideLift(void)
{
    return PortFEExtraX > 0.0f ? 16.0f : 0.0f;
}

/* Port, not in the binary: a page's marble panel reaches the screen's right
 * edge on 21:9, where 256 units of it stopped short. */
static float PortPanelW(float x)
{
    extern int limeScreenWidth;
    float w = FE_W(256.0f), e = (float)limeScreenWidth - x;

    return e > w ? e : w;
}

float FE_W(float v)
{
    return v * FE_WidthScale;
}

float FE_H(float v)
{
    return v * FE_HeightScale;
}


/* ------------------------------------------------------- resetKodeSelector
 *
 * armv7 0x00002f04, 24 bytes.
 *
 *      str r2, [r3]      ; +0x00
 *      str r2, [r3, #4]  ; +0x04
 *      str r2, [r3, #8]  ; +0x08
 *      str r2, [r3, #0x1c]
 *      str r2, [r3, #0x20]
 *      str r2, [r3, #0x24]
 *
 * **Six words with a hole in the middle.** 0x0c through 0x18 are deliberately
 * left alone, so this is not "clear the struct" -- it is two groups of three,
 * and whatever sits between them survives a reset.
 *
 * A memset over 0x28 bytes would look tidier, pass any test that only asked
 * about the six, and quietly wipe the four in the gap.
 */
void resetKodeSelector(void)
{
    KodeSelector[0] = 0;                /* 0x00 */
    KodeSelector[1] = 0;                /* 0x04 */
    KodeSelector[2] = 0;                /* 0x08 */
    /* 0x0c .. 0x18 untouched */
    KodeSelector[7] = 0;                /* 0x1c */
    KodeSelector[8] = 0;                /* 0x20 */
    KodeSelector[9] = 0;                /* 0x24 */
}


/* ------------------------------------------------------------- Reset_Stats
 *
 * armv7 0x00013120, 24 bytes.
 *
 *      ldr r0, [pc, #0xc] ; movs r1, #0 ; movs r2, #0x98 ; add r0, pc
 *      blx _memset
 *
 * 0x98 bytes at `_Stats`, and here a memset IS what the original does -- which
 * is worth saying next to resetKodeSelector above, where it is not.
 */
void Reset_Stats(void)
{
    memset(Stats, 0, 0x98);
}


/* ------------------------------------------------------------ switchToTask
 *
 * armv7 0x0000312c, 24 bytes.
 *
 *      cmp r0, #4 ; bne out
 *      ldr r3, [pc, #0xc] ; add r3, pc     ; -> a pointer SLOT at 0x000f3608
 *      ldr r2, [r3]                        ; -> &CurrentTask, 0x00150590
 *      ldr r3, [r2] ; cmp r3, #4
 *      it ne ; strne r0, [r2]
 *
 * **It only ever does anything for task 4.** Anything else returns without
 * touching the variable, so this is not a general setter despite the name --
 * it is one specific transition with a guard on it.
 *
 * And the second guard makes the store conditional on the value not already
 * being 4, which is redundant for the value written and is still what the
 * original does. Written as-is: a port that drops it turns a no-op into a
 * write, and anything watching that variable for changes would see one.
 *
 * Another `it ne`, so another check that the IT-block flag fix holds.
 */
void switchToTask(int task)
{
    if (task != 4)
        return;
    if (CurrentTask != 4)
        CurrentTask = task;
}


/* ---------------------------------------------------------- switchToFETask
 *
 * armv7 0x000038bc, 12 bytes.
 *
 * A tail call to `PushFETaskDeferred` and nothing else. The argument goes
 * straight through in r0. Worth keeping as its own function rather than
 * inlining it away: the name is what the rest of the front end calls, and a
 * deferred push is a different thing from an immediate one.
 */
void switchToFETask(int task)
{
    PushFETaskDeferred(task);
}


/* ---------------------------------------------------------- getMenuItemNum
 *
 * armv7 0x00002fe4, 32 bytes.  `__Z14getMenuItemNumPi`
 *
 *      ldr   r3, [r0] ; cmp r3, #-1 ; beq empty
 *      movs  r0, #0
 *  L:  adds  r0, #1
 *      ldr.w r3, [r2, r0, lsl #2]
 *      cmp   r3, #-1 ; bne L
 *
 * How many entries a menu table has, counted to a **-1 terminator**. The empty
 * case is handled before the loop rather than by it, which is why an empty
 * table returns 0 and not 1: the loop increments before it reads, so entering
 * it at all already claims one entry exists.
 *
 * The terminator is -1 and not 0. A menu item numbered 0 is perfectly legal.
 */
int getMenuItemNum(const int *menu)
{
    int n;

    if (menu[0] == -1)
        return 0;

    n = 0;
    do {
        n++;
    } while (menu[n] != -1);

    return n;
}


/* ---------------------------------------------------- resetCountersBeforeMP
 *
 * armv7 0x000030a0, 32 bytes.
 *
 * Two stores to two adjacent globals, and the second is a FLOAT: the literal
 * 0x44160000 is 600.0f. Written as a float rather than as the word, because
 * `vsScreenTimer = 0x44160000` and `vsScreenTimer = 600.0f` are the same bytes
 * and only one of them says what the code means.
 */
void resetCountersBeforeMP(void)
{
    lastTimerTimestamp = 0;
    vsScreenTimer = 600.0f;
}


/* ---------------------------------------------------------------- BasicMenu
 *
 * armv7 0x0000ebb8, 16 bytes.  `__Z9BasicMenuPi`
 *
 * `BasicMenuWithWidth(menu, 0x120)` and nothing else. 0x120 is 288, and every
 * front-end menu that does not ask for its own width gets that one.
 */
int BasicMenu(int *menu)
{
    return (int)BasicMenuWithWidth((const long *)menu, 0x120);
}


/* ------------------------------------------------------- the menu tasks
 *
 * armv7 0x0000ebc8 onward, 28 bytes each, nine of them. Every one is the same
 * four lines with a different table:
 *
 *      ldr  r0, [pc, #0x10] ; add r0, pc     ; -> Menu_Task_<name>
 *      bl   __Z9BasicMenuPi
 *      cmp  r0, #1 ; bne out
 *      bl   _PopFETaskDeferred
 *
 * **Only a return of exactly 1 pops the task.** Not non-zero -- one. Whatever
 * else BasicMenu can return leaves the menu on the stack, and writing this as
 * `if (BasicMenu(...))` would close every menu on any other outcome.
 *
 * The pop is DEFERRED, matching `switchToFETask` above: the front end never
 * changes its own task stack in the middle of handling one.
 *
 * These are written out one by one rather than generated. They are separate
 * symbols in the binary with separate addresses, and collapsing them into a
 * loop over `Menu_Task_*` would be this project inventing a structure the
 * original does not have.
 *
 * A macro was tried first and both tools rejected it, which was the right
 * answer for a reason worth recording: `symcheck` saw the macro parameter as
 * a call to a function named `name` and reported it NOT IN BINARY, and
 * `tools/progress.py` could not see the nine definitions at all and counted
 * them as undone. A generated body is invisible to anything that reads the
 * source as text, and both of this project's gates do exactly that.
 */
void FE_Task_Rematch(void)
{
    if (BasicMenu(Menu_Task_Rematch) == 1)
        PopFETaskDeferred();
}

void FE_Task_Lobby(void)
{
    if (BasicMenu(Menu_Task_Lobby) == 1)
        PopFETaskDeferred();
}

void FE_Task_Wifi_Bluetooth(void)
{
    if (BasicMenu(Menu_Task_Wifi_Bluetooth) == 1)
        PopFETaskDeferred();
}

void FE_Task_Credits(void)
{
    if (BasicMenu(Menu_Task_Credits) == 1)
        PopFETaskDeferred();
}

void FE_Task_About_Terms_of_Service(void)
{
    if (BasicMenu(Menu_Task_About_Terms_of_Service) == 1)
        PopFETaskDeferred();
}

void FE_Task_About_Privacy_Policy(void)
{
    if (BasicMenu(Menu_Task_About_Privacy_Policy) == 1)
        PopFETaskDeferred();
}

void FE_Task_About_Eula(void)
{
    if (BasicMenu(Menu_Task_About_Eula) == 1)
        PopFETaskDeferred();
}

void FE_Task_Manage_Profile(void)
{
    if (BasicMenu(Menu_Task_Manage_Profile) == 1)
        PopFETaskDeferred();
}

void FE_Task_Get_More_Games(void)
{
    if (BasicMenu(Menu_Task_Get_More_Games) == 1)
        PopFETaskDeferred();
}


extern int   VSAssetsLoaded;            /* 0x000ff9a8 */
extern int   PendingPop;                /* 0x001008b4, -1 when idle */
extern float FE_FadeAdd;                /* 0x0010089c */
extern char  Stats[];                   /* 0x00183c84 */
int limeWriteFile(const char *name, const void *data, long size, long flags);


/* ---------------------------------------------------------- FE_Task_Kode_List
 *
 * armv7 0x000031a0, 4 bytes: `bx lr`.
 *
 * Empty. One of the front-end task slots that exists so the task table has an
 * entry at that index; the screen it would have driven is not in this build.
 * docs/HIDDEN-CONTENT.md collects the rest of these.
 */
void FE_Task_Kode_List(void)
{
}


/* -------------------------------------------------- FE_Task_VS_Screen_Destroy
 *
 * armv7 0x00003300, 16 bytes.  **Complete.**
 *
 * Clears the flag and nothing else -- the textures the VS screen loaded are not
 * freed here. Whatever loads them next tests this flag and reloads.
 */
void FE_Task_VS_Screen_Destroy(void)
{
    VSAssetsLoaded = 0;
}


/* ---------------------------------------------------------------- Write_Stats
 *
 * armv7 0x0001270c, 32 bytes.  **Complete.**
 *
 *      ldr  r1, =_Stats
 *      ldr  r0, ="statsdata"
 *      movs r2, #0x98              <- 152 bytes, the whole block
 *      movs r3, #0
 *      bl   _limeWriteFile
 *
 * The size is a literal, not a sizeof: 152 bytes of `_Stats` go to disk under
 * the name "statsdata" whatever the struct grows to. A port that writes
 * sizeof(Stats) instead would produce a file the original cannot read back the
 * moment the two disagree.
 */
void Write_Stats(void)
{
    limeWriteFile("statsdata", Stats, 0x98, 0);
}


/* ---------------------------------------------------------- PopFETaskDeferred
 *
 * armv7 0x00002f94, 28 bytes.  **Complete.**
 *
 *      ldr  r2, =_PendingPop
 *      ldr  r3, [r2]
 *      cmp  r3, #-1
 *      bne  out                    <- already pending: do nothing
 *      ldr  r3, =_FE_FadeAdd
 *      ldr  r1, =0xbd088889        <- -0.033333335f
 *      str  r1, [r3]
 *      movs r3, #1
 *      str  r3, [r2]
 *
 * -1 means idle, so a second call while a pop is already queued is ignored
 * rather than queued twice. The fade rate it installs is -0.0333333507, which
 * is -1/30 to within a float: one thirtieth per frame, so the screen is gone
 * in thirty frames -- half a second at the 60 Hz this game does not run at, one
 * second at the 30 it does.
 */
void PopFETaskDeferred(void)
{
    if (PendingPop != -1)
        return;

    FE_FadeAdd = -0.033333335f;      /* the literal 0xbd088889 */
    PendingPop = 1;
}


extern float FE_HeightScale;            /* 0x000ff9bc */
extern float FE_YOffset;                /* 0x000ff9b4 */
extern int   limeScreenWidth;           /* pointer slot at 0x00171aec */


/* ---------------------------------------------------------------------- FE_Y
 *
 * armv7 0x00002ea0, 36 bytes.  **Complete.**
 *
 * The front end's vertical layout transform: `y * FE_HeightScale + FE_YOffset`.
 * Every menu coordinate goes through it, which is how one layout serves several
 * screen heights.
 */
float FE_Y(float y)
{
    return y * FE_HeightScale + FE_YOffset;
}


/* ------------------------------------------------------------------ getScale
 *
 * armv7 0x00002fbc, 32 bytes.  **Complete.**
 *
 *      ldr r3, =_limeScreenWidth   <- through a pointer SLOT, then dereferenced
 *      vcvt.f32.s32
 *      vdiv.f32 by 480.0
 *
 * **480 is the original iPhone's width**, so this returns the screen's width as
 * a multiple of the resolution the front end was laid out for: 1.0 on a 3GS,
 * 2.0 on a Retina 4. Nothing here is aspect-aware -- it is width only -- which
 * is worth knowing before anyone widens the front end for the PC port.
 */
float getScale(void)
{
    return (float)(limeScreenWidth) / 480.0f;
}


extern int  PendingPopAll;              /* 0x001008b8 */
extern int  FE_CurrentTask;             /* 0x001008bc */
extern int  Menu_Task_Training[];       /* 0x00100ec0 */
int  BasicMenu(int *menu);
void FE_Task_VS_Screen_Destroy(void);


/* ------------------------------------------------------ PopAllFETasksDeferred
 *
 * armv7 0x00002f1c, 24 bytes.  **Complete.**
 *
 * **No guard, unlike its three siblings.** PopFETaskDeferred, ...Deferred2 and
 * ...DeferredSelected all test `PendingPop == -1` first and do nothing if a pop
 * is already queued; this one overwrites whatever was pending. That asymmetry
 * is the behaviour: "pop everything" outranks "pop one".
 */
void PopAllFETasksDeferred(long count)
{
    FE_FadeAdd    = -0.033333335f;      /* the literal 0xbd088889 */
    PendingPop    = 1;
    PendingPopAll = (int)count;
}


/* --------------------------------------------------------- PopFETaskDeferred2
 *
 * armv7 0x00002f44, 28 bytes.  **Complete.**
 *
 * PopFETaskDeferred with 2 instead of 1. Whatever consumes PendingPop reads the
 * value as a count or a mode, not a flag.
 */
void PopFETaskDeferred2(void)
{
    if (PendingPop != -1)
        return;

    FE_FadeAdd = -0.033333335f;
    PendingPop = 2;
}


/* -------------------------------------------------- PopFETaskDeferredSelected
 *
 * armv7 0x00002f6c, 28 bytes.  **Complete.**
 *
 * The general form: the caller chooses the value. Note the store order --
 * `str r0, [r2]` comes BEFORE the fade is set here, where the other two set the
 * fade first. Nothing observes the difference on one thread, and it is
 * transcribed as written rather than normalised.
 */
void PopFETaskDeferredSelected(long which)
{
    if (PendingPop != -1)
        return;

    PendingPop = (int)which;
    FE_FadeAdd = -0.033333335f;
}


/* --------------------------------------------------------- FE_Special_Destroys
 *
 * armv7 0x00003310, 40 bytes.  **Complete.**
 *
 *      r2 = (FE_CurrentTask == 0x2b)
 *      r3 = (FE_CurrentTask == 0x22) ? (r2 | 1) : r2
 *      if (r3) FE_Task_VS_Screen_Destroy()
 *
 * Two task ids share one teardown. The compiler built the disjunction with an
 * `ite` pair rather than a branch, which is why it reads as arithmetic; it is
 * an `||`.
 */
void FE_Special_Destroys(void)
{
    if (FE_CurrentTask == 0x2b || FE_CurrentTask == 0x22)
        FE_Task_VS_Screen_Destroy();
}


/* ------------------------------------------------------------ FE_Task_Training
 *
 * armv7 0x0000ed1c, 40 bytes.  **Complete.**
 *
 * One menu, two outcomes. The pushed task id is `r0 + 0x1a` computed on the
 * path where r0 is known to be 1, so it is 27 -- written as the sum rather than
 * as 27 because the addition is what the code does and the 1 is a menu result,
 * not a constant.
 */
void FE_Task_Training(void)
{
    int r = BasicMenu(Menu_Task_Training);

    if (r == 1)
        PushFETaskDeferred(r + 0x1a);
    else if (r == 2)
        PopFETaskDeferred();
}


extern int mpLevelList[];               /* 0x000ddffc, file-local in the original */
long limeRand(void);


/* ------------------------------------------------------------ getRandomLevel
 *
 * armv7 0x000055fc, 40 bytes.  **Complete.**
 *
 *      bl   _limeRand
 *      and  r0, r0, #0x3f          <- 0..63
 *      ... magic-number divide by 14 ...
 *      ldr  r0, [_mpLevelList, r0, lsl #2]
 *
 * The `% 14` is a multiply by 0x92492493 and a shift, which is the compiler's
 * reciprocal for 14 rather than anything meaningful -- the modulus is what
 * matters and it says the multiplayer level list has fourteen entries.
 *
 * **The mask makes the distribution uneven and that is in the original.**
 * `rand() & 0x3f` gives 0..63, and 64 is not a multiple of 14, so levels 0..7
 * come up five times in sixty-four and levels 8..13 only four. A port that
 * "fixes" this to a uniform pick changes which stages players see.
 */
int getRandomLevel(void)
{
    return mpLevelList[(limeRand() & 0x3f) % 14];
}


/* `_FrameRemapTable` 0x002003d4, eight bytes an entry. HaveFrameInList's
 * `ldr ip, [r3]` reads the non-lazy pointer slot at 0x000f3474, whose
 * contents are the symbol's own address: the table, not a pointer to it. */
extern long   FrameRemapTable[];          /* 0x002003d4 */
typedef struct PLAYERDEF {
    long        id;             /* 0x00  0..25; the same as the index */
    float       scale;          /* 0x04  multiplied by PlayerSize */
    float       posOffsetX;     /* 0x08  added or subtracted by facing */
    float       height;         /* 0x0c  added to Z in ArcadePosTo3dPos */
    float       renderOffsetX;  /* 0x10  glTranslatef x, times +/-2.15 */
    float       renderOffsetZ;  /* 0x14  glTranslatef z, times 0.65 */
    const char *P32 lighting;       /* 0x18  "KANO" */
    const char *P32 frameList;      /* 0x1c  "kanoframes.txt" */
    const char *P32 bones;          /* 0x20  "KANO_STANDARD.bones" */
    const char *P32 skin;           /* 0x24  "KANO_STANDARD.skin" */
    const char *P32 skinAnim;       /* 0x28  "KANO_STANDARD.skinanim" */
    const char *P32 texBase;        /* 0x2c  "KANO" */
    const char *P32 scene;          /* 0x30  "KANO_STANDARD.scene" */
} PLAYERDEF;

/* 52 bytes an entry IN THE IMAGE, where a pointer is four bytes. Kept because
 * the compiler spells the multiply out as `(n*16 - n*4 + n) << 2` and that is
 * how the stride was read off in the first place. The host struct is wider and
 * nothing should use this number to index it. */
extern const PLAYERDEF PlayerDefs[];   /* 0x00170950, 26 entries */
extern float *PlayerZPosPtr;            /* pointer slot -> 0x00150e88 */

typedef struct limeVECTOR3 { float x, y, z; } limeVECTOR3;


/* ------------------------------------------------------------ HaveFrameInList
 *
 * armv7 0x00003294, 60 bytes.  **Complete.**
 *
 * Walks `list` until -1, and for each entry looks up the SECOND word of that
 * entry's row in `_FrameRemapTable` -- the same table ClearAnimRemapTables
 * fills with (0, -1) pairs -- comparing it against `frame`.
 *
 * So the list holds remap-table INDICES, not frame numbers, and the frame
 * number is what the table's second word holds. Comparing the list entries
 * directly against `frame` would compile and would always be wrong.
 *
 * One load reaches the table: `ldr.w ip, [r3]` reads the slot, and what it
 * holds is _FrameRemapTable itself -- 0xe260 bytes of storage, not a pointer
 * to it. A second dereference read the table's first word as an address.
 */
int HaveFrameInList(const long *list, long frame)
{
    long i;

    for (i = 0; list[i] != -1; i++)
        if (FrameRemapTable[list[i] * 2 + 1] == frame)
            return 1;
    return 0;
}


/* ------------------------------------------------------- GetCharacterOffsetPos
 *
 * armv7 0x000032d0, 44 bytes.  **Complete.**
 *
 *      idx*4, idx*16, minus -> idx*12, plus idx -> idx*13, <<2 -> idx*52
 *      out->x = def[+0x08]
 *      out->y = *_PlayerZPos          <- a GLOBAL, not a field
 *      out->z = def[+0x0c]
 *
 * Two of the three components come from the character's own definition and the
 * middle one from a global that every character shares. The stride is 52 bytes,
 * built by the compiler out of shifts rather than a multiply.
 *
 * The naming is the original's and it is confusing on purpose-free grounds:
 * the global is called `_PlayerZPos` and it lands in the vector's **y**. Left
 * as the code has it rather than renamed to match, because the symbol name is
 * evidence and the assignment is evidence, and they disagree.
 */
void GetCharacterOffsetPos(int index, limeVECTOR3 *out)
{
    const PLAYERDEF *def = &PlayerDefs[index];

    out->x = def->posOffsetX;
    out->y = *PlayerZPosPtr;
    out->z = def->height;
}


#define PEER_SLOTS   5      /* what resetPeerNames clears -- a trip count */
#define PEER_ROWS    8      /* what the array IS: 0x185730..0x185930 */
#define PEER_STRIDE  0x40

/* The symbol table gives the extent: `_peerNames` runs to `_peerNamesFlags`
 * at 0x00185930, which is 0x200 bytes -- eight rows, not the five
 * `resetPeerNames` walks. FE_Task_Multiplayer needs seven of them (six peers
 * a page, written one row along), so eight is the size and five is only that
 * one loop. `_peerNamesFlags` is 0x20 bytes: eight ints. */
extern char peerNames[PEER_ROWS][PEER_STRIDE];      /* 0x00185730 */
extern int  peerNamesFlags[8];                      /* 0x00185930 */
void __static_initialization_and_destruction_0(int a, int b);


/* ------------------------------------------------------------ resetPeerNames
 *
 * armv7 0x00003064, 44 bytes.  **Complete, and it is not symmetric.**
 *
 * The loop clears the first TWO BYTES of each of five 64-byte name slots -- not
 * the whole slot -- and zeroes `peerNamesFlags[1..5]` as it goes, through a
 * pre-indexed `str r2, [r1, #4]!` that writes index 1 on its first pass and
 * never touches index 0.
 *
 * Then, after the loop:
 *
 *      str r1, [r3, #4]        <- peerNamesFlags[1] = 1
 *      str r2, [r3, #0x18]     <- peerNamesFlags[6] = 0
 *
 * So index 1 is cleared and then immediately set to 1, index 0 is never written
 * at all, and index 6 is outside the range the loop covers. All three are
 * transcribed as they are. A port that "cleans this up" into a memset plus one
 * flag has changed three things, and the local peer -- which is what slot 1
 * being 1 most likely marks -- is the one that would break.
 *
 * Only two bytes of each name are cleared because a name is a UTF-16 string and
 * two zero bytes are its terminator; the rest is left as whatever it held.
 */
void resetPeerNames(void)
{
    int i;

    for (i = 0; i < PEER_SLOTS; i++) {
        peerNames[i][0] = 0;
        peerNames[i][1] = 0;            /* the UTF-16 terminator, not a wipe */
        peerNamesFlags[i + 1] = 0;      /* index 0 is never written */
    }
    peerNamesFlags[1] = 1;
    peerNamesFlags[6] = 0;
}


/* ------------------------------------------------- __GLOBAL__I_InGameLevelSelect
 *
 * armv7 0x0001b580, 16 bytes.  **Complete.**
 *
 * The compiler's own static-initialisation thunk for this translation unit,
 * calling the shared constructor body with (1, 0xffff) -- the standard
 * "construct, all priorities" pair. It is written out because it is a function
 * in the binary and the counts should match, not because there is anything to
 * learn from it.
 */
void __GLOBAL__I_InGameLevelSelect(void)
{
    __static_initialization_and_destruction_0(1, 0xffff);
}


void FE_Task_VS_Screen_Init(void);
void InitKodeScreen(void);

/* The C++ runtime's own names, spelled as C because gamecode has no C++ here.
 * `_ZN13LocaleManagerC1Ev` is the constructor, `__tcf_0` the compiler-generated
 * destructor thunk, and `__mh_execute_header` the image handle __cxa_atexit
 * wants so the registration can be unwound with the image. */
typedef struct LocaleManager LocaleManager;

/* Spelled with the MANGLED names rather than readable ones. They are valid C
 * identifiers, they are what the symbol table holds, and tools/symcheck.py
 * verifies every callee against that table -- inventing `LocaleManager_ctor`
 * here made it report a function that does not exist, which is the tool working
 * as intended. */
extern LocaleManager _ZN13LocaleManager10s_instanceE;   /* 0x00379c1c */
void _ZN13LocaleManagerC1Ev(LocaleManager *self);
void __tcf_0(void *p);
extern char __mh_execute_header;
typedef void (*cxa_dtor)(void *);
int  __cxa_atexit(cxa_dtor fn, void *arg, void *dso);


/* ----------------------------------------------------------- FE_Special_Inits
 *
 * armv7 0x00004e48, 56 bytes.  **Complete.**
 *
 * The mirror of FE_Special_Destroys, with one extra step: tasks 0x2b and 0x22
 * both get the VS screen initialised, and 0x2b **also** gets the kode screen.
 * The teardown side has no equivalent second step.
 *
 * `_FE_CurrentTask` is re-read for the second test rather than kept in a
 * register. Nothing between the two can change it, and it is transcribed as
 * written.
 */
void FE_Special_Inits(void)
{
    if (FE_CurrentTask == 0x2b || FE_CurrentTask == 0x22)
        FE_Task_VS_Screen_Init();

    if (FE_CurrentTask == 0x2b)
        InitKodeScreen();
}


/* ------------------------------- __static_initialization_and_destruction_0
 *
 * armv7 0x0009fc0c, 52 bytes.  **Complete.**
 *
 * The compiler's shared static-init body for the translation unit: constructs
 * `LocaleManager::s_instance` and registers its destructor with
 * `__cxa_atexit`. It runs only for the (1, 0xffff) pair, which is the
 * "construct, all priorities" call `__GLOBAL__I_InGameLevelSelect` makes.
 *
 * **LocaleManager is the only C++ object with static storage in this build**
 * that reaches a constructor here, which is worth knowing: the port does not
 * need a general static-init mechanism, it needs that one object.
 */
void __static_initialization_and_destruction_0(int action, int priority)
{
    if (action != 1 || priority != 0xffff)
        return;

    _ZN13LocaleManagerC1Ev(&_ZN13LocaleManager10s_instanceE);
    __cxa_atexit(__tcf_0, 0, &__mh_execute_header);
}


extern int syncCharacters;              /* 0x000ff814 */
extern int syncCharactersOpponent;      /* 0x000ff818 */
/* Stats (above) is 0x00183c84: Load_Stats fills it, as Write_Stats saves
 * it. A second array, Stats_, took the load and was never read. */
int   isParentBasedOnSpeed(void);
int   puts(const char *s);
void *limeLoadSaveFile(const char *name);
void  limeFree(void *p);


/* --------------------------------------------- processCharacterSelectedPacket
 *
 * armv7 0x000163d8, 44 bytes.  **Complete.**
 *
 * Three guards and a counter, and the counter is capped at five by testing
 * BEFORE the increment (`cmp r3, #4; bgt out`), so it reaches 5 and stops.
 *
 * The `puts` ships, like get_tsound's printf, and its message carries the
 * original's typo: "incresing syncCharacterOpponent". Transcribed as it is --
 * correcting it would make the string in the binary and the string in this file
 * differ, and that string is how somebody greps from one to the other.
 */
void processCharacterSelectedPacket(void)
{
    if (!isParentBasedOnSpeed())
        return;
    if (syncCharacters == 0)
        return;
    if (syncCharactersOpponent > 4)
        return;

    syncCharactersOpponent++;
    puts("incresing syncCharacterOpponent");
}


/* ---------------------------------------------------------------- Load_Stats
 *
 * armv7 0x00012830, 52 bytes.  **Complete.**
 *
 *      p = limeLoadSaveFile("statsdata")
 *      if (!p) { Write_Stats(); return; }       <- writes a fresh one
 *      copy 0x98 bytes, word by word, into _Stats
 *      limeFree(p)
 *
 * **A missing save file is not an error, it is a first run**, and the recovery
 * is to write the current in-memory stats out rather than to zero anything. So
 * whatever `_Stats` holds at that moment becomes the saved file.
 *
 * The size is the same literal 0x98 Write_Stats uses, and the copy is a word
 * loop rather than a memcpy -- 152 bytes, 38 words.
 */
void Load_Stats(void)
{
    long *src = (long *)limeLoadSaveFile("statsdata");
    long *dst = (long *)Stats;
    int i;

    if (src == 0) {
        Write_Stats();                  /* first run: seed the file */
        return;
    }
    for (i = 0; i < 0x98 / 4; i++)
        dst[i] = src[i];
    limeFree(src);
}


#define LEVEL_INFO_STRIDE  244
#define LEVEL_SLOTS         16

/* `_Level_Info` 0x0014e8d4. GetNextLevel loads the non-lazy slot at 0x000f35c8
 * once (`ldr r1, [r3]` at 0x00002d60) and the slot holds the table's own
 * address, so that load yields the table. This was `*LevelInfoPtr`, one
 * dereference more than the binary makes: it read Level_Info's first word as
 * a pointer and the tower crashed on the way into the match. */
extern char Level_Info[];


/* -------------------------------------------------------------- GetNextLevel
 *
 * armv7 0x00002d54, 68 bytes.  **Complete, and it can hang.**
 *
 *      cur++
 *      if (cur > 15) cur = 0
 *      while (Level_Info[cur].field70 != 0) {
 *          cur++
 *          if (cur > 15) cur = 0
 *      }
 *      return cur
 *
 * The entry stride is 244 bytes, built out of shifts: `cur*4`, `cur*64`,
 * subtract for `cur*60`, add `cur` for `cur*61`, shift for `cur*244`.
 *
 * **There is no exhaustion check.** The `cur <= 15` test inside the loop is
 * always true, because the wrap happens before the test is reached, so the only
 * way out is finding an entry whose +0x70 is zero. If all sixteen are non-zero
 * this spins forever.
 *
 * That is in the original and it is left in. The caller evidently guarantees at
 * least one free slot, and a port that adds a bail-out has to decide what to
 * return when it bails -- which is a game-design answer this file cannot
 * supply. Worth a comment at the call site rather than a silent guard here.
 */
int GetNextLevel(int cur)
{
    const char *info = Level_Info;

    cur++;
    if (cur > LEVEL_SLOTS - 1)
        cur = 0;

    while (*(const long *)(info + cur * LEVEL_INFO_STRIDE + 0x70) != 0) {
        cur++;
        if (cur > LEVEL_SLOTS - 1)
            cur = 0;
    }
    return cur;
}


extern int PendingPush;                 /* 0x001008b0 */


/* --------------------------------------------------------- PushFETaskDeferred
 *
 * armv7 0x0000386c, 60 bytes.  **Complete.**
 *
 *      if (FE_CurrentTask == task) return          <- already there
 *      if (FE_CurrentTask == 0x2c && task != 0) {
 *          puts("IGNORING PUSH TASK DEFERRED!!!")
 *          return
 *      }
 *      FE_FadeAdd  = -0.033333335f
 *      PendingPush = task
 *
 * **Task 0x2c refuses pushes, loudly.** The message ships in the retail binary,
 * three exclamation marks and all, which says somebody hit this during
 * development and wanted to hear about it rather than silently swallow it.
 *
 * The first guard makes pushing the current task a no-op, and it comes BEFORE
 * the 0x2c check -- so pushing 0x2c while already on 0x2c returns quietly,
 * without the message.
 */
void PushFETaskDeferred(int task)
{
    if (FE_CurrentTask == task)
        return;

    if (FE_CurrentTask == 0x2c && task != 0) {
        puts("IGNORING PUSH TASK DEFERRED!!!");
        return;
    }

    FE_FadeAdd  = -0.033333335f;
    PendingPush = task;
}


extern char CustomButtonsPos4[0x78];    /* 0x00150294 */
extern char CustomButtonsPos5[0x78];    /* 0x0015030c */
extern char CustomButtonsPos6[0x78];    /* 0x00150384 */
/* Port, not in the binary: each custom button's opacity in percent (0: the
 * BUTTON OPACITY setting's), the 4, 5 and 6 layouts' six each, saved to
 * presetalpha; the twin is the editor's Cancel snapshot. PortEditSel is the
 * button last picked up in the editor, whose opacity its bar sets. */
long PortButtonAlpha[3][6];
long PortButtonAlphaCancel[3][6];
long PortEditSel = -1;
/* The stick likewise, per layout: x, y and size in pixels (size 0: the
 * game's place and size) and the opacity in percent (0: the game's);
 * saved to presetstick. PortEditSel 6 is the stick. */
long PortStick[3][4];
long PortStickCancel[3][4];
void achievementsReset(void);
extern int achievementTracker[24];       /* 0x00379c60, see achievements.c */
void Write_AchievementsData(void);


/* --------------------------------------------------------- Load_AchievementsData
 *
 * armv7 0x00015ba8, 76 bytes.  **Complete.**
 *
 *      p = limeLoadSaveFile("achievementsdata")
 *      if (!p) { achievementsReset(); Write_AchievementsData(); return; }
 *      copy 0x00..0x4c in a loop, then 0x50, 0x54, 0x58 and 0x5c unrolled
 *      limeFree(p)
 *
 * **A third independent confirmation that the tracker is 24 words.** The symbol
 * table bounds it at 96 bytes; achievementsReset clears 0x00 through 0x5c; and
 * this copies exactly the same range and stops. Three unrelated pieces of
 * evidence, one of them in a different file, agreeing to the word.
 *
 * The missing-file recovery differs from Load_Stats: that one writes the
 * current in-memory stats out, this one RESETS first and then writes. So a lost
 * achievements file starts you at zero, and a lost stats file preserves
 * whatever the session had.
 */
void Load_AchievementsData(void)
{
    long *src = (long *)limeLoadSaveFile("achievementsdata");
    int i;

    if (src == 0) {
        achievementsReset();            /* zero first, unlike Load_Stats */
        Write_AchievementsData();
        return;
    }
    for (i = 0; i < 0x60 / 4; i++)
        achievementTracker[i] = src[i];
    limeFree(src);
}


/* ------------------------------------------------------- Write_PresetButtonData
 *
 * armv7 0x00012874, 62 bytes.  **Complete.**
 *
 * Three saves of 0x78 bytes each -- the 4, 5 and 6 button layouts to
 * "preset4data", "preset5data" and "preset6data". The size is a literal in all
 * three, as in Write_Stats, so the file format is fixed at 120 bytes whatever
 * the struct becomes.
 */
void Write_PresetButtonData(void)
{
    limeWriteFile("preset4data", CustomButtonsPos4, 0x78, 0);
    limeWriteFile("preset5data", CustomButtonsPos5, 0x78, 0);
    limeWriteFile("preset6data", CustomButtonsPos6, 0x78, 0);
    /* Port, not in the binary: the surface the positions are in pixels of,
     * so a change of aspect= or ui_size= can move them (PortRemapButtons). */
    {
        extern int limeScreenHeight;
        long surf[2];
        surf[0] = limeScreenWidth;
        surf[1] = limeScreenHeight;
        limeWriteFile("presetsurf", surf, sizeof surf, 0);
    }
    limeWriteFile("presetalpha", PortButtonAlpha, sizeof PortButtonAlpha, 0);
    limeWriteFile("presetstick", PortStick, sizeof PortStick, 0);
}

/* Port, not in the binary: a layout of six CUSTOMBUTTON records (x, y, size,
 * pad, id) laid out on an ow x oh surface, moved onto nw x nh. The game
 * puts the buttons against the bottom right corner and sizes them by the
 * width of the 3:2 screen of the surface's height (InitAllGameData), so a
 * button keeps its distance from the bottom edge, and from the right edge
 * when it sat in the right half (from the left one otherwise), all scaled
 * as the buttons are. The defaults land on the new defaults. */
void PortRemapButtons(char *layout, long ow, long oh, long nw, long nh)
{
    long *e = (long *)layout;
    float ob = (float)(ow < oh * 3 / 2 ? ow : oh * 3 / 2);
    float nb = (float)(nw < nh * 3 / 2 ? nw : nh * 3 / 2);
    float k = ob > 0 ? nb / ob : 1.0f;
    int i;

    if (ow <= 0 || oh <= 0 || (ow == nw && oh == nh))
        return;
    for (i = 0; i < 6; i++, e += 5) {
        if (e[4] == -1)
            continue;
        e[0] = e[0] > ow / 2 ? (long)(nw - (ow - e[0]) * k) : (long)(e[0] * k);
        e[1] = (long)(nh - (oh - e[1]) * k);
        e[2] = (long)(e[2] * k);
    }
}


/* Port, not in the binary: the stick's place and size (PortStick) moved
 * the same way as a button's. */
void PortRemapStick(long *st, long ow, long oh, long nw, long nh)
{
    float ob = (float)(ow < oh * 3 / 2 ? ow : oh * 3 / 2);
    float nb = (float)(nw < nh * 3 / 2 ? nw : nh * 3 / 2);
    float k = ob > 0 ? nb / ob : 1.0f;

    if (ow <= 0 || oh <= 0 || (ow == nw && oh == nh) || st[2] <= 0)
        return;
    st[0] = st[0] > ow / 2 ? (long)(nw - (ow - st[0]) * k) : (long)(st[0] * k);
    st[1] = (long)(nh - (oh - st[1]) * k);
    st[2] = (long)(st[2] * k);
}

extern int  FE_TaskStackPointer;        /* 0x001008ac */
extern int  FE_CurrentTaskStack[];      /* 0x00183f30 */
extern char DEFAULT_CustomButtonsPos4[0x78];    /* 0x001503fc */
extern char DEFAULT_CustomButtonsPos5[0x78];    /* 0x00150474 */
extern char DEFAULT_CustomButtonsPos6[0x78];    /* 0x001504ec */
void  dumpStack(void);
int   printf(const char *fmt, ...);


/* ---------------------------------------------------------------- PopFETask
 *
 * armv7 0x00004e88, 72 bytes.  **Complete.**
 *
 *      if (!FE_TaskStackPointer) return
 *      printf("pop fe task: %d->%d\n", stack[sp - 1], FE_CurrentTask)
 *      dumpStack()
 *      FE_TaskStackPointer--
 *      FE_Special_Destroys()
 *      FE_CurrentTask = stack[FE_TaskStackPointer]
 *      FE_Special_Inits()
 *      dumpStack()
 *
 * **The teardown runs before the task changes and the setup after**, which is
 * the only ordering that makes FE_Special_Destroys see the task it is tearing
 * down and FE_Special_Inits see the one it is setting up. Both read
 * _FE_CurrentTask directly rather than taking it as an argument, so the order
 * is load-bearing.
 *
 * The printf and both dumpStack calls SHIP. Front-end navigation prints a line
 * and dumps the stack twice in the retail build.
 */
void PopFETask(void)
{
    if (FE_TaskStackPointer == 0)
        return;

    printf("pop fe task: %d->%d\n",
           FE_CurrentTaskStack[FE_TaskStackPointer - 1], FE_CurrentTask);
    dumpStack();

    FE_TaskStackPointer--;
    FE_Special_Destroys();                      /* still the OLD task */
    FE_CurrentTask = FE_CurrentTaskStack[FE_TaskStackPointer];
    FE_Special_Inits();                         /* now the NEW one */
    dumpStack();
}


/* --------------------------------------------------- Reset_PresetButtonData
 *
 * armv7 0x00015bf4, 62 bytes.  **Complete.**
 *
 * Three memcpys of 0x78 bytes from the DEFAULT_ tables into the live ones. The
 * size is the same literal Write_PresetButtonData saves, so the defaults, the
 * live copies and the files on disk are all 120 bytes by construction.
 */
void Reset_PresetButtonData(void)
{
    memcpy(CustomButtonsPos4, DEFAULT_CustomButtonsPos4, 0x78);
    memcpy(CustomButtonsPos5, DEFAULT_CustomButtonsPos5, 0x78);
    memcpy(CustomButtonsPos6, DEFAULT_CustomButtonsPos6, 0x78);
}


extern int  Settings[10];               /* 0x00100e34 */
extern int  limeScreenHeight;           /* pointer slot -> 0x00171af0 */
int  limeCheckForUserMusic(void);


/* ----------------------------------------------------------- Write_SettingsData
 *
 * armv7 0x0001295c, 76 bytes.  **Complete.**
 *
 *      puts("######### writing settings data")
 *      limeWriteFile("settingsdata", Settings, 0x28, 0)
 *      printf("Settings[%d] = %d\n", 0, Settings[0])
 *      for (i = 1; i < 10; i++)
 *          printf("Settings[%d] = %d\n", i, Settings[i])
 *
 * **Eleven lines of console output every time settings are saved**, and all of
 * it ships. The first printf is peeled out of the loop by the compiler, and
 * both it and the loop resolve to the SAME format string at 0x000ff3a8 -- the
 * two PC-relative loads differ but land on one address.
 *
 * 0x28 is 40 bytes, ten words, which is what makes the loop bound of 10 the
 * whole array rather than a prefix of it.
 */
void Write_SettingsData(void)
{
    int i;

    puts("######### writing settings data");
    limeWriteFile("settingsdata", Settings, 0x28, 0);

    printf("Settings[%d] = %d\n", 0, Settings[0]);
    for (i = 1; i < 10; i++)
        printf("Settings[%d] = %d\n", i, Settings[i]);
}


/* ----------------------------------------------------------- ResetSettingsData
 *
 * armv7 0x00015494, 76 bytes.  **Complete.**
 *
 * Ten defaults, and one of them is conditional:
 *
 *      Settings[0] = 1     Settings[5] = 0
 *      Settings[1] = 0     Settings[6] = 100
 *      Settings[2] = 3     Settings[7] = 1
 *      Settings[3] = 3     Settings[8] = 1
 *      Settings[4] = 5     Settings[9] = 1
 *
 *      if (limeCheckForUserMusic()) Settings[2] = 0
 *
 * **Settings[2] is written twice**: 3 first, then 0 if the device has the
 * user's own music playing. So the default is on and the presence of user music
 * turns it off -- the game's music setting deferring to whatever the phone was
 * already doing, which is the iOS convention of the period.
 *
 * The 100 is built as `5 + 0x5f` from the constant already in the register, not
 * loaded as a literal.
 */
void ResetSettingsData(void)
{
    puts("########### resetting settings data!");

    Settings[0] = 1;
    Settings[1] = 0;
    Settings[2] = 3;

    if (limeCheckForUserMusic())
        Settings[2] = 0;                /* the phone was already playing */

    Settings[4] = 5;
    Settings[3] = 3;
    Settings[5] = 0;
    Settings[6] = 100;                  /* built as 5 + 0x5f */
    Settings[7] = 1;
    Settings[8] = 1;
    Settings[9] = 1;
}


/* -------------------------------------------------------------- getMenuStartPos
 *
 * armv7 0x00003004, 96 bytes.  **Complete.**
 *
 *      return (int)( (float)(limeScreenHeight / 2)
 *                    + (-16.0f * getScale()) * getMenuItemNum(menu) )
 *
 * Centres a menu vertically: start at the middle of the screen and move UP
 * sixteen scaled units per item, so a longer menu starts higher and stays
 * centred.
 *
 * The -16 is a `vmov.f32 s12, #-1.6e+01` immediate, and getScale is the width
 * ratio against 480 -- so the spacing follows the screen's WIDTH while the
 * starting point follows its height. That mismatch is in the original.
 *
 * The halving is `add r3, r3, r3, lsr #31` then `asrs #1`, which is signed
 * division by two rounding toward zero. It matters only for a negative screen
 * height, which cannot happen, and it is transcribed because it is free.
 */
int getMenuStartPos(const int *menu)
{
    float mid  = (float)(limeScreenHeight / 2);
    float step = -16.0f * getScale();

    return (int)(mid + step * (float)getMenuItemNum(menu));
}


extern int Menu_Task_Game_Over[];       /* 0x00101770 */
extern int GameStarted;                 /* 0x0014e208 */
extern int Destiny;                     /* 0x0014e20c */
extern int Stage;                       /* 0x0014e214 */
void PopulateTower(void);


/* ------------------------------------------------------------ FE_Task_Game_Over
 *
 * armv7 0x0000ec1c, 72 bytes.  **Complete.**
 *
 *      r = BasicMenu(Menu_Task_Game_Over)
 *      r == 1 -> PopFETaskDeferred()
 *      r == 2 -> PopAllFETasksDeferred(r - 2)   ; the argument is ZERO
 *                GameStarted = 0
 *                PopulateTower()
 *                Destiny = -1
 *                Stage   = 0
 *
 * **The argument to PopAllFETasksDeferred is computed as `r - 2` on the path
 * where r is known to be 2**, so it is always zero. Written as the subtraction
 * rather than as 0, because the subtraction is what the code does and folding
 * it hides that the value came from the menu result.
 *
 * Destiny is reset to -1 and Stage to 0 -- the same "nobody" sentinel
 * GameCodeInit uses for the camera, and 0 being a valid stage is why they
 * differ.
 */
void FE_Task_Game_Over(void)
{
    int r = BasicMenu(Menu_Task_Game_Over);

    if (r == 1) {
        PopFETaskDeferred();
    } else if (r == 2) {
        PopAllFETasksDeferred(r - 2);   /* always 0 on this path */
        GameStarted = 0;
        PopulateTower();
        Destiny = -1;
        Stage   = 0;
    }
}


#define FE_TASK_STACK_MAX  0x200


/* ---------------------------------------------------------------- PushFETask
 *
 * armv7 0x00004ee0, 96 bytes.  **Complete.**
 *
 *      if (FE_TaskStackPointer >= 0x200) return
 *      if (task == 0x2b) puts("...  PUSHING MP VS SCREEN")
 *      if (FE_CurrentTask == task) return
 *      printf("push fe task: %d->%d\n", FE_CurrentTask, task)
 *      dumpStack()
 *      FE_CurrentTaskStack[FE_TaskStackPointer++] = FE_CurrentTask
 *      FE_Special_Destroys()
 *      FE_CurrentTask = task
 *      FE_Special_Inits()
 *      dumpStack()
 *
 * PopFETask's mirror, and the ordering is the same: the teardown runs while
 * _FE_CurrentTask still names the OLD task, the setup after it names the new
 * one. Both read the global rather than taking an argument.
 *
 * **The overflow check drops the push silently** -- 512 deep and it returns
 * without a word, where every other refusal in this file prints something. The
 * MP VS screen announcement fires BEFORE the already-on-that-task check, so
 * pushing 0x2b onto 0x2b prints the banner and then does nothing.
 */
void PushFETask(int task)
{
    if (FE_TaskStackPointer >= FE_TASK_STACK_MAX)
        return;                         /* silent, unlike every other refusal */

    if (task == 0x2b)
        puts("########################  PUSHING MP VS SCREEN");

    if (FE_CurrentTask == task)
        return;

    printf("push fe task: %d->%d\n", FE_CurrentTask, task);
    dumpStack();

    FE_CurrentTaskStack[FE_TaskStackPointer] = FE_CurrentTask;
    FE_TaskStackPointer++;

    FE_Special_Destroys();              /* still the OLD task */
    FE_CurrentTask = task;
    FE_Special_Inits();                 /* now the NEW one */
    dumpStack();
}


extern int  opponentCharacter;          /* 0x000ff998 */
extern int  playerCharacter;            /* 0x000ff99c */
extern int  CharacterConfirmed;         /* 0x000ff8cc */
extern int  CharacterSelected;          /* 0x000ff8d0 */
extern int *FrameCountPtr;              /* pointer slot -> 0x0014fa60 */
extern int *incomingQueueStartPtr;      /* pointer slot -> 0x0017c928 */
extern int *incomingQueueLenPtr;        /* pointer slot -> 0x0017c92c */


/* ------------------------------------------------------ resetCharacterSelection
 *
 * armv7 0x000030c0, 72 bytes.  **Complete.**
 *
 * Eight globals, and the values are not uniform:
 *
 *      syncCharactersOpponent = 0      CharacterConfirmed = -1
 *      syncCharacters         = 0      CharacterSelected  = -1
 *      opponentCharacter      = -1     FrameCount         = 0
 *      playerCharacter        = -1     incomingQueueStart = 0
 *                                      incomingQueueLen   = 1
 *
 * **-1 for the four that name a character, 0 for the counters, and 1 for the
 * queue length.** The last is the odd one: an "empty" incoming queue is length
 * ONE here, not zero, so whatever consumes it treats index 0 as reserved.
 *
 * A port that memsets this group to zero breaks all three conventions at once,
 * and the character ones would look like player 0 being pre-selected.
 */
void resetCharacterSelection(void)
{
    syncCharactersOpponent = 0;
    syncCharacters         = 0;
    opponentCharacter      = -1;
    playerCharacter        = -1;
    CharacterConfirmed     = -1;
    CharacterSelected      = -1;

    *FrameCountPtr         = 0;
    *incomingQueueStartPtr = 0;
    *incomingQueueLenPtr   = 1;         /* one, not zero */
}


/* ------------------------------------------------------- Write_AchievementsData
 *
 * armv7 0x00015b30, 100 bytes.  **Complete.**
 *
 *      char buf[0x60]
 *      memcpy(buf, achievementTracker, 0x60)
 *      for (i = 0; i < 0x50 / 4; i++)
 *          if (buf[i] == 4 || buf[i] == 1) buf[i] = 2
 *      puts(banner); puts("## saving achievement tracker"); puts(banner)
 *      limeWriteFile("achievementsdata", buf, 0x60, 0)
 *
 * **It saves a COPY, and it rewrites values on the way out.** States 4 and 1
 * become 2 on disk; the live tracker keeps whatever it had. So the file is not
 * a snapshot of memory, and round-tripping it through Load_AchievementsData
 * does not give back what was saved.
 *
 * The rewrite covers only the first twenty entries -- the loop stops at 0x50 --
 * while the copy and the write are the full 0x60. The four slots from 0x50 to
 * 0x5c, which include the matches-won counter and Sub-Zero's clone count, go
 * out untouched. That split is the point: the first twenty are achievement
 * STATES, and 4 and 1 are transient ones that must not persist.
 *
 * Three puts around one save. All of it ships.
 */
void Write_AchievementsData(void)
{
    int buf[0x60 / 4];
    int i;

    memcpy(buf, achievementTracker, 0x60);

    for (i = 0; i < 0x50 / 4; i++)      /* states only, not the counters */
        if (buf[i] == 4 || buf[i] == 1)
            buf[i] = 2;

    puts("#############################################");
    puts("## saving achievement tracker");
    puts("#############################################");

    limeWriteFile("achievementsdata", buf, 0x60, 0);
}


extern int Menu_Task_Challenge[];       /* 0x00100f18 */
int   EASOC_FBGetFriendsNum(void);
char *EASOC_FBGetFriendName(int index);


/* ------------------------------------------------------------ FE_Task_Challenge
 *
 * armv7 0x00015c4c, 108 bytes.  **Complete.**
 *
 *      r = BasicMenu(Menu_Task_Challenge)
 *      n = EASOC_FBGetFriendsNum()
 *      if (n > 0) {
 *          for (i = 0; i < n; i++)
 *              printf("FRIEND NAME:%s\n", EASOC_FBGetFriendName(i))
 *          puts("-----------")
 *      } else {
 *          puts("YOU HAVE NO FRIENDS!")
 *      }
 *      if (r == 8) PopFETaskDeferred()
 *
 * **The menu is drawn before the Facebook call and its result is used after
 * it**, so the friends list is fetched on every frame this task runs, not once
 * on entry. EASOC_FBGetFriendsNum is in the EA SDK, which this port stubs --
 * a stub returning 0 puts the game down the "no friends" path permanently and
 * the menu still works, which is the right shape for a stub.
 *
 * Every string here ships, including the one in the else branch.
 */
void FE_Task_Challenge(void)
{
    int r = BasicMenu(Menu_Task_Challenge);
    int n = EASOC_FBGetFriendsNum();
    int i;

    if (n > 0) {
        for (i = 0; i < n; i++)
            printf("FRIEND NAME:%s\n", EASOC_FBGetFriendName(i));
        puts("-----------");
    } else {
        puts("YOU HAVE NO FRIENDS!");
    }

    if (r == 8)
        PopFETaskDeferred();
}


void Write_SettingsData(void);
void Write_PresetButtonData(void);


/* ----------------------------------------------------------- Load_SettingsData
 *
 * armv7 0x000154ec, 116 bytes.  **Complete.**
 *
 *      puts("########### loading settings data!")
 *      p = limeLoadSaveFile("settingsdata")
 *      if (!p) {
 *          puts("###########  cannot load settings data!")
 *          ResetSettingsData()
 *          Write_SettingsData()
 *          return
 *      }
 *      copy 0x28 bytes into Settings
 *      printf(fmt, Settings[7]); printf(fmt, Settings[8]); printf(fmt, Settings[9])
 *      limeFree(p)
 *
 * The recovery is reset-then-write, the same shape Load_AchievementsData uses
 * and the opposite of Load_Stats, which writes whatever memory already held.
 *
 * **Only the last three settings are printed**, at +0x1c, +0x20 and +0x24 --
 * the three ResetSettingsData sets to 1. Whatever they control was worth
 * watching and the other seven were not.
 */
void Load_SettingsData(void)
{
    long *src;
    int i;

    puts("########### loading settings data!");

    src = (long *)limeLoadSaveFile("settingsdata");
    if (src == 0) {
        puts("###########  cannot load settings data!");
        ResetSettingsData();
        Write_SettingsData();
        return;
    }

    for (i = 0; i < 0x28 / 4; i++)
        Settings[i] = (int)src[i];

    printf("%d\n", Settings[7]);
    printf("%d\n", Settings[8]);
    printf("%d\n", Settings[9]);

    limeFree(src);
}


/* ------------------------------------------------------- Load_PresetButtonData
 *
 * armv7 0x000128c8, 132 bytes.  **Complete.**
 *
 * Three loads of 0x78 bytes into CustomButtonsPos4, 5 and 6, each freed after
 * the copy, and **every one of the three failures jumps to the same recovery:
 * Write_PresetButtonData, and nothing else.**
 *
 * No reset. So the recovery writes out whatever the live tables happen to hold
 * at that moment -- which, if preset4data loaded and preset5data did not, is
 * the loaded 4 alongside the defaults for 5 and 6. That is the Load_Stats shape
 * (write what memory has) and NOT the Load_AchievementsData shape (reset first,
 * then write), and the difference is worth stating because the two sit within a
 * few hundred bytes of each other in the same file.
 */
void Load_PresetButtonData(void)
{
    long *src;
    int i;

    /* Port, not in the binary: the buttons' own opacities (see
     * PortButtonAlpha); none saved, all 0, the setting's. */
    src = (long *)limeLoadSaveFile("presetalpha");
    if (src) {
        memcpy(PortButtonAlpha, src, sizeof PortButtonAlpha);
        limeFree(src);
    }
    src = (long *)limeLoadSaveFile("presetstick");
    if (src) {
        memcpy(PortStick, src, sizeof PortStick);
        limeFree(src);
    }

    src = (long *)limeLoadSaveFile("preset4data");
    if (src == 0)
        goto reset;
    for (i = 0; i < 0x78 / 4; i++)
        ((long *)CustomButtonsPos4)[i] = src[i];
    limeFree(src);

    src = (long *)limeLoadSaveFile("preset5data");
    if (src == 0)
        goto reset;
    for (i = 0; i < 0x78 / 4; i++)
        ((long *)CustomButtonsPos5)[i] = src[i];
    limeFree(src);

    src = (long *)limeLoadSaveFile("preset6data");
    if (src == 0)
        goto reset;
    for (i = 0; i < 0x78 / 4; i++)
        ((long *)CustomButtonsPos6)[i] = src[i];
    limeFree(src);

    /* Port, not in the binary: the presets are saved in screen pixels, and
     * the launcher or the settings menu can change the surface (aspect=,
     * ui_size=). Saved on another surface (presetsurf, Write_PresetButtonData)
     * they are moved onto this one; with no presetsurf (saved by 0.1.1 or
     * before, on a surface nobody knows) they go back to the defaults
     * InitAllGameData just computed. Then a layout with a button off the
     * surface goes back to its default, and the presets are written again. */
    {
        long *surf = (long *)limeLoadSaveFile("presetsurf");
        char *const lay[3] = { CustomButtonsPos4, CustomButtonsPos5,
                               CustomButtonsPos6 };
        char *const def[3] = { DEFAULT_CustomButtonsPos4,
                               DEFAULT_CustomButtonsPos5,
                               DEFAULT_CustomButtonsPos6 };
        int k;

        for (k = 0; k < 3; k++) {
            if (surf == 0)
                memcpy(lay[k], def[k], 0x78);
            else
                PortRemapButtons(lay[k], surf[0], surf[1],
                                 limeScreenWidth, limeScreenHeight);
            if (surf == 0)
                PortStick[k][2] = 0;
            else
                PortRemapStick(PortStick[k], surf[0], surf[1],
                               limeScreenWidth, limeScreenHeight);
        }
        if (surf == 0 || surf[0] != limeScreenWidth
            || surf[1] != limeScreenHeight)
            Write_PresetButtonData();
        if (surf)
            limeFree(surf);
    }
    {
        char *const live[3] = { CustomButtonsPos4, CustomButtonsPos5,
                                CustomButtonsPos6 };
        char *const dflt[3] = { DEFAULT_CustomButtonsPos4,
                                DEFAULT_CustomButtonsPos5,
                                DEFAULT_CustomButtonsPos6 };
        int k, fixed = 0;

        for (k = 0; k < 3; k++) {
            const long *e = (const long *)live[k];
            int bad = 0;

            for (i = 0; i < 6; i++)
                if (e[i * 5 + 4] != -1
                    && (e[i * 5] < 0 || e[i * 5] > limeScreenWidth
                        || e[i * 5 + 1] < 0 || e[i * 5 + 1] > limeScreenHeight))
                    bad = 1;
            if (bad) {
                memcpy(live[k], dflt[k], 0x78);
                fixed = 1;
            }
            if (PortStick[k][2] > 0                 /* port: the stick */
                && (PortStick[k][0] < 0 || PortStick[k][0] > limeScreenWidth
                    || PortStick[k][1] < 0
                    || PortStick[k][1] > limeScreenHeight)) {
                PortStick[k][2] = 0;
                fixed = 1;
            }
        }
        if (fixed)
            Write_PresetButtonData();
    }
    return;

reset:
    /* Whatever the live tables hold right now -- there is no reset here. */
    Write_PresetButtonData();
}


extern const char *FETaskNames[];       /* 0x00100d60 */
/* The BUTTONNEW layout is established at DrawButtonNew's definition below. */
typedef struct BUTTONNEW BUTTONNEW;

extern BUTTONNEW BUTTON_1X3_1;          /* 0x001004d8 */
extern BUTTONNEW BUTTON_1X3_2;          /* 0x001004ec */
extern BUTTONNEW BUTTON_1X3_3;          /* 0x00100500 */
long DrawButtonNew(BUTTONNEW *b, int x, int y, int interactive);


/* ----------------------------------------------------------------- dumpStack
 *
 * armv7 0x000038c8, 108 bytes.  **Complete.**
 *
 *      puts("STACK:")
 *      for (i = 0; i < FE_TaskStackPointer; i++)
 *          printf("#%d:%s(%d)\n", i, FETaskNames[stack[i]], stack[i])
 *      printf("######################### (%s)(%d)\n",
 *             FETaskNames[FE_CurrentTask], FE_CurrentTask)
 *
 * **The whole front-end task stack is printed on every push and every pop**,
 * and both PushFETask and PopFETask call this TWICE. So one menu transition
 * prints the stack four times over, plus its own line.
 *
 * All of it ships. That is worth knowing before anyone measures the front end's
 * frame time in a port: on a device with a slow console this is the cost.
 *
 * The stack pointer is re-read from memory each iteration rather than held in a
 * register, which is why the loop looks heavier than it is.
 */
void dumpStack(void)
{
    int i;

    puts("STACK:");

    /* port: 51 is the ONLINE screen, past the end of FETaskNames */
#define PORT_TASK_NAME(t) ((t) == 51 ? "FE_Task_Online" : (t) == 52 ? "FE_Task_FatalTrainer" \
                           : (t) == 53 ? "FE_Task_Mods" : (t) == 54 ? "FE_Task_Packs" \
                           : (t) == 55 ? "FE_Task_Replays" : FETaskNames[t])
    for (i = 0; i < FE_TaskStackPointer; i++)
        printf("#%d:%s(%d)\n", i,
               PORT_TASK_NAME(FE_CurrentTaskStack[i]), FE_CurrentTaskStack[i]);

    printf("######################### (%s)(%d)\n",
           PORT_TASK_NAME(FE_CurrentTask), FE_CurrentTask);
}


/* ---------------------------------------------------------- drawPage1x3Small
 *
 * armv7 0x00007558, 148 bytes.  **Complete.**
 *
 * Three buttons at a fixed x of 0xed and y of 0x5a, 0xa0 and 0xe6, returning
 * which one was pressed -- **but only while the screen is not fading**.
 * FE_FadeAdd being non-zero means a transition is in flight, and a press during
 * one is swallowed.
 *
 * The first button is the odd one out: it sets the result to 1 OR ZERO with an
 * `ite`, where the other two only overwrite on the fade-clear path. The
 * difference cannot show, because a press that arrives during a fade leaves the
 * result at its initial zero either way -- but the code is not symmetric and it
 * is transcribed as it is.
 *
 * A press on button 1 does NOT skip the other two: the branch jumps back into
 * the sequence rather than out of it, so all three are drawn every frame and a
 * later press wins.
 */
int drawPage1x3Small(void)
{
    int r = 0;

    if (DrawButtonNew(&BUTTON_1X3_1, 0xed, 0x5a, 1))
        r = (FE_FadeAdd == 0.0f) ? 1 : 0;   /* the ite, not an if */

    if (DrawButtonNew(&BUTTON_1X3_2, 0xed, 0xa0, 1))
        if (FE_FadeAdd == 0.0f)
            r = 2;

    if (DrawButtonNew(&BUTTON_1X3_3, 0xed, 0xe6, 1))
        if (FE_FadeAdd == 0.0f)
            r = 3;

    return r;
}


#define FE_INIT_STEPS  86

extern int   FEInitState;               /* 0x001017a8 */
extern int   FE_LoadCount;              /* 0x001017ac */
extern float FE_Fade;                   /* 0x00100898 */
/* port: 1, FEMain leaves its fade quad to game_main.c, which draws it over
 * everything else (ui_fade_layer) */
int PortFadeOnTop = 1;
/* port: the local versus' VERSUS screen -- asked for by the select screen,
 * shown by PortVsGate between STAGE SELECT and the fight's loading */
int PortVsPending, PortVsOn;
void Task_LoadingScreen_DRAWSCREEN(long a, long percent);
void DeleteLoadingScreenTexture(void);
int  FEInit_LoadABit(long step);
int  lime_port_load_more(int first);    /* runtime/draw_gl.c, port only */
void lime_port_load_done(const char *what);


/* --------------------------------------------------------------- Task_FEInit
 *
 * armv7 0x00004a14, 148 bytes.  **Complete. A three-state machine, one step per
 * frame.**
 *
 *      state 0: FE_LoadCount = 0
 *               Task_LoadingScreen_DRAWSCREEN(0, 0)
 *               state = 1
 *
 *      state 1: Task_LoadingScreen_DRAWSCREEN(0, FE_LoadCount * 100 / 86)
 *               done = FEInit_LoadABit(FE_LoadCount)
 *               FE_LoadCount++
 *               if (done) state = 2
 *
 *      state 2: Task_LoadingScreen_DRAWSCREEN(0, 100)
 *               DeleteLoadingScreenTexture()
 *               state = 0
 *               CurrentTask = 3
 *               FE_Fade = 0
 *               FE_FadeAdd = +0.033333335f
 *
 * **The loading bar is a percentage of 86 steps**, and 86 is a literal folded
 * into a reciprocal multiply -- `100*n` times 0x2fa0be83 shifted right 36. That
 * magic is not the minimal one a textbook would pick, so it is worth saying it
 * was checked rather than assumed: it agrees with `100*n/86` at n = 1, 43, 85
 * and 86, including the exact 50 and the exact 100.
 *
 * The bar therefore reaches 100% only if FEInit_LoadABit reports done on step
 * 86 or later; finishing early jumps straight to state 2, which draws 100
 * itself. So the percentage cannot stall short of the end.
 *
 * **FE_FadeAdd is +1/30 here where every Pop and Push sets -1/30.** Same
 * magnitude, opposite sign: those fade OUT of a screen, this fades IN to one.
 */
void Task_FEInit(void)
{
    switch (FEInitState) {
        case 0:
            FE_LoadCount = 0;
            Task_LoadingScreen_DRAWSCREEN(0, 0);
            FEInitState = 1;
            break;

        case 1:
            Task_LoadingScreen_DRAWSCREEN(0, FE_LoadCount * 100 / FE_INIT_STEPS);
            /* Port, not in the binary: as many steps as fit in the frame
             * (lime_port_load_more, draw_gl.c); the device ran one. */
            lime_port_load_more(1);
            for (;;) {
                if (FEInit_LoadABit(FE_LoadCount)) {
                    FE_LoadCount++;
                    FEInitState = 2;
                    lime_port_load_done("menus");
                    break;
                }
                FE_LoadCount++;
                if (!lime_port_load_more(0))
                    break;
            }
            break;

        case 2:
            Task_LoadingScreen_DRAWSCREEN(0, 100);
            DeleteLoadingScreenTexture();
            FEInitState = 0;
            CurrentTask = 3;
            FE_Fade    = 0.0f;
            FE_FadeAdd = 0.033333335f;   /* +1/30: this one fades IN */
            break;

        default:
            break;
    }
}


typedef struct MESHSETINFO MESHSETINFO;
void LIME_FreeMeshSet(void *set);

/* The front end's own meshsets, sixteen of them, consecutive from 0x00183d1c
 * at four bytes apart -- one pointer each. */
extern void *MeshSet_VS_BRICK;
extern void *MeshSet_SINGLEBRICK;
extern void *MeshSet_PLAYERFACE;
extern void *MeshSet_OPPONENTFACE;
extern void *MeshSet_FLOOR;
extern void *MeshSet_VORTEX1;
extern void *MeshSet_VORTEX2;
extern void *MeshSet_VORTEX3;
extern void *MeshSet_VORTEX4;
extern void *MeshSet_VORTEX5;
extern void *MeshSet_SPIRAL;
extern void *MeshSet_LIGHTNING1;
extern void *MeshSet_LIGHTNING2;
extern void *MeshSet_LIGHTNING3;
extern void *MeshSet_LIGHTNING4;
extern void *MeshSet_LIGHTNING5;


/* ---------------------------------------------------------- DestroyFEMeshSets
 *
 * armv7 0x0001b114, 232 bytes.  **Complete.**
 *
 * Sixteen calls to LIME_FreeMeshSet, one per front-end meshset, written out
 * rather than looped -- and the globals ARE consecutive, four bytes apart from
 * 0x00183d1c, so a loop was available and the compiler was not asked for one.
 *
 * **None of the pointers is cleared afterwards.** Every one is loaded, passed,
 * and left holding its freed address. So calling this twice is a double free
 * unless something else nulls them, and nothing in this function does.
 *
 * That is transcribed as written rather than made safe. A port that adds the
 * clears changes what a second call does, and if the game relies on this being
 * called exactly once, the clears hide a bug rather than fixing one.
 */
void DestroyFEMeshSets(void)
{
    LIME_FreeMeshSet(MeshSet_VS_BRICK);
    LIME_FreeMeshSet(MeshSet_SINGLEBRICK);
    LIME_FreeMeshSet(MeshSet_PLAYERFACE);
    LIME_FreeMeshSet(MeshSet_OPPONENTFACE);
    LIME_FreeMeshSet(MeshSet_FLOOR);
    LIME_FreeMeshSet(MeshSet_VORTEX1);
    LIME_FreeMeshSet(MeshSet_VORTEX2);
    LIME_FreeMeshSet(MeshSet_VORTEX3);
    LIME_FreeMeshSet(MeshSet_VORTEX4);
    LIME_FreeMeshSet(MeshSet_VORTEX5);
    LIME_FreeMeshSet(MeshSet_SPIRAL);
    LIME_FreeMeshSet(MeshSet_LIGHTNING1);
    LIME_FreeMeshSet(MeshSet_LIGHTNING2);
    LIME_FreeMeshSet(MeshSet_LIGHTNING3);
    LIME_FreeMeshSet(MeshSet_LIGHTNING4);
    LIME_FreeMeshSet(MeshSet_LIGHTNING5);
}


extern float FE_AspectRatioAdjust;      /* 0x000ff9c0 */
extern float FE_WidthScale;             /* 0x000ff9b8 */
extern float HUD_Scale;                 /* 0x000ff9c4 */
/* The symbol is `_UseLOWAssets`; the Ptr suffix was invented here and
 * made one variable look like two. */
extern long UseLOWAssets;               /* 0x0010df10 */
extern int  PortTextureQuality;         /* runtime/draw_gl.c, port only */


/* --------------------------------------------------------------- SetupFEScale
 *
 * armv7 0x00002d98, 184 bytes.  **Complete.**
 *
 *      aspect               = (float)w / (float)h
 *      FE_AspectRatioAdjust = 1.5f / aspect
 *      FE_WidthScale        = (float)(w / 480.0)
 *      FE_HeightScale       = (float)((h / 320.0) / FE_AspectRatioAdjust)
 *      FE_YOffset           = ((float)h - (float)h / FE_AspectRatioAdjust) * 0.5f
 *      HUD_Scale            = (FE_WidthScale >= 2.0f) ? 1.75f : 1.0f
 *      UseLOWAssets         = (w == 480)
 *
 * **480 by 320 is the reference layout**, and the two divisors are doubles, not
 * floats -- the widths and heights go through `vcvt.f64.s32` and `vdiv.f64`
 * before being narrowed back. That is a real difference in the last bits and it
 * is transcribed as written.
 *
 * `FE_AspectRatioAdjust` is 1.5 over the actual aspect, so it is 1.0 on a 3:2
 * screen -- exactly the 480x320 the layout was drawn for -- and departs from it
 * on anything else. FE_HeightScale divides by it and FE_YOffset centres what is
 * left, which is letterboxing done in the layout rather than in the projection.
 *
 * *UseLOWAssets is set by WIDTH alone, and only for exactly 480.** Not "480 or
 * less": a 320-wide device would get the high assets. That is what the code
 * says.
 *
 * HUD_Scale steps rather than scales: 1.0 below a 2x width and 1.75 at or above
 * it, so a Retina screen gets a bigger HUD in one jump and nothing in between.
 */
void SetupFEScale(void)
{
    int   w = limeScreenWidth;
    int   h = limeScreenHeight;
    float aspect = (float)w / (float)h;
    float adj;

    FE_AspectRatioAdjust = 1.5f / aspect;
    adj = FE_AspectRatioAdjust;

    FE_WidthScale  = (float)((double)w / 480.0);     /* double, then narrowed */
    FE_HeightScale = (float)(((double)h / 320.0) / (double)adj);
    FE_YOffset     = ((float)h - (float)h / adj) * 0.5f;

    HUD_Scale = (FE_WidthScale >= 2.0f) ? 1.75f : 1.0f;

    UseLOWAssets = (w == 480) ? 1 : 0;           /* exactly 480, not <= */

    /* Port, not in the binary: the port always runs at 480 wide, so the
     * launcher's texture quality (umk3.ini texture_quality=, draw_gl.c)
     * decides instead -- IPHONE keeps the _LOW sheets, IPAD and MAX load
     * the full ones a wider screen gets. */
    if (PortTextureQuality > 0)
        UseLOWAssets = 0;

    /* Port: wide menus, see FE_X. */
    PortFEExtraX = 0.0f;
    if (PortWideMenus && aspect > 1.51f) {
        float k = (float)h / 320.0f;

        FE_AspectRatioAdjust = 1.0f;
        FE_WidthScale  = k;
        FE_HeightScale = k;
        FE_YOffset     = 0.0f;
        HUD_Scale = (k >= 2.0f) ? 1.75f : 1.0f;
        PortFEExtraX = (float)w - 480.0f * k;
    }
}


#define CHARACTER_SLOTS 26

extern signed char CharacterAvailable[CHARACTER_SLOTS];  /* 0x0018ed5c */
extern int  ErmacUnlocked;              /* 0x000ff974 */
extern int  JadeUnlocked;               /* 0x000ff97c */
extern int  GameMode;                   /* slot -> 0x0014faa4 */
/* An ARRAY at 0x00101164, not a pointer slot: SetupLockedCharacters builds the
 * address PC-relative (`ldr r3, =0xfdfb6; add r3, pc`) and reads `[r3, #8]`
 * straight off it, one load. Ten words, up to _TreasureSelectTime at 0x0010118c,
 * all zero in __data. Declared `int *` it was a null pointer, and opening the
 * character select segfaulted on its first read. */
extern int  TreasureGained[10];         /* 0x00101164 */


/* ------------------------------------------------------- SetupLockedCharacters
 *
 * armv7 0x000031a4, 176 bytes.  **Complete.**
 *
 *      ErmacUnlocked = TreasureGained[2] != 0
 *      JadeUnlocked  = TreasureGained[3] != 0
 *      clear all 26 slots of CharacterAvailable
 *      if (GameMode == 2) { CharacterAvailable[1] = 2; return; }
 *      CharacterAvailable[0x18] = 1
 *      CharacterAvailable[0x19] = 1
 *      ... twenty-two more set to 2 ...
 *      if (ErmacUnlocked) CharacterAvailable[0x14] = 2
 *      if (JadeUnlocked)  CharacterAvailable[0x10] = 2
 *
 * **There are TWO availability values, not one.** Slots 0x18 and 0x19 get 1;
 * every other available slot gets 2. The 2 is built as `0x1a - 0x18` from the
 * loop counter the compiler already had, which is exactly the kind of thing
 * that reads as noise and is not: a port writing 1 everywhere collapses two
 * states into one.
 *
 * **GameMode 2 unlocks exactly one character**, slot 1, and nothing else -- not
 * even the two that get 1 in the normal path. Whatever mode 2 is, it is a
 * single-character mode.
 *
 * Ermac and Jade are gated on treasure slots 2 and 3, and their unlock flags are
 * recomputed here from TreasureGained rather than read from the save -- so the
 * save's own ErmacUnlocked and JadeUnlocked are outputs of this function, not
 * inputs to it.
 */
void SetupLockedCharacters(void)
{
    int i;

    ErmacUnlocked = (TreasureGained[2] != 0);
    JadeUnlocked  = (TreasureGained[3] != 0);

    for (i = 0; i < CHARACTER_SLOTS; i++)
        CharacterAvailable[i] = 0;

    if (GameMode == 2) {
        CharacterAvailable[1] = 2;      /* one character, and only one */
        return;
    }

    CharacterAvailable[0x19] = 1;       /* these two get 1 ... */
    CharacterAvailable[0x18] = 1;

    CharacterAvailable[0x01] = 2;       /* ... and everything else gets 2 */
    CharacterAvailable[0x05] = 2;
    CharacterAvailable[0x02] = 2;
    CharacterAvailable[0x0b] = 2;
    CharacterAvailable[0x12] = 2;
    CharacterAvailable[0x04] = 2;
    CharacterAvailable[0x0f] = 2;
    CharacterAvailable[0x0d] = 2;
    CharacterAvailable[0x03] = 2;

    if (ErmacUnlocked)
        CharacterAvailable[0x14] = 2;
    if (JadeUnlocked)
        CharacterAvailable[0x10] = 2;

    CharacterAvailable[0x00] = 2;
    CharacterAvailable[0x06] = 2;
    CharacterAvailable[0x09] = 2;
    CharacterAvailable[0x0c] = 2;
    CharacterAvailable[0x16] = 2;
    CharacterAvailable[0x0a] = 2;
    CharacterAvailable[0x15] = 2;
    CharacterAvailable[0x08] = 2;
    CharacterAvailable[0x11] = 2;
    CharacterAvailable[0x13] = 2;
    CharacterAvailable[0x07] = 2;
    CharacterAvailable[0x0e] = 2;
    CharacterAvailable[0x17] = 2;
}


extern float KodeSelectorParticle[10];  /* 0x000ff920 -- FLOATS. FE_Task_Treasure
                                         * reads them with `vldr`, compares against
                                         * 0 and 1 with `vcmp.f32` and advances them
                                         * by 0.05/limeFPSScaleFactor. The `= 0`
                                         * stores here do not tell the types apart. */
extern float KodeTime;                  /* 0x000ff964 */
extern int   KodeSuccess;               /* 0x000ff968 */


/* ----------------------------------------------------------- InitKodeScreen
 *
 * armv7 0x00003144, 92 bytes.  **Complete.**
 *
 * Clears both kode arrays, sets the timer and clears the success flag.
 *
 * **This settles the length of KodeSelector.** The declaration above says "ten
 * words as far as resetKodeSelector reaches", which was a floor, not a
 * measurement -- that function writes six of them. Here the loop runs the byte
 * cursor from 4 to 0x28, and with index 0 written before it that is exactly ten
 * words, for BOTH arrays. Two functions, opposite ends, same answer.
 *
 * The peeled first iteration is the same trick InitGameEvents uses: the cursor
 * doubles as the loop counter, so starting it at zero would cost a compare.
 *
 * `_KodeTime` is set to the literal 0x419ffdf4. As an integer that is
 * 1101332980 and means nothing; as a float it is 19.999001, which is a
 * twenty-second countdown a hair under the round number -- so it is a float
 * here. The exact bits are recorded because the value is odd enough that a port
 * writing a clean 20.0f would be making a decision, not transcribing one.
 */
void InitKodeScreen(void)
{
    int i;

    KodeSelectorParticle[0] = 0;
    KodeSelector[0]         = 0;

    for (i = 1; i < 10; i++) {
        KodeSelectorParticle[i] = 0;
        KodeSelector[i]         = 0;
    }

    KodeTime    = 19.999001f;           /* 0x419ffdf4 exactly */
    KodeSuccess = 0;
}


/* `_BUTTON_1X2_1D` 0x00100514 and `_BUTTON_1X2_2D` 0x00100528 -- two BUTTONNEW
 * records twenty bytes apart. DrawButtonNew takes one by reference. */
extern BUTTONNEW BUTTON_1X2_1D;
extern BUTTONNEW BUTTON_1X2_2D;


/* ---------------------------------------------------------- drawPage2x1Wide
 *
 * armv7 0x000074e8, 112 bytes.  **Complete.**
 *
 * Two full-width buttons stacked, both at x + 0xf0, at y + 0x3c and y + 0xa0.
 * Returns which one was pressed: 1 for the top, 2 for the bottom, 0 for
 * neither.
 *
 * **A press only counts while `FE_FadeAdd` is exactly zero.** Both returns are
 * gated on it, so every press that lands during a screen fade is discarded --
 * not queued, not deferred. FE_FadeAdd is the per-frame fade step the front end
 * sets to -0.033333335f when it starts fading out, and zero when it is done.
 *
 * That gate is the whole reason this returns anything at all, and a port that
 * drops it gets a menu that accepts input through its own transitions.
 */
int drawPage2x1Wide(int x, int y)
{
    int cx = x + 0xf0;
    int r  = 0;

    if (DrawButtonNew(&BUTTON_1X2_1D, cx, y + 0x3c, 1) && FE_FadeAdd == 0.0f)
        r = 1;

    if (DrawButtonNew(&BUTTON_1X2_2D, cx, y + 0xa0, 1) && FE_FadeAdd == 0.0f)
        r = 2;

    return r;
}


extern BUTTONNEW BUTTON_BOXLT;          /* 0x00100488 */
extern BUTTONNEW BUTTON_BOXLB;          /* 0x001004b0 */
extern BUTTONNEW BUTTON_BOXRB;          /* 0x001004c4 */

int limeCheckForUserMusic(void);


/* -------------------------------------------------- drawPage2x2BigForSettings
 *
 * armv7 0x00015578, 192 bytes.  **Complete.**
 *
 * The settings page buttons. Returns 1, 3 or 4 for the one pressed, 0 for none,
 * and every return is gated on `FE_FadeAdd == 0` the same way drawPage2x1Wide
 * gates its own.
 *
 *      BOXLT at (0x9c, 0x59)   -> 1
 *      BOXLB at (0x9c, 0xe0)   -> 3       only when there is no user music
 *      BOXRB at (0x145, 0xe0)  -> 4
 *
 * **`limeCheckForUserMusic()` decides which of the two bottom buttons exists.**
 * With the phone playing the user own music the BOXLB slot is skipped entirely
 * -- not drawn greyed, not drawn at all -- and only BOXRB appears. There is no
 * value 2: the layout has four slots and one of them is never used.
 *
 * ### It lies to the button it is about to draw
 *
 * Around the BOXRB call it saves `Settings[3]`, **writes zero over it**, draws,
 * and puts the saved value back:
 *
 *      saved = Settings[3];  Settings[3] = 0;
 *      DrawButtonNew(&BUTTON_BOXRB, ...)
 *      Settings[3] = saved;
 *
 * So that button is rendered as though the setting were off, whatever it really
 * is, and the real value is restored before anyone else can see it. Settings[3]
 * is the music volume index PlayFatalityVoice reads. A port that drops the
 * save/restore pair draws the right thing and corrupts the setting; a port that
 * drops the zeroing draws the wrong thing. Both halves have to survive.
 */
int drawPage2x2BigForSettings(void)
{
    int r = 0;
    int saved;

    if (DrawButtonNew(&BUTTON_BOXLT, 0x9c, 0x59, 1) && FE_FadeAdd == 0.0f)
        r = 1;

    if (!limeCheckForUserMusic()) {
        if (DrawButtonNew(&BUTTON_BOXLB, 0x9c, 0xe0, 1) && FE_FadeAdd == 0.0f)
            r = 3;
    }

    saved = Settings[3];
    Settings[3] = 0;                    /* drawn as though it were off */

    if (DrawButtonNew(&BUTTON_BOXRB, 0x145, 0xe0, 1) && FE_FadeAdd == 0.0f)
        r = 4;

    Settings[3] = saved;
    return r;
}


extern float FESlideOffset;             /* 0x000ff844 */
extern long  FESlideDir;                /* 0x000ff848, -1 / 0 / 1 */
extern long  FESlideNextTask;           /* 0x000ff84c */
extern float limeFPSScaleFactor;        /* 0x00171acc */



/* ---------------------------------------------------------- MaintainFESlide
 *
 * armv7 0x0000551c, 224 bytes.  **Complete.**
 *
 * Advances the front-end slide transition one frame. `FESlideDir` is a
 * three-state: 1 slides out, -1 slides back, anything else does nothing.
 *
 *      dir ==  1:  offset += 0.1 / limeFPSScaleFactor
 *                  if (offset >= 1.0f) {
 *                      offset = 1.0f
 *                      dir    = -1
 *                      FESlideNextTask == -1 ? PopFETask() : PushFETask(it)
 *                  }
 *
 *      dir == -1:  offset += -0.1 / limeFPSScaleFactor
 *                  if (!(offset > 0.0f)) offset = 0.0f
 *
 * **The step is 0.1 divided by the frame-rate scale, and it is computed in
 * DOUBLE precision** -- the offset is widened with `vcvt.f64.f32`, the divide
 * and add are `.f64`, and only the result is narrowed back. So the slide takes
 * ten ticks at a scale of 1.0, and at any other scale it takes whatever keeps
 * the wall-clock duration the same. This is one of the few places in the tree
 * that is already frame-rate independent, so a 60 fps port must not "fix" it.
 *
 * **How long that is in SECONDS is not established from the binary.** The tick
 * rate is: `lime.m` holds one `1.0/60.0` double and the binary has
 * `setAnimationInterval:` to pass it to, so the game ran at 60 Hz and ten ticks
 * is a sixth of a second each way, a third for the round trip. But what
 * `limeFPSScaleFactor` HOLDS at run time is set by a writer in `lime.m` --
 * Objective-C, outside the decompiled set -- and the only two places its
 * address appears in the entire binary are pointer slots, so nothing here pins
 * it down. `runtime/lime_menu.c` fixes it at 1.0 by decision, not measurement,
 * and says so. An earlier version of this note said "at 30 fps", which was a
 * guess at that value dressed as a fact.
 *
 * The two literals are exact: +0.1 at 0x55d0 and -0.1 at 0x55d8, separate pool
 * entries, neither derived from the other by negation at run time. Re-read
 * against the disassembly on 2026-09-04: the divide really is `vdiv.f64`, the
 * outward test is `vcmpe` then `blt` so it is `>= 1.0f`, and the return test is
 * `vcmpe #0` then `bhi` so it is the strict `> 0` written below.
 *
 * The task switch happens at the far end of the slide-out, not at the start:
 * the screen is fully covered before the new task is pushed, and `dir` is set
 * to -1 in the same breath so the next frame begins sliding back.
 *
 * **The negative test is `> 0`, not `>= 0`.** So an offset of exactly zero is
 * rewritten with zero -- harmless -- and the branch that skips the clamp is
 * taken only for a strictly positive value.
 */
void MaintainFESlide(void)
{
    if (FESlideDir == -1) {
        FESlideOffset = (float)((double)FESlideOffset
                                + -0.1 / (double)limeFPSScaleFactor);
        if (!(FESlideOffset > 0.0f))
            FESlideOffset = 0.0f;
        return;
    }

    if (FESlideDir != 1)
        return;

    FESlideOffset = (float)((double)FESlideOffset
                            + 0.1 / (double)limeFPSScaleFactor);

    if (FESlideOffset >= 1.0f) {
        FESlideOffset = 1.0f;
        FESlideDir    = -1;

        if (FESlideNextTask == -1)
            PopFETask();
        else
            PushFETask((int)FESlideNextTask);
    }
}


/* `_TowerRand` -- 0x001014d0, **four rows of 22** entries: the index is
 * `22 * row + column`, the column walks by +/-1 and wraps between 0 and 0x15.
 *
 * `_OpponentTowerList` -- 0x0014fcb4 through a pointer slot, **44 bytes** a
 * row: eleven words. */
#define TOWERRAND_ROW     22
#define TOWERLIST_STRIDE  44

extern long  TowerRand[];               /* 0x001014d0 */
extern long  OpponentTowerList[];         /* pointer slot -> 0x0014fcb4 */

long limeRand(void);
void Write_Tower(void);


/* -------------------------------------------------------------- PopulateTower
 *
 * armv7 0x0000a5cc, 228 bytes.  **Complete.**
 *
 * Builds the four arcade ladders. Each row of `_OpponentTowerList` holds eleven
 * opponents and the rows are filled with **6, 7, 8 and 9 random ones
 * respectively, followed always by characters 24 and 25**:
 *
 *      row 0:  6 random, then 24, 25       (words 0..5, 6, 7)
 *      row 1:  7 random, then 24, 25       (words 0..6, 7, 8)
 *      row 2:  8 random, then 24, 25
 *      row 3:  9 random, then 24, 25       (words 0..8, 9, 10 -- the row is full)
 *
 * The last row uses all eleven words exactly, which is where the 44-byte stride
 * comes from. The two fixed opponents are written after the loop, at four
 * offsets that look unrelated until you line them up against each row length:
 * 0x18, 0x48, 0x78, 0xa8 are word 6 of row 0, word 7 of row 1, word 8 of row 2
 * and word 9 of row 3.
 *
 * **So the last two fights of every ladder are always the same two characters,
 * and they are never drawn from the random pool.**
 *
 * ### How the random ones are picked
 *
 * Not by rolling once per slot. One `limeRand()` picks a starting column
 * (`& 7`), another picks a direction (+1 or -1), and the row then WALKS the
 * TowerRand table from there, wrapping between column 0 and column 0x15. The
 * table row advances by one per ladder, `(row + 1) & 3`, from a start that is
 * itself `limeRand() & 3`.
 *
 * That means a ladder is a contiguous run through a hand-authored table, read
 * forwards or backwards -- not a random draw. Whatever ordering constraints the
 * designers put in TowerRand survive, which is the whole point and is lost
 * immediately by a port that "simplifies" this to picking each slot at random.
 *
 * The direction is re-rolled per ladder; the starting column is not -- `r6`
 * holds one `limeRand()` result reused across all four rows, masked to 3 bits
 * each time. It prints `populating tower!` once and calls `Write_Tower` at the
 * end, so the result is persisted.
 */
void PopulateTower(void)
{
    long row = limeRand() & 3;          /* the TowerRand row to start from */
    long seed;
    long ladder;

    puts("populating tower!");

    for (ladder = 6; ladder != 10; ladder++) {
        long *dst = OpponentTowerList + (ladder - 6) * (TOWERLIST_STRIDE / 4);
        long step, col, i;

        seed = limeRand();
        step = (limeRand() & 1) ? -1 : 1;
        col  = seed & 7;

        for (i = 0; i < ladder; i++) {
            dst[i] = TowerRand[row * TOWERRAND_ROW + col];

            col += step;
            if (col < 0)
                col = 0x15;             /* wrap at the bottom */
            else if (col > 0x15)
                col = 0;                /* and at the top */
        }

        row = (row + 1) & 3;
    }

    /* The two fixed opponents, one word past each ladder random run. */
    OpponentTowerList[0x18 / 4] = 24;
    OpponentTowerList[0x48 / 4] = 24;
    OpponentTowerList[0x78 / 4] = 24;
    OpponentTowerList[0xa8 / 4] = 24;
    OpponentTowerList[0x1c / 4] = 25;
    OpponentTowerList[0x4c / 4] = 25;
    OpponentTowerList[0x7c / 4] = 25;
    OpponentTowerList[0xac / 4] = 25;

    Write_Tower();
}


/* `_Stats` -- 0x00183c84. Five words are reached from here:
 *
 *      +0x00  best win streak (a running maximum)
 *      +0x04  wins            single player
 *      +0x08  losses          single player
 *      +0x0c  wins            human vs human
 *      +0x10  losses          human vs human
 */
/* `_Stats` is already declared above as char[0x98]; these are its first five
 * words. */
#define STATW(n)  (((long *)Stats)[(n) / 4])

extern long Health[];                   /* 0x0014fa64, one per player */
extern long Player1Wins;                /* 0x0014e204 */
extern long winStreak;                  /* 0x0014e1a8 */

int  isParent(void);
void Write_Stats(void);


/* ------------------------------------------------------------------ UpdateStats
 *
 * armv7 0x0001272c, 260 bytes.  **Complete.**
 *
 * Books the result of a match. `GameMode` picks which pair of counters moves:
 *
 *      GameMode == 6   nothing is counted, Write_Stats runs anyway
 *      GameMode == 1   the human-vs-human pair, +0x0c and +0x10
 *      anything else   the single-player pair, +0x04 and +0x08
 *
 * ### Each side judges the match by the OTHER player health
 *
 * In the human-vs-human case it asks `isParent()` and then reads a different
 * slot of `_Health` depending on the answer:
 *
 *      parent      -> Health[1] == 0  ->  "wins"
 *      not parent  -> Health[0] == 0  ->  "wins"
 *
 * So the parent checks the child health and the child checks the parent, and
 * both arrive at the same verdict from their own copy of the state. Reading it
 * as "check my own health" gets the sign backwards on one of the two devices,
 * which is exactly the sort of thing that only shows up in a real two-device
 * test.
 *
 * It prints `wins` or `loss` on the way through -- both survive in retail.
 *
 * The single-player path uses `Player1Wins` instead, and then keeps the best
 * streak with `if (Stats[0] <= winStreak) Stats[0] = winStreak`. **The
 * comparison is `<=`, so an equal streak is rewritten with itself** rather than
 * skipped. Harmless, and transcribed as written.
 *
 * Every path ends in Write_Stats, including GameMode 6 which changed nothing.
 */
int rb_local_p1(void);                  /* runtime/rollback.c, port */

void UpdateStats(void)
{
    if (GameMode == 1) {
        /* port: rb_local_p1 for isParent -- this machine's side, the
         * host's unless HOST ADVANTAGE OFF drew it to the right */
        if (rb_local_p1()) {
            puts("increasing human wins/loss - parent");
            if (Health[1] == 0) {
                puts("wins");
                STATW(0x0c)++;
            } else {
                puts("loss");
                STATW(0x10)++;
            }
        } else {
            if (Health[0] == 0) {
                puts("wins");
                STATW(0x0c)++;
            } else {
                puts("loss");
                STATW(0x10)++;
            }
        }
        Write_Stats();
        return;
    }

    if (GameMode != 6) {
        if (Player1Wins != 0)
            STATW(0x04)++;
        else
            STATW(0x08)++;

        if (STATW(0) <= winStreak)
            STATW(0) = winStreak;
    }

    Write_Stats();
}


extern float VSWait;                    /* 0x000ff9a0 -- a FLOAT: FE_Task_VS_Screen
                                         * compares it against 30.0 with `vcmpe.f32`
                                         * and advances it by `1.0 / limeFPSScaleFactor`.
                                         * The two `VSWait = 0` sites do not tell the
                                         * two types apart; a real read does. */
extern float VSScroll;                  /* 0x000ff9a4 */
extern long  TowerState;                /* 0x000ff9ac */
extern long  Character1;                /* 0x000ff988 */
extern long  Character2;                /* 0x000ff98c */
extern long  Character2Override;        /* 0x00101798 */
/* `VSAssetsLoaded`, `GameStarted`, `Destiny` and `Stage` are declared above. */


/* --------------------------------------------------- FE_Task_VS_Screen_Init
 *
 * armv7 0x00004d38, 272 bytes.  **Complete.**
 *
 * Sets up the versus screen and, in the process, decides who player two is.
 *
 *      VSWait   = 0
 *      VSScroll = 256.0f
 *
 *      GameMode == 1  ->  nothing else; multiplayer picks its own opponent
 *      otherwise      ->  GameStarted = 1, TowerState = -1, then:
 *
 *          GameMode == 4   Character2 = TowerRand[|limeRand()| % 22]
 *          otherwise       Character2 = OpponentTowerList[Destiny * 11 + Stage]
 *                          and if GameMode == 2, Character2 = Character1
 *
 *      Character2Override = -1
 *      VSAssetsLoaded     = 1
 *
 * ### It confirms the tower list layout from the reading side
 *
 * `OpponentTowerList[Destiny * 11 + Stage]` -- **eleven words a row**, which is
 * exactly the 44-byte stride `PopulateTower` writes with. One function fills
 * the table, this one reads it, and they agree without either saying so.
 * `Destiny` is the ladder and `Stage` is how far up it the player is.
 *
 * `GameMode == 4` bypasses the ladder entirely and takes a random entry from
 * the first 22 of `_TowerRand` -- the same table `PopulateTower` walks, read
 * flat here rather than by row.
 *
 * The modulus is a reciprocal multiply: magic `0x2e8ba2e9`, `smull`, `asr #2`.
 * Worked out numerically rather than assumed, that is **22** -- and 22 is the
 * TowerRand row width. The absolute value is taken first, so a negative
 * `limeRand()` cannot index backwards.
 *
 * `GameMode == 2` is the mirror match: player two is set to player one AFTER
 * the ladder lookup has already chosen someone, overwriting it.
 *
 * `VSScroll` starts at 256.0 and `Character2Override` at -1, the same "nobody"
 * sentinel used elsewhere in this tree.
 */
void FE_Task_VS_Screen_Init(void)
{
    VSWait   = 0;
    VSScroll = 256.0f;

    if (GameMode != 1) {
        GameStarted = 1;
        TowerState   = -1;

        if (GameMode == 4) {
            long r = limeRand();
            if (r < 0)
                r = -r;
            Character2 = TowerRand[r % 22];
        } else {
            Character2 = OpponentTowerList[Destiny * 11 + Stage];
            if (GameMode == 2)
                Character2 = Character1;    /* the mirror match */
        }
    }

    Character2Override = -1;
    VSAssetsLoaded     = 1;
}


void limeFillRect(float x, float y, float w, float h,
                  float r, float g, float b, float a);


/* ------------------------------------------ DrawGreenHighlight / DrawRedHighlight
 *
 * armv7 0x0000359c and 0x00003704, 360 bytes each.  **Both complete.**
 *
 * A hollow rectangle -- four filled bars making an outline `thick` pixels wide:
 *
 *      (x,             y,             w,     thick)     top
 *      (x,             y + h - thick, w,     thick)     bottom
 *      (x,             y,             thick, h    )     left
 *      (x + w - thick, y,             thick, h    )     right
 *
 * Every coordinate goes through `FE_X` / `FE_Y` / `FE_W` / `FE_H`, so the bars
 * scale with the front end rather than being in device pixels. The corners are
 * covered twice -- the top and bottom bars span the full width and the side
 * bars span the full height -- which is invisible at alpha 1 and would not be
 * if either were translucent.
 *
 * **The two functions are identical apart from one colour**: green is
 * `(0, 1, 0, 1)` and red is `(1, 0, 0, 1)`. The compiler emitted two full
 * copies rather than sharing a body, 720 bytes for what is one function and a
 * parameter. They are written here as one static helper and two wrappers,
 * which is a readability choice and not a claim about the original.
 *
 * `h` arrives in r3 and `thick` is the only stack argument.
 */
/* Port, not in the binary: on a wide surface FE_X moves each edge by where
 * that edge is, so a box near the right edge split apart -- the left bar
 * half the extra width, the right bar all of it. Every edge moves by where the
 * box's centre is instead, as DrawButtonNew does. Identical to FE_X when
 * PortFEExtraX is 0. */
static float Highlight_X(float v, float cx)
{
    if (PortFEExtraX > 0.0f)
        return (float)FE_X(cx) + (v - cx) * FE_WidthScale;
    return (float)FE_X(v);
}

static void DrawHighlight(int x, int y, int w, int h, int thick,
                          float r, float g, float b)
{
    float cx = (float)x + (float)w * 0.5f;

    /* Port, not in the binary: the bars half as thick (the binary's 11
     * looked too heavy on a monitor, Mary), never under 3 */
    thick = thick / 2 > 3 ? thick / 2 : (thick < 3 ? thick : 3);

    limeFillRect(Highlight_X((float)x, cx), (float)FE_Y((float)y),
                 (float)FE_W((float)w), (float)FE_H((float)thick),
                 r, g, b, 1.0f);

    limeFillRect(Highlight_X((float)x, cx), (float)FE_Y((float)(h + y - thick)),
                 (float)FE_W((float)w), (float)FE_H((float)thick),
                 r, g, b, 1.0f);

    limeFillRect(Highlight_X((float)x, cx), (float)FE_Y((float)y),
                 (float)FE_W((float)thick), (float)FE_H((float)h),
                 r, g, b, 1.0f);

    limeFillRect(Highlight_X((float)(w + x - thick), cx), (float)FE_Y((float)y),
                 (float)FE_W((float)thick), (float)FE_H((float)h),
                 r, g, b, 1.0f);
}

void DrawGreenHighlight(int x, int y, int w, int h, int thick)
{
    DrawHighlight(x, y, w, h, thick, 0.0f, 1.0f, 0.0f);
}

void DrawRedHighlight(int x, int y, int w, int h, int thick)
{
    DrawHighlight(x, y, w, h, thick, 1.0f, 0.0f, 0.0f);
}


extern float FE_WidthScale;             /* 0x000ff9b8 */
extern float FE_HeightScale;            /* 0x000ff9bc */
/* The font STRUCT, not a pointer to one: GameCode.c fills it with
 * `limeCreateFONT(..., &GameFont, ...)`. Incomplete on purpose -- nothing
 * here reads a field, it only hands the font to lime, and the body lives
 * with the code that fills it. Declared `void *`, every draw call passed
 * the struct's first eight bytes as the font pointer. */
typedef struct GAMEFONT GAMEFONT;
extern GAMEFONT GameFont;               /* 0x001abb98 */
/* `limeScreenWidth` and `limeScreenHeight` are declared above, in the
 * pointer-slot spelling this file uses throughout. */

void limeDrawFONT(void *font, const char *text, float x, float y,
                  long align, float scale, const float *colour);
int  snprintf(char *buf, size_t n, const char *fmt, ...);


/* ---------------------------------------- FE_DrawLeaderBoardEntriesCallback
 *
 * armv7 0x00013d2c, 320 bytes.  **Complete.**
 *
 * Draws one leaderboard row: the rank and name on the left, the score on the
 * right, both in **red** -- the static colour constant is `(1, 0, 0, 1)`.
 *
 *      snprintf(buf, 64, "%d. %s", offset + rank, name)
 *      limeDrawFONT(GameFont, buf, 60, y, 0, FE_WidthScale, red)
 *
 *      snprintf(buf, 64, "%d", score)
 *      limeDrawFONT(GameFont, buf, limeScreenWidth - 60 * FE_WidthScale,
 *                   y, 2, FE_WidthScale, red)
 *
 * ### Both edges are inset by the same 60, from opposite directions
 *
 * The left column sits at a bare `60` and the right at
 * `limeScreenWidth + FE_WidthScale * -60`. The two constants are separate pool
 * entries, +60 and -60, not one negated at run time. **Only the right one is
 * scaled**: the left x is passed as a raw 60 with no `FE_WidthScale` anywhere
 * near it, so the two margins stop matching as soon as the scale is not 1.
 * Transcribed as written -- it is the kind of asymmetry that looks like a
 * transcription slip and is not.
 *
 * The alignment argument differs too: 0 for the left column, **2** for the
 * right, which is what makes the score right-justified against its edge.
 *
 * ### The row y
 *
 *      y = screenHeight / 2 + 10 + FE_HeightScale * -80
 *            + FE_HeightScale * (rank * 16)
 *
 * so rows are 16 units apart before scaling, starting 80 above the midpoint
 * plus ten. The `/ 2` is the signed halving the compiler emits
 * (`r3 + (r3 >>> 31)` then `asr #1`), transcribed rather than written `/ 2`.
 *
 * The whole body is skipped when the fourth argument is zero, and the colour
 * block is still copied to the stack first either way.
 *
 * The scratch buffer is 64 bytes and `snprintf` is bounded -- unlike the
 * `sprintf` elsewhere in this tree.
 */
void FE_DrawLeaderBoardEntriesCallback(int rank, int offset, const char *name,
                                       int show, int unused, int score)
{
    float colour[4];
    char buf[64];
    float y;

    colour[0] = 1.0f;                   /* C.550 -- red, opaque */
    colour[1] = 0.0f;
    colour[2] = 0.0f;
    colour[3] = 1.0f;

    (void)unused;

    if (show == 0)
        return;

    y = (float)(limeScreenHeight / 2 + 10)
        + FE_HeightScale * -80.0f
        + FE_HeightScale * (float)(rank * 16);

    snprintf(buf, sizeof buf, "%d. %s", offset + rank, name);
    limeDrawFONT(&GameFont, buf, 60.0f, (float)(long)y, 0,
                 FE_WidthScale, colour);

    snprintf(buf, sizeof buf, "%d", score);
    limeDrawFONT(&GameFont, buf,
                 (float)limeScreenWidth + FE_WidthScale * -60.0f,
                 (float)(long)y, 2, FE_WidthScale, colour);
}


/* `_ButtonSplitText2` -- 0x00184f30, **256 bytes a line**: the index is
 * `line << 8`. */
#define SPLITTEXT_STRIDE  256

extern char ButtonSplitText2[];         /* 0x00184f30 */

char *limeUC(const char *s);
/* Returns a FLOAT. `FE_Task_VS_Screen` does `vmov s10, r0` on the result and
 * multiplies it as a float with no `vcvt` -- and decomp/lime/limeFont.c, which
 * has the body, declares it `float` too. The `(float)` casts at the call sites
 * below are now no-ops, and are left alone. */
float limeGetStringWidth(void *font, const char *text);
long  CreateWrappedTextArrays(const char *text, char *out, long *lines,
                              long maxWidth, void *font, float scale);


/* --------------------------------------------------------- DrawOptionAsText
 *
 * armv7 0x0000dd50, 352 bytes.  **Complete.**
 *
 * Wraps a string into `_ButtonSplitText2` and draws each line, 20 units apart,
 * vertically centred on the block:
 *
 *      CreateWrappedTextArrays(text, ButtonSplitText2, &lines, maxWidth,
 *                              GameFont, scale * FE_WidthScale)
 *
 *      for each line:
 *          y = centre - (lines * 10 - 10) + lineOffset
 *          limeDrawFONT(GameFont, limeUC(line), FE_X(x), FE_Y(y),
 *                       1, scale * FE_WidthScale, colour)
 *          lineOffset += 20
 *
 * `lines * 10 - 10` is half of `(lines - 1) * 20`, so the block straddles the
 * centre rather than starting at it. Zero lines draws nothing and returns 0.
 *
 * ### The line offset is an integer parked in a float register
 *
 * `s18` is stepped with `vmov` to a core register, `adds #0x14`, and `vmov`
 * back -- never with `vadd.f32` -- then read out with `vcvt.f32.s32`. It holds
 * an INT bit pattern the whole time. Anyone reading the FP register list would
 * take it for a float accumulator and be wrong by a factor of 10^38.
 *
 * ### Three limeUC calls per line, for a result that is discarded
 *
 * Each iteration calls `limeUC` and `limeGetStringWidth` once to draw, once to
 * compare the scaled width against the widest seen, and **once more inside the
 * branch to recompute the value it just compared**. The running maximum ends up
 * in `s22` and `s22` is never read: the function returns a constant 0.
 *
 * That matters beyond being wasteful. `limeUC` advances the sixteen-buffer ring
 * on every call, so **six lines exhaust it** and the earliest buffers are
 * overwritten while the function is still running. It survives because each
 * buffer is used immediately and never held -- but any port that starts holding
 * a `limeUC` result across the loop breaks here first, and the redundant calls
 * are the reason the margin is only six lines instead of sixteen.
 *
 * Transcribed with all three calls. Collapsing them is safe today and removes
 * the only evidence of how tight that ring is.
 */
/* All four of x, y and scale arrive as FLOATS -- `vmov s20, r2` and
 * `vmov s16, r3` in the prologue, no `vcvt` anywhere. The parameters were
 * named and typed `int x, float scale, int centre` here, which had the y
 * position under the name `scale` and the scale under the name `centre`.
 * Corrected against the call sites in UpdateInGamePauseMenu, which pass
 * 384.0f, 48.0f and 1.25f. */
long DrawOptionAsText(const char *text, float x, float y, float scale,
                      const float *colour, float maxWidth)
{
    long lines = 0;
    long i;
    long lineOffset;                    /* an int, in s18 */
    float widest = 0.0f;                /* s22 -- computed and never read */

    CreateWrappedTextArrays(text, ButtonSplitText2, &lines, (long)maxWidth,
                            &GameFont, scale * FE_WidthScale);

    if (lines <= 0)
        return 0;

    lineOffset = 0;
    for (i = 0; i < lines; i++) {
        char *line = &ButtonSplitText2[i * SPLITTEXT_STRIDE];
        float py = y - (float)(lines * 10 - 10) + (float)lineOffset;
        float w;

        limeDrawFONT(&GameFont, limeUC(line),
                     FE_X(x), FE_Y(py),
                     1, scale * FE_WidthScale, colour);

        w = (float)limeGetStringWidth(&GameFont, limeUC(line))
            * FE_WidthScale * scale;

        if (w > widest)                 /* recomputed inside the branch */
            widest = (float)limeGetStringWidth(&GameFont, limeUC(line))
                     * FE_WidthScale * scale;

        lineOffset += 0x14;             /* 20, added as an integer */
    }

    return 0;
}


extern float  limeTouchScreenX[];        /* 0x00171af4, four slots */
extern float  limeTouchScreenY[];         /* pointer slot */
extern float  limeLastTouchScreenX[];     /* pointer slot */
extern float  limeLastTouchScreenY[];     /* pointer slot */
extern long  SFXHandle[];               /* 0x001ab99c -- an ARRAY of sound handles.
                                         * Every site reaches it as `ldr r3,[slot]`
                                         * then `ldr r0,[r3,#0x68]`: the slot holds
                                         * the ADDRESS of the array, so declaring it
                                         * `long *` dereferenced once too many. */
extern float MusicVol[];                /* 0x000ff830 -- an ARRAY, same correction:
                                         * `add r1,pc` puts the array address in r1
                                         * and the volume is `[r1 + idx*4]`. */

void limePlaySound(long id, float vol, float pan, long flags);


/* ---------------------------------------------------------------- TouchAreaWH
 *
 * armv7 0x0000562c, 428 bytes.  **Complete.**
 *
 * Hit-tests a rectangle against the touch screen and returns **which kind of
 * touch it is**, not a boolean:
 *
 *      2   a finger is down inside the rectangle right now
 *      1   a finger was just LIFTED inside it
 *      0   neither
 *
 * The rectangle is `FE_X(x)`, `FE_Y(y)`, `FE_W(w)`, `FE_H(h)` -- all four
 * scaled, unlike the leaderboard's left margin.
 *
 * ### Only touch slot zero
 *
 * `limeTouchScreenX[0]` and nothing else. `CheckLeftDial` scans all ten slots;
 * this looks at one. So a second finger anywhere on the screen cannot press a
 * button, and the front end is single-touch by construction rather than by
 * policy.
 *
 * ### The release test uses a different pair of globals
 *
 * A live touch is `limeTouchScreenX/Y`; `-1.0f` there means nothing is down,
 * and only then does it consult `limeLastTouchScreenX/Y` -- where the finger
 * was when it lifted. So the "1" result is genuinely a release event, and it
 * fires exactly once per lift because the live array has already gone to -1.
 *
 * **The click sound plays only on that path.** `limePlaySound(SFXHandle[0x1a],
 * MusicVol[Settings[3]] / 100.0f, 1.0f, 0)`, gated on `Settings[3]` -- the same
 * volume table and the same /100 that `RunGameEvents` uses for the hit sound.
 * A button held down is silent; releasing it clicks.
 *
 * The bounds tests are `>=` on the near edges and `>` on the far ones, so the
 * rectangle is half-open and two abutting buttons cannot both claim a pixel.
 */
long TouchAreaWH(int x, int y, int w, int h)
{
    float tx = limeTouchScreenX[0];
    float x0 = (float)FE_X((float)x);
    long r = 0;

    PortNavTarget(x0, (float)FE_Y((float)y), (float)FE_W((float)w),
                  (float)FE_H((float)h),
                  PortNavAreaKind ? PortNavAreaKind
                  : !PortNavTab ? 3 : PortNavTabN++ == PortNavTabSelf ? 5 : 2);

    if (tx >= x0
        && tx <= x0 + (float)FE_W((float)w)) {
        float ty = limeTouchScreenY[0];
        float y0 = (float)FE_Y((float)y);

        if (ty >= y0 && ty <= y0 + (float)FE_H((float)h))
            r = 2;                      /* held down inside */
    }

    if (tx != -1.0f)
        return r;                       /* a live touch: nothing more to say */

    /* nothing is down -- was the last one released in here? */
    {
        float lx = limeLastTouchScreenX[0];
        float ly;
        float y0;

        if (x0 > lx)
            return r;
        if (lx > x0 + (float)FE_W((float)w))
            return r;

        ly = limeLastTouchScreenY[0];
        y0 = (float)FE_Y((float)y);

        if (ly < y0)
            return r;
        if (ly > y0 + (float)FE_H((float)h))
            return r;

        r++;                            /* 0 -> 1, the release */

        if (Settings[3] != 0)
            limePlaySound(SFXHandle[0x68 / 4],
                          MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
    }

    return r;
}


float limeGetStringWidthUCNoHeader(void *font, const char *text);


/* ---------------------------------------------------- CreateWrappedTextArrays
 *
 * armv7 0x00003338, 612 bytes.  **Complete.**
 *
 * The word wrapper. Splits `text` into fixed 256-byte lines in `out` and
 * reports how many it produced. **The 256-byte stride is the same one
 * `DrawOptionAsText` walks `ButtonSplitText2` with** -- two functions, one
 * layout.
 *
 * It handles two encodings and picks between them by looking at the first byte:
 * `0xFF` followed by `0xFE` is the UTF-16LE BOM that `limeUC` writes and
 * `LoadTextData` bakes into every shipped string; anything else is bytes.
 *
 * ### Width is measured one character at a time, not per line
 *
 *      w = limeGetStringWidth(font, &line[col])      <- from HERE to the NUL
 *      total += w * scale
 *      if (total > maxWidth) break the line
 *
 * The measured slice starts at the character just written and the terminator
 * was written immediately after it, so each call measures exactly one glyph and
 * the total is accumulated. Measuring the whole line each pass would be
 * quadratic; this is linear, and it is why `total` is reset rather than
 * recomputed after a break.
 *
 * The UTF-16 branch uses **`limeGetStringWidthUCNoHeader`** -- the variant that
 * does not expect a BOM -- because the slice it hands over starts mid-string
 * and has no header of its own.
 *
 * ### Where it is allowed to break
 *
 * A break position is remembered when either:
 *
 *      the character is `' '` or `'|'`            (ASCII, or UTF-16 high byte 0)
 *      the UTF-16 high byte is above 0x4d
 *
 * The second is the interesting one. High bytes above 0x4d are the CJK and
 * Hangul blocks, and there **any** character is a legal break point -- which is
 * correct for languages that do not put spaces between words, and is the whole
 * reason the test is on the high byte rather than on the character. Latin text
 * still breaks only at spaces and pipes.
 *
 * `'|'` is also a hard break: on hitting one the line is cut there whether or
 * not it was full.
 *
 * ### Line count
 *
 * `*lines` ends at `lastLineIndex + 1`, and **an empty string reports 1**, not
 * 0 -- the increment happens on every exit path. A caller that loops
 * `for (i = 0; i < lines; i++)` therefore always draws at least one line, which
 * for an empty string is an empty one.
 */
long CreateWrappedTextArrays(const char *text, char *out, long *lines,
                             long maxWidth, void *font, float scale)
{
    long line = 0;
    long col = 0;
    long i;
    long breakAt = -1;                  /* index in `text` */
    long breakCol = 0;                  /* column in the current line */
    float total = 0.0f;
    int utf16;

    *lines = 0;

    if (text[0] == 0) {
        *lines = 1;                     /* empty still counts as one line */
        return 0;
    }

    utf16 = ((unsigned char)text[0] == 0xFF
             && (signed char)text[1] == (signed char)0xFE);

    if (!utf16) {
        for (i = 0; text[i] != 0; ) {
            char *dst = &out[line * 256];
            char ch;

            dst[col] = text[i];
            dst[col + 1] = 0;
            ch = dst[col];

            if (ch == '|' || ch == ' ') {
                breakAt  = i;
                breakCol = col;
            }

            total += (float)limeGetStringWidth(font, &dst[col]) * scale;

            if (total > (float)maxWidth) {
                out[line * 256 + breakCol] = 0;
                i    = breakAt + 1;
                col  = 0;
                line++;
                total = 0.0f;
                continue;
            }

            if (dst[col] == '|') {      /* a hard break */
                out[line * 256 + breakCol] = 0;
                i    = breakAt + 1;
                col  = 0;
                line++;
                total = 0.0f;
                continue;
            }

            i++;
            col++;
        }
    } else {
        const char *s = text + 1;       /* past the 0xFF; units are read at s+k */

        /* The string ends at a 16-bit NUL: both bytes zero (0x352c reads
         * the low byte, 0x3478 the high one only when the low is 0). Every
         * Latin character has a zero high byte, so stopping on that alone
         * ended every label after its first letter -- ARCADE drew as
         * nothing. */
        for (i = 2; text[i] != 0 || s[i] != 0; ) {
            char *dst = &out[line * 256];
            long hi;

            dst[col]     = text[i];     /* the low byte  */
            dst[col + 1] = s[i];        /* and the high  */
            dst[col + 2] = 0;           /* 16-bit terminator */
            dst[col + 3] = 0;

            hi = (signed char)dst[col + 1];

            if ((signed char)dst[col] == '|' || (signed char)dst[col] == ' ') {
                if (hi == 0) {
                    breakAt  = i;
                    breakCol = col;
                } else if (hi > 0x4d) {
                    breakAt  = i;
                    breakCol = col;
                }
            } else if (hi > 0x4d) {     /* CJK: break anywhere */
                breakAt  = i;
                breakCol = col;
            }

            total += (float)limeGetStringWidthUCNoHeader(font, &dst[col])
                     * scale;

            if (total > (float)maxWidth
                || ((signed char)dst[col] == '|' && dst[col + 1] == 0)) {
                if (breakAt != -1) {
                    out[line * 256 + breakCol]     = 0;
                    out[line * 256 + breakCol + 1] = 0;
                    i = ((signed char)s[breakAt] <= 0x4d)
                        ? breakAt : breakAt - 2;
                }
                line++;
                breakAt = -1;
                col   = 0;
                total = 0.0f;
                /* `b 0x3528`: the break shares the loop's step. So a space
                 * break resumes AFTER the space, a CJK break ON the breaking
                 * character, and with no break point the character that
                 * overflowed stays where it was written and the next one
                 * starts the new line. */
                i += 2;
                continue;
            }

            i   += 2;
            col += 2;
        }
    }

    *lines = line + 1;
    return 0;
}


extern long  mpLobbyCurrentPage;        /* 0x000ff8e0 */
extern void **FEBackground;             /* pointer slot */
extern float  col[];                      /* pointer slot -> 0x0014fa00 */
extern float  fontcol[];                  /* pointer slot */
typedef struct TEXTURE TEXTURE;

void limeDrawSprite(TEXTURE *tex, float x, float y, float w, float h,
                    float u0, float v0, float u1, float v1,
                    const float *colour);

const char *GameText(long id);
void PopFETaskDeferredSelected(long task);


/* --------------------------------------------- FE_Task_Multiplayer_Disconnected
 *
 * armv7 0x00007344, 420 bytes.  **Complete.**
 *
 * The "connection lost" screen. Clears `_mpLobbyCurrentPage`, draws the
 * front-end backdrop full-screen, the message, and one button.
 *
 *      limeDrawSprite(*FEBackground, 0, 0, screenW, screenH,
 *                     0, 0.0234375f, 1.0f, 0.703125f, col)
 *
 * The V pair is 3/128 to 90/128 -- another inset window into a texture larger
 * than the part shown, the same shape `Task_LoadSplashScreen` uses.
 *
 * The message is `GameText(0xc4)` centred on the screen midpoint minus 20; the
 * halving is the signed `(w + (w >>> 31)) >> 1` the compiler emits, transcribed
 * rather than written `/ 2`.
 *
 * ### The two arms of the button test are the same draw
 *
 * `DrawButtonNew(&BUTTON_1X3_3, 0xed, 0xe6, 1)` gates on the usual
 * `FE_FadeAdd == 0`, and **both outcomes draw the identical label** --
 * `GameText(0xc3)` at `FE_X(235)`, `FE_Y(222)`, same font, same colour, same
 * scale. The only difference is what happens after: the pressed path
 * additionally does
 *
 *      GameMode = 0
 *      PopFETaskDeferredSelected(0x29a)
 *
 * So the label is drawn either way and the compiler emitted two full copies of
 * the call rather than sharing it. Transcribed as one draw plus the tail,
 * because writing it twice would suggest a difference that is not there.
 *
 * `0x29a` is 666 -- the task id to return to.
 */
/* Port, not in the binary: FrontEnd.c PortOnlineBackToLobby, below */
int PortOnlineBackToLobby(int lost);

void FE_Task_Multiplayer_Disconnected(void)
{
    int pressed;

    if (PortOnlineBackToLobby(1))       /* port: online, the lobby again */
        return;

    mpLobbyCurrentPage = 0;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    limeDrawFONT(&GameFont, GameText(0xc4),
                 (float)(limeScreenWidth / 2),
                 (float)(limeScreenHeight / 2 - 0x14),
                 1, FE_WidthScale, col);

    pressed = DrawButtonNew(&BUTTON_1X3_3, 0xed, 0xe6, 1)
              && FE_FadeAdd == 0.0f;

    limeDrawFONT(&GameFont, GameText(0xc3),
                 (float)FE_X(235.0f), (float)FE_Y(222.0f),
                 1, FE_WidthScale, fontcol);

    if (pressed) {
        GameMode = 0;
        PopFETaskDeferredSelected(0x29a);       /* 666 */
    }
}


extern float  FEObjPos[3];              /* 0x000ff948 */
extern float  FECamPos[3];              /* 0x000ff954 */
extern float *CameraLookAt;             /* pointer slot -> 0x0014fa80 */
extern float  VortexSpin;               /* 0x0010174c */
extern float  VortexScale;              /* 0x00101754 */
extern float  TowerBGMatrix[16];        /* 0x0018ed80 */
extern void  *Vortex1Texture;           /* 0x00183e7c */
extern void  *Vortex2Texture;           /* 0x00183e80 */
extern void  *MeshSet_VORTEX1;          /* 0x00183d30 */
extern void  *MeshSet_VORTEX2;
extern void  *MeshSet_VORTEX3;
extern void  *MeshSet_VORTEX4;
extern void  *MeshSet_VORTEX5;

void LIMEDS_Set3dMode(void);
void limeEnableDepthTest(void);
void limeEnableDepthWrites(void);
void limeDisableDepthTest(void);
void limeDisableDepthWrites(void);
void limeEnableAlphaBlending_Basic(void);
void LIME_GLAPI glPushMatrix(void);
void LIME_GLAPI glScalef(float x, float y, float z);
void SetToUseCamera(const float *eye);
void limeEnableAlphaBlending_Additive(void);
void RotMatrixY(float *m, float angle);
void RenderAMesh(int a, int b, float *pos, float *m, int flip,
                 void *t0, void *t1, void *ms, long n);


/* ------------------------------------------------------------- DrawVortex3D
 *
 * armv7 0x000078d8, 580 bytes.  **Complete.**
 *
 * The tower background: **five nested vortex meshes, all spinning at different
 * rates around Y**, drawn additively with no depth.
 *
 *      VortexSpin += 0.01 / limeFPSScaleFactor     <- frame-rate independent
 *
 *      layer 1   VORTEX1  Vortex1Texture   spin * 1.0
 *      layer 2   VORTEX2  Vortex2Texture   spin * 1.1
 *      layer 3   VORTEX3  Vortex1Texture   spin * 1.2
 *      layer 4   VORTEX4  Vortex2Texture   spin * 1.3
 *      layer 5   VORTEX5  Vortex1Texture   spin * 1.4
 *
 * Five multipliers, four of them double-precision literals in the pool, and the
 * two textures alternate. The staggered rates are the whole effect -- give them
 * all the same multiplier and the five shells lock together into one shape.
 *
 * The camera is placed by hand first: `FEObjPos` and `FECamPos` are both zeroed
 * and `CameraLookAt` is set to `FECamPos` with **+1.0 on Y**, so the view looks
 * slightly up from the origin. `LIMEDS_Set3dMode` and `SetToUseCamera` bracket
 * that.
 *
 * Depth test and depth writes are enabled and then immediately **disabled**
 * again before the draws -- four calls where two would do. Transcribed; the net
 * state is what matters and it is depth off, additive on.
 *
 * ### glPushMatrix with no glPopMatrix
 *
 * There is exactly one `glPushMatrix` in this function and **no matching pop**
 * -- confirmed by counting both across the whole disassembly, not by reading
 * past the end. On a screen redrawn every frame that walks the GL matrix stack
 * until it overflows, after which the push silently fails and `glScalef`
 * compounds onto whatever is current instead.
 *
 * It is invisible in the shipped game for one reason: `_VortexScale` is
 * **exactly 1.0**, so the scale that leaks is the identity and compounding it
 * changes nothing. Any port that gives that global a different value inherits a
 * vortex that grows or shrinks without bound.
 *
 * Transcribed as written, with the pop left out, because adding one changes
 * behaviour in a way nothing here justifies -- but a port should add it
 * deliberately and say so.
 *
 * Blending is restored to basic on the way out; the depth state is not.
 */
void DrawVortex3D(void)
{
    FEObjPos[0] = FEObjPos[1] = FEObjPos[2] = 0.0f;
    FECamPos[0] = FECamPos[1] = FECamPos[2] = 0.0f;

    LIMEDS_Set3dMode();
    limeEnableDepthTest();
    limeEnableDepthWrites();

    VortexSpin = (float)((double)VortexSpin
                         + 0.01 / (double)limeFPSScaleFactor);

    CameraLookAt[0] = FECamPos[0];
    CameraLookAt[2] = FECamPos[2];
    CameraLookAt[1] = FECamPos[1] + 1.0f;

    SetToUseCamera(FECamPos);
    limeEnableAlphaBlending_Additive();
    limeDisableDepthTest();
    limeDisableDepthWrites();

    glPushMatrix();                     /* never popped -- see above */
    glScalef(VortexScale, VortexScale, VortexScale);

    RotMatrixY(TowerBGMatrix, VortexSpin);
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex1Texture, 0, MeshSet_VORTEX1, 0);

    /* The iPad build (_DrawVortex3D 0x7824 there) draws two rings only:
     * VORTEX1 and VORTEX2 at 1.1 times the spin, both with Vortex1Texture. */
    if (PortIPad) {
        RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.1));
        RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                    Vortex1Texture, 0, MeshSet_VORTEX2, 0);
        limeEnableAlphaBlending_Basic();
        return;
    }

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.1));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex2Texture, 0, MeshSet_VORTEX2, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.2));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex1Texture, 0, MeshSet_VORTEX3, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.3));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex2Texture, 0, MeshSet_VORTEX4, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.4));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex1Texture, 0, MeshSet_VORTEX5, 0);

    limeEnableAlphaBlending_Basic();
}


extern void *FENew1Texture;             /* 0x00183d7c */
extern float mmfontcol[];               /* 0x000ff854, sixteen bytes an entry */

void limeDrawFONTAtAngle(void *font, const char *text, float x, float y,
                         long align, float scale, const float *colour,
                         float angle);


/* --------------------------------------------------------------- DrawMainMenu
 *
 * armv7 0x00018c14, 612 bytes.  **Complete.**
 *
 * The five main-menu entries, each drawn at its own position, scale and
 * **slight rotation**. The five arguments are colour indices, one per entry,
 * into `_mmfontcol` at a sixteen-byte stride -- so the caller passes which of
 * several colours each line should use, and highlighting is done by changing
 * an index rather than by drawing anything extra.
 *
 *      entry   text        x     y     scale   angle (radians)
 *      1       GameText(4)   170    24    1.4    -0.021
 *      2       GameText(10)  218   104    1.6    -0.0021
 *      3       GameText(6)   190   180    1.3     0.008
 *      4       GameText(5)   190   250    1.3     0.023
 *      5       GameText(213) 167   290    1.3     0.015
 *
 * **Every line is tilted, and no two by the same amount.** The angles run from
 * -0.021 to +0.023 radians -- between one and one and a half degrees -- and
 * they alternate sign down the list. That hand-placed jitter is what makes the
 * menu look drawn rather than laid out, and it is invisible in a screenshot
 * unless you know to look for it. A port that draws these upright loses the
 * entire character of the screen for the sake of five float literals.
 *
 * Entries 3, 4 and 5 share the 1.3 scale, which is loaded once into `d8` at the
 * top and reused; entries 1 and 2 each load their own. All five scales are
 * doubles multiplied by `FE_WidthScale` and narrowed at the call.
 *
 * Entries 3 and 4 also share their X, held in a register across both draws.
 *
 * The backdrop is `_FENew1Texture` at `FE_X(0)`, `FE_Y(-32)`, `FE_W(256)`,
 * `FE_H(384)` with UVs `(0, 0)` to `(0.5, 0.75)` -- the left half and top three
 * quarters of the texture. The -32 puts it above the top of the screen.
 */
/* Port, not in the binary: the five texts sit on the slabs at the left
 * edge, so on wide screens they stay there on every screen that draws the
 * main menu underneath (OPTIONS, PLAY, ABOUT, EXTRAS), not only on task 0,
 * where FE_X already leaves everything left of x 220 alone. Identical to
 * FE_X on 3:2. */
static float MainMenu_X(float v)
{
    return v * FE_WidthScale;
}

void DrawMainMenu(int c1, int c2, int c3, int c4, int c5)
{
    void *font;

    limeDrawSprite((TEXTURE *)FENew1Texture,
                   (float)FE_X(0.0f), (float)FE_Y(-32.0f),
                   (float)FE_W(256.0f), (float)FE_H(384.0f),
                   0.0f, 0.0f, 0.5f, 0.75f, col);

    font = &GameFont;

    limeDrawFONTAtAngle(font, GameText(4),
                        MainMenu_X(170.0f), (float)FE_Y(24.0f), 2,
                        (float)((double)FE_WidthScale * 1.4),
                        &mmfontcol[c1 * 4], -0.021f);

    limeDrawFONTAtAngle(font, GameText(10),
                        MainMenu_X(218.0f), (float)FE_Y(104.0f), 2,
                        (float)((double)FE_WidthScale * 1.6),
                        &mmfontcol[c2 * 4], -0.0021f);

    limeDrawFONTAtAngle(font, GameText(6),
                        MainMenu_X(190.0f), (float)FE_Y(180.0f), 2,
                        (float)((double)FE_WidthScale * 1.3),
                        &mmfontcol[c3 * 4], 0.008f);

    limeDrawFONTAtAngle(font, GameText(5),
                        MainMenu_X(190.0f), (float)FE_Y(250.0f), 2,
                        (float)((double)FE_WidthScale * 1.3),
                        &mmfontcol[c4 * 4], 0.023f);

    limeDrawFONTAtAngle(font, GameText(213),
                        MainMenu_X(167.0f), (float)FE_Y(290.0f), 2,
                        (float)((double)FE_WidthScale * 1.3),
                        &mmfontcol[c5 * 4], 0.015f);
}


extern float  darkcol[4];               /* 0x0014fa20, RGBA 0.1 0.1 0.1 1 */

float limeGetStringWidth(void *font, const char *text);


/* -------------------------------------------------------------- BasicMenuMod
 *
 * armv7 0x00004ad0, 616 bytes.  **Complete.**
 *
 * A vertical list menu. `items` is a `-1`-terminated array of `GameText` ids
 * and `disabled` is a parallel array of flags. Returns the index of the item
 * released on, or 0.
 *
 * The list is centred: entries are 32 units apart and the block starts at
 *
 *      y = limeScreenHeight / 2  -  (count * 16) * FE_HeightScale
 *
 * so `count * 16` is half of `count * 32` -- the block straddles the midpoint
 * rather than starting at it, the same construction `DrawOptionAsText` uses.
 *
 * **The walk starts at index 1, not 0.** `items[0]` is only tested for the -1
 * terminator; its text is never drawn. So the caller's first slot is a header
 * or a count, and a one-entry array draws nothing.
 *
 * ### The hit band is the text's own width
 *
 *      horizontally   centre - w/2  ..  centre + w/2
 *      vertically     y + (off - 6) * scale  ..  y + (off + 22) * scale
 *
 * where `w` is what `limeGetStringWidth` returned for that entry. So a short
 * label has a small target and a long one a large one -- the touch area is not
 * a fixed row. The vertical band is 28 units against a 32-unit pitch, leaving a
 * 4-unit dead gap between neighbours, and it starts 6 units **above** the draw
 * position.
 *
 * Only a release counts: the test requires `limeLastTouchScreenX[0] == -1`.
 *
 * ### Disabled entries are drawn grey and are still selectable
 *
 * `disabled[i] != 0` sends the draw down a separate path that uses `_darkcol`
 * instead of `_fontcol` -- and that path then **rejoins the common tail, which
 * includes the hit test**. There is no second check. So a greyed-out item
 * returns its own index when released on, exactly like an enabled one.
 *
 * Transcribed as written. Whether callers guard against it elsewhere is not
 * established here; what is established is that this function does not.
 *
 * `GameText` is called **twice per entry** -- once to measure and once to draw
 * -- with the first result discarded after `limeGetStringWidth`. The same
 * redundancy `DrawOptionAsText` has three of.
 */
long BasicMenuMod(const long *items, const long *disabled)
{
    long count, i, off;
    long selected = 0;
    float y;

    if (items[0] == -1)
        return 0;

    for (count = 1; items[count] != -1; count++)
        ;

    y = (float)(limeScreenHeight / 2)
        - (float)(count * 16) * FE_HeightScale;

    if (count <= 0)
        return 0;

    for (i = 1, off = 0x20; i < count; i++, off += 0x20) {
        const char *text = GameText(items[i]);
        float w = limeGetStringWidth(&GameFont, text);
        const float *colour = (disabled[i] != 0) ? darkcol : fontcol;
        float cx, tx, ty;

        limeDrawFONT(&GameFont, GameText(items[i]),
                     (float)(limeScreenWidth / 2),
                     y + (float)off * FE_HeightScale,
                     1, FE_WidthScale, colour);

        if (disabled[i] == 0)
            PortNavTarget((float)(limeScreenWidth / 2) - w * 0.5f,
                          (float)(off - 6) * FE_HeightScale + y, w,
                          28.0f * FE_HeightScale, 0);

        /* the hit test runs for disabled entries too -- see above */
        if (limeLastTouchScreenX[0] != -1.0f)
            continue;

        cx = (float)(limeScreenWidth / 2);
        tx = limeTouchScreenX[0];

        if (tx < cx + w * -0.5f)
            continue;
        if (tx > cx + w * 0.5f)
            continue;

        ty = limeTouchScreenY[0];

        if (ty < (float)(off - 6) * FE_HeightScale + y)
            continue;
        if (ty > (float)(off + 0x16) * FE_HeightScale + y)
            continue;

        selected = i;
    }

    return selected;
}


/* `BUTTONNEW`, as far as DrawButtonNew reaches. Declared here rather than
 * guessed at beyond these five fields. */
struct BUTTONNEW {
    long  style;                        /* 0x00, 0..8; anything else is a
                                         *       full-texture fallback */
    long  w;                            /* 0x04 */
    long  h;                            /* 0x08 */
    short thickness;                    /* 0x0c, for the red highlight */
    short pad;                          /* 0x0e */
    float pressed;                      /* 0x10, set to 1.0f on release */
};

extern void **FEBits1;                  /* pointer slot -> 0x001f40f4 */
extern void **FEBits2;                  /* pointer slot -> 0x001f40f8 */

void DrawRedHighlight(int x, int y, int w, int h, int thick);


/* -------------------------------------------------------------- DrawButtonNew
 *
 * armv7 0x000057d8, 924 bytes.  **Complete.**  The button every front-end
 * screen in this tree goes through.
 *
 * The rectangle is **centred on the given point**: `x - w/2`, `y - h/2`, with
 * the halving done as the signed `(n + (n >>> 31)) >> 1` the compiler emits.
 *
 * ### Nine styles, one atlas, and one that changes texture
 *
 * A `tbb` on `style` picks the UV window:
 *
 *      style  u0          v0          u extent    v extent    texture
 *      0      0           0.5078125   0.2890625   0.234375    FEBits1
 *      1      0           0           0.40625     0.09375     FEBits1
 *      2      0           0.1015625   0.5234375   0.09375     FEBits1
 *      3      0           0.359375    0.640625    0.171875    **FEBits2**
 *      4      0.65234375  0.578125    0.296875    0.0625      FEBits1
 *      5      0.65234375  0.5078125   0.296875    0.0625      FEBits1
 *      6      0.65234375  0.6484375   0.0859375   0.0625      FEBits1
 *      7      0.4140625   0           0.1484375   0.0625      FEBits1
 *      8      0.5703125   0           0.22265625  0.0625      FEBits1
 *      >8     0           0           1.0         1.0         FEBits1
 *
 * **Style 3 is the only one that reads `_FEBits2`**, and it is the only style
 * whose art lives in the second atlas. Everything else shares the first.
 *
 * Every value is an exact binary fraction over 128 or 256, so they were typed
 * as pixel offsets into a power-of-two texture rather than tuned.
 *
 * ### The return is the caller's own flag, not a boolean
 *
 * With `interactive != 1` it draws and returns 0 without any hit testing. With
 * 1 it returns **the argument** on a release inside the rectangle -- which is
 * 1, but written as a copy of the parameter rather than a constant.
 *
 * A release also sets `b->pressed = 1.0f` and plays `SFXHandle[0x1a]` at
 * `MusicVol[Settings[3]] / 100`, gated on `Settings[3]`.
 *
 * ### The highlight is drawn from the HELD test, which runs either way
 *
 * After the release check -- whether it matched or not -- a second test asks
 * whether a finger is down inside the rectangle **and `FE_FadeAdd <= 0`**, and
 * if so calls `DrawRedHighlight` with the button's own `thickness`. So the red
 * frame is the pressed-state feedback, it is drawn by the button rather than by
 * the screen, and it is suppressed during a fade like every other front-end
 * interaction in this tree.
 *
 * The two tests use different globals: the release path reads
 * `limeLastTouchScreen*` and the held path reads `limeTouchScreen*`.
 */
extern BUTTONNEW BUTTON_BACK;                   /* 0x001007bc */
extern BUTTONNEW BUTTON_OK, BUTTON_PLAY;  /* port: the pad's ACCEPT shows in them */
long DrawButtonNew(BUTTONNEW *b, int x, int y, int interactive)
{
    void *tex = *FEBits1;
    float u0 = 0.0f, v0 = 0.0f, u1 = 1.0f, v1 = 1.0f;
    float px, py, pw, ph;
    long r = 0;

    /* u0 is `fp` and v0 is [sp+0x28] when limeDrawSprite is called (0x5889a,
     * 0x058a0): style 0 sets fp = 0 and v0 = 0x3f020000 (0x58d4-0x58e0),
     * styles 4-6 set fp = 0x3f270000. Every style had the two swapped, and
     * every button drew the wrong window of FE_BUTTONS_01 -- the Facebook
     * Connect/Logout art on the settings boxes, slivers of frame elsewhere. */
    switch (b->style) {
    case 0: v0 = 0.5078125f; u1 = 0.2890625f;  v1 = 0.234375f;  break;
    case 1:                  u1 = 0.40625f;    v1 = 0.09375f;   break;
    case 2: v0 = 0.1015625f; u1 = 0.5234375f;  v1 = 0.09375f;   break;
    case 3: v0 = 0.359375f;  u1 = 0.640625f;   v1 = 0.171875f;
            tex = *FEBits2;                                     break;
    case 4: v0 = 0.578125f;  u0 = 0.65234375f; u1 = 0.296875f;
            v1 = 0.0625f;                                       break;
    case 5: v0 = 0.5078125f; u0 = 0.65234375f; u1 = 0.296875f;
            v1 = 0.0625f;                                       break;
    case 6: v0 = 0.6484375f; u0 = 0.65234375f; u1 = 0.0859375f;
            v1 = 0.0625f;                                       break;
    case 7:                  u0 = 0.4140625f;  u1 = 0.1484375f;
            v1 = 0.0625f;                                       break;
    case 8:                  u0 = 0.5703125f;  u1 = 0.22265625f;
            v1 = 0.0625f;                                       break;
    default:                                                    break;
    }

    px = (float)FE_X((float)(x - ((b->w + ((unsigned long)b->w >> 31)) >> 1)));
    /* Port: on a wide surface the button moves by where its CENTRE is (FE_X's
     * edges), not its left edge, so it stays with its label. Identical to
     * the line above when PortFEExtraX is 0. */
    if (PortFEExtraX > 0.0f)
        px = (float)FE_X((float)x)
           - FE_WidthScale * (float)((b->w + ((unsigned long)b->w >> 31)) >> 1);
    py = (float)FE_Y((float)(y - ((b->h + ((unsigned long)b->h >> 31)) >> 1)));
    pw = (float)FE_W((float)b->w);
    ph = (float)FE_H((float)b->h);

    limeDrawSprite((TEXTURE *)tex, px, py, pw, ph, u0, v0, u1, v1, fontcol);

    if (interactive != 1)
        return 0;
    if (!PortNavSkip)
    PortNavTarget(px, py, pw, ph, PortNavAsOk == 2 ? 0 : PortNavAsOk ? 6 : b == &BUTTON_BACK ? 1
                  : b == &BUTTON_OK || b == &BUTTON_PLAY ? 6 : 0);

    /* released inside? */
    if (limeTouchScreenX[0] == -1.0f) {
        float lx = limeLastTouchScreenX[0];
        float ly;

        if (px < lx && lx < px + pw
            && py < (ly = limeLastTouchScreenY[0]) && ly < py + ph) {
            b->pressed = 1.0f;
            if (Settings[3] != 0)
                limePlaySound(SFXHandle[0x68 / 4],
                              MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
            r = interactive;            /* the argument, not a literal 1 */
        }
    }

    /* held inside? -- runs either way, and only draws */
    if (limeTouchScreenX[0] > px && limeTouchScreenX[0] < px + pw
        && limeTouchScreenY[0] > py && limeTouchScreenY[0] < py + ph
        && FE_FadeAdd <= 0.0f) {
        DrawRedHighlight(x - (int)((b->w + ((unsigned long)b->w >> 31)) >> 1),
                         y - (int)((b->h + ((unsigned long)b->h >> 31)) >> 1),
                         (int)b->w, (int)b->h, b->thickness);
    }

    return r;
}


/* The three live arrays are declared above as char[0x78]; these are their
 * snapshots, restored on cancel. */
extern char CancelCustomButtonsPos4[0x78];
extern char CancelCustomButtonsPos5[0x78];
extern char CancelCustomButtonsPos6[0x78];
extern long  P2Controls;                /* pointer slot */
/* A direct global, not a pointer slot: the pcrel add lands on 0x00100f84 and
 * the store is `str r?, [r3]`, one deref. It was declared `long *` and written
 * through as `*ButtonEditModePtr`, which is one deref too many. Corrected while
 * writing FE_Task_Button_Config, which reads the same flag. */
extern long ButtonEditMode;             /* 0x00100f84 */
extern BUTTONNEW BUTTON_SAVE;           /* 0x00100848 */
extern BUTTONNEW BUTTON_CANCEL;         /* 0x0010085c */

void EditButtons(void);
void DrawControls(void);
void PortAlphaBarDraw(void);
void Write_PresetButtonData(void);
void Write_SettingsData(void);
void PopFETaskDeferred(void);


/* ------------------------------------------------------- FE_Task_Button_Edit
 *
 * armv7 0x0001529c, 504 bytes.  **Complete.**
 *
 * The button-layout editor screen: backdrop, `EditButtons()` for the dragging,
 * `DrawControls()` for the preview, and a Save and a Cancel button.
 *
 *      DrawButtonNew(&BUTTON_SAVE,   0x26,  0x10, 1)   label GameText(0x57)
 *      DrawButtonNew(&BUTTON_CANCEL, 0x1ba, 0x10, 1)   label GameText(0x58)
 *
 * The Save label is left-aligned at `FE_X(16)` and the Cancel label
 * right-aligned (align 2) at `FE_X(472)`, both at `FE_Y(8)`.
 *
 * **`P2Controls` is cleared on every frame of this screen**, before
 * `DrawControls`, so the preview always shows the player-one layout no matter
 * which player's controls are being edited.
 *
 * ### Cancel restores from a snapshot, in three parallel arrays
 *
 *      for (row = 0; row != 0x78; row += 0x14)
 *          for (k = 0; k < 0x14; k += 4) {
 *              CustomButtonsPos4[row+k] = CancelCustomButtonsPos4[row+k];
 *              CustomButtonsPos5[row+k] = CancelCustomButtonsPos5[row+k];
 *              CustomButtonsPos6[row+k] = CancelCustomButtonsPos6[row+k];
 *          }
 *
 * 0x78 bytes in rows of 0x14 is **six rows of five words**, and there are three
 * such arrays -- one per control scheme, the 4, 5 and 6 in the names being the
 * button counts `GetReal6ButtonJoyBits` dispatches on. So cancelling restores
 * all three layouts, not just the one being edited, from a snapshot something
 * else takes on the way in.
 *
 * `_ButtonEditMode` is zeroed on the cancel path only.
 *
 * Save writes both `Write_PresetButtonData()` and `Write_SettingsData()`. Both
 * paths then `PopFETaskDeferred()`, and **the two are not exclusive** -- the
 * cancel test runs first and pops, then the save test runs and can pop again.
 * A frame in which both buttons report a release pops the task twice.
 */
void FE_Task_Button_Edit(void)
{
    long save, cancel;
    long row, k;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    EditButtons();
    P2Controls = 0;                    /* always the player-one preview */
    DrawControls();
    PortAlphaBarDraw();                /* port: the chosen button's opacity */

    save = DrawButtonNew(&BUTTON_SAVE, 0x26, 0x10, 1);
    limeDrawFONT(&GameFont, GameText(0x57),
                 (float)FE_X(16.0f), (float)FE_Y(8.0f),
                 0, FE_WidthScale, fontcol);

    cancel = DrawButtonNew(&BUTTON_CANCEL, 0x1ba, 0x10, 1);
    limeDrawFONT(&GameFont, GameText(0x58),
                 (float)FE_X(472.0f), (float)FE_Y(8.0f),
                 2, FE_WidthScale, fontcol);

    if (cancel) {
        ButtonEditMode = 0;

        for (row = 0; row != 0x78; row += 0x14) {
            for (k = 0; k < 0x14; k += 4) {
                *(long *)&CustomButtonsPos4[row + k] =
                    *(const long *)&CancelCustomButtonsPos4[row + k];
                *(long *)&CustomButtonsPos5[row + k] =
                    *(const long *)&CancelCustomButtonsPos5[row + k];
                *(long *)&CustomButtonsPos6[row + k] =
                    *(const long *)&CancelCustomButtonsPos6[row + k];
            }
        }
        memcpy(PortButtonAlpha, PortButtonAlphaCancel, sizeof PortButtonAlpha);
        memcpy(PortStick, PortStickCancel, sizeof PortStick);
        PopFETaskDeferred();
    }

    if (save) {                         /* not an else -- see above */
        Write_PresetButtonData();
        Write_SettingsData();
        PopFETaskDeferred();
    }
}


extern char ButtonSplitText[];          /* 0x00184730, 256 bytes a line */


/* ------------------------------------------------------- DrawOptionAsButton
 *
 * armv7 0x0000deb0, 620 bytes.  **Complete.**
 *
 * `DrawOptionAsText`'s sibling: wraps the text the same way, draws it the same
 * way, and then **hit-tests it**. Returns 1 while a finger is inside, 0
 * otherwise.
 *
 * The wrap goes into `_ButtonSplitText` (0x00184730) where the other uses
 * `_ButtonSplitText2` -- two 256-byte-per-line buffers so the two can be live
 * at once.
 *
 * The layout is identical to `DrawOptionAsText`: lines 20 apart, the block
 * centred by subtracting `lines * 10 - 10`, and the same integer line offset
 * carried in a float register.
 *
 * ### The hit box is the widest LINE, not the block
 *
 *      left   = FE_X(x - 8) + widest * -0.5
 *      right  = FE_X(x + 8) + widest *  0.5
 *      top    = FE_Y(y - 10 - (lines * 10 - 10))
 *      bottom = FE_Y(y) + FE_H(30) + FE_H(lines * 10 - 10)
 *
 * `widest` is the longest scaled line width measured during the draw, so a
 * one-word option has a narrow target and a wrapped one a wide one. The 8 is
 * added to x on **both** sides before the half-width, which widens the box by
 * 16 either way -- not a centring correction, a margin.
 *
 * Note the vertical bounds are not symmetric: the top subtracts the half-block
 * from `y` and the bottom **adds** the full block plus a fixed `FE_H(30)`, so
 * the box hangs further below the text than above it.
 *
 * ### It only responds at the two ends of a fade
 *
 *      FE_Fade == 1.0f  ->  test
 *      FE_Fade == 0.0f  ->  test
 *      anything else    ->  return 0
 *
 * That is `_FE_Fade`, the fade LEVEL, not `_FE_FadeAdd`, the per-frame step
 * everything else in the front end gates on. So this button is live both when
 * the screen is fully up and when it is fully dark, and dead only mid-fade --
 * a different rule from `drawPage2x1Wide` and friends, which require the step
 * to be exactly zero.
 *
 * ### It measures the same line three times
 *
 * Per line: `limeUC` + `limeGetStringWidth` to compare against the running
 * maximum, and then **both again inside the branch** to store the value it just
 * computed. Plus the `limeUC` for the draw itself. Three `limeUC` calls a line,
 * the same shape `DrawOptionAsText` has -- and the same six-line ceiling on the
 * sixteen-buffer ring.
 *
 * Unlike `DrawOptionAsText`, the maximum here is actually used.
 */
/* x, y and scale are FLOATS, for the same reason as DrawOptionAsText above:
 * `vmov s20, r1`, `vmov s22, r2`, `vmov s16, r3`, no conversion. */
/* Port, not in the binary: pixels added to every DrawOptionAsButton x. The
 * main menu's sliding panel (OPTIONS, PLAY, ABOUT, EXTRAS) reaches the right
 * edge on wide screens, so its visible part is wider by the extra width and
 * its centre sits a quarter of it further right; those screens set this to
 * PortFEExtraX / 4 while drawing their options. 0 everywhere else. */
static float PortOptionShift;
/* Port, not in the binary: how far below its line an option's button
 * reaches -- 30 as the binary has it; a page with its rows closer than 40
 * sets it smaller for itself, or one press took two rows (Mary: REPLAYS
 * and MODS answered as one). Put back to 30 after. */
float PortOptionHitBelow = 30.0f;

long DrawOptionAsButton(const char *text, float x, float y, float scale,
                        const float *colour, float maxWidth)
{
    long lines = 0;
    long i, lineOffset;
    float widest = 0.0f;
    float tx, ty, edge;

    CreateWrappedTextArrays(text, ButtonSplitText, &lines, (long)maxWidth,
                            &GameFont, scale * FE_WidthScale);

    if (lines > 0) {
        lineOffset = 0;
        for (i = 0; i < lines; i++, lineOffset += 0x14) {
            char *line = &ButtonSplitText[i * 256];
            float py = y - (float)(lines * 10 - 10) + (float)lineOffset;
            float w;

            limeDrawFONT(&GameFont, limeUC(line),
                         FE_X(x) + PortOptionShift, FE_Y(py),
                         1, scale * FE_WidthScale, colour);

            w = (float)limeGetStringWidth(&GameFont, limeUC(line))
                * FE_WidthScale * scale;

            if (w > widest)             /* recomputed, as in DrawOptionAsText */
                widest = (float)limeGetStringWidth(&GameFont, limeUC(line))
                         * FE_WidthScale * scale;
        }
    }

    {
        float l = FE_X(x - 8.0f) + PortOptionShift + widest * -0.5f;
        float r = FE_X(x + 8.0f) + PortOptionShift + widest * 0.5f;
        float t = FE_Y(y - 10.0f - (float)(lines * 10 - 10));
        float bt = FE_Y(y) + FE_H(PortOptionHitBelow) + FE_H((float)(lines * 10 - 10));
        PortNavTarget(l, t, r - l, bt - t, 0);
    }

    if (FE_Fade != 1.0f && FE_Fade != 0.0f)
        return 0;

    tx = limeTouchScreenX[0];

    edge = FE_X(x - 8.0f) + PortOptionShift + widest * -0.5f;
    if (tx < edge)
        return 0;

    edge = FE_X(x + 8.0f) + PortOptionShift + widest * 0.5f;
    if (tx > edge)
        return 0;

    ty = limeTouchScreenY[0];

    edge = FE_Y(y - 10.0f - (float)(lines * 10 - 10));
    if (ty < edge)
        return 0;

    edge = FE_Y(y) + FE_H(PortOptionHitBelow) + FE_H((float)(lines * 10 - 10));

    return (ty <= edge) ? 1 : 0;
}


char *limeUC(const char *s);
const char *UC(const char *s);
const char *GameTextNoHeader(long id);
long usprintf(char *dst, const char *fmt, ...);


/* ------------------------------------------------------- BasicMenuWithWidth
 *
 * armv7 0x0000e8d4, 740 bytes.  **Complete.**
 *
 * `BasicMenuMod` with a panel behind it and a heading, and a caller-supplied
 * width. Returns the index released on, or 0.
 *
 * ### The scale is derived from the screen, not taken from FE_WidthScale
 *
 *      scale = limeScreenWidth / 480.0f
 *
 * -- computed here rather than read from `_FE_WidthScale`, which every other
 * front-end function uses. The two agree on a 480-wide screen and are not
 * guaranteed to anywhere else, so a port must not substitute one for the other.
 *
 * Row pitch is `32 * scale` and the block is centred by starting at
 *
 *      base = (long)(limeScreenHeight / 2  -  scale * (count * 16))
 *
 * with `count * 16` being half of `count * 32` -- the same straddle
 * construction `BasicMenuMod` and `DrawOptionAsText` use.
 *
 * ### The panel
 *
 *      limeFillRect(limeScreenWidth / 2 - width / 2, base - 8,
 *                   width, count * 32 * scale,
 *                   0.0f, 0.0f, 0.0f, 0.7f)
 *
 * A flat black rectangle at 70%, drawn before anything else. The `-8` on Y is a
 * raw unscaled inset while the height is scaled -- the same mixed-units shape
 * recorded in issue #22, here inside one call.
 *
 * ### Index 0 IS drawn, as a heading
 *
 *      usprintf(buf, UC("--- %s ---"), GameTextNoHeader(items[0]))
 *      limeDrawFONT(GameFont, limeUC(buf), centre, y, 1, scale, fontcol)
 *
 * `BasicMenuMod` skips index 0 entirely; this one decorates it and prints it.
 * Same array convention, two different readings of the first slot -- so a menu
 * array is not portable between the two functions without knowing which draws
 * the header.
 *
 * The heading uses `GameTextNoHeader`, the variant that does not expect a BOM,
 * because `usprintf` is about to add one through `limeUC`.
 *
 * ### The hit band
 *
 *      horizontally   centre - w/2 .. centre + w/2, w the line's own width
 *      vertically     y - 6 (unscaled) .. y + 22 * scale
 *
 * Asymmetric: the top margin is a raw 6 and the bottom is a scaled 22. Only a
 * release counts (`limeLastTouchScreenX[0] == -1`), and **the heading row is
 * not hit-tested** -- index 0 takes the drawing branch and skips straight to
 * the increment.
 */
long BasicMenuWithWidth(const long *items, int width)
{
    char buf[0x100];
    float scale = (float)limeScreenWidth / 480.0f;
    float pitch, base, blockH;
    long count = 0;
    long selected = 0;
    long i;

    if (items[0] != -1)
        for (count = 1; items[count] != -1; count++)
            ;

    pitch  = scale * 32.0f;
    blockH = pitch * (float)count;
    base   = (float)(long)((float)(limeScreenHeight / 2)
                           - scale * (float)(count * 16));

    limeFillRect((float)(limeScreenWidth / 2) + (float)width * -0.5f,
                 base - 8.0f, (float)width, blockH,
                 0.0f, 0.0f, 0.0f, 0.7f);

    if (count <= 0)
        return 0;

    for (i = 0; i < count; i++) {
        float y = base + (float)i * pitch;
        float cx = (float)(limeScreenWidth / 2);
        float tx, ty, w;

        if (i == 0) {                   /* the heading, never hit-tested */
            usprintf(buf, UC("--- %s ---"), GameTextNoHeader(items[0]));
            limeDrawFONT(&GameFont, limeUC(buf), cx, y, 1, scale, fontcol);
            continue;
        }

        w = (float)limeGetStringWidth(&GameFont, GameText(items[i]));
        limeDrawFONT(&GameFont, GameText(items[i]), cx, y, 1, scale, fontcol);

        if (limeLastTouchScreenX[0] != -1.0f)
            continue;

        tx = limeTouchScreenX[0];
        if (tx < cx + w * scale * -0.5f)
            continue;
        if (tx > cx + w * scale * 0.5f)
            continue;

        ty = limeTouchScreenY[0];
        if (ty < y - 6.0f)              /* raw 6 above */
            continue;
        if (ty > y + 22.0f * scale)     /* scaled 22 below */
            continue;

        selected = i;
    }

    return selected;
}


extern long  tickerLoaded;              /* 0x001008a8 */
extern long  displayTicker;             /* 0x001008a0 */
extern long  hideTicker;                /* 0x001008a4 */
extern float tickeroff;                 /* 0x000ff8d4 */

void *EASDK_GetLoadedTicker(long i);
const char *EASDK_GetTickerMsg(void);
const char *EASDK_GetTickerUrl(void *t);
long  EASDK_GetTickerId(void *t);
/* FIVE arguments, not four: the callee reads `[sp, #0x34]` at 0x0007f3aa, which
 * is the first stack slot past its own 52-byte frame. Both call sites in this
 * file write it -- `str r3, [sp]` with r3 = 0 -- so the fifth was being passed
 * all along and only the declaration was short. */
void  EASDK_LogEventEnumEnum(long id, long a, long b, long c, long d);
void  limeLoadURLInternal(const char *url);


/* ----------------------------------------------------------------- DrawTicker
 *
 * armv7 0x0001892c, 744 bytes.  **Complete.**
 *
 * EA's scrolling news bar across the top of the front end. Does nothing unless
 * `_tickerLoaded` is set.
 *
 *      limeFillRect(0, (displayTicker - 24) * FE_HeightScale,
 *                   limeScreenWidth, 24 * FE_HeightScale,
 *                   0, 0, 0, 0.6f)
 *
 * -- a black bar at 60%, 24 units tall, whose Y is driven entirely by
 * `_displayTicker`.
 *
 * ### The slide is a counter from 0 to 23
 *
 *      hideTicker  ->  if (displayTicker > 0)    displayTicker--
 *      otherwise   ->  if (displayTicker <= 23)  displayTicker++
 *
 * At 0 the bar sits at `-24 * scale`, entirely above the screen; at 23 it is
 * one unit short of flush. **It never reaches 24**, so the bar always hangs a
 * scaled unit above its resting place -- the `<=` on a 23 bound rather than a
 * `<` on 24.
 *
 * ### The scroll is two pixels a frame, unscaled
 *
 *      tickeroff -= 2.0f
 *      if (tickeroff < -(totalWidth + limeScreenWidth + 64 * FE_WidthScale))
 *          tickeroff = 0
 *
 * **Not divided by `limeFPSScaleFactor`**, unlike `MaintainFESlide` and
 * `Task_MultiplayerSync`. So this is the third frame-rate-dependent counter in
 * the tree, alongside `AnimateBG`'s background frame: a 60 fps port scrolls the
 * news twice as fast unless it is changed on purpose.
 *
 * The wrap point accounts for the full run of messages **plus a whole screen
 * width**, so the last message is completely off the left edge before the first
 * one reappears -- there is no visible seam and no second copy drawn.
 *
 * ### Messages are laid end to end with a 64-unit gap
 *
 * Each message is drawn at `limeScreenWidth + tickeroff + x`, where `x`
 * accumulates `messageWidth + 64 * FE_WidthScale`. The messages come from
 * `EASDK_GetLoadedTicker(i)` until it returns NULL, so the count is whatever
 * the server sent.
 *
 * ### A message with a URL is tappable, and opens it in-app
 *
 *      if (url[0] != 0 && released && inside the message's own box) {
 *          limeLoadURLInternal(url);
 *          printf(..., url);
 *          EASDK_LogEventEnumEnum(0x753c, 16, EASDK_GetTickerId(t), 0, 0);
 *      }
 *
 * The hit box is the message's measured width at its current scrolled
 * position -- so the target moves with the text -- and vertically anything
 * between 0 and `displayTicker * FE_HeightScale`. `0x753c` is 30012.
 *
 * `limeUC` is called twice per message, once to draw and once to measure.
 */
void DrawTicker(void)
{
    long i = 0;
    float x = 0.0f;
    void *t;

    if (tickerLoaded == 0)
        return;

    limeFillRect(0.0f, (float)(displayTicker - 0x18) * FE_HeightScale,
                 (float)limeScreenWidth, 24.0f * FE_HeightScale,
                 0.0f, 0.0f, 0.0f, 0.6f);

    for (t = EASDK_GetLoadedTicker(i); t != 0;
         t = EASDK_GetLoadedTicker(i)) {
        const char *msg = EASDK_GetTickerMsg();
        const char *url;
        float left = (float)limeScreenWidth + tickeroff + x;
        float w;

        limeDrawFONT(&GameFont, limeUC(msg), left,
                     (float)(displayTicker - 0x15) * FE_HeightScale,
                     0, FE_WidthScale, fontcol);

        w = (float)limeGetStringWidth(&GameFont, limeUC(msg)) * FE_WidthScale;

        url = EASDK_GetTickerUrl(t);

        if (url[0] != 0 && limeLastTouchScreenX[0] == -1.0f) {
            float tx = limeTouchScreenX[0];
            float ty = limeTouchScreenY[0];

            if (tx > left && tx < left + w
                && ty < (float)displayTicker * FE_HeightScale
                && ty > 0.0f) {
                limeLoadURLInternal(url);
                printf("%s", url);
                EASDK_LogEventEnumEnum(0x753c, 16, EASDK_GetTickerId(t), 0, 0);
            }
        }

        i++;
        x += w + 64.0f * FE_WidthScale;
    }

    tickeroff -= 2.0f;                  /* not frame-rate scaled */
    if (tickeroff < -(x + (float)limeScreenWidth + 64.0f * FE_WidthScale))
        tickeroff = 0.0f;

    if (hideTicker != 0) {
        if (displayTicker > 0)
            displayTicker--;
    } else {
        if (displayTicker <= 0x17)      /* never reaches 24 */
            displayTicker++;
    }
}


extern long leaderboardsConnectionAVailable;    /* 0x00100f94 */
extern long leaderboardsInit;                   /* 0x00100f98 */
extern long leaderboardsInitSK;                 /* 0x00100f9c */
extern long currentLeaderBoardPage;             /* 0x000ff8e8 */
extern BUTTONNEW BUTTON_BACK;                   /* 0x001007bc */

long EASDK_ConnectedToNetwork(void);
void EASOC_MayhemReset(void);
void limeModalNoInternet(void);
void PushFETaskDeferred(int task);


/* --------------------------------------------------- FE_Task_Select_Leaderboard
 *
 * armv7 0x00013e6c, 596 bytes.  **Complete.**
 *
 * Picks which leaderboard to open. Backdrop, two wide buttons through
 * `drawPage2x1Wide(0, 0x1e)`, four labels, and a Back button.
 *
 *      GameText(0x35f)  at (240,  74)      GameText(0x361) at (240, 174)
 *      GameText(0x360)  at (240,  90)      GameText(0x362) at (240, 190)
 *      GameText(7)      at (423, 296)      the Back label
 *
 * Two labels per button, sixteen apart -- a title and a subtitle each.
 *
 * ### The network check happens on the press, not on entry
 *
 *      button 1 -> if (EASDK_ConnectedToNetwork()) PushFETaskDeferred(0x0d)
 *                  else limeModalNoInternet()
 *      button 2 -> if (EASDK_ConnectedToNetwork()) PushFETaskDeferred(0x32)
 *                  else limeModalNoInternet()
 *
 * So the buttons are always drawn live and the "no internet" dialog only
 * appears after a tap. Both branches then reset the same three globals --
 * `leaderboardsInitSK`, `leaderboardsInit` and `currentLeaderBoardPage` to
 * zero -- **but only on the connected path**. A failed tap leaves them as they
 * were.
 *
 * ### And then it clobbers the availability flag anyway
 *
 * After the button handling, every path falls through to
 *
 *      leaderboardsConnectionAVailable = -1;
 *
 * unconditionally -- whether a button was pressed, whether the network was
 * there, or whether nothing happened at all. So that global is reset once per
 * frame from here and cannot carry state across frames while this screen is up.
 *
 * Back calls `EASOC_MayhemReset()` before `PopFETaskDeferred()`, so leaving
 * this screen tears down the social session rather than just popping the task.
 */
void FE_Task_Select_Leaderboard(void)
{
    long choice, back;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    choice = drawPage2x1Wide(0, 0x1e);

    limeDrawFONT(&GameFont, GameText(0x35f), (float)FE_X(240.0f),
                 (float)FE_Y(74.0f),  1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x360), (float)FE_X(240.0f),
                 (float)FE_Y(90.0f),  1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x361), (float)FE_X(240.0f),
                 (float)FE_Y(174.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x362), (float)FE_X(240.0f),
                 (float)FE_Y(190.0f), 1, FE_WidthScale, fontcol);

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(7), (float)FE_X(423.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (choice == 1) {
        if (EASDK_ConnectedToNetwork()) {
            PushFETaskDeferred(0x0d);
            leaderboardsInitSK      = 0;
            leaderboardsInit        = 0;
            currentLeaderBoardPage  = 0;
        } else {
            limeModalNoInternet();
        }
    } else if (choice == 2) {
        if (EASDK_ConnectedToNetwork()) {
            PushFETaskDeferred(0x32);
            leaderboardsInitSK      = 0;
            leaderboardsInit        = 0;
            currentLeaderBoardPage  = 0;
        } else {
            limeModalNoInternet();
        }
    }

    leaderboardsConnectionAVailable = -1;   /* every path, every frame */

    if (back) {
        EASOC_MayhemReset();
        PopFETaskDeferred();
    }
}


extern BUTTONNEW BUTTON_1X1_1D;         /* 0x0010053c */
extern char *strBuf;                    /* pointer slot -> _str, 0x001f3cac */


/* --------------------------------------------------- FE_Task_About_Usage_Sharing
 *
 * armv7 0x0000e11c, 640 bytes.  **Complete.**
 *
 * The opt-in screen for EA's usage tracking. One toggle button, a status line,
 * an explanation line, and Back.
 *
 * ### The status line is built with three different text calls
 *
 *      usprintf(str, UC("%s : %s"),
 *               GameTextNoHeader(0xd9),
 *               GameTextNoHeader(Settings[9] ? 0xe1 : 0xe2))
 *      limeDrawFONT(GameFont, limeUC(str), FE_X(240), FE_Y(64), ...)
 *
 * `GameTextNoHeader` for both halves because `usprintf` is about to prefix the
 * BOM through `limeUC`, and `UC` for the format string itself. Four of the
 * UTF-16 functions in one statement.
 *
 * **The `on` and `off` strings are 0xe1 and 0xe2**, and the label is 0xd9.
 *
 * ### `Settings[9]` is the toggle, and it is read three separate times
 *
 *      once to choose 0xe1 vs 0xe2 for the status line
 *      once to choose GameText(0xaf) vs GameText(0xb0) for the explanation
 *      and never written here
 *
 * So this screen only displays the setting; pressing the button pushes task
 * 0x19 and that is where the change happens. Nothing is written back from
 * here, which is why leaving via Back needs no save.
 *
 * ### The press is latched before the draw, not after
 *
 *      pressed = DrawButtonNew(&BUTTON_1X1_1D, 0xf0, 0xa0, 1)
 *      if (pressed) pressed = (FE_FadeAdd == 0.0f)
 *      ... draw everything ...
 *      if (pressed) PushFETaskDeferred(0x19)
 *
 * The button is drawn first and its result carried through the whole frame
 * before being acted on, so the screen always draws one more complete frame in
 * its old state after the tap.
 *
 * The Back button is the usual `BUTTON_BACK` at `(0x1a7, 0x130)` with
 * `GameText(7)` at `(423, 296)` -- identical placement to
 * `FE_Task_Select_Leaderboard`, so that pair is a shared front-end convention
 * rather than a per-screen choice.
 */
void FE_Task_About_Usage_Sharing(void)
{
    long pressed;
    long back;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    pressed = DrawButtonNew(&BUTTON_1X1_1D, 0xf0, 0xa0, 1);
    if (pressed)
        pressed = (FE_FadeAdd == 0.0f);

    usprintf(strBuf, UC("%s : %s"),
             GameTextNoHeader(0xd9),
             GameTextNoHeader(Settings[9] != 0 ? 0xe1 : 0xe2));

    limeDrawFONT(&GameFont, limeUC(strBuf),
                 (float)FE_X(240.0f), (float)FE_Y(64.0f),
                 1, FE_WidthScale, fontcol);

    limeDrawFONT(&GameFont,
                 GameText(Settings[9] != 0 ? 0xaf : 0xb0),
                 240.0f * FE_WidthScale + FE_XC, (float)FE_Y(152.0f),
                 1, FE_WidthScale, fontcol);

    if (pressed == 1)
        PushFETaskDeferred(0x19);

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(7),
                 (float)FE_X(423.0f), (float)FE_Y(296.0f),
                 1, FE_WidthScale, fontcol);

    if (back)
        PopFETaskDeferred();
}


extern BUTTONNEW BUTTON_BOXRT;          /* 0x0010049c */
extern long *Player2NumButtonsP;        /* pointer slot -> 0x0010de68 */
extern long  currentAchievementPage;    /* 0x000ff96c */

void Reset_Stats(void);
void Write_Stats(void);
void Reset_SaveData(void);
void achievementsReset(void);
void ResetSettingsData(void);
void Reset_PresetButtonData(void);
void limeStopTune(void);
void limePlayTune(const char *file, long vol, long arg);


/* ------------------------------------------- FE_Task_ResetAllDataConfirmation
 *
 * armv7 0x00015cbc, 776 bytes.  **Complete.**
 *
 * "Are you sure?" for wiping every saved thing. Two box buttons -- `BOXLT` at
 * `(0x9c, 0xa0)` for yes and `BOXRT` at `(0x145, 0xa0)` for no -- with
 * `GameText(0xeb)` at 156 and `GameText(0xec)` at 325, both at y 152, plus the
 * prompt at `GameText(0x11b)`, y 52, and a heading at y 240.
 *
 * ### What "reset all" actually resets, in order
 *
 *      Reset_Stats()               Write_Stats()
 *      Reset_SaveData()
 *      achievementsReset()         Write_AchievementsData()
 *      ResetSettingsData()         Write_SettingsData()
 *      Reset_PresetButtonData()    Write_PresetButtonData()
 *
 * Four reset/write pairs -- **except `Reset_SaveData`, which is never followed
 * by a write here**. The save file is left holding the old data until something
 * else writes it. That asymmetry is the one thing in this function a port could
 * get wrong without noticing, because everything looks correct until the app is
 * killed before the next save.
 *
 * Then two fixups that are not part of any reset function:
 *
 *      *Player2NumButtons = 5;
 *      currentAchievementPage = 0;
 *
 * **`Player1NumButtons` is not touched.** So a factory reset leaves player one
 * on whatever button count they had and forces player two to five.
 *
 * ### The music is handled from both ends
 *
 *      Settings[2] != 0  ->  limeStopTune() before the reset
 *      Settings[2] == 0  ->  after the reset, limePlayTune("MainMenu.mp3",
 *                            (long)MusicVol[Settings[2]], ...)
 *
 * -- the branch is taken on the value **before** `ResetSettingsData` runs and
 * the tune is restarted with the value **after**, so a reset that changes
 * `Settings[2]` starts the menu music at the new volume without a stop.
 *
 * Both the confirm and the cancel paths end in `PopFETaskDeferred()`, and both
 * are gated on `FE_FadeAdd == 0` in the usual way.
 */
void FE_Task_ResetAllDataConfirmation(void)
{
    long yes, no;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    limeDrawFONT(&GameFont, GameText(0x11c),
                 (float)FE_X(240.0f), (float)FE_Y(240.0f),
                 1, FE_WidthScale, fontcol);

    limeDrawFONT(&GameFont, GameText(0x11b),
                 (float)FE_X(240.0f), (float)FE_Y(52.0f),
                 1, FE_WidthScale, fontcol);

    yes = DrawButtonNew(&BUTTON_BOXLT, 0x9c,  0xa0, 1);
    no  = DrawButtonNew(&BUTTON_BOXRT, 0x145, 0xa0, 1);

    if (no && FE_FadeAdd == 0.0f) {
        limeDrawFONT(&GameFont, GameText(0xeb), (float)FE_X(156.0f),
                     (float)FE_Y(152.0f), 1, FE_WidthScale, fontcol);
        limeDrawFONT(&GameFont, GameText(0xec), (float)FE_X(325.0f),
                     (float)FE_Y(152.0f), 1, FE_WidthScale, fontcol);
        PopFETaskDeferred();
        return;
    }

    limeDrawFONT(&GameFont, GameText(0xeb), (float)FE_X(156.0f),
                 (float)FE_Y(152.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0xec), (float)FE_X(325.0f),
                 (float)FE_Y(152.0f), 1, FE_WidthScale, fontcol);

    if (!yes)
        return;

    if (Settings[2] != 0)
        limeStopTune();

    Reset_Stats();
    Write_Stats();
    Reset_SaveData();               /* no Write_SaveData -- see above */
    achievementsReset();
    Write_AchievementsData();
    ResetSettingsData();
    Write_SettingsData();
    Reset_PresetButtonData();
    Write_PresetButtonData();

    *Player2NumButtonsP = 5;        /* player ONE is left alone */

    if (Settings[2] != 0)
        limePlayTune("MainMenu.mp3", (long)MusicVol[Settings[2]], 0);
    else
        currentAchievementPage = 0;

    PopFETaskDeferred();
}


/* --------------------------------------------------- FE_Task_Catagory_Select
 *
 * armv7 0x000075ec, 748 bytes.  **Complete.**  (The spelling is the binary's.)
 *
 * Training's category picker: three choices on a 1x3 page, and Back.
 *
 *      1 -> TrainingCatagory = 0
 *      2 -> TrainingCatagory = 1
 *      3 -> TrainingCatagory = 2
 *
 * and each of the three does the same two things afterwards: start the fade
 * out (`FE_FadeAdd = -0.033333335f`) and `FadeMusicOut = 1`. The labels are
 * `GameText(0xee)`, `0xef` and `0xf2` -- note the third is not `0xf0`, so the
 * three strings are not contiguous in the text table.
 *
 * ### The transition happens on a later frame, not on the click
 *
 *      if (FE_FadeAdd == 0.0f && FE_Fade == 0.0f) {
 *          Character2 = Character1;
 *          CurrentTask = 4;
 *          PopFETask(); PopAllFETasksDeferred(0);
 *          VSWait = 0;
 *          Write_SaveData();
 *      }
 *
 * Both conditions together mean "the fade has finished AND the screen is
 * black": `FE_FadeAdd` back to zero is the fade having stopped, `FE_Fade` at
 * zero is it having reached the end rather than having been cancelled. The
 * click only arms it; this block runs on whichever later frame satisfies both.
 *
 * **`Character2 = Character1`** -- training puts the player's character on
 * both sides. That is also why nothing here picks an opponent.
 *
 * The check runs on every frame including the ones where Back was pressed, so
 * `PopFETaskDeferred()` and this block can both happen in one frame.
 */
extern long TrainingCatagory;           /* 0x0017809c */
extern long FadeMusicOut;               /* 0x0010dee8 */

void Write_SaveData(void);

void FE_Task_Catagory_Select(void)
{
    long choice, back;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    choice = drawPage1x3Small();

    limeDrawFONT(&GameFont, GameText(0xee), (float)FE_X(240.0f),
                 (float)FE_Y(82.0f),  1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0xef), (float)FE_X(240.0f),
                 (float)FE_Y(152.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0xf2), (float)FE_X(240.0f),
                 (float)FE_Y(222.0f), 1, FE_WidthScale, fontcol);

    if (choice == 1 || choice == 2 || choice == 3) {
        TrainingCatagory = choice - 1;
        FE_FadeAdd = -0.033333335f;
        FadeMusicOut = 1;
    }

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(7), (float)FE_X(423.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (back)
        PopFETaskDeferred();

    if (FE_FadeAdd == 0.0f && FE_Fade == 0.0f) {
        Character2 = Character1;
        CurrentTask = 4;
        PopFETask();
        PopAllFETasksDeferred(0);
        VSWait = 0;
        Write_SaveData();
    }
}


/* ------------------------------------------------------------- Task_FEDestroy
 *
 * armv7 0x0001b1fc, 848 bytes.  **Complete.**
 *
 * Tears the whole front end down on the way into a fight. Almost all of it is
 * a flat list of `limeDeleteTexture` calls, and the interesting parts are the
 * three places where the list is NOT flat.
 *
 * ### The array bounds confirm the character count independently
 *
 *      CharacterVSTexture   0x00183d80 .. 0x00183de8   0x68 = 26 pointers
 *      CharacterVSTexture2  0x00183de8 .. 0x00183e50   0x68 = 26 pointers
 *
 * and the loop walks indices 1..25 after doing 0 by hand. Twenty-six, the same
 * number `Players.c` measured from the gap between `FECharacters` and the next
 * symbol. Two unrelated pieces of the binary agreeing on 26 is what makes it a
 * fact rather than a reading.
 *
 *      FireLogo             0x00183e54   ten pointers
 *      TowerPortraitTexture 0x00183e88   twenty-eight pointers
 *      SpotlightTextures    0x00183f14   two pointers
 *
 * all measured the same way, from the loop bound and the next symbol.
 *
 * ### Four sound handles are never released
 *
 *      limeDeleteSound(SFXHandle[0])
 *      for (i = 4; i <= 25; i++) limeDeleteSound(SFXHandle[i])
 *
 * Indices **1, 2 and 3 are skipped**, and index 26 -- the "Gstart" handle
 * `Task_LoadGeneralData` loads at boot -- is past the end of the loop. Whether
 * those four are freed somewhere else is not established; nothing found so far
 * frees them. Four handles is not a lot, but this function runs on every entry
 * into a fight, so if they are genuinely leaked it is per fight, not once.
 *
 * ### The music is stopped only when it was on
 *
 *      if (Settings[2]) limeStopTune();
 *
 * `Settings[2]` is the music volume index, and 0 is muted. So a player who
 * turned music off -- or whose own music turned it off, via
 * `limeCheckForUserMusic` at boot -- skips the stop entirely.
 *
 * Ends by handing control on: `CurrentTask = 8`, `NextTask = 5`.
 */
extern void *ButtonsTPage;             /* pointer slot */
extern void **FEBits3;                  /* pointer slot */
extern void **SmokeTexture;             /* pointer slot */
extern void **FBIconTexture;            /* pointer slot */
extern void **FBLoginTexture;           /* pointer slot */
extern void **FBLogoutTexture;          /* pointer slot */
extern void **GreenFrameTexture;        /* pointer slot */
extern void **RedFrameTexture;          /* pointer slot */

extern void *CharacterVSTexture[26];    /* 0x00183d80 */
extern void *CharacterVSTexture2[26];   /* 0x00183de8 */
extern void *OrangeTexture;             /* 0x00183e50 */
extern void *FireLogo[10];              /* 0x00183e54 */
extern void *LightningTexture;          /* 0x00183e84 */
extern void *TowerPortraitTexture[28];  /* 0x00183e88 */
extern void *FloorTexture;              /* 0x00183ef8 */
extern void *BricksTexture;             /* 0x00183efc */
extern void *MainMenuBGTexture;         /* 0x00183f00 */
extern void *GameOverTopTexture;        /* 0x00183f04 */
extern void *GameOverBottomTexture;     /* 0x00183f08 */
extern void *MetalScreenTexture;        /* 0x00183f0c */
extern void *VSTexture;                 /* 0x00183f10 */
extern void *SpotlightTextures[2];      /* 0x00183f14 */
extern void *KodesTexture;              /* 0x00183f1c */
extern void *MainLogoTexture;           /* 0x00183f20 */
extern void *SelectBGTexture;           /* 0x00183f24 */
extern void *PortraitBorderTexture;     /* 0x00183f2c */

extern long  NextTask;                  /* pointer slot -> 0x0015058c */

void FreeFrontEndCharacters(void);
void limeDeleteSound(long handle);
void limeDeleteTexture(void *tex);

int  stage_menu_keeps_tune(void);      /* runtime/debug_menu.c, port */

void Task_FEDestroy(void)
{
    int i;

    FadeMusicOut = 0;
    CharacterConfirmed = -1;
    CharacterSelected  = -1;

    /* Port, not in the binary: STAGE SELECT comes next and the select
     * screen's tune plays on through it */
    if (Settings[2] && !stage_menu_keeps_tune())
        limeStopTune();

    FreeFrontEndCharacters();

    /* Sounds. Note where this starts and where it stops. */
    limeDeleteSound(SFXHandle[0]);
    for (i = 4; i <= 25; i++)
        limeDeleteSound(SFXHandle[i]);

    limeDeleteTexture(CharacterVSTexture[0]);
    limeDeleteTexture(CharacterVSTexture2[0]);
    for (i = 1; i < 26; i++) {
        limeDeleteTexture(CharacterVSTexture[i]);
        limeDeleteTexture(CharacterVSTexture2[i]);
    }

    limeDeleteTexture(ButtonsTPage);
    limeDeleteTexture(OrangeTexture);
    for (i = 0; i < 10; i++)
        limeDeleteTexture(FireLogo[i]);

    limeDeleteTexture(*FEBits1);
    limeDeleteTexture(*FEBits2);
    limeDeleteTexture(*FEBits3);
    limeDeleteTexture(*FEBackground);
    limeDeleteTexture(SpotlightTextures[0]);
    limeDeleteTexture(SpotlightTextures[1]);

    limeDeleteTexture(KodesTexture);
    limeDeleteTexture(MainMenuBGTexture);
    limeDeleteTexture(GameOverTopTexture);
    limeDeleteTexture(GameOverBottomTexture);
    limeDeleteTexture(MetalScreenTexture);
    limeDeleteTexture(VSTexture);
    limeDeleteTexture(FENew1Texture);
    limeDeleteTexture(Vortex1Texture);
    limeDeleteTexture(Vortex2Texture);
    limeDeleteTexture(LightningTexture);

    limeDeleteTexture(TowerPortraitTexture[0]);
    for (i = 1; i < 28; i++)
        limeDeleteTexture(TowerPortraitTexture[i]);

    limeDeleteTexture(FloorTexture);
    limeDeleteTexture(BricksTexture);
    limeDeleteTexture(*SmokeTexture);
    limeDeleteTexture(MainLogoTexture);
    limeDeleteTexture(SelectBGTexture);
    limeDeleteTexture(PortraitBorderTexture);
    limeDeleteTexture(*FBIconTexture);
    limeDeleteTexture(*FBLoginTexture);
    limeDeleteTexture(*FBLogoutTexture);
    limeDeleteTexture(*GreenFrameTexture);
    limeDeleteTexture(*RedFrameTexture);

    DestroyFEMeshSets();

    CurrentTask = 8;
    NextTask   = 5;
}


/* --------------------------------------------- FE_Task_Manage_Social_Features
 *
 * armv7 0x00012e28, 760 bytes.  **Complete.**
 *
 * Two privacy toggles on one page, with Back. Together with
 * `FE_Task_About_Usage_Sharing` (`Settings[9]`) this accounts for
 * `Settings[7]`, `[8]` and `[9]` -- the three consecutive words at the end of
 * the settings block are the three things the game asks permission for.
 *
 *      Settings[8]   toggled by choice 1, label drawn at y = 60
 *      Settings[7]   toggled by choice 2, label drawn at y = 160
 *
 * Both toggle with `x ^= 1`, and both use the same pair of strings for their
 * state -- `GameText(0xe1)` for on and `0xe2` for off, the same two
 * `FE_Task_About_Usage_Sharing` uses. The headings are `0xe8` and `0x396`.
 *
 * ### The network check is cached in a sentinel, and never invalidated
 *
 *      if (socialConnectionAvailable == -1)
 *          socialConnectionAvailable = EASDK_ConnectedToNetwork();
 *
 * -1 means "not asked yet"; 0 and 1 are real answers. So the network is
 * probed on the first frame this screen is ever shown and the answer is kept
 * from then on. Nothing in this function ever writes -1 back, so losing or
 * gaining connectivity while the game runs does not change what this screen
 * believes -- unlike `FE_Task_Select_Leaderboard`, which sets its own
 * `leaderboardsConnectionAVailable` back to -1 on every frame and therefore
 * re-probes constantly. Two screens, two opposite policies.
 *
 * Note also that the answer is never *used* here. It is computed, cached, and
 * the page draws the same either way.
 *
 * ### Leaving saves, twice over
 *
 * Choice 5 -- the page's own confirm -- and the Back button both do
 * `PopFETaskDeferred(); Write_SettingsData();`. Written out twice in the
 * original, which is why pressing both in one frame would save twice.
 */
extern long socialConnectionAvailable;  /* 0x00100e2c */

void FE_Task_Manage_Social_Features(void)
{
    long choice, back;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    if (socialConnectionAvailable == -1)
        socialConnectionAvailable = EASDK_ConnectedToNetwork();

    choice = drawPage2x1Wide(0, 0);

    limeDrawFONT(&GameFont, GameText(0xe8), (float)FE_X(240.0f),
                 (float)FE_Y(44.0f), 1, FE_WidthScale, fontcol);

    limeDrawFONT(&GameFont, GameText(Settings[8] ? 0xe1 : 0xe2),
                 (float)FE_X(240.0f), (float)FE_Y(60.0f),
                 1, FE_WidthScale, fontcol);

    limeDrawFONT(&GameFont, GameText(0x396), (float)FE_X(240.0f),
                 (float)FE_Y(144.0f), 1, FE_WidthScale, fontcol);

    limeDrawFONT(&GameFont, GameText(Settings[7] ? 0xe1 : 0xe2),
                 (float)FE_X(240.0f), (float)FE_Y(160.0f),
                 1, FE_WidthScale, fontcol);

    if (choice == 1) {
        Settings[8] ^= 1;
    } else if (choice == 2) {
        Settings[7] ^= 1;
    } else if (choice == 5) {
        PopFETaskDeferred();
        Write_SettingsData();
    }

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(7), (float)FE_X(423.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (back) {
        PopFETaskDeferred();
        Write_SettingsData();
    }
}


/* -------------------------------------------------------- RenderFECharacters
 *
 * armv7 0x00009568, 1080 bytes.  **Complete.**
 *
 * Draws the one or two characters that stand on the front-end screens -- the
 * select screen, the versus screen -- in 3D, over whatever 2D background was
 * already drawn. The two arguments are character indices, and -1 in either
 * slot means "nobody there".
 *
 * ### The whole camera is exposed as debug sliders
 *
 *      LIME_Slider(1, &FECAMPOSX,        "camx",      -10,  10, 0, 0)
 *      LIME_Slider(1, &FECAMPOSY,        "camy",      -10,  10, 0, 0)
 *      LIME_Slider(1, &FECAMPOSZ,        "camz",      -10,  10, 0, 0)
 *      LIME_Slider(1, &CameraLookAt[0],  "atx",      -100, 100, 0, 0)
 *      LIME_Slider(1, &CameraLookAt[1],  "aty",      -100, 100, 0, 0)
 *      LIME_Slider(1, &CameraLookAt[2],  "atz",      -100, 100, 0, 0)
 *      LIME_Slider(1, SceneGroundOffset, "groundoff", -100, 100, 0, 0)
 *
 * Seven sliders, still in the shipped binary. **These call sites are what
 * fixed `LIME_Slider`'s signature** -- decomp/lime/DS_DebugWin.c could see
 * that it took seven arguments but not what they were, because the values only
 * pass through it. Here they are named, ranged and typed, all at once.
 *
 * The camera itself is then placed by hand every frame:
 *
 *      FECamPos[0]     = FECAMPOSX + FEPlayer1Offset      (slot 0)
 *                      = FEPlayer2Offset - FECAMPOSX      (slot 1)
 *      FECamPos[1]     = FECAMPOSY
 *      FECamPos[2]     = FECAMPOSZ
 *      CameraLookAt    = { FECamPos[0], FECAMPOSY + 1.0f, FECAMPOSZ }
 *
 * The target is the camera's own position lifted by exactly 1.0 -- a level
 * shot aimed one unit up, which is what puts a standing fighter's chest in the
 * middle of the frame instead of their feet. **The X offset is applied with
 * opposite sign for the two slots**, and it is the offset that moves, not the
 * camera: the second character is framed from the mirror-image position.
 *
 * ### The mirroring, and the flag that goes with it
 *
 * The second character is drawn with its X offset negated, then
 * `glScalef(-1, 1, 1)`, and around that scale the character's `+0x540` is set
 * to 0 and then back to 1. Setting the flag back to 1 *after* the mirroring
 * scale is what tells the renderer this one is inside a negative-determinant
 * matrix -- the same condition that needs `glCullFace(GL_FRONT)`, documented in
 * `runtime/demo.c`. Front-end and in-game agree on the convention.
 *
 * ### The per-character scale comes from the character definition
 *
 *      scale = PlayerDefs[FEChars[i]].field04 * PlayerSize
 *      glScalef(scale, scale, scale)
 *      glRotatef(90, 1, 0, 0)
 *
 * `PLAYERDEF` stride 52 again, and its `+0x04` is a per-character size
 * multiplier -- so the roster is not all one height, and the difference is
 * data, not art. The 90 degree rotation about X is the Z-up to Y-up flip the
 * whole front end uses.
 *
 * ### Same character on both sides gets the alternate skin
 *
 *      char->field528 = anim->field14                 (the default skin)
 *      if (both slots hold the same character)
 *          char->field528 = anim->field24             (the alternate)
 *
 * `field14` and `field24` are the two skins; `RenderPlayer` reads `field528`
 * as the one to use. Which side gets the alternate depends on the mode:
 *
 *      GameMode != 1   slot 1 takes it
 *      GameMode == 1   isParent() ? slot 1 : slot 0
 *
 * In a network versus the HOST keeps the default and the guest gets the
 * alternate -- decided by `isParent`, so both machines agree without having to
 * negotiate it. Outside a network game the rule is simply "the one on the
 * right".
 *
 * ### Nothing is drawn until the frames are in memory
 *
 *      if (!HaveFrameInList(&char[0x5f4], char->field664)) continue;
 *
 * so a slot whose animation has not finished loading is skipped for that frame
 * rather than drawn wrong -- which is what makes the select screen tolerable
 * while `Preload1Character` is still working.
 */
#define FE_CHARACTER_STRIDE 0x668

extern long   FEChars[2];               /* 0x0018ed78 */
extern float  SceneGroundOffset;        /* pointer slot -> 0x0014df8c */
extern float  ShadowOffset;             /* pointer slot */
extern float  FECAMPOSX;                /* 0x00101710 */
/* The iPad build's data has the select screen's camera at x 2.3, not 2.9
 * (its _FECAMPOSX): the fighters stand further in. On 4:3 only; 16:9 and
 * 21:9 keep the iPhone's, which leaves room beside the grid (Mary). */
#define FE_CAMPOS_X  (PortIPadTall ? 2.3f : FECAMPOSX)
#define TAG_FE_SPREAD 0.35f             /* port: TAG TEAM's partner, a little out */
#define TAG_FE_BACK  -2.5f              /* and further back */
extern float  FECAMPOSY;                /* 0x00101714 */
extern float  FECAMPOSZ;                /* 0x00101718 */
extern float  FEPlayer1Offset;          /* 0x00183d68 */
extern float  FEPlayer2Offset;          /* 0x00183d64 */
extern char   TheFECharacters[];          /* pointer slot -> 0x0020e634 */
/* PlayerDefs is declared with its struct near the top of this file. */
extern float  PlayerSize;               /* pointer slot */

void ClearDebugWindow(int index);
void LIME_Slider(int window, float *value, const char *label, float lo, float hi, long step, long e);
void LIME_PushMatrix(void);
void LIME_PopMatrix(int count);
void limeGetCurrentModelMatrix(float *out);
void LIME_GLAPI glMatrixMode(unsigned mode);
void LIME_GLAPI glLoadIdentity(void);
void LIME_GLAPI glRotatef(float angle, float x, float y, float z);
long RenderPlayer(void *player, long a, long b);
int  PortPaletteOf(int side, long c1, long c2);  /* port: the colour picker */
int  pal_count(const char *texBase);    /* runtime/palettes.c: colours 3..6 */
int  pal_base(const char *texBase);
TEXTURE *port_pal_texture(TEXTURE *t, int n);   /* runtime/draw_gl.c */

/* Port: colour `pal` of fighter ch from his two sheets: the first, the
 * second, or past 2 his base sheet recoloured (palettes.c) */
int  PortSkinOf(int side, long ch);      /* below */
int  mods_skin_colors(int id);          /* runtime/mods.c */
void mods_skin_prefix(int id, char *out, size_t n);
void *limeLoadTexture(const char *name, long a, long b);   /* as below */

/* the same for `side`'s fighter in an added outfit: its own colour 3..6
 * sheet (mods.c), colour 1 past what it has. `art` the versus portrait,
 * which an outfit has none of: the game's, colour 1. */
static void *pal_sheet_of(int side, int pal, long ch, void *one, void *two, int art)
{
    int skin = ch >= 0 && ch < 26 ? PortSkinOf(side, ch) : 0;

    if (skin) {
        char name[96], pre[16];

        if (art || pal > mods_skin_colors(skin))
            return pal == 2 && !art ? two : one;
        if (pal < 3)
            return pal == 2 ? two : one;
        mods_skin_prefix(skin, pre, sizeof pre);
        snprintf(name, sizeof name, "%s%s_DIFFUSE%d.PNG", pre,
                 PlayerDefs[ch == 0x17 ? 0 : ch].texBase, pal);
        {
            void *t = limeLoadTexture(name, 0, 0);
            return t ? t : one;
        }
    }
    if (pal >= 3 && ch >= 0 && ch < 26)
        return port_pal_texture((TEXTURE *)(pal_base(PlayerDefs[ch == 0x17 ? 0 : ch].texBase) == 1
                                            ? one : two), pal);
    return pal == 2 ? two : one;
}

static void *pal_sheet(int pal, long ch, void *one, void *two)
{
    if (pal >= 3 && ch >= 0 && ch < 26)
        return port_pal_texture((TEXTURE *)(pal_base(PlayerDefs[ch == 0x17 ? 0 : ch].texBase) == 1
                                            ? one : two), pal);
    return pal == 2 ? two : one;
}
int  PortNetPaletteOf(int local, long c_this, long c_other);   /* port */
extern int PortNetPalette[2];
void sendPalettePacket(int pick);       /* limeMPGameSpecific.c, port */
void PortSendMySkin(void);              /* port: below, the SKIN box */

int   PortSkinOf(int side, long ch);    /* port: the SKIN box, below */
void *PortFESkinAnim(long slot, int id);   /* Players.c, port */

static void *P32 fe_lent_own;           /* port: the slot's own fighter */

static void render_fe_slot(int i, long which, float camx, long slot0, long slot1, int skin);
void LIME_GLAPI glClear(unsigned int mask);
static float tag_fe_back;               /* port: TAG TEAM, the partner's camera pulled back */

void RenderFECharacters(long slot0, long slot1)
{
    int i;
    int skin[2];

    FEChars[0] = slot0;
    FEChars[1] = slot1;

    /* port: a fighter shown in a skin that adds is loaded here, before
     * the 3D pass, the first time it is asked for (Players.c) */
    for (i = 0; i < 2; i++) {
        skin[i] = FEChars[i] == -1 ? 0 : PortSkinOf(i, FEChars[i]);
        if (skin[i] && PortFESkinAnim(FEChars[i], skin[i]) == NULL)
            skin[i] = 0;
    }

    LIMEDS_Set3dMode();
    SceneGroundOffset = 0.0f;
    ShadowOffset = 0.0f;
    ClearDebugWindow(1);

    LIME_Slider(1, &FECAMPOSX, "camx", -10.0f, 10.0f, 0, 0);
    LIME_Slider(1, &FECAMPOSY, "camy", -10.0f, 10.0f, 0, 0);
    LIME_Slider(1, &FECAMPOSZ, "camz", -10.0f, 10.0f, 0, 0);
    LIME_Slider(1, &CameraLookAt[0], "atx", -100.0f, 100.0f, 0, 0);
    LIME_Slider(1, &CameraLookAt[1], "aty", -100.0f, 100.0f, 0, 0);
    LIME_Slider(1, &CameraLookAt[2], "atz", -100.0f, 100.0f, 0, 0);
    LIME_Slider(1, &SceneGroundOffset, "groundoff", -100.0f, 100.0f, 0, 0);

    for (i = 0; i < 2; i++) {
        /* Port, not in the binary: TAG TEAM's partner step keeps each
         * team's first fighter on the screen, nearer its edge, beside the
         * partner being chosen -- both fighters a team, as the mod shows */
        if ((GameMode == 6 || GameMode == 1) && PortTag
            && PortTagTeam[i][1] >= 0 && PortTagTeam[i][1] < 26) {
            /* behind the point fighter, further back and a little to the
             * outside, sliding in when picked as player two does; drawn
             * first, the depth then cleared so the two never cut into
             * each other */
            static long last[2] = { -1, -1 };
            static float off[2];
            if (last[i] != PortTagTeam[i][1])
                off[i] = i == 0 ? 4.0f : -4.0f;     /* CS_SLIDE_START */
            last[i] = PortTagTeam[i][1];
            off[i] += (i == 0 ? -0.2f : 0.2f) / limeFPSScaleFactor;   /* CS_SLIDE_IN, _OUT */
            if (i == 0 ? off[i] < 0.0f : off[i] > 0.0f)
                off[i] = 0.0f;
            tag_fe_back = TAG_FE_BACK;
            render_fe_slot(i, PortTagTeam[i][1],
                           i == 0 ? FE_CAMPOS_X + TAG_FE_SPREAD + off[i]
                                  : -FE_CAMPOS_X - TAG_FE_SPREAD + off[i],
                           i == 0 ? PortTagTeam[0][1] : slot0,
                           i == 0 ? slot1 : PortTagTeam[1][1], 0);
            tag_fe_back = 0.0f;
            glClear(0x0100);            /* GL_DEPTH_BUFFER_BIT */
        }
        if (FEChars[i] == -1)
            continue;
        render_fe_slot(i, FEChars[i],
                       i == 0 ? FE_CAMPOS_X + FEPlayer1Offset
                              : FEPlayer2Offset - FE_CAMPOS_X,
                       slot0, slot1, skin[i]);
    }
}

/* One fighter of the select screen, the camera at `camx`: the body of the
 * binary's loop, lifted out so TAG TEAM can draw a second one a side. */
static void render_fe_slot(int i, long which, float camx, long slot0, long slot1, int skin_id)
{
    {
        char  *ch;
        const PLAYERDEF *def;
        void *P32 *anim;
        float  scale;
        int skin[2];

        skin[i] = skin_id;
        FECamPos[0] = camx;

        FECamPos[1] = FECAMPOSY + tag_fe_back;
        FECamPos[2] = FECAMPOSZ;

        CameraLookAt[1] = FECAMPOSY + 1.0f;
        CameraLookAt[2] = FECAMPOSZ;
        CameraLookAt[0] = FECamPos[0];

        SetToUseCamera(FECamPos);

        ch = TheFECharacters + which * FE_CHARACTER_STRIDE;

        if (!HaveFrameInList((const long *)(ch + 0x5f4),
                             *(const long *)(ch + 0x664)))
            return;

        *(long *)ch = which;
        GetCharacterOffsetPos((int)which, (limeVECTOR3 *)(ch + 0x5c8));

        if (i != 0)
            *(float *)(ch + 0x5c8) = -*(float *)(ch + 0x5c8);

        def = &PlayerDefs[which];
        scale = def->scale * PlayerSize;

        LIME_PushMatrix();
        glMatrixMode(0x1700);           /* GL_MODELVIEW */
        glLoadIdentity();
        glScalef(scale, scale, scale);
        glRotatef(90.0f, 1.0f, 0.0f, 0.0f);

        *(long *)(ch + 0x540) = 0;
        if (i != 0) {
            glScalef(-1.0f, 1.0f, 1.0f);
            *(long *)(ch + 0x540) = 1;
        }

        limeGetCurrentModelMatrix((float *)(ch + 0x548));

        *(long *)(ch + 0x578) = *(const long *)(ch + 0x5c8);
        *(long *)(ch + 0x57c) = *(const long *)(ch + 0x5d0);
        *(long *)(ch + 0x580) = *(const long *)(ch + 0x5cc);

        /* `movs r0, #1` sits twelve instructions earlier, hoisted clear of
         * the stores between it and the call. Reading only the instructions
         * next to a `bl` is how this argument went missing. */
        LIME_PopMatrix(1);

        *(float *)(ch + 0x5d8) = 0.65f;
        *(float *)(ch + 0x5dc) = 0.65f;
        *(float *)(ch + 0x5e0) = 0.7f;

        /* port: the slot drawn with the skin's fighter, its own put back
         * after RenderPlayer */
        {
            void *P32 own = *(void *P32 *)(ch + 4);
            void *lent = skin[i] ? PortFESkinAnim(which, skin[i]) : NULL;

            if (lent)
                *(void *P32 *)(ch + 4) = (void *P32)lent;
            fe_lent_own = own;
        }

        anim = *(void *P32 *P32 *)(ch + 4);
        *(void *P32 *)(ch + 0x528) = anim[0x14 / 4];
        *(long *)(ch + 0x52c) = 0;

        if (GameMode == 1) {
            if (slot0 == slot1 && (isParent() ? i != 0 : i == 0))
                *(void *P32 *)(ch + 0x528) = anim[0x24 / 4];
            /* Port, not in the binary: the two sides' colour picks; slot 0
             * is this machine's fighter. Nothing picked: the line above. */
            *(void *P32 *)(ch + 0x528) =
                pal_sheet_of(i, PortNetPaletteOf(i == 0, i == 0 ? slot0 : slot1,
                                                 i == 0 ? slot1 : slot0),
                             i == 0 ? slot0 : slot1, anim[0x14 / 4], anim[0x24 / 4], 0);
        } else {
            if (i != 0 && slot0 == slot1)
                *(void *P32 *)(ch + 0x528) = anim[0x24 / 4];
            /* Port, not in the binary: the select screen's colour picker.
             * With nothing picked it gives the same answer as above. */
            *(void *P32 *)(ch + 0x528) =
                pal_sheet_of(i, PortPaletteOf(i, slot0, slot1), i == 0 ? slot0 : slot1,
                             anim[0x14 / 4], anim[0x24 / 4], 0);
        }

        RenderPlayer(ch, 1, 0);
        *(void *P32 *)(ch + 4) = fe_lent_own;   /* port: the slot's own back */
    }
}


/* ---------------------------------------- FE_Task_About_Usage_Sharing_Confirm
 *
 * armv7 0x000129c0, 1128 bytes.  **Complete.**
 *
 * The "are you sure" screen behind the usage-sharing toggle. It reads
 * `Settings[9]` -- the same word `FE_Task_About_Usage_Sharing` toggles -- and
 * asks the opposite question depending on which way it is currently set.
 *
 *      Settings[9] on    heading GameText(0xaf)   body GameText(0xb1)
 *      Settings[9] off   heading GameText(0xb0)   body GameText(0xb2)
 *
 * ### Chinese and Korean get a different text scale
 *
 *      if (!strcmp(Language, "ZH") || !strcmp(Language, "KO")) {
 *          headingScale = 1.25f;   bodyScale = 1.0f;
 *      } else {
 *          headingScale = 1.0f;    bodyScale = 0.75f;
 *      }
 *
 * Two language codes, compared by `strcmp` against string literals, deciding
 * two font multipliers. CJK glyphs carry more detail per character, so they are
 * drawn a third larger and the body is not shrunk at all. **This is the only
 * place found so far where the layout branches on the language**, and it is
 * worth knowing for the port: a new language with a dense script needs adding
 * here, not just a new text file.
 *
 * ### The OK button is drawn by one thing and tested by another
 *
 * `DrawButtonNew(&BUTTON_OK, 0x39, 0x130, 1)` draws it -- and **its return
 * value is thrown away**. The press is detected instead by a hit test written
 * out by hand right below it:
 *
 *      limeLastTouchScreenX[0] == -1.0f                  (a fresh press)
 *      limeTouchScreenX[0] <= 114.0f * FE_WidthScale
 *      limeTouchScreenY[0] >= limeScreenHeight - 64.0f * FE_HeightScale
 *
 * The Back button, three lines earlier, does use its return value. So one
 * screen contains both conventions, and the hand-rolled one uses numbers
 * (114, 64) that have nothing to do with the button's own drawn position
 * (0x39, 0x130). Any port that moves or resizes this button has to change two
 * unrelated places or the artwork and the touch target come apart.
 *
 * ### The fade suppresses the text but not the buttons
 *
 *      if (FE_FadeAdd < 0.0f) skip the heading and the body
 *
 * Only the text is skipped; the two buttons are still drawn and the touch test
 * still runs while the screen fades out.
 *
 * ### Opting out is logged; opting in is not
 *
 *      if (Settings[9]) EASDK_LogEvent(0x7548, 0, NULL, 0, 0);
 *      Settings[9] ^= 1;
 *      Write_SettingsData();
 *      PopFETaskDeferred();
 *
 * The event fires on the way out only -- EA records the opt-out, and the
 * opt-in is silent. Both write the settings and leave the screen.
 */
extern char Language[10];               /* 0x001ab980 */
extern BUTTONNEW BUTTON_OK;             /* 0x001007a8 */
extern char HelpSpiltText[];            /* 0x00182c84, 256 bytes a line */

/* Five fixed arguments, and the LAST ONE IS A STRING. This screen passes 0
 * for it, which said nothing; FE_Task_Main_Menu passes "OPTIONS", "EXTRAS",
 * "PLAY" and so on, which settles it -- the shape is the same as
 * EASDK_LogEventEnumEnumString. */
void EASDK_LogEvent(long id, long a, const char *s1, long b, const char *s2);
int  strcmp(const char *a, const char *b);

void FE_Task_About_Usage_Sharing_Confirm(void)
{
    float headingScale, bodyScale;
    long  lines, i;
    long  back;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    if (strcmp(Language, "ZH") == 0 || strcmp(Language, "KO") == 0) {
        headingScale = 1.25f;
        bodyScale    = 1.0f;
    } else {
        headingScale = 1.0f;
        bodyScale    = 0.75f;
    }

    if (FE_FadeAdd >= 0.0f) {
        const char *body;

        limeDrawFONT(&GameFont, GameText(Settings[9] ? 0xaf : 0xb0),
                     (float)FE_X(240.0f), (float)FE_Y(32.0f),
                     1, headingScale * FE_WidthScale, fontcol);

        body = GameText(Settings[9] ? 0xb1 : 0xb2);

        CreateWrappedTextArrays(body, HelpSpiltText, &lines,
                                limeScreenWidth - 0x20,
                                &GameFont, bodyScale * FE_WidthScale);

        for (i = 0; i < lines; i++)
            limeDrawFONT(&GameFont, limeUC(&HelpSpiltText[i * 256]),
                         (float)(limeScreenWidth / 2),
                         (float)FE_Y((float)(i * 16 + 0x48)),
                         1, bodyScale * FE_WidthScale, fontcol);
    }

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(0x58), (float)FE_X(423.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (back)
        PopFETaskDeferred();

    /* Drawn, and the result deliberately discarded -- see above. */
    DrawButtonNew(&BUTTON_OK, 0x39, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(0xc), (float)FE_X(57.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (limeLastTouchScreenX[0] == -1.0f
        && limeTouchScreenX[0] <= 114.0f * FE_WidthScale
        && limeTouchScreenY[0] >= (float)limeScreenHeight
                                  + -64.0f * FE_HeightScale) {
        puts("OPTOUT CONFIRMED!");

        if (Settings[9])
            EASDK_LogEvent(0x7548, 0, 0, 0, 0);

        Settings[9] ^= 1;
        Write_SettingsData();
        PopFETaskDeferred();
    }
}


/* ------------------------------------------------- FE_Task_Multiplayer_Summary
 *
 * armv7 0x00015fc0, 1048 bytes.  **Complete.**
 *
 * The lobby both players sit in once a session is up: three options, of which
 * only the guest's third one is ever live for them.
 *
 *      BUTTON_1X3_1 at (0xed, 0x5a)   -> 1   start a fight
 *      BUTTON_1X3_2 at (0xed, 0xa0)   -> 2   back to the menu
 *      BUTTON_1X3_3 at (0xed, 0xe6)   -> 3   end the session
 *
 * ### Only the host can drive the session, and the UI says so twice
 *
 *      interactive = (WaitForOpponent == 0) && isParent()
 *
 * That same expression gates the first two buttons -- computed twice, once
 * per button, from freshly re-read state -- and it also chooses the colour of
 * the first two labels: `fontcol` when it is true, and a **local grey
 * {0.5, 0.5, 0.5, 0.5}** built on the stack when it is false. So the guest sees
 * the same two rows greyed and inert. The third button passes 1 unconditionally
 * and its label always uses `fontcol`: leaving is never taken away from you.
 *
 * ### A press only counts once the fade has stopped
 *
 *      if (DrawButtonNew(...)) choice = (FE_FadeAdd == 0.0f) ? n : 0;
 *
 * Written out separately for all three. A button pressed while the screen is
 * already fading is swallowed, which is what stops a double transition when
 * the player taps twice.
 *
 * ### The heartbeat is a modulo on a frame counter
 *
 *      sendInd++;
 *      if (sendInd % 60 == 22) sendGenericPacket(0x3f800000, 0);
 *
 * One packet every sixtieth frame -- once a second at 60fps -- and at offset
 * **22**, not 0. An offset means this screen's keep-alive does not collide
 * with anything else that fires on a round multiple of 60. The divide is the
 * usual reciprocal multiply, magic `0x88888889` with the add-back and a shift
 * of five: `2290649225 / 2^37` is exactly `1/60`.
 *
 * ### Every frame resets the sync state
 *
 *      resetCountersBeforeMP(); startTime = 0; syncState = 0; readyToSync = 0;
 *
 * unconditionally, before the heartbeat. So the lobby is not just idle -- it
 * actively holds the sync machinery at zero for as long as it is on screen,
 * and whatever the network layer was mid-way through is discarded once per
 * frame. That is why entering a fight from here always starts from a clean
 * sync rather than from whatever the lobby left behind.
 *
 * ### The three exits
 *
 *      1  requestedLevel = getRandomLevel(); PopFETaskDeferred();
 *         resetCharacterSelection(); enableHeartbeat(3);
 *         sendFEMenuPacket(-1) x3
 *      2  PopFETaskDeferred2(); sendFEMenuPacket(-2) x3;
 *         resetCharacterSelection(); enableHeartbeat(3)
 *      3  PopAllFETasksDeferred(0); disableHeartbeat(); endMP()
 *
 * **The menu packet is sent three times, not once**, on both of the first two
 * paths -- there is no loop, it is written out three times. This is an
 * unreliable channel and the sender is spamming the transition rather than
 * waiting for an acknowledgement. A port with a reliable transport can send it
 * once; a port that keeps the original protocol must keep all three, because
 * the receiver is presumably tolerant of duplicates precisely because of this.
 *
 * All three paths then bump `thisSessionId` and set `startDebug = 1`, and all
 * three are reached only after `dumpStack()` -- a debug routine still wired
 * into the shipped release build.
 */
extern long  pressedPlay;               /* 0x000ff824 */
extern long  opponentPressedPlay;       /* 0x000ff828 */
extern long  WaitForOpponent;           /* pointer slot -> 0x0010df18 */
extern long *startTime;                 /* pointer slot */
extern long *syncState;                 /* pointer slot */
extern long *readyToSync;               /* pointer slot */
extern long  sendInd;                   /* 0x00100ebc */
extern long *requestedLevel;            /* pointer slot */
extern long  thisSessionId;             /* 0x000ff81c */
extern long  startDebug;                /* 0x000ff800 */

void sendGenericPacket(long a, long b);
void enableHeartbeat(long mode);
void disableHeartbeat(void);
void sendFEMenuPacket(long item);
void endMP(void);

void FE_Task_Multiplayer_Summary(void)
{
    /* C.381, four words on the stack. The greyed-out label colour. */
    float grey[4];
    long  choice;
    long  live;

    grey[0] = 0.5f;
    grey[1] = 0.5f;
    grey[2] = 0.5f;
    grey[3] = 0.5f;

    /* Port, not in the binary: an online fight from the ONLINE screen
     * ends back in it, not on this summary (Mary) */
    if (PortOnlineBackToLobby(0))
        return;

    pressedPlay = 0;
    opponentPressedPlay = 0;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    choice = 0;

    live = (WaitForOpponent == 0) && isParent();
    if (DrawButtonNew(&BUTTON_1X3_1, 0xed, 0x5a, (int)live))
        choice = (FE_FadeAdd == 0.0f) ? 1 : 0;

    live = (WaitForOpponent == 0) && isParent();
    if (DrawButtonNew(&BUTTON_1X3_2, 0xed, 0xa0, (int)live)) {
        if (FE_FadeAdd == 0.0f)
            choice = 2;
    }

    if (DrawButtonNew(&BUTTON_1X3_3, 0xed, 0xe6, 1)) {
        if (FE_FadeAdd == 0.0f)
            choice = 3;
    }

    if (WaitForOpponent == 0 && isParent()) {
        limeDrawFONT(&GameFont, GameText(0xf7), (float)FE_X(235.0f),
                     (float)FE_Y(82.0f), 1, FE_WidthScale, fontcol);
        limeDrawFONT(&GameFont, GameText(0xc6), (float)FE_X(235.0f),
                     (float)FE_Y(152.0f), 1, FE_WidthScale, fontcol);
    } else {
        limeDrawFONT(&GameFont, GameText(0xf7), (float)FE_X(235.0f),
                     (float)FE_Y(82.0f), 1, FE_WidthScale, grey);
        limeDrawFONT(&GameFont, GameText(0xc6), (float)FE_X(235.0f),
                     (float)FE_Y(152.0f), 1, FE_WidthScale, grey);
    }

    limeDrawFONT(&GameFont, GameText(0xc7), (float)FE_X(235.0f),
                 (float)FE_Y(222.0f), 1, FE_WidthScale, fontcol);

    resetCountersBeforeMP();
    *startTime   = 0;
    *syncState   = 0;
    *readyToSync = 0;

    sendInd++;
    if (sendInd % 60 == 22) {
        /* 0x3f800000 is the bit pattern of 1.0f, but it is forwarded to
         * sendPacket as a raw payload word and nothing on the way reads it as
         * a number -- so it stays the bits. */
        sendGenericPacket(0x3f800000, 0);
    }

    if (choice == 0)
        return;

    dumpStack();

    if (choice == 1) {
        *requestedLevel = getRandomLevel();
        PopFETaskDeferred();
        resetCharacterSelection();
        enableHeartbeat(3);
        sendFEMenuPacket(-1);
        sendFEMenuPacket(-1);
        sendFEMenuPacket(-1);
        dumpStack();
        thisSessionId++;
        startDebug = 1;
    } else if (choice == 2) {
        PopFETaskDeferred2();
        sendFEMenuPacket(-2);
        sendFEMenuPacket(-2);
        sendFEMenuPacket(-2);
        resetCharacterSelection();
        enableHeartbeat(3);
        thisSessionId++;
        startDebug = 1;
    } else if (choice == 3) {
        PopAllFETasksDeferred(0);
        disableHeartbeat();
        endMP();
        thisSessionId++;
        startDebug = 1;
    }
}


/* ------------------------------------------------------ FE_Task_Continue_Screen
 *
 * armv7 0x0000a6b0, 1188 bytes.  **Complete.**
 *
 * "CONTINUE?" with a ten-second countdown. Two hand-drawn touch areas rather
 * than `BUTTONNEW` objects, a black fill under two sprite halves, and a number
 * that counts down in real time.
 *
 * ### The countdown is in seconds, per frame, from a double literal
 *
 *      KontinueTime += -0.016666666666666666 / limeFPSScaleFactor
 *      if (KontinueTime <= 0.0f) KontinueTime = 0.0f
 *
 * **-1/60 exactly**, computed in double precision and stored back as a float.
 * `limeFPSScaleFactor` divides it, so the countdown is wall-clock seconds and
 * not frames -- a slower device counts down at the same rate. `QuitAsLose`
 * starts it at 19.999001f, so the "ten seconds" is really twenty.
 *
 * The number shown is `(long)KontinueTime + 1`, so it reads 20 down to 1 and
 * then the string switches to a literal `"0"` rather than formatting it -- the
 * `+1` would have shown 1 for the whole of the last second otherwise.
 *
 * ### The two buttons are `TouchAreaWH`, not `DrawButtonNew`
 *
 *      yes  at (0x10,  0xb8) size 0xd0 x 0x66
 *      no   at (0x100, 0xb8) size 0xd0 x 0x66
 *
 * `TouchAreaWH` returns 2 for "finger down inside" and 1 for "released
 * inside", and the 2 case draws an 11-pixel red highlight over the area. So
 * the pressed state here is drawn by the screen, not by a button object --
 * this is the older of the two UI conventions in the front end, and the one
 * `FE_Task_About_Usage_Sharing_Confirm` half-reverts to.
 *
 * ### "No" also fires when the clock runs out
 *
 *      if (no == 1 || KontinueTime == 0.0f) { if (FE_FadeAdd == 0) action = 2; }
 *
 * One condition, two causes: releasing on "no", or the timer reaching zero.
 * They are the same code path, which is why letting the clock run out lands
 * you in exactly the state declining would have.
 *
 *      action 1 (continue)  PushFETaskDeferred(0x1b), then log 0x754a
 *      action 2 (give up)   PopAllFETasksDeferred(0), GameStarted = 0,
 *                           PopulateTower(), Destiny = -1, Stage = 0,
 *                           Write_SaveData()
 *
 * Giving up **rebuilds the tower** rather than just leaving it: `PopulateTower`
 * reshuffles the ladder, so the run you declined cannot be resumed by going
 * back in. `Destiny = -1` is the "no tower" value, the same one `QuitAsWin`
 * writes when a tower is cleared.
 *
 * Both actions are gated on `FE_FadeAdd == 0.0f` -- a press during a fade does
 * nothing, as everywhere else in the front end.
 */
extern float KontinueTime;              /* 0x000ff960 */
extern const char *DestinyNames[];        /* 0x00176760, 108 bytes */

int  sprintf(char *dst, const char *fmt, ...);


/* Port, not in the binary: the continue screen and Arcade's continue / new
 * game (FE_Task_Continue_Screen, FE_Task_Single_Player) on the wide screens.
 * The device spreads its two sheets over the whole screen; wider shapes
 * stretched them (Mary).
 *
 *   - With the player's own picture for them -- in "aditional textures"
 *     beside res: CONTINUE.png, the whole screen at 16:9, and
 *     CONTINUE_21x9.png for 21:9, ULTIMATE, the band and both frames in one
 *     (Mary's) -- that picture replaces both sheets, over the screen's
 *     height, centred, never stretched (21:9 without its own takes the
 *     16:9 one); the frames' texts and red boxes go where its frames are.
 *   - Without it, on 16:9: the sheets as on 3:2, centred.
 *
 * Other shapes draw them as the device did. */
void *limeLoadTexture(const char *name, long a, long b);
TEXTURE *lime_load_extra_texture(const char *file);

/* The pictures and where their frames are: x of the left and right frame,
 * their widths, y and height, and the texts' centres, in the menus' 480 x
 * 320 units (the picture is centred as the 480 are). CONTINUE.png, 1920 x
 * 1080: frames x 240-910 and 1008-1684, y 589-956. CONTINUE_21x9.png, 1584
 * x 672: x 366-762 and 822-1240, y 366-596. */
static const struct {
    const char *file;
    float aspect;                       /* the picture's width / height */
    int   lx, rx, lw, rw, y, h;
    float tl, tr;
} k_cart[2] = {
    { "CONTINUE.png",      16.0f / 9.0f,   27, 254, 200, 200, 175, 109, 126.0f, 354.0f },
    { "CONTINUE_21x9.png", 1584.0f / 672.0f, 37, 254, 189, 199, 174, 110, 131.0f, 354.0f },
};
static int g_cart;                      /* the one PortContinueArt gave */

static TEXTURE *PortContinueArt(void)
{
    static TEXTURE *art[2];
    static int      tried[2];
    float a = (float)limeScreenWidth / (float)limeScreenHeight;
    int i;

    if (!PortWideMenus || a < 1.7f || (FE_CurrentTask != 2 && FE_CurrentTask != 29))
        return NULL;
    for (i = a > 2.1f ? 1 : 0; i >= 0; i--) {
        if (!tried[i]) {
            tried[i] = 1;
            art[i] = lime_load_extra_texture(k_cart[i].file);
        }
        if (art[i]) {
            g_cart = i;
            return art[i];
        }
    }
    return NULL;
}

int Port16x9Centred(void)
{
    float a = (float)limeScreenWidth / (float)limeScreenHeight;

    if (PortContinueArt())
        return 1;
    return PortWideMenus && a > 1.7f && a < 1.8f
           && (FE_CurrentTask == 2 || FE_CurrentTask == 29);
}

/* Where the picture's frames are (1920x1080: x 240-910 and 1008-1684,
 * y 589-956), in the menus' 480 x 320 units: the picture is 568.9 of them
 * wide (320 x 16 / 9) and centred as the 480 are. */
#define PC_ON      (PortContinueArt() != NULL)
#define PC_LX(v)   (PC_ON ? k_cart[g_cart].lx : (v))
#define PC_RX(v)   (PC_ON ? k_cart[g_cart].rx : (v))
#define PC_Y(v)    (PC_ON ? k_cart[g_cart].y : (v))
#define PC_LW(v)   (PC_ON ? k_cart[g_cart].lw : (v))
#define PC_RW(v)   (PC_ON ? k_cart[g_cart].rw : (v))
#define PC_H(v)    (PC_ON ? k_cart[g_cart].h : (v))
#define PC_TL(v)   (PC_ON ? k_cart[g_cart].tl : (v))
#define PC_TR(v)   (PC_ON ? k_cart[g_cart].tr : (v))

static void PortDrawGameOverTop(const float *col)
{
    TEXTURE *art = PortContinueArt();
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight;

    if (art) {                          /* the screen's height, centred */
        float w = H * k_cart[g_cart].aspect;

        limeDrawSprite(art, (W - w) * 0.5f, 0.0f, w, H, 0.0f, 0.0f, 1.0f, 1.0f, col);
        return;
    }
    if (Port16x9Centred()) {
        float wc = H * 1.5f;

        limeDrawSprite((TEXTURE *)GameOverTopTexture, (W - wc) * 0.5f, 0.0f,
                       wc, H, 0.0f, 0.0f, 1.0f, 0.75f, col);
        return;
    }
    limeDrawSprite((TEXTURE *)GameOverTopTexture, 0.0f, 0.0f, W, H,
                   0.0f, 0.0f, 1.0f, 0.75f, col);
}

static void PortDrawGameOverBottom(float y, const float *col)
{
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight;

    if (PortContinueArt())
        return;                         /* the picture has the frames */
    if (Port16x9Centred()) {
        float wc = H * 1.5f;
        limeDrawSprite((TEXTURE *)GameOverBottomTexture, (W - wc) * 0.5f, y,
                       wc, H, 0.0f, 0.0f, 1.0f, 0.75f, col);
        return;
    }
    limeDrawSprite((TEXTURE *)GameOverBottomTexture, 0.0f, y, W, H,
                   0.0f, 0.0f, 1.0f, 0.75f, col);
}

/* TWO arguments -- see the note in GameCode.c. Every call site loads r0 with
 * Destiny and r1 with Stage; achievements.c decompiles the callee as
 * getStageName(int tier, int index). */
const char *getStageName(long tier, long index);
void EASDK_LogEventEnumEnumString(long id, long a, const char *s1,
                                  long b, const char *s2);

void FE_Task_Continue_Screen(void)
{
    long yes, no, action;
    /* the iPad build (0xa434 there) moves the four texts down 36 points and
     * makes both boxes (int)(102 * limeScreenHeight / 640) tall: 122 on its
     * 768 */
    float dy = PortIPadTall ? IPAD_PT(36.0f) : 0.0f;
    int   bh = PortIPadTall ? 122 : 0x66;

    limeFillRect(0.0f, 0.0f,
                 (float)limeScreenWidth, (float)limeScreenHeight,
                 0.0f, 0.0f, 0.0f, 1.0f);

    PortDrawGameOverTop(col);
    PortDrawGameOverBottom((float)FE_Y(143.0f), col);

    limeDrawFONT(&GameFont, GameText(0x51), (float)FE_X(PC_TL(120.0f)),
                 (float)FE_Y(208.0f) + dy, 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x52), (float)FE_X(PC_TL(120.0f)),
                 (float)FE_Y(224.0f) + dy, 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x5b), (float)FE_X(PC_TR(360.0f)),
                 (float)FE_Y(224.0f) + dy, 1, FE_WidthScale, fontcol);

    KontinueTime = (float)((double)KontinueTime
                           + -0.016666666666666666 / (double)limeFPSScaleFactor);
    if (KontinueTime <= 0.0f)
        KontinueTime = 0.0f;

    action = 0;

    yes = TouchAreaWH(PC_LX(0x10), PC_Y(0xb8), PC_LW(0xd0), PC_H(bh));
    if (yes == 2) {
        DrawRedHighlight(PC_LX(0x10), PC_Y(0xb8), PC_LW(0xd0), PC_H(bh), 0xb);
    } else if (yes == 1) {
        if (FE_FadeAdd == 0.0f)
            action = 1;
    }

    PortNavAreaKind = 1;                /* port: circle is GAME OVER */
    no = TouchAreaWH(PC_RX(0x100), PC_Y(0xb8), PC_RW(0xd0), PC_H(bh));
    PortNavAreaKind = 0;
    if (no == 2)
        DrawRedHighlight(PC_RX(0x100), PC_Y(0xb8), PC_RW(0xd0), PC_H(bh), 0xb);

    if (no == 1 || KontinueTime == 0.0f) {
        if (FE_FadeAdd == 0.0f)
            action = 2;
    }

    if (KontinueTime != 0.0f) {
        sprintf(strBuf, "%d", (int)((long)KontinueTime + 1));
        limeDrawFONT(&GameFont, strBuf, (float)FE_X(PC_TL(120.0f)),
                     (float)FE_Y(240.0f) + dy, 1, FE_WidthScale, fontcol);
    } else {
        limeDrawFONT(&GameFont, "0", (float)FE_X(PC_TL(120.0f)),
                     (float)FE_Y(240.0f) + dy, 1, FE_WidthScale, fontcol);
    }

    if (action == 1) {
        PushFETaskDeferred(0x1b);
        EASDK_LogEventEnumEnumString(0x754a, 15, DestinyNames[Destiny],
                                     15, getStageName(Destiny, Stage));
    } else if (action == 2) {
        PopAllFETasksDeferred(0);
        GameStarted = 0;
        PopulateTower();
        Destiny = -1;
        Stage = 0;
        Write_SaveData();
    }
}


/* ------------------------------------------------------------ FE_Task_Main_Menu
 *
 * armv7 0x0001ac64, 1200 bytes.  **Complete.**
 *
 * The main menu. Five touch areas, the 3D vortex behind them, the logo riding
 * the slide, and the EA ticker on top.
 *
 * ### It is also where a run is torn down
 *
 *      otherPlayerPaused = 0;  playerLostRound = 1;  defeatedBySK = 0;
 *      limeRand();             mpLobbyCurrentPage = 0;  GamePaused = 0;
 *      resetKodeSelector();
 *
 * every frame, unconditionally, before anything is drawn. `playerLostRound`
 * is set to **1**, not 0 -- so simply being on the main menu marks the player
 * as having lost a round, which is what stops the flawless-tower achievement
 * (`QuitAsWin` checks `playerLostRound == 0` on tower 3) from surviving a trip
 * out to the menu. `defeatedBySK` going to 0 likewise resets the three
 * consecutive losses `QuitAsLose` counts.
 *
 * The bare `limeRand()` call keeps no result: it is there to stir the sequence
 * so that the tower shuffle differs between runs that reach the menu at
 * different times.
 *
 * ### Five touch areas, and the odd one out
 *
 *      Touch_MMPlay     (0,   0x5a) 0xed x 0x34   -> 0
 *      Touch_MMOptions  (0,   0)    0xc4 x 0x44   -> 1
 *      Touch_MMHelp     (0,   0xa0) 0xd2 x 0x32   -> 2
 *      Touch_MMExtra    (0,   0xd2) 0xc4 x 0x3c   -> 3
 *      Touch_MMMore     (0,  0x11c) 0xa8 x 0x32   -> 4
 *
 * All five are tested every frame and their raw results are kept in globals,
 * because `DrawMainMenu` reads them back as colour indices:
 *
 *      DrawMainMenu(opt >> 1) + 1, (play >> 1) + 1, (help >> 1) + 1,
 *                  (extra >> 1) + 1, (more >> 1) + 3)
 *
 * `TouchAreaWH` returns 2 while held and 1 on release, so `>> 1` is "is it
 * held", and the +1 turns that into a row in `mmfontcol`. **The fifth gets +3
 * rather than +1** -- "More Games" is coloured from a different pair of rows,
 * which is how it reads as an external link rather than a menu entry.
 *
 * ### While the slide runs, the menu is drawn dead
 *
 *      if (FESlideOffset != 0.0f) DrawMainMenu(0, 0, 0, 0, 5);
 *
 * Zero for the four, and **5** for More Games -- its own inert row. The touch
 * areas were still evaluated above, and their results still went into the
 * globals, but the selection is thrown away (`sel = -1`) so nothing can be
 * chosen mid-slide.
 *
 * The logo is drawn on both paths, at
 *
 *      x = FE_X(FESlideOffset * 240.0f + 220.0f)
 *
 * so it slides at 240 units per unit of offset while the menu text underneath
 * is handled by `DrawMainMenu`'s own offsetting.
 *
 * ### The exits
 *
 *      0  PLAY           flawlessVictories = 0, FESlideNextTask = 1
 *      1  OPTIONS        FESlideNextTask = 5
 *      2  HELP & ABOUT   FESlideNextTask = 7
 *      3  EXTRAS         FESlideNextTask = 6
 *      4  MORE GAMES     EASDK_GetMoreGames(Language, 0)   -- leaves the game
 *
 * All four internal ones set `FESlideDir = 1` and let `MaintainFESlide` do the
 * transition on later frames. Every one of the five logs
 * `EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, <name>)` with its own literal.
 *
 * ### A dead level-cycler
 *
 * The tail contains a complete "advance `LevelSelect` to the next level whose
 * `Level_Info[i] + 0x70` is zero, wrapping at 16" block, guarded by
 * `sel == 5`. **`sel` is only ever -1, 0, 1, 2, 3 or 4** -- the five touch
 * areas plus the no-selection default, and the slide path forces -1. Nothing
 * writes 5. So the block cannot run.
 *
 * It is transcribed below rather than dropped, because it is the only place in
 * the front end that walks `Level_Info` looking for a free slot, and it is
 * almost certainly a debug level-skip whose trigger was removed and whose body
 * was not. Its own inner `if (r3 > 15) restore and give up` is dead a second
 * time over, since the index is wrapped to 0..15 on the line before.
 */
extern long  otherPlayerPaused;         /* pointer slot */
extern long  playerLostRound;           /* 0x000ff8b8 */
extern long  defeatedBySK;              /* pointer slot */
extern long  GamePaused;                /* pointer slot */
extern long  Touch_MMOptions;           /* 0x00100e5c */
extern long  Touch_MMPlay;              /* 0x00100e60 */
extern long  Touch_MMHelp;              /* 0x00100e64 */
extern long  Touch_MMExtra;             /* 0x00100e68 */
extern long  Touch_MMMore;              /* 0x00100e6c */
extern long  flawlessVictories;         /* pointer slot */
extern long  LevelSelect;               /* 0x000ff7f8 */

int  EASOC_MayhemNeedsUserName(void);
void limeSet2DDrawing(void);
void EASDK_ShowMessage(void);
void EASDK_SetLoggingDisable(long off);
void EASDK_GetMoreGames(const char *language, long a);
void achievementsDraw(void);
int  puts(const char *s);

static void DrawMainMenuLogo(void)
{
    limeDrawSprite((TEXTURE *)MainLogoTexture,
                   /* port: 22 units further left, clear of the player's
                    * badge in the top right corner */
                   (float)FE_X(FESlideOffset * 240.0f + 220.0f) - FE_W(22.0f),
                   (float)FE_H(26.0f),
                   (float)FE_W(420.0f),
                   (float)FE_H(420.0f),
                   0.0f, 0.0f, 1.0f, 1.0f, col);
}

void FE_Task_Main_Menu(void)
{
    long sel;

    otherPlayerPaused = 0;
    playerLostRound    = 1;
    defeatedBySK      = 0;
    limeRand();                         /* result discarded: stirs the sequence */
    mpLobbyCurrentPage = 0;
    GamePaused        = 0;
    resetKodeSelector();

    if (EASOC_MayhemNeedsUserName())
        EASOC_MayhemReset();

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);

    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    Touch_MMOptions = TouchAreaWH(0, 0, 0xc4, 0x44);
    sel = (Touch_MMOptions & 1) ? 1 : -1;

    Touch_MMPlay = TouchAreaWH(0, 0x5a, 0xed, 0x34);
    if (Touch_MMPlay & 1)
        sel = 0;

    Touch_MMHelp = TouchAreaWH(0, 0xa0, 0xd2, 0x32);
    if (Touch_MMHelp & 1)
        sel = 2;

    Touch_MMExtra = TouchAreaWH(0, 0xd2, 0xc4, 0x3c);
    if (Touch_MMExtra & 1)
        sel = 3;

    Touch_MMMore = TouchAreaWH(0, 0x11c, 0xa8, 0x32);
    if (Touch_MMMore & 1)
        sel = 4;

    MaintainFESlide();

    if (FESlideOffset != 0.0f) {
        DrawMainMenu(0, 0, 0, 0, 5);
        DrawMainMenuLogo();
        sel = -1;
    } else {
        DrawMainMenu((int)((Touch_MMOptions >> 1) + 1),
                     (int)((Touch_MMPlay    >> 1) + 1),
                     (int)((Touch_MMHelp    >> 1) + 1),
                     (int)((Touch_MMExtra   >> 1) + 1),
                     (int)((Touch_MMMore    >> 1) + 3));
        DrawMainMenuLogo();

        if (sel == 1) {
            FESlideDir      = 1;
            FESlideNextTask = 5;
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "OPTIONS");
        } else if (sel == 3) {
            FESlideDir      = 1;
            FESlideNextTask = 6;
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "EXTRAS");
        } else if (sel == 2) {
            FESlideDir      = 1;
            FESlideNextTask = 7;
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "HELP & ABOUT");
        } else if (sel == 0) {
            flawlessVictories = 0;
            FESlideDir      = 1;
            FESlideNextTask = 1;
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "PLAY");
        } else if (sel == 4) {
            puts("#########################\nENTERING STORE (opt 4");
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "MORE GAMES");
            EASDK_GetMoreGames(Language, 0);
        }
    }

    EASDK_ShowMessage();
    EASDK_SetLoggingDisable(0);
    DrawTicker();
    achievementsDraw();

    /* UNREACHABLE -- see the header. Kept as transcription. */
    if (sel == 5) {
        const char *info;
        long previous = LevelSelect;
        long cur;

        LevelSelect = previous + 1;
        if (LevelSelect > LEVEL_SLOTS - 1)
            LevelSelect = 0;

        info = Level_Info;
        cur  = LevelSelect;

        while (*(const long *)(info + cur * LEVEL_INFO_STRIDE + 0x70) != 0) {
            if (cur > LEVEL_SLOTS - 1) {    /* dead again: cur is already wrapped */
                LevelSelect = previous;
                return;
            }
            cur++;
            if (cur == LEVEL_SLOTS)
                cur = 0;
        }
        LevelSelect = cur;
    }
}


/* ------------------------------------------------------- FE_Task_Karnage_Summary
 *
 * armv7 0x0000ffbc, 1208 bytes.  **Complete.**
 *
 * The score screen after a Karnage run: two animated spotlights, the score,
 * and an exit button that is held back until EA's leaderboard has accepted the
 * post.
 *
 * ### Two spotlights from one animation, the right one mirrored
 *
 *      DrawAnimAsSprite(0, 0, FE_WidthScale, 128, 128, SpotlightTextures,
 *                       &spotlight_SpriteDef, spotlight_Anim,
 *                       0, GameCounter, 0, spotlight_Anim[0] - 1, 1, col)
 *      ...the same again at x = limeScreenWidth - 128 * FE_WidthScale,
 *         with mirror = 1
 *
 * One animation, played twice at the two edges, the second flipped. The frame
 * range is `0 .. spotlight_Anim[0] - 1`, read out of the table's own first
 * word, so the animation length is data and not a constant here.
 *
 * ### The username handshake is a four-state machine in a global
 *
 *      userNameEntryViewed == 0  -> set it to 1, PushFETaskDeferred(0x2e)
 *                          == 2  -> printf, EASOC_MayhemSetUserName(ourName), ++
 *                          == 3  -> once !MayhemIsPending: MayhemReset(), ++
 *
 * State 1 is not handled here at all -- that is task 0x2e's, the name-entry
 * screen, which presumably moves 1 -> 2 when the player confirms. So the two
 * halves of the handshake live in different functions and communicate only
 * through this counter. It never resets: state 4 is terminal for the session.
 *
 * The whole branch is gated on `EASDK_ConnectedToNetwork() && Settings[8]` --
 * `Settings[8]` being the social toggle `FE_Task_Manage_Social_Features` owns.
 *
 * ### A formatted string that nothing reads
 *
 *      feedPosted = 1;
 *      usprintf(<128 bytes of stack>, GameTextNoHeader(0x120), KarnageScore);
 *
 * The buffer at `sp+0x40` is written and never read -- no later instruction
 * touches it. Together with `feedPosted = 1` set unconditionally on the line
 * before, this is the remains of a Facebook feed post: the text is still built
 * every frame and the flag still claims it went out, but the posting itself is
 * gone. The port can drop both; they are recorded here so the removal is a
 * decision and not an oversight.
 *
 * ### The exit button waits for the leaderboard
 *
 *      ready = !EASDK_ConnectedToNetwork() || EASOC_MayhemIsReady();
 *
 * Offline counts as ready -- there is nothing to wait for. While not ready and
 * `exitTimeout > 0`, the button is not drawn at all; instead the timeout runs
 * down by `1.0f / limeFPSScaleFactor` per frame and, once it is **below 540**,
 * `GameText(0x13)` blinks with a period of 256 units, shown while
 * `(int)exitTimeout % 256 > 128`. Above 540 nothing is shown, so the wait is
 * silent for its first stretch and only starts flashing when it has gone on
 * long enough to look stuck.
 *
 * The modulo is written out with the usual sign correction -- `(t + (t>>31 >>>
 * 24)) & 0xff` minus the same correction -- even though `exitTimeout` cannot
 * be negative here, because the compiler could not know that.
 *
 * ### Posting the score happens on the way out, not on arrival
 *
 *      PopAllFETasksDeferred(0);
 *      if (connected && Settings[8] && MayhemIsReady())
 *          EASOC_MayhemPostStatWithData("shaokahn_med", KarnageScore, stats, 12)
 *
 * so the score reaches EA only when the player leaves the screen, and only if
 * all three conditions still hold at that moment. `"shaokahn_med"` is the
 * leaderboard key, and 12 is the size of the `stats` blob that rides along.
 */
/* The two spotlight tables ARE the data, as explosion_SpriteDef and
 * explosion_Anim are in GameCode.c: the pointer slots hold the tables'
 * addresses (0x00175188, 0x00175608), not pointers to them. Declared as
 * pointers, mkglobals gave the sprite definition an empty 288-word store and
 * every caller passed the address of the POINTER -- so the eight screens that
 * draw the spotlights (the Karnage and Survival summaries, Stats, Treasure,
 * Select Treasure and the rest) read garbage and crashed. */
extern char  spotlight_SpriteDef[];     /* 0x00175188, 0x480 bytes */
extern long  spotlight_Anim[];          /* 0x00175608 */
extern float  GameCounter;              /* pointer slot */
extern long   KarnageScore;             /* pointer slot -> 0x0014df88 */
extern long   stats[];                  /* 0x00100fc8 */
extern char   ourName[];                /* 0x00183d6c */
extern long   userNameEntryViewed;      /* 0x000ff8f0 */
extern long   feedPosted;               /* 0x00100e30 */
extern float  exitTimeout;              /* 0x00182c80 */
extern BUTTONNEW BUTTON_EXITBIG;        /* 0x001007d0 */

long DrawAnimAsSprite(long x, long y, float scale, long ax,
                      long ay, long textures,
                      const char *frames, const long *table,
                      long mirror, long modulus,
                      long first, long last, long wrap,
                      const float *colour);   /* GameCode.c spells the colour
                                               * `long *`; this file spells the
                                               * same four words `float *`. */
int  EASOC_MayhemIsReady(void);
int  EASOC_MayhemIsPending(void);
void EASOC_MayhemTest(long a);
void EASOC_MayhemSetUserName(const char *name);
void EASOC_MayhemPostStatWithData(const char *key, long value,
                                  const long *data, long size);
int  printf(const char *fmt, ...);

void FE_Task_Karnage_Summary(void)
{
    char feedText[128];                 /* sp+0x40 -- written, never read */
    long ready, exiting;

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1,
                     col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + -128.0f * FE_WidthScale),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1,
                     col);

    limeEnableAlphaBlending_Basic();

    if (EASDK_ConnectedToNetwork() && Settings[8]) {
        EASOC_MayhemTest(1);
        if (EASOC_MayhemNeedsUserName()) {
            if (userNameEntryViewed == 0) {
                userNameEntryViewed = 1;
                PushFETaskDeferred(0x2e);
            } else if (userNameEntryViewed == 2) {
                printf("SUBMITTING NEW NAME: %s!\n", ourName);
                EASOC_MayhemSetUserName(ourName);
                userNameEntryViewed++;
            } else if (userNameEntryViewed == 3) {
                if (!EASOC_MayhemIsPending()) {
                    EASOC_MayhemReset();
                    userNameEntryViewed++;
                }
            }
        }
    }

    limeDrawFONT(&GameFont, GameText(0x11f),
                 (float)(limeScreenWidth / 2), (float)FE_Y(160.0f),
                 1, FE_WidthScale, fontcol);

    usprintf(strBuf, UC("%s: %d"), GameTextNoHeader(0x121), KarnageScore);
    limeDrawFONT(&GameFont, limeUC(strBuf),
                 (float)(limeScreenWidth / 2), (float)FE_Y(180.0f),
                 1, FE_WidthScale, fontcol);

    feedPosted = 1;
    usprintf(feedText, GameTextNoHeader(0x120), KarnageScore);

    ready = !EASDK_ConnectedToNetwork() || EASOC_MayhemIsReady();

    exiting = -1;

    if (!ready && exitTimeout > 0.0f) {
        exitTimeout = exitTimeout + -1.0f / limeFPSScaleFactor;
        if (exitTimeout < 0.0f)
            exitTimeout = 0.0f;

        {
            long t = (long)exitTimeout;

            if (t < 0x21c) {
                long corr = (t >> 31) >> 24;    /* 255 when negative, else 0 */
                if ((((t + corr) & 0xff) - corr) > 0x80)
                    limeDrawFONT(&GameFont, GameText(0x13),
                                 (float)(limeScreenWidth / 2),
                                 (float)FE_Y(200.0f),
                                 1, FE_WidthScale, fontcol);
            }
        }
    } else if (PortHideControls) {
        /* Port, not in the binary: with the on-screen controls off, no
         * EXIT button, only BACK (circle or Backspace) in the corner */
        char line[300];

        exiting = PortPagesExit() ? 0 : -1;
        PortBackLine(line, sizeof line);
        PortNavDrawLine(line, 1);
    } else {
        exiting = DrawButtonNew(&BUTTON_EXITBIG, 0x1a7, 0x130, 1) ? 0 : -1;

        limeDrawFONT(&GameFont, GameText(9), (float)FE_X(423.0f),
                     (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    }

    if (FE_FadeAdd == 0.0f && exiting == 0) {
        PopAllFETasksDeferred(0);

        if (EASDK_ConnectedToNetwork() && Settings[8] && EASOC_MayhemIsReady())
            EASOC_MayhemPostStatWithData("shaokahn_med", KarnageScore,
                                         stats, 0xc);
    }
}


/* --------------------------------------------------------------- FE_Task_Settings
 *
 * armv7 0x00015638, 1272 bytes.  **Complete.**
 *
 * The options screen: four cells on a 2x2 page, two of which are volume
 * steppers.
 *
 *      1  controls        PushFETaskDeferred(0x2f)
 *      2  blood on/off    Settings[1] ^= 1
 *      3  music volume    Settings[2], 0..3, wrapping
 *      4  sound volume    Settings[3], 0..3, wrapping
 *
 * Both volumes share one set of four labels: `GameText(0xe2)` for level 0 and
 * `0xde`, `0xdf`, `0xe0` for 1, 2 and 3. The level-0 string is the same "off"
 * the social toggles use, so a single string does duty for every off state in
 * the front end.
 *
 * ### The music stepper acts on the OLD value and stores the new one
 *
 *      v = Settings[2];
 *      if      (v == 3) limeStopTune();
 *      else if (v == 0) limePlayTune("MainMenu.mp3", (long)MusicVol[1], 1);
 *      else if (v == 1) limeSetTuneVol((long)MusicVol[2]);
 *      else if (v == 2) limeSetTuneVol((long)MusicVol[3]);
 *      Settings[2] = (v + 1) & 3;
 *
 * Every branch is indexed by **v + 1** -- the level the player is stepping
 * *to* -- while the setting itself is written afterwards. So the sound of the
 * change and the recorded state can never disagree, and the wrap from 3 back
 * to 0 is the one case that stops the tune instead of setting a volume.
 *
 * In the original this is not a switch: it is a chain of blocks each of which
 * falls into the next comparison after **re-reading `Settings[2]`**. Since
 * nothing writes it until the end, all the re-reads see the same value, which
 * is why it collapses to the form above.
 *
 * Starting the tune from level 0 passes `1` as the third argument where
 * `FE_Task_Main_Menu`'s music start passes `0` -- worth noting, as it is the
 * only distinction between the two calls.
 *
 * ### The user's own music wins, silently
 *
 *      if (limeCheckForUserMusic()) { Settings[2] = 0; }
 *
 * checked *before* the stepper runs, so pressing the music button while the
 * player has their own music playing does not step the volume: it forces the
 * setting to 0 and nothing else happens. Same rule `Task_LoadGeneralData`
 * applies once at boot, applied again here on every press.
 *
 * ### The sound stepper clicks at the volume it just chose
 *
 *      Settings[3] = (Settings[3] + 1) & 3;
 *      if (Settings[3] != 0)
 *          limePlaySound(SFXHandle[0x68/4], MusicVol[Settings[3]] / 100.0f, 1, 0);
 *      Write_SettingsData();
 *
 * Here the index IS the new value, because the point is to demonstrate it.
 * Level 0 plays nothing, which is the demonstration for "off". `SFXHandle[26]`
 * is the "Gstart" click `Task_LoadGeneralData` loads, and the /100 is the same
 * scaling every other click in the game uses.
 *
 * The settings are written on both stepper paths and again on Back, so
 * stepping a volume commits immediately rather than on leaving.
 *
 * ### Port: VIDEO SETTINGS in the empty top-right slot
 *
 * drawPage2x2BigForSettings leaves BOXRT unused. The port puts a box there
 * (as FE_Task_Button_Config draws BOXRT at 0x145, 0x59) that opens the
 * settings menu's GRAPHICS page in the game's own panel
 * (set_menu_open_video, runtime/settings_menu.c), with the on-screen
 * controls on or off. It answers 5, a value the original never returns.
 */
void limeSetTuneVol(long vol);

void FE_Task_Settings(void)
{
    long choice, back;
    long musicLabel, sfxLabel;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    /* port (Mary): the original's MUSIC VOL. and EFFECTS VOL. tiles, which
     * stepped through off / low / medium / high, are one AUDIO SETTINGS
     * tile in the middle: the bars and the sound output
     * (set_menu_open_audio). drawPage2x2BigForSettings' top-left tile is
     * kept. */
    choice = 0;
    if (DrawButtonNew(&BUTTON_BOXLT, 0x9c, 0x59, 1) && FE_FadeAdd == 0.0f)
        choice = 1;
    if (DrawButtonNew(&BUTTON_BOXLB, 0xf0, 0xe0, 1) && FE_FadeAdd == 0.0f)
        choice = 6;
    (void)drawPage2x2BigForSettings;
    if (DrawButtonNew(&BUTTON_BOXRT, 0x145, 0x59, 1) && FE_FadeAdd == 0.0f)
        choice = 5;                     /* port: VIDEO SETTINGS */
    {
        int es = Language[0] == 'E' && Language[1] == 'S';
        limeDrawFONT(&GameFont, es ? "AJUSTES" : "VIDEO", (float)FE_X(325.0f),
                     (float)FE_Y(72.0f), 1, FE_WidthScale, fontcol);
        limeDrawFONT(&GameFont, es ? "DE VIDEO" : "SETTINGS", (float)FE_X(325.0f),
                     (float)FE_Y(88.0f), 1, FE_WidthScale, fontcol);
    }

    limeDrawFONT(&GameFont, GameText(0x118), (float)FE_X(156.0f),
                 (float)FE_Y(72.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x119), (float)FE_X(156.0f),
                 (float)FE_Y(88.0f), 1, FE_WidthScale, fontcol);
    {
        int es = Language[0] == 'E' && Language[1] == 'S';
        limeDrawFONT(&GameFont, es ? "AJUSTES" : "AUDIO", (float)FE_X(240.0f),
                     (float)FE_Y(208.0f), 1, FE_WidthScale, fontcol);
        limeDrawFONT(&GameFont, es ? "DE AUDIO" : "SETTINGS", (float)FE_X(240.0f),
                     (float)FE_Y(224.0f), 1, FE_WidthScale, fontcol);
    }
    (void)musicLabel;
    (void)sfxLabel;

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(7), (float)FE_X(423.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (choice == 1) {
        PushFETaskDeferred(0x2f);
    } else if (choice == 5) {
        set_menu_open_video();
    } else if (choice == 6) {
        set_menu_open_audio();
    } else if (choice == 2) {
        Settings[1] ^= 1;
    } else if (choice == 3) {
        if (limeCheckForUserMusic()) {
            Settings[2] = 0;
        } else {
            long v = Settings[2];

            if (v == 3)
                limeStopTune();
            else if (v == 0)
                limePlayTune("MainMenu.mp3", (long)MusicVol[1], 1);
            else if (v == 1)
                limeSetTuneVol((long)MusicVol[2]);
            else if (v == 2)
                limeSetTuneVol((long)MusicVol[3]);

            Settings[2] = (int)((v + 1) & 3);
            Write_SettingsData();
        }
    } else if (choice == 4) {
        Settings[3] = (Settings[3] + 1) & 3;
        if (Settings[3] != 0)
            limePlaySound(SFXHandle[0x68 / 4],
                          MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
        Write_SettingsData();
    }

    if (back) {
        PopFETaskDeferred();
        Write_SettingsData();
    }
}


/* ----------------------------------------------------------- FE_Task_Achievements
 *
 * armv7 0x0000afd4, 1284 bytes.  **Complete.**
 *
 * The achievements list: six rows a page, four pages, prev/back/next along the
 * bottom.
 *
 * ### Twenty achievements in twenty-four slots
 *
 *      idx = currentAchievementPage * 6 + row      (row 0..5)
 *      if (idx > 0x13) skip the row entirely
 *
 * so the last page shows four entries and two blanks. The page arrows are
 * gated by the same number:
 *
 *      prevEnabled = (page <= 0)            ? 2 : 1
 *      nextEnabled = ((page + 1) * 6 > 0x13) ? 2 : 1
 *
 * **1 and 2, not 1 and 0.** Those values go straight into `DrawButtonNew`'s
 * fourth argument *and* are used as a divisor for the label colour:
 *
 *      colour = 1.0f / enabled
 *
 * giving white for an available arrow and exactly half-grey for a dead one.
 * One number doing both jobs is why the disabled state is 2 rather than 0 --
 * zero would have divided by zero.
 *
 * ### The row colour is the lock state
 *
 *      unlocked  colour 1.0f, marker GameText(0x11)
 *      locked    colour 0.5f, marker GameText(0x10)
 *
 * written into the same four-word stack buffer the whole screen passes as its
 * font colour, so each row overwrites it just before drawing. The buffer starts
 * as `{1,1,1,1}` (the C.599 literal) for the title and the Back label.
 *
 * `achievementTracker[idx] != 0` is the unlocked test -- the same array
 * `QuitAsWin` sets a bit in at `[0x54/4]` for the tower achievements.
 *
 * ### This call site names `ACHIEVEMENTDESCR + 0x04`
 *
 *      GameText(achievementsDescr[idx].id)    at y,      scale 1.05
 *      GameText(achievementsDescr[idx].descr) at y + 18, scale 0.80
 *
 * `achievements.c` could only say that +0x00 was a GameText id and that +0x04
 * was unread. Here it is read and handed to `GameText` as well: **+0x04 is the
 * description's text id**, drawn smaller and eighteen units below the name.
 * Two ids per entry, one entry per achievement, sixteen bytes apart.
 *
 * Rows step by 40 units. The name is left-aligned at x = 20 and the lock
 * marker right-aligned at x = 460, which is what makes the row read as one
 * line even though it is three separate draws.
 *
 * ### The page number is not stored anywhere the rest of the game reads
 *
 * `currentAchievementPage` is bumped by +1 or -1 here and reset to 0 by the
 * screens that enter this one. Nothing clamps it on the way in; the clamping
 * is entirely in the two `enabled` tests above, which is safe only because the
 * same test also disables the button that would move it.
 */
extern BUTTONNEW BUTTON_MINI_1;         /* 0x00100550 */
extern BUTTONNEW BUTTON_MINI_2;         /* 0x00100564 */
extern BUTTONNEW BUTTON_MINI_3;         /* 0x00100578 */

/* Sixteen bytes an entry -- see decomp/gamecode/achievements.c, which named
 * +0x00 and left +0x04 unread. This function reads it. */
typedef struct FEACHIEVEMENTDESCR {
    long id;                            /* 0x00  GameText id of the name */
    long descr;                         /* 0x04  GameText id of the description */
    long pad08;                         /* 0x08 */
    long timer;                         /* 0x0c */
} FEACHIEVEMENTDESCR;

extern FEACHIEVEMENTDESCR  achievementsDescr[];   /* pointer slot -> 0x0017684c */
extern int achievementTracker[24];              /* 0x00379c60 */

void FE_Task_Achievements(void)
{
    float rowcol[4];                    /* sp+0x28, the C.599 literal */
    long  prevEnabled, nextEnabled;
    long  sel;
    long  row, y;

    rowcol[0] = 1.0f;
    rowcol[1] = 1.0f;
    rowcol[2] = 1.0f;
    rowcol[3] = 1.0f;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    prevEnabled = (currentAchievementPage <= 0) ? 2 : 1;
    nextEnabled = ((currentAchievementPage + 1) * 6 > 0x13) ? 2 : 1;

    limeDrawFONT(&GameFont, GameText(0xcc), (float)FE_X(240.0f),
                 (float)FE_Y(4.0f), 1, FE_WidthScale, rowcol);

    /* Port, not in the binary: on wide screens the frame spans the whole
     * width, since its rows' names stay on the left edge and their markers
     * (x 460) go to the right one. */
    limeDrawSprite((TEXTURE *)*FEBits3,
                   (float)FE_X(6.0f), (float)FE_Y(26.0f),
                   (float)FE_W(468.0f) + PortFEExtraX, (float)FE_H(256.0f),
                   0.0f, 0.4296875f, 0.9140625f, 0.5f, col);

    /* Port, not in the binary: as the bios, with the on-screen controls
     * off: no buttons, the pages with L1 / R1 (no further than the ends),
     * out with circle, the hints in the bottom right corner. */
    if (PortHideControls) {
        int d = PortMovesTurn();

        sel = d < 0 ? 1 : d > 0 ? 3 : PortPagesExit() ? 2 : 0;
    } else {
    sel = DrawButtonNew(&BUTTON_MINI_1, 0x52, 0x12e, (int)prevEnabled) ? 1 : 0;
    if (DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1))
        sel = 2;
    if (DrawButtonNew(&BUTTON_MINI_3, 0x18e, 0x12e, (int)nextEnabled))
        sel = 3;

    limeDrawFONT(&GameFont, GameText(7), (float)FE_X(240.0f),
                 (float)FE_Y(294.0f), 1, FE_WidthScale, rowcol);
    }

    y = 40;
    for (row = 0; row < 6; row++) {
        long idx = currentAchievementPage * 6 + row;

        if (idx <= 0x13) {
            long marker;
            float shade;

            if (achievementTracker[idx] != 0) {
                shade  = 1.0f;
                marker = 0x11;
            } else {
                shade  = 0.5f;
                marker = 0x10;
            }
            rowcol[0] = shade;
            rowcol[1] = shade;
            rowcol[2] = shade;

            limeDrawFONT(&GameFont, GameText(marker),
                         (float)FE_X(460.0f), (float)FE_Y((float)y),
                         2, 1.0499999f * FE_WidthScale, rowcol);

            limeDrawFONT(&GameFont, GameText(achievementsDescr[idx].id),
                         (float)FE_X(20.0f), (float)FE_Y((float)y),
                         0, 1.0499999f * FE_WidthScale, rowcol);

            limeDrawFONT(&GameFont, GameText(achievementsDescr[idx].descr),
                         (float)FE_X(20.0f), (float)FE_Y((float)(y + 0x12)),
                         0, 0.80000001f * FE_WidthScale, rowcol);
        }
        y += 40;
    }

    if (PortHideControls) {
        char line[600];

        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
    } else
    /* The two arrows' labels, dimmed by the same number that disabled them. */
    {
        float shade = 1.0f / (float)nextEnabled;

        rowcol[0] = shade;
        rowcol[1] = shade;
        rowcol[2] = shade;
        limeDrawFONT(&GameFont, GameText(8),
                     (float)(long)FE_X(398.0f), (float)(long)FE_Y(294.0f),
                     1, FE_WidthScale, rowcol);
    }
    if (!PortHideControls) {
        float shade = 1.0f / (float)prevEnabled;

        rowcol[0] = shade;
        rowcol[1] = shade;
        rowcol[2] = shade;
        limeDrawFONT(&GameFont, GameText(0x12),
                     (float)FE_X(82.0f), (float)FE_Y(294.0f),
                     1, FE_WidthScale, rowcol);
    }

    if (nextEnabled == 1 && sel == 3) {
        currentAchievementPage += 1;
        puts("NEXT");
    } else if (prevEnabled == 1 && sel == 1) {
        currentAchievementPage -= 1;
        puts("PREV");
    } else if (sel == 2) {
        PopFETaskDeferred();
    }
}


/* ------------------------------------------------------------------ FE_Task_Stats
 *
 * armv7 0x0000e39c, 1336 bytes.  **Complete.**
 *
 * The statistics screen: two pages of seven rows, over the same two spotlights
 * `FE_Task_Karnage_Summary` draws.
 *
 * ### The completion percentage adds up to exactly 100
 *
 *      completion = 0
 *      for each of 10 TreasureGained[]      if set: += 3.7
 *      for each of 23 EndingsGained[]       if set: += 1.0   (and count them)
 *      for each of 20 achievementTracker[]  if set: += 2.0
 *      Stats[10] = min((long)completion, 100)
 *
 * 10 x 3.7 = 37, 23 x 1 = 23, 20 x 2 = 40. **Thirty-seven plus twenty-three
 * plus forty is one hundred**, so the clamp at the end can never fire on a
 * legitimate save -- the odd-looking 3.7 is exactly what makes ten treasures
 * carry 37% of the total. The clamp exists for a corrupt or hand-edited save,
 * not for the game.
 *
 * The treasure weight is a **double** in the constant pool and the running
 * total is a float, so each of the ten additions round-trips float -> double
 * -> float. The endings and achievements are added as plain floats. Three
 * different additions in one accumulator, which is the kind of thing that
 * makes an exact 100 worth checking rather than assuming.
 *
 * `Stats[9]` gets the endings count on the way past -- one loop doing two jobs.
 *
 * ### The favourite character is a linear max over 23 counters
 *
 *      Stats[11] = -1
 *      best = 0
 *      for (i = 0; i < 23; i++)
 *          if (Stats[15 + i] > best) { Stats[11] = i; best = Stats[15 + i]; }
 *
 * Strictly greater, so ties keep the earliest character, and a save with every
 * counter at zero leaves `Stats[11]` at **-1**, which row 11 below tests for.
 * The 23 counters start at `Stats + 0x3c` and are indexed into
 * `CharacterNames` -- so this is the per-character play count.
 *
 * ### The seven rows, and the four that are not just a number
 *
 *      row 11   "%s : %s"  or "%s :"    the favourite character, or nothing
 *      row 12   "%s : %d"  Stats[12] / Stats[14]
 *      row 13   "%s : %d"  Stats[13] / Stats[14]
 *      other    "%s : %d"  StatsNames[row] and Stats[row]
 *
 * Rows 12 and 13 are averages over the same denominator, and **both are
 * guarded**: a zero `Stats[14]` prints 0 rather than dividing. The division is
 * a call to `___divsi3` -- this binary has no hardware integer divide.
 *
 * Row 11 with `Stats[11] == -1` switches to a format with no value at all
 * (`"%s :"`), so a fresh save shows the label and an empty right-hand side
 * instead of a wrong name.
 *
 * ### The row Y cancels the page out of its own arithmetic
 *
 *      y = 32 - page * 168 + slot,   slot starting at (page * 7 + 1) * 24
 *                                    and stepping by 24
 *
 * `(page * 7 + 1) * 24` is `page * 168 + 24`, so the `- page * 168` deletes it
 * again and every page draws its rows at y = 56, 80, 104, ... The page term is
 * computed, carried through two multiplies and subtracted off. Transcribed as
 * written; a port can simply use `56 + 24 * row`.
 *
 * ### Two pages, toggled by XOR
 *
 *      if (DrawButtonNew(&BUTTON_NEXTSTATS, ...)) StatsPage ^= 1;
 *
 * so there is no clamping and no wrap logic -- there are exactly two pages by
 * construction, and the button is always live.
 */
/* `Stats` is read as words here; `STATW` (defined further up this file, byte
 * offset in, word out) is the spelling this file already uses for that. */

extern long  StatsNames[];              /* 0x00100fdc */
extern long  StatsPage;                 /* 0x00100fd8 */
extern long  EndingsGained[23];         /* 0x00101088 */
extern const char *CharacterNames[];    /* pointer slot -> 0x0014fe54 */
extern BUTTONNEW BUTTON_NEXTSTATS;      /* 0x001007f8 */

void FE_Task_Stats(void)
{
    float completion;
    long  best, endings;
    long  i, row, slot;

    /* --- the favourite character: index of the largest of 23 counters */
    STATW(0x2c) = -1;
    best = 0;
    for (i = 0; i < 23; i++) {
        if (STATW(0x3c + i * 4) > best) {
            STATW(0x2c) = i;
            best = STATW(0x3c + i * 4);
        }
    }

    /* --- the completion percentage */
    STATW(0x28) = 0;
    completion = 0.0f;
    for (i = 0; i < 10; i++)
        if (TreasureGained[i])
            completion = (float)((double)completion + 3.7);

    endings = 0;
    for (i = 0; i < 23; i++)
        if (EndingsGained[i]) {
            endings++;
            completion = completion + 1.0f;
        }
    STATW(0x24) = endings;

    for (i = 0; i < 20; i++)
        if (achievementTracker[i])
            completion = completion + 2.0f;

    STATW(0x28) = (long)completion;
    if (STATW(0x28) > 100)
        STATW(0x28) = 100;          /* unreachable on a sane save */

    /* --- the screen */
    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + -128.0f * FE_WidthScale),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    limeEnableAlphaBlending_Basic();

    /* --- seven rows for this page */
    slot = (StatsPage * 7 + 1) * 24;

    for (row = StatsPage * 7; row < (StatsPage + 1) * 7; row++) {
        long y;

        if (row == 11) {
            if (STATW(0x2c) == -1)
                usprintf(strBuf, UC("%s :"),
                         GameTextNoHeader(StatsNames[11]));
            else
                usprintf(strBuf, UC("%s : %s"),
                         GameTextNoHeader(StatsNames[11]),
                         UC(CharacterNames[STATW(0x2c)]));
        } else if (row == 12) {
            long v = STATW(0x38) ? STATW(0x30) / STATW(0x38) : 0;

            usprintf(strBuf, UC("%s : %d"),
                     GameTextNoHeader(StatsNames[12]), v);
        } else if (row == 13) {
            long v = STATW(0x38) ? STATW(0x34) / STATW(0x38) : 0;

            usprintf(strBuf, UC("%s : %d"),
                     GameTextNoHeader(StatsNames[13]), v);
        } else {
            usprintf(strBuf, UC("%s : %d"),
                     GameTextNoHeader(StatsNames[row]), STATW(row * 4));
        }

        y = 32 - StatsPage * 168 + slot;
        slot += 24;

        limeDrawFONT(&GameFont, limeUC(strBuf),
                     (float)(limeScreenWidth / 2), (float)FE_Y((float)y),
                     1, FE_WidthScale, fontcol);
    }

    /* Port, not in the binary: as the bios, with the on-screen controls
     * off. */
    if (PortHideControls) {
        char line[600];

        if (PortMovesTurn())
            StatsPage ^= 1;
        if (PortPagesExit())
            PopFETaskDeferred();
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
        return;
    }

    if (DrawButtonNew(&BUTTON_NEXTSTATS, 0x39, 0x130, 1))
        StatsPage ^= 1;

    limeDrawFONT(&GameFont, GameText(8), (float)FE_X(57.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1))
        PopFETaskDeferred();

    limeDrawFONT(&GameFont, GameText(9), (float)FE_X(423.0f),
                 (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);
}


/* ----------------------------------------------------- FE_Task_Survival_Summary
 *
 * armv7 0x00010474, 1356 bytes.  **Complete.**
 *
 * The survival score screen. It is `FE_Task_Karnage_Summary` with a different
 * number and a different leaderboard key, and the two are worth reading
 * together -- the spotlights, the username handshake, the exit timeout and the
 * blinking wait message are all the same code written out twice.
 *
 *      Karnage    KarnageScore           key "shaokahn_med"
 *      Survival   DisplaySurvivalStage   key "survival_easy"
 *
 * ### Two singular/plural strings, chosen by stage == 1
 *
 *      stage == 1   GameTextNoHeader(0xb8) on screen, 0xba into the feed text
 *      otherwise    GameTextNoHeader(0xb9) on screen, 0xbb into the feed text
 *
 * A dedicated string for "1 round" against "%d rounds" -- four ids for what is
 * one sentence, which is what a language without a two-way plural needs.
 *
 * ### The title is the one Y on this screen that ignores FE_YOffset
 *
 *      y = 160.0f * FE_HeightScale        (the title)
 *      y = FE_Y(180.0f)                   (everything else)
 *
 * and `FE_Y(v)` is `v * FE_HeightScale + FE_YOffset`. So the title is placed
 * with the scale but **without the offset**, while the line directly under it
 * gets both. On a screen where `FE_YOffset` is zero the two agree; on a
 * letterboxed one the title sits twenty units too high relative to its own
 * subtitle. Transcribed as written -- a port that fixes it is changing the
 * layout, which is a decision, so it is flagged rather than silently repaired.
 *
 * ### A kilobyte of stack for a string nothing reads
 *
 *      sub.w sp, sp, #0x430
 *      usprintf(<sp+0x3c>, GameTextNoHeader(0xba or 0xbb), stage, stageAtEntry)
 *
 * The frame is 0x43c bytes and the buffer at `sp+0x3c` is about a kilobyte of
 * it. Nothing reads it back -- the same dead feed-post `FE_Task_Karnage_Summary`
 * carries, and see docs/GAME-BUGS.md. Here it also costs 1KB of stack on every
 * frame the screen is up.
 *
 * The two values handed to it are `DisplaySurvivalStage` read now and the same
 * global read in the function prologue. Nothing between the two reads writes
 * it, so they always agree; the second read exists because the compiler
 * spilled the prologue value and reloaded it.
 *
 * ### `feedPosted` is set only when the stage is not positive
 *
 *      if (DisplaySurvivalStage <= 0) feedPosted = 1;
 *
 * The opposite of `FE_Task_Karnage_Summary`, which sets it unconditionally.
 * With the posting code gone from both, the flag has no consistent meaning
 * left; it is recorded here because the inconsistency is itself the evidence
 * that the feature was removed piecemeal.
 *
 * ### The exit button's interactivity is the readiness flag
 *
 *      DrawButtonNew(&BUTTON_EXITBIG, 0x1a7, 0x130, ready)
 *
 * where Karnage passes a literal 1. And the "EXIT" label is drawn only when
 * `ready` is set, so while the leaderboard is still pending the button is
 * there, inert and unlabelled, with the blinking `GameText(0x13)` in the
 * middle of the screen instead.
 */
extern long DisplaySurvivalStage;       /* 0x000ff984 */

void FE_Task_Survival_Summary(void)
{
    char  feedText[0x400];              /* sp+0x3c, never read */
    long  stageAtEntry = DisplaySurvivalStage;
    long  ready, exiting;

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + -128.0f * FE_WidthScale),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    limeEnableAlphaBlending_Basic();

    if (EASDK_ConnectedToNetwork() && Settings[8]) {
        EASOC_MayhemTest(1);
        if (EASOC_MayhemNeedsUserName()) {
            if (userNameEntryViewed == 0) {
                userNameEntryViewed = 1;
                PushFETaskDeferred(0x2e);
            } else if (userNameEntryViewed == 2) {
                printf("SUBMITTING NEW NAME: %s!\n", ourName);
                EASOC_MayhemSetUserName(ourName);
                userNameEntryViewed++;
            } else if (userNameEntryViewed == 3) {
                if (!EASOC_MayhemIsPending()) {
                    EASOC_MayhemReset();
                    userNameEntryViewed++;
                }
            }
        }
    }

    /* The title -- scaled but not offset; see the header. */
    limeDrawFONT(&GameFont, GameText(0x5a),
                 (float)(limeScreenWidth / 2), 160.0f * FE_HeightScale,
                 1, FE_WidthScale, fontcol);

    if (DisplaySurvivalStage == 1)
        usprintf(strBuf, GameTextNoHeader(0xb8), DisplaySurvivalStage);
    else
        usprintf(strBuf, GameTextNoHeader(0xb9), DisplaySurvivalStage);

    limeDrawFONT(&GameFont, limeUC(strBuf),
                 (float)(limeScreenWidth / 2), (float)FE_Y(180.0f),
                 1, FE_WidthScale, fontcol);

    if (DisplaySurvivalStage <= 0)
        feedPosted = 1;

    if (DisplaySurvivalStage == 1)
        usprintf(feedText, GameTextNoHeader(0xba),
                 DisplaySurvivalStage, stageAtEntry);
    else
        usprintf(feedText, GameTextNoHeader(0xbb),
                 DisplaySurvivalStage, stageAtEntry);

    ready = !EASDK_ConnectedToNetwork() || EASOC_MayhemIsReady();

    exiting = -1;

    if (!ready && exitTimeout > 0.0f) {
        exitTimeout = exitTimeout + -1.0f / limeFPSScaleFactor;
        if (exitTimeout < 0.0f)
            exitTimeout = 0.0f;

        {
            long t = (long)exitTimeout;

            if (t < 0x21c) {
                long corr = (t >> 31) >> 24;
                if ((((t + corr) & 0xff) - corr) > 0x80)
                    limeDrawFONT(&GameFont, GameText(0x13),
                                 (float)(limeScreenWidth / 2),
                                 (float)FE_Y(200.0f),
                                 1, FE_WidthScale, fontcol);
            }
        }
    } else if (PortHideControls) {
        /* Port, not in the binary: as the Karnage summary, BACK alone */
        char line[300];

        exiting = PortPagesExit() ? 0 : -1;
        PortBackLine(line, sizeof line);
        PortNavDrawLine(line, 1);
    } else {
        ready = 1;

        exiting = DrawButtonNew(&BUTTON_EXITBIG, 0x1a7, 0x130,
                                (int)ready) ? 0 : -1;

        limeDrawFONT(&GameFont, GameText(9), (float)FE_X(423.0f),
                     (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    }

    if (FE_FadeAdd == 0.0f && exiting == 0) {
        PopAllFETasksDeferred(0);

        if (EASDK_ConnectedToNetwork() && Settings[8] && EASOC_MayhemIsReady())
            EASOC_MayhemPostStatWithData("survival_easy",
                                         DisplaySurvivalStage, stats, 0xc);
    }
}


/* Port, not in the binary: TAG TEAM's select screen (logic/port_tag.h),
 * as the arcade mod's: each side picks two, the first pick its point
 * fighter and the second its partner -- someone else -- both shown on that
 * side and marked with that side's number. With two pads each picks its
 * own; with one picker (the CPU as player two, the mouse, one pad) player
 * one's two come first, then the other side's. BACK takes the last pick
 * back; PLAY shows once all four are in. PortTagStage counts the picks. */
static int tag_order[4];                /* the side of each pick, in order */
extern int PortPractice, PortVsCpu;     /* below, and GameCode.c */

/* Port: set by a TAG TEAM / SIMUL fight's load (Players.c PortTagLoad);
 * the select screen, back from the fight, starts the teams again (Mary:
 * the partners were still picked) */
int PortTagFought;

void tag_select_reset(void)
{
    PortTagStage = 0;
    PortTagTeam[0][0] = PortTagTeam[0][1] = -1;
    PortTagTeam[1][0] = PortTagTeam[1][1] = -1;
}

static int tag_count(int side)
{
    return (PortTagTeam[side][0] >= 0) + (PortTagTeam[side][1] >= 0);
}

static int tag_complete(void)
{
    return tag_count(0) == 2 && tag_count(1) == 2;
}

/* the grid shows each side's point fighter the binary's way */
static void tag_sync(void)
{
    CharacterSelected = PortTagTeam[0][0];
    opponentCharacter = PortTagTeam[1][0];
}

/* a cell picked: `pad` 1 or 2 when that player's pad picked, else 0 */
static void tag_pick(int pad, long c)
{
    int side, k;

    if (pad == 1 || pad == 2)
        side = (PortPractice || PortVsCpu) ? (tag_count(0) < 2 ? 0 : 1) : pad - 1;
    else
        side = tag_count(0) < 2 ? 0 : 1;
    k = tag_count(side);
    if (k >= 2) {                       /* both in: the partner changes */
        if (c != PortTagTeam[side][0])
            PortTagTeam[side][1] = c;
        tag_sync();
        return;
    }
    if (k == 1 && c == PortTagTeam[side][0])
        return;                         /* the same fighter twice: no */
    PortTagTeam[side][k] = c;
    if (PortTagStage < 4)
        tag_order[PortTagStage++] = side;
    tag_sync();
}

/* BACK: the last pick out; 0 when there was none (BACK leaves the screen) */
static int tag_unpick(void)
{
    int side;

    if (PortTagStage <= 0)
        return 0;
    side = tag_order[--PortTagStage];
    if (PortTagTeam[side][1] >= 0)
        PortTagTeam[side][1] = -1;
    else
        PortTagTeam[side][0] = -1;
    tag_sync();
    CharacterConfirmed = -1;
    return 1;
}

static void tag_select_banner(void)
{
    const int es = Language[0] == 'E' && Language[1] == 'S';
    char step[64];

    /* the mode is experimental: said on the screen (Mary, 2026-12-03) */
    snprintf(step, sizeof step, es ? "J1 %d/2   %s (EXPERIMENTAL)   J2 %d/2"
                                   : "P1 %d/2   %s (EXPERIMENTAL)   P2 %d/2",
             tag_count(0), PortSimul ? "SIMUL" : "TAG TEAM", tag_count(1));
    /* the mod's title, in place of the game's SELECT YOUR FIGHTER */
    limeDrawFONT(&GameFont, es ? "ELIGE TUS EQUIPOS" : "SELECT YOUR TEAMS",
                 (float)FE_X(240.0f), (float)FE_Y(8.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, step, (float)FE_X(240.0f), (float)FE_Y(22.0f), 1,
                 FE_WidthScale * 0.55f, fontcol);
}

/* PLAY was pressed: 1 when both teams are complete and the fight goes on */
static int tag_select_step(void)
{
    if (!tag_complete()) {
        CharacterConfirmed = -1;
        return 0;
    }
    CharacterConfirmed = CharacterSelected = PortTagTeam[0][0];
    opponentCharacter = PortTagTeam[1][0];
    PortTagStage = 0;                   /* the teams stay for the fight */
    return 1;
}

/* ------------------------------------------------------- FE_Task_Character_Select
 *
 * armv7 0x0000ab54, 1152 bytes.  **Complete.**
 *
 * The character grid. `drawCharacterSelection(-1)` draws the portraits and does
 * the picking; this function is the frame around it -- the background, the
 * heading, Back, Play, and what each game mode does once a character is
 * confirmed.
 *
 * ### Three state words, and what each one means
 *
 *      CharacterSelected    the cell the finger is on, -1 for none
 *      CharacterConfirmed   the cell Play was pressed on, -1 for none
 *      opponentCharacter    the other player's, in mode 6 only
 *
 * Play is drawn only once `CharacterSelected != -1`, and in mode 6 only once
 * **both** it and `opponentCharacter` are set -- so the button appears when the
 * choice is complete rather than being drawn and disabled.
 *
 * Back is drawn only when `FE_TaskStackPointer > 0`: there is nothing to go back
 * to from the bottom of the stack, so the button is absent rather than inert.
 * Pressing it resets all three state words and `Character_SelectWait`.
 *
 * ### The background is one of a set, chosen elsewhere
 *
 *      limeDrawSprite(SelectBGTexture[BGRandomised], ...  0.9375f, 0.625f)
 *
 * `BGRandomised` indexes the array; nothing here picks it. The V range stops at
 * **0.625** and the U at 0.9375, so the art occupies five eighths of its
 * texture's height and fifteen sixteenths of its width -- not a power-of-two
 * fit, unlike the loading screen's clean 0.75.
 *
 * ### Confirming a character does something different in every mode
 *
 *      mode 0 (arcade)   if newGameFlag: Write_SaveData(); PopulateTower();
 *                        newGameFlag = 0
 *                        TowerState = -1; PushFETaskDeferred(0x1c)
 *      mode 3 (karnage)  Character2 = 0x19, start the fade
 *      mode 4 (survival) Character2 = TowerRand[abs(limeRand()) % 22],
 *                        start the fade
 *      mode 5            Character2 = 0x19, start the fade
 *      mode 6 (2 players) Character2 = opponentCharacter, start the fade
 *
 * **0x19 is the same opponent for karnage and mode 5** -- character 25, the
 * boss `PopulateTower` pins at the end of every ladder. Survival draws its
 * first opponent from `TowerRand`, the same 22-entry shuffle table `QuitAsWin`
 * redraws from after every survival win, with the same `abs()` before the
 * modulo.
 *
 * Arcade is the only mode that does not start a fade here: it pushes front-end
 * task 0x1c (the tower screen) instead, and `newGameFlag` decides whether the
 * ladder is rebuilt first. Committing the save **before** repopulating is the
 * order that makes an interrupted new game keep the old tower rather than half
 * of a new one.
 *
 * ### Once the fade has finished, the mode picks the next task
 *
 *      if (FE_FadeAdd == 0.0f && FE_Fade == 0.0f) {
 *          modes 3, 4, 5   CurrentTask = 4
 *          mode 6          LevelSelect = GetNextLevel(LevelSelect);
 *                          CurrentTask = 4;
 *                          log 0x7556 "2 Players on 1 iPad"
 *      }
 *
 * Only mode 6 advances the level. The other three go into the fight on whatever
 * `LevelSelect` already held, which is what makes the arena feel fixed in
 * karnage and survival and rotate in two-player.
 */
extern long  BGRandomised;              /* 0x000ff8b4 */
extern void *SelectBGTexture;           /* 0x00183f24, an ARRAY here */
extern float Character_SelectWait;      /* 0x000ff8c8 -- a FLOAT.
                                         * drawCharacterSelection reads it with
                                         * `vldr s14` and `vcmp.f32 s14, #0`; an
                                         * int would have been `cmp r3, #0`. The
                                         * `= 0` stores elsewhere are the same bits
                                         * either way and cannot tell them apart. */
extern long  newGameFlag;               /* 0x000ff850 */
extern long  TowerState;                /* 0x000ff9ac */
extern BUTTONNEW BUTTON_PLAY;           /* 0x001007e4 */

void EASDK_LogEventEnumEnumStringNum(long id, long a, const char *s,
                                     long b, long n);

/* Returns `CharacterConfirmed`: the last thing before its epilogue is
 * `ldr r0, [pc, ...]` resolving to 0x000ff8cc, then `ldr r0, [r0]`. It was
 * declared `void` here; corrected when FE_Task_Multiplayer_Character_Select
 * turned out to use the result. */
long drawCharacterSelection(long sel);
int  GetNextLevel(int cur);

/* Port: START's picture inside the select screen's PLAY, with the
 * on-screen controls off. */
static void p2_slot(void);              /* port: DUELO's player two, below */
extern int PortPractice;

static void start_glyph(void)
{
    char file[200];
    float w = (float)FE_W((float)BUTTON_PLAY.w);
    float h = (float)FE_H((float)BUTTON_PLAY.h), g = h * 0.5f;

    if (!PortHideControls || !PortStartGlyph(file, sizeof file))
        return;
    nav_glyph(file, (float)FE_X(240.0f) - w * 0.5f + w * 0.1f,
              (float)FE_Y((float)(0x130 - BUTTON_PLAY.h / 2)) + (h - g) * 0.5f, g);
}

void FE_Task_Character_Select(void)
{
    long back = 0;

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    limeDrawSprite((TEXTURE *)(&SelectBGTexture)[BGRandomised],
                   0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 0.9375f, 0.625f, col);

    if (PortTagFought) {                /* port: back from a TAG TEAM fight */
        PortTagFought = 0;
        if (GameMode == 6 && PortTag) {
            tag_select_reset();
            tag_sync();
            CharacterConfirmed = -1;
        }
    }
    if (GameMode == 6 && PortTag)
        tag_select_banner();            /* port: TAG TEAM's title */
    else
        limeDrawFONT(&GameFont, GameText(0x4a), (float)FE_X(240.0f),
                     (float)FE_Y(8.0f), 1, FE_WidthScale, fontcol);

    drawCharacterSelection(-1);

    if (FE_TaskStackPointer > 0) {
        PortFERightEdge = 1;
        back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

        limeDrawFONT(&GameFont, GameText(7), (float)FE_X(423.0f),
                     (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);
        PortFERightEdge = 0;

        if (back && PortTag && GameMode == 6 && tag_unpick()) {
            /* port: TAG TEAM, the last pick taken back */
        } else if (back) {
            PopFETaskDeferred();
            Character_SelectWait = 0;
            CharacterConfirmed   = -1;
            CharacterSelected    = -1;
            opponentCharacter    = -1;
        }
    }

    /* The fade has finished AND the screen is black: hand over to the fight. */
    if (FE_FadeAdd == 0.0f && FE_Fade == 0.0f) {
        if (GameMode == 3 || GameMode == 4 || GameMode == 5) {
            CurrentTask = 4;
        } else if (GameMode == 6) {
            LevelSelect = GetNextLevel(LevelSelect);
            CurrentTask = 4;
            /* port: the VERSUS screen, once STAGE SELECT has its stage
             * (PortVsGate, Task_GameInit; Mary 0.4.10, issue #224) */
            PortVsPending = 1;
            EASDK_LogEventEnumEnumStringNum(0x7556, 15,
                                            "2 Players on 1 iPad", 0, 0);
        }
    }

    /* Port, a test aid: UMK3_LOBBY_TEST picks a fighter online when nobody
     * has in fifteen seconds -- counted again each time the screen opens,
     * and left alone once a player moves the choice (Mary played a test
     * window: the second fight's was picked at once) */
    if (GameMode == 1 && getenv("UMK3_LOBBY_TEST")) {
        static float held;
        static unsigned last;
        static long auto_sel = -2, hand;
        extern unsigned PortTick;       /* game_main.c's frames, below */
        if (PortTick - last > 3) {      /* the screen opened again */
            held = 0.0f;
            hand = 0;
            auto_sel = -2;
        }
        last = PortTick;
        if (auto_sel != -2 && CharacterSelected != auto_sel)
            hand = 1;                   /* a player chose: theirs */
        held += 1.0f / limeFPSScaleFactor;
        if (!hand && held > 900.0f && CharacterConfirmed == -1) {
            if (CharacterSelected == -1)
                CharacterSelected = 0;
            auto_sel = CharacterSelected;
            printf("lobby test: fighter %ld picked\n", (long)CharacterSelected);
            CharacterConfirmed = CharacterSelected;
        } else if (auto_sel == -2)
            auto_sel = CharacterSelected;
    }

    /* Port, not in the binary: the pad's highlight passes PLAY by and
     * START (or the pause key) presses it, at once; its picture inside it. */
    if (GameMode == 6 && !PortPractice)
        p2_slot();                      /* port: player two, or the CPU */
    PortNavSkip = 1;
    if (GameMode == 6) {
        /* Both sides have to have chosen before Play appears. */
        if (CharacterSelected != -1 && opponentCharacter != -1
            && (!PortTag || tag_complete())) {  /* port: TAG TEAM, all four */
            if (DrawButtonNew(&BUTTON_PLAY, 0xf0, 0x130, 1) | PortStartPress())
                CharacterConfirmed = CharacterSelected;

            limeDrawFONT(&GameFont, GameText(0xc), (float)FE_X(240.0f),
                         (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);
            start_glyph();
        }
    } else {
        if (CharacterSelected != -1) {
            if (DrawButtonNew(&BUTTON_PLAY, 0xf0, 0x130, 1) | PortStartPress())
                CharacterConfirmed = CharacterSelected;

            limeDrawFONT(&GameFont, GameText(0xc), (float)FE_X(240.0f),
                         (float)FE_Y(296.0f), 1, FE_WidthScale, fontcol);
            start_glyph();
        }
    }
    PortNavSkip = 0;

    if (CharacterConfirmed == -1)
        return;

    if (GameMode == 6 && PortTag && !tag_select_step())
        return;                         /* port: TAG TEAM, the partners next */

    Character1 = CharacterConfirmed;

    if (GameMode == 0) {
        if (newGameFlag != 0) {
            Write_SaveData();
            PopulateTower();
            newGameFlag = 0;
        }
        TowerState = -1;
        PushFETaskDeferred(0x1c);
    }

    if (GameMode == 3) {
        FE_FadeAdd = -0.033333335f;
        Character2 = 0x19;
    } else if (GameMode == 4) {
        long r;

        FE_FadeAdd = -0.033333335f;
        r = limeRand();
        if (r < 0)
            r = -r;
        Character2 = TowerRand[r % 22];
    } else if (GameMode == 5) {
        FE_FadeAdd = -0.033333335f;
        Character2 = 0x19;
    } else if (GameMode == 6) {
        Character2 = opponentCharacter;
        FE_FadeAdd = -0.033333335f;
    }
}


/* ------------------------------------------------------- FE_Task_Button_Config
 *
 * armv7 0x000140c0, 1,304 bytes.  **Complete.**
 *
 * The controls screen: a half-size preview of the on-screen pad with four
 * toggle boxes around it, and a Back button that saves.
 *
 * ### It draws its background and then, sometimes, nothing else
 *
 * `ButtonEditMode` is checked **after** the background sprite goes out. When
 * the button editor is up this task still paints the page behind it every frame
 * and then returns, so the editor draws over a live background rather than a
 * frozen one.
 *
 * ### Four boxes, three settings and an editor
 *
 *      BOXLT (0x9c, 0x59)    Settings[4]   number of buttons, 5 or 6
 *      BOXRT (0x145, 0x59)   Settings[5]   preset layout or custom
 *      BOXLB (0x9c, 0xe0)    Settings[6]   button opacity, three steps
 *      BOXRB (0x145, 0xe0)   opens the button editor -- only when Settings[5]
 *
 * Every one is gated on `FE_FadeAdd == 0.0f`, so nothing responds mid-fade, and
 * the selection is remembered in one local that the tail acts on. The last box
 * exists only while `Settings[5]` is set: with a preset layout there is nothing
 * to edit, and the same flag also chooses which of two labels is drawn under
 * the heading and whether a fourth caption appears at all.
 *
 * ### Each setting wraps by clamping the ends, not by modulo
 *
 *      Settings[4]++;  if (n <= 4 || n > 6) n = 5;      two states, 5 and 6
 *      Settings[5]++;  if (n <  0 || n > 1) n = 0;      two states
 *      Settings[6]++;  if (n <  0 || n > 2) n = 0;      three states
 *
 * The `< 0` arms cannot fire from an increment; they are the compiler covering
 * the signed compare it was given. Written as they stand.
 *
 * ### Opacity is read here and applied to a single sample button
 *
 *      0 -> 0.5      1 -> 0.75      anything else -> 1.0
 *
 * -- the same three steps `DrawControlsPreview` applies to the whole pad, read
 * a second time here for the one 64x64 sample at (0x7c, 0xd0). That sample goes
 * through `drawSingleButton`, whose third argument this call site is the first
 * to pin down as a float.
 *
 * ### The preview's origin is computed backwards out of the scalers
 *
 *      DrawControlsPreview(-36, (long)(-40 - FE_YOffset / FE_HeightScale))
 *
 * so the y origin undoes the front end's vertical transform before the preview
 * applies it again: `FE_Y` will multiply by `FE_HeightScale` and add
 * `FE_YOffset`, and this pre-divides so the result lands 40 above the layout
 * origin whatever the screen. The x origin is a flat -36 with no such
 * correction, because `FE_X` has no offset term to undo.
 *
 * ### Entering the editor takes a snapshot first
 *
 * `PushFETaskDeferred(0x30)` is preceded by copying all three custom layouts
 * into their `Cancel...` twins, 0x78 bytes each, written as six rows of five
 * words rather than one flat copy. `FE_Task_Button_Edit` copies them back the
 * other way when its Cancel button is pressed -- the two halves of one undo.
 *
 * ### Back saves both files
 *
 * `Write_PresetButtonData()` then `Write_SettingsData()` then
 * `PopFETaskDeferred()`. The save happens on the way out and nowhere else, so a
 * setting changed and then backed out of by any other route is not persisted.
 */

#define BTNCFG_BUTTONS_LOW    5
extern int PortButtonsChosen;           /* runtime/game_main.c, port */
#define BTNCFG_BUTTONS_HIGH   6
#define BTNCFG_TASK_EDIT      0x30
#define BTNCFG_LAYOUT_ROWS    0x78      /* six entries of five words */
#define BTNCFG_LAYOUT_ROW     0x14

extern BUTTONNEW BUTTON_BOXRT;          /* 0x0010049c */

void DrawControlsPreview(long originX, long originY);
void drawSingleButton(int x, int y, float alpha);

void FE_Task_Button_Config(void)
{
    long  sel = 0;
    long  back;
    long  row, k;
    float alpha;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    if (ButtonEditMode)
        return;                         /* the editor draws over this */

    if (DrawButtonNew(&BUTTON_BOXLT, 0x9c, 0x59, 1) && FE_FadeAdd == 0.0f)
        sel = 1;
    if (DrawButtonNew(&BUTTON_BOXRT, 0x145, 0x59, 1) && FE_FadeAdd == 0.0f)
        sel = 2;
    if (DrawButtonNew(&BUTTON_BOXLB, 0x9c, 0xe0, 1) && FE_FadeAdd == 0.0f)
        sel = 3;
    if (Settings[5] != 0
        && DrawButtonNew(&BUTTON_BOXRB, 0x145, 0xe0, 1) && FE_FadeAdd == 0.0f)
        sel = 4;

    /* Port: on a wide surface the preview is centred in the top-left box
     * (BUTTON_BOXLT, centred at 0x9c, 0x59); see DrawControlsPreview. */
    {
        extern float PortPreviewCX, PortPreviewCY;

        PortPreviewCX = PortFEExtraX > 0.0f ? (float)FE_X(156.0f) : -1.0f;
        PortPreviewCY = (float)FE_Y(89.0f);
    }
    DrawControlsPreview(-36, (long)(-40.0f - FE_YOffset / FE_HeightScale));

    limeDrawFONT(&GameFont, GameText(0xe5),
                 FE_X(325.0f), FE_Y(72.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(Settings[5] ? 0x111 : 0x122),
                 FE_X(325.0f), FE_Y(88.0f), 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0xe6),
                 FE_X(156.0f), FE_Y(184.0f), 1, FE_WidthScale, fontcol);

    if (Settings[6] == 0)
        alpha = 0.5f;
    else if (Settings[6] == 1)
        alpha = 0.75f;
    else
        alpha = 1.0f;
    drawSingleButton(0x7c, 0xd0, alpha);

    if (Settings[5] != 0)
        limeDrawFONT(&GameFont, GameText(0x59),
                     FE_X(325.0f), FE_Y(216.0f), 1, FE_WidthScale, fontcol);

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    switch (sel) {
    case 1:
        Settings[4]++;
        if (Settings[4] <= 4 || Settings[4] > BTNCFG_BUTTONS_HIGH)
            Settings[4] = BTNCFG_BUTTONS_LOW;
        PortButtonsChosen = 1;          /* Port: the player's (game_main.c) */
        break;
    case 2:
        Settings[5]++;
        if (Settings[5] < 0 || Settings[5] > 1)
            Settings[5] = 0;
        break;
    case 3:
        Settings[6]++;
        if (Settings[6] < 0 || Settings[6] > 2)
            Settings[6] = 0;
        break;
    case 4:
        /* snapshot all three layouts so the editor's Cancel can put them back */
        for (row = 0; row != BTNCFG_LAYOUT_ROWS; row += BTNCFG_LAYOUT_ROW)
            for (k = 0; k < BTNCFG_LAYOUT_ROW; k += 4) {
                *(long *)&CancelCustomButtonsPos4[row + k] =
                    *(const long *)&CustomButtonsPos4[row + k];
                *(long *)&CancelCustomButtonsPos5[row + k] =
                    *(const long *)&CustomButtonsPos5[row + k];
                *(long *)&CancelCustomButtonsPos6[row + k] =
                    *(const long *)&CustomButtonsPos6[row + k];
            }
        /* Port, not in the binary: the opacities too, none chosen yet */
        memcpy(PortButtonAlphaCancel, PortButtonAlpha, sizeof PortButtonAlpha);
        memcpy(PortStickCancel, PortStick, sizeof PortStick);
        PortEditSel = -1;
        PushFETaskDeferred(BTNCFG_TASK_EDIT);
        break;
    default:
        break;
    }

    if (back) {
        Write_PresetButtonData();
        Write_SettingsData();
        PopFETaskDeferred();
    }
}


/* ------------------------------------------------------------------ Task_FEMain
 *
 * armv7 0x00004f58, 1,476 bytes.  **Complete.**
 *
 * The front end's per-frame task: pick the music, run whichever screen is
 * current, advance the fade, and then -- only at the bottom of a fade-out --
 * act on the pending push and pop the screens have been queueing.
 *
 * ### The screen is dispatched through a table, and one entry is special-cased
 *
 *      fn = FETaskFunctionList[FE_CurrentTask];
 *      hideTicker = (fn == FE_Task_Main_Menu) ? 0 : 1;
 *      fn();
 *
 * The compare is against the **function pointer**, not the task id, so the
 * ticker is hidden by identity: any task id whose table slot holds
 * `FE_Task_Main_Menu` shows it.
 *
 * ### Three tunes, chosen by task id and latched
 *
 *      task 0x2a or 0x1b   CharacterSelect.mp3     FETuneSelection = 1
 *      task 0x1c           TowerScreen.mp3         FETuneSelection = 2
 *      anything else       MainMenu.mp3            FETuneSelection = 0
 *
 * `FETuneSelection` is the latch: the tune is only restarted when the selection
 * actually changes, so moving between two screens that share a tune does not
 * cut it. Each arm is `limeStopTune()` then `limePlayTune(name,
 * MusicVol[Settings[2]], 1)`, and the whole thing is skipped when `Settings[2]`
 * is 0 -- **but the latch is still updated**, so turning music on while sitting
 * on a screen does not start its tune until you leave and come back.
 *
 * ### The music fade divides differently here than in the fight
 *
 *      limeSetTuneVol(MusicVol[Settings[2]] * FE_Fade)
 *
 * `Task_GameMain` fades the tune with `FE_Fade * 100`; this one scales the
 * configured volume instead, so the front end fades from whatever the setting
 * says and the fight fades from full. `FadeMusicOut` clears itself at zero in
 * both.
 *
 * ### The screen transition happens at the bottom of the fade, not at the top
 *
 * `PendingPush`, `PendingPop` and `PendingPopAll` are queued by the screens
 * through `PushFETaskDeferred` and friends and are only read here, and only in
 * the arm where `FE_Fade` has just gone `<= 0` with `FE_FadeAdd` negative --
 * that is, on the frame the screen is fully black. That is what makes every
 * front-end transition a fade to black, swap, fade back in; both arms end by
 * setting `FE_FadeAdd = 1/30` to start the fade back.
 *
 * ### The stack has a ceiling and a special case above it
 *
 *      FE_TaskStackPointer < 0x200   push: save the current task, take the new
 *      otherwise                     drop the push silently
 *
 * and one task is excluded by hand: with `FE_CurrentTask == 0x2c` and anything
 * on the stack, the push is refused with `puts("IGNORING PENDING PUSH")`.
 * Pushing task 0x2b prints `"PUSHING MP VS SCREEN"` and then pushes normally.
 *
 * `PendingPop` is not a count but a small enumeration: 1 pops one screen, 2
 * pops **two**, and 0x29a tears the whole stack down and rebuilds it into the
 * multiplayer lobby -- `PushFETask(1)`, `FE_CurrentTask = 3`,
 * `resetPeerNames()`, `startMP()`. Every pop is bracketed by
 * `FE_Special_Destroys()` and `FE_Special_Inits()`.
 *
 * ### It measures its own frame rate and never uses the answer
 *
 *      averageScaleFactor += limeFPSScaleFactor;
 *      if (++averageScaleFactorCnt > 30) {
 *          averageScaleFactorOutput = averageScaleFactor / averageScaleFactorCnt;
 *          averageScaleFactorCnt = 0; averageScaleFactor = 0;
 *      }
 *
 * A thirty-frame rolling average of the frame-time scale, written to a global
 * nothing else in the binary reads. Debug instrumentation that shipped.
 */

#define FEMAIN_TASK_CHARSELECT_A  0x2a
#define FEMAIN_TASK_CHARSELECT_B  0x1b
#define FEMAIN_TASK_TOWER         0x1c
#define FEMAIN_TASK_NO_PUSH       0x2c   /* refuses a push with a stack */
#define FEMAIN_TASK_MP_VS         0x2b   /* announces itself on the way in */
#define FEMAIN_TUNE_MAIN          0
#define FEMAIN_TUNE_CHARSELECT    1
#define FEMAIN_TUNE_TOWER         2
#define FEMAIN_STACK_MAX          0x200
#define FEMAIN_POP_ONE            1
#define FEMAIN_POP_TWO            2
#define FEMAIN_POP_TO_LOBBY       0x29a
#define FEMAIN_LOBBY_TASK         3
#define FEMAIN_FADE_IN_STEP       (1.0f / 30.0f)
#define FEMAIN_AVERAGE_FRAMES     30

extern long   FETuneSelection;          /* 0x000ff8f4 */
extern long   lobbyInfoFade;            /* 0x000ff808 */
extern float  averageScaleFactor;       /* 0x001017b0 */
extern long   averageScaleFactorCnt;    /* 0x001017b4 */
extern float  averageScaleFactorOutput; /* 0x001017b8 -- written, never read */
extern void (*const FETaskFunctionList[])(void);   /* 0x0017d51c */
void FE_Task_Online(void);              /* port */
void FE_Task_FatalTrainer(void);        /* port: EXTRAS > FATALITY TRAINER */
void FE_Task_Mods(void);                /* port: EXTRAS > MODS */
void FE_Task_Packs(void);               /* port: EXTRAS > TEXTURE PACKS */
void FE_Task_Replays(void);             /* port: EXTRAS > REPLAYS */
void PortMainBanner(void);              /* port, with FE_Task_Online */

void limeSetColourMask(long r, long g, long b, long a);
void heartbeatUpdate(void);
void startMP(void);

/* Stop the tune and start `file` at the configured volume, if music is on.
 * Three call sites, identical but for the file name. */
static void FEMain_SwitchTune(const char *file)
{
    if (Settings[2] == 0)
        return;
    limeStopTune();
    limePlayTune(file, (long)MusicVol[Settings[2]], 1);
}

void stage_menu_fe_frame(void);         /* runtime/debug_menu.c, port */

void Task_FEMain(void)
{
    void (*fn)(void);
    long task;

    GameCounter += 1.0f / limeFPSScaleFactor;

    limeEnableAlphaBlending_Basic();
    limeSetColourMask(1, 1, 1, 0);
    limeSet2DDrawing();
    limeFillRect(0.0f, 0.0f,
                 (float)limeScreenWidth, (float)limeScreenHeight,
                 0.0f, 0.0f, 0.0f, 1.0f);

    /* ---- the tune, latched on FETuneSelection ---- */
    task = FE_CurrentTask;
    if (task == FEMAIN_TASK_CHARSELECT_A || task == FEMAIN_TASK_CHARSELECT_B) {
        if (FETuneSelection != FEMAIN_TUNE_CHARSELECT) {
            FETuneSelection = FEMAIN_TUNE_CHARSELECT;
            FEMain_SwitchTune("CharacterSelect.mp3");
        }
    } else if (task == FEMAIN_TASK_TOWER) {
        if (FETuneSelection != FEMAIN_TUNE_TOWER) {
            FETuneSelection = FEMAIN_TUNE_TOWER;
            FEMain_SwitchTune("TowerScreen.mp3");
        }
    } else {
        if (FETuneSelection != FEMAIN_TUNE_MAIN) {
            FETuneSelection = FEMAIN_TUNE_MAIN;
            FEMain_SwitchTune("MainMenu.mp3");
        }
    }

    stage_menu_fe_frame();              /* port: back from STAGE SELECT */

    /* ---- run the current screen ---- */
    /* port: the ONLINE screen, after the binary's 51 (FE_Task_Online) */
    fn = FE_CurrentTask == 51 ? FE_Task_Online
       : FE_CurrentTask == 52 ? FE_Task_FatalTrainer   /* port */
       : FE_CurrentTask == 53 ? FE_Task_Mods           /* port */
       : FE_CurrentTask == 54 ? FE_Task_Packs          /* port */
       : FE_CurrentTask == 55 ? FE_Task_Replays        /* port */
       : FETaskFunctionList[FE_CurrentTask];
    hideTicker = (fn == FE_Task_Main_Menu) ? 0 : 1;
    (*fn)();                            /* the table entry, not a named call */
    if (fn == FE_Task_Main_Menu)        /* port: the player's banner, top right */
        PortMainBanner();

    /* ---- the fade, and the transitions that ride the bottom of it ---- */
    if (FE_FadeAdd != 0.0f) {
        FE_Fade += FE_FadeAdd / limeFPSScaleFactor;

        if (FE_Fade <= 0.0f) {
            BGRandomised = 0;

            if (FE_FadeAdd < 0.0f) {
                FE_Fade    = 0.0f;
                FE_FadeAdd = 0.0f;

                if (PendingPush != -1) {
                    puts("pending push:");
                    dumpStack();

                    if (FE_CurrentTask == FEMAIN_TASK_NO_PUSH
                        && FE_TaskStackPointer != 0) {
                        printf("IGNORING PENDING PUSH");
                    } else if (FE_TaskStackPointer < FEMAIN_STACK_MAX) {
                        FE_Special_Destroys();
                        FE_CurrentTaskStack[FE_TaskStackPointer] = FE_CurrentTask;
                        FE_TaskStackPointer++;
                        FE_CurrentTask = PendingPush;
                        if (PendingPush == FEMAIN_TASK_MP_VS)
                            puts("PUSHING MP VS SCREEN");
                        FE_Special_Inits();
                    }

                    PendingPush = -1;
                    FE_FadeAdd  = FEMAIN_FADE_IN_STEP;
                    dumpStack();
                }

                if (PendingPop != -1) {
                    puts("pending pop:");
                    dumpStack();

                    if (PendingPop == FEMAIN_POP_ONE) {
                        if (FE_TaskStackPointer != 0) {
                            FE_TaskStackPointer--;
                            FE_Special_Destroys();
                            FE_CurrentTask =
                                FE_CurrentTaskStack[FE_TaskStackPointer];
                            FE_Special_Inits();
                        }
                    } else if (PendingPop == FEMAIN_POP_TWO) {
                        if (FE_TaskStackPointer > 1) {
                            FE_TaskStackPointer--;
                            FE_Special_Destroys();
                            FE_CurrentTask =
                                FE_CurrentTaskStack[FE_TaskStackPointer];
                            FE_Special_Inits();

                            FE_TaskStackPointer--;
                            FE_Special_Destroys();
                            FE_CurrentTask =
                                FE_CurrentTaskStack[FE_TaskStackPointer];
                            FE_Special_Inits();
                        }
                    } else if (PendingPop == FEMAIN_POP_TO_LOBBY) {
                        FE_TaskStackPointer = 0;
                        FE_Special_Destroys();
                        FE_CurrentTask = 0;
                        FE_Special_Inits();

                        PushFETask(1);
                        FE_CurrentTask     = FEMAIN_LOBBY_TASK;
                        lobbyInfoFade      = 0;
                        mpLobbyCurrentPage = 0;
                        resetPeerNames();
                        startMP();
                    }

                    if (PendingPopAll != -1) {
                        FE_TaskStackPointer = 0;
                        FE_Special_Destroys();
                        FE_CurrentTask = PendingPopAll;
                        FE_Special_Inits();
                        PendingPopAll = -1;
                    }

                    PendingPop = -1;
                    FE_FadeAdd = FEMAIN_FADE_IN_STEP;
                    dumpStack();
                }
            }
        }

        if (FE_Fade >= 1.0f && FE_FadeAdd > 0.0f) {
            FE_Fade    = 1.0f;
            FE_FadeAdd = 0.0f;
        }

        /* the tune rides the same fade, scaled by the configured volume
         * (port: not into STAGE SELECT, where it plays on) */
        if (Settings[2] != 0 && FadeMusicOut != 0) {
            if (!stage_menu_keeps_tune())
                limeSetTuneVol((long)(MusicVol[Settings[2]] * FE_Fade));
            if (FE_Fade == 0.0f)
                FadeMusicOut = 0;
        }
    }

    limeDisableDepthTest();

    /* port: the fade is drawn last instead, over what the port adds on top
     * of the frame (game_main.c, debug_menu.c ui_fade_layer; Mary, 0.4.10) */
    if (FE_Fade != 1.0f && !PortFadeOnTop)
        limeFillRect(0.0f, 0.0f,
                     (float)limeScreenWidth, (float)limeScreenHeight,
                     0.0f, 0.0f, 0.0f, 1.0f - FE_Fade);

    /* ---- a thirty-frame average nothing reads ---- */
    averageScaleFactor += limeFPSScaleFactor;
    averageScaleFactorCnt++;
    if (averageScaleFactorCnt > FEMAIN_AVERAGE_FRAMES) {
        averageScaleFactorOutput =
            averageScaleFactor / (float)averageScaleFactorCnt;
        averageScaleFactorCnt = 0;
        averageScaleFactor    = 0.0f;
    }

    heartbeatUpdate();
}


/* ------------------------------------------------------------- FE_Task_Options
 *
 * armv7 0x00019e8c, 1,496 bytes.  **Complete.**
 *
 * The Options page. It is drawn **on top of the main menu**, not instead of it:
 * the same background, the same `DrawVortex3D`, and the same five main-menu
 * touch areas are hit-tested every frame, with a sliding panel of three options
 * over the right-hand side.
 *
 * ### The main menu is still live underneath
 *
 * `TouchAreaWH` runs for all five main-menu entries at the same coordinates
 * `FE_Task_Main_Menu` uses, and a hit on any of them leaves this page. So the
 * menu behind the panel is not a picture -- it is the menu, and the Options
 * page is a slide-over.
 *
 * ### DrawMainMenu is called with one entry lit and the rest at zero
 *
 * The compiler turned `DrawMainMenu((a>>1)+k, ...)` into a chain that tests the
 * five touch words in order and passes a constant set for whichever is held:
 *
 *      nothing held      (2, 0, 0, 0, 5)
 *      Options held      (1, 0, 0, 0, 5)
 *      Play held         (0, 2, 0, 0, 5)
 *      Help held         (0, 0, 2, 0, 5)
 *      Extras held       (0, 0, 0, 2, 5)
 *      More held         (0, 0, 0, 0, 2)
 *      mid-slide         (0, 0, 0, 0, 5)
 *
 * Note the idle case: the Options entry is passed **2** rather than 0, which is
 * how it draws as the current page, and drops to 1 while it is being pressed.
 * The other four are 0 until pressed. `FE_Task_Main_Menu` passes the same
 * function `(touch >> 1) + 1` for all five and `+ 3` for the last; this page
 * passes a different set, so the two screens do not share a formula.
 *
 * ### Everything slides on one float
 *
 *      panel x  = FE_X(FESlideOffset * 240 + 272)
 *      option x = FESlideOffset * 240 + 384
 *
 * `FESlideOffset` is 0 when the panel is home, so the whole page is one
 * multiply away from being off-screen, and `MaintainFESlide()` drives it. While
 * it is non-zero nothing responds: the option handlers are skipped entirely and
 * the ticker still draws.
 *
 * ### The three options, and the two that leave differently
 *
 *      y=80   GameText(0xc9)   SETTINGS                PushFETaskDeferred(9)
 *      y=144  GameText(0xe3)   BUTTON CONFIG           PushFETaskDeferred(0xa)
 *      y=208  GameText(0xca)   MANAGE SOCIAL FEATURES  PushFETaskDeferred(0xc)
 *
 * all at x = slide + 384, scale 1.25, wrapped at `FE_W(186)`, and all released
 * the same way -- inside last frame, outside now, finger off the screen. The
 * social one also sets `socialConnectionAvailable = -1` first, so the page it
 * pushes starts by not knowing whether it has a connection.
 *
 * The main-menu hits leave by the slide instead: `FESlideDir = 1` and
 * `FESlideNextTask` set to where to go. **Options itself is the exception** --
 * pressing Options while on Options sets `FESlideNextTask = -1` and does not
 * call `PopFETask()`, where Play, Help and Extras all pop first.
 *
 * ### The click is played once, before the branch, for the three panel options
 *
 *      if (sel > 0 && Settings[3]) limePlaySound(SFXHandle[0x68/4], ...)
 *
 * `sel > 0` covers 1, 2 and 3 -- the panel -- and also 5 through 9, the main
 * menu. Only `sel == -1`, nothing pressed, is silent.
 *
 * ### More Games announces itself in hashes
 *
 * `puts("#########################\nENTERING STORE(9)!\n#####...")` before
 * `EASDK_GetMoreGames`. `FE_Task_Main_Menu` has the same shout with `(opt 4`
 * instead of `(9)!`, and one of the two is missing its closing hashes. Both
 * shipped.
 */

#define FEOPT_SLIDE_SPAN      240.0f
#define FEOPT_PANEL_X         272.0f
#define FEOPT_OPTION_X        384.0f
#define FEOPT_OPTION_SCALE    1.25f
#define FEOPT_OPTION_WIDTH    186.0f
/* port (Mary): four entries since EDIT PROFILE, centred on the panel as
 * the binary's three were (80 / 144 / 208, 64 apart) */
#define FEOPT_ROW1            70.0f
#define FEOPT_ROW2            126.0f
#define FEOPT_ROW3            182.0f
#define FEOPT_ROW4            238.0f
#define FEOPT_TASK_SETTINGS   9
#define FEOPT_TASK_BUTTONS    0xa
#define FEOPT_TASK_SOCIAL     0xc
#define FEOPT_SFX_CLICK       (0x68 / 4)

extern long Touch_Options1;             /* 0x00100edc */
extern long Touch_Options2;             /* 0x00100ee0 */
extern long Touch_Options3;             /* 0x00100ee4 */
extern long LastTouch_Options1;         /* 0x00100ed0 */
extern long LastTouch_Options2;         /* 0x00100ed4 */
extern long LastTouch_Options3;         /* 0x00100ed8 */

void FE_Task_Options(void)
{
    long sel;

    PortOptionShift = PortFEExtraX * 0.25f;   /* port, see DrawOptionAsButton */

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);

    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    /* ---- the main menu underneath is still live ---- */
    PortNavTab = 1;                     /* port: see PortNavTab */
    PortNavTabN = 0;
    PortNavTabSelf = 0;
    Touch_MMOptions = TouchAreaWH(0, 0, 0xc4, 0x44);
    sel = (Touch_MMOptions & 1) ? 5 : -1;

    Touch_MMPlay = TouchAreaWH(0, 0x5a, 0xed, 0x34);
    if (Touch_MMPlay & 1)
        sel = 6;

    Touch_MMHelp = TouchAreaWH(0, 0xa0, 0xd2, 0x32);
    if (Touch_MMHelp & 1)
        sel = 7;

    Touch_MMExtra = TouchAreaWH(0, 0xd2, 0xc4, 0x3c);
    if (Touch_MMExtra & 1)
        sel = 8;

    Touch_MMMore = TouchAreaWH(0, 0x11c, 0xa8, 0x32);
    if (Touch_MMMore & 1)
        sel = 9;
    PortNavTab = 0;

    /* ---- one entry lit, the rest at zero ---- */
    if (FESlideOffset != 0.0f)
        DrawMainMenu(0, 0, 0, 0, 5);
    else if ((Touch_MMOptions >> 1) != 0)
        DrawMainMenu(1, 0, 0, 0, 5);
    else if ((Touch_MMPlay >> 1) != 0)
        DrawMainMenu(0, 2, 0, 0, 5);
    else if ((Touch_MMHelp >> 1) != 0)
        DrawMainMenu(0, 0, 2, 0, 5);
    else if ((Touch_MMExtra >> 1) != 0)
        DrawMainMenu(0, 0, 0, 2, 5);
    else if ((Touch_MMMore >> 1) != 0)
        DrawMainMenu(0, 0, 0, 0, 2);
    else
        DrawMainMenu(2, 0, 0, 0, 5);    /* Options lit as the current page */

    /* ---- the sliding panel ---- */
    limeDrawSprite((TEXTURE *)FENew1Texture,
                   FE_X(FESlideOffset * FEOPT_SLIDE_SPAN + FEOPT_PANEL_X),
                   FE_Y(-32.0f),
                   PortPanelW(FE_X(FESlideOffset * FEOPT_SLIDE_SPAN + FEOPT_PANEL_X)),
                   FE_H(384.0f),
                   0.5f, 0.0f, 0.5f, 0.75f, col);

    LastTouch_Options1 = Touch_Options1;
    Touch_Options1 = DrawOptionAsButton(GameText(0xc9),
                                        FESlideOffset * FEOPT_SLIDE_SPAN
                                            + FEOPT_OPTION_X,
                                        FEOPT_ROW1, FEOPT_OPTION_SCALE,
                                        &mmfontcol[(LastTouch_Options1 + 1) * 4],
                                        FE_W(FEOPT_OPTION_WIDTH));
    if (LastTouch_Options1 != 0 && Touch_Options1 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 1;

    LastTouch_Options2 = Touch_Options2;
    Touch_Options2 = DrawOptionAsButton(GameText(0xe3),
                                        FESlideOffset * FEOPT_SLIDE_SPAN
                                            + FEOPT_OPTION_X,
                                        FEOPT_ROW2, FEOPT_OPTION_SCALE,
                                        &mmfontcol[(LastTouch_Options2 + 1) * 4],
                                        FE_W(FEOPT_OPTION_WIDTH));
    if (LastTouch_Options2 != 0 && Touch_Options2 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 2;

    LastTouch_Options3 = Touch_Options3;
    Touch_Options3 = DrawOptionAsButton(GameText(0xca),
                                        FESlideOffset * FEOPT_SLIDE_SPAN
                                            + FEOPT_OPTION_X,
                                        FEOPT_ROW3, FEOPT_OPTION_SCALE,
                                        &mmfontcol[(LastTouch_Options3 + 1) * 4],
                                        FE_W(FEOPT_OPTION_WIDTH));
    if (LastTouch_Options3 != 0 && Touch_Options3 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 3;

    /* port (Mary): EDIT PROFILE, the ONLINE screen's PROFILE > MY PROFILE */
    {
        static long Touch_Options4, LastTouch_Options4;
        static char text[2][32];
        const char *s = Language[0] == 'E' && Language[1] == 'S' ? "EDITAR PERFIL" : "EDIT PROFILE";
        int k;

        /* the font's UTF-16, the FF FE mark first (PortUC's form) */
        text[0][0] = (char)0xff;
        text[0][1] = (char)0xfe;
        for (k = 0; s[k] && k < 14; k++) {
            text[0][2 + 2 * k] = s[k];
            text[0][3 + 2 * k] = 0;
        }
        text[0][2 + 2 * k] = text[0][3 + 2 * k] = 0;
        LastTouch_Options4 = Touch_Options4;
        Touch_Options4 = DrawOptionAsButton(text[0],
                                            FESlideOffset * FEOPT_SLIDE_SPAN
                                                + FEOPT_OPTION_X,
                                            FEOPT_ROW4, FEOPT_OPTION_SCALE,
                                            &mmfontcol[(LastTouch_Options4 + 1) * 4],
                                            FE_W(FEOPT_OPTION_WIDTH));
        if (LastTouch_Options4 != 0 && Touch_Options4 == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 4;
        (void)text[1];
    }

    MaintainFESlide();

    /* ---- nothing responds mid-slide ---- */
    if (FESlideOffset == 0.0f) {
        if (sel > 0 && Settings[3] != 0)
            limePlaySound(SFXHandle[FEOPT_SFX_CLICK],
                          MusicVol[Settings[3]] / 100.0f, 1.0f, 0);

        if (sel == 1) {
            PushFETaskDeferred(FEOPT_TASK_SETTINGS);
            EASDK_LogEvent(0xc35e, 15, "OPTIONS", 15, "SETTINGS");
        } else if (sel == 2 && PortHideControls) {
            /* port: with the on-screen controls off, the keys and pads'
             * setup instead of the touch layout's */
            set_menu_open_controls();
        } else if (sel == 2) {
            PushFETaskDeferred(FEOPT_TASK_BUTTONS);
            EASDK_LogEvent(0xc35e, 15, "OPTIONS", 15, "BUTTON CONFIG");
        } else if (sel == 3) {
            socialConnectionAvailable = -1;
            PushFETaskDeferred(FEOPT_TASK_SOCIAL);
            EASDK_LogEvent(0xc35e, 15, "OPTIONS", 15,
                           "MANAGE SOCIAL FEATURES");
        } else if (sel == 4) {
            void PortOnlineOpenProfile(void);   /* port: EDIT PROFILE */
            PortOnlineOpenProfile();
        } else if (sel == 5) {
            /* Options on Options: slide, but do not pop */
            FESlideDir      = 1;
            FESlideNextTask = -1;
        } else if (sel == 6) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 1;
        } else if (sel == 7) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = sel;      /* 7, taken from the selection */
        } else if (sel == 8) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 6;
        } else if (sel == 9) {
            puts("#########################\n"
                 "ENTERING STORE(9)!\n"
                 "##########################");
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "MORE GAMES");
            EASDK_GetMoreGames(Language, 0);
        }
    }

    DrawTicker();
    achievementsDraw();

    PortOptionShift = 0.0f;
}


/* -------------------------------------------------------- FE_Task_Single_Player
 *
 * armv7 0x000183b0, 1,404 bytes.  **Complete.**
 *
 * The screen you get after losing a single-player match: two labelled halves
 * over the game-over art, a Back button, and a fade that decides what happens
 * next. It serves both the arcade ladder and survival, and the two differ only
 * in what the left half does and what gets reset on the way out.
 *
 * ### Two touch halves, hit-tested as rectangles, not as buttons
 *
 *      left   (0x10,  0xb8, 0xd0, 0x66)
 *      right  (0x100, 0xb8, 0xd0, 0x66)
 *
 * `TouchAreaWH` returns 0, 1 or 2: **2 means held and 1 means released**, and
 * the two are treated differently. A 2 draws `DrawRedHighlight` over the same
 * rectangle -- and the compiler rebuilt the x for that call out of the return
 * value with `adds r0, #0xe` and `adds r0, #0xfe`, because 2 + 0xe is 0x10 and
 * 2 + 0xfe is 0x100. The highlight coordinates are only correct because the
 * held return is exactly 2.
 *
 * Either half clears `JustWon` on any touch, held or released.
 *
 * ### The left half: continue, and it means two different things
 *
 *      GameMode == 4 (survival)  survivalWinStreak = SurvivalStage
 *                                Character1 = SurvivalCharacter1
 *                                FadeMusicOut = 1, fade out
 *      otherwise (the ladder)    Load_SaveData(), TowerState = -1,
 *                                PushFETaskDeferred(0x1c)
 *
 * so survival restarts from its own saved stage and character with a music
 * fade, and the ladder loads the save and pushes the tower screen. Both log
 * `getStageName(Destiny, Stage)` -- event 0x754c here and 0x754d on the other
 * half.
 *
 * ### The right half: quit, behind a modal
 *
 * `limeModalAreYouSure()` is a **blocking** system dialog -- the return is
 * normalised to 0 or 1 and printed as `"RESULT = %d\n"`, a debug line that
 * shipped. On yes it sets `Single_Player_NextTask = 1` and starts the fade out;
 * on no it still logs the event and still prints.
 *
 * The right half also runs its handler **without setting the selection** -- it
 * falls straight into the modal from the touch test -- which leaves the
 * `sel == 2` arm below it unreachable. The selection only ever holds 0 or 1.
 *
 * ### What the fade does at the bottom
 *
 * Nothing below here happens until `FE_FadeAdd <= 0` and `FE_Fade == 0`: the
 * screen has to be fully black.
 *
 *      Single_Player_NextTask == 0   survival only: CurrentTask = 4
 *      otherwise, GameMode == 4      SurvivalHealth = 100, SurvivalStage = 0,
 *                                    survivalWinStreak = 0
 *      otherwise                     GameStarted = 0, Destiny = -1, Stage = 0,
 *                                    Write_SaveData(), PopulateTower(),
 *                                    newGameFlag = 1, winStreak = 0
 *
 * and both of the last two then empty the front-end stack, set
 * `FE_CurrentTask = 0`, `PushFETask(0x1b)` and fade back in. So quitting out of
 * the ladder **rewrites the save** -- `Destiny = -1` and `Stage = 0` are
 * committed by `Write_SaveData()` before `PopulateTower()` builds a fresh
 * ladder.
 *
 * ### A zero that is added to five y coordinates
 *
 * Every `limeDrawFONT` here adds `s16` to its y, and `s16` is loaded from a
 * pool word that is 0. Five dead adds; transcribed away, because writing
 * `+ 0.0f` five times would suggest the value could be something else.
 */

#define FESP_LEFT_X       PC_LX(0x10)
#define FESP_RIGHT_X      PC_RX(0x100)
#define FESP_HALF_Y       PC_Y(0xb8)
#define FESP_HALF_W       0xd0
/* the iPad build (0x18368 there) makes the boxes (int)(102 * limeScreenHeight
 * / 640) tall: 122 on its 768 */
#define FESP_HALF_H       PC_H(PortIPadTall ? 122 : 0x66)
#define FESP_HALF_THICK   0xb
#define FESP_TOUCH_HELD   2
#define FESP_TOUCH_TAP    1
#define FESP_TASK_TOWER   0x1c
#define FESP_TASK_RESTART 0x1b
#define FESP_MODE_SURVIVAL 4
#define FESP_FADE_STEP    (1.0f / 30.0f)

extern long Single_Player_NextTask;     /* 0x00100e90 */
extern long JustWon;                    /* 0x000ff9b0 */
extern long SurvivalStage;              /* 0x000ff980 */
extern long SurvivalCharacter1;         /* 0x000ff990 */
extern long SurvivalHealth;             /* 0x000ff994 */
extern long survivalWinStreak;          /* 0x0014e1ec */

long limeModalAreYouSure(void);
void Load_SaveData(void);

void FE_Task_Single_Player(void)
{
    long sel = 0;
    long back;
    long hit;
    /* the iPad build (0x1836c there): the texts 36 points lower, BACK at
     * y 322, and both halves limeScreenHeight / 640 * 102 tall (122) */
    float dy = PortIPadTall ? IPAD_PT(36.0f) : 0.0f;

    limeFillRect(0.0f, 0.0f,
                 (float)limeScreenWidth, (float)limeScreenHeight,
                 0.0f, 0.0f, 0.0f, 1.0f);

    PortDrawGameOverTop(col);
    PortDrawGameOverBottom(FE_Y(143.0f), col);

    limeDrawFONT(&GameFont, GameText(0x51),
                 FE_X(PC_TL(120.0f)), FE_Y(216.0f) + dy, 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x52),
                 FE_X(PC_TL(120.0f)), FE_Y(232.0f) + dy, 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x5c),
                 FE_X(PC_TR(360.0f)), FE_Y(216.0f) + dy, 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x5d),
                 FE_X(PC_TR(360.0f)), FE_Y(232.0f) + dy, 1, FE_WidthScale, fontcol);

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, PortIPadTall ? 0x142 : 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f) + dy, 1, FE_WidthScale, fontcol);

    /* ---- the left half ---- */
    hit = TouchAreaWH(FESP_LEFT_X, FESP_HALF_Y, PC_LW(0xd0), FESP_HALF_H);
    if (hit != 0) {
        JustWon = 0;
        if (hit == FESP_TOUCH_HELD)
            DrawRedHighlight(FESP_LEFT_X, FESP_HALF_Y, PC_LW(0xd0),
                             FESP_HALF_H, FESP_HALF_THICK);
        else if (hit == FESP_TOUCH_TAP && FE_FadeAdd == 0.0f)
            sel = hit;                  /* 1 */
    }

    /* ---- the right half, which acts here rather than through `sel` ---- */
    hit = TouchAreaWH(FESP_RIGHT_X, FESP_HALF_Y, PC_RW(0xd0), FESP_HALF_H);
    if (hit != 0) {
        JustWon = 0;
        if (hit == FESP_TOUCH_HELD) {
            DrawRedHighlight(FESP_RIGHT_X, FESP_HALF_Y, PC_RW(0xd0),
                             FESP_HALF_H, FESP_HALF_THICK);
        } else if (hit == FESP_TOUCH_TAP && FE_FadeAdd == 0.0f) {
            int result = (limeModalAreYouSure() != 0) ? 1 : 0;

            if (result) {
                Single_Player_NextTask = 1;
                FE_FadeAdd = -FESP_FADE_STEP;
            }
            printf("RESULT = %d\n", result);
            EASDK_LogEventEnumEnumString(0x754d, 15, DestinyNames[Destiny],
                                         15, getStageName(Destiny, Stage));
        }
    }

    /* ---- the left half's action ---- */
    if (sel == 1) {
        if (GameMode == FESP_MODE_SURVIVAL) {
            survivalWinStreak = SurvivalStage;
            Character1        = SurvivalCharacter1;
            FadeMusicOut      = 1;
            FE_FadeAdd        = -FESP_FADE_STEP;
        } else {
            Load_SaveData();
            TowerState = -1;
            PushFETaskDeferred(FESP_TASK_TOWER);
            EASDK_LogEventEnumEnumString(0x754c, 15, DestinyNames[Destiny],
                                         15, getStageName(Destiny, Stage));
        }
    }

    if (back != 0)
        PopFETaskDeferred();

    /* ---- nothing below here until the screen is fully black ---- */
    if (FE_FadeAdd > 0.0f)
        return;
    if (FE_Fade != 0.0f)
        return;

    if (Single_Player_NextTask == 0) {
        if (GameMode == FESP_MODE_SURVIVAL)
            CurrentTask = GameMode;     /* 4, taken from the compare */
        return;
    }

    if (GameMode == FESP_MODE_SURVIVAL) {
        SurvivalHealth    = 100;
        SurvivalStage     = 0;
        survivalWinStreak = 0;
    } else {
        GameStarted = 0;
        Destiny     = -1;
        Stage       = 0;
        Write_SaveData();               /* the quit is committed to the save */
        PopulateTower();
        newGameFlag = 1;
        winStreak   = 0;
    }

    FE_TaskStackPointer = 0;
    FE_CurrentTask      = 0;
    PushFETask(FESP_TASK_RESTART);
    FE_FadeAdd = FESP_FADE_STEP;
    Single_Player_NextTask = 0;
}


/* ------------------------------------------------------ FE_Task_LeaderboardsSK
 *
 * armv7 0x00013138, 1,540 bytes.  **Complete.**
 *
 * The Shao Kahn leaderboard. One page of eight entries, drawn by a callback the
 * Mayhem backend calls back into, with Prev / Back / Next along the bottom.
 * `FE_Task_Leaderboards` below is the same screen for a different stat and is
 * written out separately because the two are not quite identical.
 *
 * ### The rows are not drawn here
 *
 *      EASOC_MayhemGetLeaderBoard(page, 8, period,
 *                                 FE_DrawLeaderBoardEntriesCallback)
 *
 * -- the address of the callback is the fourth argument, and the backend calls
 * it once per row. This function draws the frame, the title, the three buttons
 * and the two arrow labels; everything between them comes from a function it
 * never calls itself. The return is the **entry count**, or -1 while the
 * request is still in flight.
 *
 * ### Waiting is drawn as a 50% duty cycle on a free-running counter
 *
 *      leaderboardPageCnt++;
 *      if (leaderboardPageCnt % 128 <= 0x3f) draw GameText(0x13)
 *
 * so the "loading" line blinks on for 64 frames and off for 64, forever, off
 * one counter that is never reset. The text id is computed as `entries + 0x14`
 * with `entries` known to be -1 -- the compiler folded the constant through the
 * failure value rather than materialising 0x13.
 *
 * ### Next is enabled by three different tests
 *
 *      entries == -1     disabled -- the request has not landed
 *      entries <= 7      disabled -- this is the last page
 *      period != 5       ENABLED unconditionally
 *      period == 5       enabled only if entries > (page + 1) * 8
 *
 * Period 5 is the only one that gets a real bound check; every other period
 * enables Next as soon as a full page came back, which is what lets the page
 * number run past the end of a short board. Prev is the simple one:
 * `page > 0`.
 *
 * The enable value is 1 or 2 and doubles as the label's shade -- 1.0 when
 * enabled, 0.5 when not. `FE_Task_Achievements` derives the same shade as
 * `1.0f / enabled`; this screen carries it in a second register instead.
 *
 * ### The middle button is drawn twice a frame
 *
 * `BUTTON_MINI_2` goes out once before the readiness test and once inside
 * whichever arm follows, at the same coordinates, in every path. The second
 * draw can only ever set the selection, never clear it.
 *
 * ### Paging does not re-request on period 5
 *
 * Both arrows bump `currentLeaderBoardPage` and then call
 * `EASOC_MayhemReloadLeaderBoard` **only when `currentPeriod != 5`**, so on
 * period 5 the page number moves and nothing is fetched -- the next frame's
 * `GetLeaderBoard` is what picks the new page up. Both also print `"NEXT"` or
 * `"PREV"` unconditionally, two debug lines that shipped.
 */

#define LB_STAT_SK        "shaokahn_med"
#define LB_STAT_SURVIVAL  "survival_easy"
#define LB_PER_PAGE       8
#define LB_BOARD_ID       0x32
#define LB_PERIOD_BOUNDED 5             /* the only period with a real bound */
#define LB_BLINK_MASK     0x7f
#define LB_BLINK_ON       0x3f

extern int  Menu_Task_Leaderboards[];   /* 0x00100fa0 */
extern long currentPeriod;              /* 0x000ff8e4 */
extern long leaderboardPageCnt;         /* 0x000ff8ec */
extern long currentLeaderboard;         /* 0x00100fd4 */

void EASOC_MayhemGetUserStat(const char *stat);
void EASOC_MayhemInitLeaderBoard(long board, const char *filter, long period,
                                 long count, const char *stat);
void EASOC_MayhemReloadLeaderBoard(long board, long period, long page,
                                   long count, const char *stat);
long EASOC_MayhemGetLeaderBoard(long page, long count, long period, void *cb);

void FE_Task_LeaderboardsSK(void)
{
    float rowcol[4];                    /* sp+0x2c, the C.577 literal */
    long  sel;
    long  entries;
    long  prevEnabled, nextEnabled;
    float prevShade, nextShade;

    rowcol[0] = 1.0f;
    rowcol[1] = 1.0f;
    rowcol[2] = 1.0f;
    rowcol[3] = 1.0f;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);
    /* Port, not in the binary: on wide screens the frame spans the whole
     * width, as the achievements one does, so the scores (60 in from the
     * right edge) are inside it. */
    limeDrawSprite((TEXTURE *)*FEBits3,
                   FE_X(6.0f), FE_Y(66.0f), FE_W(468.0f) + PortFEExtraX, FE_H(218.0f),
                   0.0f, 0.0f, 0.9140625f, 0.42578125f, col);

    limeDrawFONT(&GameFont, GameText(0xcb),
                 FE_X(240.0f), FE_Y(4.0f), 1, FE_WidthScale, rowcol);

    sel = 0;
    if (!PortHideControls) {
    sel = DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1) ? 2 : 0;

    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(240.0f), FE_Y(294.0f), 1, FE_WidthScale, rowcol);
    }

    getMenuStartPos(Menu_Task_Leaderboards);    /* both results discarded */
    getMenuItemNum(Menu_Task_Leaderboards);
    EASOC_MayhemTest(0);

    if (!EASOC_MayhemIsReady()) {
        /* ---- the backend is not up: both arrows dead and dimmed ---- */
        DrawButtonNew(&BUTTON_MINI_1, 0x52, 0x12e, 0);
        if (DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1))
            sel = 2;
        DrawButtonNew(&BUTTON_MINI_3, 0x18e, 0x12e, 0);

        rowcol[0] = rowcol[1] = rowcol[2] = 0.5f;
        limeDrawFONT(&GameFont, GameText(8),
                     (float)limeScreenWidth - FE_WidthScale * 60.0f,
                     FE_Y(294.0f), 2, FE_WidthScale, rowcol);

        rowcol[0] = rowcol[1] = rowcol[2] = 0.5f;
        limeDrawFONT(&GameFont, GameText(0x12),
                     FE_WidthScale * 60.0f, FE_Y(294.0f),
                     0, FE_WidthScale, rowcol);

        if (sel == 2)
            PopFETaskDeferred();
        return;
    }

    if (leaderboardsInitSK == 0) {
        EASOC_MayhemGetUserStat(LB_STAT_SK);
        leaderboardsInitSK     = 1;
        currentLeaderBoardPage = 0;
        currentPeriod          = 0;
        EASOC_MayhemInitLeaderBoard(LB_BOARD_ID, "", 0,
                                    LB_PER_PAGE, LB_STAT_SK);
    }

    entries = EASOC_MayhemGetLeaderBoard(currentLeaderBoardPage, LB_PER_PAGE,
                                         currentPeriod,
                                         (void *)FE_DrawLeaderBoardEntriesCallback);

    if (entries == -1) {
        leaderboardPageCnt++;
        if ((leaderboardPageCnt % (LB_BLINK_MASK + 1)) <= LB_BLINK_ON)
            limeDrawFONT(&GameFont, GameText(entries + 0x14),
                         (float)(limeScreenWidth / 2),
                         (float)(limeScreenHeight / 2 - 6),
                         1, FE_WidthScale, fontcol);
        nextEnabled = 2;
        nextShade   = 0.5f;
    } else if (entries <= 7) {
        nextEnabled = 2;
        nextShade   = 0.5f;
    } else if (currentPeriod != LB_PERIOD_BOUNDED) {
        nextEnabled = 1;
        nextShade   = 1.0f;
    } else if (entries <= (currentLeaderBoardPage + 1) * LB_PER_PAGE) {
        nextEnabled = 2;
        nextShade   = 0.5f;
    } else {
        nextEnabled = 1;
        nextShade   = 1.0f;
    }

    prevEnabled = (currentLeaderBoardPage > 0) ? 1 : 2;
    prevShade   = (currentLeaderBoardPage > 0) ? 1.0f : 0.5f;

    /* Port, not in the binary: as the achievements, with the on-screen
     * controls off: no buttons, the pages with L1 / R1 (no further than the
     * ends), out with circle, the hints in the bottom right corner. */
    if (PortHideControls) {
        char line[600];
        int d = PortMovesTurn();

        sel = d < 0 ? 1 : d > 0 ? 3 : PortPagesExit() ? 2 : 0;
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
    } else {
    if (DrawButtonNew(&BUTTON_MINI_1, 0x52, 0x12e, (int)prevEnabled))
        sel = 1;
    if (DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1))
        sel = 2;
    if (DrawButtonNew(&BUTTON_MINI_3, 0x18e, 0x12e, (int)nextEnabled))
        sel = 3;

    rowcol[0] = rowcol[1] = rowcol[2] = nextShade;
    limeDrawFONT(&GameFont, GameText(8),
                 (float)limeScreenWidth - FE_WidthScale * 60.0f,
                 FE_Y(294.0f), 2, FE_WidthScale, rowcol);

    rowcol[0] = rowcol[1] = rowcol[2] = prevShade;
    limeDrawFONT(&GameFont, GameText(0x12),
                 FE_WidthScale * 60.0f, FE_Y(294.0f),
                 0, FE_WidthScale, rowcol);
    }

    if (nextEnabled == 1 && sel == 3) {
        currentLeaderboard = 0;
        currentLeaderBoardPage++;
        if (currentPeriod != LB_PERIOD_BOUNDED)
            EASOC_MayhemReloadLeaderBoard(LB_BOARD_ID, currentPeriod,
                                          currentLeaderBoardPage,
                                          LB_PER_PAGE, LB_STAT_SK);
        puts("NEXT");
        return;
    }
    if (prevEnabled == 1 && sel == 1) {
        currentLeaderboard = 0;
        currentLeaderBoardPage--;
        if (currentPeriod != LB_PERIOD_BOUNDED)
            EASOC_MayhemReloadLeaderBoard(LB_BOARD_ID, currentPeriod,
                                          currentLeaderBoardPage,
                                          LB_PER_PAGE, LB_STAT_SK);
        puts("PREV");
        return;
    }
    if (sel == 2)
        PopFETaskDeferred();
}


/* -------------------------------------------------------- FE_Task_Leaderboards
 *
 * armv7 0x0001373c, 1,520 bytes.  **Complete.**
 *
 * The survival leaderboard. The same screen as `FE_Task_LeaderboardsSK` above,
 * compiled twice; the differences are four, and none of them are structural:
 *
 *      the stat is "survival_easy" rather than "shaokahn_med"
 *      the init flag is `leaderboardsInit`, not `leaderboardsInitSK`
 *      the first init prints "MAYHEM LEADERBOARDS INIT!"; the SK one is silent
 *      three x coordinates are computed with FE_X / FE_W where the SK copy
 *      multiplies by FE_WidthScale by hand
 *
 * The last one is worth being precise about because the values agree:
 * `FE_X(60)` **is** `60 * FE_WidthScale`, so the two screens land in the same
 * place; only the instructions differ. Written as each was compiled.
 *
 * Everything else -- the blink, the four-way Next test, period 5 not
 * re-requesting, the middle button drawn twice -- is the same and is documented
 * on the SK copy above.
 */
void FE_Task_Leaderboards(void)
{
    float rowcol[4];                    /* sp+0x34, the C.555 literal */
    long  sel;
    long  entries;
    long  prevEnabled, nextEnabled;
    float prevShade, nextShade;

    rowcol[0] = 1.0f;
    rowcol[1] = 1.0f;
    rowcol[2] = 1.0f;
    rowcol[3] = 1.0f;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);
    /* Port, not in the binary: on wide screens the frame spans the whole
     * width, as the achievements one does, so the scores (60 in from the
     * right edge) are inside it. */
    limeDrawSprite((TEXTURE *)*FEBits3,
                   FE_X(6.0f), FE_Y(66.0f), FE_W(468.0f) + PortFEExtraX, FE_H(218.0f),
                   0.0f, 0.0f, 0.9140625f, 0.42578125f, col);

    limeDrawFONT(&GameFont, GameText(0xcb),
                 FE_X(240.0f), FE_Y(4.0f), 1, FE_WidthScale, rowcol);

    sel = 0;
    if (!PortHideControls) {
    sel = DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1) ? 2 : 0;

    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(240.0f), FE_Y(294.0f), 1, FE_WidthScale, rowcol);
    }

    getMenuStartPos(Menu_Task_Leaderboards);
    getMenuItemNum(Menu_Task_Leaderboards);
    EASOC_MayhemTest(0);

    if (!EASOC_MayhemIsReady()) {
        DrawButtonNew(&BUTTON_MINI_1, 0x52, 0x12e, 0);
        if (DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1))
            sel = 2;
        DrawButtonNew(&BUTTON_MINI_3, 0x18e, 0x12e, 0);

        rowcol[0] = rowcol[1] = rowcol[2] = 0.5f;
        limeDrawFONT(&GameFont, GameText(8),
                     (float)limeScreenWidth - FE_W(60.0f),
                     FE_Y(294.0f), 2, FE_WidthScale, rowcol);

        rowcol[0] = rowcol[1] = rowcol[2] = 0.5f;
        limeDrawFONT(&GameFont, GameText(0x12),
                     FE_X(60.0f), FE_Y(294.0f), 0, FE_WidthScale, rowcol);

        if (sel == 2)
            PopFETaskDeferred();
        return;
    }

    if (leaderboardsInit == 0) {
        puts("MAYHEM LEADERBOARDS INIT!");
        EASOC_MayhemGetUserStat(LB_STAT_SURVIVAL);
        leaderboardsInit       = 1;
        currentLeaderBoardPage = 0;
        currentPeriod          = 0;
        EASOC_MayhemInitLeaderBoard(LB_BOARD_ID, "", 0,
                                    LB_PER_PAGE, LB_STAT_SURVIVAL);
    }

    entries = EASOC_MayhemGetLeaderBoard(currentLeaderBoardPage, LB_PER_PAGE,
                                         currentPeriod,
                                         (void *)FE_DrawLeaderBoardEntriesCallback);

    if (entries == -1) {
        leaderboardPageCnt++;
        if ((leaderboardPageCnt % (LB_BLINK_MASK + 1)) <= LB_BLINK_ON)
            limeDrawFONT(&GameFont, GameText(entries + 0x14),
                         (float)(limeScreenWidth / 2),
                         (float)(limeScreenHeight / 2 - 6),
                         1, FE_WidthScale, fontcol);
        nextEnabled = 2;
        nextShade   = 0.5f;
    } else if (entries <= 7) {
        nextEnabled = 2;
        nextShade   = 0.5f;
    } else if (currentPeriod != LB_PERIOD_BOUNDED) {
        nextEnabled = 1;
        nextShade   = 1.0f;
    } else if (entries <= (currentLeaderBoardPage + 1) * LB_PER_PAGE) {
        nextEnabled = 2;
        nextShade   = 0.5f;
    } else {
        nextEnabled = 1;
        nextShade   = 1.0f;
    }

    prevEnabled = (currentLeaderBoardPage > 0) ? 1 : 2;
    prevShade   = (currentLeaderBoardPage > 0) ? 1.0f : 0.5f;

    /* Port, not in the binary: as the achievements, with the on-screen
     * controls off: no buttons, the pages with L1 / R1 (no further than the
     * ends), out with circle, the hints in the bottom right corner. */
    if (PortHideControls) {
        char line[600];
        int d = PortMovesTurn();

        sel = d < 0 ? 1 : d > 0 ? 3 : PortPagesExit() ? 2 : 0;
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
    } else {
    if (DrawButtonNew(&BUTTON_MINI_1, 0x52, 0x12e, (int)prevEnabled))
        sel = 1;
    if (DrawButtonNew(&BUTTON_MINI_2, 0xf0, 0x12e, 1))
        sel = 2;
    if (DrawButtonNew(&BUTTON_MINI_3, 0x18e, 0x12e, (int)nextEnabled))
        sel = 3;

    rowcol[0] = rowcol[1] = rowcol[2] = nextShade;
    limeDrawFONT(&GameFont, GameText(8),
                 (float)limeScreenWidth - FE_WidthScale * 60.0f,
                 FE_Y(294.0f), 2, FE_WidthScale, rowcol);

    rowcol[0] = rowcol[1] = rowcol[2] = prevShade;
    limeDrawFONT(&GameFont, GameText(0x12),
                 FE_X(60.0f), FE_Y(294.0f), 0, FE_WidthScale, rowcol);
    }

    if (nextEnabled == 1 && sel == 3) {
        currentLeaderBoardPage++;
        if (currentPeriod != LB_PERIOD_BOUNDED)
            EASOC_MayhemReloadLeaderBoard(LB_BOARD_ID, currentPeriod,
                                          currentLeaderBoardPage,
                                          LB_PER_PAGE, LB_STAT_SURVIVAL);
        puts("NEXT");
        return;
    }
    if (prevEnabled == 1 && sel == 1) {
        currentLeaderBoardPage--;
        if (currentPeriod != LB_PERIOD_BOUNDED)
            EASOC_MayhemReloadLeaderBoard(LB_BOARD_ID, currentPeriod,
                                          currentLeaderBoardPage,
                                          LB_PER_PAGE, LB_STAT_SURVIVAL);
        puts("PREV");
        return;
    }
    if (sel == 2)
        PopFETaskDeferred();
}


/* ------------------------------------------------------------ FE_Task_EnterName
 *
 * armv7 0x00006488, 1,396 bytes.  **Complete.**
 *
 * The on-screen keyboard for the player's name: a grid of one-character
 * buttons, a name box above it, and DEL and OK below.
 *
 * ### The keyboard's size comes from the character table, not from a count
 *
 *      if (ourCharacters[0] == 0) draw no keys at all
 *      ...
 *      ch = ourCharacters[i + 1];
 *      i++;
 *      } while (ch != 0);
 *
 * `ourCharacters` is a NUL-terminated string of the legal characters and the
 * loop walks it to the terminator, so the keyboard is exactly as wide as that
 * string. Each key's hit box comes out of `nameEntryButtons[i]`, a parallel
 * array of `BUTTONNEW` at the usual twenty-byte stride, and its position is
 * derived instead:
 *
 *      x = (i % 8) * 57 + 40          eight across
 *      y = (i / 8) * 48 + 130         forty-eight down
 *
 * The label goes at the same x scaled by `FE_WidthScale` and at
 * `FE_Y(row * 48 + 122)` -- eight above the button's own y, and through a
 * different transform, so the two only line up because `FE_X` and the manual
 * multiply are the same operation.
 *
 * ### The name is NUL-terminated before it is drawn, every frame
 *
 * `ourName[nameIndex] = 0` is the **first** thing the function does, before any
 * drawing. So the buffer is re-terminated on every frame whether or not
 * anything changed, and a `strcpy` into a stack copy is what actually gets
 * drawn.
 *
 * ### Fifteen characters, and the cap is enforced twice
 *
 *      the key's enabled flag is `nameIndex != 15`
 *      the append is guarded by `nameIndex <= 14`
 *
 * -- and the *whole row* dims to 0.5 when `nameIndex == 15`, re-tested inside
 * the loop for every key rather than once outside it.
 *
 * ### The pressed key dims for a countdown that only OK ever sets
 *
 *      lastChar       which key was last pressed (i, or 100 for DEL, 200 for OK)
 *      lastCharDelay  frames left on the dim
 *
 * Every key sets `lastChar` and none of them set `lastCharDelay`; **only OK
 * does**, to 20. So a letter or DEL leaves `lastChar` pointing at itself with a
 * delay of zero, the dim never engages, and `lastChar` is never cleared back to
 * -1 until an OK press runs the countdown out. Transcribed as written.
 *
 * ### DEL and OK are both disabled by an empty name
 *
 * Both take `nameIndex != 0` as their enabled flag and both dim their label to
 * 0.5 when the name is empty. OK additionally requires a non-empty name before
 * it does anything: it bumps `userNameEntryViewed` and pops the task only
 * inside `if (nameIndex > 0)`, so pressing a disabled OK still sets `lastChar`
 * and starts the countdown while going nowhere.
 *
 * `printf("char pressed: %d\n", i)` on every keypress -- another debug line
 * that shipped.
 */

#define EN_KEYS_ACROSS    8
#define EN_KEY_STEP_X     57
#define EN_KEY_ORIGIN_X   40
#define EN_KEY_STEP_Y     48
#define EN_KEY_ORIGIN_Y   130
#define EN_LABEL_ORIGIN_Y 122           /* eight above the button */
#define EN_NAME_MAX       15
#define EN_LASTCHAR_DEL   100
#define EN_LASTCHAR_OK    200
#define EN_OK_DELAY       20

extern BUTTONNEW nameEntryButtons[];    /* 0x0010058c, twenty bytes an entry */
extern BUTTONNEW BUTTON_DEL;            /* 0x00100794 */
extern char ourCharacters[];            /* 0x000ff9c8, NUL-terminated */
extern long nameIndex;                  /* 0x000ff9e4 */
extern long lastChar;                   /* 0x000ff9e8 */
extern long lastCharDelay;              /* 0x000ff9ec */

char *strcpy(char *dst, const char *src);

void FE_Task_EnterName(void)
{
    float rowcol[4];                    /* sp+0x74, the C.980 literal */
    char  name[64];                     /* sp+0x34, the strcpy target */
    char  key[2];                       /* sp+0x86, one character and a NUL */
    long  i;
    char  ch;

    rowcol[0] = 1.0f;
    rowcol[1] = 1.0f;
    rowcol[2] = 1.0f;
    rowcol[3] = 1.0f;

    ourName[nameIndex] = 0;             /* re-terminated every frame */

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeDrawFONT(&GameFont, GameText(0xf4),
                 (float)(long)(FE_WidthScale * 240.0f + FE_XC),
                 (float)(long)(FE_HeightScale * 16.0f),
                 1, FE_WidthScale, col);

    limeDrawSprite((TEXTURE *)*FEBits1,
                   FE_WidthScale * 76.0f, FE_HeightScale * 56.0f,
                   FE_WidthScale * 328.0f, FE_HeightScale * 48.0f,
                   0.0f, 0.203125f, 0.640625f, 0.09375f, col);

    strcpy(name, ourName);
    limeDrawFONT(&GameFont, name,
                 FE_WidthScale * 240.0f + FE_XC, FE_HeightScale * 72.0f,
                 1, FE_WidthScale, col);

    /* ---- the keyboard, as wide as ourCharacters is long ---- */
    i  = 0;
    ch = ourCharacters[0];
    while (ch != 0) {
        long colIdx, rowIdx, keyX;

        rowcol[0] = 1.0f;
        rowcol[1] = 1.0f;
        rowcol[2] = 1.0f;
        rowcol[3] = 1.0f;

        key[0] = ch;
        key[1] = 0;

        colIdx = i % EN_KEYS_ACROSS;
        rowIdx = i / EN_KEYS_ACROSS;
        keyX   = colIdx * EN_KEY_STEP_X + EN_KEY_ORIGIN_X;

        if (DrawButtonNew(&nameEntryButtons[i], (int)keyX,
                          (int)(rowIdx * EN_KEY_STEP_Y + EN_KEY_ORIGIN_Y),
                          nameIndex != EN_NAME_MAX)) {
            printf("char pressed: %d\n", (int)i);
            lastChar = i;
            if (nameIndex <= EN_NAME_MAX - 1) {
                ourName[nameIndex] = ourCharacters[i];
                nameIndex++;
                ourName[nameIndex] = 0;
            }
        }

        if (nameIndex == EN_NAME_MAX) {
            rowcol[0] = 0.5f;
            rowcol[1] = 0.5f;
            rowcol[2] = 0.5f;
            rowcol[3] = 0.5f;
        }

        if (i == lastChar && lastCharDelay > 0) {
            lastCharDelay--;
            rowcol[0] = 0.5f;
            rowcol[1] = 0.5f;
            rowcol[2] = 0.5f;
            rowcol[3] = 0.5f;
            if (lastCharDelay == 0)
                lastChar = -1;
        }

        limeDrawFONT(&GameFont, key,
                     (float)keyX * FE_WidthScale,
                     FE_Y((float)(rowIdx * EN_KEY_STEP_Y + EN_LABEL_ORIGIN_Y)),
                     1, FE_WidthScale, rowcol);

        ch = ourCharacters[i + 1];
        i++;
    }

    /* ---- DEL ---- */
    rowcol[0] = rowcol[1] = rowcol[2] = rowcol[3] = 1.0f;
    if (nameIndex == 0)
        rowcol[0] = rowcol[1] = rowcol[2] = rowcol[3] = 0.5f;
    if (lastChar == EN_LASTCHAR_DEL && lastCharDelay > 0) {
        lastCharDelay--;
        rowcol[0] = rowcol[1] = rowcol[2] = rowcol[3] = 0.5f;
        if (lastCharDelay == 0)
            lastChar = -1;
    }

    limeDrawFONT(&GameFont, GameText(0xb3),
                 FE_WidthScale * 154.0f, FE_Y(266.0f),
                 1, FE_WidthScale, rowcol);

    if (DrawButtonNew(&BUTTON_DEL, 0x9a, 0x112, nameIndex != 0)) {
        lastChar = EN_LASTCHAR_DEL;     /* and no delay -- see the header */
        if (nameIndex > 0)
            nameIndex--;
        ourName[nameIndex] = 0;
    }

    /* ---- OK ---- */
    rowcol[0] = rowcol[1] = rowcol[2] = rowcol[3] = 1.0f;
    if (nameIndex == 0)
        rowcol[0] = rowcol[1] = rowcol[2] = rowcol[3] = 0.5f;
    if (lastChar == EN_LASTCHAR_OK && lastCharDelay > 0) {
        lastCharDelay--;
        rowcol[0] = rowcol[1] = rowcol[2] = rowcol[3] = 0.5f;
        if (lastCharDelay == 0)
            lastChar = -1;
    }

    limeDrawFONT(&GameFont, GameText(0xc),
                 FE_WidthScale * 439.0f, FE_Y(266.0f),
                 1, FE_WidthScale, rowcol);

    if (DrawButtonNew(&BUTTON_OK, 0x1b7, 0x112, nameIndex != 0)) {
        lastChar      = EN_LASTCHAR_OK;
        lastCharDelay = EN_OK_DELAY;    /* the only place this is ever set */
        if (nameIndex > 0) {
            userNameEntryViewed++;
            PopFETaskDeferred();
        }
    }
}


/* --------------------------------------- FE_Task_Multiplayer_Character_Select
 *
 * armv7 0x000172f0, 1,340 bytes.  **Complete.**
 *
 * The network character select. `drawCharacterSelection` draws the grid and
 * this function wraps it in the multiplayer handshake: the Back button, the
 * Play button, and the packets that keep the two devices agreeing on who
 * picked what.
 *
 * ### The selection is `CharacterConfirmed`, and it is never 10000
 *
 *      sel = drawCharacterSelection(pressedPlay ? 1 : -1);
 *      ...
 *      if (PLAY was pressed) sel = 0x2710;
 *      ...
 *      if (sel == 0x2710) { ... }
 *
 * `drawCharacterSelection` returns `CharacterConfirmed` -- it loads that global
 * into r0 immediately before its epilogue -- so the sentinel 10000 can only
 * come from the Play button. The comparison is the Play button's own flag
 * routed through the same variable rather than a second one.
 *
 * ### The argument to the grid is 1 or -1, and the test is made twice
 *
 * While `pressedPlay` is clear the screen also draws `GameText(0x4a)`, and then
 * **re-reads `pressedPlay`** to choose the grid's argument. Nothing between the
 * two reads can change it, so the second test is redundant; it is what the
 * compiler emitted and it is written here as one condition.
 *
 * ### The glow is a free-running angle
 *
 *      glowProgress += 0.15f;
 *      if (glowProgress >= 6.28319f) glowProgress -= 6.28319f;
 *
 * Two pi, wrapped by subtraction rather than `fmodf`, so it stays exact for as
 * long as the screen is up. 0.15 radians a frame is a full turn in about 42.
 *
 * ### Three packets on three different periods
 *
 *      sendInd % 40 == 38   doFPSExchange(), and puts("doing fps exchange")
 *      sendInd % 30 ==  7   sendCharacterPacket(playerCharacter), if one is
 *                           chosen, plus puts("sending character packet")
 *      every frame          resetCountersBeforeMP()
 *
 * `sendInd` is bumped once a frame and never reset, so the two periods drift
 * against each other on a 120-frame cycle. The character packet also nudges
 * `syncCharacters` -- but only while it is between 1 and 4 -- so the counter
 * climbs to 5 and stops.
 *
 * ### Both players have to press Play, and the order decides who pushes
 *
 *      this player presses first    pressedPlay = 1, sendPlayPacket()
 *      the other pressed first      PushFETaskDeferred(0x2b) and
 *                                   sendFEMenuPacket(0x2b)
 *
 * -- the same pair is reached from two places, so whichever device is second
 * is the one that drives both into the versus screen.
 *
 * ### Back tears the session down and builds a new one, then keeps drawing
 *
 * The Back button pops the task, clears the five selection globals, calls
 * `endMP()` **and then `startMP()`**, sets `GameMode = 0` and
 * `enableHeartbeat(2)` -- and then branches back into the middle of the normal
 * path and finishes drawing the frame. So the frame you press Back on is drawn
 * against a session that has already been restarted.
 *
 * ### Who is player one depends on the connection, not on the picks
 *
 *      isParentBasedOnSpeed()   Character1 = playerCharacter
 *                               Character2 = opponentCharacter
 *      otherwise                the two the other way round
 *
 * so the same two picks produce a different Character1 on each device, which is
 * how both ends agree on which side is which.
 */

#define MPCS_GLOW_STEP      0.15f
#define MPCS_TWO_PI         6.2831902f
#define MPCS_PLAY_SENTINEL  0x2710      /* 10000, and CharacterConfirmed never is */
#define MPCS_PRESS_FRAMES   0x78        /* 120 */
#define MPCS_FPS_PERIOD     40
#define MPCS_FPS_PHASE      38
#define MPCS_CHAR_PERIOD    30
#define MPCS_CHAR_PHASE     7
#define MPCS_BLINK_ON       0x3f
#define MPCS_TASK_VERSUS    0x2b

extern float glowProgress;              /* 0x00100eb4 */
extern long  charSelectButtonPressed;   /* 0x00100eb8 */
extern long  characterReported;         /* 0x000ff7fc */

void  resetCountersBeforeMP(void);
void  sendPlayPacket(void);
void  sendCharacterPacket(long who);
void  doFPSExchange(void);

void FE_Task_Multiplayer_Character_Select(void)
{
    float dimcol[4];                    /* sp+0x20, the C.303 literal */
    long  sel;
    long  back;

    mpLobbyCurrentPage = 0;

    dimcol[0] = 0.5f;
    dimcol[1] = 0.5f;
    dimcol[2] = 0.5f;
    dimcol[3] = 0.5f;

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    glowProgress += MPCS_GLOW_STEP;
    if (glowProgress >= MPCS_TWO_PI)
        glowProgress -= MPCS_TWO_PI;

    limeDrawSprite((TEXTURE *)(&SelectBGTexture)[BGRandomised], 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 0.9375f, 0.625f, col);

    *requestedLevel = getRandomLevel();

    if (pressedPlay == 0)
        limeDrawFONT(&GameFont, GameText(0x4a),
                     FE_WidthScale * 240.0f + FE_XC, FE_HeightScale * 8.0f,
                     1, FE_WidthScale, fontcol);

    /* the argument is re-derived from the same flag the line above tested */
    sel = drawCharacterSelection(pressedPlay ? 1 : -1);

    /* Port, not in the binary: TAG TEAM / SIMUL online (PortOnlineMode).
     * The first cell picked is the point fighter, the binary's own; the
     * next is the partner -- the point fighter put back -- and any cell
     * after that changes the partner, until PLAY. */
    {
        static long point = -1;
        if (PortOnlineMode() == ONLINE_MODE_1V1 || playerCharacter == -1) {
            point = -1;
            if (PortNetPartner[0] != -1) {
                PortNetPartner[0] = -1;
                sendPartnerPacket(-1);
            }
        } else if (point == -1)
            point = playerCharacter;
        else if (playerCharacter != point && !pressedPlay) {
            PortNetPartner[0] = playerCharacter;
            CharacterSelected = CharacterConfirmed = playerCharacter = (int)point;
            sendCharacterPacket(point);
            sendPartnerPacket(PortNetPartner[0]);
            printf("online: TAG TEAM partner %ld\n", PortNetPartner[0]);
        }
        if (opponentCharacter == -1)
            PortNetPartner[1] = -1;     /* sent again with the character */
        PortOnlineTeams(0);
        if (PortTag && !pressedPlay) {
            const int es = Language[0] == 'E' && Language[1] == 'S';
            const char *step = playerCharacter == -1 ? (es ? "ELIGE TU LUCHADOR" : "PICK YOUR FIGHTER")
                             : PortNetPartner[0] == -1 ? (es ? "AHORA TU COMPA\xd1" "ERO" : "NOW YOUR PARTNER")
                             : PortNetPartner[1] == -1 ? (es ? "ESPERANDO AL RIVAL" : "WAITING FOR THE OPPONENT")
                             : (es ? "OTRA CASILLA CAMBIA EL COMPA\xd1" "ERO" : "ANOTHER CELL CHANGES THE PARTNER");
            limeDrawFONT(&GameFont, PortSimul ? "SIMUL" : "TAG TEAM", FE_X(240.0f), FE_Y(24.0f), 1,
                         FE_WidthScale * 0.55f, fontcol);
            limeDrawFONT(&GameFont, step, FE_X(240.0f), FE_Y(38.0f), 1, FE_WidthScale * 0.5f, fontcol);
        }
    }

    PortFERightEdge = 1;
    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    PortFERightEdge = 0;

    if (back) {
        /* ---- tear the session down, start a new one, keep drawing ---- */
        PopFETaskDeferred();
        Character_SelectWait = 0;
        CharacterConfirmed   = -1;
        CharacterSelected    = -1;
        opponentCharacter    = -1;
        playerCharacter      = -1;
        endMP();
        startMP();
        GameMode = 0;
        enableHeartbeat(2);
    }

    if (playerCharacter != -1 && opponentCharacter != -1
        && (!PortTag || (PortNetPartner[0] != -1 && PortNetPartner[1] != -1))) {   /* port: TAG TEAM */
        /* ---- both picked: the Play button ---- */
        /* Port: START (or the pause key) presses it too, as in VS and
         * Arcade (Mary: the pad's START did nothing online) */
        if (DrawButtonNew(&BUTTON_PLAY, 0xf0, 0x130,
                          (int)(pressedPlay <= 1 ? 1 - pressedPlay : 0))
            | (pressedPlay == 0 && PortStartPress())) {
            sel = MPCS_PLAY_SENTINEL;
            charSelectButtonPressed = MPCS_PRESS_FRAMES;
        }

        limeDrawFONT(&GameFont, GameText(0xc),
                     FE_X(240.0f), FE_Y(296.0f), 1, FE_WidthScale,
                     pressedPlay ? dimcol : fontcol);
        if (!pressedPlay)
            start_glyph();              /* port: START's picture, as in VS */

        if (pressedPlay != 0 && (sendInd % 128) <= MPCS_BLINK_ON)
            /* the iPad build draws this one at y 26 (0x1748e there) */
            limeDrawFONT(&GameFont, GameText(0xe),
                         FE_WidthScale * 240.0f + FE_XC,
                         FE_HeightScale * (PortIPad ? 26.0f : 8.0f),
                         1, FE_WidthScale, fontcol);
    }

    if (charSelectButtonPressed > 0)
        charSelectButtonPressed--;

    /* Port, a test aid: with UMK3_LOBBY_TEST, after 3 s on this screen a
     * fighter is picked -- another each time the screen opens, from
     * UMK3_RB_MASH's seed -- and PLAY pressed (FE_Task_Character_Select's
     * aid is not on the online screen: tests stood here for good) */
    if (getenv("UMK3_LOBBY_TEST") || getenv("UMK3_PARTY_TEST") || getenv("UMK3_KOTH_TEST")) {
        extern unsigned PortTick;       /* the frames, below */
        static unsigned last, since;
        static int round_n;
        if (PortTick - last > 3) {      /* the screen opened again */
            since = PortTick;
            round_n++;
        }
        last = PortTick;
        if (PortTick - since > 180 && playerCharacter == -1) {
            const char *m = getenv("UMK3_RB_MASH");
            long c = ((m ? atol(m) : 0) * 7 + round_n * 5) % 15;
            CharacterSelected = CharacterConfirmed = playerCharacter = c;
            sendCharacterPacket(c);
            printf("lobby test: fighter %ld picked online (screen %d)\n", c, round_n);
        }
        if (PortTick - since > 240 && PortTag && playerCharacter != -1 && PortNetPartner[0] == -1) {
            long q = (playerCharacter + 4) % 15;
            PortNetPartner[0] = q;
            sendPartnerPacket(q);
            printf("lobby test: partner %ld picked online\n", q);
        }
        if (PortTick - since > 300 && playerCharacter != -1 && opponentCharacter != -1
            && (!PortTag || (PortNetPartner[0] != -1 && PortNetPartner[1] != -1))
            && pressedPlay == 0 && sel != MPCS_PLAY_SENTINEL) {
            static int said;
            sel = MPCS_PLAY_SENTINEL;
            if (said != round_n)
                printf("lobby test: PLAY pressed\n");
            said = round_n;
        }
    }

    if (sel == MPCS_PLAY_SENTINEL) {
        if (opponentPressedPlay != 0) {
            PushFETaskDeferred(MPCS_TASK_VERSUS);
            sendFEMenuPacket(MPCS_TASK_VERSUS);
        } else {
            pressedPlay = 1;
            sendPlayPacket();
        }
    } else if (pressedPlay != 0 && opponentPressedPlay != 0) {
        PushFETaskDeferred(MPCS_TASK_VERSUS);
        sendFEMenuPacket(MPCS_TASK_VERSUS);
    }

    /* ---- the handshake, on three periods off one free-running counter ---- */
    resetCountersBeforeMP();
    sendInd++;

    if (sendInd % MPCS_FPS_PERIOD == MPCS_FPS_PHASE) {
        doFPSExchange();
        puts("doing fps exchange");
    }
    if (sendInd % MPCS_CHAR_PERIOD == MPCS_CHAR_PHASE
        && playerCharacter != -1) {
        sendCharacterPacket(playerCharacter);
        sendPalettePacket(PortNetPalette[0]);   /* port: the colour pick */
        PortSendMySkin();                       /* port: the added skin */
        if (PortTag)
            sendPartnerPacket(PortNetPartner[0]);   /* port: TAG TEAM's partner */
        if ((unsigned long)(syncCharacters - 1) <= 3)
            syncCharacters++;
        puts("sending character packet");
    }

    characterReported = 0;

    /* the connection decides which side is player one, not the picks */
    if (isParentBasedOnSpeed()) {
        Character1 = playerCharacter;
        Character2 = opponentCharacter;
    } else {
        Character1 = opponentCharacter;
        Character2 = playerCharacter;
    }
}


/* --------------------------------------------------------------- FE_Task_About
 *
 * armv7 0x00018e78, 1,972 bytes.  **Complete.**
 *
 * The Help & About page. Structurally it is `FE_Task_Options` with six options
 * instead of three: the same main-menu background, the same `DrawVortex3D`, the
 * same five main-menu touch areas still live underneath, and the same panel
 * sliding in on `FESlideOffset`.
 *
 * ### The current page is entry three, and it is lit the same way
 *
 *      nothing held    (0, 0, 2, 0, 5)      Help lit as the current page
 *      Help held       (0, 0, 1, 0, 5)      and drops to 1 while pressed
 *      Options held    (2, 0, 0, 0, 5)
 *      Play held       (0, 2, 0, 0, 5)
 *      Extras held     (0, 0, 0, 2, 5)
 *      More held       (0, 0, 0, 0, 2)
 *      mid-slide       (0, 0, 0, 0, 5)
 *
 * `FE_Task_Options` lights entry **one** the same way, so the rule is: the
 * current page's entry is 2 when idle and 1 while pressed, and any other
 * entry is 2 while pressed and 0 otherwise.
 *
 * ### Three of the six options are URLs built from the language code
 *
 *      sprintf(key, "EULA_URL_%s", Language);
 *      limeLoadURLInternal(limeGetPropertyString(key));
 *
 * -- and the same shape for `PRIV_URL_%s` and `TOS_URL_%s`. The property table
 * is keyed by language, so the legal pages are per-locale and the URL never
 * appears in the binary; only the key format does. The buffer is a 32-byte
 * stack local and nothing bounds the language code.
 *
 * ### The other three push tasks and log an event each
 *
 *      GameText(0xd4)  ABOUT           PushFETaskDeferred(0x14)
 *      GameText(0xd9)  USAGE SHARING   PushFETaskDeferred(0x18)
 *      GameText(1)     HELP            PushFETaskDeferred(0x1a)
 *
 * all three logging `0xc35e` with "HELP & ABOUT" and the option's own name.
 *
 * ### Leaving by the menu underneath
 *
 *      Options   PopFETask(), FESlideNextTask = 5
 *      Play      PopFETask(), FESlideNextTask = 1
 *      Help      no pop, FESlideNextTask = -1   <- this page
 *      Extras    PopFETask(), FESlideNextTask = 6
 *      More      the store, and no slide at all
 *
 * Pressing the current page's own entry sets the slide target to -1 without
 * popping, exactly as `FE_Task_Options` does for Options.
 *
 * ### More Games shouts again
 *
 * `puts("#########################\nENTERING STORE (11)!\n#####...")` -- the
 * third copy of that line in the front end, and the second with a different
 * number in the middle. All three shipped.
 */

#define ABOUT_SLIDE_SPAN     240.0f
#define ABOUT_PANEL_X        272.0f
#define ABOUT_OPTION_X       384.0f
#define ABOUT_OPTION_SCALE   1.25f
#define ABOUT_OPTION_WIDTH   186.0f
#define ABOUT_ROW0           8.0f
#define ABOUT_ROW_PITCH      56.0f
#define ABOUT_TASK_ABOUT     0x14
#define ABOUT_TASK_USAGE     0x18
#define ABOUT_TASK_HELP      0x1a
#define ABOUT_SFX_CLICK      (0x68 / 4)
#define ABOUT_URLKEY_MAX     32

extern long Touch_About1, Touch_About2, Touch_About3;      /* 0x00100f58.. */
extern long Touch_About4, Touch_About5, Touch_About6;
extern long LastTouch_About1, LastTouch_About2, LastTouch_About3;
extern long LastTouch_About4, LastTouch_About5, LastTouch_About6;

const char *limeGetPropertyString(const char *key);

/* The three legal pages: a property key built from the language code, looked
 * up, and handed straight to the in-app browser. */
static void FE_About_OpenURL(const char *fmt)
{
    char key[ABOUT_URLKEY_MAX];         /* sp+0x1a */

    sprintf(key, fmt, Language);
    limeLoadURLInternal(limeGetPropertyString(key));
}

void FE_Task_About(void)
{
    long sel;

    PortOptionShift = PortFEExtraX * 0.25f;   /* port, see DrawOptionAsButton */

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);

    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    /* ---- the main menu underneath is still live ---- */
    PortNavTab = 1;                     /* port: see PortNavTab */
    PortNavTabN = 0;
    PortNavTabSelf = 2;
    Touch_MMOptions = TouchAreaWH(0, 0, 0xc4, 0x44);
    sel = (Touch_MMOptions & 1) ? 7 : -1;

    Touch_MMPlay = TouchAreaWH(0, 0x5a, 0xed, 0x34);
    if (Touch_MMPlay & 1)
        sel = 8;

    Touch_MMHelp = TouchAreaWH(0, 0xa0, 0xd2, 0x32);
    if (Touch_MMHelp & 1)
        sel = 9;

    Touch_MMExtra = TouchAreaWH(0, 0xd2, 0xc4, 0x3c);
    if (Touch_MMExtra & 1)
        sel = 0xa;

    Touch_MMMore = TouchAreaWH(0, 0x11c, 0xa8, 0x32);
    if (Touch_MMMore & 1)
        sel = 0xb;
    PortNavTab = 0;

    if (FESlideOffset != 0.0f)
        DrawMainMenu(0, 0, 0, 0, 5);
    else if ((Touch_MMOptions >> 1) != 0)
        DrawMainMenu(2, 0, 0, 0, 5);
    else if ((Touch_MMPlay >> 1) != 0)
        DrawMainMenu(0, 2, 0, 0, 5);
    else if ((Touch_MMHelp >> 1) != 0)
        DrawMainMenu(0, 0, 1, 0, 5);    /* the current page, pressed */
    else if ((Touch_MMExtra >> 1) != 0)
        DrawMainMenu(0, 0, 0, 2, 5);
    else if ((Touch_MMMore >> 1) != 0)
        DrawMainMenu(0, 0, 0, 0, 2);
    else
        DrawMainMenu(0, 0, 2, 0, 5);    /* the current page, idle */

    /* ---- the sliding panel ---- */
    limeDrawSprite((TEXTURE *)FENew1Texture,
                   FE_X(FESlideOffset * ABOUT_SLIDE_SPAN + ABOUT_PANEL_X),
                   FE_Y(-32.0f),
                   PortPanelW(FE_X(FESlideOffset * ABOUT_SLIDE_SPAN + ABOUT_PANEL_X)),
                   FE_H(384.0f),
                   0.5f, 0.0f, 0.5f, 0.75f, col);

    LastTouch_About1 = Touch_About1;
    Touch_About1 = DrawOptionAsButton(GameText(0xd4),
                                      FESlideOffset * ABOUT_SLIDE_SPAN
                                          + ABOUT_OPTION_X,
                                      ABOUT_ROW0, ABOUT_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_About1 + 1) * 4],
                                      FE_W(ABOUT_OPTION_WIDTH));
    if (LastTouch_About1 != 0 && Touch_About1 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 1;

    LastTouch_About2 = Touch_About2;
    Touch_About2 = DrawOptionAsButton(GameText(0x100),
                                      FESlideOffset * ABOUT_SLIDE_SPAN
                                          + ABOUT_OPTION_X,
                                      ABOUT_ROW0 + ABOUT_ROW_PITCH,
                                      ABOUT_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_About2 + 1) * 4],
                                      FE_W(ABOUT_OPTION_WIDTH));
    if (LastTouch_About2 != 0 && Touch_About2 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 2;

    LastTouch_About3 = Touch_About3;
    Touch_About3 = DrawOptionAsButton(GameText(0xd7),
                                      FESlideOffset * ABOUT_SLIDE_SPAN
                                          + ABOUT_OPTION_X,
                                      ABOUT_ROW0 + 2 * ABOUT_ROW_PITCH,
                                      ABOUT_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_About3 + 1) * 4],
                                      FE_W(ABOUT_OPTION_WIDTH));
    if (LastTouch_About3 != 0 && Touch_About3 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 3;

    LastTouch_About4 = Touch_About4;
    Touch_About4 = DrawOptionAsButton(GameText(0xd8),
                                      FESlideOffset * ABOUT_SLIDE_SPAN
                                          + ABOUT_OPTION_X,
                                      ABOUT_ROW0 + 3 * ABOUT_ROW_PITCH,
                                      ABOUT_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_About4 + 1) * 4],
                                      FE_W(ABOUT_OPTION_WIDTH));
    if (LastTouch_About4 != 0 && Touch_About4 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 4;

    LastTouch_About5 = Touch_About5;
    Touch_About5 = DrawOptionAsButton(GameText(0xd9),
                                      FESlideOffset * ABOUT_SLIDE_SPAN
                                          + ABOUT_OPTION_X,
                                      ABOUT_ROW0 + 4 * ABOUT_ROW_PITCH,
                                      ABOUT_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_About5 + 1) * 4],
                                      FE_W(ABOUT_OPTION_WIDTH));
    if (LastTouch_About5 != 0 && Touch_About5 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 5;

    LastTouch_About6 = Touch_About6;
    Touch_About6 = DrawOptionAsButton(GameText(1),
                                      FESlideOffset * ABOUT_SLIDE_SPAN
                                          + ABOUT_OPTION_X,
                                      ABOUT_ROW0 + 5 * ABOUT_ROW_PITCH
                                          - PortWideLift(),
                                      ABOUT_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_About6 + 1) * 4],
                                      FE_W(ABOUT_OPTION_WIDTH));
    if (LastTouch_About6 != 0 && Touch_About6 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 6;

    MaintainFESlide();

    if (FESlideOffset == 0.0f) {
        if (sel > 0 && Settings[3] != 0)
            limePlaySound(SFXHandle[ABOUT_SFX_CLICK],
                          MusicVol[Settings[3]] / 100.0f, 1.0f, 0);

        if (sel == 1) {
            PushFETaskDeferred(ABOUT_TASK_ABOUT);
            EASDK_LogEvent(0xc35e, 15, "HELP & ABOUT", 15, "ABOUT");
        } else if (sel == 2) {
            FE_About_OpenURL("EULA_URL_%s");
        } else if (sel == 3) {
            FE_About_OpenURL("PRIV_URL_%s");
        } else if (sel == 4) {
            FE_About_OpenURL("TOS_URL_%s");
        } else if (sel == 5) {
            PushFETaskDeferred(ABOUT_TASK_USAGE);
            EASDK_LogEvent(0xc35e, 15, "HELP & ABOUT", 15, "USAGE SHARING");
        } else if (sel == 6) {
            PushFETaskDeferred(ABOUT_TASK_HELP);
            EASDK_LogEvent(0xc35e, 15, "HELP & ABOUT", 15, "HELP");
        } else if (sel == 7) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 5;
        } else if (sel == 8) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 1;
        } else if (sel == 9) {
            /* Help on Help: slide, but do not pop */
            FESlideDir      = 1;
            FESlideNextTask = -1;
        } else if (sel == 0xa) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 6;
        } else if (sel == 0xb) {
            puts("#########################\n"
                 "ENTERING STORE (11)!\n"
                 "##########################");
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "MORE GAMES");
            EASDK_GetMoreGames(Language, 0);
        }
    }

    DrawTicker();
    achievementsDraw();

    PortOptionShift = 0.0f;
}


/* -------------------------------------------------------------- FE_Task_Extras
 *
 * armv7 0x0001962c, 2,144 bytes.  **Complete.**
 *
 * The Extras page -- the third of the four slide-over screens, and the only one
 * whose option list changes shape at runtime.
 *
 * ### Endings is drawn only if you have one, and the count is recomputed here
 *
 * Before the fifth option is drawn the function walks 23 entries:
 *
 *      for (i = 0; i < 23; i++) {
 *          if (EndingsText[i] != -1 && EndingsGained[i] != 0) n++;
 *          if (n > 22) TreasureGained[0] = 1;
 *      }
 *
 * and the ENDINGS option only exists when `n != 0`. **The `n > 22` test is
 * inside the loop**, so it is evaluated 23 times against a count that can only
 * reach 23 on the last one -- and when it does, `TreasureGained[0]` is set,
 * which is how "see every ending" unlocks the treasure. So this screen is where
 * that achievement is actually granted: a menu page recomputes it from the save
 * every frame it is on screen.
 *
 * With no endings the list is five options and TREASURE takes ENDINGS' place in
 * the walk order, but not its y -- TREASURE is always at 288 and ENDINGS at
 * 232, so the gap is left empty rather than closed up.
 *
 * ### Six options
 *
 *      y=8    GameText(0xcb)  LEADERBOARDS   PushFETaskDeferred(0x31)
 *      y=64   GameText(0xcc)  ACHIEVEMENTS   PushFETaskDeferred(0x0e)
 *      y=120  GameText(0xcd)  STATS          PushFETaskDeferred(0x0f)
 *      y=176  GameText(0xce)  BIOS           PushFETaskDeferred(0x10)
 *      y=232  GameText(0xcf)  ENDINGS        PushFETaskDeferred(0x11)
 *      y=288  GameText(0xd0)  TREASURE       PushFETaskDeferred(0x12)
 *
 * ENDINGS also sets `*endingsOffsetY = FE_HeightScale * 240` on the way in, so
 * the page it pushes starts scrolled one screen down.
 *
 * ### The current page is entry four
 *
 *      nothing held     (0, 0, 0, 2, 5)
 *      Extras held      (0, 0, 0, 1, 5)
 *
 * -- the same rule the other two slide-overs follow, one entry to the right.
 *
 * ### Mid-slide it forces the selection rather than skipping the dispatch
 *
 *      if (FESlideOffset != 0.0f) { sel = -1; goto the second half; }
 *
 * `FE_Task_Options` and `FE_Task_About` guard the whole dispatch with the same
 * test; this one sets the selection to -1 and then runs the second half of the
 * chain anyway, where nothing matches. Same effect, different code.
 *
 * ### The redundant guard on ENDINGS
 *
 * The dispatch has `if (n != 0)` around the `sel == 5` test, using the same
 * count. `sel` can only be 5 when the option was drawn, which already required
 * `n != 0`, so the guard can never change the outcome.
 */

#define EXTRAS_SLIDE_SPAN    240.0f
#define EXTRAS_PANEL_X       272.0f
#define EXTRAS_OPTION_X      384.0f
#define EXTRAS_OPTION_SCALE  0.95f      /* 1.25 in the binary: port, nine options (Mary) */
#define EXTRAS_OPTION_WIDTH  186.0f
#define EXTRAS_ROW0          8.0f
/* 56 in the binary: port, nine options -- a little closer on the wide
 * screens, where the pad's hints sit higher (PortWideLift) */
#define EXTRAS_ROW_PITCH     (PortWideLift() > 0.0f ? 31.0f : 33.0f)
#define EXTRAS_ENDINGS       23         /* EndingsText / EndingsGained entries */
#define EXTRAS_ALL_ENDINGS   22         /* the > test that grants the treasure */
#define EXTRAS_TASK_LEADERS  0x31
#define EXTRAS_TASK_ACHIEVE  0x0e
#define EXTRAS_TASK_STATS    0x0f
#define EXTRAS_TASK_BIOS     0x10
#define EXTRAS_TASK_ENDINGS  0x11
#define EXTRAS_TASK_TREASURE 0x12
#define EXTRAS_SFX_CLICK     (0x68 / 4)

extern long Touch_Extras1, Touch_Extras2, Touch_Extras3;   /* 0x00100f00.. */
extern long Touch_Extras4, Touch_Extras5, Touch_Extras6;
extern long LastTouch_Extras1, LastTouch_Extras2, LastTouch_Extras3;
extern long LastTouch_Extras4, LastTouch_Extras5, LastTouch_Extras6;
static long Touch_Extras7, LastTouch_Extras7;   /* port: FATALITY TRAINER */
static char *PortUC(const char *s);     /* below, with the ONLINE screen */
#define EXTRAS_TASK_TRAINER  52         /* port: FE_Task_FatalTrainer */
#define EXTRAS_TASK_MODS     53         /* port: FE_Task_Mods */
#define EXTRAS_TASK_PACKS    54         /* port: FE_Task_Packs */
#define EXTRAS_TASK_REPLAYS  55         /* port: FE_Task_Replays */
extern long  *EndingsText;              /* pointer slot -> 0x001010e4 */
extern float *endingsOffsetY;           /* pointer slot -> 0x0018dd58 */

void FE_Task_Extras(void)
{
    long sel;
    long endings;
    long i;

    PortOptionShift = PortFEExtraX * 0.25f;   /* port, see DrawOptionAsButton */

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);

    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    PortNavTab = 1;                     /* port: see PortNavTab */
    PortNavTabN = 0;
    PortNavTabSelf = 3;
    Touch_MMOptions = TouchAreaWH(0, 0, 0xc4, 0x44);
    sel = (Touch_MMOptions & 1) ? 7 : -1;

    Touch_MMPlay = TouchAreaWH(0, 0x5a, 0xed, 0x34);
    if (Touch_MMPlay & 1)
        sel = 8;

    Touch_MMHelp = TouchAreaWH(0, 0xa0, 0xd2, 0x32);
    if (Touch_MMHelp & 1)
        sel = 9;

    Touch_MMExtra = TouchAreaWH(0, 0xd2, 0xc4, 0x3c);
    if (Touch_MMExtra & 1)
        sel = 0xa;

    Touch_MMMore = TouchAreaWH(0, 0x11c, 0xa8, 0x32);
    if (Touch_MMMore & 1)
        sel = 0xb;
    PortNavTab = 0;

    if (FESlideOffset != 0.0f)
        DrawMainMenu(0, 0, 0, 0, 5);
    else if ((Touch_MMOptions >> 1) != 0)
        DrawMainMenu(2, 0, 0, 0, 5);
    else if ((Touch_MMPlay >> 1) != 0)
        DrawMainMenu(0, 2, 0, 0, 5);
    else if ((Touch_MMHelp >> 1) != 0)
        DrawMainMenu(0, 0, 2, 0, 5);
    else if ((Touch_MMExtra >> 1) != 0)
        DrawMainMenu(0, 0, 0, 1, 5);    /* the current page, pressed */
    else if ((Touch_MMMore >> 1) != 0)
        DrawMainMenu(0, 0, 0, 0, 2);
    else
        DrawMainMenu(0, 0, 0, 2, 5);    /* the current page, idle */

    limeDrawSprite((TEXTURE *)FENew1Texture,
                   FE_X(FESlideOffset * EXTRAS_SLIDE_SPAN + EXTRAS_PANEL_X),
                   FE_Y(-32.0f),
                   PortPanelW(FE_X(FESlideOffset * EXTRAS_SLIDE_SPAN + EXTRAS_PANEL_X)),
                   FE_H(384.0f),
                   0.5f, 0.0f, 0.5f, 0.75f, col);

    PortOptionHitBelow = EXTRAS_ROW_PITCH - 12.0f;  /* port: one row a press */
    LastTouch_Extras1 = Touch_Extras1;
    Touch_Extras1 = DrawOptionAsButton(GameText(0xcb),
                                       FESlideOffset * EXTRAS_SLIDE_SPAN
                                           + EXTRAS_OPTION_X,
                                       EXTRAS_ROW0, EXTRAS_OPTION_SCALE,
                                       &mmfontcol[(LastTouch_Extras1 + 1) * 4],
                                       FE_W(EXTRAS_OPTION_WIDTH));
    if (LastTouch_Extras1 != 0 && Touch_Extras1 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 1;

    LastTouch_Extras2 = Touch_Extras2;
    Touch_Extras2 = DrawOptionAsButton(GameText(0xcc),
                                       FESlideOffset * EXTRAS_SLIDE_SPAN
                                           + EXTRAS_OPTION_X,
                                       EXTRAS_ROW0 + EXTRAS_ROW_PITCH,
                                       EXTRAS_OPTION_SCALE,
                                       &mmfontcol[(LastTouch_Extras2 + 1) * 4],
                                       FE_W(EXTRAS_OPTION_WIDTH));
    if (LastTouch_Extras2 != 0 && Touch_Extras2 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 2;

    LastTouch_Extras3 = Touch_Extras3;
    Touch_Extras3 = DrawOptionAsButton(GameText(0xcd),
                                       FESlideOffset * EXTRAS_SLIDE_SPAN
                                           + EXTRAS_OPTION_X,
                                       EXTRAS_ROW0 + 2 * EXTRAS_ROW_PITCH,
                                       EXTRAS_OPTION_SCALE,
                                       &mmfontcol[(LastTouch_Extras3 + 1) * 4],
                                       FE_W(EXTRAS_OPTION_WIDTH));
    if (LastTouch_Extras3 != 0 && Touch_Extras3 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 3;

    LastTouch_Extras4 = Touch_Extras4;
    Touch_Extras4 = DrawOptionAsButton(GameText(0xce),
                                       FESlideOffset * EXTRAS_SLIDE_SPAN
                                           + EXTRAS_OPTION_X,
                                       EXTRAS_ROW0 + 3 * EXTRAS_ROW_PITCH,
                                       EXTRAS_OPTION_SCALE,
                                       &mmfontcol[(LastTouch_Extras4 + 1) * 4],
                                       FE_W(EXTRAS_OPTION_WIDTH));
    if (LastTouch_Extras4 != 0 && Touch_Extras4 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 4;

    /* ---- how many endings have been seen, and the treasure that grants ---- */
    endings = 0;
    for (i = 0; i < EXTRAS_ENDINGS; i++) {
        if (EndingsText[i] != -1 && EndingsGained[i] != 0)
            endings++;
        if (endings > EXTRAS_ALL_ENDINGS)
            TreasureGained[0] = 1;      /* tested inside the loop, as written */
    }

    if (endings != 0) {
        LastTouch_Extras5 = Touch_Extras5;
        Touch_Extras5 = DrawOptionAsButton(GameText(0xcf),
                                           FESlideOffset * EXTRAS_SLIDE_SPAN
                                               + EXTRAS_OPTION_X,
                                           EXTRAS_ROW0 + 4 * EXTRAS_ROW_PITCH,
                                           EXTRAS_OPTION_SCALE,
                                           &mmfontcol[(LastTouch_Extras5 + 1) * 4],
                                           FE_W(EXTRAS_OPTION_WIDTH));
        if (LastTouch_Extras5 != 0 && Touch_Extras5 == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 5;
    }

    LastTouch_Extras6 = Touch_Extras6;
    Touch_Extras6 = DrawOptionAsButton(GameText(0xd0),
                                       FESlideOffset * EXTRAS_SLIDE_SPAN
                                           + EXTRAS_OPTION_X,
                                       EXTRAS_ROW0 + 5 * EXTRAS_ROW_PITCH,
                                       /* port: the wide screens' lift is the
                                        * seventh option's now, the last row */
                                       EXTRAS_OPTION_SCALE,
                                       &mmfontcol[(LastTouch_Extras6 + 1) * 4],
                                       FE_W(EXTRAS_OPTION_WIDTH));
    if (LastTouch_Extras6 != 0 && Touch_Extras6 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 6;

    /* Port, not in the binary: FATALITY TRAINER (Mary), a seventh option
     * under TREASURE -- the rows 46 apart instead of 56 to fit it */
    LastTouch_Extras7 = Touch_Extras7;
    Touch_Extras7 = DrawOptionAsButton(PortUC(Language[0] == 'E' && Language[1] == 'S'
                                              ? "PR\xc3\x81" "CTICA DE FATALITY"
                                              : "FATALITY TRAINER"),
                                       FESlideOffset * EXTRAS_SLIDE_SPAN
                                           + EXTRAS_OPTION_X,
                                       EXTRAS_ROW0 + 6 * EXTRAS_ROW_PITCH,
                                       EXTRAS_OPTION_SCALE,
                                       &mmfontcol[(LastTouch_Extras7 + 1) * 4],
                                       FE_W(EXTRAS_OPTION_WIDTH));
    if (LastTouch_Extras7 != 0 && Touch_Extras7 == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 12;

    /* Port, not in the binary (Mary): REPLAYS and MODS (its two pages,
     * MODS and TEXTURE PACKS) -- the launcher's, inside the game
     */
    {
        static long t8, l8, t9, l9;
        const int es = Language[0] == 'E' && Language[1] == 'S';
        l8 = t8;
        t8 = DrawOptionAsButton(PortUC(es ? "REPETICIONES" : "REPLAYS"),
                                FESlideOffset * EXTRAS_SLIDE_SPAN + EXTRAS_OPTION_X,
                                EXTRAS_ROW0 + 7 * EXTRAS_ROW_PITCH, EXTRAS_OPTION_SCALE,
                                &mmfontcol[(l8 + 1) * 4], FE_W(EXTRAS_OPTION_WIDTH));
        if (l8 != 0 && t8 == 0 && limeTouchScreenX[0] == -1.0f)
            sel = 13;
        l9 = t9;
        t9 = DrawOptionAsButton(PortUC("MODS"),
                                FESlideOffset * EXTRAS_SLIDE_SPAN + EXTRAS_OPTION_X,
                                EXTRAS_ROW0 + 8 * EXTRAS_ROW_PITCH,
                                EXTRAS_OPTION_SCALE,
                                &mmfontcol[(l9 + 1) * 4], FE_W(EXTRAS_OPTION_WIDTH));
        if (l9 != 0 && t9 == 0 && limeTouchScreenX[0] == -1.0f)
            sel = 14;
    }

    PortOptionHitBelow = 30.0f;
    MaintainFESlide();

    /* mid-slide the selection is forced rather than the dispatch skipped */
    if (FESlideOffset != 0.0f)
        sel = -1;

    if (FESlideOffset == 0.0f) {
        if (sel > 0 && Settings[3] != 0)
            limePlaySound(SFXHandle[EXTRAS_SFX_CLICK],
                          MusicVol[Settings[3]] / 100.0f, 1.0f, 0);

        if (sel == 1) {
            PushFETaskDeferred(EXTRAS_TASK_LEADERS);
            EASDK_LogEvent(0xc35e, 15, "EXTRAS", 15, "LEADERBOARDS");
        } else if (sel == 2) {
            PushFETaskDeferred(EXTRAS_TASK_ACHIEVE);
            EASDK_LogEvent(0xc35e, 15, "EXTRAS", 15, "ACHIEVEMENTS");
        } else if (sel == 3) {
            PushFETaskDeferred(EXTRAS_TASK_STATS);
            EASDK_LogEvent(0xc35e, 15, "EXTRAS", 15, "STATS");
        } else if (sel == 4) {
            PushFETaskDeferred(EXTRAS_TASK_BIOS);
            EASDK_LogEvent(0xc35e, 15, "EXTRAS", 15, "BIOS");
        } else if (sel == 12) {
            PushFETaskDeferred(EXTRAS_TASK_TRAINER);    /* port */
        } else if (sel == 13) {
            PushFETaskDeferred(EXTRAS_TASK_REPLAYS);    /* port */
        } else if (sel == 14) {
            PushFETaskDeferred(EXTRAS_TASK_MODS);       /* port */
        }
    }

    /* the second half runs whether or not the panel is home */
    if (endings != 0 && sel == 5) {
        *endingsOffsetY = FE_HeightScale * 240.0f;
        PushFETaskDeferred(EXTRAS_TASK_ENDINGS);
        EASDK_LogEvent(0xc35e, 15, "EXTRAS", 15, "ENDINGS");
    } else if (sel == 6) {
        PushFETaskDeferred(EXTRAS_TASK_TREASURE);
        EASDK_LogEvent(0xc35e, 15, "EXTRAS", 15, "TREASURE");
    } else if (sel == 7) {
        PopFETask();
        FESlideDir      = 1;
        FESlideNextTask = 5;
    } else if (sel == 8) {
        PopFETask();
        FESlideDir      = 1;
        FESlideNextTask = 1;
    } else if (sel == 9) {
        PopFETask();
        FESlideDir      = 1;
        FESlideNextTask = 7;
    } else if (sel == 0xa) {
        /* Extras on Extras: slide, but do not pop */
        FESlideDir      = 1;
        FESlideNextTask = -1;
    } else if (sel == 0xb) {
        puts("#########################\n"
             "ENTERING STORE (11.1)!\n"
             "##########################");
        EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "MORE GAMES");
        EASDK_GetMoreGames(Language, 0);
    }

    DrawTicker();
    achievementsDraw();

    PortOptionShift = 0.0f;
}


/* ---------------------------------------------------------------- FE_Task_Bios
 *
 * armv7 0x000120c8, 1,604 bytes.  **Complete.**
 *
 * One character's biography: the portrait on the left, the wrapped text down
 * the middle, and Next / Prev / Exit along the bottom. Twenty-six pages, and
 * the ones with no text are skipped rather than shown empty.
 *
 * ### The page turn is a cosine, and the swap happens when the art is offscreen
 *
 *      x = FE_WidthScale * 256 * (fabs(cos(progress * 3.1415)) - 1)
 *
 * `currentBiosProgress` runs 0 to 1 at `0.01 / limeFPSScaleFactor` a frame, so
 * the portrait slides a full 256 units to the left and back. At the halfway
 * point the cosine is zero, the portrait is entirely off the left edge, and
 * **that is the frame `BioPage = nextBiosPage` fires** -- the swap is hidden
 * behind the slide. Past 1.0 the progress resets to 0 and the buttons come back
 * (both are disabled while `currentBiosProgress != 0`).
 *
 * Note the constant: **3.1415, not pi**. The half-turn lands a few
 * ten-thousandths short, which is invisible here but is the same shortened pi
 * the rest of this tree uses.
 *
 * ### Empty pages are skipped in both directions, and the search wraps
 *
 *      Next  do { p = (p + 1) % 26; } while (BioText[p] == -1);
 *      Prev  do { p--; if (p < 0) p = 25; } while (BioText[p] == -1);
 *
 * and the same search runs once at the top of the function against
 * `BioPage` itself, so entering the screen on a blank page corrects it before
 * anything is drawn. Nothing bounds the loop: a `BioText` that is all -1 would
 * hang, which is safe only because the table is data.
 *
 * ### Chinese and Korean draw at full size, everything else at 95%
 *
 *      textScale = FE_WidthScale;
 *      if (Language is neither "ZH" nor "KO") textScale *= 0.95;
 *
 * The compiler wrote this as two `strcmp`s feeding two registers, and on Korean
 * it computes the 0.95 product and then discards it. The observable rule is the
 * one above. `FE_Task_About_Usage_Sharing` makes the same distinction with
 * different numbers, so the CJK carve-out is a house pattern rather than a
 * one-off.
 *
 * ### The layout is derived from the screen, not from the front-end transform
 *
 *      body x   limeScreenWidth / 2 - 32
 *      name x   limeScreenWidth * 3 / 4 - 32
 *      body y   line * (textScale * 16) + textScale * 48
 *
 * -- all raw pixels off `limeScreenWidth`, where the three button labels below
 * go through `FE_X` / `FE_Y` as usual. Two coordinate systems in one screen.
 */

#define BIOS_PAGES        26
#define BIOS_SLIDE        256.0f
#define BIOS_HALF_PI      3.1415f       /* not pi -- see the header */
#define BIOS_STEP         0.01f
#define BIOS_START        0.001f
#define BIOS_SWAP_AT      0.5f
#define BIOS_LINE_PITCH   16.0f
#define BIOS_LINE_TOP     48.0f
#define BIOS_SPLIT_STRIDE 256
#define BIOS_CJK_SCALE    0.95

extern long  BioText[BIOS_PAGES];       /* 0x00101014, -1 means no page */
extern long  BioPage;                   /* 0x0010107c */
extern long  nextBiosPage;              /* 0x00101084 */
extern float currentBiosProgress;       /* 0x00101080 */
extern char  BioSplitText[];            /* 0x00185d58, 256 bytes a line */
extern BUTTONNEW BUTTON_NEXT;           /* 0x0010080c */
extern BUTTONNEW BUTTON_PREV;           /* 0x00100820 */
extern BUTTONNEW BUTTON_EXIT;           /* 0x00100834 */

double cos(double x);
/* vabs.f64, one instruction -- not a call. Declared so the C says what the
 * instruction does. */
double fabs(double x);

void FE_Task_Bios(void)
{
    long  lines = 0;
    long  i, p;
    float textScale;
    float pitch, top;
    float x;

    /* ---- the CJK carve-out ---- */
    textScale = FE_WidthScale;
    if (strcmp(Language, "ZH") != 0 && strcmp(Language, "KO") != 0)
        textScale = (float)((double)FE_WidthScale * BIOS_CJK_SCALE);

    /* ---- land on a page that has text ---- */
    if (BioText[BioPage] == -1) {
        p = BioPage;
        do {
            p = (p + 1) % BIOS_PAGES;
        } while (BioText[p] == -1);
        BioPage = p;
    }

    limeDrawSprite((TEXTURE *)OrangeTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    CreateWrappedTextArrays(GameText(BioText[BioPage]), BioSplitText, &lines,
                            limeScreenWidth / 2, &GameFont, textScale);

    /* ---- the portrait, slid by the page-turn cosine ---- */
    x = (float)((double)(FE_WidthScale * -BIOS_SLIDE)
                + fabs(cos((double)(currentBiosProgress * BIOS_HALF_PI)))
                  * 256.0 * (double)FE_WidthScale);

    limeDrawSprite((TEXTURE *)CharacterVSTexture[BioPage],
                   x,
                   (float)limeScreenHeight + FE_HeightScale * -253.0f,
                   FE_WidthScale * 254.0f,
                   FE_HeightScale * 253.0f,
                   0.0f, 0.01171875f, 0.9921875f, 0.98828125f, col);

    /* ---- the body ---- */
    pitch = textScale * BIOS_LINE_PITCH;
    top   = textScale * BIOS_LINE_TOP;

    for (i = 0; i < lines; i++)
        limeDrawFONT(&GameFont,
                     limeUC(&BioSplitText[i * BIOS_SPLIT_STRIDE]),
                     (float)(limeScreenWidth / 2 - 0x20),
                     (float)i * pitch + top,
                     0, textScale, fontcol);

    /* ---- the character's name, at the line pitch as its y ---- */
    limeDrawFONT(&GameFont, CharacterNames[BioPage],
                 (float)(limeScreenWidth * 3 / 4 - 0x20), pitch,
                 1, textScale, fontcol);

    /* Port, not in the binary: with the on-screen controls off, no
     * buttons -- the pages with L1 / R1 or left / right, out with circle,
     * and the hints for them in the bottom right corner. */
    if (PortHideControls) {
        int d = PortMovesTurn();
        char line[600];

        if (d && currentBiosProgress == 0.0f) {
            p = BioPage;
            do
                p = (p + BIOS_PAGES + d) % BIOS_PAGES;
            while (BioText[p] == -1);
            nextBiosPage        = p;
            currentBiosProgress = BIOS_START;
        }
        if (PortPagesExit())
            PopFETaskDeferred();
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
        goto turn;
    }

    /* ---- Next ---- */
    if (DrawButtonNew(&BUTTON_NEXT, 0x15f, 0x130,
                      currentBiosProgress == 0.0f)) {
        p = (BioPage + 1) % BIOS_PAGES;
        nextBiosPage        = p;
        currentBiosProgress = BIOS_START;
        while (BioText[p] == -1) {
            p = (p + 1) % BIOS_PAGES;
            nextBiosPage = p;
        }
    }

    limeDrawFONT(&GameFont, GameText(8),
                 FE_X(351.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    /* ---- Prev ---- */
    if (DrawButtonNew(&BUTTON_PREV, 0x104, 0x130,
                      currentBiosProgress == 0.0f)) {
        p = BioPage - 1;
        if (p < 0)
            p = BIOS_PAGES - 1;
        nextBiosPage        = p;
        currentBiosProgress = BIOS_START;
        while (BioText[p] == -1) {
            p--;
            if (p < 0)
                p = BIOS_PAGES - 1;
        }
        nextBiosPage = p;
    }

    limeDrawFONT(&GameFont, GameText(0x12),
                 FE_X(260.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    /* ---- Exit ---- */
    if (DrawButtonNew(&BUTTON_EXIT, 0x1ba, 0x130, 1))
        PopFETaskDeferred();

    limeDrawFONT(&GameFont, GameText(9),
                 FE_X(442.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

turn:
    /* ---- advance the turn, and swap the page under the cover ---- */
    if (currentBiosProgress > 0.0f) {
        float was = currentBiosProgress;
        float now = was + BIOS_STEP / limeFPSScaleFactor;

        currentBiosProgress = now;

        if (was <= BIOS_SWAP_AT && now > BIOS_SWAP_AT)
            BioPage = nextBiosPage;     /* while the portrait is off-screen */

        if (now > 1.0f)
            currentBiosProgress = 0.0f;
    }
}


/* ---------------------------------------------------------- FE_Task_About_About
 *
 * armv7 0x0000ed44, 1,888 bytes.  **Complete.**
 *
 * Two screens in one function, selected by `AboutPage`:
 *
 *      0        the about text -- four blocks and the build version
 *      1 .. 5   the credits, sixteen rows a page out of one table
 *
 * `Next` cycles `AboutPage` through `(AboutPage + 1) % 6`, so page 0 is in the
 * rotation and the about text is reached by paging past the last credits page
 * rather than by a separate entry point.
 *
 * ### Chinese draws at full size, everything else at 80%
 *
 *      cjk = (strcmp(Language, "ZH") == 0) ? 1.0f : 0.8f;
 *
 * and `cjk` multiplies both the text scale **and the line pitch**, so the
 * non-Chinese layout is the Chinese one scaled about its origin. `FE_Task_Bios`
 * makes the same distinction at 0.95 and includes Korean; this one is Chinese
 * only, at 0.8. Two different carve-outs on two screens.
 *
 * ### The about page stacks four wrapped blocks on a running line count
 *
 *      GameText(0x3b8)  the heading, at 1.25x, line 0
 *      GameText(0xa9)   wrapped, from line 2
 *      GameText(0xaa)   wrapped, from wherever the previous one ended + 1
 *      GameText(0xab)   wrapped, likewise
 *      GameText(0xac)   one line, after all of them
 *      "Version: %s"    two lines further down
 *      GameText(0xad)   three lines further down
 *
 * Every block re-uses the same `AboutSpiltText` buffer, so each is wrapped,
 * drawn, and then overwritten by the next -- the running line counter is the
 * only thing carried between them. An empty block still advances the counter by
 * one, which is why a missing paragraph leaves a blank line rather than closing
 * up.
 *
 * The version comes from the bundle rather than from a constant:
 * `usprintf(buf, UC("Version: %s"), UC(limeGetPropertyString("CFBundleVersion")))`.
 *
 * ### The credits table is sixteen rows a page with a per-row scale
 *
 *      CreditsText[AboutPage * 16 + row - 16]
 *
 * -- eight bytes an entry: a `GameText` id and a scale in tenths, so a row
 * drawn at `scale10 = 14` comes out at `FE_WidthScale * 0.8 * 1.4`. An id of -1
 * skips the row and leaves the gap, which is how the table spaces its headings.
 * The `- 16` is what makes page 1 the first sixteen entries; page 0 never
 * reaches this loop.
 *
 * Row pitch here is a flat `row * 16 * 0.8 + 32` in `FE_Y` units, and the
 * per-row scale does not change it -- a large row overlaps its neighbours
 * rather than pushing them down.
 */

#define ABOUTABOUT_PAGES     6
#define ABOUTABOUT_ROWS      16
#define ABOUTABOUT_PITCH     16
#define ABOUTABOUT_TOP       16.0f
#define ABOUTABOUT_CRED_TOP  32.0
#define ABOUTABOUT_CRED_SCL  0.8
#define ABOUTABOUT_SPLIT     256
#define ABOUTABOUT_CJK_SCALE 0.8f

/* Eight bytes an entry: a GameText id and a scale in tenths. */
typedef struct CREDITSENTRY {
    long id;                            /* 0x00, -1 leaves the row blank */
    long scale10;                       /* 0x04 */
} CREDITSENTRY;

extern long AboutPage;                  /* 0x00101190 */
extern CREDITSENTRY CreditsText[];      /* 0x00101194 */
extern char AboutSpiltText[];           /* 0x0018dd5c, 256 bytes a line */
extern BUTTONNEW BUTTON_NEXTSTATS;      /* 0x001007f8 */

void FE_Task_About_About(void)
{
    char  version[256];                 /* sp+0x3c */
    long  lines = 0;                    /* sp+0x13c */
    long  row, i, line;
    long  back;
    float cjk;

    cjk = (strcmp(Language, "ZH") == 0) ? 1.0f : ABOUTABOUT_CJK_SCALE;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    if (AboutPage != 0) {
        /* ---- the credits, sixteen rows out of the table ---- */
        for (row = 0; row < ABOUTABOUT_ROWS; row++) {
            const CREDITSENTRY *e =
                &CreditsText[AboutPage * ABOUTABOUT_ROWS + row
                             - ABOUTABOUT_ROWS];

            if (e->id == -1)
                continue;               /* the gap that spaces the headings */

            limeDrawFONT(&GameFont, GameText(e->id),
                         (float)(limeScreenWidth / 2),
                         FE_Y((float)((double)(row * ABOUTABOUT_PITCH)
                                      * ABOUTABOUT_CRED_SCL
                                      + ABOUTABOUT_CRED_TOP)),
                         1,
                         (float)((double)FE_WidthScale * ABOUTABOUT_CRED_SCL
                                 * (double)e->scale10 / 10.0),
                         fontcol);
        }
    } else {
        /* ---- the about text ---- */
        limeDrawFONT(&GameFont, GameText(0x3b8),
                     (float)(limeScreenWidth / 2),
                     FE_Y(ABOUTABOUT_TOP),
                     1, FE_WidthScale * 1.25f, fontcol);

        CreateWrappedTextArrays(GameText(0xa9), AboutSpiltText, &lines,
                                limeScreenWidth - 0x20,
                                &GameFont, FE_WidthScale * cjk);
        for (row = 2; row < lines + 2; row++)
            limeDrawFONT(&GameFont,
                         limeUC(&AboutSpiltText[(row - 2) * ABOUTABOUT_SPLIT]),
                         (float)(limeScreenWidth / 2),
                         FE_Y((float)(row * ABOUTABOUT_PITCH) * cjk
                              + ABOUTABOUT_TOP),
                         1, FE_WidthScale * cjk, fontcol);
        line = row + 1;

        CreateWrappedTextArrays(GameText(0xaa), AboutSpiltText, &lines,
                                limeScreenWidth - 0x20,
                                &GameFont, FE_WidthScale * cjk);
        for (i = 0; i < lines; i++)
            limeDrawFONT(&GameFont,
                         limeUC(&AboutSpiltText[i * ABOUTABOUT_SPLIT]),
                         (float)(limeScreenWidth / 2),
                         FE_Y((float)((line + i) * ABOUTABOUT_PITCH) * cjk
                              + ABOUTABOUT_TOP),
                         1, FE_WidthScale * cjk, fontcol);
        line += i + 1;

        CreateWrappedTextArrays(GameText(0xab), AboutSpiltText, &lines,
                                limeScreenWidth - 0x20,
                                &GameFont, FE_WidthScale * cjk);
        for (i = 0; i < lines; i++)
            limeDrawFONT(&GameFont,
                         limeUC(&AboutSpiltText[i * ABOUTABOUT_SPLIT]),
                         (float)(limeScreenWidth / 2),
                         FE_Y((float)((line + i) * ABOUTABOUT_PITCH) * cjk
                              + ABOUTABOUT_TOP),
                         1, FE_WidthScale * cjk, fontcol);
        line += i;

        limeDrawFONT(&GameFont, GameText(0xac),
                     (float)(limeScreenWidth / 2),
                     FE_Y((float)(line * ABOUTABOUT_PITCH) * cjk
                          + ABOUTABOUT_TOP),
                     1, FE_WidthScale * cjk, fontcol);

        /* the build number, out of the bundle */
        usprintf(version, UC("Version: %s"),
                 UC(limeGetPropertyString("CFBundleVersion")));
        limeDrawFONT(&GameFont, limeUC(version),
                     (float)(limeScreenWidth / 2),
                     FE_Y((float)((line + 2) * ABOUTABOUT_PITCH) * cjk
                          + ABOUTABOUT_TOP),
                     1, FE_WidthScale * cjk, fontcol);

        limeDrawFONT(&GameFont, GameText(0xad),
                     (float)(limeScreenWidth / 2),
                     FE_Y((float)((line + 3) * ABOUTABOUT_PITCH) * cjk
                          + ABOUTABOUT_TOP),
                     1, FE_WidthScale * cjk, fontcol);
    }

    /* Port, not in the binary: as the bios, with the on-screen controls
     * off. */
    if (PortHideControls) {
        int d = PortMovesTurn();
        char line[600];

        if (d)
            AboutPage = (AboutPage + ABOUTABOUT_PAGES + d) % ABOUTABOUT_PAGES;
        if (PortPagesExit())
            PopFETaskDeferred();
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
        return;
    }

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (back)
        PopFETaskDeferred();

    if (DrawButtonNew(&BUTTON_NEXTSTATS, 0x39, 0x130, 1))
        AboutPage = (AboutPage + 1) % ABOUTABOUT_PAGES;

    limeDrawFONT(&GameFont, GameText(8),
                 FE_X(57.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
}


/* ----------------------------------------------------------------- DrawTower3D
 *
 * armv7 0x00007b1c, 2,036 bytes.  **Complete.**
 *
 * The tower: a grid of bricks with an opponent portrait on each, the player's
 * portrait on the current rung, and the same spinning vortex `DrawVortex3D`
 * draws behind it.
 *
 * ### It is DrawVortex3D with the pop put back
 *
 * The first forty lines are that function verbatim -- the same clear, the same
 * `VortexSpin += 0.01 / limeFPSScaleFactor`, the same five meshes at 1.0, 1.1,
 * 1.2, 1.3 and 1.4 times the spin. The difference is at the end of it: this one
 * calls `glPopMatrix()` before drawing the tower, where `DrawVortex3D` leaves
 * the push unbalanced. So the leak that function documents is not a pattern in
 * this file; it is specific to it, and here is the version that does it right.
 *
 * ### Lightning is one mesh out of five, on a coin flip
 *
 *      if (limeRand() & 1) {
 *          n = abs(limeRand()) % 5;
 *          draw MeshSet_LIGHTNING1..5 by n
 *      }
 *
 * Two separate `limeRand()` calls: one decides whether, one decides which. Each
 * arm draws at `FEObjPos` with the identity matrix, so the five meshes differ
 * only in their own geometry.
 *
 * ### The grid is four columns of eight to eleven rows
 *
 *      for (colm = 0; colm <= 3; colm++)
 *          for (row = 0; row < colm + 8; row++)
 *
 * -- so the columns get taller left to right: 8, 9, 10, 11. The cell's index
 * into the two lists is `colm * 11 + row`, computed as `colm*16 - colm*4 -
 * colm`, which means **the lists are laid out at the tallest column's stride**
 * and the short columns leave gaps in them.
 *
 * Positions are integers scaled into the world: `FEObjPos[2] = row * 10` and
 * `FEObjPos[0] = colm * 30`.
 *
 * ### Each cell is up to four meshes deep
 *
 *      SINGLEBRICK      always
 *      OPPONENTFACE     y -= 0.9, portrait = OpponentTowerList[idx]
 *      OPPONENTFACE     y -= 1.1 more, portrait 26, only when
 *                       EnduranceTowerList[idx] is set -- the second fighter
 *                       of an endurance match, stacked under the first
 *      PLAYERFACE       on the current cell only
 *
 * and every offset is undone before the next cell, so `FEObjPos[1]` comes back
 * to where it started. Portrait 26 is a fixed index, not a lookup: every
 * endurance match shows the same second face.
 *
 * ### The player's rung is drawn one row back while the tower moves
 *
 *      Stage == 0   the player sits on the current cell
 *      otherwise    FEObjPos[2] = ((row - 1) + MoveUpTower) * 10
 *
 * so during the climb the portrait is interpolated between the previous rung
 * and this one by `MoveUpTower`, which is what animates the move up. At
 * `Stage == 0` there is no previous rung to come from and the offset is skipped
 * entirely.
 *
 * ### The current cell is only special once the game has started
 *
 *      if (row == Stage && colm == Destiny
 *          && (GameStarted || TowerState > 1))   -> the player's cell
 *
 * With neither condition met the cell falls through to the ordinary path, so on
 * a fresh save the tower draws with no player on it at all.
 *
 * ### It ends by turning additive blending on and then off again
 *
 *      limeEnableAlphaBlending_Additive();
 *      limeEnableAlphaBlending_Basic();
 *
 * back to back, with nothing between them. The first call cannot affect
 * anything; transcribed as written.
 */

#define TOWER_COLUMNS     4
#define TOWER_BASE_ROWS   8
#define TOWER_STRIDE      11        /* the tallest column, and the list stride */
#define TOWER_ROW_SPACING 10
#define TOWER_COL_SPACING 30
#define TOWER_FACE_DROP   0.9
#define TOWER_SECOND_DROP 1.1
#define TOWER_ENDURANCE_PORTRAIT 26
#define TOWER_LIGHTNINGS  5

extern float  IdentityMatrix[];           /* pointer slot -> 0x0014f9a4 */
extern float  MoveUpTower;              /* 0x00101758 */
extern long   EnduranceTowerList[];       /* pointer slot -> 0x0014fb50 */
extern void  *MeshSet_SINGLEBRICK;      /* 0x00183d20 */
extern void  *MeshSet_PLAYERFACE;       /* 0x00183d24 */
extern void  *MeshSet_OPPONENTFACE;     /* 0x00183d28 */
extern void  *MeshSet_LIGHTNING1;       /* 0x00183d48 */
extern void  *MeshSet_LIGHTNING2;       /* 0x00183d4c */
extern void  *MeshSet_LIGHTNING3;       /* 0x00183d50 */
extern void  *MeshSet_LIGHTNING4;       /* 0x00183d54 */
extern void  *MeshSet_LIGHTNING5;       /* 0x00183d58 */

void LIME_GLAPI glPopMatrix(void);

void DrawTower3D(void)
{
    long colm, row, idx;

    limeSet2DDrawing();
    limeFillRect(0.0f, 0.0f,
                 (float)limeScreenWidth, (float)limeScreenHeight,
                 0.09411765f, 0.0f, 0.25098038f, 1.0f);

    LIMEDS_Set3dMode();
    limeEnableDepthTest();
    limeEnableDepthWrites();

    VortexSpin = (float)((double)VortexSpin
                         + 0.01 / (double)limeFPSScaleFactor);

    CameraLookAt[0] = FECamPos[0];
    CameraLookAt[2] = FECamPos[2];
    CameraLookAt[1] = FECamPos[1] + 1.0f;

    SetToUseCamera(FECamPos);
    limeEnableAlphaBlending_Additive();
    limeDisableDepthTest();
    limeDisableDepthWrites();

    glPushMatrix();
    glScalef(VortexScale, VortexScale, VortexScale);

    RotMatrixY(TowerBGMatrix, VortexSpin);
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex1Texture, 0, MeshSet_VORTEX1, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.1));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex2Texture, 0, MeshSet_VORTEX2, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.2));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex1Texture, 0, MeshSet_VORTEX3, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.3));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex2Texture, 0, MeshSet_VORTEX4, 0);

    RotMatrixY(TowerBGMatrix, (float)((double)VortexSpin * 1.4));
    RenderAMesh(0, 0, FEObjPos, TowerBGMatrix, 0,
                Vortex1Texture, 0, MeshSet_VORTEX5, 0);

    /* ---- one lightning mesh out of five, on a coin flip ---- */
    if (limeRand() & 1) {
        long n = limeRand();

        if (n < 0)
            n = -n;
        n %= TOWER_LIGHTNINGS;

        if (n == 0)
            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        LightningTexture, 0, MeshSet_LIGHTNING1, 0);
        else if (n == 1)
            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        LightningTexture, 0, MeshSet_LIGHTNING2, 0);
        else if (n == 2)
            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        LightningTexture, 0, MeshSet_LIGHTNING3, 0);
        else if (n == 3)
            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        LightningTexture, 0, MeshSet_LIGHTNING4, 0);
        else if (n == 4)
            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        LightningTexture, 0, MeshSet_LIGHTNING5, 0);
    }

    limeEnableAlphaBlending_Basic();
    limeEnableDepthTest();
    limeEnableDepthWrites();
    glPopMatrix();                      /* the pop DrawVortex3D leaves out */

    RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                FloorTexture, 0, MeshSet_FLOOR, 0);

    /* ---- the grid: four columns of eight to eleven ---- */
    for (colm = 0; colm < TOWER_COLUMNS; colm++) {
        for (row = 0; row < colm + TOWER_BASE_ROWS; row++) {
            long isPlayerCell;

            FEObjPos[2] = (float)(row  * TOWER_ROW_SPACING);
            FEObjPos[0] = (float)(colm * TOWER_COL_SPACING);

            isPlayerCell = (row == Stage && colm == Destiny
                            && (GameStarted != 0 || TowerState > 1));

            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        BricksTexture, 0, MeshSet_SINGLEBRICK, 0);

            FEObjPos[1] = (float)((double)FEObjPos[1] - TOWER_FACE_DROP);

            idx = colm * TOWER_STRIDE + row;

            RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                        TowerPortraitTexture[OpponentTowerList[idx]], 0,
                        MeshSet_OPPONENTFACE, 0);

            if (EnduranceTowerList[idx] != 0) {
                FEObjPos[1] = (float)((double)FEObjPos[1] - TOWER_SECOND_DROP);
                RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                            TowerPortraitTexture[TOWER_ENDURANCE_PORTRAIT], 0,
                            MeshSet_OPPONENTFACE, 0);
                FEObjPos[1] = (float)((double)FEObjPos[1] + TOWER_SECOND_DROP);
            }

            if (isPlayerCell) {
                if (Stage != 0)
                    FEObjPos[2] = ((float)(row - 1) + MoveUpTower)
                                  * (float)TOWER_ROW_SPACING;

                RenderAMesh(0, 0, FEObjPos, IdentityMatrix, 0,
                            TowerPortraitTexture[Character1], 0,
                            MeshSet_PLAYERFACE, 0);
            }

            FEObjPos[1] = (float)((double)FEObjPos[1] + TOWER_FACE_DROP);
        }
    }

    FEObjPos[0] = 0.0f;
    FEObjPos[1] = 0.0f;
    FEObjPos[2] = 0.0f;

    limeEnableAlphaBlending_Additive();  /* immediately undone below */
    limeEnableAlphaBlending_Basic();
}


/* ---------------------------------------------------------------- FE_Task_Play
 *
 * armv7 0x0001a464, 2,048 bytes.  **Complete.**
 *
 * The Play page -- the last of the four slide-overs, and the one that actually
 * starts a game. Same shape as `FE_Task_Options`, `FE_Task_About` and
 * `FE_Task_Extras`: the main menu still live underneath, a panel on
 * `FESlideOffset`, and the current page's entry passed 2 idle / 1 pressed.
 *
 * ### Four options, and every one of them sets GameMode
 *
 *      y=48   GameText(0xbf)   ARCADE       GameMode = 0
 *      y=112  GameText(0xc0)   MULTIPLAYER  GameMode = 0, and starts the session
 *      y=176  GameText(0xc1)   SURVIVAL     GameMode = 4
 *      y=240  "%s %s"          KARNAGE      GameMode = 3
 *
 * The fourth is built from two text ids joined by a space --
 * `GameTextNoHeader(0x11d)` and `(0x11e)` -- rather than one string, and its
 * touch globals are called `Touch_PlaySK` while the event it logs says
 * "KARNAGE". The symbol name and the analytics disagree; the mode it sets is 3.
 *
 * ### Arcade branches on whether a game is already in progress
 *
 *      GameStarted != 0   PushFETaskDeferred(2), "ARCADE - RESUME GAME"
 *      GameStarted == 0   newGameFlag = 1, PushFETaskDeferred(0x1b),
 *                         "ARCADE - NEW GAME", and a second event carrying
 *                         DestinyNames[Destiny] and getStageName(Destiny, Stage)
 *
 * so the resume path is a different task and logs nothing about where you are;
 * only starting fresh records the ladder position.
 *
 * ### Survival does the same split on SurvivalStage
 *
 *      SurvivalStage != 0   GameMode = 4, PushFETaskDeferred(2) -- resume,
 *                           and NO event is logged
 *      SurvivalStage == 0   SurvivalHealth = 100, SurvivalStage = 0,
 *                           survivalWinStreak = 0, PushFETaskDeferred(0x1b)
 *
 * `SurvivalStage = 0` on the fresh path is a store of the value that was just
 * tested as zero -- the compiler kept the register rather than materialising a
 * constant.
 *
 * ### Multiplayer starts the session from the menu
 *
 * `resetPeerNames()` and `startMP()` run here, before the task is even pushed,
 * so the radio is up while the lobby screen is still sliding in.
 *
 * ### The `sel == 5` arm is unreachable on the iPhone
 *
 * It sets `GameMode = 6` -- two players on one device -- and pushes 0x1b. The
 * iPad build's fifth option (2 PLAYER / DUELO) gives it; on the iPhone no
 * option and no main-menu area ever produces 5: the four options give 1..4 and
 * the menu gives -1 and 6..10. The mode is reachable elsewhere; this entry into
 * it is not. Transcribed as written.
 */

#define PLAY_SLIDE_SPAN    240.0f
#define PLAY_PANEL_X       272.0f
#define PLAY_OPTION_X      384.0f
#define PLAY_OPTION_SCALE  1.25f
#define PLAY_OPTION_WIDTH  186.0f
/* The iPad build has five options, 56 apart from y 40: the fifth is
 * GameText(0x3f0), "2 PLAYER" / "DUELO", which gives sel 5 -- GameMode 6,
 * two players on one device (iPad _FE_Task_Play 0x1a854). The iPhone build
 * has the first four, 64 apart from y 48; the port shows the iPad's five
 * with every interface size (Mary). */
/* Port, not in the binary: a sixth, TAG TEAM (logic/port_tag.h), under
 * 2 PLAYER; a seventh, TRAINING (GameText 0xc2, the game's own word in
 * every language), and an eighth, ONLINE (FE_Task_Online, below) -- so the
 * eight are 35 apart from y 30 to fit. */
#define PLAY_ROW0          30.0f
#define PLAY_ROW_PITCH     31.0f        /* port: nine since SIMUL */
#define PLAY_TASK_RESUME   2
#define PLAY_TASK_LOBBY    3
#define PLAY_TASK_START    0x1b
#define PLAY_SFX_CLICK     (0x68 / 4)
#define PLAY_MODE_ARCADE   0
#define PLAY_MODE_KARNAGE  3
#define PLAY_MODE_SURVIVAL 4
#define PLAY_MODE_TWOUP    6

extern long Touch_PlayArcade;           /* 0x00100e80 */
extern long Touch_PlayMultiPlayer;      /* 0x00100e84 */
extern long Touch_PlaySurvival;         /* 0x00100e88 */
extern long Touch_PlaySK;               /* 0x00100e8c */
extern long LastTouch_PlayArcade;       /* 0x00100e70 */
extern long LastTouch_PlayMultiPlayer;  /* 0x00100e74 */
extern long LastTouch_PlaySurvival;     /* 0x00100e78 */
extern long LastTouch_PlaySK;           /* 0x00100e7c */
/* the iPad's fifth option (DUELO); globals of the iPad build only */
static long Touch_PlayDuel, LastTouch_PlayDuel;
/* Port, not in the binary: training, 2 PLAYER with one player -- player one
 * picks both fighters, player two stands still, the bars fill again at 0,
 * the clock stops (Players.c, other.c). */
static long Touch_PlayTrain, LastTouch_PlayTrain;
int PortPractice;
/* Port, not in the binary: TAG TEAM, 2 PLAYER with two fighters a side */
static long Touch_PlayTag, LastTouch_PlayTag;
/* Port, not in the binary: SIMUL, two fighters a side at once */
static long Touch_PlaySimul, LastTouch_PlaySimul;
/* Port, not in the binary: ONLINE, play against someone by their code. */
static long Touch_PlayOnline, LastTouch_PlayOnline;
char *PortOnlineTitle(void);            /* FE_Task_Online's file part */
#define PORT_TASK_ONLINE   51           /* after the binary's 51 screens */

void FE_Task_Play(void)
{
    char text[256];                     /* sp+0x18, the karnage label */
    long sel;

    PortOptionShift = PortFEExtraX * 0.25f;   /* port, see DrawOptionAsButton */

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);

    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();

    PortNavTab = 1;                     /* port: see PortNavTab */
    PortNavTabN = 0;
    PortNavTabSelf = 1;
    Touch_MMOptions = TouchAreaWH(0, 0, 0xc4, 0x44);
    sel = (Touch_MMOptions & 1) ? 6 : -1;

    Touch_MMPlay = TouchAreaWH(0, 0x5a, 0xed, 0x34);
    if (Touch_MMPlay & 1)
        sel = 7;

    Touch_MMHelp = TouchAreaWH(0, 0xa0, 0xd2, 0x32);
    if (Touch_MMHelp & 1)
        sel = 8;

    Touch_MMExtra = TouchAreaWH(0, 0xd2, 0xc4, 0x3c);
    if (Touch_MMExtra & 1)
        sel = 9;

    Touch_MMMore = TouchAreaWH(0, 0x11c, 0xa8, 0x32);
    if (Touch_MMMore & 1)
        sel = 0xa;
    PortNavTab = 0;

    if (FESlideOffset != 0.0f)
        DrawMainMenu(0, 0, 0, 0, 5);
    else if ((Touch_MMOptions >> 1) != 0)
        DrawMainMenu(2, 0, 0, 0, 5);
    else if ((Touch_MMPlay >> 1) != 0)
        DrawMainMenu(0, 1, 0, 0, 5);    /* the current page, pressed */
    else if ((Touch_MMHelp >> 1) != 0)
        DrawMainMenu(0, 0, 2, 0, 5);
    else if ((Touch_MMExtra >> 1) != 0)
        DrawMainMenu(0, 0, 0, 2, 5);
    else if ((Touch_MMMore >> 1) != 0)
        DrawMainMenu(0, 0, 0, 0, 2);
    else
        DrawMainMenu(0, 2, 0, 0, 5);    /* the current page, idle */

    limeDrawSprite((TEXTURE *)FENew1Texture,
                   FE_X(FESlideOffset * PLAY_SLIDE_SPAN + PLAY_PANEL_X),
                   FE_Y(-32.0f),
                   PortPanelW(FE_X(FESlideOffset * PLAY_SLIDE_SPAN + PLAY_PANEL_X)),
                   FE_H(384.0f),
                   0.5f, 0.0f, 0.5f, 0.75f, col);

    LastTouch_PlayArcade = Touch_PlayArcade;
    Touch_PlayArcade = DrawOptionAsButton(GameText(0xbf),
                                          FESlideOffset * PLAY_SLIDE_SPAN
                                              + PLAY_OPTION_X,
                                          PLAY_ROW0, PLAY_OPTION_SCALE,
                                          &mmfontcol[(LastTouch_PlayArcade + 1) * 4],
                                          FE_W(PLAY_OPTION_WIDTH));
    if (LastTouch_PlayArcade != 0 && Touch_PlayArcade == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 1;

    LastTouch_PlayMultiPlayer = Touch_PlayMultiPlayer;
    Touch_PlayMultiPlayer = DrawOptionAsButton(GameText(0xc0),
                                               FESlideOffset * PLAY_SLIDE_SPAN
                                                   + PLAY_OPTION_X,
                                               PLAY_ROW0 + PLAY_ROW_PITCH,
                                               PLAY_OPTION_SCALE,
                                               &mmfontcol[(LastTouch_PlayMultiPlayer + 1) * 4],
                                               FE_W(PLAY_OPTION_WIDTH));
    if (LastTouch_PlayMultiPlayer != 0 && Touch_PlayMultiPlayer == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 2;

    LastTouch_PlaySurvival = Touch_PlaySurvival;
    Touch_PlaySurvival = DrawOptionAsButton(GameText(0xc1),
                                            FESlideOffset * PLAY_SLIDE_SPAN
                                                + PLAY_OPTION_X,
                                            PLAY_ROW0 + 2 * PLAY_ROW_PITCH,
                                            PLAY_OPTION_SCALE,
                                            &mmfontcol[(LastTouch_PlaySurvival + 1) * 4],
                                            FE_W(PLAY_OPTION_WIDTH));
    if (LastTouch_PlaySurvival != 0 && Touch_PlaySurvival == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 3;

    LastTouch_PlaySK = Touch_PlaySK;
    usprintf(text, UC("%s %s"),
             GameTextNoHeader(0x11d), GameTextNoHeader(0x11e));
    Touch_PlaySK = DrawOptionAsButton(limeUC(text),
                                      FESlideOffset * PLAY_SLIDE_SPAN
                                          + PLAY_OPTION_X,
                                      PLAY_ROW0 + 3 * PLAY_ROW_PITCH,
                                      PLAY_OPTION_SCALE,
                                      &mmfontcol[(LastTouch_PlaySK + 1) * 4],
                                      FE_W(PLAY_OPTION_WIDTH));
    if (LastTouch_PlaySK != 0 && Touch_PlaySK == 0
        && limeTouchScreenX[0] == -1.0f)
        sel = 4;

    {                                   /* the iPad build's fifth option */
        LastTouch_PlayDuel = Touch_PlayDuel;
        Touch_PlayDuel = DrawOptionAsButton(GameText(0x3f0),
                                            FESlideOffset * PLAY_SLIDE_SPAN
                                                + PLAY_OPTION_X,
                                            PLAY_ROW0 + 4 * PLAY_ROW_PITCH,
                                            PLAY_OPTION_SCALE,
                                            &mmfontcol[(LastTouch_PlayDuel + 1) * 4],
                                            FE_W(PLAY_OPTION_WIDTH));
        if (LastTouch_PlayDuel != 0 && Touch_PlayDuel == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 5;
    }
    {                                   /* port: tag team */
        LastTouch_PlayTag = Touch_PlayTag;
        Touch_PlayTag = DrawOptionAsButton(PortUC("TAG TEAM"),
                                           FESlideOffset * PLAY_SLIDE_SPAN
                                               + PLAY_OPTION_X,
                                           PLAY_ROW0 + 5 * PLAY_ROW_PITCH,
                                           PLAY_OPTION_SCALE,
                                           &mmfontcol[(LastTouch_PlayTag + 1) * 4],
                                           FE_W(PLAY_OPTION_WIDTH));
        if (LastTouch_PlayTag != 0 && Touch_PlayTag == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 13;
    }
    {                                   /* port: simul */
        LastTouch_PlaySimul = Touch_PlaySimul;
        Touch_PlaySimul = DrawOptionAsButton(PortUC("SIMUL"),
                                             FESlideOffset * PLAY_SLIDE_SPAN
                                                 + PLAY_OPTION_X,
                                             PLAY_ROW0 + 6 * PLAY_ROW_PITCH,
                                             PLAY_OPTION_SCALE,
                                             &mmfontcol[(LastTouch_PlaySimul + 1) * 4],
                                             FE_W(PLAY_OPTION_WIDTH));
        if (LastTouch_PlaySimul != 0 && Touch_PlaySimul == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 14;
    }
    {                                   /* port: training */
        LastTouch_PlayTrain = Touch_PlayTrain;
        Touch_PlayTrain = DrawOptionAsButton(GameText(0xc2),
                                             FESlideOffset * PLAY_SLIDE_SPAN
                                                 + PLAY_OPTION_X,
                                             PLAY_ROW0 + 7 * PLAY_ROW_PITCH,
                                             PLAY_OPTION_SCALE,
                                             &mmfontcol[(LastTouch_PlayTrain + 1) * 4],
                                             FE_W(PLAY_OPTION_WIDTH));
        if (LastTouch_PlayTrain != 0 && Touch_PlayTrain == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 11;
    }
    {                                   /* port: online */
        LastTouch_PlayOnline = Touch_PlayOnline;
        Touch_PlayOnline = DrawOptionAsButton(PortOnlineTitle(),
                                              FESlideOffset * PLAY_SLIDE_SPAN
                                                  + PLAY_OPTION_X,
                                              PLAY_ROW0 + 8 * PLAY_ROW_PITCH,
                                              PLAY_OPTION_SCALE,
                                              &mmfontcol[(LastTouch_PlayOnline + 1) * 4],
                                              FE_W(PLAY_OPTION_WIDTH));
        if (LastTouch_PlayOnline != 0 && Touch_PlayOnline == 0
            && limeTouchScreenX[0] == -1.0f)
            sel = 12;
    }

    MaintainFESlide();

    if (FESlideOffset == 0.0f) {
        if (sel > 0 && Settings[3] != 0)
            limePlaySound(SFXHandle[PLAY_SFX_CLICK],
                          MusicVol[Settings[3]] / 100.0f, 1.0f, 0);

        if (sel >= 1 && sel <= 5)
            PortPractice = 0;           /* port: see PortPractice */
        if (sel > 0) {
            PortTag = sel == 13 || sel == 14;   /* port: TAG TEAM, logic/port_tag.h */
            PortSimul = sel == 14;      /* port: SIMUL, logic/port_simul.h */
        }
        if (sel == 13 || sel == 14) {
            PortPractice = 0;           /* port: 2 PLAYER, two fighters a side */
            tag_select_reset();
            GameMode = PLAY_MODE_TWOUP;
            PushFETaskDeferred(PLAY_TASK_START);
        } else if (sel == 11) {
            PortPractice = 1;           /* port: 2 PLAYER as training */
            GameMode = PLAY_MODE_TWOUP;
            PushFETaskDeferred(PLAY_TASK_START);
        } else if (sel == 12) {
            /* port: ONLINE, the session up before the screen, as
             * MULTIPLAYER does for the lobby */
            PortPractice = 0;
            GameMode = PLAY_MODE_ARCADE;
            PushFETaskDeferred(PORT_TASK_ONLINE);
            mpnet_set_lan_only(0);      /* port: EOS and the local network */
            startMP();
        } else if (sel == 1) {
            GameMode = PLAY_MODE_ARCADE;
            if (GameStarted != 0) {
                PushFETaskDeferred(PLAY_TASK_RESUME);
                EASDK_LogEvent(0xc35e, 15, "PLAY", 15, "ARCADE - RESUME GAME");
            } else {
                newGameFlag = sel;      /* 1, taken from the selection */
                PushFETaskDeferred(PLAY_TASK_START);
                EASDK_LogEvent(0xc35e, 15, "PLAY", 15, "ARCADE - NEW GAME");
                EASDK_LogEventEnumEnumString(0x7549, 15, DestinyNames[Destiny],
                                             15, getStageName(Destiny, Stage));
            }
        } else if (sel == 2) {
            GameMode           = PLAY_MODE_ARCADE;
            mpLobbyCurrentPage = 0;
            lobbyInfoFade      = 0;
            PushFETaskDeferred(PLAY_TASK_LOBBY);
            EASDK_LogEvent(0xc35e, 15, "PLAY", 15, "MULTIPLAYER");
            resetPeerNames();
            /* Port, not in the binary: the local network alone (mp_net.c) */
            mpnet_set_lan_only(1);
            startMP();                  /* the radio is up before the screen */
        } else if (sel == 3) {
            if (SurvivalStage != 0) {
                GameMode = PLAY_MODE_SURVIVAL;
                PushFETaskDeferred(PLAY_TASK_RESUME);
            } else {
                SurvivalHealth    = 100;
                GameMode          = PLAY_MODE_SURVIVAL;
                SurvivalStage     = 0;  /* already zero -- see the header */
                survivalWinStreak = 0;
                PushFETaskDeferred(PLAY_TASK_START);
                EASDK_LogEvent(0xc35e, 15, "PLAY", 15, "SURVIVAL");
            }
        } else if (sel == 4) {
            GameMode = PLAY_MODE_KARNAGE;
            PushFETaskDeferred(PLAY_TASK_START);
            EASDK_LogEvent(0xc35e, 15, "PLAY", 15, "KARNAGE");
        } else if (sel == 5) {
            /* UNREACHABLE -- see the header */
            GameMode = PLAY_MODE_TWOUP;
            PushFETaskDeferred(PLAY_TASK_START);
        } else if (sel == 6) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 5;
        } else if (sel == 7) {
            /* Play on Play: slide, but do not pop */
            FESlideDir      = 1;
            FESlideNextTask = -1;
        } else if (sel == 8) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 7;
        } else if (sel == 9) {
            PopFETask();
            FESlideDir      = 1;
            FESlideNextTask = 6;
        } else if (sel == 0xa) {
            puts("#########################\n"
                 "ENTERING STORE!\n"
                 "##########################");
            EASDK_LogEvent(0xc35d, 15, "MAIN MENU", 15, "MORE GAMES");
            EASDK_GetMoreGames(Language, 0);
        }
    }

    DrawTicker();
    achievementsDraw();

    PortOptionShift = 0.0f;
}


/* ------------------------------------------------------------ FE_Task_Endings
 *
 * armv7 0x000117cc, 2,300 bytes.  **Complete.**
 *
 * The endings viewer: the winner's portrait on the left, the ending text
 * crawling up the middle like a credit roll, and Next / Prev / Exit along the
 * bottom. Twenty-three pages, one an ending, and only the ones the player has
 * earned are reachable.
 *
 * ### It is `FE_Task_Bios` with a scroller bolted on
 *
 * The page turn is the same cosine slide -- `FE_WidthScale * -256` plus
 * `fabs(cos(progress * 3.1415)) * 256 * FE_WidthScale`, the same 254x253 sprite
 * at the same 0.01171875 / 0.992188 / 0.988281 UVs, the same swap-when-offscreen
 * at the halfway point, the same 0.01-a-frame step over `limeFPSScaleFactor`.
 * The three differences are the scroller, `EndingWrapDone`, and the fact that a
 * page has to be *earned* as well as exist.
 *
 * ### The text is wrapped once and then only scrolled
 *
 *      if (!EndingWrapDone) {
 *          CreateWrappedTextArrays(GameText(EndingsText[EndingsPage]), ...);
 *          EndingWrapDone = 1;
 *      }
 *
 * `FE_Task_Bios` re-wraps its body every single frame; this one caches it behind
 * a flag and re-wraps only when the page actually changes. Every place that can
 * change the page clears the flag: the entry search (but only if it had to
 * move), Next, Prev, Exit, and the mid-slide swap. That is five clear sites for
 * one flag, and it is why the search sets it from a local rather than writing it
 * unconditionally -- landing on a page that was already correct must not throw
 * the cached wrap away.
 *
 * ### The crawl runs on `*endingsOffsetY`, and resets when the block is spent
 *
 *      y = i * (FE_WidthScale * 16) + *endingsOffsetY + FE_WidthScale * 64
 *
 *      if (-(lines * pitch + top) < *endingsOffsetY)
 *          *endingsOffsetY += -0.5f / limeFPSScaleFactor;
 *      else
 *          *endingsOffsetY = FE_HeightScale * 240;
 *
 * -- half a pixel a frame upward until the last line has cleared the top, then
 * the offset snaps back to the bottom of the screen and the whole block crawls
 * again. Nothing ends it, so an ending loops for as long as the screen is up.
 *
 * ### A debug `printf` survived into retail, on the hot path
 *
 *      printf("limeFPSScaleFactor:%f\n", limeFPSScaleFactor);
 *
 * It sits in the scrolling arm, so it fires **every frame** the crawl is moving
 * -- not once, not on a state change. The string is at 0x000ff318 and the call
 * is a real `blx` to `_printf`. Transcribed as written.
 *
 * ### The fade is measured in `FE_HeightScale` while the layout is in width
 *
 *      fadeIn    = FE_HeightScale * 64
 *      fadeStart = screenHeight + FE_HeightScale * -40
 *      fadeEnd   = fadeStart + FE_HeightScale * -80
 *
 *      y < fadeIn      a = y / fadeIn        ramp in at the top
 *      y <= fadeEnd    a = 1
 *      otherwise       a = (fadeStart - y) / (FE_HeightScale * 80)
 *
 * and a negative result is clamped to zero on both ramps. The line pitch and the
 * top of the block are `FE_WidthScale` units, the fade thresholds are
 * `FE_HeightScale` units, so on a non-4:3 screen the text and the fade drift out
 * of step. The colour is a local `{1,1,1,1}` with all four components -- alpha
 * *and* rgb -- set to the ramp, so the text darkens as well as fades.
 *
 * ### Both searches skip unearned pages; only one of them skips absent ones
 *
 *      entry / Next    while (EndingsText[p] == -1 || EndingsGained[p] == 0)
 *      Prev            while (EndingsText[p] ==  1 || EndingsGained[p] == 0)
 *
 * `cmp r2, #1` at 0x00011e40, two bytes, against `cmp.w r3, #-1` at 0x0001184a
 * and 0x00011d68 -- the backward walk tests the wrong constant. It costs
 * nothing here: `EndingsText` is initialised to the twenty-three consecutive ids
 * 46..68, so neither -1 nor 1 ever appears among the pages the `% 23` can reach,
 * and both loops are governed entirely by `EndingsGained`. The -1 is not
 * pointless either -- the array is 26 entries wide (the character count, the
 * same as `BioText`) and its last three *are* -1; the modulo is what keeps them
 * out of reach.
 *
 * Nothing bounds either loop, so a save with no endings earned would hang. The
 * screen is only reachable from `FE_Task_Extras`, which counts them first.
 *
 * ### Next and Prev are hidden until a second ending exists
 *
 *      for (i = 0; i < 23; i++) if (EndingsGained[i]) n++;
 *      if (n > 1) { ...Next and Prev... }
 *
 * -- with one ending earned there is nowhere to page to, so both buttons and
 * both labels are skipped and Exit is the only control. (The compiler reused the
 * loop's byte counter for the buttons' y: it leaves the loop at 0x5c and is
 * turned into 0x130 by `adds r2, #0xd4`.)
 */

#define ENDINGS_PAGES        23
#define ENDINGS_SLIDE        256.0f
#define ENDINGS_HALF_PI      3.1415f     /* not pi -- as everywhere in this file */
#define ENDINGS_STEP         0.01f
#define ENDINGS_START        0.001f
#define ENDINGS_SWAP_AT      0.5f
#define ENDINGS_SCROLL       0.5f        /* pixels a frame, upward */
#define ENDINGS_LINE_PITCH   16.0f
#define ENDINGS_LINE_TOP     64.0f
#define ENDINGS_SPLIT_STRIDE 256
#define ENDINGS_RESET_Y      240.0f
#define ENDINGS_FADE_IN      64.0f
#define ENDINGS_FADE_TOP     40.0f
#define ENDINGS_FADE_SPAN    80.0f

extern long  EndingsPage;               /* 0x0010114c */
extern float currentEndingProgress;     /* 0x00101150 */
extern long  nextEndingsPage;           /* 0x00101154 */
extern long  EndingWrapDone;            /* 0x00101158 */
extern long  NumOfEndingsLines;         /* 0x0010115c */
extern char  EndingsSplitText[];        /* 0x00189d58, 256 bytes a line */

void FE_Task_Endings(void)
{
    float colour[4] = { 1.0f, 1.0f, 1.0f, 1.0f };   /* C.647 at 0x000ddf6c */
    long  wrapDone, p, i, n;
    float pitch, top;
    float x;

    /* ---- land on an ending that exists and has been earned ---- */
    wrapDone = EndingWrapDone;
    p        = EndingsPage;
    while (EndingsText[p] == -1 || EndingsGained[p] == 0) {
        p = (p + 1) % ENDINGS_PAGES;
        wrapDone = 0;                   /* only a real move drops the cache */
    }
    EndingWrapDone = wrapDone;
    EndingsPage    = p;

    limeDrawSprite((TEXTURE *)OrangeTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    /* ---- wrap once a page, not once a frame ---- */
    if (EndingWrapDone == 0) {
        CreateWrappedTextArrays(GameText(EndingsText[EndingsPage]),
                                EndingsSplitText, &NumOfEndingsLines,
                                limeScreenWidth / 2, &GameFont, FE_WidthScale);
        EndingWrapDone = 1;
    }

    /* ---- the portrait, slid by the page-turn cosine ---- */
    x = (float)((double)(FE_WidthScale * -ENDINGS_SLIDE)
                + fabs(cos((double)(currentEndingProgress * ENDINGS_HALF_PI)))
                  * 256.0 * (double)FE_WidthScale);

    limeDrawSprite((TEXTURE *)CharacterVSTexture[EndingsPage],
                   x,
                   (float)limeScreenHeight + FE_HeightScale * -253.0f,
                   FE_WidthScale * 254.0f,
                   FE_HeightScale * 253.0f,
                   0.0f, 0.01171875f, 0.9921875f, 0.98828125f, col);

    /* ---- the crawl ---- */
    pitch = FE_WidthScale * ENDINGS_LINE_PITCH;
    top   = FE_WidthScale * ENDINGS_LINE_TOP;

    for (i = 0; i < NumOfEndingsLines; i++) {
        float y = (float)i * pitch + *endingsOffsetY + top;
        float fadeIn    = FE_HeightScale * ENDINGS_FADE_IN;
        float fadeStart = (float)limeScreenHeight
                          + FE_HeightScale * -ENDINGS_FADE_TOP;
        float fadeEnd   = fadeStart + FE_HeightScale * -ENDINGS_FADE_SPAN;
        float a;

        if (y < fadeIn)
            a = y / fadeIn;
        else if (y <= fadeEnd)
            a = 1.0f;                   /* skips the clamp -- it cannot be < 0 */
        else
            a = (fadeStart - y) / (FE_HeightScale * ENDINGS_FADE_SPAN);

        if (a < 0.0f)
            a = 0.0f;

        colour[0] = a;                  /* rgb as well as alpha */
        colour[1] = a;
        colour[2] = a;
        colour[3] = a;

        limeDrawFONT(&GameFont,
                     limeUC(&EndingsSplitText[i * ENDINGS_SPLIT_STRIDE]),
                     (float)(limeScreenWidth / 2 - 0x20), y,
                     0, FE_WidthScale, colour);
    }

    /* ---- the character's name, sliding vertically on the same cosine ---- */
    limeDrawFONT(&GameFont, CharacterNames[EndingsPage],
                 (float)(limeScreenWidth / 4 - 0x20),
                 (float)((double)(FE_WidthScale * -32.0f)
                         + fabs(cos((double)(currentEndingProgress
                                             * ENDINGS_HALF_PI)))
                           * 64.0 * (double)FE_WidthScale),
                 1, FE_WidthScale, fontcol);

    /* ---- advance the crawl, or send it back to the bottom ---- */
    if (-((float)NumOfEndingsLines * pitch + top) < *endingsOffsetY) {
        *endingsOffsetY += -ENDINGS_SCROLL / limeFPSScaleFactor;
        printf("limeFPSScaleFactor:%f\n", limeFPSScaleFactor);   /* every frame */
    } else {
        *endingsOffsetY = FE_HeightScale * ENDINGS_RESET_Y;
    }

    /* ---- paging is only offered once there is somewhere to page to ---- */
    n = 0;
    for (i = 0; i < ENDINGS_PAGES; i++)
        if (EndingsGained[i] != 0)
            n++;

    /* Port, not in the binary: as the bios, with the on-screen controls
     * off. */
    if (PortHideControls) {
        int d = n > 1 ? PortMovesTurn() : 0;
        char line[600];

        if (d && currentEndingProgress == 0.0f) {
            EndingWrapDone = 0;
            p = EndingsPage;
            do
                p = (p + ENDINGS_PAGES + d) % ENDINGS_PAGES;
            while (EndingsText[p] == -1 || EndingsGained[p] == 0);
            nextEndingsPage       = p;
            currentEndingProgress = ENDINGS_START;
            *endingsOffsetY       = FE_HeightScale * ENDINGS_RESET_Y;
        }
        if (PortPagesExit()) {
            PopFETaskDeferred();
            currentEndingProgress = ENDINGS_START;
            EndingWrapDone        = 0;
        }
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
        goto turn;
    }

    if (n > 1) {
        /* ---- Next ---- */
        if (DrawButtonNew(&BUTTON_NEXT, 0x15f, 0x130,
                          currentEndingProgress == 0.0f)) {
            EndingWrapDone = 0;
            p = (EndingsPage + 1) % ENDINGS_PAGES;
            nextEndingsPage       = p;
            currentEndingProgress = ENDINGS_START;
            *endingsOffsetY       = FE_HeightScale * ENDINGS_RESET_Y;
            while (EndingsText[p] == -1 || EndingsGained[p] == 0)
                p = (p + 1) % ENDINGS_PAGES;
            nextEndingsPage = p;
        }

        limeDrawFONT(&GameFont, GameText(8),
                     FE_X(351.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

        /* ---- Prev ---- */
        if (DrawButtonNew(&BUTTON_PREV, 0x104, 0x130,
                          currentEndingProgress == 0.0f)) {
            EndingWrapDone = 0;
            p = EndingsPage - 1;
            nextEndingsPage = p;
            if (p < 0) {
                p = ENDINGS_PAGES - 1;
                nextEndingsPage = p;
            }
            currentEndingProgress = ENDINGS_START;
            *endingsOffsetY       = FE_HeightScale * ENDINGS_RESET_Y;

            /* `== 1`, not `== -1` -- see the header */
            while (EndingsText[p] == 1 || EndingsGained[p] == 0) {
                p--;
                if (p < 0)
                    p = ENDINGS_PAGES - 1;
            }
            nextEndingsPage = p;
        }

        limeDrawFONT(&GameFont, GameText(0x12),
                     FE_X(260.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    }

    /* ---- Exit ---- */
    if (DrawButtonNew(&BUTTON_EXIT, 0x1ba, 0x130, 1)) {
        PopFETaskDeferred();
        currentEndingProgress = ENDINGS_START;
        EndingWrapDone        = 0;
    }

    limeDrawFONT(&GameFont, GameText(9),
                 FE_X(442.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

turn:
    /* ---- advance the turn, and swap the page under the cover ---- */
    if (currentEndingProgress > 0.0f) {
        float was = currentEndingProgress;
        float now = was + ENDINGS_STEP / limeFPSScaleFactor;

        currentEndingProgress = now;

        if (was <= ENDINGS_SWAP_AT && now > ENDINGS_SWAP_AT) {
            EndingsPage    = nextEndingsPage;
            EndingWrapDone = 0;         /* the new page needs re-wrapping */
        }

        if (now > 1.0f)
            currentEndingProgress = 0.0f;
    }
}


/* ----------------------------------------------------------- FE_Task_VS_Screen
 *
 * armv7 0x00005b74, 2,324 bytes.  **Complete.**
 *
 * The versus screen: the two fighters' portraits slide in from opposite edges,
 * the VS badge sits between them, and once the fade starts the task hands over
 * to the match. It also carries a **debug opponent picker that shipped**.
 *
 * ### It initialises itself lazily, in the frame that needs it
 *
 *      if (VSAssetsLoaded == 0) FE_Task_VS_Screen_Init();
 *
 * -- and then falls straight through into the same frame, rather than returning
 * and drawing nothing. The jump lands back after the test, so the check is not
 * repeated.
 *
 * ### The slide is a countdown, not a tween
 *
 *      if (VSWait > 30)   VSScroll += -16 / limeFPSScaleFactor;
 *      if (VSScroll <= 0) VSScroll = 0;
 *      VSWait += 1 / limeFPSScaleFactor;
 *
 * `VSWait` counts frames at the frame-rate-corrected rate, so the portraits hold
 * off-screen for thirty frames and then close at sixteen units a frame until
 * they hit the clamp. Player one is drawn at `-FE_WidthScale * VSScroll` and
 * player two at `+FE_WidthScale * VSScroll` from the far edge, so they arrive
 * together. `VSWait` keeps counting after the slide is over and nothing resets
 * it here -- the reset is on the way out.
 *
 * ### Player two is drawn three different ways
 *
 *      Character2 == 24 or 25    the text "NO IMAGE", and no portrait at all
 *      Character2 == Character1  CharacterVSTexture2 -- the alternate palette
 *      otherwise                 CharacterVSTexture
 *
 * The mirror match is the reason `CharacterVSTexture2` exists, and the two boss
 * slots have no versus art. Every path draws with a `u` extent of **-1**, which
 * is what flips player two to face left.
 *
 * ### The right-hand portrait is positioned with the wrong scale
 *
 *      p1  x = 0                      - FE_WidthScale * VSScroll
 *      p2  x = limeScreenWidth        + FE_WidthScale * VSScroll
 *                                     + FE_HeightScale * -256
 *
 * and both are drawn `FE_WidthScale * 256` wide. Pulling the right edge back by
 * a **height**-scaled 256 while the sprite is a **width**-scaled 256 lines up
 * exactly on 480x320, where the two scales are equal, and drifts on anything
 * else. `vldr s6, [FE_WidthScale]` and `vldr s8, [FE_HeightScale]` at
 * 0x00005dba/0x00005dc2, and `s8` is what feeds the -256. Transcribed as
 * written; a widescreen port has to choose, and the answer is `FE_WidthScale`.
 *
 * ### The Play button is drawn and its answer thrown away
 *
 *      DrawButtonNew(&BUTTON_PLAY, 0xf0, 0x130, 1);
 *      r0 is overwritten by the next `movs r0, #0xa` -- GameText(10)
 *
 * The screen advances on a raw touch in the bottom-centre band, not on the
 * button, so the button is decoration over a much larger target:
 *
 *      x in [w/2 - 64*HS, w/2 + 64*HS]   y >= screenHeight - 128*HS
 *      -> FE_FadeAdd = -1/30, FadeMusicOut = 1
 *
 * ### The debug opponent picker shipped, and it is not behind a flag
 *
 *      SetupLockedCharacters();
 *      sprintf(str, "<--  Debug Opponent Select: %s    -->",
 *              CharacterNames[Character2]);
 *
 * drawn centred at the very top of the screen (`FE_HeightScale * 4`) **every
 * frame**, with the two arrows live: a release inside 64 units of either end of
 * that string, in the top `64 * FE_HeightScale` of the screen, steps
 * `Character2` to the previous or next entry with `CharacterAvailable[] != 0`
 * and writes `Character2Override` as well. The string is measured with
 * `limeGetStringWidth` so the targets follow the translated text.
 *
 * The two hit tests are not quite each other's mirror:
 *
 *      "<--"   x in [left - 16*WS, left + 64*WS]    y <= 64*HS
 *      "-->"   x in [right - 64*WS, right + 16*WS]  y <  64*HS
 *
 * -- `bhi` against `bpl`, one instruction apart in intent. Both are also checked
 * in the same frame, so a touch cannot hit both but is tested against both.
 *
 * ### Leaving: four things, in this order, and only when the fade is settled
 *
 *      if (FE_FadeAdd != 0 || FE_Fade != 0) return;
 *      CurrentTask = 4; PopFETask();
 *      if (GameMode == 2) PopAllFETasksDeferred(0);
 *      preprocessPreloadKode(); VSWait = 0; Write_SaveData();
 *      if (GameMode == 0) EASDK_LogEventEnumEnumString(0x7555, 15, ...);
 *
 * `GameMode == 2` is training, which unwinds the whole front-end stack instead
 * of popping one task. The analytics event fires only for mode 0, the arcade
 * tower, and carries the difficulty and the player's character -- the same
 * `(0x…, 15, DestinyNames[Destiny], 15, name)` shape `Blood.c` logs finishers
 * with.
 */

#define VS_HOLD_FRAMES  30.0f
#define VS_SLIDE_RATE   16.0f
#define VS_PORTRAIT     256.0f
#define VS_FADE_STEP    -0.033333335f   /* -1/30 */
#define VS_BOSS_FIRST   24              /* 24 and 25 have no versus art */
#define VS_ARROW_NEAR   16.0f
#define VS_ARROW_FAR    64.0f
#define VS_ARROW_BAND   64.0f           /* top strip the arrows answer in */
#define VS_START_BAND   64.0f
#define VS_START_TOP    128.0f
#define VS_LOG_MATCH    0x7555
/* port: the portraits sampled two texels in from their sides: drawn as
 * 0..1 (or 0..-1, mirrored) the filter took the far side's column round
 * too, a thin line at the mirrored one's edge (Mary, 0.4.10) */
#define VS_EDGE         (2.0f / 256.0f)
#define VS_PORT_SHOW    150.0f          /* port: the frames the pair holds */

extern long  FadeMusicOut;              /* 0x0010dee8 */

void preprocessPreloadKode(void);
int  sprintf(char *buf, const char *fmt, ...);

void FE_Task_VS_Screen(void)
{
    float w, cx, edge;
    long  p;

    if (VSAssetsLoaded == 0)
        FE_Task_VS_Screen_Init();       /* and carry on into this same frame */

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeDrawSprite((TEXTURE *)VSTexture,
                   ((float)limeScreenWidth + FE_WidthScale * -64.0f) * 0.5f,
                   FE_HeightScale * 80.0f,
                   FE_WidthScale * 64.0f,
                   FE_HeightScale * 128.0f,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + FE_WidthScale * -128.0f),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    limeEnableAlphaBlending_Basic();

    /* ---- player one, sliding in from the left ---- */
    /* (port: the colour picker's colour 1..6, or an added outfit's art) */
    limeDrawSprite((TEXTURE *)pal_sheet_of(0, PortPaletteOf(0, Character1, Character2), Character1,
                                           CharacterVSTexture[Character1],
                                           CharacterVSTexture2[Character1], 1),
                   0.0f - FE_WidthScale * VSScroll,
                   (float)limeScreenHeight + FE_HeightScale * -VS_PORTRAIT,
                   FE_WidthScale * VS_PORTRAIT,
                   FE_HeightScale * VS_PORTRAIT,
                   VS_EDGE, 0.0f, 1.0f - 2.0f * VS_EDGE, 1.0f, col);

    /* ---- player two, mirrored, from the right ---- */
    if ((unsigned long)(Character2 - VS_BOSS_FIRST) <= 1) {  /* 24 or 25 */
        limeDrawFONT(&GameFont, "NO IMAGE",
                     (float)(limeScreenWidth - 8),
                     (float)(limeScreenHeight / 2),
                     2, FE_WidthScale, fontcol);
    } else {
        void *portrait = (Character2 == Character1)
                         ? CharacterVSTexture2[Character2]   /* mirror match */
                         : CharacterVSTexture[Character2];

        /* Port, not in the binary: the colour picker's choice. With
         * nothing picked it is the rule above. */
        portrait = pal_sheet_of(1, PortPaletteOf(1, Character1, Character2), Character2,
                                CharacterVSTexture[Character2], CharacterVSTexture2[Character2], 1);

        limeDrawSprite((TEXTURE *)portrait,
                       (float)limeScreenWidth
                       + FE_WidthScale * VSScroll
                       + FE_HeightScale * -VS_PORTRAIT,  /* height-scaled -- see
                                                          * the header */
                       (float)limeScreenHeight + FE_HeightScale * -VS_PORTRAIT,
                       FE_WidthScale * VS_PORTRAIT,
                       FE_HeightScale * VS_PORTRAIT,
                       1.0f - VS_EDGE, 0.0f, -(1.0f - 2.0f * VS_EDGE), 1.0f, col);      /* u extent -1 */
    }

    /* ---- the slide ---- */
    if (VSWait > VS_HOLD_FRAMES)
        VSScroll += -VS_SLIDE_RATE / limeFPSScaleFactor;

    if (VSScroll <= 0.0f)
        VSScroll = 0.0f;

    VSWait += 1.0f / limeFPSScaleFactor;

    DrawButtonNew(&BUTTON_PLAY, 0xf0, 0x130, 1);   /* answer discarded */

    limeDrawFONT(&GameFont, GameText(0xa),
                 FE_X(240.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    /* ---- a release in the bottom-centre band starts the match ---- */
    if (limeLastTouchScreenX[0] == -1.0f) {
        cx = (float)(limeScreenWidth / 2);

        if (limeTouchScreenX[0] >= cx + FE_HeightScale * -VS_START_BAND
            && limeTouchScreenX[0] <= cx + FE_HeightScale * VS_START_BAND
            && limeTouchScreenY[0] >= (float)limeScreenHeight
                                    + FE_HeightScale * -VS_START_TOP) {
            FE_FadeAdd   = VS_FADE_STEP;
            FadeMusicOut = 1;
        }
    }

    /* ---- the debug opponent picker, drawn unconditionally ---- */
    SetupLockedCharacters();

    sprintf(strBuf, "<--  Debug Opponent Select: %s    -->",
            CharacterNames[Character2]);

    limeDrawFONT(&GameFont, strBuf,
                 (float)(limeScreenWidth / 2),
                 FE_HeightScale * 4.0f,
                 1, FE_WidthScale, fontcol);

    w = limeGetStringWidth(&GameFont, strBuf) * FE_WidthScale;

    if (limeLastTouchScreenX[0] == -1.0f) {
        cx = (float)(limeScreenWidth / 2);

        /* "<--" : back to the previous available character */
        edge = cx + w * -0.5f;
        if (limeTouchScreenX[0] >= edge + FE_WidthScale * -VS_ARROW_NEAR
            && limeTouchScreenX[0] <= edge + FE_WidthScale * VS_ARROW_FAR
            && limeTouchScreenY[0] <= FE_HeightScale * VS_ARROW_BAND) {

            Character2 = Character2 - 1;
            if (Character2 < 0)
                Character2 = CHARACTER_SLOTS - 1;

            p = Character2;
            while (CharacterAvailable[p] == 0) {
                p--;
                if (p < 0)
                    p = CHARACTER_SLOTS - 1;
            }
            Character2         = p;
            Character2Override = p;
        }

        /* "-->" : on to the next one. `<` here where the other arm has `<=` */
        edge = cx + w * 0.5f;
        if (limeTouchScreenX[0] <= edge + FE_WidthScale * VS_ARROW_NEAR
            && limeTouchScreenX[0] >= edge + FE_WidthScale * -VS_ARROW_FAR
            && limeTouchScreenY[0] < FE_HeightScale * VS_ARROW_BAND) {

            p = (Character2 + 1) % CHARACTER_SLOTS;
            Character2 = p;

            if (CharacterAvailable[p] == 0) {
                do {
                    p = (p + 1) % CHARACTER_SLOTS;
                } while (CharacterAvailable[p] == 0);
                Character2 = p;
            }
            Character2Override = p;
        }
    }

    /* ---- leaving, once the fade has settled ---- */
    if (FE_FadeAdd != 0.0f || FE_Fade != 0.0f)
        return;

    CurrentTask = 4;
    PopFETask();

    if (GameMode == 2)                  /* training unwinds the whole stack */
        PopAllFETasksDeferred(0);

    preprocessPreloadKode();
    VSWait = 0.0f;
    Write_SaveData();

    if (GameMode == 0)
        EASDK_LogEventEnumEnumString(VS_LOG_MATCH, 15,
                                     DestinyNames[Destiny], 15,
                                     CharacterNames[Character1]);
}

/* Port, not in the binary: the local versus' and training's VERSUS screen
 * (Mary, 0.4.10; issue #224) -- FE_Task_VS_Screen's picture, each fighter
 * in the colour and outfit he fights in, after STAGE SELECT and before the
 * fight loads (Task_GameInit). The front end is gone by then, but its
 * pictures stay loaded (draw_gl.c keeps every texture), and its fade is
 * drawn here. START, or the pair held a while, goes on. 1 while shown. */
int PortFightPalette(int side, long c1, long c2);   /* below */

/* The announcer says each fighter's name, as the select screen does: the
 * binary's VS screens play no sound of their own and the game has no
 * "versus" voice (Mary: the screen wanted sound). These are the select
 * screen's voices (FELoad_LoadABit 28..39), loaded once for this. */
long limeLoadSound(const char *name);
static long g_vs_voice[4];
static int  g_vs_voices;

static void vs_announce(long ch)
{
    static const char *const name[26] = {
        "Skkano", "Sksonya", "Skjax", "Sknitwlf", "Sksubz", "Skstrkr2", "Sksindel",
        "Sksector", "Skcyrax", "Skknglao", "Skcabal", "Sksheeva", "Skshang", "Skliukng",
        "Sksmoke", "Kitana", "Jade", "Malena", "Scorpion", "Reptile", "Skermac",
        "Sksubz", "Sksmoke", NULL, "Skmotaro", NULL,
    };
    long h;

    if (Settings[3] == 0 || (ch >= -1 && (ch < 0 || ch >= 26 || !name[ch])) || ch < -3)
        return;
    /* loaded for this screen and let go when it ends (vs_quiet): a slot
     * kept would be another sound's once the front end loads again */
    h = limeLoadSound(ch == -2 ? "Skversus" : ch == -3 ? "Vsfx" : name[ch]);
    if (h < 0)
        return;
    if (g_vs_voices < 4)
        g_vs_voice[g_vs_voices++] = h;
    limePlaySound(h, MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
}

static void vs_quiet(void)
{
    int i;

    for (i = 0; i < g_vs_voices; i++)
        limeDeleteSound(g_vs_voice[i]);
    g_vs_voices = 0;
}

int PortVsGate(void)
{
    static float fade;
    static int out, said;
    void *pic;
    float k = 1.0f / (30.0f * limeFPSScaleFactor);

    if (!PortVsOn) {
        if (!PortVsPending || GameMode != 6) {
            PortVsPending = 0;
            return 0;
        }
        PortVsPending = 0;
        PortVsOn = 1;
        printf("versus screen: %ld vs %ld, colours %d and %d\n", (long)Character1, (long)Character2,
               PortFightPalette(0, Character1, Character2), PortFightPalette(1, Character1, Character2));
        VSWait = 0.0f;
        VSScroll = 256.0f;
        fade = 0.0f;
        out = 0;
        said = 0;
        /* the select screen's tune stops as the stage is picked and the
         * VS screen comes up (Mary, 0.5.0); the fight's tune at full */
        if (Settings[2] != 0) {
            limeStopTune();
            limeSetTuneVol((long)MusicVol[Settings[2]]);
        }
    }

    /* the screen's effect as it comes up (res/audio/Vsfx.wav), then
     * "versus" (res/audio/Skversus.wav) as the two slide in. The game has
     * neither: a mod's, or a player's own files; silent without them. The
     * fighters' names are no longer said (Mary) */
    if (said == 0 && VSWait > 20.0f) {
        vs_announce(-3);
        said = 1;
    } else if (said == 1 && VSWait > VS_HOLD_FRAMES + 15.0f) {
        vs_announce(-2);
        said = 2;
    }

    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);
    limeDrawSprite((TEXTURE *)VSTexture,
                   ((float)limeScreenWidth + FE_WidthScale * -64.0f) * 0.5f,
                   FE_HeightScale * 80.0f, FE_WidthScale * 64.0f, FE_HeightScale * 128.0f,
                   0.0f, 0.0f, 1.0f, 1.0f, col);
    limeEnableAlphaBlending_Additive();
    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80, 0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim, 0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);
    DrawAnimAsSprite((long)((float)limeScreenWidth + FE_WidthScale * -128.0f), 0,
                     FE_WidthScale, 0x80, 0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim, 1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);
    limeEnableAlphaBlending_Basic();

    /* Port, not in the binary: TAG TEAM, each side's partner behind its
     * point fighter -- smaller, nearer the middle, a little darker -- so
     * the screen shows both of a team */
    if (PortTag) {
        int side;
        for (side = 0; side < 2; side++) {
            long c = PortTagTeam[side][1];
            float w = VS_PORTRAIT * 0.78f;
            float x = side == 0 ? 0.0f - FE_WidthScale * VSScroll + FE_WidthScale * VS_PORTRAIT * 0.52f
                                : (float)limeScreenWidth + FE_WidthScale * VSScroll
                                  - FE_WidthScale * (VS_PORTRAIT * 0.52f + w);
            static const float dim[4] = { 0.62f, 0.62f, 0.62f, 1.0f };
            if (c < 0 || c >= VS_BOSS_FIRST)
                continue;
            limeDrawSprite((TEXTURE *)CharacterVSTexture[c], x,
                           (float)limeScreenHeight + FE_HeightScale * -(w * 0.86f),   /* lower: clear of VS */
                           FE_WidthScale * w, FE_HeightScale * w,
                           side == 0 ? VS_EDGE : 1.0f - VS_EDGE, 0.0f,
                           side == 0 ? 1.0f - 2.0f * VS_EDGE : -(1.0f - 2.0f * VS_EDGE), 1.0f, dim);
        }
    }

    if (Character1 >= 0 && Character1 < 26) {
        pic = pal_sheet_of(0, PortFightPalette(0, Character1, Character2), Character1,
                           CharacterVSTexture[Character1], CharacterVSTexture2[Character1], 1);
        limeDrawSprite((TEXTURE *)pic, 0.0f - FE_WidthScale * VSScroll,
                       (float)limeScreenHeight + FE_HeightScale * -VS_PORTRAIT,
                       FE_WidthScale * VS_PORTRAIT, FE_HeightScale * VS_PORTRAIT,
                       VS_EDGE, 0.0f, 1.0f - 2.0f * VS_EDGE, 1.0f, col);
    }
    if (Character2 >= 0 && Character2 < VS_BOSS_FIRST) {
        pic = pal_sheet_of(1, PortFightPalette(1, Character1, Character2), Character2,
                           CharacterVSTexture[Character2], CharacterVSTexture2[Character2], 1);
        limeDrawSprite((TEXTURE *)pic,
                       (float)limeScreenWidth + FE_WidthScale * VSScroll
                       + FE_WidthScale * -VS_PORTRAIT,
                       (float)limeScreenHeight + FE_HeightScale * -VS_PORTRAIT,
                       FE_WidthScale * VS_PORTRAIT, FE_HeightScale * VS_PORTRAIT,
                       1.0f - VS_EDGE, 0.0f, -(1.0f - 2.0f * VS_EDGE), 1.0f, col);       /* mirrored */
    }

    if (VSWait > VS_HOLD_FRAMES)
        VSScroll += -VS_SLIDE_RATE / limeFPSScaleFactor;
    if (VSScroll <= 0.0f)
        VSScroll = 0.0f;
    VSWait += 1.0f / limeFPSScaleFactor;

    if (!out && fade >= 1.0f
        && (PortStartPress() || VSWait > VS_HOLD_FRAMES + VS_PORT_SHOW))
        out = 1;
    fade += out ? -k : k;
    if (fade > 1.0f)
        fade = 1.0f;
    if (fade < 1.0f)
        limeFillRect(0.0f, 0.0f, (float)limeScreenWidth, (float)limeScreenHeight,
                     0.0f, 0.0f, 0.0f, fade < 0.0f ? 1.0f : 1.0f - fade);
    if (out && fade <= 0.0f) {
        vs_quiet();
        PortVsOn = 0;
        VSWait = 0.0f;
        return 0;
    }
    return 1;
}


/* ------------------------------------------------------------ FE_Task_Treasure
 *
 * armv7 0x000069fc, 2,376 bytes.  **Complete.**
 *
 * The treasures screen: ten tiles in a row across the middle, drawn out of one
 * 256x128 atlas, each at one of four brightnesses depending on whether it has
 * been earned and whether it can be played. Tapping an earned, playable tile
 * starts it.
 *
 * ### Ten tiles, five to an atlas row, laid out by a running x
 *
 *      cell  u = (i % 5) * 0.1875     uw = 0.1875     ( 48 / 256 )
 *            v = (i / 5) * 0.375      vh = 0.375      ( 48 / 128 )
 *      draw  x = FE_WidthScale  * (i * 48)
 *            y = FE_HeightScale * 140            48 x 48, both scales
 *
 * The x is carried in a register and advanced by 48 at the bottom of every
 * iteration, drawn tiles and skipped ones alike, so it is exactly `i * 48` and
 * the row never closes up. Ten tiles at 48 is 480 -- the full 4:3 width, edge to
 * edge, with no margin.
 *
 * ### Four colours, and index 0, 2 and 3 are always dimmed
 *
 *                              earned          not earned
 *      i == 0, 2 or 3          semicol         semidarkcol
 *      everything else         col             darkcol
 *
 * -- and the same three indices are the ones the touch test never reaches, so
 * the half-bright pair marks "this one is not yours to play". Index 3 is
 * special-cased twice over: it skips the touch test through its own branch at
 * 0x000072ee rather than through the `i != 0 && i != 2` guard the others use.
 *
 * ### The tap: a band, then the tile
 *
 *      release (limeLastTouchScreenX == -1)
 *      y in [124 * FE_HeightScale, 204 * FE_HeightScale]
 *      x in [i * 48 * FE_WidthScale, (i + 1) * 48 * FE_WidthScale]
 *
 * The vertical band is 80 units tall against a row of 48 drawn at 140, so it
 * reaches 16 above the tiles and 16 below them. Horizontally the target is the
 * tile exactly. A hit sets `selected = i + 1` -- one-based, so 0 means nothing
 * was tapped -- and kicks the tile's particle off at 0.001.
 *
 * ### The particle is the tile again, expanding and fading
 *
 *      t += 0.05 / limeFPSScaleFactor;  if (t >= 1) t = 0;
 *
 *      x = (i*48 - 24t) * FE_WidthScale     w = (1 + t) * 48 * FE_WidthScale
 *      y = (140    - 24t) * FE_HeightScale  h = (1 + t) * 48 * FE_HeightScale
 *      colour = { 1, 1, 1, 1 - t }
 *
 * -- the same cell of the same atlas, growing from 48 to 96 about its centre
 * (the -24 is half the growth) and fading out over twenty frames. `t` is per
 * tile, in `KodeSelectorParticle[10]`, and it is *floats* there: the array is
 * only ever written `= 0` elsewhere, which is why it looked like an `int` array
 * until this function read one.
 *
 * ### What a selection does depends on which tile
 *
 *      1, 3, 4        nothing -- fall through to the common tail
 *      5              GameMode = 5, TreasurePlayed = 5, start the fade out
 *      2, 6, 7, 8, 9, 10
 *                     GameMode = 5, TreasurePlayed = n,
 *                     PushFETaskDeferred(0x1b),
 *                     endurancerand1 = limeRand() & 3,
 *                     endurancerand2 = limeRand() & 7
 *
 * Tiles 1, 3 and 4 are reachable -- 1 and 4 are not in the dimmed set -- and
 * answer to nothing. The two `limeRand()` draws are what pick which endurance
 * line-up `SetupEnduranceTreasure` will build, and they are rolled here rather
 * than there.
 *
 * ### The heading counts, the tail resets the stack
 *
 *      shown == 0   GameText(0x3f5)      "no treasures yet"
 *      otherwise    GameText(0x63)
 *
 * `shown` counts only the tiles that ran the touch test -- earned, and not one
 * of 0, 2 or 3 -- so the heading answers "have you anything playable", not "have
 * you anything".
 *
 * On the way out, once both `FE_FadeAdd` and `FE_Fade` have settled, the whole
 * front-end stack is reset (`FE_TaskStackPointer = 0`, `FE_CurrentTask = 0`) and
 * a `TreasurePlayed` of 5 additionally sets `CurrentTask = 4`, handing over to
 * the match. Every other treasure goes back to task 0.
 */

#define TREASURE_TILES     10
#define TREASURE_ATLAS_COL 5
#define TREASURE_CELL      48
#define TREASURE_ROW_Y     140.0f
#define TREASURE_BAND_TOP  124.0f
#define TREASURE_BAND_BOT  204.0f
#define TREASURE_U         0.1875f      /* 48 / 256 */
#define TREASURE_V         0.375f       /* 48 / 128 */
#define TREASURE_PART_STEP 0.05
#define TREASURE_PART_ON   0.001f
#define TREASURE_PART_MOVE 24.0f
#define TREASURE_FADE_STEP -0.033333335f

extern float  semicol[4];               /* 0x0014fa30, RGBA */
extern float  semidarkcol[4];           /* 0x0014fa40, RGBA */
extern long   TreasurePlayed;           /* 0x000ff8bc */
extern long  *endurancerand1;           /* pointer slot -> 0x0014e218 */
extern long  *endurancerand2;           /* pointer slot -> 0x0014e21c */

void FE_Task_Treasure(void)
{
    long  i, x, shown = 0, selected = 0;

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + FE_WidthScale * -128.0f),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    limeEnableAlphaBlending_Basic();

    for (i = 0, x = 0; i < TREASURE_TILES; i++, x += TREASURE_CELL) {
        long         gained = TreasureGained[i];
        long         dimmed = (i == 0 || i == 2 || i == 3);
        const float *colour;
        float        u, v, t;

        /* ---- the tap, for the tiles that answer to one ---- */
        if (i != 0 && i != 2 && i != 3 && gained != 0) {
            shown++;

            /* port: the pad's highlight, as FE_Task_Select_Treasure's */
            PortNavTarget(FE_XC + FE_WidthScale * (float)(x + 2),
                          FE_HeightScale * (TREASURE_ROW_Y + 6.0f),
                          FE_WidthScale * 44.0f,
                          FE_HeightScale * 36.0f, 4);

            if (limeLastTouchScreenX[0] == -1.0f
                && limeTouchScreenY[0] >= FE_HeightScale * TREASURE_BAND_TOP
                && limeTouchScreenY[0] <= FE_HeightScale * TREASURE_BAND_BOT
                && limeTouchScreenX[0] >= FE_XC + FE_WidthScale * (float)x
                && limeTouchScreenX[0] <= FE_XC + FE_WidthScale
                                        * (float)(x + TREASURE_CELL)) {
                selected = i + 1;                   /* one-based */
                KodeSelectorParticle[i] = TREASURE_PART_ON;
            }
        }

        /* ---- advance this tile's particle ---- */
        if (KodeSelectorParticle[i] != 0.0f) {
            KodeSelectorParticle[i] =
                (float)((double)KodeSelectorParticle[i]
                        + TREASURE_PART_STEP / (double)limeFPSScaleFactor);

            if (KodeSelectorParticle[i] >= 1.0f)
                KodeSelectorParticle[i] = 0.0f;
        }

        /* ---- the tile ---- */
        u = (float)((double)((i % TREASURE_ATLAS_COL) * TREASURE_CELL)
                    * 0.00390625);      /* / 256 */
        v = (float)((double)((i / TREASURE_ATLAS_COL) * TREASURE_CELL)
                    * 0.0078125);       /* / 128 */

        if (dimmed)
            colour = (gained == 1) ? semicol : semidarkcol;
        else
            colour = (gained == 1) ? col : darkcol;

        limeDrawSprite((TEXTURE *)KodesTexture,
                       FE_XC + FE_WidthScale * (float)x,
                       FE_HeightScale * TREASURE_ROW_Y,
                       FE_WidthScale * (float)TREASURE_CELL,
                       FE_HeightScale * (float)TREASURE_CELL,
                       u, v, TREASURE_U, TREASURE_V, colour);

        /* ---- and the same cell again, expanding out of it ---- */
        t = KodeSelectorParticle[i];

        if (t != 0.0f) {
            float part[4] = { 1.0f, 1.0f, 1.0f, 1.0f };   /* C.769 0x000ddf3c */

            part[3] = 1.0f - t;

            limeDrawSprite((TEXTURE *)KodesTexture,
                           FE_XC + ((float)x - TREASURE_PART_MOVE * t) * FE_WidthScale,
                           (TREASURE_ROW_Y - TREASURE_PART_MOVE * t)
                           * FE_HeightScale,
                           FE_WidthScale
                           * ((t + 1.0f) * (float)TREASURE_CELL),
                           FE_HeightScale
                           * ((t + 1.0f) * (float)TREASURE_CELL),
                           u, v, TREASURE_U, TREASURE_V, part);
        }
    }

    /* ---- the heading answers "anything playable", not "anything" ---- */
    limeDrawFONT(&GameFont, GameText(shown != 0 ? 0x63 : 0x3f5),
                 (float)(limeScreenWidth / 2),
                 FE_Y(200.0f), 1, FE_WidthScale, fontcol);

    if (DrawButtonNew(&BUTTON_BACK, 0xf0, 0x130, 1))
        PopFETaskDeferred();

    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(240.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    /* ---- what the selection starts ---- */
    if (selected == 5) {
        GameMode       = selected;
        TreasurePlayed = selected;
        FE_FadeAdd     = TREASURE_FADE_STEP;
        FadeMusicOut   = 1;
        return;
    }

    if (selected != 0 && selected != 1 && selected != 3 && selected != 4) {
        GameMode       = 5;
        TreasurePlayed = selected;
        PushFETaskDeferred(0x1b);
        *endurancerand1 = limeRand() & 3;
        *endurancerand2 = limeRand() & 7;
    }

    /* ---- and the common tail ---- */
    if (FE_FadeAdd != 0.0f || FE_Fade != 0.0f)
        return;

    FE_TaskStackPointer = 0;
    FE_CurrentTask      = 0;

    if (TreasurePlayed == 5)
        CurrentTask = 4;
}


/* ---------------------------------------------------------- FE_Task_Enter_Kode
 *
 * armv7 0x0000f4a4, 2,840 bytes.  **Complete.**
 *
 * The Kombat Kode screen: ten digit wheels in a row, a countdown, and three
 * kodes that unlock three characters. It is `FE_Task_Treasure`'s tile row with a
 * different payload -- same atlas, same 48-unit pitch, same particle, same touch
 * band -- so the two were plainly written from one another.
 *
 * ### Ten wheels, each cycling 0..9
 *
 *      KodeSelector[i] = (KodeSelector[i] + 1) % 10;
 *      KodeSelectorParticle[i] = 0.001f;
 *
 * on a release inside the tile, and the *digit* is what indexes the atlas:
 * `u = (n % 5) * 0.1875`, `v = (n / 5) * 0.375` out of the same 256x128
 * `KodesTexture` -- five glyphs across, two down, exactly ten. The whole row is
 * frozen once `KodeSuccess` is set: the touch test is skipped wholesale.
 *
 * ### The three kodes
 *
 *      1 2 3 4 4 4 4 3 2 1   KodeSuccess = 2   ErmacUnlocked = 1
 *      2 2 2 6 4 2 2 2 6 4   KodeSuccess = 1   MileenaUnlocked = 1
 *      8 1 8 3 5 8 1 8 3 5   KodeSuccess = 3   ClassicSubZeroUnlocked = 1
 *
 * Each is a chain of ten `cmp`/`bne`, and the compiler reused the digits it had
 * just compared as the constants it stores -- `KodeSuccess = 2` for the first
 * kode is literally `KodeSelector[8]`, and `ErmacUnlocked = 1` is
 * `KodeSelector[9]`. The dispatch keys on `KodeSelector[0]` (2, then 1, then 8
 * paired with a 1 in slot one), so one wrong digit early abandons the whole
 * chain rather than falling through to the next kode.
 *
 * `KodeSuccess` then doubles as the message id: 1, 2 and 3 select `GameText`
 * 0x5f, 0x60 and 0x61.
 *
 * ### The message blinks on the low nibble of the frame counter
 *
 *      if (((long)GameCounter & 0xf) <= 7) ...draw the message...
 *
 * -- eight frames on, eight frames off, straight off the free-running counter.
 *
 * ### The countdown runs at -1/60 a frame and the display is off by one
 *
 *      KodeTime += -0.0166666 / limeFPSScaleFactor;
 *      sprintf(str, "%d", (long)KodeTime + 1);
 *
 * The `+ 1` is what stops the last second reading "0" for a whole second: the
 * truncation would show 0 from 0.999 down. When `KodeTime` is exactly 0 the
 * display is the literal string `"0"` from a separate branch, not the formatted
 * one -- the only place in this function that draws a string constant.
 *
 * ### Running out logs the failure exactly once
 *
 *      if (KodeTime <= 0) {
 *          if (KodeEntered == 0) {
 *              KodeEntered = 1;
 *              EASDK_LogEventEnumEnumString(0x3f6, 15, "Unsuccessful", 0, NULL);
 *          }
 *          KodeTime = 0;
 *          if (FE_FadeAdd == 0) ...back to the tower...
 *      }
 *
 * `KodeEntered` is the same latch the three success paths test, so the analytics
 * event fires once per visit whichever way it ends. And the kode comparisons run
 * **after** this block, on the same frame the timer expired -- a kode completed
 * on the last frame still counts.
 *
 * ### Leaving is a corner, not a button
 *
 *      limeTouchScreenX >= screenWidth  - 64 * FE_WidthScale
 *      limeTouchScreenY >= screenHeight - 64 * FE_HeightScale
 *
 * -- a 64x64 target in the bottom-right with `GameText(0xb)` drawn over it at
 * `464, 296` in the two scales. Both that and the timeout run the same five
 * steps: `PopAllFETasksDeferred(0)`, `GameStarted = 0`, `PopulateTower()`,
 * `Destiny = -1`, `Stage = 0`, `Write_SaveData()`.
 */

#define KODE_WHEELS       10
#define KODE_DIGITS       10
#define KODE_ATLAS_COL    5
#define KODE_CELL         48
#define KODE_ROW_Y        140.0f
#define KODE_BAND_TOP     124.0f
#define KODE_BAND_BOT     204.0f
#define KODE_U            0.1875f
#define KODE_V            0.375f
#define KODE_PART_STEP    0.05
#define KODE_PART_ON      0.001f
#define KODE_PART_MOVE    24.0f
#define KODE_TICK         -0.016666666666666666   /* -1/60 a frame */
#define KODE_BLINK        0xf
#define KODE_CORNER       64.0f
#define KODE_LOG_EVENT    0x3f6

extern long KodeEntered;                /* 0x000ff820 */
extern long MileenaUnlocked;            /* 0x000ff978 */
extern long ClassicSubZeroUnlocked;     /* 0x000ff970 */

void FE_Task_Enter_Kode(void)
{
    long i, x;

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    for (i = 0, x = 0; i < KODE_WHEELS; i++, x += KODE_CELL) {
        long  n;
        float u, v, t;

        /* ---- a release on a wheel steps its digit ---- */
        if (KodeSuccess == 0
            && limeLastTouchScreenX[0] == -1.0f
            && limeTouchScreenY[0] >= FE_HeightScale * KODE_BAND_TOP
            && limeTouchScreenY[0] <= FE_HeightScale * KODE_BAND_BOT
            && limeTouchScreenX[0] >= FE_XC + FE_WidthScale * (float)x
            && limeTouchScreenX[0] <= FE_XC + FE_WidthScale * (float)(x + KODE_CELL)) {
            KodeSelector[i] = (KodeSelector[i] + 1) % KODE_DIGITS;
            KodeSelectorParticle[i] = KODE_PART_ON;
        }

        if (KodeSelectorParticle[i] != 0.0f) {
            KodeSelectorParticle[i] =
                (float)((double)KodeSelectorParticle[i]
                        + KODE_PART_STEP / (double)limeFPSScaleFactor);

            if (KodeSelectorParticle[i] >= 1.0f)
                KodeSelectorParticle[i] = 0.0f;
        }

        /* ---- the digit, out of the same atlas the treasures use ---- */
        n = KodeSelector[i];
        u = (float)((double)((n % KODE_ATLAS_COL) * KODE_CELL) * 0.00390625);
        v = (float)((double)((n / KODE_ATLAS_COL) * KODE_CELL) * 0.0078125);

        limeDrawSprite((TEXTURE *)KodesTexture,
                       FE_XC + FE_WidthScale * (float)x,
                       FE_HeightScale * KODE_ROW_Y,
                       FE_WidthScale * (float)KODE_CELL,
                       FE_HeightScale * (float)KODE_CELL,
                       u, v, KODE_U, KODE_V, col);

        t = KodeSelectorParticle[i];

        if (t != 0.0f) {
            float part[4] = { 1.0f, 1.0f, 1.0f, 1.0f };   /* C.749 0x000ddf4c */

            part[3] = 1.0f - t;

            limeDrawSprite((TEXTURE *)KodesTexture,
                           FE_XC + ((float)x - KODE_PART_MOVE * t) * FE_WidthScale,
                           (KODE_ROW_Y - KODE_PART_MOVE * t) * FE_HeightScale,
                           FE_WidthScale * ((t + 1.0f) * (float)KODE_CELL),
                           FE_HeightScale * ((t + 1.0f) * (float)KODE_CELL),
                           u, v, KODE_U, KODE_V, part);
        }
    }

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + FE_WidthScale * -128.0f),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    limeEnableAlphaBlending_Basic();

    limeDrawFONT(&GameFont, GameText(0x5b), (float)(limeScreenWidth / 2),
                 24.0f, 1, FE_WidthScale, fontcol);
    limeDrawFONT(&GameFont, GameText(0x5e), (float)(limeScreenWidth / 2),
                 200.0f, 1, FE_WidthScale, fontcol);

    /* ---- the middle line: the unlock message, the clock, or a bare "0" ---- */
    if (KodeSuccess != 0) {
        if ((((long)GameCounter) & KODE_BLINK) <= 7) {   /* eight on, eight off */
            if (KodeSuccess == 1)
                limeDrawFONT(&GameFont, GameText(0x5f),
                             (float)(limeScreenWidth / 2), 240.0f,
                             1, FE_WidthScale, fontcol);
            else if (KodeSuccess == 2)
                limeDrawFONT(&GameFont, GameText(0x60),
                             (float)(limeScreenWidth / 2), 240.0f,
                             1, FE_WidthScale, fontcol);
            else if (KodeSuccess == 3)
                limeDrawFONT(&GameFont, GameText(0x61),
                             (float)(limeScreenWidth / 2), 240.0f,
                             1, FE_WidthScale, fontcol);
        }
    } else if (KodeTime != 0.0f) {
        sprintf(strBuf, "%d", (int)KodeTime + 1);
        limeDrawFONT(&GameFont, strBuf, (float)(limeScreenWidth / 2), 240.0f,
                     1, FE_WidthScale, fontcol);
    } else {
        limeDrawFONT(&GameFont, "0", (float)(limeScreenWidth / 2), 240.0f,
                     1, FE_WidthScale, fontcol);
    }

    limeDrawFONT(&GameFont, GameText(0xb),
                 FE_WidthScale * 464.0f, FE_HeightScale * 296.0f,
                 2, FE_WidthScale, fontcol);

    /* ---- the bottom-right corner is the way out ---- */
    if (FE_FadeAdd == 0.0f && limeLastTouchScreenX[0] == -1.0f
        && limeTouchScreenX[0] >= (float)limeScreenWidth
                                + FE_WidthScale * -KODE_CORNER
        && limeTouchScreenY[0] >= (float)limeScreenHeight
                                + FE_HeightScale * -KODE_CORNER) {
        PopAllFETasksDeferred(0);
        GameStarted = 0;
        PopulateTower();
        Destiny = -1;
        Stage   = 0;
        Write_SaveData();
    }

    /* ---- the clock ---- */
    if (KodeSuccess == 0)
        KodeTime = (float)((double)KodeTime
                           + KODE_TICK / (double)limeFPSScaleFactor);

    if (KodeTime <= 0.0f) {
        if (KodeEntered == 0) {
            KodeEntered = 1;
            EASDK_LogEventEnumEnumString(KODE_LOG_EVENT, 15,
                                         "Unsuccessful", 0, 0);
        }

        KodeTime = 0.0f;

        if (FE_FadeAdd == 0.0f) {
            PopAllFETasksDeferred(0);
            GameStarted = 0;
            PopulateTower();
            Destiny = -1;
            Stage   = 0;
            Write_SaveData();
        }
        /* and the kodes are still checked, on this same frame */
    }

    /* ---- the three kodes ---- */
    if (KodeSelector[0] == 2) {
        if (KodeSelector[1] != 2 || KodeSelector[2] != 2
            || KodeSelector[3] != 6 || KodeSelector[4] != 4
            || KodeSelector[5] != 2 || KodeSelector[6] != 2
            || KodeSelector[7] != 2 || KodeSelector[8] != 6
            || KodeSelector[9] != 4)
            return;

        KodeSuccess     = 1;
        MileenaUnlocked = 1;

        if (KodeEntered != 0)
            return;

        KodeEntered = 1;
        EASDK_LogEventEnumEnum(KODE_LOG_EVENT, 15, KodeSuccess, 0, 0);
        return;
    }

    if (KodeSelector[0] == 1) {
        if (KodeSelector[1] != 2 || KodeSelector[2] != 3
            || KodeSelector[3] != 4 || KodeSelector[4] != 4
            || KodeSelector[5] != 4 || KodeSelector[6] != 4
            || KodeSelector[7] != 3 || KodeSelector[8] != 2
            || KodeSelector[9] != 1)
            return;

        KodeSuccess   = 2;              /* the 2 the [8] compare just proved */
        ErmacUnlocked = 1;              /* and the 1 from [9] */

        if (KodeEntered != 0)
            return;

        KodeEntered = 1;
        EASDK_LogEventEnumEnum(KODE_LOG_EVENT, 15, KodeSuccess, 0, 0);
        return;
    }

    if (KodeSelector[0] == 8 && KodeSelector[1] == 1) {
        if (KodeSelector[2] != 8 || KodeSelector[3] != 3
            || KodeSelector[4] != 5 || KodeSelector[5] != 8
            || KodeSelector[6] != 1 || KodeSelector[7] != 8
            || KodeSelector[8] != 3 || KodeSelector[9] != 5)
            return;

        KodeSuccess            = 3;
        ClassicSubZeroUnlocked = 1;

        if (KodeEntered != 0)
            return;

        KodeEntered = 1;
        EASDK_LogEventEnumEnum(KODE_LOG_EVENT, 15, KodeSuccess, 0, 0);
    }
}


/* --------------------------------------------------------- FE_Task_Multiplayer
 *
 * armv7 0x0001782c, 2,948 bytes.  **Complete.**
 *
 * The Bluetooth lobby: a paged list of nearby peers, a blinking "looking for
 * players" line while the list is empty, an animated ellipsis while the radio is
 * busy, and Prev / Next / Back along the bottom. Tapping a peer connects to it;
 * once connected the task pushes character select and hands over.
 *
 * ### The list is rebuilt from the radio every frame
 *
 *      resetPeerNames();
 *      updateLobbyHeartBeat();
 *      peers = getNumberOfPeers();
 *
 * -- so nothing about the list persists between frames; `peerNames` is a scratch
 * buffer that is wiped and refilled. `getNumberOfPeers()` is then called **four
 * more times** in the same frame: once for the row count and twice each for the
 * Next button's enable and its label. Five calls a frame into the radio layer.
 *
 * ### The names are written one row further along than they are terminated
 *
 *      peerNamesFlags[idx] = getPeerNumber(idx, peerNames[idx + 1], 64);
 *      peerNames[idx][0x3f]  = 0;
 *
 * The name for peer `idx` goes into row `idx + 1`, and the byte zeroed is the
 * last byte of row `idx` -- the row *before* the one just filled. Read as a
 * whole it is consistent: rows 1..n hold the names, row 0 is unused, and the
 * store caps the previous row rather than the current one. It also means the
 * final row's last byte is never forced, so a full 64-byte name from the radio
 * is not terminated by this code.
 *
 * `peerNames` is 0x185730..0x185930 -- **eight** rows of 64, not the five
 * `resetPeerNames` clears. Six rows a page plus the one-row offset needs seven,
 * so eight is the real size and five is only that loop's trip count.
 *
 * ### Six to a page, but only five can be connected to
 *
 *      shown = getNumberOfPeers() - mpLobbyCurrentPage * 6;
 *      if (shown >= 6) shown = 6;
 *      ...
 *      if (GameMode != 1 && (unsigned)(hot - 1) <= 4)  connectToPeer(hot - 1);
 *
 * The sixth row of a page draws, highlights and answers a touch -- and then
 * fails the `<= 4` test and does nothing. Transcribed as written.
 *
 * ### The selection is a union of two sources, and it indexes one word early
 *
 *      hot = (BasicMenuMod(Menu_Task_Multiplayer, peerNamesFlags) == 6) ? 6 : 0;
 *      ...a touch inside a row sets hot = page * 6 + 1 + row...
 *      if (peerNamesFlags[hot - 1] != 0) hot = 0;
 *
 * `hot` is one-based, so the veto reads `peerNamesFlags[hot - 1]` -- and when
 * nothing is selected `hot` is 0 and that read is `peerNamesFlags[-1]`, one word
 * before the array. It is a read, its result only ever zeroes an already-zero
 * `hot`, and the word before is inside `peerNames`; harmless in practice and
 * still out of bounds.
 *
 * The touch path also prints: `printf("%d TOUCHED\n", row)`, left in retail.
 *
 * ### Two blinkers, on two different clocks
 *
 *      mpBlinker += 0.025 / limeFPSScaleFactor;  if (> 2) -= 2;
 *          -> "looking for players" shows while mpBlinker > 1, empty list only
 *
 *      workingInd++;  n = workingInd % 30;
 *          -> "." for n <= 9, ".." for n <= 19, "..." otherwise
 *
 * The first is frame-rate corrected and the second is not: the ellipsis runs at
 * whatever the frame rate happens to be. Both are drawn at the screen centre,
 * the ellipsis at `FE_WidthScale * 1.9` and nudged ten units left.
 *
 * ### Pixel snapping, in three places and nowhere else
 *
 *      (float)(int)(FE_WidthScale * 240)
 *      (float)(int)(FE_HeightScale * 12)
 *      (float)(int)FE_X(240)
 *      (float)(int)(FE_HeightScale * 80)
 *      (float)(int)(FE_HeightScale * 36)
 *
 * -- a `vcvt.s32.f32` immediately followed by a `vcvt.f32.s32`, which is a round
 * trip through integer purely to floor the value. The row pitch inside the list
 * is *not* snapped, so the header sits on a pixel and the rows do not.
 *
 * ### Seven pieces of character-select state are reset every single frame
 *
 *      Character_SelectWait = 0;  CharacterConfirmed = -1;  CharacterSelected = -1;
 *      opponentCharacter = -1;    playerCharacter = -1;
 *      syncCharacters = 0;        syncCharactersOpponent = 0;
 *
 * unconditionally, before the connection is even tested -- and then all seven
 * again inside the branch that actually connects. The lobby cannot be entered
 * with stale character state, at the cost of seven stores a frame.
 *
 * ### Connecting is the only way out that is not the Back button
 *
 *      if (GameMode != 1 && isMPConnected()) {
 *          GameMode = 1;  PushFETask(0x2a);  ...the seven resets again...
 *          EASDK_LogEvent(0x7556, 0, 0, 0, 0);
 *      }
 *
 * and Back is `endMP()` then `PopFETaskDeferred()`. The frame continues after
 * both -- the pop is deferred and the connect falls through to the info-fade
 * tail, so one more frame of this screen is always drawn.
 */

#define MP_PER_PAGE     6
#define MP_ROW_PITCH    32
#define MP_ROW_TOP      80.0f
#define MP_HIT_ABOVE    6
#define MP_HIT_BELOW    22
#define MP_HIT_HALFW    120.0f
#define MP_BLINK_RATE   0.025f
#define MP_BLINK_WRAP   2.0f
#define MP_WORK_PERIOD  30
#define MP_INFO_FRAMES  0xd2    /* 210 */
#define MP_LOG_CONNECT  0x7556

extern float mpBlinker;                 /* 0x00100eb0 */
extern long  workingInd;                /* 0x000ff810 */
extern long  lobbyInfoTxt;              /* 0x000ff80c */
extern long  restartConnectionFlag;     /* 0x000ff8c4 */
extern long  Menu_Task_Multiplayer[];   /* 0x00100e94 */
extern int   syncCharactersOpponent;    /* 0x000ff818 */
extern BUTTONNEW BUTTON_MP_NEXT;        /* 0x00100870 */
extern BUTTONNEW BUTTON_MP_PREV;        /* 0x00100884 */

void updateLobbyHeartBeat(void);
long getNumberOfPeers(void);
long getPeerNumber(long index, char *out, long size);
long isWorking(void);
long isMPConnected(void);
void connectToPeer(long index);
void restartConnection(void);

void FE_Task_Multiplayer(void)
{
    float half[4] = { 0.5f, 0.5f, 0.5f, 0.5f };   /* C.277 at 0x000ddfec */
    long  peers, shown, hot, i, y;
    long  back, prev, next;
    float top;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    pressedPlay         = 0;
    opponentPressedPlay = 0;
    otherPlayerPaused  = 0;
    GamePaused         = 0;

    limeDrawFONT(&GameFont, GameText(0x39f),
                 (float)(int)(FE_WidthScale * 240.0f + FE_XC),
                 (float)(int)(FE_HeightScale * 12.0f),
                 1, FE_WidthScale, col);

    /* the binary places the frame at x 6 with no centring offset, so on wide
     * screens it sat left of its title and rows; + FE_XC (port, not in the
     * binary; 0 on 3:2) */
    limeDrawSprite((TEXTURE *)*FEBits3,
                   FE_WidthScale * 6.0f + FE_XC, FE_HeightScale * 60.0f,
                   FE_WidthScale * 468.0f, FE_HeightScale * 218.0f,
                   0.0f, 0.0f, 0.9140625f, 0.42578125f, col);

    resetPeerNames();
    updateLobbyHeartBeat();
    peers = getNumberOfPeers();

    mpBlinker += MP_BLINK_RATE / limeFPSScaleFactor;
    if (mpBlinker > MP_BLINK_WRAP)
        mpBlinker -= MP_BLINK_WRAP;

    if (peers == 0 && mpBlinker > 1.0f)
        limeDrawFONT(&GameFont, GameText(0x3a1),
                     (float)(int)FE_X(240.0f),
                     (float)(limeScreenHeight / 2),
                     1, FE_WidthScale, col);

    shown = getNumberOfPeers() - mpLobbyCurrentPage * MP_PER_PAGE;
    if (shown >= MP_PER_PAGE)
        shown = MP_PER_PAGE;

    /* ---- pull this page's names out of the radio ---- */
    for (i = 0; i < shown; i++) {
        long idx = mpLobbyCurrentPage * MP_PER_PAGE + i;

        peerNamesFlags[idx] = getPeerNumber(idx, peerNames[idx + 1],
                                            PEER_STRIDE);
        peerNames[idx][PEER_STRIDE - 1] = 0;   /* the PREVIOUS row */
    }

    hot = (BasicMenuMod(Menu_Task_Multiplayer,
                        (const long *)peerNamesFlags) == 6) ? 6 : 0;

    /* ---- draw the rows, and test each for a release ---- */
    top = (float)(int)(FE_HeightScale * MP_ROW_TOP);

    for (i = 0, y = 0; i < shown; i++, y += MP_ROW_PITCH) {
        long idx = mpLobbyCurrentPage * MP_PER_PAGE + i;
        const float *colour = (peerNamesFlags[idx] != 0) ? darkcol : fontcol;

        limeDrawFONT(&GameFont, peerNames[idx + 1],
                     (float)(limeScreenWidth / 2),
                     (float)y * FE_HeightScale + top,
                     1, FE_WidthScale, colour);

        if (limeLastTouchScreenX[0] == -1.0f) {
            float cx = (float)(limeScreenWidth / 2);

            if (limeTouchScreenX[0] >= cx + FE_WidthScale * -MP_HIT_HALFW
                && limeTouchScreenX[0] <= cx + FE_WidthScale * MP_HIT_HALFW
                && limeTouchScreenY[0] >= (float)(y - MP_HIT_ABOVE)
                                        * FE_HeightScale + top
                && limeTouchScreenY[0] <= (float)(y + MP_HIT_BELOW)
                                        * FE_HeightScale + top) {
                hot = mpLobbyCurrentPage * MP_PER_PAGE + 1 + i;
                printf("%d TOUCHED\n", (int)i);
            }
        }
    }

    /* ---- the busy ellipsis, on the raw frame counter ---- */
    workingInd++;

    if (isWorking() != 0 && peers > 0) {
        long n = workingInd % MP_WORK_PERIOD;
        const char *dots = (n <= 9) ? "." : (n <= 0x13) ? ".." : "...";

        limeDrawFONT(&GameFont, dots,
                     (float)(limeScreenWidth / 2) + FE_WidthScale * -10.0f,
                     (float)(limeScreenHeight / 2),
                     0,
                     (float)((double)FE_WidthScale * 1.9),
                     fontcol);
    }

    /* reads peerNamesFlags[-1] when nothing is selected -- see the header */
    if (peerNamesFlags[hot - 1] != 0)
        hot = 0;

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (back) {
        endMP();
        PopFETaskDeferred();            /* deferred -- this frame carries on */
    }

    if (GameMode != 1 && (unsigned long)(hot - 1) <= 4 && isWorking() == 0) {
        connectToPeer(hot - 1);
        lobbyInfoFade = MP_INFO_FRAMES;
        lobbyInfoTxt  = 1;
    }

    /* ---- Prev ---- */
    prev = DrawButtonNew(&BUTTON_MP_PREV, 0x39, 0x130,
                         mpLobbyCurrentPage > 0);

    limeDrawFONT(&GameFont, GameText(0x12), FE_X(57.0f), FE_Y(296.0f),
                 1, FE_WidthScale,
                 mpLobbyCurrentPage > 0 ? fontcol : half);

    /* ---- Next ---- */
    next = DrawButtonNew(&BUTTON_MP_NEXT, 0xb5, 0x130,
                         (mpLobbyCurrentPage + 1) * MP_PER_PAGE
                         < getNumberOfPeers());

    limeDrawFONT(&GameFont, GameText(8), FE_X(181.0f), FE_Y(296.0f),
                 1, FE_WidthScale,
                 (mpLobbyCurrentPage + 1) * MP_PER_PAGE < getNumberOfPeers()
                 ? fontcol : half);

    if (prev && mpLobbyCurrentPage > 0)
        mpLobbyCurrentPage--;

    if (next)
        mpLobbyCurrentPage++;

    /* ---- character select cannot inherit anything ---- */
    Character_SelectWait  = 0;
    CharacterConfirmed    = -1;
    CharacterSelected     = -1;
    opponentCharacter     = -1;
    playerCharacter       = -1;
    syncCharacters        = 0;
    syncCharactersOpponent = 0;

    if (GameMode != 1 && isMPConnected()) {
        GameMode = 1;
        PushFETask(0x2a);

        Character_SelectWait  = 0;
        CharacterConfirmed    = -1;
        opponentCharacter     = -1;
        playerCharacter       = -1;
        CharacterSelected     = -1;
        syncCharacters        = 0;
        syncCharactersOpponent = 0;

        EASDK_LogEvent(MP_LOG_CONNECT, 0, 0, 0, 0);
    }

    /* ---- the info line fades out over 210 frames ---- */
    if (lobbyInfoFade > 0) {
        lobbyInfoFade--;

        if (lobbyInfoTxt == 1)
            limeDrawFONT(&GameFont, GameText(0x48),
                         (float)(limeScreenWidth / 2),
                         (float)(int)(FE_HeightScale * 36.0f),
                         lobbyInfoTxt,
                         (float)((double)FE_HeightScale * 0.9),
                         fontcol);
    }

    if (restartConnectionFlag) {
        restartConnectionFlag = 0;
        restartConnection();
    }
}



/* ----------------------------------------------------------- FE_Task_Online
 *
 * Port, not in the binary: the ONLINE screen (PLAY > ONLINE). The iPhone game
 * found its opponent over Bluetooth in FE_Task_Multiplayer above; this finds
 * them by their code -- the id in their profiles.ini, shown here for the
 * player to give out -- through runtime/mp_net.c. The Arcade select screen's
 * background without the roster, the menu's music (FEMain plays MainMenu.mp3
 * for every screen it does not name).
 *
 *   left    the player's badge (icon and name, drawn over the frame by
 *           runtime/online_ui.c), YOUR CODE and COPY (to the clipboard)
 *   right   the box for the other player's code -- always listening: typed
 *           or pasted (Ctrl+V); a click on it listens again after a search
 *           -- and FIND MATCH
 *
 * Once the other game answers, it goes on exactly as the lobby does when a
 * peer connects: GameMode 1, the multiplayer select screen (0x2a), and from
 * there the binary's own versus screen, fight and summary (REMATCH, another
 * fighter, or out).
 *
 * Every string here is the port's: they go through PortUC, UTF-8 to the
 * UTF-16 (with the FF FE mark) the game's text functions take -- the button
 * code reads nothing else. ONLINE is in every language the game ships; the
 * rest in the Latin ones, English in Korean, Chinese and Japanese.
 */

int  plat_text_take(char *out, int n);
void plat_text_clear(void);
int  plat_clipboard_text(char *out, int n);
int  plat_clipboard_set(const char *utf8);

/* the box, for online_ui.c (it draws the frame over the finished frame) */
int  PortOnlineBoxActive;
const float PortOnlineBox[4] = { 250.0f, 92.0f, 220.0f, 34.0f };   /* x y w h */
/* and where it is drawn, in screen pixels (FE_X FE_Y FE_W FE_H), this frame:
 * the frame has to follow the menu's own scaling (4:3 ran it off the right) */
float PortOnlineBoxPx[4];

static char  PortOnlineCode[16];        /* what was typed, dashes included */
static int   PortOnlineListening;
static long  Touch_OnlineFind, LastTouch_OnlineFind;
static long  Touch_OnlineCopy, LastTouch_OnlineCopy;
static float PortOnlineBlink, PortOnlineCopied;

/* UTF-8 to the game's UTF-16LE, the FF FE mark first; eight buffers in turn. */
static char *PortUC(const char *s)
{
    static char buf[8][256];
    static int k;
    char *o = buf[k = (k + 1) & 7];
    const unsigned char *p = (const unsigned char *)s;
    int n = 2;

    o[0] = (char)0xff;
    o[1] = (char)0xfe;
    while (*p && n < 250) {
        unsigned c = *p++;
        if (c >= 0xe0 && p[0] && p[1]) {
            c = (c & 0x0f) << 12 | (p[0] & 0x3f) << 6 | (p[1] & 0x3f);
            p += 2;
        } else if (c >= 0xc0 && p[0]) {
            c = (c & 0x1f) << 6 | (p[0] & 0x3f);
            p++;
        }
        o[n++] = (char)(c & 0xff);
        o[n++] = (char)(c >> 8);
    }
    o[n] = o[n + 1] = 0;
    return o;
}

enum { OT_ONLINE, OT_YOURCODE, OT_COPY, OT_COPIED, OT_OTHER, OT_FIND, OT_HINT,
       OT_SEARCHING, OT_NOTFOUND, OT_BUSY, OT_LOST, OT_CONNECTED,
       OT_NET_OFF, OT_NET_WAIT, OT_NET_ON, OT_NET_FAIL, OT_N };

/* EN ES FR DE IT KO ZH JA */
static const char *const PortOnlineText[OT_N][8] = {
    { "ONLINE", "EN L\xc3\x8dNEA", "EN LIGNE", "ONLINE", "ONLINE",
      "\xec\x98\xa8\xeb\x9d\xbc\xec\x9d\xb8", "\xe5\x9c\xa8\xe7\xba\xbf",
      "\xe3\x82\xaa\xe3\x83\xb3\xe3\x83\xa9\xe3\x82\xa4\xe3\x83\xb3" },
    { "YOUR CODE", "TU C\xc3\x93" "DIGO", "TON CODE", "DEIN CODE", "IL TUO CODICE" },
    { "COPY", "COPIAR", "COPIER", "KOPIEREN", "COPIA" },
    { "COPIED", "COPIADO", "COPI\xc3\x89", "KOPIERT", "COPIATO" },
    { "THE OTHER PLAYER'S CODE", "C\xc3\x93" "DIGO DEL OTRO JUGADOR",
      "CODE DE L'AUTRE JOUEUR", "CODE DES ANDEREN SPIELERS",
      "CODICE DELL'ALTRO GIOCATORE" },
    { "FIND MATCH", "BUSCAR PARTIDA", "TROUVER UN MATCH", "MATCH SUCHEN",
      "TROVA PARTITA" },
    { "TYPE OR PASTE IT (CTRL+V)", "ESCR\xc3\x8d" "BELO O P\xc3\x89GALO (CTRL+V)",
      "TAPE-LE OU COLLE-LE (CTRL+V)", "TIPPEN ODER EINF\xc3\x9cGEN (STRG+V)",
      "SCRIVILO O INCOLLALO (CTRL+V)" },
    { "SEARCHING...", "BUSCANDO...", "RECHERCHE...", "SUCHE...", "RICERCA..." },
    { "NOT FOUND: THEIR ONLINE SCREEN MUST BE OPEN",
      "NO ENCONTRADO: DEBE TENER ABIERTA SU PANTALLA EN L\xc3\x8dNEA",
      "INTROUVABLE : SON \xc3\x89" "CRAN EN LIGNE DOIT \xc3\x8aTRE OUVERT",
      "NICHT GEFUNDEN: SEIN ONLINE-BILDSCHIRM MUSS OFFEN SEIN",
      "NON TROVATO: LA SUA SCHERMATA ONLINE DEVE ESSERE APERTA" },
    { "THAT PLAYER IS IN ANOTHER MATCH", "ESE JUGADOR EST\xc3\x81 EN OTRA PARTIDA",
      "CE JOUEUR EST DANS UN AUTRE MATCH", "DIESER SPIELER SPIELT GERADE",
      "QUEL GIOCATORE \xc3\x88 IN UN'ALTRA PARTITA" },
    { "THE CONNECTION WAS LOST", "SE PERDI\xc3\x93 LA CONEXI\xc3\x93N",
      "LA CONNEXION A \xc3\x89T\xc3\x89 PERDUE", "VERBINDUNG GETRENNT",
      "CONNESSIONE PERSA" },
    { "CONNECTED", "CONECTADO", "CONNECT\xc3\x89", "VERBUNDEN", "CONNESSO" },
    { "INTERNET: OFF (NO EOS), LOCAL NETWORK ONLY",
      "INTERNET: APAGADO (SIN EOS), SOLO RED LOCAL",
      "INTERNET : D\xc3\x89SACTIV\xc3\x89 (PAS D'EOS), R\xc3\x89SEAU LOCAL SEULEMENT",
      "INTERNET: AUS (KEIN EOS), NUR LOKALES NETZ",
      "INTERNET: SPENTO (NIENTE EOS), SOLO RETE LOCALE" },
    { "INTERNET: CONNECTING...", "INTERNET: CONECTANDO...",
      "INTERNET : CONNEXION...", "INTERNET: VERBINDE...",
      "INTERNET: CONNESSIONE..." },
    { "INTERNET: READY", "INTERNET: LISTO", "INTERNET : PR\xc3\x8aT",
      "INTERNET: BEREIT", "INTERNET: PRONTO" },
    { "INTERNET: COULD NOT CONNECT, LOCAL NETWORK ONLY",
      "INTERNET: NO SE PUDO CONECTAR, SOLO RED LOCAL",
      "INTERNET : CONNEXION IMPOSSIBLE, R\xc3\x89SEAU LOCAL SEULEMENT",
      "INTERNET: KEINE VERBINDUNG, NUR LOKALES NETZ",
      "INTERNET: CONNESSIONE NON RIUSCITA, SOLO RETE LOCALE" },
};

/* The word for `id` in the game's language (Language, "EN", "ES"...). */
const char *PortOnlineWord(int id)
{
    static const char codes[8][3] = { "EN", "ES", "FR", "DE", "IT", "KO", "ZH", "JA" };
    int i, l = 0;

    for (i = 0; i < 8; i++)
        if (Language[0] == codes[i][0] && Language[1] == codes[i][1])
            l = i;
    return PortOnlineText[id][l] ? PortOnlineText[id][l] : PortOnlineText[id][0];
}

/* One typed character into the code: letters and digits only, upper case,
 * the dashes put in as the profile id has them (XXXX-XXXX-XXXX). */
static void PortOnlineType(int c)
{
    size_t n = strlen(PortOnlineCode);

    if (c >= 'a' && c <= 'z')
        c -= 32;
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')) || n >= 14)
        return;
    if (n == 4 || n == 9)
        PortOnlineCode[n++] = '-';
    PortOnlineCode[n++] = (char)c;
    PortOnlineCode[n] = 0;
}

static void PortOnlinePaste(void)
{
    char clip[64];
    int i;

    if (plat_clipboard_text(clip, sizeof clip) > 0) {
        PortOnlineCode[0] = 0;
        for (i = 0; clip[i]; i++)
            PortOnlineType((unsigned char)clip[i]);
    }
}

/* Port: the ONLINE screen (the redesign, Mary 2026-11-06;
 * docs/research/ONLINE-MENU-AUDIT.md). Sections along the top -- HOME,
 * FRIENDS, INVITATIONS, LOBBIES, QUICK MATCH, PARTY -- over the select
 * screen's night cemetery and its moon.
 *
 * The look, after the consoles' online services of the Xbox 360 / PS3 years
 * (Mary's references): panels that have depth -- a diagonal gradient from
 * navy to black that lets the cemetery through, a light along the top edge,
 * a darker bottom edge, a soft shadow under them -- buttons in gradients
 * with their states told apart (normal, under the mouse, chosen with the
 * keys or the pad, pressed, off), and players as cards whose main element
 * is their own fighter's portrait (the profile's icon, online_ui.c draws
 * it). Red only for what is chosen and for the main action.
 *
 * All of it is the front end's own drawing (limeFillRect, limeFillRectGrad
 * and the game's font); every button is a touch area that also tells
 * pad_nav.c where it is, so the mouse, the keyboard and the pad all reach
 * it. Laid out in the menu's units (320 high) across the whole screen --
 * not FE_X, which sends x <= 90 and >= 390 to the edges on wide screens.
 *
 * Only real data: friends and invites from the launcher (friends.txt,
 * gamecode_stubs.c), this player's profile, the connection's state. The
 * server has no presence, so a friend's card says whether they are inviting
 * you and nothing about being on line. LOBBIES, QUICK MATCH and PARTY have
 * no system behind them yet (the next stages) and say so. */
int  port_online_friend(int i, char *code, char *name, int *invite);
int  port_online_friends_known(void);
void port_online_tell(const char *what, const char *code);
int  port_online_tell_pending(void);
void PortNavTarget(float x, float y, float w, float h, int kind);
void limeFillRectGrad(float x, float y, float w, float h, const float *c);
extern float PortMouseX, PortMouseY;    /* game_main.c: the mouse, -1 off */
extern int   limeScreenWidth;

/* the sections (Mary 2026-11-06: FRIENDS and INVITATIONS are inside
 * PROFILE now, with MY PROFILE) and PROFILE's pages */
enum { OS_HOME, OS_PROFILE, OS_LOBBIES, OS_QUICK, OS_PARTY, OS_KOTH, OS_N };
enum { PS_ME, PS_RECORD, PS_FRIENDS, PS_IN, PS_OUT, PS_N };
static int PortOnlineSub;
int   PortOnlineSection;
int   PortOnlineFriendsOn;              /* kept for older readers: 0 */
static char  PortOnlineSentTo[16], PortOnlineSentName[32];
static float PortOnlineSent;

/* the portraits laid out this frame, for online_ui.c: whose ("" this
 * player) and where (screen pixels: x, y, size; and the opacity) */
#define PORT_PICS 40
int   PortOnlinePicN;
char  PortOnlinePicCode[PORT_PICS][16];
float PortOnlinePicPx[PORT_PICS][4];
int   PortOnlinePicKind[PORT_PICS];   /* 0 the icon, 1 the fighter alone */

static float PortOnlineT;               /* seconds, for the pulses */
unsigned     PortTick;                  /* game_main.c counts the frames */
static int   PortOnlineLeaving;         /* BACK pressed: on the way out */
static float PortOnlineFade = 1.0f;     /* the section's entrance, 0..1 */
static float PortOnlineBarX = -1.0f;    /* the red bar under the tabs */
static char  PortOnlineSel[16];         /* FRIENDS: the friend chosen */
static int   PortOnlinePage;            /* FRIENDS: the list's page */
/* invites turned down here, hidden until the launcher's list drops them */
static char  PortOnlineDropped[8][16];
static float PortOnlineDroppedT[8];
/* MY PROFILE's draft (below), read by OnLook for the code "*" */
static struct profile PortDraft;
static int   PortDraftOn;

/* buttons' last answers (OnArea), by id */
#define PORT_ROWS 6
enum { OB_TAB0, OB_SUB0 = OB_TAB0 + OS_N, OB_COPY = OB_SUB0 + PS_N, OB_BOX, OB_FIND,
       OB_HOMEBAN, OB_UP, OB_DOWN, OB_DINV, OB_DDROP, OB_DREM, OB_ADDTOG, OB_ADDBOX,
       OB_ADDFIND, OB_ADDACT, OB_NAMEBOX, OB_AVL, OB_AVR, OB_OUT1, OB_OUT2, OB_FAVPICK,
       OB_FAVCLR, OB_MODE0, OB_MODE1, OB_MODE2, OB_C1L, OB_C1R, OB_C2L, OB_C2R, OB_ANGL,
       OB_ANGR, OB_SAVE, OB_CANCEL, OB_RESET, OB_GAL0, OB_GALCLR = OB_GAL0 + 24,
       OB_GALCLOSE, OB_GALCOL0, OB_GALCOL_END = OB_GALCOL0 + 6, OB_SOON, OB_MAINBAN, OB_ADV, OB_CSSBOX, OB_CSSAPPLY, OB_CSSCOPY,
       OB_CSSGEN, OB_CSSCLR, OB_ANGBOX, OB_HEX1, OB_HEX2, OB_DIAL, OB_HEXBOX, OB_GSAVE, OB_GCANCEL, OB_PICKSV, OB_PICKH, OB_PICKR, OB_PICKG, OB_PICKB, OB_PICKOK, OB_PICKBACK, OB_PRE0, OB_PRE_END = OB_PRE0 + 16,
       /* LOBBIES */
       OB_LALL, OB_LMINE, OB_LREF, OB_LKEY, OB_LKJOIN, OB_LNAME, OB_LVIS, OB_LPL, OB_LPR,
       OB_LRULES, OB_LCREATE, OB_LCOPY, OB_LREADY, OB_LLEAVE, OB_LFIGHT, OB_LKICK, OB_LPROMO,
       OB_LROW0, OB_LROW_END = OB_LROW0 + 5, OB_LINVOK0 = OB_LROW_END, OB_LINVNO0 = OB_LINVOK0 + 2,
       OB_LINVBOX = OB_LINVNO0 + 2, OB_LINVFR, OB_LINV, OB_LMYKEY,
       OB_LOPTS, OB_LUP, OB_LDOWN, OB_LLINE, OB_LDISS, OB_LO0, OB_LO_END = OB_LO0 + 10,
       OB_LSTL = OB_LO_END, OB_LSTR, OB_LSTPICK, OB_LCLOSE, OB_LST0, OB_LCARD0 = OB_LST0 + 14,
       OB_LCARD_END = OB_LCARD0 + 8, OB_LVOTE, OB_LPUT, OB_LACCEPT, OB_LREJECT, OB_LPASS, OB_LCEDE, OB_LNOCEDE,
       OB_QFIND, OB_QCANCEL, OB_QRULES, OB_QDEFAULT,  /* QUICK MATCH */
       OB_KCREATE, OB_KFIND, OB_KRULES, OB_KDEFAULT, OB_KSTREAK, OB_KSCORES, OB_KSCLOSE,   /* KING OF THE HILL */
       OB_KJOIN0, OB_KRESP0 = OB_KJOIN0 + 5, OB_RMSG = OB_KRESP0 + 5, OB_RSAVE,   /* and PROFILE > MY RECORD */
       OB_PCREATE, OB_PRULES, OB_PDEFAULT, OB_PUP, OB_PDOWN,  /* PARTY */
       OB_PINV0, OB_PINV_END = OB_PINV0 + 6, OB_PJOIN0 = OB_PINV_END, OB_PNO0 = OB_PJOIN0 + 2,
       OB_PNO_END = OB_PNO0 + 2,
       OB_CARD0, OB_ACT0 = OB_CARD0 + PORT_ROWS, OB_ACT2 = OB_ACT0 + PORT_ROWS,
       OB_FT0 = OB_ACT2 + PORT_ROWS, OB_FTPICK0 = OB_FT0 + 16, OB_OSK0 = OB_FTPICK0 + 56,
       OB_XP0 = OB_OSK0 + 40, OB_XPUP = OB_XP0 + 12, OB_XPDN,  /* EXTRAS' pages */
       OB_XPTAB0, OB_XPTAB_END = OB_XPTAB0 + 3,
       OB_N };
static long  PortOnlineWas[OB_N];
static float PortOnlineLit[OB_N];       /* each button's light, eased */

static const char *PortFrTx(const char *es, const char *en)
{
    return Language[0] == 'E' && Language[1] == 'S' ? es : en;
}

/* the menu's units to the screen's pixels */
static float OnX(float v) { return v * FE_WidthScale; }
static float OnY(float v) { return FE_Y(v); }
static float OnW(float v) { return v * FE_WidthScale; }
static float OnH(float v) { return v * FE_HeightScale; }
static float OnVW(void)
{
    return FE_WidthScale > 0.0f ? (float)limeScreenWidth / FE_WidthScale : 480.0f;
}
static float OnClamp(float v) { return v < 0.0f ? 0.0f : v > 1.0f ? 1.0f : v; }

/* A box against the touch, as TouchAreaWH does but in these units: `state`
 * gets 0 nothing, 1 under the mouse, 2 chosen with the keys or the pad, 3
 * pressed. 1 once, on the release that ends a press inside it. */
static int PortNoInput;
/* the pad's keyboard for a player ID (OnTextBox): while it shows, it alone
 * takes the input -- set from the frame before, as it is drawn late */
static int PortOskOn, PortOskNow, PortOskDrawing;
static unsigned PortOskTick;
int pad_nav_device(void);               /* pad_nav.c: 1 the pad was used last */
int pad_nav_hover(float *x, float *y);  /* the pad's highlight showing (a click hides it) */
static int PortOskBy;                   /* the box the pad opened: only it gets the keys */
static int PortGradOpen;
static int PortPickOpen;                /* the colour picker, over the gradient window */

static int OnArea(int id, float x, float y, float w, float h, int *state)
{
    float px = OnX(x), py = OnY(y), pw = OnW(w), ph = OnH(h);
    float tx = limeTouchScreenX[0], ty = limeTouchScreenY[0];
    long r = 0, was = PortOnlineWas[id];
    int in_mouse = PortMouseX >= px && PortMouseX <= px + pw
                   && PortMouseY >= py && PortMouseY <= py + ph;

    if (PortOskTick != PortTick) {      /* a new frame: last one's keyboard */
        PortOskTick = PortTick;
        PortOskOn = PortOskNow;
        PortOskNow = 0;
    }
    if (PortNoInput || (PortOskOn && !PortOskDrawing)) {    /* under a window */
        if (state)
            *state = 0;
        return 0;
    }
    PortNavTarget(px, py, pw, ph, 0);
    if (tx != -1.0f) {
        if (tx >= px && tx <= px + pw && ty >= py && ty <= py + ph)
            r = 2;
    } else {
        float lx = limeLastTouchScreenX[0], ly = limeLastTouchScreenY[0];
        if (lx >= px && lx <= px + pw && ly >= py && ly <= py + ph)
            r = 1;
    }
    PortOnlineWas[id] = r;
    if (state)
        *state = r == 2 ? (PortNavHover ? 2 : 3)
               : !PortNavHover && in_mouse ? 1 : 0;
    if (r == 1 && was == 2) {
        printf("online ui: button %d pressed (touch %.0f,%.0f, last %.0f,%.0f, pad %d)\n", id,
               tx, ty, limeLastTouchScreenX[0], limeLastTouchScreenY[0], PortNavHover);
        if (Settings[3] != 0)
            limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
        return 1;
    }
    return 0;
}

/* ------------------------------------------------------------- drawing */

static void OnFill(float x, float y, float w, float h,
                   float r, float g, float b, float a)
{
    if (w > 0.0f && h > 0.0f && a > 0.0f)
        limeFillRect(OnX(x), OnY(y), OnW(w), OnH(h), r, g, b, a);
}

/* four corners: top left, top right, bottom right, bottom left */
static void OnGrad4(float x, float y, float w, float h, const float *tl,
                    const float *tr, const float *br, const float *bl, float a)
{
    float c[16];
    int i;

    if (w <= 0.0f || h <= 0.0f || a <= 0.0f)
        return;
    for (i = 0; i < 4; i++) {
        c[i] = tl[i];
        c[4 + i] = tr[i];
        c[8 + i] = br[i];
        c[12 + i] = bl[i];
    }
    c[3] *= a; c[7] *= a; c[11] *= a; c[15] *= a;
    limeFillRectGrad(OnX(x), OnY(y), OnW(w), OnH(h), c);
}

static void OnVGrad(float x, float y, float w, float h, const float *top,
                    const float *bot, float a)
{
    OnGrad4(x, y, w, h, top, top, bot, bot, a);
}

static void OnHGrad(float x, float y, float w, float h, const float *left,
                    const float *right, float a)
{
    OnGrad4(x, y, w, h, left, right, right, left, a);
}

static void OnFrame(float x, float y, float w, float h, float t,
                    float r, float g, float b, float a)
{
    OnFill(x, y, w, t, r, g, b, a);
    OnFill(x, y + h - t, w, t, r, g, b, a);
    OnFill(x, y + t, t, h - 2 * t, r, g, b, a);
    OnFill(x + w - t, y + t, t, h - 2 * t, r, g, b, a);
}

/* a soft shadow below and right of a box */
static void OnShadow(float x, float y, float w, float h, float a)
{
    int i;
    for (i = 1; i <= 4; i++) {
        float e = (float)i * 1.5f;
        OnFill(x - e + 2.0f, y - e + 3.0f, w + 2 * e, h + 2 * e, 0.0f, 0.0f, 0.0f, 0.07f * a);
    }
}

/* a glow round a box: rings fading out */
static void OnGlow(float x, float y, float w, float h, float r, float g, float b,
                   float a)
{
    int i;
    for (i = 1; i <= 4; i++) {
        float e = (float)i * 1.4f;
        OnFrame(x - e, y - e, w + 2 * e, h + 2 * e, 1.4f, r, g, b, a * (0.30f - 0.06f * (float)i));
    }
}

/* A panel: a diagonal gradient from navy to black that lets the cemetery
 * through, light along the top edge, a darker bottom, a shadow; `red` puts
 * the MK red along its top. */
/* ---- the materials (the skin, Mary 2026-11-07: an underground fighting
 * fortress -- MK9's Gearworks, Armageddon's Armory, MK3's stone: aged steel,
 * dark iron, concrete, rivets, blood red, industrial orange) ---- */

/* ---- the materials (Mary 2026-11-07: MK Deception's and Armageddon's
 * menus -- aged gold, dark bronze, black steel, stone, deep red). Port, not
 * in the binary: drawn once into memory the first time a frame needs them;
 * no file of the game's is touched. ---- */
TEXTURE *limeTextureFromRGBA(const char *key, const unsigned char *rgba, int w, int h);

enum { TX_METAL, TX_METALV, TX_STONE, TX_ORN, TX_SHEEN, TX_PLATE, TX_GRAIN, TX_N };
enum { MT_GOLD, MT_BRONZE, MT_STEEL, MT_BLOOD, MT_IRON };
enum { ORN_CORNER, ORN_SIGIL, ORN_CHEVRON, ORN_STUD };

#define ON_MW 256                       /* the metal: a bar, lit on top */
#define ON_MH 32
#define ON_ST 128                       /* the stone, tiling */

static TEXTURE *OnTexs[TX_N];
static int OnTexsTried;

static const float OnMat[5][3] = {
    { 1.00f, 0.80f, 0.47f },            /* aged gold */
    { 0.66f, 0.45f, 0.25f },            /* dark bronze */
    { 0.52f, 0.53f, 0.54f },            /* steel */
    { 0.66f, 0.11f, 0.07f },            /* deep red */
    { 0.17f, 0.17f, 0.18f },            /* black steel */
};

static unsigned OnHash(int x, int y, int s)
{
    unsigned h = (unsigned)x * 374761393u + (unsigned)y * 668265263u + (unsigned)s * 1442695041u;
    h = (h ^ (h >> 13)) * 1274126177u;
    return h ^ (h >> 16);
}

static float OnRnd(int x, int y, int s)
{
    return (float)(OnHash(x, y, s) & 0xffffu) / 65535.0f;
}

/* value noise wrapping every px by py cells, so what is made of it tiles */
static float OnNoise(float x, float y, int px, int py, int s)
{
    int x0 = (int)floorf(x), y0 = (int)floorf(y);
    int xa = ((x0 % px) + px) % px, xb = (xa + 1) % px;
    int ya = ((y0 % py) + py) % py, yb = (ya + 1) % py;
    float fx = x - (float)x0, fy = y - (float)y0, a, b, c, d;

    fx = fx * fx * (3.0f - 2.0f * fx);
    fy = fy * fy * (3.0f - 2.0f * fy);
    a = OnRnd(xa, ya, s);
    b = OnRnd(xb, ya, s);
    c = OnRnd(xa, yb, s);
    d = OnRnd(xb, yb, s);
    return a + (b - a) * fx + (c - a) * fy + (a - b - c + d) * fx * fy;
}

static float OnFbm(float x, float y, int px, int py, int s)
{
    float v = 0.0f, amp = 0.5f;
    int o;
    for (o = 0; o < 4; o++) {
        v += amp * OnNoise(x, y, px, py, s + o);
        x *= 2.0f;
        y *= 2.0f;
        px *= 2;
        py *= 2;
        amp *= 0.5f;
    }
    return v / 0.9375f;
}

static void OnPut(unsigned char *o, float r, float g, float b, float a)
{
    o[0] = (unsigned char)(OnClamp(r) * 255.0f + 0.5f);
    o[1] = (unsigned char)(OnClamp(g) * 255.0f + 0.5f);
    o[2] = (unsigned char)(OnClamp(b) * 255.0f + 0.5f);
    o[3] = (unsigned char)(OnClamp(a) * 255.0f + 0.5f);
}

/* The metal, grey, for a tint to make gold, bronze, steel or red of: a bar
 * lit along its top lip, a groove under it, an engraved line along its
 * middle, darker towards the bottom; brushed along its length, tarnished
 * in patches (the tarnish pulls it off its tint, to olive and brown), and
 * scratched. `turn` lays it on its side, for the uprights. */
static void OnMakeMetal(unsigned char *out, int turn)
{
    static float lum[ON_MH][ON_MW], tar[ON_MH][ON_MW];
    int x, y, k;

    for (y = 0; y < ON_MH; y++) {
        float v = ((float)y + 0.5f) / (float)ON_MH, prof;
        if (v < 0.10f)
            prof = 1.0f;
        else if (v < 0.17f)
            prof = 0.50f;
        else
            prof = 0.90f - 0.42f * (v - 0.17f) / 0.83f;
        if (v >= 0.47f && v < 0.53f)
            prof *= 0.55f;
        else if (v >= 0.53f && v < 0.58f)
            prof *= 1.18f;
        if (v > 0.90f)
            prof *= 0.45f;
        for (x = 0; x < ON_MW; x++) {
            float br = OnNoise((float)x * 16.0f / ON_MW, (float)y * 0.9f, 16, ON_MH, 11);
            float pat = OnFbm((float)x * 6.0f / ON_MW, (float)y * 6.0f / ON_MW, 6, 6, 17);
            float t = pat > 0.52f ? (pat - 0.52f) / 0.48f : 0.0f;
            lum[y][x] = prof * (0.84f + 0.22f * br + 0.06f * OnRnd(x, y, 13)) * (1.0f - 0.55f * t);
            tar[y][x] = t;
        }
    }
    for (k = 0; k < 70; k++) {          /* scratches, bright or dark */
        int sx = (int)(OnHash(k, 1, 21) % ON_MW), sy = (int)(OnHash(k, 2, 21) % ON_MH);
        int len = 5 + (int)(OnHash(k, 3, 21) % 18), i;
        float slope = (OnRnd(k, 4, 21) - 0.5f) * 0.4f;
        float f = (OnHash(k, 5, 21) & 1) ? 1.30f : 0.70f;
        for (i = 0; i < len; i++) {
            int xx = (sx + i) % ON_MW, yy = sy + (int)(slope * (float)i);
            if (yy >= 0 && yy < ON_MH)
                lum[yy][xx] *= f;
        }
    }
    for (y = 0; y < ON_MH; y++)
        for (x = 0; x < ON_MW; x++) {
            float l = lum[y][x], t = tar[y][x];
            unsigned char *o = turn ? out + ((size_t)x * ON_MH + y) * 4 : out + ((size_t)y * ON_MW + x) * 4;
            OnPut(o, l * (1.0f - 0.45f * t), l * (1.0f - 0.40f * t), l * (1.0f - 0.25f * t), 1.0f);
        }
}

/* stone: worn, grained, cracked, tiling */
static void OnMakeStone(unsigned char *out)
{
    int x, y;
    for (y = 0; y < ON_ST; y++)
        for (x = 0; x < ON_ST; x++) {
            float f = OnFbm((float)x / 32.0f, (float)y / 32.0f, 4, 4, 31);
            float r = OnNoise((float)x / 16.0f, (float)y / 16.0f, 8, 8, 37);
            float ridge = 1.0f - fabsf(2.0f * r - 1.0f);
            float crack = ridge > 0.94f ? (ridge - 0.94f) / 0.06f : 0.0f;
            float l = (0.45f + 0.45f * f + 0.10f * OnRnd(x, y, 41)) * (1.0f - 0.6f * crack);
            OnPut(out + ((size_t)y * ON_ST + x) * 4, l, l, l, 1.0f);
        }
}

/* The ornaments, each in a 64 square of a 256 x 64 sheet: a corner bracket
 * (two arms cut at an angle, a step inside them, a diamond stud), a sigil
 * (a diamond ring round a diamond), a chevron pointing right, a round stud.
 * Original shapes, none of the series' marks. */
static int OnOrnIn(int cell, float x, float y)
{
    float dx, dy;

    switch (cell) {
    case ORN_CORNER:
        x -= 2.0f;
        y -= 2.0f;
        if (x < 0.0f || y < 0.0f)
            return 0;
        if (y < 9.0f && x < 58.0f - y)
            return 1;
        if (x < 9.0f && y < 58.0f - x)
            return 1;
        if (y < 14.0f && x < 34.0f - (y - 9.0f))
            return 1;
        if (x < 14.0f && y < 34.0f - (x - 9.0f))
            return 1;
        return fabsf(x - 22.0f) + fabsf(y - 22.0f) <= 7.0f;
    case ORN_SIGIL:
        dx = fabsf(x - 32.0f);
        dy = fabsf(y - 32.0f);
        if (dx / 29.0f + dy / 14.0f <= 1.0f && dx / 21.0f + dy / 9.0f > 1.0f)
            return 1;
        return dx / 12.0f + dy / 6.0f <= 1.0f;
    case ORN_CHEVRON:
        dy = fabsf(y - 32.0f);
        return dy <= 24.0f && x >= 36.0f - dy * 0.75f && x <= 50.0f - dy * 0.75f;
    default:
        dx = x - 32.0f;
        dy = y - 32.0f;
        return dx * dx + dy * dy <= 26.0f * 26.0f;
    }
}

static void OnMakeOrn(unsigned char *out)
{
    int cell, x, y, i;

    for (cell = 0; cell < 4; cell++)
        for (y = 0; y < 64; y++)
            for (x = 0; x < 64; x++) {
                float cx = (float)x + 0.5f, cy = (float)y + 0.5f, l = 0.80f;
                int n = 0;
                for (i = 0; i < 16; i++)
                    n += OnOrnIn(cell, (float)x + ((float)(i & 3) + 0.5f) * 0.25f,
                                 (float)y + ((float)(i >> 2) + 0.5f) * 0.25f);
                if (cell == ORN_STUD) {     /* a dome, lit from the top left */
                    float nx = (cx - 32.0f) / 26.0f + 0.45f, ny = (cy - 32.0f) / 26.0f + 0.45f;
                    l = 0.40f + 0.60f * OnClamp(1.0f - (nx * nx + ny * ny));
                    if ((cx - 32.0f) * (cx - 32.0f) + (cy - 32.0f) * (cy - 32.0f) > 22.0f * 22.0f)
                        l *= 0.55f;
                } else {
                    if (cell == ORN_SIGIL && fabsf(cx - 32.0f) / 12.0f + fabsf(cy - 32.0f) / 6.0f <= 1.0f)
                        l = 0.95f;
                    if (cell == ORN_CORNER && fabsf(cx - 24.0f) + fabsf(cy - 24.0f) <= 7.0f)
                        l = 0.95f;
                    if (!OnOrnIn(cell, cx - 1.6f, cy - 1.6f))
                        l = 1.0f;           /* the lit edge */
                    else if (!OnOrnIn(cell, cx + 1.6f, cy + 1.6f))
                        l = 0.32f;          /* the shadowed one */
                    if (cell == ORN_CORNER) {   /* an engraved line along the arms */
                        float ax = cx - 2.0f, ay = cy - 2.0f;
                        if ((ay >= 4.0f && ay < 5.5f && ax >= 4.0f && ax < 50.0f - ay)
                            || (ax >= 4.0f && ax < 5.5f && ay >= 4.0f && ay < 50.0f - ax))
                            l *= 0.45f;
                    }
                    l *= 0.88f + 0.20f * OnNoise(cx / 6.0f, cy / 6.0f, 11, 11, 53 + cell);
                }
                OnPut(out + ((size_t)y * 256 + (size_t)(cell * 64 + x)) * 4, l, l, l, (float)n / 16.0f);
            }
}

/* A sheen for any colour to become metal under: each pixel white (light
 * caught) or black (shade) with its strength as alpha -- brushed along its
 * length, a band of light high up, darker low down, a few scratches. Laid
 * over the player's own gradient it keeps the gradient's colours. */
static void OnMakeSheen(unsigned char *out)
{
    int x, y, k;
    static float val[128][512];

    for (y = 0; y < 128; y++) {
        float v = ((float)y + 0.5f) / 128.0f, e = (v - 0.28f) / 0.12f;
        float spec = 0.9f * expf(-e * e), shade = v > 0.55f ? -(v - 0.55f) / 0.45f * 0.8f : 0.0f;
        for (x = 0; x < 512; x++) {
            float br = OnNoise((float)x * 32.0f / 512.0f, (float)y * 1.8f, 32, 256, 61);
            val[y][x] = (br - 0.5f) * 0.45f + (OnRnd(x, y, 67) - 0.5f) * 0.05f + spec + shade;
        }
    }
    for (k = 0; k < 0; k++) {          /* none: Mary, cleaner */
        int sx = (int)(OnHash(k, 1, 71) % 512), sy = (int)(OnHash(k, 2, 71) % 128);
        int len = 10 + (int)(OnHash(k, 3, 71) % 44), i;
        float slope = (OnRnd(k, 4, 71) - 0.5f) * 0.3f, f = (OnHash(k, 5, 71) & 1) ? 0.6f : -0.6f;
        for (i = 0; i < len; i++) {
            int xx = (sx + i) % 512, yy = sy + (int)(slope * (float)i);
            if (yy >= 0 && yy < 128)
                val[yy][xx] += f;
        }
    }
    for (y = 0; y < 128; y++)
        for (x = 0; x < 512; x++) {
            float q = val[y][x];
            unsigned char *o = out + ((size_t)y * 512 + x) * 4;
            if (q > 0.0f)
                OnPut(o, 1.0f, 1.0f, 1.0f, q * 0.30f > 0.32f ? 0.32f : q * 0.30f);
            else
                OnPut(o, 0.0f, 0.0f, 0.0f, -q * 0.35f > 0.40f ? 0.40f : -q * 0.35f);
        }
}

/* Weathered steel, grey, 512 x 128 (Mary's worn tag): brushed in long
 * fine lines, grime gathered in patches, pitted, scratched; tiling across. */
/* `grain` 1: the same steel as light and shade only -- white or black, its
 * strength as alpha -- for laying over a colour without paling it (Mary:
 * keep the colour, keep the texture) */
static void OnMakePlate(unsigned char *out, int grain)
{
    static float lum[128][512];
    int x, y, k;

    for (y = 0; y < 128; y++)
        for (x = 0; x < 512; x++) {
            float line = OnNoise((float)x * 64.0f / 512.0f, (float)y * 3.0f, 64, 384, 81);
            float wide = OnNoise((float)x * 8.0f / 512.0f, (float)y * 0.5f, 8, 64, 83);
            float grime = OnFbm((float)x * 4.0f / 512.0f, (float)y * 4.0f / 512.0f, 4, 4, 87);
            float g = grime > 0.45f ? (grime - 0.45f) / 0.55f : 0.0f;
            float l = 0.62f + 0.08f * (line - 0.5f) + 0.08f * (wide - 0.5f) + 0.02f * (OnRnd(x, y, 89) - 0.5f);
            l *= 1.0f - 0.30f * g;
            if (OnRnd(x, y, 91) > 0.9992f)   /* pitting */
                l *= 0.45f;
            lum[y][x] = l;
        }
    for (k = 0; k < 24; k++) {          /* a few faint scratches (Mary: cleaner) */
        int sx = (int)(OnHash(k, 1, 93) % 512), sy = (int)(OnHash(k, 2, 93) % 128);
        int len = 8 + (int)(OnHash(k, 3, 93) % 60), i;
        float slope = (OnHash(k, 6, 93) % 5 == 0) ? (OnRnd(k, 4, 93) - 0.5f) * 3.0f
                                                  : (OnRnd(k, 4, 93) - 0.5f) * 0.25f;
        float f = (OnHash(k, 5, 93) & 1) ? 1.12f : 0.90f;
        for (i = 0; i < len; i++) {
            int xx = (sx + i) % 512, yy = sy + (int)(slope * (float)i);
            if (yy >= 0 && yy < 128)
                lum[yy][xx] *= f;
        }
    }
    for (y = 0; y < 128; y++)
        for (x = 0; x < 512; x++)
            if (!grain)
                OnPut(out + ((size_t)y * 512 + x) * 4, lum[y][x], lum[y][x], lum[y][x], 1.0f);
            else if (lum[y][x] > 0.62f)
                OnPut(out + ((size_t)y * 512 + x) * 4, 1.0f, 1.0f, 1.0f, (lum[y][x] - 0.62f) * 1.2f > 0.35f ? 0.35f : (lum[y][x] - 0.62f) * 1.2f);
            else
                OnPut(out + ((size_t)y * 512 + x) * 4, 0.0f, 0.0f, 0.0f, (0.62f - lum[y][x]) * 1.5f > 0.60f ? 0.60f : (0.62f - lum[y][x]) * 1.5f);
}

static TEXTURE *OnTexture(int i)
{
    if (!OnTexsTried) {
        static unsigned char buf[512 * 128 * 4];
        OnTexsTried = 1;
        OnMakeMetal(buf, 0);
        OnTexs[TX_METAL] = limeTextureFromRGBA("port:online-metal", buf, ON_MW, ON_MH);
        OnMakeMetal(buf, 1);
        OnTexs[TX_METALV] = limeTextureFromRGBA("port:online-metal-v", buf, ON_MH, ON_MW);
        OnMakeStone(buf);
        OnTexs[TX_STONE] = limeTextureFromRGBA("port:online-stone", buf, ON_ST, ON_ST);
        OnMakeOrn(buf);
        OnTexs[TX_ORN] = limeTextureFromRGBA("port:online-ornaments", buf, 256, 64);
        OnMakeSheen(buf);
        OnTexs[TX_SHEEN] = limeTextureFromRGBA("port:online-sheen2", buf, 512, 128);
        OnMakePlate(buf, 0);
        OnTexs[TX_PLATE] = limeTextureFromRGBA("port:online-plate", buf, 512, 128);
        OnMakePlate(buf, 1);
        OnTexs[TX_GRAIN] = limeTextureFromRGBA("port:online-grain", buf, 512, 128);
    }
    return OnTexs[i];
}

static void OnSprite(int tx, float x, float y, float w, float h, float u, float v,
                     float du, float dv, const float *rgb, float a)
{
    TEXTURE *t;
    float c[4];

    if (w <= 0.0f || h <= 0.0f || a <= 0.0f || (t = OnTexture(tx)) == NULL)
        return;
    c[0] = rgb[0];
    c[1] = rgb[1];
    c[2] = rgb[2];
    c[3] = a;
    limeDrawSprite(t, OnX(x), OnY(y), OnW(w), OnH(h), u, v, du, dv, c);
}

/* a bar of metal, lying (OnMetal) or standing (OnMetalV); a tile every 64 */
static void OnMetal(float x, float y, float w, float h, int m, float a)
{
    OnSprite(TX_METAL, x, y, w, h, x / 64.0f, 0.02f, w / 64.0f, 0.96f, OnMat[m], a);
}

static void OnMetalV(float x, float y, float w, float h, int m, float a)
{
    OnSprite(TX_METALV, x, y, w, h, 0.02f, y / 64.0f, 0.96f, h / 64.0f, OnMat[m], a);
}

/* a frame `t` thick, of metal */
static void OnMetalFrame(float x, float y, float w, float h, float t, int m, float a)
{
    OnMetal(x, y, w, t, m, a);
    OnMetal(x, y + h - t, w, t, m, a);
    OnMetalV(x, y + t, t, h - 2.0f * t, m, a);
    OnMetalV(x + w - t, y + t, t, h - 2.0f * t, m, a);
}

/* any surface made metal: the sheen over it, a tile every 96 across */
static void OnSheen(float x, float y, float w, float h, float a)
{
    static const float white[3] = { 1.0f, 1.0f, 1.0f };
    OnSprite(TX_SHEEN, x, y, w, h, x / 160.0f, 0.01f, w / 160.0f, 0.98f, white, a);
}

/* weathered steel, a tile every 160 across, stretched down */
static void OnPlate(float x, float y, float w, float h, const float *rgb, float a)
{
    OnSprite(TX_PLATE, x, y, w, h, x / 160.0f, 0.01f, w / 160.0f, 0.98f, rgb, a);
}

static void OnStone(float x, float y, float w, float h, const float *rgb, float a)
{
    OnSprite(TX_STONE, x, y, w, h, x / 96.0f, y / 96.0f, w / 96.0f, h / 96.0f, rgb, a);
}

/* an ornament, mirrored across (fx) or down (fy), in a material or a colour */
static void OnOrnC(int cell, float x, float y, float w, float h, int fx, int fy,
                   const float *rgb, float a)
{
    float u = (float)cell * 0.25f, v = 0.0f, du = 0.25f, dv = 1.0f;
    if (fx) {
        u += 0.25f;
        du = -0.25f;
    }
    if (fy) {
        v = 1.0f;
        dv = -1.0f;
    }
    OnSprite(TX_ORN, x, y, w, h, u, v, du, dv, rgb, a);
}

static void OnOrn(int cell, float x, float y, float w, float h, int fx, int fy, int m, float a)
{
    OnOrnC(cell, x, y, w, h, fx, fy, OnMat[m], a);
}

/* a rivet: a dome of steel, lit from above */
static void OnRivet(float x, float y, float a)
{
    OnFill(x - 1.6f, y - 1.6f, 3.2f, 3.2f, 0.0f, 0.0f, 0.0f, 0.55f * a);
    OnFill(x - 1.2f, y - 1.2f, 2.4f, 2.4f, 0.42f, 0.43f, 0.44f, a);
    OnFill(x - 1.2f, y - 1.2f, 1.2f, 1.0f, 0.78f, 0.78f, 0.74f, 0.8f * a);
}

/* brushed steel: fine horizontal scratches over a surface */
static void OnBrushed(float x, float y, float w, float h, float a)
{
    float yy;
    int k = 0;
    for (yy = y + 2.0f; yy < y + h - 2.0f; yy += 2.6f, k++)
        OnFill(x + 1.0f + (float)((k * 37) % 11), yy, w - 2.0f - (float)((k * 53) % 17), 0.5f,
               k & 1 ? 0.0f : 1.0f, k & 1 ? 0.0f : 1.0f, k & 1 ? 0.0f : 0.96f,
               (k & 1 ? 0.06f : 0.025f) * a);
}

/* a plate's bevel: light on top and left, dark under and right */
static void OnBevel(float x, float y, float w, float h, float a)
{
    OnFill(x, y, w, 1.0f, 0.70f, 0.71f, 0.70f, 0.40f * a);
    OnFill(x, y + 1.0f, 0.8f, h - 2.0f, 0.60f, 0.61f, 0.60f, 0.25f * a);
    OnFill(x, y + h - 1.4f, w, 1.4f, 0.0f, 0.0f, 0.0f, 0.80f * a);
    OnFill(x + w - 1.0f, y + 1.0f, 1.0f, h - 2.0f, 0.0f, 0.0f, 0.0f, 0.55f * a);
}

/* A panel: a plate of aged steel, the petrol blue of old paint under it,
 * brushed, bevelled, framed in dark iron and riveted at the corners; `red`
 * puts a blood-red warning strip along its top. */
/* A panel: dark stone you can half see through, a thin double frame of
 * worn metal (MK Deception's ONLINE KOMBAT, Mary's reference), small
 * studs at its corners; `red` a blood-red line along its top. */
/* A panel: black glass over the mist, a fine silver frame and a dark line
 * inside it, small metal caps on its top corners (MK Deception's ONLINE
 * KOMBAT, Mary's references); `red` an oxblood line along its top. */
/* antique gold: a bar of it, lit on top, brown underneath */
static void OnGoldBar(float x, float y, float w, float h, float a)
{
    OnFill(x, y + h, w, 1.0f, 0.0f, 0.0f, 0.0f, 0.45f * a);              /* its shadow below */
    OnMetal(x, y, w, h, MT_GOLD, a);
    OnFill(x + 0.4f, y + 0.3f, w - 0.8f, h * 0.22f, 1.0f, 0.95f, 0.75f, 0.45f * a);   /* the lit lip */
    OnFill(x + 0.4f, y + h * 0.62f, w - 0.8f, h * 0.14f, 0.20f, 0.12f, 0.04f, 0.45f * a);
    OnFrame(x, y, w, h, 0.4f, 0.14f, 0.08f, 0.03f, 0.75f * a);
}

/* A panel: black, in a frame of antique gold whose top flares out at the
 * corners (MK Armageddon's ONLINE KOMBAT, Mary's reference); `red` an
 * oxblood line inside its top. */
static void OnPanel(float x, float y, float w, float h, float a, int red)
{
    /* dark stone, a little see-through so the stage shows (Mary), lit from
     * above and deeper at the bottom, shadowed inside its frame */
    static const float stone[3] = { 0.125f, 0.112f, 0.094f };
    static const float l0[4] = { 0.55f, 0.42f, 0.22f, 0.07f }, l1[4] = { 0.55f, 0.42f, 0.22f, 0.0f };
    static const float d0[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, d1[4] = { 0.0f, 0.0f, 0.0f, 0.35f };
    static const float rl[4] = { 0.62f, 0.12f, 0.07f, 1.0f };
    static const float rr[4] = { 0.36f, 0.06f, 0.04f, 0.0f };
    int i;

    OnShadow(x, y, w, h, a);
    OnStone(x, y, w, h, stone, 0.80f * a);
    OnVGrad(x, y, w, h * 0.35f, l0, l1, a);
    OnVGrad(x, y + h * 0.6f, w, h * 0.4f, d0, d1, a);
    for (i = 0; i < 3; i++)
        OnFrame(x + (float)i, y + (float)i, w - 2.0f * (float)i, h - 2.0f * (float)i, 1.0f,
                0.0f, 0.0f, 0.0f, (0.30f - 0.09f * (float)i) * a);
    /* the frame: dark bronze uprights and foot, a beam of aged gold on top,
     * a fine gold line inside -- all within the sides, so two panels side by
     * side do not run into each other (Mary) */
    OnMetalV(x - 2.0f, y, 2.4f, h, MT_BRONZE, a);
    OnMetalV(x + w - 0.4f, y, 2.4f, h, MT_BRONZE, a);
    OnFill(x - 2.0f, y, 0.4f, h, 0.06f, 0.04f, 0.02f, 0.8f * a);
    OnFill(x + w + 1.6f, y, 0.4f, h, 0.06f, 0.04f, 0.02f, 0.8f * a);
    OnFill(x - 1.6f, y, 0.5f, h, 1.0f, 0.88f, 0.62f, 0.30f * a);          /* light on the edges */
    OnFill(x + w - 0.4f, y, 0.5f, h, 1.0f, 0.88f, 0.62f, 0.22f * a);
    OnMetal(x - 2.0f, y + h - 0.4f, w + 4.0f, 2.0f, MT_BRONZE, a);
    OnFrame(x - 2.0f, y + h - 0.4f, w + 4.0f, 2.0f, 0.4f, 0.06f, 0.04f, 0.02f, 0.7f * a);
    OnGoldBar(x - 2.0f, y - 2.6f, w + 4.0f, 2.8f, a);
    OnFrame(x + 2.4f, y + 2.2f, w - 4.8f, h - 4.6f, 0.35f, 0.72f, 0.56f, 0.28f, 0.30f * a);
    /* the corners: gold brackets on top, bronze below */
    OnOrn(ORN_CORNER, x - 2.0f, y - 3.6f, 10.0f, 10.0f, 0, 0, MT_GOLD, a);
    OnOrn(ORN_CORNER, x + w - 8.0f, y - 3.6f, 10.0f, 10.0f, 1, 0, MT_GOLD, a);
    OnOrn(ORN_CORNER, x - 2.0f, y + h - 5.6f, 7.5f, 7.5f, 0, 1, MT_BRONZE, a);
    OnOrn(ORN_CORNER, x + w - 5.5f, y + h - 5.6f, 7.5f, 7.5f, 1, 1, MT_BRONZE, a);
    if (red)
        OnHGrad(x + 3.0f, y + 1.0f, w * 0.6f, 1.0f, rl, rr, a);
}
/* a separator: a fine gold line, fading out */
static void OnRule(float x, float y, float w, float a)
{
    static const float l0[4] = { 0.66f, 0.47f, 0.24f, 0.70f }, l1[4] = { 0.66f, 0.47f, 0.24f, 0.0f };
    static const float d0[4] = { 0.0f, 0.0f, 0.0f, 0.7f }, d1[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    static const float g0[4] = { 1.0f, 0.90f, 0.66f, 0.30f }, g1[4] = { 1.0f, 0.90f, 0.66f, 0.0f };
    OnHGrad(x, y - 0.6f, w, 0.6f, d0, d1, a);                             /* the groove cut */
    OnHGrad(x, y, w, 0.7f, l0, l1, a);
    OnHGrad(x, y + 0.7f, w, 0.6f, d0, d1, a);
    OnHGrad(x, y + 1.3f, w * 0.7f, 0.4f, g0, g1, a);                      /* its lit lower lip */
    OnOrn(ORN_SIGIL, x - 1.0f, y - 2.0f, 9.0f, 4.6f, 0, 0, MT_GOLD, a);
    if (w > 60.0f)
        OnOrn(ORN_STUD, x + w * 0.45f, y - 0.9f, 2.6f, 2.6f, 0, 0, MT_BRONZE, 0.7f * a);
}
/* Text: align 0 left, 1 centred, 2 right; `size` the font's scale (1 the
 * title's); shrunk to `maxw` units when wider. */
static void OnText(const char *s, float x, float y, int align, float size,
                   float maxw, const float *rgb, float a)
{
    float c[4] = { 1.0f, 1.0f, 1.0f, a }, k = FE_WidthScale * size;
    char *u = PortUC(s);

    if (a <= 0.0f)
        return;
    if (rgb) {
        c[0] = rgb[0];
        c[1] = rgb[1];
        c[2] = rgb[2];
    }
    if (maxw > 0.0f) {
        float w = limeGetStringWidth(&GameFont, u) * k;
        if (w > OnW(maxw) && w > 0.0f)
            k *= OnW(maxw) / w;
    }
    {
        float sh[4] = { 0.0f, 0.0f, 0.0f, 0.70f * a };
        limeDrawFONT(&GameFont, u, OnX(x) + OnW(0.7f), OnY(y) + OnH(0.9f), align, k, sh);
    }
    {
        float sh[4] = { 0.0f, 0.0f, 0.0f, 0.70f * a };
        limeDrawFONT(&GameFont, u, OnX(x) + OnW(0.7f), OnY(y) + OnH(0.9f), align, k, sh);
    }
    limeDrawFONT(&GameFont, u, OnX(x), OnY(y), align, k, c);
}

/* a player's name as the cards show it: upper case */
static const char *OnName(const char *s)
{
    static char b[4][40];
    static int k;
    char *o = b[k = (k + 1) & 3];
    int i;

    for (i = 0; s[i] && i < 39; i++)
        o[i] = s[i] >= 'a' && s[i] <= 'z' ? (char)(s[i] - 32) : s[i];
    o[i] = 0;
    return o;
}

static const float OnWhite[3] = { 0.94f, 0.91f, 0.83f };   /* bone */
static const float OnPale[3]  = { 0.86f, 0.85f, 0.80f };   /* silver */
static const float OnDim[3]   = { 0.66f, 0.66f, 0.62f };   /* stone */
static const float OnGold[3]  = { 1.0f, 0.60f, 0.20f };    /* industrial lamp */
static const float OnAmber[3] = { 0.84f, 0.66f, 0.34f };   /* aged gold: headings */
static const float OnRed[3]   = { 0.92f, 0.16f, 0.12f };   /* blood */
static const float OnGreen[3] = { 0.55f, 0.82f, 0.42f };   /* a signal lamp */

/* a section's heading: its title, a count after it, the line under it */
static void OnHeading(const char *title, int count, float x, float y, float w, float a)
{
    char line[64];

    if (count >= 0)
        snprintf(line, sizeof line, "%s  (%d)", title, count);
    else
        snprintf(line, sizeof line, "%s", title);
    {
        static const float d0[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, d1[4] = { 0.0f, 0.0f, 0.0f, 0.50f };
        OnMetal(x - 6.0f, y - 2.0f, w + 6.0f, 16.0f, MT_IRON, 0.95f * a);
        OnVGrad(x - 6.0f, y - 2.0f, w + 6.0f, 16.0f, d0, d1, a);
        OnFrame(x - 6.0f, y - 2.0f, w + 6.0f, 16.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.8f * a);
        OnFrame(x - 5.4f, y - 1.4f, w + 4.8f, 14.8f, 0.5f, 0.62f, 0.43f, 0.22f, 0.85f * a);
        OnMetalV(x - 5.4f, y - 1.4f, 1.8f, 14.8f, MT_BLOOD, a);
    }
    OnText(line, x, y, 0, 0.62f, w, OnAmber, a);
}

/* a state: a dot and its words */
static void OnStatus(const char *s, const float *rgb, float x, float y, float maxw,
                     float a, int pulse)
{
    float p = pulse ? 0.55f + 0.45f * sinf(PortOnlineT * 5.0f) : 1.0f;

    OnFill(x - 0.8f, y + 1.2f, 6.6f, 6.6f, rgb[0] * 0.3f, rgb[1] * 0.3f, rgb[2] * 0.3f, 0.6f * a * p);
    OnOrnC(ORN_STUD, x - 0.6f, y + 1.4f, 6.2f, 6.2f, 0, 0, rgb, a * p);
    OnText(s, x + 9.0f, y, 0, 0.40f, maxw - 9.0f, rgb, a);
}

/* ------------------------------------------------------------- buttons */

enum { BT_NORMAL, BT_MAIN, BT_OFF };

/* A button. Normal: navy; MAIN: red, the screen's main action; OFF: grey,
 * not pressable. Under the mouse it lights in blue, chosen with the keys or
 * the pad it is framed in red, pressed it sinks. 1 when it was pressed. */
/* A button's look, `st` its state as OnArea gives it (0 none, 1 under the
 * mouse, 2 the pad's choice, 3 pressed) and `lit` its light, 0..1 -- split
 * from OnButton for STAGE SELECT, which has its own touch (PortSkinButton) */
static void OnButtonLook(const char *text, float x, float y, float w, float h,
                         int kind, int st, float lit, float a)
{
    /* plates of black steel; MAIN, and the pad's choice, deep red; framed in
     * bronze, in gold under the mouse, for MAIN and when chosen */
    static const float h0[4] = { 0.80f, 0.58f, 0.28f, 0.26f }, h1[4] = { 0.40f, 0.26f, 0.10f, 0.08f };
    static const float mh0[4] = { 1.0f, 0.36f, 0.20f, 0.28f }, mh1[4] = { 0.50f, 0.10f, 0.05f, 0.08f };
    static const float dk0[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, dk1[4] = { 0.0f, 0.0f, 0.0f, 0.50f };
    static const float sk0[4] = { 0.0f, 0.0f, 0.0f, 0.55f }, sk1[4] = { 0.0f, 0.0f, 0.0f, 0.15f };
    static const float hot[3] = { 1.0f, 0.88f, 0.62f };
    int red;
    float dy = 0.0f, sz = h < 17.0f ? 0.44f : 0.58f;

    OnShadow(x, y, w, h, 0.6f * a);
    if (kind == BT_OFF) {               /* bare dark iron, its words faint */
        OnMetal(x, y, w, h, MT_IRON, 0.85f * a);
        OnVGrad(x, y, w, h, dk0, dk1, a);
        OnFrame(x, y, w, h, 0.8f, 0.0f, 0.0f, 0.0f, 0.8f * a);
        OnFrame(x + 0.8f, y + 0.8f, w - 1.6f, h - 1.6f, 0.4f, 0.40f, 0.40f, 0.40f, 0.30f * a);
        OnText(text, x + w * 0.5f, y + (h - (h < 17.0f ? 0.44f : 0.56f) * 24.0f) * 0.5f, 1,
               h < 17.0f ? 0.44f : 0.56f, w - 10.0f, OnDim, 0.55f * a);
        return;
    }
    red = kind == BT_MAIN || st == 2;
    OnMetal(x, y, w, h, red ? MT_BLOOD : MT_IRON, a);
    OnSheen(x, y, w, h, (st == 3 ? 0.3f : 0.6f) * a);
    if (st == 3) {                      /* pressed: the plate sinks */
        OnVGrad(x, y, w, h, sk0, sk1, a);
        OnFrame(x + 1.0f, y + 1.0f, w - 2.0f, h - 2.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.5f * a);
        dy = 0.8f;
    } else {
        OnVGrad(x, y, w, h, dk0, dk1, a);
        if (lit > 0.01f)
            OnVGrad(x, y, w, h, red ? mh0 : h0, red ? mh1 : h1, lit * a);
        OnFill(x + 1.0f, y + 0.8f, w - 2.0f, 0.5f, 1.0f, 0.95f, 0.85f, 0.16f * a);
    }
    if (st == 2) {                      /* the pad's or the keys' choice */
        static const float s0[4] = { 1.0f, 0.82f, 0.56f, 0.34f }, s1[4] = { 1.0f, 0.50f, 0.30f, 0.0f };
        float p = 0.7f + 0.3f * sinf(PortOnlineT * 6.0f), ch = h * 0.40f, cw = ch * 0.62f;
        OnVGrad(x + 1.0f, y + 1.0f, w - 2.0f, h * 0.5f, s0, s1, p * a);      /* lit from above */
        OnFill(x + 1.0f, y + 1.1f, w - 2.0f, 0.6f, 1.0f, 0.92f, 0.72f, 0.70f * a);
        OnGlow(x, y, w, h, 1.0f, 0.12f, 0.06f, a * p);
        OnMetalFrame(x, y, w, h, 1.1f, MT_GOLD, a);
        OnOrn(ORN_CHEVRON, x + 1.6f, y + (h - ch) * 0.5f, cw, ch, 0, 0, MT_GOLD, a);
        OnOrn(ORN_CHEVRON, x + w - 1.6f - cw, y + (h - ch) * 0.5f, cw, ch, 1, 0, MT_GOLD, a);
    } else if (st == 1 || st == 3 || kind == BT_MAIN)
        OnMetalFrame(x, y, w, h, 1.0f, MT_GOLD, st ? a : 0.85f * a);
    else
        OnMetalFrame(x, y, w, h, 0.9f, MT_BRONZE, 0.9f * a);
    OnFrame(x - 0.4f, y - 0.4f, w + 0.8f, h + 0.8f, 0.4f, 0.0f, 0.0f, 0.0f, 0.7f * a);
    OnText(text, x + w * 0.5f, y + (h - sz * 24.0f) * 0.5f + dy, 1, sz, w - 10.0f,
           st == 1 ? hot : OnWhite, a);
}

static int OnButton(int id, const char *text, float x, float y, float w,
                    float h, int kind, float a)
{
    int st = 0, hit = 0;
    float *lit = &PortOnlineLit[id];

    if (kind != BT_OFF)
        hit = OnArea(id, x, y, w, h, &st);
    *lit += ((st ? 1.0f : 0.0f) - *lit) * 0.35f / limeFPSScaleFactor;
    OnButtonLook(text, x, y, w, h, kind, st, *lit, a);
    return hit;
}

/* ----------------------------------------------------------- portraits */

/* A portrait, `size` square: its frame here, the picture by online_ui.c.
 * `code` "" for this player. `glow` 0 none, 1 blue, 2 red. */
static void OnPortrait(const char *code, float x, float y, float size, int glow, float a)
{
    static const float b0[4] = { 0.16f, 0.14f, 0.11f, 1.0f }, b1[4] = { 0.03f, 0.03f, 0.025f, 1.0f };
    int n = PortOnlinePicN;

    if (glow)
        OnGlow(x, y, size, size, glow == 2 ? 1.0f : 0.35f, glow == 2 ? 0.18f : 0.55f,
               glow == 2 ? 0.12f : 1.0f, a);
    OnShadow(x, y, size, size, a);
    OnVGrad(x - 1.6f, y - 1.6f, size + 3.2f, size + 3.2f, b0, b1, a);
    OnFrame(x - 1.6f, y - 1.6f, size + 3.2f, size + 3.2f, 0.8f,
            glow == 2 ? 1.0f : 0.55f, glow == 2 ? 0.35f : 0.68f, glow == 2 ? 0.28f : 1.0f,
            0.75f * a);
    if (n >= PORT_PICS)
        return;
    snprintf(PortOnlinePicCode[n], sizeof PortOnlinePicCode[n], "%s", code ? code : "");
    PortOnlinePicPx[n][0] = OnX(x);
    PortOnlinePicPx[n][1] = OnY(y);
    PortOnlinePicPx[n][2] = OnW(size);
    PortOnlinePicPx[n][3] = a;
    PortOnlinePicKind[n] = 0;
    PortOnlinePicN = n + 1;
}

/* The fighter alone -- the VERSUS art with its transparency -- `size`
 * square at (x, y): online_ui.c draws it, over everything. */
static void OnArt(const char *code, float x, float y, float size, float a)
{
    int n = PortOnlinePicN;

    if (n >= PORT_PICS)
        return;
    snprintf(PortOnlinePicCode[n], sizeof PortOnlinePicCode[n], "%s", code ? code : "");
    PortOnlinePicPx[n][0] = OnX(x);
    PortOnlinePicPx[n][1] = OnY(y);
    PortOnlinePicPx[n][2] = OnW(size);
    PortOnlinePicPx[n][3] = PortNoInput ? a * 0.4f : a;   /* under the gradient's window */
    PortOnlinePicKind[n] = 1;
    PortOnlinePicN = n + 1;
}

int port_online_friend_look(const char *code, int *icon, unsigned *color, int *dark,
                            unsigned *color2, int *angle, int *alt);

/* the player's look: their profile's gradient (struct profile's colour,
 * dark, color2 and angle), "" this player */
static void OnLook(const char *code, unsigned *color, int *dark, unsigned *color2, int *angle)
{
    *color = 0x203c90;
    *dark = 1;
    *color2 = 0;
    *angle = -1;
    extern int PortBandLook[6];
    if (code && code[0] == '@') {       /* PortSkinBandOf's: a look given */
        *color = (unsigned)PortBandLook[2];
        *dark = PortBandLook[3];
        *color2 = (unsigned)PortBandLook[4];
        *angle = PortBandLook[5];
        return;
    }
    if (code && code[0] == '*' && PortDraftOn) {     /* MY PROFILE's draft */
        *color = PortDraft.color;
        *dark = PortDraft.dark;
        *color2 = PortDraft.color2;
        *angle = PortDraft.angle;
    } else if (!code || !code[0] || code[0] == '*') {
        const struct profile *me = prof_get();
        if (me) {
            *color = me->color;
            *dark = me->dark;
            *color2 = me->color2;
            *angle = me->angle;
        }
    } else {
        int icon, alt;
        if (!port_online_friend_look(code, &icon, color, dark, color2, angle, &alt)) {
            *color = 0x203c90;
            *dark = 1;
            *color2 = 0;
            *angle = -1;
        }
    }
}

/* The profile's gradient over a box, exactly as the profile's icon draws its
 * sky (profiles.c prof_icon_rgba, the launcher's profileIcon.js): a custom
 * one with an angle runs from the colour to color2 along CSS's gradient line,
 * corner to corner; the others go down from a top to a middle to a bottom
 * colour. Both are linear between those points, so colours at the corners
 * (two bands for the second) give the very same picture. */
static void OnProfileSky(const char *code, float x, float y, float w, float h, float a)
{
    unsigned color, color2;
    int dark, angle, i;
    float c[3], c2[3], top[4], mid[4], bot[4];

    OnLook(code, &color, &dark, &color2, &angle);
    c[0] = (float)((color >> 16) & 255) / 255.0f;
    c[1] = (float)((color >> 8) & 255) / 255.0f;
    c[2] = (float)(color & 255) / 255.0f;
    c2[0] = (float)((color2 >> 16) & 255) / 255.0f;
    c2[1] = (float)((color2 >> 8) & 255) / 255.0f;
    c2[2] = (float)(color2 & 255) / 255.0f;
    if (dark == 2 && angle >= 0) {
        float r = (float)(angle % 360) * 3.14159265f / 180.0f;
        float W = OnW(w), H = OnH(h), ldx = sinf(r), ldy = -cosf(r);
        float half = (fabsf(W * ldx) + fabsf(H * ldy)) * 0.5f;
        static const float sx[4] = { -0.5f, 0.5f, 0.5f, -0.5f }, sy[4] = { -0.5f, -0.5f, 0.5f, 0.5f };
        float k[4][4];

        if (half <= 0.0f)
            half = 1.0f;
        for (i = 0; i < 4; i++) {
            float u = OnClamp((sx[i] * W * ldx + sy[i] * H * ldy) / (2.0f * half) + 0.5f);
            int j;
            for (j = 0; j < 3; j++)
                k[i][j] = c[j] + (c2[j] - c[j]) * u;
            k[i][3] = 1.0f;
        }
        OnGrad4(x, y, w, h, k[0], k[1], k[2], k[3], a);
        return;
    }
    for (i = 0; i < 3; i++) {
        if (dark == 2) {
            top[i] = c[i] + (1.0f - c[i]) * 0.2f;
            mid[i] = c[i] + (c2[i] - c[i]) * 0.5f;
            bot[i] = c2[i];
        } else if (dark) {
            top[i] = c[i] + (1.0f - c[i]) * 0.15f;
            mid[i] = c[i] + (c2[i] - c[i]) * 0.45f;
            bot[i] = c[i] + (c2[i] - c[i]) * 0.92f;
        } else {
            top[i] = c[i] + (c2[i] - c[i]) * 0.55f;
            mid[i] = c[i];
            bot[i] = c[i] * 0.7f;
        }
    }
    top[3] = mid[3] = bot[3] = 1.0f;
    OnVGrad(x, y, w, h * 0.5f, top, mid, a);
    OnVGrad(x, y + h * 0.5f, w, h * 0.5f, mid, bot, a);
}

/* A Player Banner's band: the player's own gradient over all of it, the
 * thin light of its top edge, the dark bottom edge, three strokes at the
 * right end; and the fighter, `art` high, standing on the band's bottom and
 * out of its left end and top. `st` the touch's state over it (OnArea),
 * `sel` the chosen one's light. */
static void OnBand(const char *code, float x, float y, float w, float h, float art,
                   float sel, int st, float a)
{
    /* Mary (0.4.2): the launcher's Player Banner (PlayerBanner.svelte) --
     * the player's gradient whole on brushed steel, the ends a little in
     * shade, a slow sheen; a gold bar along the top, the red line along the
     * foot, uprights of dark blued steel; the fighter stands out of it */
    static const float black[3] = { 0.0f, 0.0f, 0.0f };
    static const float e0[4] = { 0.0f, 0.0f, 0.0f, 0.30f }, e1[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    static const float r0[4] = { 0.88f, 0.25f, 0.18f, 1.0f }, r1[4] = { 0.42f, 0.04f, 0.02f, 1.0f };
    static const float s0[4] = { 0.36f, 0.43f, 0.53f, 1.0f }, s1[4] = { 0.12f, 0.15f, 0.20f, 1.0f };
    float ew = w * 0.14f;

    OnShadow(x, y, w, h, a);
    OnProfileSky(code, x, y, w, h, a);                  /* the colour, whole */
    /* the steel's grain only in shade, so the colour is never lightened
     * (Mary: "con el color del degradado igual, sin aclarar") */
    OnSprite(TX_GRAIN, x, y, w, h, x / 160.0f, 0.01f, w / 160.0f, 0.98f, black, 0.45f * a);
    OnHGrad(x, y, ew, h, e0, e1, a);                    /* the ends in shade */
    OnHGrad(x + w - ew, y, ew, h, e1, e0, a);
    {
        /* the launcher's slow light across the metal: every 7 seconds a
         * soft band crosses, still the rest of the time */
        float ph = fmodf(PortOnlineT, 7.0f) / 7.0f;
        if (ph > 0.55f) {
            float k = (ph - 0.55f) / 0.45f, hw = w * 0.10f;
            float cx = x - hw + k * (w + 2.0f * hw), sw = hw / 8.0f;
            int j;
            for (j = -8; j < 8; j++) {
                float sx = cx + (float)j * sw, ex = sx + sw, d = fabsf((float)j + 0.5f) / 8.0f;
                if (sx < x) sx = x;
                if (ex > x + w) ex = x + w;
                if (ex > sx)
                    OnFill(sx, y, ex - sx, h, 1.0f, 1.0f, 1.0f, 0.24f * (1.0f - d) * a);
            }
        }
    }
    OnFrame(x + 1.4f, y + 1.4f, w - 2.8f, h - 2.8f, 0.4f, 0.0f, 0.0f, 0.0f, 0.25f * a);
    /* the uprights: dark blued steel, lit on their inner edge */
    OnHGrad(x - 1.6f, y, 1.6f, h, s0, s1, a);
    OnHGrad(x + w, y, 1.6f, h, s1, s0, a);
    OnFill(x - 1.6f, y, 0.4f, h, 0.0f, 0.0f, 0.0f, 0.8f * a);
    OnFill(x + w + 1.2f, y, 0.4f, h, 0.0f, 0.0f, 0.0f, 0.8f * a);
    /* the red line under, the gold bar on top, past the uprights */
    OnVGrad(x - 1.6f, y + h - 0.4f, w + 3.2f, 1.6f, r0, r1, a);
    OnFill(x - 1.6f, y + h + 1.2f, w + 3.2f, 0.8f, 0.0f, 0.0f, 0.0f, 0.5f * a);
    OnGoldBar(x - 2.4f, y - 2.0f, w + 4.8f, 2.4f, a);
    if (st == 2) {
        OnGlow(x, y, w, h, 1.0f, 0.18f, 0.12f, a);
        OnFrame(x, y, w, h, 1.0f, 1.0f, 0.30f, 0.22f, a);
    } else if (st == 1)
        OnFrame(x, y, w, h, 1.0f, 1.0f, 0.75f, 0.35f, 0.9f * a);
    else if (sel > 0.5f)
        OnFrame(x, y, w, h, 1.2f, 0.95f, 0.18f, 0.10f, 0.9f * sel * a);
    if (sel > 0.01f)
        OnFill(x, y, 3.0f, h, 1.0f, 0.22f, 0.15f, sel * a);
    OnArt(code, x - art * 0.08f, y + h - art, art, a);
}

/* where a banner's words start: past the fighter */
static float OnBandText(float art) { return art * 0.80f; }

/* A player's banner in a list, `h` high: the fighter standing out of it,
 * the name, the state. `sel` the chosen one's light (0..1). 1 when the
 * banner itself was pressed. */
static int OnCard(int id, const char *code, const char *name, const char *state,
                  const float *state_rgb, int pulse, float x, float y, float w,
                  float h, float sel, float a)
{
    int st = 0, hit = OnArea(id, x, y, w, h, &st);
    float *lit = &PortOnlineLit[id], art = h * 1.30f, tx = x + OnBandText(art);

    *lit += ((st ? 1.0f : 0.0f) - *lit) * 0.35f / limeFPSScaleFactor;
    OnBand(code, x, y, w, h, art, sel, st, a);
    OnText(OnName(name), tx, y + (state ? 3.0f : (h - 15.0f) * 0.5f), 0, 0.70f,
           w - (tx - x) - 100.0f, OnWhite, a);
    if (state)
        OnStatus(state, state_rgb, tx, y + h - 13.0f, w - (tx - x) - 100.0f, a, pulse);
    return hit;
}

/* A line of the game's own text (GameText id), shrunk to `maxw` units. */
static void OnTextG(long id, float x, float y, float size, float maxw, const float *rgb, float a)
{
    float c[4] = { rgb[0], rgb[1], rgb[2], a }, k = FE_WidthScale * size;
    const char *u = GameText(id);
    float w = limeGetStringWidth(&GameFont, u) * k;

    if (maxw > 0.0f && w > OnW(maxw) && w > 0.0f)
        k *= OnW(maxw) / w;
    limeDrawFONT(&GameFont, u, OnX(x), OnY(y), 0, k, c);
}

int mpeos_players(void);                /* runtime/mp_eos.c: -1 not known */

/* ------------------------------------------------------------- the data */

/* friends.txt's entries, by kind (gamecode_stubs.c): 0 a friend, 1 their
 * invite to a fight, 2 their friend request, 3 this player's request */
enum { FK_FRIEND, FK_INVITE, FK_IN, FK_OUT };

static int PortOnlineIsDropped(const char *code)
{
    int i;
    for (i = 0; i < 8; i++)
        if (PortOnlineDroppedT[i] > 0.0f && !strcmp(PortOnlineDropped[i], code))
            return 1;
    return 0;
}

/* hidden here at once, until the launcher's next list (30 s at most) */
static void PortOnlineDrop(const char *code)
{
    int i, k = 0;
    for (i = 1; i < 8; i++)
        if (PortOnlineDroppedT[i] < PortOnlineDroppedT[k])
            k = i;
    snprintf(PortOnlineDropped[k], sizeof PortOnlineDropped[k], "%s", code);
    PortOnlineDroppedT[k] = 1800.0f;
}

/* the entries of one kind, those acted on here left out */
static int PortOnlineList(int kind, char code[][16], char name[][32], int max)
{
    char c[16], nm[32];
    int i, n = 0, k;

    for (i = 0; n < max && port_online_friend(i, c, nm, &k); i++) {
        if (k != kind || PortOnlineIsDropped(c))
            continue;
        snprintf(code[n], 16, "%s", c);
        snprintf(name[n], 32, "%s", nm[0] ? nm : c);
        n++;
    }
    return n;
}

static int PortOnlineHas(int kind, const char *code)
{
    char c[24][16], nm[24][32];
    int i, n = PortOnlineList(kind, c, nm, 24);
    for (i = 0; i < n; i++)
        if (!strcmp(c[i], code))
            return 1;
    return 0;
}
#define PortOnlineInviting(code) PortOnlineHas(FK_INVITE, code)

static void PortOnlineFind(void);
static int  PortOnlineListening;

static void PortOnlineInvite(const char *code, const char *name)
{
    port_online_tell("invite", code);
    snprintf(PortOnlineSentTo, sizeof PortOnlineSentTo, "%s", code);
    snprintf(PortOnlineSentName, sizeof PortOnlineSentName, "%s", name);
    PortOnlineSent = 600.0f;
}

static void PortOnlineJoin(const char *code)
{
    port_online_tell("join", code);
    strcpy(PortOnlineCode, code);
    PortOnlineFind();
    PortOnlineSection = OS_HOME;
    PortOnlineFade = 0.0f;
}

/* a card's entrance: in turn, sliding in from the left */
static float OnEnter(int i, float *dx)
{
    float t = OnClamp(PortOnlineFade * 1.8f - (float)i * 0.14f);
    t = 1.0f - (1.0f - t) * (1.0f - t);
    *dx = (1.0f - t) * -16.0f;
    return t;
}

static void PortOnlineFind(void)
{
    if (strlen(PortOnlineCode) == 14) {
        mpnet_find(PortOnlineCode);
        PortOnlineListening = 0;
    }
}

/* -------------------------------------------------------- notifications
 *
 * Friend requests and fight invites waiting. One seen -- its list opened --
 * is remembered (gamecode_stubs.c, online_seen.txt) and no longer counts as
 * new; a new one shows a notice for four seconds, once. */
int  port_online_seen_has(const char *code);
void port_online_seen_add(const char *code);

static char  PortToast[64];
static float PortToastT;
static char  PortToastKnown[32][16];
static int   PortToastKnownN;

static void PortOnlineNotices(void)
{
    char c[24][16], nm[24][32];
    int kind, i, j, n;

    for (kind = FK_INVITE; kind <= FK_IN; kind++) {
        n = PortOnlineList(kind, c, nm, 24);
        for (i = 0; i < n; i++) {
            char key[16];
            snprintf(key, sizeof key, "%c%.13s", kind == FK_IN ? 'R' : 'I', c[i]);
            for (j = 0; j < PortToastKnownN; j++)
                if (!strcmp(PortToastKnown[j], key))
                    break;
            if (j < PortToastKnownN)
                continue;
            if (PortToastKnownN < 32)
                snprintf(PortToastKnown[PortToastKnownN++], 16, "%s", key);
            if (port_online_seen_has(key))
                continue;
            snprintf(PortToast, sizeof PortToast, "%s %s", OnName(nm[i]),
                     kind == FK_IN ? PortFrTx("QUIERE SER TU AMIGO", "WANTS TO BE YOUR FRIEND")
                                   : PortFrTx("TE INVITA A UN COMBATE", "INVITES YOU TO A FIGHT"));
            PortToastT = 240.0f;
        }
    }
}

/* how many of a kind wait, and how many of them are new */
static int PortOnlineWaiting(int kind, int *fresh)
{
    char c[24][16], nm[24][32];
    int i, n = PortOnlineList(kind, c, nm, 24);

    for (i = 0; i < n; i++) {
        char key[16];
        snprintf(key, sizeof key, "%c%.13s", kind == FK_IN ? 'R' : 'I', c[i]);
        if (!port_online_seen_has(key))
            ++*fresh;
    }
    return n;
}

/* the list is open: its entries are seen */
static void PortOnlineMarkSeen(int kind)
{
    char c[24][16], nm[24][32];
    int i, n = PortOnlineList(kind, c, nm, 24);

    for (i = 0; i < n; i++) {
        char key[16];
        snprintf(key, sizeof key, "%c%.13s", kind == FK_IN ? 'R' : 'I', c[i]);
        if (!port_online_seen_has(key))
            port_online_seen_add(key);
    }
}

/* ------------------------------------------------------------ text boxes */

static int PortOnlineEdit;              /* the box taking the keys, 0 none */

/* one typed character into a player ID: letters and digits, upper case, the
 * dashes put in (XXXX-XXXX-XXXX) */
static void OnTypeCode(char *buf, int c)
{
    size_t n = strlen(buf);

    if (c >= 'a' && c <= 'z')
        c -= 32;
    if (!((c >= '0' && c <= '9') || (c >= 'A' && c <= 'Z')) || n >= 14)
        return;
    if (n == 4 || n == 9)
        buf[n++] = '-';
    buf[n++] = (char)c;
    buf[n] = 0;
}

/* what a box takes: a name (what the game's font draws, no '|', the
 * profile's separator), a player ID, a colour's hex (#RRGGBB, upper case),
 * digits, or a CSS gradient (MY PROFILE's advanced options) */
enum { TB_NAME, TB_ID, TB_HEX, TB_NUM, TB_CSS };

/* the character a box of this kind stores for c, 0 none */
static int OnBoxTakes(int kind, int c)
{
    switch (kind) {
    case TB_HEX:
        if (c >= 'a' && c <= 'f')
            c -= 32;
        return (c >= '0' && c <= '9') || (c >= 'A' && c <= 'F') || c == '#' ? c : 0;
    case TB_NUM:
        return c >= '0' && c <= '9' ? c : 0;
    case TB_CSS:
        if (c >= 'A' && c <= 'Z')
            c += 32;
        return c >= 0x20 && c < 0x7f && c != '|' ? c : 0;
    default:
        return c >= 0x20 && c < 0x7f && c != '|' ? c : 0;
    }
}

/* The pad's keys for a player ID (OnTextBox): with late 0 they are
 * buttons, tested and drawn in the screen's pass; with late 1 drawn again
 * over everything -- the portraits online_ui.c puts over the frame
 * included (Mary: the keyboard over every layer) -- by PortOskLate. */
static float PortOskX, PortOskY;
static int OnOskKeys(int late, char *buf, int r, float a)
{
    static const char keys[] = "1234567890QWERTYUIOPASDFGHJKLZXCVBNM";
    static const float in_row[4] = { 0.0f, 0.0f, 0.5f, 0.0f };   /* the lower rows set in */
    float kw = 24.0f, kh = 19.0f, g = 2.0f, px = PortOskX, py = PortOskY;
    float pw = 10.0f * (kw + g) + 10.0f, ph = 4.0f * (kh + g) + 10.0f;
    float ky = py + 5.0f + 3.0f * (kh + g);
    int i;

    OnPanel(px, py, pw, ph, a, 1);
    for (i = 0; i < 38; i++) {
        char t[2] = { i < 36 ? keys[i] : 0, 0 };
        const char *lab = i < 36 ? t : i == 36 ? PortFrTx("BORRAR", "DEL") : "OK";
        float kx, y, w = kw;
        int kind = i == 37 ? BT_MAIN : BT_NORMAL;

        if (i < 36) {                   /* rows of 10, 10, 9 and 7 */
            int row = i < 10 ? 0 : i < 20 ? 1 : i < 29 ? 2 : 3;
            int col = i - (row == 0 ? 0 : row == 1 ? 10 : row == 2 ? 20 : 29);
            kx = px + 5.0f + ((float)col + in_row[row]) * (kw + g);
            y = py + 5.0f + (float)row * (kh + g);
        } else {
            kx = px + 5.0f + (i == 36 ? 7.0f * (kw + g) : 8.5f * (kw + g) + g);
            y = ky;
            w = i == 36 ? kw * 1.5f : kw * 1.5f - g;
        }
        if (late) {
            float lit = PortOnlineLit[OB_OSK0 + i];
            OnButtonLook(lab, kx, y, w, kh, kind, lit > 0.5f ? 2 : 0, lit, a);
        } else if (OnButton(OB_OSK0 + i, lab, kx, y, w, kh, kind, a)) {
            size_t k = strlen(buf);
            if (i < 36)
                OnTypeCode(buf, keys[i]);
            else if (i == 36 && k > 0) {
                buf[--k] = 0;
                if (k > 0 && buf[k - 1] == '-')
                    buf[--k] = 0;
            } else if (i == 37) {
                PortOnlineEdit = 0;
                r = 2;
            }
        }
    }
    return r;
}

/* game_main.c, after the frame's last layer: the pad's keys again, on top */
void PortOskLate(void)
{
    if (!PortOskNow || CurrentTask != 3)
        return;
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    OnOskKeys(1, NULL, 0, 1.0f);
}

/* A box to type in, of kind `code` (TB_*), `max` characters. A click gives
 * it the keys, Esc or Enter gives them back. 2 when Enter was pressed in
 * it. */
static int OnTextBox(int id, char *buf, int max, int code, float x, float y, float w,
                     float h, const char *hint, float a)
{
    static const float k0[4] = { 0.0f, 0.0f, 0.0f, 0.95f }, k1[4] = { 0.09f, 0.08f, 0.065f, 0.92f };   /* a well cut in black steel */
    int st, on, r = 0;
    char line[112];

    if (OnArea(id, x, y, w, h, &st)) {
        float hx, hy;
        PortOnlineEdit = id;
        /* the pad's keys only when the pad chose it; a click types on the
         * keyboard (Mary) */
        PortOskBy = pad_nav_hover(&hx, &hy) ? id : 0;
    }
    on = PortOnlineEdit == id;
    OnVGrad(x, y, w, h, k0, k1, a);
    OnFill(x, y, w, 1.2f, 0.0f, 0.0f, 0.0f, 0.6f * a);              /* sunk: shade under its top */
    OnFill(x, y + h - 0.6f, w, 0.6f, 1.0f, 0.88f, 0.62f, 0.18f * a);
    if (on) {
        char ch[8];
        int n;

        OnGlow(x, y, w, h, 1.0f, 0.18f, 0.12f, a);
        OnFrame(x, y, w, h, 1.2f, 1.0f, 0.30f, 0.22f, a);
        while ((n = plat_text_take(ch, sizeof ch)) > 0) {
            size_t k = strlen(buf);
            if (ch[0] == 8) {           /* Backspace */
                if (k > 0)
                    buf[--k] = 0;
                if (code == TB_ID && k > 0 && buf[k - 1] == '-')
                    buf[--k] = 0;
            } else if (ch[0] == 13) {   /* Enter */
                r = 2;
                PortOnlineEdit = 0;
            } else if (ch[0] == 27) {   /* Esc */
                PortOnlineEdit = 0;
            } else if (ch[0] == 22) {   /* Ctrl+V */
                char clip[96];
                int i;
                if (plat_clipboard_text(clip, sizeof clip) > 0) {
                    if (code)
                        buf[0] = 0;
                    i = 0;
                    if (code == TB_ID) {        /* "umk3:CODE", as the log has it */
                        while (clip[i] == ' ')
                            i++;
                        if ((clip[i] | 32) == 'u' && (clip[i + 1] | 32) == 'm'
                            && (clip[i + 2] | 32) == 'k' && clip[i + 3] == '3' && clip[i + 4] == ':')
                            i += 5;
                    }
                    for (; clip[i]; i++) {
                        int c = OnBoxTakes(code, (unsigned char)clip[i]);
                        k = strlen(buf);
                        if (code == TB_ID)
                            OnTypeCode(buf, (unsigned char)clip[i]);
                        else if ((int)k < max && c) {
                            buf[k] = (char)c;
                            buf[k + 1] = 0;
                        }
                    }
                }
            } else if (n == 1) {
                int c = OnBoxTakes(code, (unsigned char)ch[0]);
                if (code == TB_ID)
                    OnTypeCode(buf, (unsigned char)ch[0]);
                else if ((int)k < max && c) {
                    buf[k] = (char)c;
                    buf[k + 1] = 0;
                }
            }
        }
    } else if (st)
        OnMetalFrame(x, y, w, h, 1.2f, MT_GOLD, a);
    else
        OnMetalFrame(x, y, w, h, 0.9f, MT_BRONZE, 0.9f * a);
    /* With the pad, a player ID is typed on keys of its own (Mary: the
     * online menus with a pad): letters and digits, DEL and OK -- OK
     * searches, as Enter does; the pad's B closes it (FE_Task_Online). */
    if (on && code == TB_ID && PortOskBy == id) {
        float pw = 10.0f * 26.0f + 10.0f, ph = 4.0f * 21.0f + 10.0f;
        PortOskX = x + (w - pw) * 0.5f;
        PortOskY = y - ph - 4.0f >= 26.0f ? y - ph - 4.0f : y + h + 4.0f;
        PortOskNow = 1;
        PortOskDrawing = 1;
        r = OnOskKeys(0, buf, r, a);
        PortOskDrawing = 0;
    }
    PortOnlineBlink += 0.025f / limeFPSScaleFactor;
    if (PortOnlineBlink > 2.0f)
        PortOnlineBlink -= 2.0f;
    if (!buf[0] && !on)
        OnText(hint, x + w * 0.5f, y + (h - 12.0f) * 0.5f, 1, 0.42f, w - 8.0f, OnDim, a);
    else {
        snprintf(line, sizeof line, "%s%s", code == TB_NAME ? OnName(buf) : buf,
                 on && PortOnlineBlink > 1.0f ? "_" : "");
        OnText(line, x + w * 0.5f, y + (h - (h > 24.0f ? 18.0f : 15.0f)) * 0.5f, 1,
               h > 24.0f ? 0.92f : 0.66f, w - 8.0f, OnWhite, a);
    }
    return r;
}

/* ---------------------------------------------------- the profile's draft
 *
 * MY PROFILE edits a copy; SAVE puts it in profiles.ini (and asks the
 * account for the name through the launcher), CANCEL drops it, DEFAULTS puts
 * the look back as a new profile has it. The favourite fighter and the
 * avatar are two settings: one never moves the other. */
static char  PortDraftMsg[80];
static float PortDraftMsgT;
static int   PortDraftMsgBad;
static int   PortDraftWaitName;         /* a rename asked, its answer awaited */
static char  PortDraftOldName[PROF_NAME_MAX * 4 + 1];
static int   PortGallery;               /* the favourite's gallery, open */
/* the draft's look for online_ui.c (the pictures of code "*"): icon, alt,
 * colour, dark, color2, angle */
int PortOnlineDraftLook[6];

static void PortDraftBegin(void)
{
    const struct profile *me = prof_get();
    if (me) {
        PortDraft = *me;
        PortDraftOn = 1;
    }
}

static void OnSay(const char *s, int bad)
{
    snprintf(PortDraftMsg, sizeof PortDraftMsg, "%s", s);
    PortDraftMsgT = 360.0f;
    PortDraftMsgBad = bad;
}



/* -------------------------------------------------------------- sections */

/* the game's own statistics (statsdata, the STATS screen's): the long at i */
static long OnStat(int i)
{
    return ((const long *)Stats)[i];
}

/* no account, or none to show: what to do instead */
static void PortOnlineEmpty(const char *title, const char *hint, float x, float y, float w,
                            float a)
{
    OnText(title, x + w * 0.5f, y, 1, 0.62f, w - 20.0f, OnPale, a);
    OnText(hint, x + w * 0.5f, y + 20.0f, 1, 0.42f, w - 20.0f, OnDim, a);
}

static void PortOnlineOpenSub(int sub)
{
    PortOnlineSection = OS_PROFILE;
    PortOnlineSub = sub;
    PortOnlineFade = 0.0f;
    PortOnlinePage = 0;
    PortOnlineEdit = 0;
}

static void PortOnlineHome(float cx, float cw, float a, int searching, int nfr, int nreq)
{
    const struct profile *me = prof_get();
    float art = 108.0f, by = 64.0f, bh = 98.0f;
    float tx = cx + OnBandText(art), sx = cx + cw * 0.52f, sw = cw - (sx - cx) - 14.0f;
    float fw = cw * 0.60f, rx = cx + fw + 8.0f, rw = cw - fw - 8.0f;
    float bx = cx + 14.0f, bw = fw - 28.0f;
    int st, net = mpnet_internet(), i, fav = -1, players = mpeos_players();
    long best = 0;
    char line[64];

    /* ---- the player's banner: the fighter, the name, the statistics.
     * A click on it opens MY PROFILE. ---- */
    if (OnArea(OB_HOMEBAN, cx, by, sx - cx - 12.0f, bh - 24.0f, &st))
        PortOnlineOpenSub(PS_ME);
    OnBand("", cx, by, cw, bh, art, 0.0f, st == 2 ? 2 : st ? 1 : 0, a);
    OnText(OnName(me ? me->name : ""), tx, by + 7.0f, 0, 1.05f, sx - tx - 10.0f, OnWhite, a);
    {
        static const float r0[4] = { 1.0f, 0.18f, 0.10f, 0.95f }, r1[4] = { 1.0f, 0.18f, 0.10f, 0.0f };
        OnHGrad(tx, by + 29.0f, (sx - tx) * 0.8f, 1.2f, r0, r1, a);
    }
    if (net == 2)
        OnStatus(PortFrTx("EN L\xc3\x8dNEA", "ONLINE"), OnGreen, tx, by + 34.0f, 120.0f, a, 0);
    else
        OnStatus(PortFrTx("SOLO RED LOCAL", "LOCAL NETWORK ONLY"), OnDim, tx, by + 34.0f, 140.0f,
                 a, net == 1);
    OnText(PortFrTx("ID DE JUGADOR", "PLAYER ID"), tx, by + 52.0f, 0, 0.36f, 120.0f, OnDim, a);
    OnText(me ? me->id : "", tx, by + 62.0f, 0, 0.62f, sx - tx - 100.0f, OnGold, a);
    if (OnButton(OB_COPY, PortOnlineWord(PortOnlineCopied > 0.0f ? OT_COPIED : OT_COPY),
                 tx, by + 76.0f, 84.0f, 17.0f, BT_NORMAL, a) && me) {
        plat_clipboard_set(me->id);
        PortOnlineCopied = 120.0f;
    }
    if (PortOnlineCopied > 0.0f)
        PortOnlineCopied -= 1.0f / limeFPSScaleFactor;

    /* the statistics this game keeps (the STATS screen's); this computer's
     * save, the account's when logged in */
    {
        static const int rows[6] = { 3, 4, 0, 5, 6, 11 };
        float colw = sw / 3.0f;

        OnFill(sx - 8.0f, by + 8.0f, 0.8f, bh - 16.0f, 0.55f, 0.70f, 1.0f, 0.25f * a);
        OnText(PortFrTx("ESTAD\xc3\x8dSTICAS", "STATISTICS"), sx, by + 6.0f, 0, 0.42f, sw, OnPale, a);
        for (i = 15; i < 15 + 23; i++)          /* the favourite, as FE_Task_Stats finds it */
            if (OnStat(i) > best) {
                best = OnStat(i);
                fav = i - 15;
            }
        for (i = 0; i < 6; i++) {
            float x = sx + colw * (float)(i % 3), y = by + 24.0f + (float)(i / 3) * 34.0f;
            int r = rows[i];

            /* Mary: "victories" and "losses", not the STATS screen's
             * "human wins / human loss" */
            if (r == 3)
                OnText(PortFrTx("VICTORIAS", "WINS"), x, y, 0, 0.30f, colw - 6.0f, OnDim, a);
            else if (r == 4)
                OnText(PortFrTx("DERROTAS", "LOSSES"), x, y, 0, 0.30f, colw - 6.0f, OnDim, a);
            else if (r == 11)
                OnText(PortFrTx("M\xc3\x81S JUGADO", "MOST PLAYED"), x, y, 0, 0.30f, colw - 6.0f, OnDim, a);
            else
                OnTextG(StatsNames[r], x, y, 0.30f, colw - 6.0f, OnDim, a);
            if (r == 11)
                OnText(fav >= 0 ? CharacterNames[fav] : "-", x, y + 11.0f, 0, 0.56f, colw - 6.0f,
                       OnWhite, a);
            else {
                snprintf(line, sizeof line, "%ld", OnStat(r));
                OnText(line, x, y + 10.0f, 0, 0.72f, colw - 6.0f, OnWhite, a);
            }
        }
    }

    /* ---- FIND BY CODE ---- */
    OnPanel(cx, 170.0f, fw, 106.0f, a, 1);
    OnHeading(PortFrTx("BUSCAR POR C\xc3\x93" "DIGO", "FIND BY CODE"), -1, cx + 10.0f, 175.0f,
              fw - 20.0f, a);
    OnText(PortOnlineWord(OT_OTHER), cx + fw * 0.5f, 195.0f, 1, 0.40f, fw - 20.0f, OnDim, a);
    if (OnTextBox(OB_BOX, PortOnlineCode, 14, 1, bx, 206.0f, bw, 26.0f,
                  pad_nav_device() == 1
                  ? PortFrTx("PULSA PARA ESCRIBIR CON EL MANDO", "PRESS TO TYPE WITH THE PAD")
                  : PortFrTx("HAZ CLIC PARA ESCRIBIR, O CTRL+V", "CLICK TO TYPE, OR CTRL+V"), a) == 2
        && !searching)
        PortOnlineFind();
    OnText(PortOnlineEdit == OB_BOX ? PortOnlineWord(OT_HINT)
           : PortFrTx("EL ID DE JUGADOR DE QUIEN QUIERES ENFRENTAR",
                      "THE PLAYER ID OF WHO YOU WANT TO FIGHT"),
           cx + fw * 0.5f, 236.0f, 1, 0.36f, fw - 20.0f, OnDim, a);
    if (OnButton(OB_FIND, PortOnlineWord(OT_FIND), cx + fw * 0.5f - 85.0f, 248.0f, 170.0f,
                 23.0f, searching || strlen(PortOnlineCode) != 14 ? BT_OFF : BT_MAIN, a))
        PortOnlineFind();

    /* ---- the state of things: what is, not more buttons ---- */
    OnPanel(rx, 170.0f, rw, 106.0f, a, 0);
    OnHeading(PortFrTx("ESTADO", "STATUS"), -1, rx + 10.0f, 175.0f, rw - 20.0f, a);
    {
        static const int net_text[4] = { OT_NET_OFF, OT_NET_WAIT, OT_NET_ON, OT_NET_FAIL };
        if (net >= 0 && net < 4)
            OnStatus(PortOnlineWord(net_text[net]), net == 2 ? OnGreen : net == 1 ? OnGold : OnDim,
                     rx + 12.0f, 196.0f, rw - 24.0f, a, net == 1);
    }
    if (players >= 0) {
        snprintf(line, sizeof line, "%s: %d%s", PortFrTx("JUGADORES EN L\xc3\x8dNEA", "PLAYERS ONLINE"),
                 players, players >= 200 ? "+" : "");
        OnStatus(line, OnGreen, rx + 12.0f, 214.0f, rw - 24.0f, a, 0);
    } else
        OnStatus(PortFrTx("JUGADORES EN L\xc3\x8dNEA: -", "PLAYERS ONLINE: -"), OnDim,
                 rx + 12.0f, 214.0f, rw - 24.0f, a, 0);
    snprintf(line, sizeof line, "%s: %d", PortFrTx("AMIGOS", "FRIENDS"), nfr);
    OnText(line, rx + 12.0f, 236.0f, 0, 0.44f, rw - 24.0f, OnPale, a);
    snprintf(line, sizeof line, "%s: %d", PortFrTx("SOLICITUDES", "REQUESTS"), nreq);
    OnText(line, rx + 12.0f, 254.0f, 0, 0.44f, rw - 24.0f, nreq ? OnRed : OnPale, a);
}

/* ------------------------------------------------------ PROFILE: MY PROFILE */

/* ------------------------------------------------ PERSONAL: the gradient's window
 *
 * The launcher's picker (GradientPicker.svelte, Mary's design; in the
 * settings menu as settings_menu.c gp_*) in this screen's dress: opened by
 * PERSONAL over MY PROFILE, the rest darkened. On top the banner as others
 * will see it; the dial (0 up, clockwise; dragged, or the arrows by 5);
 * FROM and TO, the one chosen typed in hex; the presets (UMK3's colours,
 * Mary: no pink); the CSS, typed, copied, cleared; SAVE keeps the profile,
 * CANCEL puts the gradient back as it was when the window opened. */

static const struct { const char *name; unsigned from, to; int angle; } PortGradPresets[] = {
    { "MIDNIGHT",      0x101B35, 0x263D75, 180 },
    { "ICE STORM",     0x183B63, 0x65A9D5, 135 },
    { "BLOOD",         0x310D19, 0xA3223D, 180 },
    { "SPECTRAL",      0x24143F, 0x7544A8, 135 },
    { "VENOM",         0x102C25, 0x278C68, 160 },
    { "INFERNO",       0x3B160F, 0xB34B23, 200 },
    { "ANCIENT GOLD",  0x3D3018, 0xA88A42, 135 },
    { "SILVER",        0x303944, 0x8999AA, 180 },
    { "CRIMSON NIGHT", 0x130E1B, 0x79243F, 135 },
    { "ELECTRIC BLUE", 0x101F49, 0x2679B8, 90 },
    { "BLACK",         0x000000, 0x000000, 180 },
    { "NAVY",          0x101B35, 0x101B35, 180 },
    { "CRIMSON",       0x79243F, 0x79243F, 180 },
    { "GOLD",          0xA88A42, 0xA88A42, 180 },
    { "STEEL",         0x8999AA, 0x8999AA, 180 },
    { "WHITE",         0xFFFFFF, 0xFFFFFF, 180 },
};
#define PORT_GRAD_PRESETS ((int)(sizeof PortGradPresets / sizeof PortGradPresets[0]))

/* the gradient as the launcher's picker writes it (gp_state): two colours
 * and an angle, or one colour */
static void OnGradCss(const struct profile *p, char *out, int n)
{
    unsigned from, to;
    int angle = 180;

    if (p->dark == 2 && p->angle >= 0) {
        from = p->color;
        to = p->color2;
        angle = p->angle;
    } else {
        from = p->dark == 0 ? p->color2 : p->color;
        to = p->dark == 0 ? p->color : p->color2;
    }
    if ((from & 0xffffff) == (to & 0xffffff))
        snprintf(out, (size_t)n, "#%06x", from & 0xffffff);
    else
        snprintf(out, (size_t)n, "linear-gradient(%ddeg, #%06x, #%06x)", angle, from & 0xffffff,
                 to & 0xffffff);
}

/* "#RGB" or "#RRGGBB" to a colour; 0 when it is not one */
static int OnParseHex(const char *s, unsigned *c)
{
    char h[8];
    int i, n;

    if (*s == '#')
        s++;
    n = (int)strlen(s);
    if (n != 3 && n != 6)
        return 0;
    for (i = 0; i < n; i++)
        if (!((s[i] >= '0' && s[i] <= '9') || (s[i] >= 'a' && s[i] <= 'f') || (s[i] >= 'A' && s[i] <= 'F')))
            return 0;
    if (n == 3) {
        h[0] = h[1] = s[0];
        h[2] = h[3] = s[1];
        h[4] = h[5] = s[2];
        h[6] = 0;
    } else
        snprintf(h, sizeof h, "%s", s);
    *c = (unsigned)strtoul(h, NULL, 16) & 0xffffff;
    return 1;
}

/* What the launcher's field takes (syncFromValue), checked strictly: one
 * colour, or linear-gradient( deg or to top / right / bottom / left, two
 * colours ). 1 and the gradient when it is one. */
static int OnParseCss(const char *in, unsigned *from, unsigned *to, int *angle)
{
    char s[112], *p, *q, *part[4];
    int i, k = 0;

    for (i = 0; in[i] && i < (int)sizeof s - 1; i++)
        s[i] = (char)(in[i] >= 'A' && in[i] <= 'Z' ? in[i] + 32 : in[i]);
    s[i] = 0;
    for (p = s; *p == ' '; p++)
        ;
    for (q = p + strlen(p); q > p && (q[-1] == ' ' || q[-1] == ';'); q--)
        q[-1] = 0;
    if (*p == '#') {
        if (!OnParseHex(p, from))
            return 0;
        *to = *from;
        *angle = 180;
        return 1;
    }
    if (strncmp(p, "linear-gradient(", 16) || !p[16] || p[strlen(p) - 1] != ')')
        return 0;
    p += 16;
    p[strlen(p) - 1] = 0;
    part[k++] = p;
    for (q = p; *q && k < 4; q++)
        if (*q == ',') {
            *q = 0;
            part[k++] = q + 1;
        }
    if (k < 2 || k > 3)
        return 0;
    for (i = 0; i < k; i++) {
        while (*part[i] == ' ')
            part[i]++;
        for (q = part[i] + strlen(part[i]); q > part[i] && q[-1] == ' '; q--)
            q[-1] = 0;
    }
    *angle = 180;
    if (k == 3) {
        const char *d = part[0];
        if (!strcmp(d, "to top")) *angle = 0;
        else if (!strcmp(d, "to right")) *angle = 90;
        else if (!strcmp(d, "to bottom")) *angle = 180;
        else if (!strcmp(d, "to left")) *angle = 270;
        else {
            char *e;
            double v = strtod(d, &e);
            if (e == d || strcmp(e, "deg"))
                return 0;
            *angle = (((int)(v + (v < 0 ? -0.5 : 0.5))) % 360 + 360) % 360;
        }
    }
    return OnParseHex(part[k - 2], from) && OnParseHex(part[k - 1], to);
}

static int      PortGradWhich;                  /* FROM 0, TO 1 chosen (PortGradOpen: the window) */
static unsigned PortGradWas[3];                 /* colour, color2, dark, at opening */
static int      PortGradWasAngle;
static char     PortGradCss[96], PortGradHex[8];

static void PortGradBegin(void)
{
    PortGradWas[0] = PortDraft.color;
    PortGradWas[1] = PortDraft.color2;
    PortGradWas[2] = (unsigned)PortDraft.dark;
    PortGradWasAngle = PortDraft.angle;
    if (PortDraft.dark != 2) {
        /* from the light or dark gradient to the same colours, custom */
        unsigned c = PortDraft.color, c2 = PortDraft.color2;
        PortDraft.color = PortDraft.dark == 0 ? c2 : c;
        PortDraft.color2 = PortDraft.dark == 0 ? c : c2;
        PortDraft.dark = 2;
    }
    if (PortDraft.angle < 0)
        PortDraft.angle = 180;
    OnGradCss(&PortDraft, PortGradCss, sizeof PortGradCss);
    PortGradWhich = 0;
    PortPickOpen = 0;
    PortGradOpen = 1;
    PortOnlineEdit = 0;
}

/* ---- a colour, chosen freely (Mary): saturation and brightness in a
 * square, the hue in a bar, R G B typed ---- */
static int   PortPickOpen;
static float PortPickH, PortPickS, PortPickV;   /* 0..1 each */
static unsigned PortPickWas;                    /* the colour when it opened: BACK */
static char  PortPickRGB[3][4];

static unsigned OnHsv(float h, float s, float v)
{
    float r, g, b, f, p, q, t;
    int i;

    h = (h - floorf(h)) * 6.0f;
    i = (int)h;
    f = h - (float)i;
    p = v * (1.0f - s);
    q = v * (1.0f - s * f);
    t = v * (1.0f - s * (1.0f - f));
    switch (i % 6) {
    case 0:  r = v; g = t; b = p; break;
    case 1:  r = q; g = v; b = p; break;
    case 2:  r = p; g = v; b = t; break;
    case 3:  r = p; g = q; b = v; break;
    case 4:  r = t; g = p; b = v; break;
    default: r = v; g = p; b = q; break;
    }
    return (unsigned)(r * 255.0f + 0.5f) << 16 | (unsigned)(g * 255.0f + 0.5f) << 8
         | (unsigned)(b * 255.0f + 0.5f);
}

static void OnToHsv(unsigned c, float *h, float *s, float *v)
{
    float r = (float)((c >> 16) & 255) / 255.0f, g = (float)((c >> 8) & 255) / 255.0f;
    float b = (float)(c & 255) / 255.0f, mx = r, mn = r, d;

    if (g > mx) mx = g;
    if (b > mx) mx = b;
    if (g < mn) mn = g;
    if (b < mn) mn = b;
    d = mx - mn;
    *v = mx;
    *s = mx > 0.0f ? d / mx : 0.0f;
    if (d <= 0.0f)
        return;                         /* grey: the hue stays as it was */
    if (mx == r)
        *h = (g - b) / d / 6.0f;
    else if (mx == g)
        *h = ((b - r) / d + 2.0f) / 6.0f;
    else
        *h = ((r - g) / d + 4.0f) / 6.0f;
    if (*h < 0.0f)
        *h += 1.0f;
}

static void OnColourRgb(unsigned c, float *o)
{
    o[0] = (float)((c >> 16) & 255) / 255.0f;
    o[1] = (float)((c >> 8) & 255) / 255.0f;
    o[2] = (float)(c & 255) / 255.0f;
    o[3] = 1.0f;
}

static void PortPickBegin(unsigned c)
{
    OnToHsv(c, &PortPickH, &PortPickS, &PortPickV);
    PortPickWas = c;
    PortPickOpen = 1;
    PortOnlineEdit = 0;
}

/* the picker, a small window of its own over the gradient's (Mary), for
 * the colour *c (`which` 0 FROM, 1 TO) */
static void PortColourPicker(float vw, int which, unsigned *c)
{
    float pw = 204.0f, ph = 156.0f, px0 = (vw - pw) * 0.5f, py0 = 96.0f;
    float sx = px0 + 12.0f, sy = py0 + 22.0f, sw = pw - 24.0f, sh = 60.0f;
    float hx = sx, hy = py0 + 88.0f, hw = sw, hh = 9.0f;
    int i, j, st;

    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.02f, 0.45f);
    OnFill(px0, py0, pw, ph, 0.02f, 0.02f, 0.018f, 1.0f);
    OnPanel(px0, py0, pw, ph, 1.0f, 1);
    OnText(which ? PortFrTx("COLOR: HASTA", "COLOUR: TO") : PortFrTx("COLOR: DESDE", "COLOUR: FROM"),
           px0 + 10.0f, py0 + 5.0f, 0, 0.42f, pw - 20.0f, OnPale, 1.0f);

    /* the square: saturation across, brightness down, of this hue */
    if (OnArea(OB_PICKSV, sx, sy, sw, sh, &st) || st == 3) {
        if (PortMouseX >= 0.0f) {
            PortPickS = OnClamp((PortMouseX - OnX(sx)) / OnW(sw));
            PortPickV = 1.0f - OnClamp((PortMouseY - OnY(sy)) / OnH(sh));
            *c = OnHsv(PortPickH, PortPickS, PortPickV);
        }
    }
    for (j = 0; j < 6; j++)
        for (i = 0; i < 8; i++) {
            float k[4][4];
            int q;
            for (q = 0; q < 4; q++) {
                float s = (float)(i + (q == 1 || q == 2)) / 8.0f;
                float v = 1.0f - (float)(j + (q >= 2)) / 6.0f;
                OnColourRgb(OnHsv(PortPickH, s, v), k[q]);
            }
            OnGrad4(sx + sw * (float)i / 8.0f, sy + sh * (float)j / 6.0f, sw / 8.0f + 0.3f,
                    sh / 6.0f + 0.3f, k[0], k[1], k[2], k[3], 1.0f);
        }
    OnFrame(sx - 1.0f, sy - 1.0f, sw + 2.0f, sh + 2.0f, 0.8f, 0.74f, 0.58f, 0.30f, st ? 1.0f : 0.6f);
    {
        float mx = sx + PortPickS * sw, my = sy + (1.0f - PortPickV) * sh;
        OnFrame(mx - 3.0f, my - 3.0f, 6.0f, 6.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);
        OnFrame(mx - 4.0f, my - 4.0f, 8.0f, 8.0f, 0.8f, 0.0f, 0.0f, 0.0f, 0.8f);
    }

    /* the hue bar */
    if (OnArea(OB_PICKH, hx, hy - 2.0f, hw, hh + 4.0f, &st) || st == 3) {
        if (PortMouseX >= 0.0f) {
            PortPickH = OnClamp((PortMouseX - OnX(hx)) / OnW(hw));
            if (PortPickH >= 1.0f)
                PortPickH = 0.999f;
            *c = OnHsv(PortPickH, PortPickS, PortPickV);
        }
    }
    for (i = 0; i < 6; i++) {
        float l[4], r[4];
        OnColourRgb(OnHsv((float)i / 6.0f, 1.0f, 1.0f), l);
        OnColourRgb(OnHsv((float)(i + 1) / 6.0f - 0.0001f, 1.0f, 1.0f), r);
        OnHGrad(hx + hw * (float)i / 6.0f, hy, hw / 6.0f + 0.3f, hh, l, r, 1.0f);
    }
    OnFrame(hx - 1.0f, hy - 1.0f, hw + 2.0f, hh + 2.0f, 0.8f, 0.74f, 0.58f, 0.30f, st ? 1.0f : 0.6f);
    OnFrame(hx + PortPickH * hw - 2.0f, hy - 2.0f, 4.0f, hh + 4.0f, 1.0f, 1.0f, 1.0f, 1.0f, 1.0f);

    /* the colour, and R G B typed (applied as typed) */
    {
        float k[4];
        OnColourRgb(*c, k);
        OnFill(hx, hy + 16.0f, 22.0f, 22.0f, k[0], k[1], k[2], 1.0f);
        OnFrame(hx - 1.0f, hy + 15.0f, 24.0f, 24.0f, 0.8f, 0.74f, 0.58f, 0.30f, 0.8f);
    }
    for (i = 0; i < 3; i++) {
        static const char *const lab[3] = { "R", "G", "B" };
        float bx = hx + 34.0f + (float)i * 48.0f;
        int id = OB_PICKR + i, sh8 = 16 - 8 * i;

        if (PortOnlineEdit != id)
            snprintf(PortPickRGB[i], sizeof PortPickRGB[i], "%u", (*c >> sh8) & 255);
        OnTextBox(id, PortPickRGB[i], 3, TB_NUM, bx + 10.0f, hy + 17.0f, 34.0f, 16.0f, "0", 1.0f);
        OnText(lab[i], bx, hy + 20.0f, 0, 0.34f, 10.0f, OnDim, 1.0f);
        if (PortOnlineEdit == id && PortPickRGB[i][0]) {
            unsigned v = (unsigned)atoi(PortPickRGB[i]);
            if (v > 255)
                v = 255;
            *c = (*c & ~(255u << sh8)) | v << sh8;
            OnToHsv(*c, &PortPickH, &PortPickS, &PortPickV);
        }
    }
    if (OnButton(OB_PICKOK, PortFrTx("LISTO", "DONE"), px0 + 12.0f, py0 + ph - 26.0f,
                 (pw - 30.0f) * 0.5f, 18.0f, BT_MAIN, 1.0f)) {
        PortPickOpen = 0;
        PortOnlineEdit = 0;
    }
    if (OnButton(OB_PICKBACK, PortFrTx("ATR\xc3\x81S", "BACK"), px0 + 18.0f + (pw - 30.0f) * 0.5f,
                 py0 + ph - 26.0f, (pw - 30.0f) * 0.5f, 18.0f, BT_NORMAL, 1.0f)) {
        *c = PortPickWas;               /* the colour as it was */
        PortPickOpen = 0;
        PortOnlineEdit = 0;
    }
}

static void PortDraftSave(void);

static void PortGradWindow(float vw, float a)
{
    struct profile *d = &PortDraft;
    int under = PortPickOpen;           /* the colour's window is over this one */
    float w = 340.0f, h = 230.0f, x0 = (vw - w) * 0.5f, y0 = 58.0f, art = 58.0f;
    float tx = x0 + 10.0f + OnBandText(art), dcx = x0 + 36.0f, dcy = y0 + 100.0f, r = 20.0f;
    int i, st, ang = d->angle < 0 ? 180 : d->angle;
    unsigned f, t;
    int pang, ok;
    char line[96];
    const char *hint = NULL;

    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.02f, 0.55f);     /* the rest, darkened */
    PortNoInput = under;
    OnFill(x0, y0, w, h, 0.02f, 0.02f, 0.018f, 1.0f);              /* nothing through it */
    OnPanel(x0, y0, w, h, 1.0f, 1);
    OnText(PortFrTx("FONDO DEL PERFIL", "PROFILE BACKGROUND"), x0 + 10.0f, y0 + 5.0f, 0, 0.46f, 200.0f,
           OnPale, 1.0f);
    snprintf(line, sizeof line, "%d %s", ang, PortFrTx("GRADOS", "DEG"));
    OnText(line, x0 + w - 12.0f, y0 + 5.0f, 2, 0.50f, 60.0f, OnRed, 1.0f);

    /* ---- the banner as others will see it ---- */
    OnBand("*", x0 + 10.0f, y0 + 34.0f, w - 20.0f, 40.0f, art, 0.0f, 0, 1.0f);
    OnText(OnName(d->name[0] ? d->name : "-"), tx, y0 + 38.0f, 0, 0.70f, w - (tx - x0) - 30.0f,
           OnWhite, 1.0f);
    OnText(d->id, tx, y0 + 58.0f, 0, 0.36f, 120.0f, OnGold, 1.0f);

    /* ---- the dial: dragged with the mouse, or the arrows ---- */
    if (OnArea(OB_DIAL, dcx - r, dcy - r, 2.0f * r, 2.0f * r, &st) || st == 3) {
        float mx = PortMouseX, my = PortMouseY;
        if (mx >= 0.0f) {
            float dx = mx - OnX(dcx), dy = my - OnY(dcy);
            if (dx * dx + dy * dy > 4.0f)
                d->angle = ((int)(atan2f(dx, -dy) * 180.0f / 3.14159265f + 360.5f)) % 360;
        }
    }
    {
        float yy;
        for (yy = -r; yy < r; yy += 1.0f) {     /* the disc, in strips */
            float hw = sqrtf(r * r - (yy + 0.5f) * (yy + 0.5f));
            OnFill(dcx - hw, dcy + yy, 2.0f * hw, 1.0f, 0.03f, 0.04f, 0.10f, 0.95f);
        }
        for (i = 0; i < 48; i++) {              /* its rim */
            float q = (float)i * 3.14159265f * 2.0f / 48.0f;
            OnFill(dcx + sinf(q) * r - 0.6f, dcy - cosf(q) * r - 0.6f, 1.2f, 1.2f,
                   st ? 1.0f : 0.45f, st ? 0.3f : 0.6f, st ? 0.22f : 1.0f, 0.9f);
        }
        ang = d->angle < 0 ? 180 : d->angle;
        for (i = 0; i < 14; i++) {              /* the needle and its knob */
            float q = (float)ang * 3.14159265f / 180.0f, rr = (float)i * (r - 6.0f) / 13.0f;
            OnFill(dcx + sinf(q) * rr - 0.8f, dcy - cosf(q) * rr - 0.8f, 1.6f, 1.6f, 1.0f, 0.25f, 0.15f, 1.0f);
        }
        {
            float q = (float)ang * 3.14159265f / 180.0f;
            OnFill(dcx + sinf(q) * (r - 5.0f) - 3.0f, dcy - cosf(q) * (r - 5.0f) - 3.0f, 6.0f, 6.0f,
                   1.0f, 0.25f, 0.15f, 1.0f);
        }
    }
    i = 0;
    if (OnButton(OB_ANGL, "<", dcx - r, dcy + r + 3.0f, 20.0f, 14.0f, BT_NORMAL, 1.0f))
        i = -5;
    if (OnButton(OB_ANGR, ">", dcx + r - 20.0f, dcy + r + 3.0f, 20.0f, 14.0f, BT_NORMAL, 1.0f))
        i = 5;
    if (i)
        d->angle = (ang + i + 360) % 360;

    /* ---- FROM and TO: the one chosen framed, its hex typed ---- */
    for (i = 0; i < 2; i++) {
        unsigned c = i ? d->color2 : d->color;
        float sx = x0 + 72.0f + (float)i * 44.0f, sy = y0 + 86.0f;
        if (OnArea(i ? OB_HEX2 : OB_HEX1, sx, sy, 36.0f, 24.0f, &st)) {
            /* the colour chosen, and the free picker for it (Mary) */
            if (PortGradWhich == i && PortPickOpen)
                PortPickOpen = 0;
            else {
                PortGradWhich = i;
                PortPickBegin(i ? d->color2 : d->color);
            }
        }
        OnFill(sx, sy, 36.0f, 24.0f, (float)((c >> 16) & 255) / 255.0f, (float)((c >> 8) & 255) / 255.0f,
               (float)(c & 255) / 255.0f, 1.0f);
        if (PortGradWhich == i || st == 2)
            OnFrame(sx - 2.0f, sy - 2.0f, 40.0f, 28.0f, 1.2f, 1.0f, 0.30f, 0.22f, 1.0f);
        else
            OnFrame(sx - 2.0f, sy - 2.0f, 40.0f, 28.0f, 0.8f, 0.74f, 0.58f, 0.30f, st ? 1.0f : 0.6f);
        OnText(i ? PortFrTx("HASTA", "TO") : PortFrTx("DESDE", "FROM"), sx + 18.0f, sy + 28.0f, 1,
               0.36f, 40.0f, PortGradWhich == i ? OnWhite : OnDim, 1.0f);
    }
    {
        unsigned *c = PortGradWhich ? &d->color2 : &d->color, v;
        if (PortOnlineEdit != OB_HEXBOX)
            snprintf(PortGradHex, sizeof PortGradHex, "#%06X", *c & 0xffffff);
        OnText(PortFrTx("HEX", "HEX"), x0 + 170.0f, y0 + 84.0f, 0, 0.34f, 40.0f, OnDim, 1.0f);
        OnTextBox(OB_HEXBOX, PortGradHex, 7, TB_HEX, x0 + 170.0f, y0 + 94.0f, 80.0f, 18.0f, "#RRGGBB", 1.0f);
        if (PortOnlineEdit == OB_HEXBOX && strlen(PortGradHex) >= 6 && OnParseHex(PortGradHex, &v))
            *c = v;
    }

    {
    /* ---- the presets ---- */
    {
        float gx = x0 + 10.0f, gw = (w - 20.0f - 7.0f * 3.0f) / 8.0f, gy = y0 + 142.0f;
        for (i = 0; i < PORT_GRAD_PRESETS; i++) {
            float x = gx + (float)(i % 8) * (gw + 3.0f), y = gy + (float)(i / 8) * 19.0f;
            float fc[4], tc[4];
            int on = d->color == PortGradPresets[i].from && d->color2 == PortGradPresets[i].to
                     && (PortGradPresets[i].from == PortGradPresets[i].to || d->angle == PortGradPresets[i].angle);

            if (OnArea(OB_PRE0 + i, x, y, gw, 16.0f, &st)) {
                d->dark = 2;
                d->color = PortGradPresets[i].from;
                d->color2 = PortGradPresets[i].to;
                d->angle = PortGradPresets[i].angle;
                OnGradCss(d, PortGradCss, sizeof PortGradCss);
            }
            fc[0] = (float)((PortGradPresets[i].from >> 16) & 255) / 255.0f;
            fc[1] = (float)((PortGradPresets[i].from >> 8) & 255) / 255.0f;
            fc[2] = (float)(PortGradPresets[i].from & 255) / 255.0f;
            tc[0] = (float)((PortGradPresets[i].to >> 16) & 255) / 255.0f;
            tc[1] = (float)((PortGradPresets[i].to >> 8) & 255) / 255.0f;
            tc[2] = (float)(PortGradPresets[i].to & 255) / 255.0f;
            fc[3] = tc[3] = 1.0f;
            OnVGrad(x, y, gw, 16.0f, fc, tc, 1.0f);
            if (on || st == 2)
                OnFrame(x, y, gw, 16.0f, 1.2f, 1.0f, 0.30f, 0.22f, 1.0f);
            else if (st)
                OnFrame(x, y, gw, 16.0f, 1.0f, 0.92f, 0.78f, 0.46f, 1.0f);
            else
                OnFrame(x, y, gw, 16.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.6f);
            if (st)
                hint = PortGradPresets[i].name;
        }
    }

    /* ---- the CSS: what the controls make, or typed ---- */
    if (PortOnlineEdit != OB_CSSBOX)
        OnGradCss(d, PortGradCss, sizeof PortGradCss);
    ok = OnParseCss(PortGradCss, &f, &t, &pang);
    if (OnTextBox(OB_CSSBOX, PortGradCss, 90, TB_CSS, x0 + 10.0f, y0 + 184.0f, w - 136.0f, 18.0f,
                  "linear-gradient(180deg, #101b35, #263d75)", 1.0f) == 2 || (PortOnlineEdit == OB_CSSBOX && ok)) {
        if (ok) {
            d->dark = 2;
            d->color = f;
            d->color2 = t;
            d->angle = pang;
        }
    }
    if (PortOnlineEdit == OB_CSSBOX && !ok && PortGradCss[0])
        hint = PortFrTx("CSS NO V\xc3\x81LIDO: NO SE APLICA", "INVALID CSS: NOT APPLIED");
    if (OnButton(OB_CSSCOPY, PortFrTx("COPIAR", "COPY"), x0 + w - 122.0f, y0 + 184.0f, 54.0f, 18.0f,
                 BT_NORMAL, 1.0f)) {
        OnGradCss(d, line, sizeof line);
        plat_clipboard_set(line);
        hint = PortFrTx("COPIADO", "COPIED");
    }
    if (OnButton(OB_CSSCLR, PortFrTx("QUITAR", "CLEAR"), x0 + w - 64.0f, y0 + 184.0f, 54.0f, 18.0f,
                 BT_NORMAL, 1.0f)) {
        /* the launcher's CLEAR: the default, the light gradient of blue */
        d->color = 0x3a8ee6;
        d->dark = 0;
        d->color2 = prof_shade_default(0);
        d->angle = -1;
        PortOnlineEdit = 0;
        PortGradOpen = 0;
        return;
    }
    }

    /* ---- save, cancel ---- */
    if (hint)
        OnText(hint, x0 + 10.0f, y0 + 210.0f, 0, 0.36f, 140.0f, OnPale, 1.0f);
    if (OnButton(OB_GSAVE, PortFrTx("GUARDAR", "SAVE"), x0 + w - 186.0f, y0 + 206.0f, 84.0f, 18.0f,
                 BT_MAIN, 1.0f)) {
        PortDraftSave();
        PortGradOpen = 0;
        PortOnlineEdit = 0;
    }
    if (OnButton(OB_GCANCEL, PortFrTx("CANCELAR", "CANCEL"), x0 + w - 96.0f, y0 + 206.0f, 86.0f, 18.0f,
                 BT_NORMAL, 1.0f)) {
        d->color = PortGradWas[0];
        d->color2 = PortGradWas[1];
        d->dark = (int)PortGradWas[2];
        d->angle = PortGradWasAngle;
        PortGradOpen = 0;
        PortOnlineEdit = 0;
    }
    if (under) {
        PortNoInput = 0;
        PortColourPicker(vw, PortGradWhich, PortGradWhich ? &d->color2 : &d->color);
    }
}

/* the colours the profile can take here: UMK3's (Mary: no pink) */
static const unsigned PortProfColours[] = {
    0x000000, 0x101B35, 0x263D75, 0x183B63, 0x65A9D5, 0x101F49, 0x2679B8, 0x3A8EE6,
    0x130E1B, 0x310D19, 0x79243F, 0xA3223D, 0xB01010, 0x24143F, 0x7544A8, 0x102C25,
    0x278C68, 0x3B160F, 0xB34B23, 0x3D3018, 0xA88A42, 0x303944, 0x8999AA, 0xFFFFFF,
};
#define PORT_PALETTE ((int)(sizeof PortProfColours / sizeof PortProfColours[0]))

static unsigned PortPaletteStep(unsigned c, int d)
{
    int i, k = -1;
    for (i = 0; i < PORT_PALETTE; i++)
        if (PortProfColours[i] == (c & 0xffffff))
            k = i;
    if (k < 0)
        k = d > 0 ? -1 : 0;
    k = (k + d + PORT_PALETTE) % PORT_PALETTE;
    return PortProfColours[k];
}

static void OnSwatch(unsigned c, float x, float y, float s, float a)
{
    OnFill(x - 0.8f, y - 0.8f, s + 1.6f, s + 1.6f, 0.80f, 0.64f, 0.34f, 0.7f * a);
    OnFill(x, y, s, s, (float)((c >> 16) & 255) / 255.0f, (float)((c >> 8) & 255) / 255.0f,
           (float)(c & 255) / 255.0f, a);
}

/* the arrows either side of a value: -1, 1 or 0 */
static int OnStepper(int idl, int idr, const char *text, float x, float y, float w, float a)
{
    int d = 0;
    if (OnButton(idl, "<", x, y, 16.0f, 15.0f, BT_NORMAL, a))
        d = -1;
    OnText(text, x + w * 0.5f, y + 2.0f, 1, 0.48f, w - 38.0f, OnWhite, a);
    if (OnButton(idr, ">", x + w - 16.0f, y, 16.0f, 15.0f, BT_NORMAL, a))
        d = 1;
    return d;
}


static void PortOnlineMe(float cx, float cw, float y0, float a)
{
    const struct profile *me = prof_get();
    struct profile *d = &PortDraft;
    float art = 76.0f, tx = cx + OnBandText(art), lw = cw * 0.5f - 16.0f;
    float lx = cx + 10.0f, rx = cx + cw * 0.5f + 12.0f, ex = 58.0f;
    float ry[4], ey = y0 + 74.0f;
    int i, changed;
    char line[80];

    if (!me)
        return;
    if (!PortDraftOn)
        PortDraftBegin();
    for (i = 0; i < 4; i++)
        ry[i] = ey + 8.0f + (float)i * 19.0f;
    PortOnlineDraftLook[0] = d->icon;
    PortOnlineDraftLook[1] = d->alt;
    PortOnlineDraftLook[2] = (int)d->color;
    PortOnlineDraftLook[3] = d->dark;
    PortOnlineDraftLook[4] = (int)d->color2;
    PortOnlineDraftLook[5] = d->angle;

    /* ---- the banner as others will see it ---- */
    OnBand("*", cx, y0 + 6.0f, cw, 60.0f, art, 0.0f, 0, a);
    OnText(OnName(d->name[0] ? d->name : "-"), tx, y0 + 10.0f, 0, 0.92f, cw * 0.45f, OnWhite, a);
    OnStatus(mpnet_internet() == 2 ? PortFrTx("EN L\xc3\x8dNEA", "ONLINE")
                                   : PortFrTx("SOLO RED LOCAL", "LOCAL NETWORK ONLY"),
             mpnet_internet() == 2 ? OnGreen : OnDim, tx, y0 + 32.0f, 150.0f, a, 0);
    OnText(d->id, tx, y0 + 47.0f, 0, 0.46f, 120.0f, OnGold, a);
    if (d->icon >= 0 && d->icon < PROF_ICONS) {     /* the icon is the favourite (Mary, 0.4.2) */
        snprintf(line, sizeof line, "%s: %s", PortFrTx("FAVORITO", "FAVOURITE"), CharacterNames[d->icon]);
        OnText(line, cx + cw - 24.0f, y0 + 47.0f, 2, 0.44f, cw * 0.4f, OnPale, a);
    }
    OnText(PortFrTx("VISTA PREVIA", "PREVIEW"), cx + cw - 24.0f, y0 + 10.0f, 2, 0.36f, 100.0f, OnPale, a);

    /* ---- the editor ---- */
    OnPanel(cx, ey, cw, 276.0f - ey, a, 1);

    /* name: what the game's font draws, one name a player on the server */
    OnText(PortFrTx("NOMBRE", "NAME"), lx, ry[0] + 3.0f, 0, 0.36f, ex - 4.0f, OnPale, a);
    OnTextBox(OB_NAMEBOX, d->name, PROF_NAME_MAX, 0, lx + ex, ry[0], lw - ex - 8.0f, 15.0f,
              PortFrTx("TU NOMBRE", "YOUR NAME"), a);
    /* the fighter -- the banner's, the icon's and the favourite, one (Mary,
     * 0.4.2) -- and his colour 1..6: both in the gallery, the one place
     * that chooses them (Mary, 0.4.10: a stepper here did the same) */
    OnText(PortFrTx("LUCHADOR", "FIGHTER"), lx, ry[1] + 3.0f, 0, 0.36f, ex - 4.0f, OnPale, a);
    snprintf(line, sizeof line, "%s  %s %d", CharacterNames[d->icon >= 0 && d->icon < PROF_ICONS ? d->icon : 0],
             PortFrTx("COLOR", "COLOUR"), (d->alt >= 0 && d->alt < PROF_ALTS ? d->alt : 0) + 1);
    OnText(line, lx + ex, ry[1] + 3.0f, 0, 0.42f, lw - ex - 86.0f, OnWhite, a);
    if (OnButton(OB_FAVPICK, PortFrTx("GALER\xc3\x8d" "A", "GALLERY"), lx + lw - 80.0f, ry[1], 72.0f, 15.0f,
                 BT_NORMAL, a))
        PortGallery = 1;
    d->fav = d->icon;

    /* the gradient, as the launcher's picker can make it */
    OnText(PortFrTx("FONDO", "BACKGROUND"), rx, ry[0] + 3.0f, 0, 0.36f, ex - 4.0f, OnPale, a);
    {
        static const char *const es[3] = { "CLARO", "OSCURO", "PERSONAL" };
        static const char *const en[3] = { "LIGHT", "DARK", "CUSTOM" };
        float bw = (cw - (rx - cx) - ex - 14.0f) / 3.0f;
        for (i = 0; i < 3; i++)
            if (OnButton(OB_MODE0 + i, PortFrTx(es[i], en[i]), rx + ex + (float)i * bw, ry[0],
                         bw - 3.0f, 15.0f, d->dark == i ? BT_MAIN : BT_NORMAL, a)) {
                if (i == 2)                     /* PERSONAL: the gradient's window */
                    PortGradBegin();
                else if (d->dark != i) {
                    d->dark = i;
                    d->color2 = prof_shade_default(i);
                }
            }
    }
    OnText(PortFrTx("COLORES", "COLOURS"), rx, ry[1] + 3.0f, 0, 0.36f, ex - 4.0f, OnPale, a);
    {
        float x = rx + ex;
        if (OnButton(OB_C1L, "<", x, ry[1], 16.0f, 15.0f, BT_NORMAL, a))
            d->color = PortPaletteStep(d->color, -1);
        OnSwatch(d->color, x + 20.0f, ry[1] + 1.5f, 12.0f, a);
        if (OnButton(OB_C1R, ">", x + 38.0f, ry[1], 16.0f, 15.0f, BT_NORMAL, a))
            d->color = PortPaletteStep(d->color, 1);
        x += 64.0f;
        if (OnButton(OB_C2L, "<", x, ry[1], 16.0f, 15.0f, BT_NORMAL, a))
            d->color2 = PortPaletteStep(d->color2, -1);
        OnSwatch(d->color2, x + 20.0f, ry[1] + 1.5f, 12.0f, a);
        if (OnButton(OB_C2R, ">", x + 38.0f, ry[1], 16.0f, 15.0f, BT_NORMAL, a))
            d->color2 = PortPaletteStep(d->color2, 1);
    }
    OnText(PortFrTx("DIRECCI\xc3\x93N", "DIRECTION"), rx, ry[2] + 3.0f, 0, 0.36f, ex - 4.0f, OnPale, a);
    if (d->dark == 2) {
        snprintf(line, sizeof line, "%d%s", d->angle < 0 ? 180 : d->angle, PortFrTx(" GRADOS", " DEGREES"));
        i = OnStepper(OB_ANGL, OB_ANGR, line, rx + ex, ry[2], 120.0f, a);
        if (i)
            d->angle = ((d->angle < 0 ? 180 : d->angle) + i * 45 + 360) % 360;
    } else
        OnText(PortFrTx("DE ARRIBA ABAJO", "TOP TO BOTTOM"), rx + ex, ry[2] + 3.0f, 0, 0.42f, 130.0f,
               OnDim, a);

    /* ---- save, cancel, defaults ---- */
    changed = strcmp(d->name, me->name) || d->icon != me->icon || d->alt != me->alt
              || d->fav != me->fav || d->color != me->color || d->dark != me->dark
              || d->color2 != me->color2 || d->angle != me->angle;
    if (PortDraftMsgT > 0.0f) {
        PortDraftMsgT -= 1.0f / limeFPSScaleFactor;
        OnText(PortDraftMsg, lx, ry[3] + 3.0f, 0, 0.40f, lw, PortDraftMsgBad ? OnRed : OnGreen, a);
    } else if (PortDraftWaitName)
        OnText(PortFrTx("COMPROBANDO EL NOMBRE...", "CHECKING THE NAME..."), lx, ry[3] + 3.0f, 0,
               0.40f, lw, OnGold, a);
    else if (changed)
        OnText(PortFrTx("CAMBIOS SIN GUARDAR", "UNSAVED CHANGES"), lx, ry[3] + 3.0f, 0, 0.40f, lw,
               OnGold, a);
    {
        float bw = 96.0f, bx = cx + cw * 0.5f - (bw * 3.0f + 12.0f) * 0.5f, by = 252.0f;
        if (OnButton(OB_SAVE, PortFrTx("GUARDAR", "SAVE"), bx, by, bw, 15.0f,
                     changed && !PortDraftWaitName ? BT_MAIN : BT_OFF, a)) {
            PortDraftSave();
        }
        if (OnButton(OB_CANCEL, PortFrTx("CANCELAR", "CANCEL"), bx + bw + 6.0f, by, bw, 15.0f,
                     changed ? BT_NORMAL : BT_OFF, a)) {
            PortDraftBegin();
            PortOnlineEdit = 0;
            OnSay(PortFrTx("CAMBIOS DESCARTADOS", "CHANGES DROPPED"), 0);
        }
        if (OnButton(OB_RESET, PortFrTx("PREDETERMINADO", "DEFAULTS"), bx + (bw + 6.0f) * 2.0f, by, bw,
                     15.0f, BT_NORMAL, a)) {
            /* the background a new profile has (profiles.c); the name, the
             * avatar, the outfit, the favourite and the ID stay. Saved only
             * with SAVE. */
            d->color = 0x3a8ee6;
            d->dark = 0;
            d->color2 = prof_shade_default(0);
            d->angle = -1;
        }
    }
    if (PortGradOpen) {
        PortNoInput = 0;
        PortGradWindow(OnVW(), a);
    }
}


/* SAVE: the draft into profiles.ini; a new name asked of the account */
static void PortDraftSave(void)
{
    struct profile *d = &PortDraft, *p = prof_get();
    char nm[PROF_NAME_MAX * 4 + 1];
    size_t k;

    if (!p)
        return;
    snprintf(nm, sizeof nm, "%s", d->name);
    for (k = strlen(nm); k > 0 && nm[k - 1] == ' '; k--)
        nm[k - 1] = 0;
    if (!nm[0] || nm[0] == ' ') {
        OnSay(PortFrTx("EL NOMBRE NO PUEDE ESTAR VAC\xc3\x8dO", "THE NAME CANNOT BE EMPTY"), 1);
        return;
    }
    {
        int renamed = strcmp(nm, p->name) != 0;

        snprintf(PortDraftOldName, sizeof PortDraftOldName, "%s", p->name);
        snprintf(d->name, sizeof d->name, "%s", nm);
        *p = *d;
        prof_save();
        PortOnlineEdit = 0;
        if (renamed) {
            /* one name a player: the account's server says */
            port_online_tell("rename", nm);
            PortDraftWaitName = 600;
        } else
            OnSay(PortFrTx("GUARDADO", "SAVED"), 0);
    }
}

/* the rename's answer from the launcher (main.js gameRename) */
static void PortOnlineRenameAnswer(void)
{
    int port_online_result_take(char *line, int n);
    char line[160];

    if (PortDraftWaitName > 0)
        PortDraftWaitName--;
    if (!port_online_result_take(line, sizeof line) || strncmp(line, "rename|", 7))
        return;
    PortDraftWaitName = 0;
    if (!strncmp(line + 7, "ok|", 3))
        OnSay(PortFrTx("GUARDADO", "SAVED"), 0);
    else {
        struct profile *p = prof_get();
        /* taken, or the server could not be asked: the old name back */
        if (p) {
            snprintf(p->name, sizeof p->name, "%s", PortDraftOldName);
            prof_save();
            snprintf(PortDraft.name, sizeof PortDraft.name, "%s", PortDraftOldName);
        }
        OnSay(!strncmp(line + 7, "taken|", 6)
              ? PortFrTx("ESE NOMBRE YA LO TIENE OTRO JUGADOR", "ANOTHER PLAYER HAS THAT NAME")
              : PortFrTx("NO SE PUDO COMPROBAR EL NOMBRE", "THE NAME COULD NOT BE CHECKED"), 1);
    }
}

/* The fighter's gallery -- the icon and the favourite, one (Mary, 0.4.2):
 * every fighter, the chosen one framed in red, each in the colour chosen
 * under them, 1..6 (Mary, 0.4.10: the one place that chooses both, so a
 * fighter's click no longer closes it). Rows of 54 from y 92 end at 254;
 * the colours and CLOSE, 16 high at 257, end inside the panel (278). */
static void PortOnlineGallery(float cx, float cw, float a)
{
    float gx = cx + 10.0f, gw = cw - 20.0f, cwid = gw / 8.0f, ch = 54.0f, y0 = 92.0f;
    float by = y0 + ch * 3.0f + 3.0f, closew = 80.0f, colw = (gw - closew - 8.0f) / (float)PROF_ALTS;
    int i, st, alt = PortDraft.alt >= 0 && PortDraft.alt < PROF_ALTS ? PortDraft.alt : 0;
    char lbl[24];

    OnFill(0.0f, 0.0f, OnVW(), 320.0f, 0.0f, 0.0f, 0.02f, 0.55f);
    OnPanel(cx, 62.0f, cw, 216.0f, 1.0f, 1);
    OnHeading(PortFrTx("ELIGE TU LUCHADOR FAVORITO", "CHOOSE YOUR FAVOURITE FIGHTER"), -1,
              cx + 10.0f, 67.0f, cw - 20.0f, 1.0f);
    for (i = 0; i < PROF_ICONS; i++) {
        float x = gx + cwid * (float)(i % 8), y = y0 + ch * (float)(i / 8);
        char key[16];
        int on = PortDraft.icon == i;

        if (OnArea(OB_GAL0 + i, x + 1.0f, y, cwid - 2.0f, ch - 4.0f, &st)) {
            PortDraft.icon = i;
            PortDraft.fav = i;
        }
        if (on)
            OnFill(x + 1.0f, y, cwid - 2.0f, ch - 4.0f, 0.55f, 0.06f, 0.05f, 0.75f);
        else
            OnFill(x + 1.0f, y, cwid - 2.0f, ch - 4.0f, 0.07f, 0.065f, 0.06f, st ? 0.9f : 0.6f);
        if (st == 2 || on)
            OnFrame(x + 1.0f, y, cwid - 2.0f, ch - 4.0f, 1.0f, 1.0f, 0.30f, 0.22f, 1.0f);
        else if (st)
            OnFrame(x + 1.0f, y, cwid - 2.0f, ch - 4.0f, 1.0f, 0.92f, 0.78f, 0.46f, 1.0f);
        snprintf(key, sizeof key, "#%d:%d", i, alt);     /* online_ui.c: the fighter in that colour */
        OnArt(key, x + (cwid - 38.0f) * 0.5f, y + 1.0f, 38.0f, 1.0f);
        OnText(CharacterNames[i], x + cwid * 0.5f, y + ch - 14.0f, 1, 0.30f, cwid - 6.0f, OnWhite, 1.0f);
    }
    for (i = 0; i < PROF_ALTS; i++) {
        snprintf(lbl, sizeof lbl, "%s %d", PortFrTx("COLOR", "COLOUR"), i + 1);
        if (OnButton(OB_GALCOL0 + i, lbl, gx + (float)i * colw, by, colw - 3.0f, 16.0f,
                     i == alt ? BT_MAIN : BT_NORMAL, 1.0f))
            PortDraft.alt = i;
    }
    if (OnButton(OB_GALCLOSE, PortFrTx("CERRAR", "CLOSE"), gx + gw - closew, by, closew, 16.0f,
                 BT_NORMAL, 1.0f))
        PortGallery = 0;
}

/* ----------------------------------------------------- PROFILE: FRIENDS */

static char PortAddCode[16], PortAddFound[16], PortAddName[32], PortAddState[16];
static int  PortAddOpen, PortAddAsking;
static int  PortRemoveArm;              /* REMOVE pressed once: once more to do it */

static void PortOnlineAdd(float rx, float rw, float a)
{
    int port_online_find_take(char *code, char *name, char *state);
    const char *say = NULL, *act = NULL;
    int kind = BT_OFF;

    if (port_online_find_take(PortAddFound, PortAddName, PortAddState))
        PortAddAsking = 0;
    OnPanel(rx, 64.0f, rw, 212.0f, a, 0);
    OnHeading(PortFrTx("A\xc3\x91" "ADIR AMIGO", "ADD A FRIEND"), -1, rx + 10.0f, 69.0f, rw - 20.0f, a);
    OnText(PortFrTx("SU ID DE JUGADOR", "THEIR PLAYER ID"), rx + rw * 0.5f, 92.0f, 1, 0.38f,
           rw - 20.0f, OnDim, a);
    if (OnTextBox(OB_ADDBOX, PortAddCode, 14, 1, rx + 12.0f, 104.0f, rw - 24.0f, 22.0f,
                  "XXXX-XXXX-XXXX", a) == 2 && strlen(PortAddCode) == 14) {
        port_online_tell("find", PortAddCode);
        PortAddAsking = 1;
        PortAddFound[0] = 0;
    }
    if (OnButton(OB_ADDFIND, PortFrTx("BUSCAR", "SEARCH"), rx + rw * 0.5f - 50.0f, 130.0f, 100.0f, 18.0f,
                 strlen(PortAddCode) == 14 && !PortAddAsking ? BT_NORMAL : BT_OFF, a)) {
        port_online_tell("find", PortAddCode);
        PortAddAsking = 1;
        PortAddFound[0] = 0;
        PortAddState[0] = 0;
    }
    if (PortAddAsking) {
        OnText(PortFrTx("BUSCANDO...", "SEARCHING..."), rx + rw * 0.5f, 170.0f, 1, 0.48f, rw - 20.0f,
               OnGold, a);
        return;
    }
    if (!PortAddState[0])
        return;
    if (PortAddFound[0] && strcmp(PortAddFound, "-")) {
        OnCard(OB_CARD0 + PORT_ROWS - 1, PortAddFound, PortAddName, NULL, OnPale, 0,
               rx + 12.0f, 164.0f, rw - 24.0f, 34.0f, 0.0f, a);
        if (!strcmp(PortAddState, "none")) {
            act = PortFrTx("ENVIAR SOLICITUD", "SEND REQUEST");
            kind = BT_MAIN;
        } else if (!strcmp(PortAddState, "incoming")) {
            act = PortFrTx("ACEPTAR SU SOLICITUD", "ACCEPT THEIR REQUEST");
            kind = BT_MAIN;
        } else if (!strcmp(PortAddState, "outgoing"))
            say = PortFrTx("YA LE ENVIASTE UNA SOLICITUD", "YOU ALREADY SENT THEM A REQUEST");
        else if (!strcmp(PortAddState, "friend"))
            say = PortFrTx("YA ES TU AMIGO", "ALREADY YOUR FRIEND");
        else if (!strcmp(PortAddState, "self"))
            say = PortFrTx("ES TU PROPIO ID", "THAT IS YOUR OWN ID");
    } else if (!strcmp(PortAddState, "notfound"))
        say = PortFrTx("NADIE TIENE ESE ID", "NOBODY HAS THAT ID");
    else if (!strcmp(PortAddState, "guest"))
        say = PortFrTx("INICIA SESI\xc3\x93N EN EL LAUNCHER", "LOG IN IN THE LAUNCHER");
    else
        say = PortFrTx("NO SE PUDO BUSCAR", "THE SEARCH FAILED");
    if (say)
        OnText(say, rx + rw * 0.5f, 210.0f, 1, 0.44f, rw - 20.0f, OnGold, a);
    if (act && OnButton(OB_ADDACT, act, rx + 12.0f, 246.0f, rw - 24.0f, 22.0f, kind, a)) {
        port_online_tell(!strcmp(PortAddState, "incoming") ? "accept" : "add", PortAddFound);
        snprintf(PortAddState, sizeof PortAddState, "%s",
                 !strcmp(PortAddState, "incoming") ? "friend" : "outgoing");
    }
}

static void PortOnlineFriends(float cx, float cw, float y0, float a, int searching)
{
    static char code[24][16], name[24][32];
    static float sel_t[PORT_ROWS];
    float lw = cw * 0.60f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f, top = y0;
    int n = PortOnlineList(FK_FRIEND, code, name, 24), per = 4, i, pages, s = -1;

    OnPanel(cx, top, lw, 276.0f - top, a, 1);
    OnHeading(PortFrTx("AMIGOS", "FRIENDS"), n, cx + 10.0f, top + 5.0f, lw - 20.0f, a);
    if (OnButton(OB_ADDTOG, PortAddOpen ? PortFrTx("VER PERFIL", "SEE PROFILE")
                                        : PortFrTx("+ A\xc3\x91" "ADIR AMIGO", "+ ADD FRIEND"),
                 cx + lw - 104.0f, top + 4.0f, 96.0f, 15.0f, BT_NORMAL, a)) {
        PortAddOpen = !PortAddOpen;
        PortOnlineEdit = 0;
    }
    if (!n) {
        PortOnlineEmpty(port_online_friends_known() ? PortFrTx("A\xc3\x9aN NO TIENES AMIGOS", "NO FRIENDS YET")
                        : PortFrTx("SIN CUENTA", "NO ACCOUNT"),
                        port_online_friends_known()
                        ? PortFrTx("A\xc3\x91\xc3\x81" "DELOS CON SU ID DE JUGADOR", "ADD THEM BY THEIR PLAYER ID")
                        : PortFrTx("INICIA SESI\xc3\x93N EN EL LAUNCHER: PERFIL > CUENTA",
                                   "LOG IN IN THE LAUNCHER: PROFILE > ACCOUNT"),
                        cx, top + 70.0f, lw, a);
        PortAddOpen = 1;
        PortOnlineAdd(rx, rw, a);
        return;
    }
    pages = (n + per - 1) / per;
    if (PortOnlinePage >= pages)
        PortOnlinePage = pages - 1;
    if (pages > 1) {
        char pg[16];
        snprintf(pg, sizeof pg, "%d / %d", PortOnlinePage + 1, pages);
        OnText(pg, cx + lw - 152.0f, top + 6.0f, 1, 0.38f, 30.0f, OnDim, a);
        if (OnButton(OB_UP, "<", cx + lw - 186.0f, top + 4.0f, 18.0f, 15.0f,
                     PortOnlinePage > 0 ? BT_NORMAL : BT_OFF, a))
            PortOnlinePage--, PortOnlineFade = 0.4f;
        if (OnButton(OB_DOWN, ">", cx + lw - 128.0f, top + 4.0f, 18.0f, 15.0f,
                     PortOnlinePage < pages - 1 ? BT_NORMAL : BT_OFF, a))
            PortOnlinePage++, PortOnlineFade = 0.4f;
    }
    for (i = 0; i < n; i++)
        if (!strcmp(code[i], PortOnlineSel))
            s = i;
    if (s < 0) {
        s = PortOnlinePage * per;
        snprintf(PortOnlineSel, sizeof PortOnlineSel, "%s", code[s]);
    }
    for (i = 0; i < per && PortOnlinePage * per + i < n; i++) {
        int k = PortOnlinePage * per + i, inv = PortOnlineInviting(code[k]);
        int sent = PortOnlineSent > 0.0f && !strcmp(PortOnlineSentTo, code[k]);
        float dx, t = OnEnter(i, &dx), y = top + 34.0f + (float)i * 42.0f, x = cx + 12.0f + dx;

        sel_t[i] += ((k == s && !PortAddOpen ? 1.0f : 0.0f) - sel_t[i]) * 0.3f / limeFPSScaleFactor;
        if (OnCard(OB_CARD0 + i, code[k], name[k],
                   inv ? PortFrTx("TE INVITA A UN COMBATE", "INVITES YOU TO A FIGHT")
                       : sent ? PortFrTx("INVITACI\xc3\x93N ENVIADA", "INVITE SENT") : NULL,
                   inv ? OnGreen : OnGold, inv || sent, x, y, lw - 20.0f, 34.0f, sel_t[i], a * t)) {
            snprintf(PortOnlineSel, sizeof PortOnlineSel, "%s", code[k]);
            PortAddOpen = 0;
            PortRemoveArm = 0;
        }
        if (OnButton(OB_ACT0 + i, inv ? PortFrTx("UNIRSE", "JOIN")
                     : sent ? PortFrTx("ENVIADA", "SENT") : PortFrTx("RETAR", "CHALLENGE"),
                     x + lw - 20.0f - 90.0f, y + 7.0f, 82.0f, 20.0f,
                     searching || sent ? BT_OFF : inv ? BT_MAIN : BT_NORMAL, a * t)) {
            if (inv)
                PortOnlineJoin(code[k]);
            else
                PortOnlineInvite(code[k], name[k]);
        }
    }
    PortOnlineMarkSeen(FK_INVITE);      /* the fight invites, on the cards */

    if (PortAddOpen) {
        PortOnlineAdd(rx, rw, a);
        return;
    }
    /* ---- the chosen friend: their banner, big ---- */
    {
        int inv = PortOnlineInviting(code[s]);
        int sent = PortOnlineSent > 0.0f && !strcmp(PortOnlineSentTo, code[s]);
        float art = 92.0f, dx, t = OnEnter(1, &dx), tx = rx + OnBandText(art);

        OnPanel(rx, top, rw, 276.0f - top, a, 0);
        OnBand(code[s], rx + 6.0f, top + 22.0f, rw - 12.0f, 62.0f, art, 0.0f, 0, a * t);
        OnText(PortFrTx("PERFIL", "PROFILE"), rx + rw - 12.0f, top + 5.0f, 2, 0.40f, 80.0f, OnDim, a);
        OnText(OnName(name[s]), tx, top + 30.0f, 0, 0.80f, rx + rw - tx - 12.0f, OnWhite, a * t);
        if (inv)
            OnStatus(PortFrTx("TE INVITA A UN COMBATE", "INVITES YOU TO A FIGHT"), OnGreen, tx,
                     top + 52.0f, rx + rw - tx - 12.0f, a * t, 1);
        else if (sent)
            OnStatus(PortFrTx("INVITACI\xc3\x93N ENVIADA", "INVITE SENT"), OnGold, tx, top + 52.0f,
                     rx + rw - tx - 12.0f, a * t, 1);
        OnText(PortFrTx("ID DE JUGADOR", "PLAYER ID"), rx + 12.0f, top + 92.0f, 0, 0.36f, rw - 24.0f,
               OnDim, a);
        OnText(code[s], rx + 12.0f, top + 102.0f, 0, 0.62f, rw - 24.0f, OnGold, a);
        OnText(PortFrTx("EL SERVIDOR NO DA SU ESTADO NI SUS ESTAD\xc3\x8dSTICAS",
                        "THE SERVER GIVES NEITHER THEIR STATE NOR THEIR STATISTICS"),
               rx + rw * 0.5f, top + 122.0f, 1, 0.30f, rw - 20.0f, OnDim, a);
        if (OnButton(OB_DINV, inv ? PortFrTx("UNIRSE AL COMBATE", "JOIN THE FIGHT")
                     : sent ? PortFrTx("ESPERANDO RESPUESTA", "WAITING FOR AN ANSWER")
                     : PortFrTx("INVITAR A COMBATE", "INVITE TO FIGHT"),
                     rx + 12.0f, 220.0f, rw - 24.0f, 22.0f,
                     searching || sent ? BT_OFF : BT_MAIN, a)) {
            if (inv)
                PortOnlineJoin(code[s]);
            else
                PortOnlineInvite(code[s], name[s]);
        }
        if (inv && OnButton(OB_DDROP, PortFrTx("RECHAZAR COMBATE", "DECLINE THE FIGHT"),
                            rx + 12.0f, 196.0f, rw - 24.0f, 20.0f, BT_NORMAL, a)) {
            port_online_tell("drop", code[s]);
            PortOnlineDrop(code[s]);
        }
        if (OnButton(OB_DREM, PortRemoveArm ? PortFrTx("PULSA OTRA VEZ PARA ELIMINAR", "PRESS AGAIN TO REMOVE")
                                            : PortFrTx("ELIMINAR AMIGO", "REMOVE FRIEND"),
                     rx + 12.0f, 248.0f, rw - 24.0f, 20.0f, BT_NORMAL, a)) {
            if (PortRemoveArm) {
                port_online_tell("remove", code[s]);
                PortOnlineDrop(code[s]);
                PortOnlineSel[0] = 0;
                PortRemoveArm = 0;
            } else
                PortRemoveArm = 1;
        }
    }
}

/* ---------------------------------------------- PROFILE: the requests */

/* received (kind FK_IN: ACCEPT, DECLINE) or sent (FK_OUT: CANCEL) */
static void PortOnlineRequests(int kind, float cx, float cw, float y0, float a)
{
    static char code[24][16], name[24][32];
    int n = PortOnlineList(kind, code, name, 24), i, per = 4, pages;

    OnPanel(cx, y0, cw, 276.0f - y0, a, 1);
    OnHeading(kind == FK_IN ? PortFrTx("SOLICITUDES DE AMISTAD RECIBIDAS", "FRIEND REQUESTS RECEIVED")
                            : PortFrTx("SOLICITUDES DE AMISTAD ENVIADAS", "FRIEND REQUESTS SENT"),
              n, cx + 10.0f, y0 + 5.0f, cw - 20.0f, a);
    if (kind == FK_IN)
        PortOnlineMarkSeen(FK_IN);
    if (!n) {
        PortOnlineEmpty(kind == FK_IN ? PortFrTx("NINGUNA SOLICITUD", "NO REQUESTS")
                                      : PortFrTx("NINGUNA PENDIENTE", "NONE PENDING"),
                        kind == FK_IN ? PortFrTx("CUANDO ALGUIEN TE A\xc3\x91" "ADA APARECER\xc3\x81 AQU\xc3\x8d",
                                                 "WHEN SOMEONE ADDS YOU IT SHOWS HERE")
                                      : PortFrTx("A\xc3\x91" "ADE AMIGOS EN AMIGOS > + A\xc3\x91" "ADIR AMIGO",
                                                 "ADD FRIENDS IN FRIENDS > + ADD FRIEND"),
                        cx, y0 + 70.0f, cw, a);
        return;
    }
    pages = (n + per - 1) / per;
    if (PortOnlinePage >= pages)
        PortOnlinePage = pages - 1;
    if (pages > 1) {
        if (OnButton(OB_UP, "<", cx + cw - 70.0f, y0 + 4.0f, 18.0f, 15.0f,
                     PortOnlinePage > 0 ? BT_NORMAL : BT_OFF, a))
            PortOnlinePage--, PortOnlineFade = 0.4f;
        if (OnButton(OB_DOWN, ">", cx + cw - 28.0f, y0 + 4.0f, 18.0f, 15.0f,
                     PortOnlinePage < pages - 1 ? BT_NORMAL : BT_OFF, a))
            PortOnlinePage++, PortOnlineFade = 0.4f;
    }
    for (i = 0; i < per && PortOnlinePage * per + i < n; i++) {
        int k = PortOnlinePage * per + i;
        float dx, t = OnEnter(i, &dx), y = y0 + 34.0f + (float)i * 42.0f, x = cx + 12.0f + dx;
        float w = cw - 24.0f;
        char line[48];

        snprintf(line, sizeof line, "%s   %s", kind == FK_IN ? PortFrTx("QUIERE SER TU AMIGO", "WANTS TO BE YOUR FRIEND")
                                                       : PortFrTx("PENDIENTE", "PENDING"), code[k]);
        OnCard(OB_CARD0 + i, code[k], name[k], line, kind == FK_IN ? OnGreen : OnGold, kind == FK_IN,
               x, y, w, 34.0f, 0.0f, a * t);
        if (kind == FK_IN) {
            if (OnButton(OB_ACT0 + i, PortFrTx("ACEPTAR", "ACCEPT"), x + w - 176.0f, y + 7.0f, 80.0f,
                         20.0f, BT_MAIN, a * t)) {
                port_online_tell("accept", code[k]);
                PortOnlineDrop(code[k]);
            }
            if (OnButton(OB_ACT2 + i, PortFrTx("RECHAZAR", "DECLINE"), x + w - 90.0f, y + 7.0f, 80.0f,
                         20.0f, BT_NORMAL, a * t)) {
                port_online_tell("reject", code[k]);
                PortOnlineDrop(code[k]);
            }
        } else if (OnButton(OB_ACT0 + i, PortFrTx("CANCELAR", "CANCEL"), x + w - 90.0f, y + 7.0f, 80.0f,
                            20.0f, BT_NORMAL, a * t)) {
            port_online_tell("cancel", code[k]);
            PortOnlineDrop(code[k]);
        }
    }
}

/* ------------------------------------------------------------- PROFILE */

static void PortOnlineProfile(float cx, float cw, float a, int searching, int nin, int fin)
{
    static const char *const es[PS_N] = { "MI PERFIL", "MI R\xc3\x89" "CORD", "AMIGOS", "SOLICITUDES RECIBIDAS",
                                          "SOLICITUDES ENVIADAS" };
    static const char *const en[PS_N] = { "MY PROFILE", "MY RECORD", "FRIENDS", "REQUESTS RECEIVED", "REQUESTS SENT" };
    float sw = cw / (float)PS_N, y0 = 86.0f;
    int i, st;

    for (i = 0; i < PS_N; i++) {
        float x = cx + sw * (float)i;
        int on = PortOnlineSub == i;
        char t[48];

        if (OnArea(OB_SUB0 + i, x + 2.0f, 62.0f, sw - 4.0f, 18.0f, &st) && !on)
            PortOnlineOpenSub(i);
        if (i == PS_IN && nin)
            snprintf(t, sizeof t, "%s (%d)", PortFrTx(es[i], en[i]), nin);
        else
            snprintf(t, sizeof t, "%s", PortFrTx(es[i], en[i]));
        {
            static const float p0[4] = { 0.10f, 0.10f, 0.095f, 0.82f }, p1[4] = { 0.04f, 0.04f, 0.038f, 0.86f };
            static const float q0[4] = { 0.44f, 0.11f, 0.07f, 0.95f }, q1[4] = { 0.22f, 0.05f, 0.03f, 0.96f };
            OnVGrad(x + 2.0f, 62.0f, sw - 4.0f, 18.0f, on ? q0 : p0, on ? q1 : p1, 1.0f);
            OnFrame(x + 2.0f, 62.0f, sw - 4.0f, 18.0f, 0.7f, 0.74f, 0.58f, 0.30f, 0.75f);
        }
        if (st == 2)
            OnFrame(x + 2.0f, 62.0f, sw - 4.0f, 18.0f, 1.0f, 1.0f, 0.30f, 0.22f, 1.0f);
        else if (st)
            OnFrame(x + 2.0f, 62.0f, sw - 4.0f, 18.0f, 0.8f, 0.92f, 0.78f, 0.46f, 0.9f);
        if (i == PS_IN && fin && !on) {        /* a new request: lit red */
            float p = 0.6f + 0.4f * sinf(PortOnlineT * 5.0f);
            OnFrame(x + 2.0f, 62.0f, sw - 4.0f, 18.0f, 1.2f, 1.0f, 0.2f, 0.12f, p);
        }
        OnText(t, x + sw * 0.5f, 65.0f, 1, 0.40f, sw - 10.0f,
               on ? OnAmber : i == PS_IN && nin ? OnRed : OnPale, 1.0f);
    }
    switch (PortOnlineSub) {
    case PS_ME:      PortOnlineMe(cx, cw, y0, a); break;
    case PS_RECORD:  PortOnlineRecord(cx, cw, y0, a); break;
    case PS_FRIENDS: PortOnlineFriends(cx, cw, y0, a, searching); break;
    case PS_IN:      PortOnlineRequests(FK_IN, cx, cw, y0, a); break;
    default:         PortOnlineRequests(FK_OUT, cx, cw, y0, a); break;
    }
}

/* LOBBIES, QUICK MATCH, PARTY: no system yet (stages 4 and 7). What there
 * is is shown -- you, for the party -- and the actions are off. */
/* ------------------------------------------------------------- LOBBIES
 *
 * Port, not in the binary (docs/research/ONLINE-PHASE-PLAN.md, stage 3):
 * EOS lobbies through runtime/mp_eos.c's mplobby_* calls.
 *
 *   not in a lobby   left, the open lobbies (ALL, or those with MY RULES,
 *                    the rules of CREATE LOBBY), refreshed every 5 seconds,
 *                    a click joins; a private lobby's KEY and JOIN under
 *                    them. Right, CREATE LOBBY: its name, PUBLIC / PRIVATE,
 *                    the players (2..8) and the rules (the rules window,
 *                    runtime/debug_menu.c, with HOST ADVANTAGE).
 *   in a lobby       left, the members' banners (HOST, READY); right, the
 *                    lobby, its key (COPY), its rules, READY and LEAVE. The
 *                    host also has EDIT RULES and, for the member chosen,
 *                    FIGHT (once they are ready), KICK and PROMOTE.
 *
 * FIGHT is the lobby's "go": the member's mpnet_poll takes it and connects
 * to the host, who hosts, and the screen goes on as FIND MATCH does once
 * connected (the end of FE_Task_Online). The lobby's rules are the online
 * block (rules_set_active) while this game is in it. No ping yet. */
void lobby_rules_open(const online_rules *r, void (*done)(const online_rules *));  /* debug_menu.c */

#define LB_ROWS 5
static online_rules PortLobbyDraft;     /* CREATE LOBBY's rules */
static int   PortLobbyDraftSet;
static char  PortLobbyName[32];
static int   PortLobbyNameMine;         /* the name typed, not the default */
static int   PortLobbyPriv, PortLobbyMax = 2;
static int   PortLobbyMine;             /* the list: 1 only lobbies with MY RULES */
static char  PortLobbyKey[32];         /* a key, or part of a name */
static int   PortLobbyKeyWait;          /* a key searched, its lobby to be joined */
static float PortLobbyNext;             /* PortOnlineT of the next search */
static struct mplobby_info PortLobbyRes[MPLOBBY_MAX_RESULTS];
static int   PortLobbyResN = -1;        /* -1 not searched yet */
static int   PortLobbyReady;
static char  PortLobbySel[40];          /* the member chosen (EOS user) */
static int   PortLobbyWasState;
static int   PortLobbyRulesOn;          /* the lobby's rules made the online block */

/* ---- the room: 1 VS 1, ROTATION, the line (port, Mary 2026-11-12) ----
 *
 * runtime/lobby_queue.h has the line and the options. The leader (the
 * lobby's owner) keeps the line in step with who is in (PortRoomOwner):
 * the members' requests ("want"), a fight's end ("res", each fighter's own,
 * counted once by the call's number kept in the line) turning it by the
 * options, the next fight called by itself when the room says so. Anyone
 * may be the leader: a new one picks it all up from the lobby's
 * attributes. The fight is the first two's, the first hosting. */
static void PortLobbySay(const char *s);
/* rollback.c: SPECTATORS (ONLINE stage 4c) */
void rb_watch_begin(const char *host);
void rb_watch_stop(void);
int  rb_watch_state(void);
static int   PortRoomView;              /* the right panel: 0 the lobby, 1 the options */
static float PortRoomSure;              /* DISSOLVE pressed once: seconds to press again */
static int   PortRoomPrimed;            /* the leader's: the wants there before, not acted on */
static char  PortRoomWantWho[MPLOBBY_MAX_MEMBERS][40], PortRoomWantSeen[MPLOBBY_MAX_MEMBERS][72];
static char  PortRoomPassSeen[MPLOBBY_MAX_MEMBERS][72];  /* asks to pass answered NO here */
static char  PortRoomAutoKey[160];      /* the fight the countdown is for */
static float PortRoomAutoAt;            /* PortOnlineT the next fight is called */
static char  PortRoomPair[96];          /* this player's last pair: a new one, a new series */
static char  PortRoomShown[24];         /* the call whose end was told */
static char  PortLobbyFightRes[4];      /* this game's fight: "W1", "L0"..., "" none */
static char  PortRoomLevelGo[24];       /* the call whose stage was taken */
static float PortRoomCalledAt;          /* PortOnlineT then */
static char  PortRoomRematch[24];       /* a series' fight counted, not over: the same two again */
static char  PortRoomReadyKey[160];     /* the two the READY clock is for */
static float PortRoomReadyAt;           /* PortOnlineT their time is up, 0 none */
static int   PortRoomWin;               /* 0 none, 1 OPTIONS, 2 the stages */
static int   PortRoomShowSt = -1;       /* the stage the arrows show, -1 not yet */
static void PortRoomCallNext(const struct mplobby_member *m, int n, const lq_line *l, const lq_opts *o);
int  stage_room_level(int place);       /* runtime/debug_menu.c */

/* A fight in an online lobby ended by the rounds (GameCode.c, after
 * QuitAsWin / QuitAsLose): side 0 player one took it, -1 drawn. Kept for the room
 * (PortOnlineBackToLobby reports it): won or lost, the series over. */
int rb_local_p1(void);                  /* runtime/rollback.c, port */

void PortLobbyFightOver(int side)
{
    int a, b, need = rules_series_needed(), who = rules_series_score(&a, &b);
    int won = (side == 0) == (rb_local_p1() != 0);

    if (side < 0) {                     /* drawn on time: nobody's (lq_draw) */
        snprintf(PortLobbyFightRes, sizeof PortLobbyFightRes, "D1");
        return;
    }
    snprintf(PortLobbyFightRes, sizeof PortLobbyFightRes, "%c%d", won ? 'W' : 'L',
             need == 0 || who >= 0);
}

static void PortRoomReport(int lost)
{
    if (PortLobbyFightRes[0] && !lost)
        PortRecordFight(PortLobbyFightRes);     /* port: the PROFILE's record, a hill's streak */
    mplobby_report(PortLobbyFightRes[0] && !lost ? PortLobbyFightRes : "X0");
    PortLobbyFightRes[0] = 0;
    PortRoomCalledAt = 0.0f;            /* told: the call's watch ends */
    rules_set_room_level(-1);           /* the room's stage was that fight's */
}

static int PortRoomOpts(lq_opts *o)
{
    if (lq_opts_decode(mplobby_room(), o))
        return 1;
    lq_opts_default(o);
    return 0;
}

static const struct mplobby_member *PortRoomMember(const struct mplobby_member *m, int n,
                                                   const char *who)
{
    int i;
    for (i = 0; who && i < n; i++)
        if (!strcmp(m[i].who, who))
            return &m[i];
    return NULL;
}

/* a member's report of call `gn`: 'W', 'L', 'X', or 0 none yet; *over the
 * series over */
static int PortRoomRes(const struct mplobby_member *p, const char *gn, int *over)
{
    size_t k = strlen(gn);

    *over = 0;
    if (!p || strncmp(p->res, gn, k) || p->res[k] != ':')
        return 0;
    *over = p->res[k + 2] == '1';
    return p->res[k + 1];
}

/* The call now (the lobby's "go"): its number, A, B; 0 none. With the
 * line, `busy` 1 while its end is not counted yet. */
static int PortRoomCall(const lq_line *l, char *gn, char *ga, char *gb, int *busy)
{
    const struct mplobby_info *in = mplobby_info();

    *busy = 0;
    if (!in || !mplobby_go_parts(in->go, gn, 24, ga, 40, gb, 40))
        return 0;
    *busy = strcmp(l->done, gn) != 0;
    return 1;
}

/* the leader: the line kept, the requests, a fight's end, the next call */
static void PortRoomOwner(const struct mplobby_member *m, int n)
{
    lq_opts o;
    lq_line l;
    char ids[MPLOBBY_MAX_MEMBERS][LQ_ID], t[LQ_TEXT], gn[24], ga[40], gb[40];
    int i, busy, busy_now = 0;

    if (!PortRoomOpts(&o)) {            /* a new lobby: the default room */
        lq_opts_encode(&o, t, sizeof t);
        mplobby_set_room(t);
    }
    if (!lq_decode(mplobby_line(), &l))
        lq_clear(&l);
    {
        const char *lead = NULL;
        for (i = 0; i < n; i++) {
            snprintf(ids[i], LQ_ID, "%s", m[i].who);
            if (m[i].owner)
                lead = m[i].who;
        }
        int had = l.npend;
        lq_sync(&l, (const char (*)[LQ_ID])ids, n, o.ask, lead);
        if (l.npend > had)
            printf("online: room: someone asks to come in (%d waiting)\n", l.npend);
    }
    {
        /* a test aid: UMK3_LOBBY_AUTOACCEPT=<seconds> lets one who asks in
         * after that long, the window seen first */
        static float since;
        const char *aa = getenv("UMK3_LOBBY_AUTOACCEPT");
        if (aa && l.npend) {
            since += 1.0f / 60.0f / limeFPSScaleFactor;
            if (since > (float)atof(aa)) {
                printf("lobby test: accepting who asked\n");
                lq_accept(&l, l.pend[0]);
                since = 0.0f;
            }
        }
    }

    if (PortRoomCall(&l, gn, ga, gb, &busy_now) == 0)
        busy_now = 0;
    /* the requests: each member's newest, once */
    for (i = 0; i < n; i++) {
        int k, slot = -1;
        const char *act = strchr(m[i].want, ':');
        for (k = 0; k < MPLOBBY_MAX_MEMBERS; k++)
            if (!strcmp(PortRoomWantWho[k], m[i].who))
                slot = k;
        if (slot < 0)
            for (k = 0; k < MPLOBBY_MAX_MEMBERS && slot < 0; k++)
                if (!PortRoomWantWho[k][0] || !PortRoomMember(m, n, PortRoomWantWho[k]))
                    slot = k;
        if (slot < 0 || !strcmp(PortRoomWantSeen[slot], m[i].want))
            continue;
        snprintf(PortRoomWantWho[slot], 40, "%s", m[i].who);
        snprintf(PortRoomWantSeen[slot], 72, "%s", m[i].want);
        if (!PortRoomPrimed || !act || !(m[i].owner || lq_allowed(&o, act + 1)))
            continue;
        act++;
        if (!strcmp(act, "in") || !strcmp(act, "out"))
            lq_set_in(&l, m[i].who, act[0] == 'i');
        else if (!strcmp(act, "up") || !strcmp(act, "down"))
            lq_move(&l, m[i].who, act[0] == 'u' ? -1 : 1);
        else if (!strncmp(act, "cede:", 5)) {
            /* one of the two about to fight gives their place to one
             * waiting who asked to pass */
            int at = lq_find(&l, m[i].who), to = lq_find(&l, act + 5);
            if (at >= 0 && at < 2 && to != 0 && to != 1 && !busy_now)
                lq_swap(&l, m[i].who, act + 5);
        }
        printf("online: room: %s asks %s\n", m[i].name, act);
    }
    PortRoomPrimed = 1;

    /* the fight called: counted once both told how it ended (or left) */
    if (PortRoomCall(&l, gn, ga, gb, &busy) && busy) {
        const struct mplobby_member *pa = PortRoomMember(m, n, ga), *pb = PortRoomMember(m, n, gb);
        int oa, ob, ra = PortRoomRes(pa, gn, &oa), rb = PortRoomRes(pb, gn, &ob);
        /* both told how it ended -- or one of the two left the lobby: over
         * at once, FIGHT again (Mary: the room stayed FIGHTING, CALL IT
         * OFF up, the stage locked) */
        if ((ra || !pa) && (rb || !pb) || !pa || !pb) {
            const char *w = NULL, *d = NULL;
            if (!pa || !pb)
                printf("online: room: a fighter left, the call is over\n");
            int over = 0;
            if (ra == 'W' || ra == 'L') {
                w = ra == 'W' ? ga : gb;
                d = ra == 'W' ? gb : ga;
                over = oa;
            } else if (rb == 'W' || rb == 'L') {
                w = rb == 'W' ? gb : ga;
                d = rb == 'W' ? ga : gb;
                over = ob;
            }
            if (w && !over) {           /* a series goes on: the rematch, by itself */
                snprintf(PortRoomRematch, sizeof PortRoomRematch, "%s", gn);
                printf("online: room: the series goes on, a rematch\n");
            }
            if (w && over && lq_result(&l, &o, w, d))
                printf("online: room: the line turned\n");
            else if (!w && (ra == 'D' || rb == 'D') && lq_draw(&l, &o, ga, gb))
                printf("online: room: a draw, both to the back\n");
            snprintf(l.done, sizeof l.done, "%s", gn);
            busy = 0;
        }
    }

    lq_encode(&l, t, sizeof t);
    mplobby_set_line(t);

    /* the READY clock: one of the first two not ready in time goes to the
     * line's back, the next comes up (Mary) */
    if (o.readyt > 0 && !busy && l.n > 2) {
        const struct mplobby_member *p0 = PortRoomMember(m, n, l.id[0]), *p1 = PortRoomMember(m, n, l.id[1]);
        char key[160];
        snprintf(key, sizeof key, "%s|%s|%s", l.done, l.id[0], l.id[1]);
        if (p0 && p1 && p0->ready && p1->ready)
            PortRoomReadyAt = 0.0f, PortRoomReadyKey[0] = 0;
        else if (strcmp(key, PortRoomReadyKey)) {
            snprintf(PortRoomReadyKey, sizeof PortRoomReadyKey, "%s", key);
            PortRoomReadyAt = PortOnlineT + (float)o.readyt;
        } else if (PortRoomReadyAt > 0.0f && PortOnlineT >= PortRoomReadyAt) {
            char slow[2][LQ_ID];
            int k, ns = 0;
            if (!p0 || !p0->ready)
                snprintf(slow[ns++], LQ_ID, "%s", l.id[0]);
            if (!p1 || !p1->ready)
                snprintf(slow[ns++], LQ_ID, "%s", l.id[1]);
            for (k = 0; k < ns; k++) {
                lq_set_in(&l, slow[k], 0);
                lq_set_in(&l, slow[k], 1);  /* out and in again: the line's back */
            }
            printf("online: room: not ready in time, %d to the back\n", ns);
            lq_encode(&l, t, sizeof t);
            mplobby_set_line(t);
            PortRoomReadyAt = 0.0f;
            PortRoomReadyKey[0] = 0;
        }
    } else
        PortRoomReadyAt = 0.0f;

    /* the next fight by itself: the first two ready, a few seconds after;
     * a series' rematch, so, whatever the room's NEXT FIGHT */
    if ((o.autostart || (PortRoomRematch[0] && !strcmp(PortRoomRematch, l.done))) && !busy && l.n >= 2) {
        const struct mplobby_member *p0 = PortRoomMember(m, n, l.id[0]), *p1 = PortRoomMember(m, n, l.id[1]);
        char key[160];
        snprintf(key, sizeof key, "%s|%s|%s", l.done, l.id[0], l.id[1]);
        if (!p0 || !p1 || !p0->ready || !p1->ready)
            PortRoomAutoKey[0] = 0;
        else if (strcmp(key, PortRoomAutoKey)) {
            snprintf(PortRoomAutoKey, sizeof PortRoomAutoKey, "%s", key);
            PortRoomAutoAt = PortOnlineT + 5.0f;
        } else if (PortOnlineT >= PortRoomAutoAt && PortRoomAutoAt > 0.0f) {
            printf("online: room: next fight by itself, %s vs %s\n", p0->name, p1->name);
            PortRoomCallNext(m, n, &l, &o);
            PortRoomRematch[0] = 0;
            PortRoomAutoAt = 0.0f;
        }
    } else
        PortRoomAutoKey[0] = 0;
}

/* everyone, each frame in a lobby: a new pair is a new series; a fight's
 * end told once */
static void PortRoomTick(void)
{
    struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
    const struct profile *me = prof_get();
    const struct mplobby_info *in = mplobby_info();
    int n = mplobby_members(m, MPLOBBY_MAX_MEMBERS), i;
    char gn[24], ga[40], gb[40];
    const char *mine = NULL;

    if (!in)
        return;
    for (i = 0; me && i < n; i++)
        if (!strcmp(m[i].code, me->id))
            mine = m[i].who;
    if (mplobby_am_owner())
        PortRoomOwner(m, n);
    else
        PortRoomPrimed = 0;
    if (!mplobby_go_parts(in->go, gn, sizeof gn, ga, sizeof ga, gb, sizeof gb))
        return;
    if (mine && (!strcmp(mine, ga) || !strcmp(mine, gb))) {
        char pair[96];
        snprintf(pair, sizeof pair, "%s|%s", ga, gb);
        if (strcmp(pair, PortRoomPair)) {
            if (PortRoomPair[0])
                rules_series_reset();   /* another opponent: a new series */
            snprintf(PortRoomPair, sizeof PortRoomPair, "%s", pair);
        }
        if (strcmp(gn, PortRoomLevelGo)) {
            /* the room's stage for this fight, -1 the fight's own way */
            snprintf(PortRoomLevelGo, sizeof PortRoomLevelGo, "%s", gn);
            rules_set_room_level(stage_room_level(mplobby_go_stage(in->go)));
            PortRoomCalledAt = PortOnlineT;
            if (in->koth)
                PortKothCalled(m, n, mine, ga, gb);     /* the king, for the fight's HUD */
        } else if (PortRoomCalledAt > 0.0f && !isMPConnected() && mplobby_am_owner() == 0
                   && strstr(mplobby_line(), gn) && PortOnlineT - PortRoomCalledAt > 1.0f) {
            /* the leader CALLED IT OFF (the call counted in the line) before
             * this side was in it: no fight -- the search stops here */
            mpnet_cancel_find();
            PortRoomReport(1);
            PortRoomCalledAt = 0.0f;
            printf("online: room: call %s called off\n", gn);
        } else if (PortRoomCalledAt > 0.0f && PortOnlineT - PortRoomCalledAt > 45.0f && !isMPConnected()) {
            /* called, and after 45 seconds here still no fight: it ended
             * before it began -- told, or the room showed it FIGHTING for
             * good (Mary) */
            const struct mplobby_member *me2 = NULL;
            int k;
            for (k = 0; k < n; k++)
                if (!strcmp(m[k].who, mine))
                    me2 = &m[k];
            if (me2 && strncmp(me2->res, gn, strlen(gn))) {
                printf("online: room: call %s never became a fight\n", gn);
                PortRoomReport(1);
            }
            PortRoomCalledAt = 0.0f;
        }
    }
    if (strcmp(PortRoomShown, gn)) {
        const struct mplobby_member *pa = PortRoomMember(m, n, ga), *pb = PortRoomMember(m, n, gb);
        int oa, ob, ra = PortRoomRes(pa, gn, &oa), rb = PortRoomRes(pb, gn, &ob);
        if ((ra || !pa) && (rb || !pb)) {
            const struct mplobby_member *w = ra == 'W' ? pa : ra == 'L' ? pb
                                           : rb == 'W' ? pb : rb == 'L' ? pa : NULL;
            char line[96];
            if (w && PortRoomShown[0]) {
                snprintf(line, sizeof line, PortFrTx("%s GAN\xc3\x93 LA PELEA", "%s WON THE FIGHT"),
                         OnName(w->name));
                PortLobbySay(line);
            } else if ((ra == 'D' || rb == 'D') && PortRoomShown[0])
                PortLobbySay(PortFrTx("LA PELEA QUEDÃ EN EMPATE", "THE FIGHT WAS A DRAW"));
            snprintf(PortRoomShown, sizeof PortRoomShown, "%s", gn);
        } else if (!PortRoomShown[0])
            snprintf(PortRoomShown, sizeof PortRoomShown, "-");   /* a call before this game came */
    }
}

static void PortRoomReset(void)
{
    PortRoomView = 0;
    PortRoomSure = 0.0f;
    PortRoomPrimed = 0;
    memset(PortRoomWantWho, 0, sizeof PortRoomWantWho);
    memset(PortRoomWantSeen, 0, sizeof PortRoomWantSeen);
    PortRoomAutoKey[0] = 0;
    PortRoomPair[0] = 0;
    PortRoomShown[0] = 0;
    PortRoomLevelGo[0] = 0;
    PortRoomCalledAt = 0.0f;
    PortRoomRematch[0] = 0;
    PortRoomReadyKey[0] = 0;
    PortRoomReadyAt = 0.0f;
    PortRoomWin = 0;
    PortRoomShowSt = -1;
    rules_set_room_level(-1);
}

static const char *PortRoomModeText(const lq_opts *o)
{
    static char s[96];
    if (o->mode == LQ_1V1)
        return PortFrTx("MODO 1 VS 1", "1 VS 1");
    snprintf(s, sizeof s, "%s, %s", PortFrTx("ROTACI\xc3\x93N", "ROTATION"),
             o->after == LQ_BOTH_ROTATE ? PortFrTx("LOS DOS ROTAN", "BOTH ROTATE")
                                        : PortFrTx("GANADOR SE QUEDA", "WINNER STAYS"));
    return s;
}

static void PortLobbySay(const char *s)
{
    snprintf(PortToast, sizeof PortToast, "%s", s);
    PortToastT = 240.0f;
}

/* An online fight refused before it loaded (runtime/rollback.c's gate:
 * the two hellos' rules differ, another version, no answer, the link
 * gone). Task_GameInit loads the front end again; it opens on the ONLINE
 * screen -- the stack unwound to it, LOBBIES when in a lobby -- with the
 * reason in the notice, longer than the others'. */
void PortOnlineRefused(int why)
{
    int i;

    switch (why) {
    case 1:  PortLobbySay(PortFrTx("LAS REGLAS NO COINCIDEN: NO HAY PELEA",
                                   "THE RULES DO NOT MATCH: NO FIGHT")); break;
    case 2:  PortLobbySay(PortFrTx("EL OTRO JUEGO ES DE OTRA VERSI\xc3\x93N: NO HAY PELEA",
                                   "THE OTHER GAME IS ANOTHER VERSION: NO FIGHT")); break;
    case 3:  PortLobbySay(PortFrTx("EL OTRO JUGADOR NO RESPONDI\xc3\x93",
                                   "THE OTHER PLAYER DID NOT ANSWER")); break;
    default: PortLobbySay(PortFrTx("SE PERDI\xc3\x93 LA CONEXI\xc3\x93N",
                                   "THE CONNECTION WAS LOST")); break;
    }
    PortToastT = 480.0f;
    if (mplobby_state() == MPLOBBY_IN)
        PortOnlineSection = OS_LOBBIES;
    PortRoomReport(1);                  /* the room: no result */
    PortLobbyReady = 0;                 /* ready again by hand */
    mplobby_set_ready(0);
    PendingPush = PendingPop = PendingPopAll = -1;
    for (i = FE_TaskStackPointer - 1; i >= 0; i--)
        if (FE_CurrentTaskStack[i] == PORT_TASK_ONLINE)
            break;
    if (i >= 0) {
        FE_TaskStackPointer = i;
        FE_CurrentTask = PORT_TASK_ONLINE;
    } else {                            /* not from the ONLINE screen: the main menu */
        FE_TaskStackPointer = 0;
        FE_CurrentTask = 0;
    }
    printf("online: the fight was refused (%d), back to %s\n", why,
           i >= 0 ? "the ONLINE screen" : "the main menu");
}

/* An online fight's end (the summary, FE task 0x28) or a lost link (the
 * "connection lost" screen, 0x2c), when the fight came from the ONLINE
 * screen: straight back to it -- LOBBIES when in a lobby, the session ended,
 * a notice when the link was lost -- instead of the binary's screens, whose
 * ways out led to the main menu or its searching lobby (Mary). A series
 * goes on: the host calls the next fight from the room. 0 when the ONLINE
 * screen is not on the stack (the binary's own screens then). */
void disableHeartbeat(void);
void endMP(void);
void mpnet_cancel_find(void);

int PortOnlineBackToLobby(int lost)
{
    int i;

    for (i = FE_TaskStackPointer - 1; i >= 0; i--)
        if (FE_CurrentTaskStack[i] == PORT_TASK_ONLINE)
            break;
    if (i < 0)
        return 0;
    if (lost && PortLobbyFightRes[0])
        lost = 0;                       /* the fight had ended: the other left first */
    if (lost) {
        PortLobbySay(PortFrTx("CONEXI\xc3\x93N PERDIDA", "CONNECTION LOST"));
        PortToastT = 480.0f;
    }
    if (mplobby_state() == MPLOBBY_IN)
        PortOnlineSection = OS_LOBBIES;
    PortRoomReport(lost);               /* the room: how it ended */
    /* what the summary (FE task 0x28) would have reset at its top, which
     * this skips: with pressedPlay still 1 the next fight's select screen
     * stood locked, as if PLAY were pressed (Mary: no fighter could be
     * chosen after the first fight); the winner's WaitForOpponent too */
    pressedPlay = 0;
    opponentPressedPlay = 0;
    WaitForOpponent = 0;
    if (lost || (mplobby_info() && mplobby_info()->quick)) {
        /* ready again by hand; QUICK MATCH's room calls the next fight by
         * itself, so READY is the rematch there (its rules: one fight) */
        PortLobbyReady = 0;
        mplobby_set_ready(0);
        if (!lost)
            PortLobbySay(PortFrTx("LISTO PARA LA REVANCHA, O SALIR", "READY FOR A REMATCH, OR LEAVE"));
    }
    disableHeartbeat();
    endMP();
    mpnet_cancel_find();                /* the notice says it, not LOST */
    GameMode = 0;
    PendingPush = PendingPop = PendingPopAll = -1;
    while (FE_TaskStackPointer > i) {
        FE_TaskStackPointer--;
        FE_Special_Destroys();
        FE_CurrentTask = FE_CurrentTaskStack[FE_TaskStackPointer];
        FE_Special_Inits();
    }
    FE_FadeAdd = 1.0f / 30.0f;
    printf("online: back to the ONLINE screen%s\n", lost ? " (the link was lost)" : "");
    return 1;
}

/* this player's banner for the lobby: as the launcher writes a friend's look
 * (gamecode_stubs.c port_online_friend_look reads it back) */
static void PortLobbyMe(void)
{
    const struct profile *me = prof_get();
    char look[48], ang[8];

    if (!me)
        return;
    if (me->angle >= 0)
        snprintf(ang, sizeof ang, "%d", me->angle);
    else
        snprintf(ang, sizeof ang, "-");
    snprintf(look, sizeof look, "%d|%06x|%c|%06x|%s|%d", me->icon, me->color & 0xffffffu,
             me->dark == 1 ? 'D' : me->dark == 2 ? 'C' : 'L', me->color2 & 0xffffffu, ang,
             me->alt);
    mplobby_set_me(me->id, me->name, look, PortLobbyReady);
    mplobby_set_msg(prof_rec()->msg);   /* port: the PROFILE's message, with the banner */
}

/* the rules in two short lines */
static void PortLobbyRulesText(const char *text, char *l1, int n1, char *l2, int n2)
{
    online_rules r;
    char f[32], t[24];
    int i, k = 0;

    if (!text || !rules_decode(text, &r)) {
        snprintf(l1, (size_t)n1, "%s", PortFrTx("REGLAS DE OTRA VERSI\xc3\x93N", "ANOTHER VERSION'S RULES"));
        l2[0] = 0;
        return;
    }
    if (r.series > 1)
        snprintf(f, sizeof f, PortFrTx("%d PELEAS", "%d FIGHTS"), r.series);
    else
        snprintf(f, sizeof f, "%s", PortFrTx("1 PELEA", "1 FIGHT"));
    if (r.time == 0)
        snprintf(t, sizeof t, "%s", PortFrTx("SIN TIEMPO", "NO TIME LIMIT"));
    else
        snprintf(t, sizeof t, PortFrTx("TIEMPO %d", "TIME %d"), r.time);
    if (r.best_of == 1)
        snprintf(l1, (size_t)n1, PortFrTx("1 RONDA, %s, %s", "1 ROUND, %s, %s"), f, t);
    else
        snprintf(l1, (size_t)n1, PortFrTx("MEJOR DE %d, %s, %s", "BEST OF %d, %s, %s"), r.best_of, f, t);
    for (i = 0; i < 20; i++)
        k += (r.kodes >> i) & 1;
    if (k)
        snprintf(t, sizeof t, "%d KODE%s", k, k > 1 ? "S" : "");
    else
        snprintf(t, sizeof t, "%s", PortFrTx("SIN KODES", "NO KODES"));
    snprintf(l2, (size_t)n2, "%s%s%s", r.kombo_slide ? "" : "KOMBO SLIDE OFF, ",
             r.host_adv ? "" : PortFrTx("LADO AL AZAR, ", "SIDE DRAWN, "), t);
}

static void PortLobbyDraftDone(const online_rules *r)
{
    PortLobbyDraft = *r;
}

static void PortLobbyRulesDone(const online_rules *r)
{
    char t[ONLINE_RULES_TEXT];

    rules_encode(r, t, sizeof t);
    mplobby_set_rules(t);
}

static void PortLobbySearch(void)
{
    char t[ONLINE_RULES_TEXT];

    rules_encode(&PortLobbyDraft, t, sizeof t);
    mplobby_search(PortLobbyMine ? t : NULL, NULL);
    PortLobbyNext = PortOnlineT + 5.0f;
}

/* ---------------------------------------------------------- QUICK MATCH
 *
 * Port, not in the binary (docs/research/ONLINE-PHASE-PLAN.md, stage 5).
 * FIND OPPONENT looks for a quick lobby (mp_eos.c "qm": the netcode's
 * version, the default rules, a free place) and joins the first; with none
 * it makes one, two players, and waits, looking again every few seconds:
 * two games that made theirs at the same moment would wait forever, so the
 * one whose lobby's id is the greater leaves it for the other's. Once two
 * are in, both READY, the room's page takes over: its NEXT FIGHT BY ITSELF
 * calls the fight five seconds later, the stage drawn. After the fight the
 * room again, READY off: READY is a rematch, LEAVE the way out. */
enum { QM_IDLE, QM_SEARCH, QM_JOIN, QM_WAIT, QM_SWITCH };
static int   PortQuick;                 /* QM_* */
static float PortQuickSince;            /* PortOnlineT when FIND OPPONENT was pressed */
static float PortQuickNext;             /* PortOnlineT of the next search while waiting */
static int   PortQuickTries;            /* joins that failed (full, gone) in a row */
static char  PortQuickTo[128];          /* QM_SWITCH: the lobby to join once ours is left */
static int   PortQuickMatched;          /* in a quick lobby with an opponent found */
static online_rules PortQuickDraft;     /* the rules searched with (Mary: chosen at will, */
static int   PortQuickDraftSet;         /* the preset by default) */
int rb_version(void);                   /* runtime/rollback.c */

static void PortQuickRules(char *t, int n, char *tag, int tn)
{
    if (!PortQuickDraftSet) {
        rules_default(&PortQuickDraft);
        PortQuickDraftSet = 1;
    }
    rules_encode(&PortQuickDraft, t, n);
    snprintf(tag, (size_t)tn, "n%d", rb_version());
}

static void PortQuickDraftDone(const online_rules *r)
{
    PortQuickDraft = *r;
    PortQuickDraftSet = 1;
}

/* 1 while QUICK MATCH's rules are the preset (rules_default) */
static int PortQuickIsPreset(void)
{
    online_rules d;
    char a[ONLINE_RULES_TEXT], b[ONLINE_RULES_TEXT], tag[16];

    rules_default(&d);
    rules_encode(&d, a, sizeof a);
    PortQuickRules(b, sizeof b, tag, sizeof tag);
    return strcmp(a, b) == 0;
}

static void PortQuickFind(void)
{
    char t[ONLINE_RULES_TEXT], tag[16];

    PortQuickRules(t, sizeof t, tag, sizeof tag);
    mplobby_search_quick(t, tag);
    PortQuick = QM_SEARCH;
}

static void PortQuickStart(void)
{
    if (PortQuick != QM_IDLE || mplobby_state() != MPLOBBY_NONE || mpeos_state() != MPEOS_READY)
        return;
    PortLobbyReady = 0;
    PortLobbyMe();
    PortQuickSince = PortOnlineT;
    PortQuickTries = 0;
    printf("online: quick match: looking\n");
    PortQuickFind();
}

static void PortQuickCancel(void)
{
    if (PortQuick == QM_IDLE)
        return;
    PortQuick = QM_IDLE;
    PortQuickTo[0] = 0;
    if (mplobby_state() != MPLOBBY_NONE)
        mplobby_leave();
    printf("online: quick match: cancelled\n");
}

/* the first quick lobby with a free place, NULL none; `below` (not NULL):
 * only one with a single player whose id sorts before it */
static const struct mplobby_info *PortQuickPick(int n, const char *below)
{
    int i;

    for (i = 0; i < n; i++) {
        const struct mplobby_info *r = &PortLobbyRes[i];
        if (!r->quick || r->members >= r->max_members)
            continue;
        if (below && (r->members != 1 || strcmp(r->id, below) >= 0))
            continue;
        return r;
    }
    return NULL;
}

static void PortQuickTick(void)
{
    int st = mplobby_state(), n;
    const struct mplobby_info *r;

    if (PortQuick == QM_IDLE) {
        /* matched, and the opponent left: back to QUICK MATCH */
        const struct mplobby_info *in = mplobby_info();
        if (st != MPLOBBY_IN)
            PortQuickMatched = 0;
        else if (PortQuickMatched && in && in->quick && in->members < 2) {
            PortQuickMatched = 0;
            mplobby_leave();
            PortOnlineSection = OS_QUICK;
            PortLobbySay(PortFrTx("TU RIVAL SE FUE", "YOUR OPPONENT LEFT"));
            printf("online: quick match: the opponent left\n");
        }
        return;
    }
    if (mpeos_state() != MPEOS_READY) {
        PortQuickCancel();
        PortLobbySay(PortFrTx("SIN CONEXI\xc3\x93N A INTERNET", "NOT CONNECTED TO THE INTERNET"));
        return;
    }
    switch (PortQuick) {
    case QM_SEARCH:
        n = mplobby_results(PortLobbyRes, MPLOBBY_MAX_RESULTS);
        if (n < 0)
            break;                      /* still searching */
        PortLobbyResN = -1;             /* LOBBIES' list is not this one */
        r = PortQuickPick(n, NULL);
        if (r && PortQuickTries < 3) {
            printf("online: quick match: joining %s's\n", r->host);
            PortQuick = mplobby_join(r->id) ? QM_JOIN : QM_IDLE;
        } else {
            char t[ONLINE_RULES_TEXT], tag[16];
            lq_opts o;
            PortQuickRules(t, sizeof t, tag, sizeof tag);
            lq_opts_default(&o);
            o.autostart = 1;            /* the fight called by itself */
            o.stage = LQ_STAGE_RANDOM;
            o.line = LQ_LINE_LEADER;
            o.cede = 0;
            {
                char ot[LQ_OPTS_TEXT];
                lq_opts_encode(&o, ot, sizeof ot);
                mplobby_set_room(ot);
            }
            mplobby_set_quick(tag);
            printf("online: quick match: none open, waiting in a new one\n");
            PortQuick = mplobby_create("QUICK MATCH", t, 1, 2) ? QM_WAIT : QM_IDLE;
            PortQuickNext = PortOnlineT + 4.0f;
        }
        if (PortQuick == QM_IDLE)
            PortLobbySay(PortFrTx("NO SE PUDO, PRUEBA OTRA VEZ", "IT FAILED, TRY AGAIN"));
        break;
    case QM_JOIN:
        if (st == MPLOBBY_NONE) {       /* full or gone: look again */
            PortQuickTries++;
            PortQuickFind();
        }
        break;
    case QM_WAIT:
        if (st == MPLOBBY_NONE) {
            PortQuick = QM_IDLE;
            PortLobbySay(PortFrTx("NO SE PUDO, PRUEBA OTRA VEZ", "IT FAILED, TRY AGAIN"));
            break;
        }
        if (st != MPLOBBY_IN)
            break;
        {
            const struct mplobby_info *in = mplobby_info();
            if (!in || in->members >= 2 || !mplobby_am_owner())
                break;                  /* found: below */
            if (PortOnlineT >= PortQuickNext) {
                char t[ONLINE_RULES_TEXT], tag[16];
                PortQuickRules(t, sizeof t, tag, sizeof tag);
                mplobby_search_quick(t, tag);
                PortQuickNext = PortOnlineT + 4.0f;
            }
            n = mplobby_results(PortLobbyRes, MPLOBBY_MAX_RESULTS);
            if (n > 0 && (r = PortQuickPick(n, in->id)) != NULL) {
                /* another waits too, made at the same moment: theirs */
                snprintf(PortQuickTo, sizeof PortQuickTo, "%s", r->id);
                printf("online: quick match: another waits, going to %s's\n", r->host);
                mplobby_leave();
                PortQuick = QM_SWITCH;
            }
        }
        break;
    case QM_SWITCH:
        if (st == MPLOBBY_NONE) {
            PortQuick = mplobby_join(PortQuickTo) ? QM_JOIN : QM_IDLE;
            PortQuickTo[0] = 0;
        }
        break;
    }
    if ((PortQuick == QM_JOIN || PortQuick == QM_WAIT) && st == MPLOBBY_IN) {
        const struct mplobby_info *in = mplobby_info();
        if (in && in->members >= 2) {
            PortQuick = QM_IDLE;        /* the room's page from here */
            PortQuickMatched = 1;
            PortLobbyReady = 1;
            mplobby_set_ready(1);
            PortLobbyMe();
            PortLobbySay(PortFrTx("\xc2\xa1RIVAL ENCONTRADO!", "OPPONENT FOUND!"));
            printf("online: quick match: found, %d in the lobby\n", in->members);
        }
    }
}

/* ---------------------------------------------------------------- PARTY
 *
 * Port, not in the binary (docs/research/ONLINE-PHASE-PLAN.md, stage 6): a
 * private lobby of friends, the leader's. CREATE PARTY makes one (private,
 * up to 8, "PARTY OF <name>") whose room is the leader's: ROTATION, the
 * line moved by the leader alone, each fight called by the leader (FIGHT),
 * the stage the leader's, no passing. The friends are invited from the
 * PARTY page (one INVITE each: the party is made first if there is none,
 * the invites go out one by one once it is) or from the room's INVITE. An
 * invite received is on the PARTY page too, JOIN or X. The room's page does
 * the rest. */
static online_rules PortPartyDraft;
static int   PortPartyDraftSet;
static char  PortPartyQueue[8][16];     /* friends' codes to invite once in the party */
static int   PortPartyQueued;
static int   PortPartyPage;             /* the friends' list page */

static online_rules *PortPartyRules(void)
{
    if (!PortPartyDraftSet) {
        rules_default(&PortPartyDraft);
        PortPartyDraftSet = 1;
    }
    return &PortPartyDraft;
}

static void PortPartyDraftDone(const online_rules *r)
{
    PortPartyDraft = *r;
    PortPartyDraftSet = 1;
}

static int PortPartyIsPreset(void)
{
    online_rules d;
    char a[ONLINE_RULES_TEXT], b[ONLINE_RULES_TEXT];

    rules_default(&d);
    rules_encode(&d, a, sizeof a);
    rules_encode(PortPartyRules(), b, sizeof b);
    return strcmp(a, b) == 0;
}

static int PortPartyCreate(void)
{
    const struct profile *me = prof_get();
    char t[ONLINE_RULES_TEXT], ot[LQ_OPTS_TEXT], name[48];
    lq_opts o;

    if (mplobby_state() != MPLOBBY_NONE || mpeos_state() != MPEOS_READY)
        return 0;
    rules_encode(PortPartyRules(), t, sizeof t);
    lq_opts_default(&o);
    o.mode = LQ_ROTATION;               /* each fight the leader's call */
    o.line = LQ_LINE_LEADER;
    o.autostart = 0;
    o.stage = LQ_STAGE_LEADER;
    o.ask = 0;
    o.cede = 0;
    lq_opts_encode(&o, ot, sizeof ot);
    mplobby_set_room(ot);
    mplobby_set_key("");
    snprintf(name, sizeof name, PortFrTx("GRUPO DE %s", "PARTY OF %s"), me ? OnName(me->name) : "?");
    PortLobbyReady = 0;
    PortLobbyMe();
    printf("online: party: made\n");
    mplobby_set_quick("party");         /* the PROFILE's record knows it */
    if (!mplobby_create(name, t, 1, MPLOBBY_MAX_MEMBERS)) {
        PortLobbySay(PortFrTx("NO SE PUDO CREAR EL GRUPO", "THE PARTY COULD NOT BE MADE"));
        return 0;
    }
    return 1;
}

/* a friend to invite: now when in a lobby, else once the party is made */
static void PortPartyInvite(const char *code)
{
    int i;

    for (i = 0; i < PortPartyQueued; i++)
        if (!strcmp(PortPartyQueue[i], code))
            return;
    if (PortPartyQueued < 8)
        snprintf(PortPartyQueue[PortPartyQueued++], 16, "%s", code);
    if (mplobby_state() == MPLOBBY_NONE && !PortPartyCreate())
        PortPartyQueued = 0;
}

static void PortPartyTick(void)
{
    int st = mplobby_state(), ist;

    if (!PortPartyQueued)
        return;
    if (st == MPLOBBY_NONE) {           /* the party failed or was left */
        PortPartyQueued = 0;
        return;
    }
    if (st != MPLOBBY_IN)
        return;
    ist = mplobby_invite_status();
    if (ist == 1 || ist == 3)
        return;                         /* one at a time */
    printf("online: party: inviting %s\n", PortPartyQueue[0]);
    mplobby_invite(PortPartyQueue[0]);
    memmove(PortPartyQueue[0], PortPartyQueue[1], sizeof PortPartyQueue[0] * (size_t)(PortPartyQueued - 1));
    PortPartyQueued--;
}

/* ------------------------------------------------------ KING OF THE HILL
 *
 * Port, not in the binary (docs/research/ONLINE-PHASE-PLAN.md, "KING OF
 * THE HILL"). A hill is a public lobby tagged "koth" (mp_eos.c's "qm"),
 * eight places, "HILL OF <name>", its room the hill's: ROTATION, the winner
 * stays and the loser goes to the back, the next fight called by itself,
 * the stage drawn, in and out of the line freely. The king is the first of
 * the line once he has won.
 *
 * Each player keeps his own numbers in the hill as the member attribute
 * "kh" -- streak, best streak, crowns, respect, wins -- written after each
 * of his fights; everyone reads everyone's for the crown, the room's
 * SCOREBOARD and the fight's HUD (GameCode.c PortKothHud). Spectators rate
 * each fight they watched, 1 to 5 RESPECT ("rv": "<call>:<points>"), and
 * each fighter adds the points given to his call. A reign that ends goes to
 * the PROFILE's record (profiles.c prof_rec_koth). */
static online_rules PortKothDraft;
static int   PortKothDraftSet;
static int   PortKothStreak;            /* the room's MAX STREAK: 0 none, 3, 5, 10 */
static int   PortKothSearching;         /* waiting on mplobby_results */
static float PortKothSearchAt;
static struct mplobby_info PortKothRes[6];
static int   PortKothResN = -1;         /* -1 never searched */
/* this player's numbers in the hill (kh) */
static int   PortKothMyStreak, PortKothMyBest, PortKothMyCrowns, PortKothMyRespect, PortKothMyWins;
static char  PortKothMyCall[24];        /* the call this player last fought in */
static char  PortKothCounted[MPLOBBY_MAX_MEMBERS * 2][72];   /* respect votes already added */
/* the RESPECT window: the call to rate, until when */
static char  PortKothRateCall[24];
static char  PortKothRated[24];
static float PortKothRateUntil;
/* the fight's HUD (PortKothHud): who is the king, his streak, the names */
static int   PortKothHudOn, PortKothHudMine, PortKothHudStreak;
static char  PortKothHudKing[64], PortKothHudChal[64];
int PortKothBanner;                     /* frames left of NEW CHALLENGER (GameCode.c) */

static online_rules *PortKothRules(void)
{
    if (!PortKothDraftSet) {
        rules_default(&PortKothDraft);
        PortKothDraftSet = 1;
    }
    return &PortKothDraft;
}

static void PortKothDraftDone(const online_rules *r)
{
    PortKothDraft = *r;
    PortKothDraftSet = 1;
}

static int PortKothIsPreset(void)
{
    online_rules d;
    char a[ONLINE_RULES_TEXT], b[ONLINE_RULES_TEXT];

    rules_default(&d);
    rules_encode(&d, a, sizeof a);
    rules_encode(PortKothRules(), b, sizeof b);
    return strcmp(a, b) == 0;
}

/* a member's numbers in the hill, from "kh" */
static void PortKothParse(const struct mplobby_member *p, int *streak, int *best, int *crowns, int *resp,
                          int *wins)
{
    int v[5] = { 0, 0, 0, 0, 0 };

    if (p && p->kh[0])
        sscanf(p->kh, "%d,%d,%d,%d,%d", &v[0], &v[1], &v[2], &v[3], &v[4]);
    if (streak) *streak = v[0];
    if (best)   *best = v[1];
    if (crowns) *crowns = v[2];
    if (resp)   *resp = v[3];
    if (wins)   *wins = v[4];
}

static void PortKothPublish(void)
{
    char kh[40];

    snprintf(kh, sizeof kh, "%d,%d,%d,%d,%d", PortKothMyStreak, PortKothMyBest, PortKothMyCrowns,
             PortKothMyRespect, PortKothMyWins);
    mplobby_set_kh(kh);
}

static void PortKothReset(void)
{
    PortKothMyStreak = PortKothMyBest = PortKothMyCrowns = PortKothMyRespect = PortKothMyWins = 0;
    PortKothMyCall[0] = PortKothRateCall[0] = PortKothRated[0] = 0;
    PortKothRateUntil = 0.0f;
    memset(PortKothCounted, 0, sizeof PortKothCounted);
    PortKothHudOn = 0;
}

/* the king of the room: the first of the line once he has a streak; -1 none */
static int PortKothKing(const struct mplobby_member *m, int n, const lq_line *l)
{
    int i, s;

    if (!l || l->n < 1)
        return -1;
    for (i = 0; i < n; i++)
        if (!strcmp(m[i].who, l->id[0])) {
            PortKothParse(&m[i], &s, NULL, NULL, NULL, NULL);
            return s > 0 ? i : -1;
        }
    return -1;
}

static int PortKothCreate(void)
{
    const struct profile *me = prof_get();
    char t[ONLINE_RULES_TEXT], ot[LQ_OPTS_TEXT], name[48];
    lq_opts o;

    if (mplobby_state() != MPLOBBY_NONE || mpeos_state() != MPEOS_READY)
        return 0;
    rules_encode(PortKothRules(), t, sizeof t);
    lq_opts_default(&o);
    o.mode = LQ_ROTATION;
    o.after = LQ_WINNER_STAYS;          /* the king stays, the loser to the back */
    o.streak = PortKothStreak;
    o.line = LQ_LINE_INOUT;
    o.autostart = 1;
    o.stage = LQ_STAGE_RANDOM;
    o.ask = 0;
    o.cede = 0;
    o.readyt = 15;
    lq_opts_encode(&o, ot, sizeof ot);
    mplobby_set_room(ot);
    mplobby_set_key("");
    mplobby_set_quick("koth");
    snprintf(name, sizeof name, PortFrTx("COLINA DE %s", "HILL OF %s"), me ? OnName(me->name) : "?");
    PortKothReset();
    PortLobbyReady = 1;                 /* in the line, ready: the hill turns by itself */
    PortLobbyMe();
    printf("online: king of the hill: made\n");
    if (!mplobby_create(name, t, 0, MPLOBBY_MAX_MEMBERS)) {
        PortLobbySay(PortFrTx("NO SE PUDO CREAR LA COLINA", "THE HILL COULD NOT BE MADE"));
        return 0;
    }
    return 1;
}

static void PortKothSearch(void)
{
    if (mpeos_state() != MPEOS_READY || mplobby_state() != MPLOBBY_NONE)
        return;
    mplobby_search_quick(NULL, "koth");
    PortKothSearching = 1;
    PortKothSearchAt = PortOnlineT;
}

static void PortKothJoin(int i)
{
    if (i < 0 || i >= PortKothResN || mplobby_state() != MPLOBBY_NONE)
        return;
    PortKothReset();
    PortLobbyReady = 1;
    PortLobbyMe();
    printf("online: king of the hill: joining %s\n", PortKothRes[i].name);
    mplobby_join(PortKothRes[i].id);
}

/* PortRoomReport, every fight's end in a lobby: the PROFILE's record, and in
 * a hill the streak, the crown and the reign */
static void PortRecordFight(const char *res)
{
    const struct mplobby_info *in = mplobby_info();
    const struct profile *me = prof_get();
    struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
    int n = mplobby_members(m, MPLOBBY_MAX_MEMBERS), i, kind;
    char gn[24], ga[40], gb[40];
    const char *mine = NULL, *opp = NULL, *oppname = "?";
    const online_rules *r = rules_online();
    int myside = rb_local_p1() ? 0 : 1;
    long c1 = Character1, c2 = Character2;

    if (!in || !res || (res[0] != 'W' && res[0] != 'L' && res[0] != 'D'))
        return;
    for (i = 0; me && i < n; i++)
        if (!strcmp(m[i].code, me->id))
            mine = m[i].who;
    if (mplobby_go_parts(in->go, gn, sizeof gn, ga, sizeof ga, gb, sizeof gb) && mine)
        opp = !strcmp(mine, ga) ? gb : ga;
    for (i = 0; opp && i < n; i++)
        if (!strcmp(m[i].who, opp))
            oppname = m[i].name;
    kind = in->koth ? PM_KOTH : in->quick ? PM_QUICK : !strcmp(in->qm, "party") ? PM_PARTY : PM_LOBBY;
    prof_rec_match(kind, r ? r->mode : 0, oppname, (int)(myside ? c2 : c1), (int)(myside ? c1 : c2), res[0]);

    if (!in->koth)
        return;
    snprintf(PortKothMyCall, sizeof PortKothMyCall, "%s", gn);
    if (res[0] == 'W') {
        PortKothMyWins++;
        if (++PortKothMyStreak == 1) {
            PortKothMyCrowns++;         /* a challenger who wins takes the crown */
            prof_rec_koth(1, 0, 0);
        }
        if (PortKothMyStreak > PortKothMyBest)
            PortKothMyBest = PortKothMyStreak;
        printf("online: king of the hill: won, streak %d\n", PortKothMyStreak);
    } else {
        if (PortKothMyStreak > 0) {     /* a reign ends */
            prof_rec_koth(0, PortKothMyStreak, 0);
            printf("online: king of the hill: the reign ended at %d\n", PortKothMyStreak);
        }
        PortKothMyStreak = 0;
    }
    PortKothPublish();
}

/* GameCode.c, the fight's HUD: 1 in a hill's fight, with the king's side
 * (-1 no king yet: two challengers), his streak and the two names */
int PortKothHud(int *king_side, int *streak, const char **king, const char **chal)
{
    int myside;

    if (!PortKothHudOn || GameMode != 1)
        return 0;
    myside = rb_local_p1() ? 0 : 1;
    *king_side = PortKothHudMine < 0 ? -1 : PortKothHudMine ? myside : myside ^ 1;
    *streak = PortKothHudStreak;
    *king = PortKothHudKing;
    *chal = PortKothHudChal;
    return 1;
}

/* PortRoomTick, this player called to fight in a hill: who is the king */
static void PortKothCalled(const struct mplobby_member *m, int n, const char *mine, const char *ga,
                           const char *gb)
{
    const struct mplobby_member *pa = PortRoomMember(m, n, ga), *pb = PortRoomMember(m, n, gb);
    const struct mplobby_member *me = PortRoomMember(m, n, mine), *other;
    int sa = 0, sb = 0;

    PortKothHudOn = 1;
    PortKothParse(pa, &sa, NULL, NULL, NULL, NULL);
    PortKothParse(pb, &sb, NULL, NULL, NULL, NULL);
    other = me == pa ? pb : pa;
    PortKothHudMine = -1;
    PortKothHudStreak = 0;
    PortKothHudKing[0] = PortKothHudChal[0] = 0;
    if (sa > 0 || sb > 0) {
        const struct mplobby_member *k = sa >= sb ? pa : pb, *c = k == pa ? pb : pa;
        PortKothHudMine = k == me;
        PortKothHudStreak = sa >= sb ? sa : sb;
        snprintf(PortKothHudKing, sizeof PortKothHudKing, "%s", k ? OnName(k->name) : "?");
        snprintf(PortKothHudChal, sizeof PortKothHudChal, "%s", c ? OnName(c->name) : "?");
    } else
        snprintf(PortKothHudChal, sizeof PortKothHudChal, "%s", other ? OnName(other->name) : "?");
    PortKothBanner = 240;               /* NEW CHALLENGER, four seconds of the fight */
}

/* every frame in a lobby: the hill's respect votes and the window to rate */
static void PortKothTick(void)
{
    const struct mplobby_info *in = mplobby_info();
    const struct profile *me = prof_get();
    struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
    int n, i, k, over;
    char gn[24], ga[40], gb[40];
    const char *mine = NULL;

    if (mplobby_state() != MPLOBBY_IN || !in || !in->koth)
        return;
    n = mplobby_members(m, MPLOBBY_MAX_MEMBERS);
    for (i = 0; me && i < n; i++)
        if (!strcmp(m[i].code, me->id))
            mine = m[i].who;
    {
        /* the message on the banner, the numbers once (a game that came in) */
        static int primed;
        if (!primed) {
            primed = 1;
            PortKothPublish();
        }
        mplobby_set_msg(prof_rec()->msg);
    }
    /* a hill turns by itself: one who comes up to the first two is READY
     * (out of the line, with OUT, to stop) */
    {
        static int was_up;
        lq_line l;
        int up = mine && lq_decode(mplobby_line(), &l) && lq_find(&l, mine) >= 0 && lq_find(&l, mine) < 2;
        if (up && !was_up && !PortLobbyReady && !isMPConnected()) {
            PortLobbyReady = 1;
            mplobby_set_ready(1);
        }
        was_up = up;
    }
    /* respect given to the call this player fought in */
    if (PortKothMyCall[0])
        for (i = 0; i < n; i++) {
            char key[72];
            int pts = 0;
            const char *c = strchr(m[i].rv, ':');
            if (!c || strncmp(m[i].rv, PortKothMyCall, (size_t)(c - m[i].rv))
                || strlen(PortKothMyCall) != (size_t)(c - m[i].rv))
                continue;
            pts = atoi(c + 1);
            if (pts < 1 || pts > 5)
                continue;
            snprintf(key, sizeof key, "%s|%s", m[i].who, m[i].rv);
            for (k = 0; k < MPLOBBY_MAX_MEMBERS * 2 && strcmp(PortKothCounted[k], key); k++)
                ;
            if (k < MPLOBBY_MAX_MEMBERS * 2)
                continue;               /* counted */
            memmove(PortKothCounted[1], PortKothCounted[0], sizeof PortKothCounted[0] * (MPLOBBY_MAX_MEMBERS * 2 - 1));
            snprintf(PortKothCounted[0], sizeof PortKothCounted[0], "%s", key);
            PortKothMyRespect += pts;
            prof_rec_koth(0, 0, pts);
            PortKothPublish();
            printf("online: king of the hill: %d respect from %s\n", pts, m[i].name);
        }
    /* a fight this player watched (not in it) has ended: RESPECT, 1 to 5 */
    if (mine && mplobby_go_parts(in->go, gn, sizeof gn, ga, sizeof ga, gb, sizeof gb)
        && strcmp(mine, ga) && strcmp(mine, gb) && strcmp(gn, PortKothRated) && strcmp(gn, PortKothRateCall)) {
        const struct mplobby_member *pa = PortRoomMember(m, n, ga);
        if (pa && PortRoomRes(pa, gn, &over)) {
            snprintf(PortKothRateCall, sizeof PortKothRateCall, "%s", gn);
            PortKothRateUntil = PortOnlineT + 15.0f;
            if (PortRoomWin == 0)
                PortRoomWin = 4;
        }
    }
    if (PortRoomWin == 4 && PortOnlineT > PortKothRateUntil) {
        PortRoomWin = 0;
        snprintf(PortKothRated, sizeof PortKothRated, "%s", PortKothRateCall);
    }
    (void)over;
}

static void PortKothRate(int pts)
{
    char rv[64];

    snprintf(rv, sizeof rv, "%s:%d", PortKothRateCall, pts);
    mplobby_set_rv(rv);
    snprintf(PortKothRated, sizeof PortKothRated, "%s", PortKothRateCall);
    PortRoomWin = 0;
    printf("online: king of the hill: rated call %s with %d\n", PortKothRateCall, pts);
}

/* the room's page waits while QUICK MATCH is still looking (alone in its
 * lobby) */
static int PortQuickBusy(void)
{
    return PortQuick != QM_IDLE;
}

/* Every frame of the ONLINE screen, whatever the section: the lobby's rules
 * as the online block, its end told, this player's banner kept. */
static void PortLobbyTick(void)
{
    int st = mplobby_state();

    if (!PortLobbyDraftSet) {
        rules_default(&PortLobbyDraft);
        PortLobbyDraftSet = 1;
    }
    {
        /* an invite new: the notice, whatever the section (LOBBIES lists it) */
        struct mplobby_invite iv[8];
        int i, k = mplobby_invites(iv, 8);
        for (i = 0; i < k; i++)
            if (!iv[i].seen) {
                char line[96];
                snprintf(line, sizeof line, PortFrTx("%s TE INVITA A SU SALA", "%s INVITES YOU TO A LOBBY"),
                         OnName(iv[i].from));
                PortLobbySay(line);
            }
    }
    {
        /* a Discord join (runtime/presence_game.c): into its lobby, as the
         * list's JOIN does, once EOS is up and this game in no lobby */
        extern int presence_take_lobby(char *id, int n);
        char id[128];
        if (st == MPLOBBY_NONE && mpeos_state() == MPEOS_READY && !isMPConnected()
            && presence_take_lobby(id, sizeof id)) {
            PortOnlineSection = OS_LOBBIES;
            PortLobbyMe();
            if (mplobby_join(id))
                PortLobbySay(PortFrTx("ENTRANDO A LA SALA DESDE DISCORD...", "JOINING THE LOBBY FROM DISCORD..."));
        }
    }
    {
        /* a test aid: UMK3_QUICK_TEST=1 presses FIND OPPONENT once (two
         * games on one PC, as UMK3_LOBBY_TEST's) */
        static int pressed;
        if (!pressed && getenv("UMK3_QUICK_TEST") && mpeos_state() == MPEOS_READY
            && st == MPLOBBY_NONE && !isMPConnected()) {
            pressed = 1;
            PortOnlineSection = OS_QUICK;
            PortQuickStart();
        }
    }
    PortQuickTick();                    /* QUICK MATCH, looking or waiting */
    {
        /* a test aid: UMK3_PARTY_TEST=<player code> makes a party and
         * invites that player; UMK3_PARTY_TEST=accept joins the first
         * invite received (two games on one PC, as UMK3_LOBBY_TEST's) */
        static int done;
        const char *e = getenv("UMK3_PARTY_TEST");
        if (!done && e && mpeos_state() == MPEOS_READY && st == MPLOBBY_NONE && !isMPConnected()) {
            PortOnlineSection = OS_PARTY;
            if (strcmp(e, "accept") == 0) {
                struct mplobby_invite iv[2];
                if (mplobby_invites(iv, 2) > 0) {
                    done = 1;
                    PortLobbyMe();
                    printf("party test: accepting %s's invite (%d)\n", iv[0].from, mplobby_accept_invite(0));
                }
            } else {
                done = 1;
                PortPartyInvite(e);
            }
        }
        /* in the party: READY, and the leader calls the next fight 10 s
         * after the line's first two are ready (a party's room calls by
         * hand) -- so a test plays fights in a party */
        if (e && st == MPLOBBY_IN && !isMPConnected()) {
            static float next_call;
            struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
            lq_line l;
            int n = mplobby_members(m, MPLOBBY_MAX_MEMBERS);
            const struct mplobby_member *p0, *p1;
            if (!PortLobbyReady) {      /* (the room clears it while one waits) */
                static int said;
                PortLobbyReady = 1;
                mplobby_set_ready(1);
                if (!said++)
                    printf("party test: ready\n");
            }
            if (strcmp(e, "accept") && !mplobby_info()->go[0] && lq_decode(mplobby_line(), &l) && l.n >= 2
                && (p0 = PortRoomMember(m, n, l.id[0])) && (p1 = PortRoomMember(m, n, l.id[1]))
                && p0->ready && p1->ready) {
                if (next_call == 0.0f)
                    next_call = PortOnlineT + 10.0f;
                else if (PortOnlineT >= next_call) {
                    lq_opts lo;
                    printf("party test: the leader calls %s vs %s\n", p0->name, p1->name);
                    PortRoomOpts(&lo);
                    PortRoomCallNext(m, n, &l, &lo);
                    next_call = 0.0f;
                }
            }
        }
    }
    PortPartyTick();                    /* PARTY: the friends' invites, one by one */
    {
        /* a test aid: UMK3_KOTH_TEST=host makes a hill, =join enters the
         * first one found; UMK3_KOTH_RATE=<1..5> answers RESPECT by itself */
        static int done;
        static float again;
        const char *e = getenv("UMK3_KOTH_TEST");
        if (e && !done && mpeos_state() == MPEOS_READY && st == MPLOBBY_NONE && !isMPConnected()) {
            PortOnlineSection = OS_KOTH;
            if (!strcmp(e, "host")) {
                online_rules kr;        /* UMK3_KOTH_RULES=<rules text>: the hill's */
                done = 1;
                if (getenv("UMK3_KOTH_RULES") && rules_decode(getenv("UMK3_KOTH_RULES"), &kr))
                    PortKothDraftDone(&kr);
                PortKothCreate();
            } else if (PortKothResN > 0) {
                done = 1;
                PortKothJoin(0);
            } else if (!PortKothSearching && PortOnlineT > again) {
                again = PortOnlineT + 4.0f;
                PortKothSearch();
            } else if (PortKothSearching) {
                int r = mplobby_results(PortKothRes, 6);
                if (r >= 0) {
                    PortKothResN = r;
                    PortKothSearching = 0;
                }
            }
        }
        if (getenv("UMK3_KOTH_RATE") && PortRoomWin == 4 && PortOnlineT > PortKothRateUntil - 12.0f)
            PortKothRate(atoi(getenv("UMK3_KOTH_RATE")));
    }
    PortKothTick();                     /* KING OF THE HILL: respect, the window to rate */
    if (st == MPLOBBY_IN)
        PortRoomTick();                 /* the line, the fights' ends */
    else if (PortLobbyWasState == MPLOBBY_IN)
        PortRoomReset();
    if (PortRoomSure > 0.0f)
        PortRoomSure -= 1.0f / 60.0f / limeFPSScaleFactor;
    if (st == MPLOBBY_IN) {
        const struct mplobby_info *in = mplobby_info();
        static char had[ONLINE_RULES_TEXT + 16];
        online_rules r;
        /* set when they change, not every frame (it logs them) */
        if (in && (!PortLobbyRulesOn || strcmp(had, in->rules)) && rules_decode(in->rules, &r)) {
            rules_set_active(&r);
            snprintf(had, sizeof had, "%s", in->rules);
            PortLobbyRulesOn = 1;
        }
        PortLobbyMe();
    } else if (PortLobbyRulesOn) {
        rules_clear_active();
        PortLobbyRulesOn = 0;
    }
    if (st == MPLOBBY_NONE && PortLobbyWasState != MPLOBBY_NONE) {
        PortLobbyReady = 0;
        PortLobbySel[0] = 0;
        PortLobbyNext = 0.0f;           /* the list again at once */
        switch (mplobby_event()) {
        case MPLOBBY_EV_KICKED:    PortLobbySay(PortFrTx("TE SACARON DE LA SALA", "YOU WERE KICKED FROM THE LOBBY")); break;
        case MPLOBBY_EV_CLOSED:    PortLobbySay(PortFrTx("LA SALA SE CERR\xc3\x93", "THE LOBBY WAS CLOSED")); break;
        case MPLOBBY_EV_FULL:      PortLobbySay(PortFrTx("LA SALA EST\xc3\x81 LLENA", "THE LOBBY IS FULL")); break;
        case MPLOBBY_EV_NOT_FOUND: PortLobbySay(PortFrTx("ESA SALA YA NO EXISTE", "THAT LOBBY IS GONE")); break;
        case MPLOBBY_EV_FAILED:    PortLobbySay(PortFrTx("NO SE PUDO, PRUEBA OTRA VEZ", "IT FAILED, TRY AGAIN")); break;
        case MPLOBBY_EV_OFFLINE:   PortLobbySay(PortFrTx("SIN CONEXI\xc3\x93N A INTERNET", "NOT CONNECTED TO THE INTERNET")); break;
        }
    }
    {
        /* a test aid, as UMK3_ONLINE_FIND: UMK3_LOBBY_TEST=host makes
         * "LOBBY TEST" and calls the first member who is ready;
         * UMK3_LOBBY_TEST=join enters it from the list and is ready (two
         * games on one PC: the second with UMK3_EOS_NEW_DEVICE=1, its own
         * UMK3_SAVE_DIR and UMK3_PROFILES) */
        static int made, called, joined;
        const char *e = getenv("UMK3_LOBBY_TEST");
        if (e && mpeos_state() == MPEOS_READY && !isMPConnected()) {
            PortOnlineSection = OS_LOBBIES;
            /* UMK3_LOBBY_VOTE=<0..13>: this player's stage vote */
            if (st == MPLOBBY_IN && getenv("UMK3_LOBBY_VOTE"))
                mplobby_vote(atoi(getenv("UMK3_LOBBY_VOTE")));
            /* invite:<code> hosts as host does and invites that player;
             * accept takes the first invite and is ready */
            {
                static float again;     /* not found yet (its game not up): again */
                int is = mplobby_invite_status();
                if (!strncmp(e, "invite:", 7) && st == MPLOBBY_IN && !called
                    && (is == 0 || (is == -1 && PortOnlineT >= again))) {
                    printf("lobby test: inviting %s\n", e + 7);
                    mplobby_invite(e + 7);
                    again = PortOnlineT + 4.0f;
                }
            }
            if (!strncmp(e, "key:", 4)) {   /* key:<KEY> joins by that key, then is ready */
                if (st == MPLOBBY_NONE && !joined && !PortLobbyKeyWait) {
                    joined = 1;
                    snprintf(PortLobbyKey, sizeof PortLobbyKey, "%s", e + 4);
                    mplobby_search(NULL, PortLobbyKey);
                    PortLobbyKeyWait = 1;
                    PortLobbyNext = PortOnlineT + 5.0f;
                    printf("lobby test: searching key %s\n", e + 4);
                }
                if (st == MPLOBBY_NONE && joined && !PortLobbyKeyWait && PortOnlineT > PortLobbyNext)
                    joined = 0;                 /* not there yet: again */
                if (st == MPLOBBY_IN && !PortLobbyReady) {
                    PortLobbyReady = 1;
                    mplobby_set_ready(1);
                    printf("lobby test: in by key, ready\n");
                }
            }
            if (!strcmp(e, "accept")) {
                struct mplobby_invite iv[1];
                if (st == MPLOBBY_NONE && !joined && mplobby_invites(iv, 1) > 0) {
                    joined = 1;
                    PortLobbyMe();
                    printf("lobby test: accept %d (%s from %s)\n", mplobby_accept_invite(0), iv[0].name,
                           iv[0].from);
                }
                if (st == MPLOBBY_IN && !PortLobbyReady) {
                    PortLobbyReady = 1;
                    mplobby_set_ready(1);
                    printf("lobby test: ready\n");
                }
            }
            if (!strcmp(e, "host") || !strncmp(e, "invite:", 7)) {
                if (st == MPLOBBY_NONE && !made) {
                    char t[ONLINE_RULES_TEXT];
                    online_rules lr;
                    const char *lt = getenv("UMK3_LOBBY_RULES");   /* the lobby's rules, as text */
                    made = 1;
                    rules_encode(lt && rules_decode(lt, &lr) ? &lr : &PortLobbyDraft, t, sizeof t);
                    PortLobbyMe();
                    mplobby_set_key(getenv("UMK3_LOBBY_KEY"));   /* the host's own key */
                    /* UMK3_LOBBY_ROOM=<lobby_queue.h text>, UMK3_LOBBY_MAX=<players> */
                    if (getenv("UMK3_LOBBY_ROOM"))
                        mplobby_set_room(getenv("UMK3_LOBBY_ROOM"));
                    printf("lobby test: create %d\n", mplobby_create("LOBBY TEST", t, getenv("UMK3_LOBBY_PRIV") != NULL,
                           getenv("UMK3_LOBBY_MAX") ? atoi(getenv("UMK3_LOBBY_MAX")) : 2));
                }
                if (st == MPLOBBY_IN && !PortLobbyReady) {
                    PortLobbyReady = 1;
                    mplobby_set_ready(1);
                }
                if (st == MPLOBBY_IN && !called) {
                    /* the first two in the line, once both are ready (and
                     * UMK3_LOBBY_MAX players are in) */
                    struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
                    lq_line l;
                    int n = mplobby_members(m, MPLOBBY_MAX_MEMBERS);
                    int want = getenv("UMK3_LOBBY_MAX") ? atoi(getenv("UMK3_LOBBY_MAX")) : 2;
                    const struct mplobby_member *p0, *p1;
                    if (!mplobby_info()->go[0] && lq_decode(mplobby_line(), &l) && l.n >= 2 && n >= want
                        && (p0 = PortRoomMember(m, n, l.id[0])) && (p1 = PortRoomMember(m, n, l.id[1]))
                        && p0->ready && p1->ready) {
                        printf("lobby test: calling %s vs %s\n", p0->name, p1->name);
                        {
                            lq_opts lo;
                            PortRoomOpts(&lo);
                            PortRoomCallNext(m, n, &l, &lo);
                        }
                        called = 1;
                    }
                }
            } else if (!strcmp(e, "join")) {
                int i;
                for (i = 0; st == MPLOBBY_NONE && !joined && i < PortLobbyResN; i++)
                    if (!strcmp(PortLobbyRes[i].name, "LOBBY TEST")) {
                        joined = 1;
                        PortLobbyMe();
                        printf("lobby test: join %d\n", mplobby_join(PortLobbyRes[i].id));
                    }
                if (st == MPLOBBY_IN && !PortLobbyReady) {
                    PortLobbyReady = 1;
                    mplobby_set_ready(1);
                    printf("lobby test: ready\n");
                }
            }
        }
    }
    PortLobbyWasState = st;
}

/* `name` has `part` in it, ignoring case */
static int PortLobbyHas(const char *name, const char *part)
{
    size_t n = strlen(part), i, k;

    if (!n)
        return 1;
    for (i = 0; name[i]; i++) {
        for (k = 0; k < n && name[i + k]; k++) {
            char a = name[i + k], b = part[k];
            if (a >= 'a' && a <= 'z') a -= 32;
            if (b >= 'a' && b <= 'z') b -= 32;
            if (a != b)
                break;
        }
        if (k == n)
            return 1;
    }
    return 0;
}

/* the text can be a key: letters and digits, MPLOBBY_KEY_MIN..MAX (the
 * host may choose it, Mary) */
static int PortLobbyIsKey(const char *s)
{
    int i;

    for (i = 0; s[i]; i++)
        if (!((s[i] >= 'A' && s[i] <= 'Z') || (s[i] >= '0' && s[i] <= '9')))
            return 0;
    return i >= MPLOBBY_KEY_MIN && i <= MPLOBBY_KEY_MAX;
}

static char PortLobbyMyKey[MPLOBBY_KEY_MAX + 4];     /* CREATE LOBBY's key, empty: made up */
static char PortLobbyKeyEdit[MPLOBBY_KEY_MAX + 4];   /* the room's key, as the host types it */

/* a key box's text kept to what a key takes */
static void PortLobbyKeyText(char *s, int n)
{
    char k[MPLOBBY_KEY_MAX + 4];
    mplobby_key_clean(s, k, sizeof k);
    snprintf(s, (size_t)n, "%s", k);
}

/* the list and CREATE LOBBY */
static void PortLobbyBrowser(float cx, float cw, float a)
{
    float lw = cw * 0.60f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f, y;
    int i, n, pages, busy = mplobby_state() != MPLOBBY_NONE, st, rows, ninv, view[MPLOBBY_MAX_RESULTS], nv = 0;
    struct mplobby_invite inv[8];
    char l1[64], l2[64], line[96];

    /* the search: every 5 seconds, the last answer kept while asking */
    if (!busy && PortOnlineT >= PortLobbyNext)
        PortLobbySearch();
    n = mplobby_results(PortLobbyRes, MPLOBBY_MAX_RESULTS);
    if (n >= 0) {
        if (PortLobbyKeyWait) {         /* a key searched: its lobby */
            PortLobbyKeyWait = 0;
            if (n > 0 && !busy) {
                PortLobbyMe();
                mplobby_join(PortLobbyRes[0].id);
                PortLobbySay(PortFrTx("ENTRANDO A LA SALA...", "JOINING THE LOBBY..."));
            } else
                PortLobbySay(PortFrTx("NINGUNA SALA TIENE ESA CLAVE", "NO LOBBY HAS THAT KEY"));
            PortLobbyNext = PortOnlineT + 1.0f;
            n = -1;
        } else
            PortLobbyResN = n;
    }
    for (i = 0; PortLobbyKey[i]; i++)   /* upper case, as the keys are made */
        if (PortLobbyKey[i] >= 'a' && PortLobbyKey[i] <= 'z')
            PortLobbyKey[i] -= 32;
    /* the box filters the list by the lobbies' names as it is typed */
    for (i = 0; i < PortLobbyResN; i++)
        if (PortLobbyHas(PortLobbyRes[i].name, PortLobbyKey))
            view[nv++] = i;
    ninv = mplobby_invites(inv, 2);

    /* ---- left: the lobbies ---- */
    OnPanel(cx, 64.0f, lw, 212.0f, a, 1);
    OnHeading(PortFrTx("SALAS ABIERTAS", "OPEN LOBBIES"), PortLobbyResN >= 0 ? nv : -1,
              cx + 10.0f, 69.0f, lw - 20.0f, a);
    if (OnButton(OB_LALL, PortFrTx("TODAS", "ALL"), cx + 10.0f, 88.0f, 56.0f, 15.0f,
                 PortLobbyMine ? BT_NORMAL : BT_MAIN, a) && PortLobbyMine) {
        PortLobbyMine = 0;
        PortLobbyNext = 0.0f;
        PortOnlinePage = 0;
    }
    if (OnButton(OB_LMINE, PortFrTx("MIS REGLAS", "MY RULES"), cx + 70.0f, 88.0f, 72.0f, 15.0f,
                 PortLobbyMine ? BT_MAIN : BT_NORMAL, a) && !PortLobbyMine) {
        PortLobbyMine = 1;
        PortLobbyNext = 0.0f;
        PortOnlinePage = 0;
    }
    if (OnButton(OB_LREF, PortFrTx("ACTUALIZAR", "REFRESH"), cx + 146.0f, 88.0f, 70.0f, 15.0f,
                 busy ? BT_OFF : BT_NORMAL, a))
        PortLobbyNext = 0.0f;
    rows = LB_ROWS - ninv;              /* the invites first, in the list's place */
    pages = (nv + rows - 1) / rows;
    if (PortOnlinePage >= pages)
        PortOnlinePage = pages ? pages - 1 : 0;
    if (pages > 1) {
        snprintf(line, sizeof line, "%d/%d", PortOnlinePage + 1, pages);
        if (OnButton(OB_UP, "<", cx + lw - 74.0f, 88.0f, 18.0f, 15.0f,
                     PortOnlinePage > 0 ? BT_NORMAL : BT_OFF, a))
            PortOnlinePage--;
        OnText(line, cx + lw - 42.0f, 89.0f, 1, 0.38f, 28.0f, OnDim, a);
        if (OnButton(OB_DOWN, ">", cx + lw - 28.0f, 88.0f, 18.0f, 15.0f,
                     PortOnlinePage < pages - 1 ? BT_NORMAL : BT_OFF, a))
            PortOnlinePage++;
    }
    y = 108.0f;
    for (i = 0; i < ninv; i++, y += 25.0f) {    /* an invite: gold, ENTER and X */
        static const float g0[4] = { 0.55f, 0.40f, 0.10f, 0.45f }, g1[4] = { 0.20f, 0.12f, 0.03f, 0.25f };
        OnVGrad(cx + 8.0f, y, lw - 16.0f, 23.0f, g0, g1, a);
        OnFrame(cx + 8.0f, y, lw - 16.0f, 23.0f, 0.8f, 1.0f, 0.70f, 0.25f, a);
        snprintf(line, sizeof line, PortFrTx("%s TE INVITA", "%s INVITES YOU"), OnName(inv[i].from));
        OnText(line, cx + 13.0f, y + 2.0f, 0, 0.46f, lw - 120.0f, OnWhite, a);
        OnText(OnName(inv[i].name), cx + 13.0f, y + 13.0f, 0, 0.32f, lw - 120.0f, OnAmber, a);
        if (OnButton(OB_LINVOK0 + i, PortFrTx("ENTRAR", "JOIN"), cx + lw - 100.0f, y + 3.0f, 60.0f, 17.0f,
                     busy ? BT_OFF : BT_MAIN, a)) {
            PortLobbyMe();
            if (mplobby_accept_invite(i))
                PortLobbySay(PortFrTx("ENTRANDO A LA SALA...", "JOINING THE LOBBY..."));
        }
        if (OnButton(OB_LINVNO0 + i, "X", cx + lw - 36.0f, y + 3.0f, 22.0f, 17.0f, BT_NORMAL, a))
            mplobby_drop_invite(i);
    }
    if (mpeos_state() != MPEOS_READY)
        PortOnlineEmpty(PortFrTx("INTERNET NO DISPONIBLE", "INTERNET NOT READY"),
                        PortFrTx("LAS SALAS USAN EPIC ONLINE SERVICES", "LOBBIES USE EPIC ONLINE SERVICES"),
                        cx, 150.0f + 12.0f * (float)ninv, lw, a);
    else if (PortLobbyResN < 0)
        PortOnlineEmpty(PortFrTx("BUSCANDO SALAS...", "LOOKING FOR LOBBIES..."), "", cx,
                        150.0f + 12.0f * (float)ninv, lw, a);
    else if (nv == 0)
        PortOnlineEmpty(PortLobbyKey[0] ? PortFrTx("NINGUNA SALA CON ESE NOMBRE", "NO LOBBY BY THAT NAME")
                                        : PortFrTx("NO HAY SALAS ABIERTAS", "NO OPEN LOBBIES"),
                        PortLobbyIsKey(PortLobbyKey) ? PortFrTx("SI ES UNA CLAVE, PULSA ENTRAR", "IF IT IS A KEY, PRESS JOIN")
                                                     : PortFrTx("CREA UNA A LA DERECHA", "CREATE ONE ON THE RIGHT"),
                        cx, 150.0f + 12.0f * (float)ninv, lw, a);
    for (i = 0; i < rows; i++, y += 25.0f) {
        static const float h0[4] = { 0.80f, 0.60f, 0.30f, 0.0f }, h1[4] = { 0.80f, 0.60f, 0.30f, 0.16f };
        int k = PortOnlinePage * rows + i;
        const struct mplobby_info *r;
        char cnt[16];
        int full;

        if (k >= nv)
            break;
        r = &PortLobbyRes[view[k]];
        full = r->members >= r->max_members;
        if (OnArea(OB_LROW0 + i, cx + 8.0f, y, lw - 16.0f, 23.0f, &st) && !busy && !full) {
            PortLobbyMe();
            if (mplobby_join(r->id))
                PortLobbySay(PortFrTx("ENTRANDO A LA SALA...", "JOINING THE LOBBY..."));
        }
        OnFill(cx + 8.0f, y, lw - 16.0f, 23.0f, 0.0f, 0.0f, 0.0f, 0.35f * a);
        if (st)
            OnVGrad(cx + 8.0f, y, lw - 16.0f, 23.0f, h0, h1, a);
        if (st == 2)
            OnFrame(cx + 8.0f, y, lw - 16.0f, 23.0f, 1.0f, 1.0f, 0.30f, 0.22f, a);
        OnText(OnName(r->name), cx + 13.0f, y + 2.0f, 0, 0.50f, lw - 80.0f, st ? OnWhite : OnPale, a);
        PortLobbyRulesText(r->rules, l1, sizeof l1, l2, sizeof l2);
        snprintf(line, sizeof line, "%s  -  %s", OnName(r->host), l1);
        OnText(line, cx + 13.0f, y + 13.0f, 0, 0.32f, lw - 80.0f, OnDim, a);
        snprintf(cnt, sizeof cnt, "%d/%d", r->members, r->max_members);
        OnText(cnt, cx + lw - 14.0f, y + 5.0f, 2, 0.50f, 40.0f, full ? OnRed : OnGreen, a);
    }
    OnRule(cx + 12.0f, 234.0f, lw - 24.0f, a);
    OnText(PortFrTx("CLAVE O NOMBRE DE LA SALA", "A LOBBY'S KEY OR NAME"), cx + 12.0f, 239.0f, 0, 0.34f,
           lw - 120.0f, OnDim, a);
    if ((OnTextBox(OB_LKEY, PortLobbyKey, 24, TB_NAME, cx + 12.0f, 250.0f, lw - 120.0f, 20.0f,
                   PortFrTx("ESCRIBE PARA BUSCAR", "TYPE TO SEARCH"), a) == 2
         && PortLobbyIsKey(PortLobbyKey) && nv == 0)
        || OnButton(OB_LKJOIN, PortFrTx("ENTRAR CON CLAVE", "JOIN BY KEY"), cx + lw - 100.0f, 248.0f, 88.0f, 22.0f,
                    busy || !PortLobbyIsKey(PortLobbyKey) ? BT_OFF : BT_NORMAL, a)) {
        if (!busy && PortLobbyIsKey(PortLobbyKey)) {
            mplobby_search(NULL, PortLobbyKey);
            PortLobbyKeyWait = 1;
            PortLobbyNext = PortOnlineT + 5.0f;
        }
    }

    /* ---- right: CREATE LOBBY ---- */
    OnPanel(rx, 64.0f, rw, 212.0f, a, 0);
    OnHeading(PortFrTx("CREAR SALA", "CREATE LOBBY"), -1, rx + 10.0f, 69.0f, rw - 20.0f, a);
    if (!PortLobbyNameMine && PortOnlineEdit != OB_LNAME) {
        const struct profile *me = prof_get();
        snprintf(PortLobbyName, sizeof PortLobbyName, PortFrTx("SALA DE %s", "%s'S LOBBY"),
                 OnName(me ? me->name : "PLAYER"));
    }
    if (PortOnlineEdit == OB_LNAME)
        PortLobbyNameMine = 1;
    OnTextBox(OB_LNAME, PortLobbyName, 24, TB_NAME, rx + 10.0f, 88.0f, rw - 20.0f, 19.0f,
              PortFrTx("NOMBRE DE LA SALA", "LOBBY NAME"), a);
    if (!PortLobbyName[0] && PortOnlineEdit != OB_LNAME)
        PortLobbyNameMine = 0;
    OnText(PortFrTx("VISIBLE", "VISIBILITY"), rx + 12.0f, 113.0f, 0, 0.40f, rw * 0.45f, OnPale, a);
    if (OnButton(OB_LVIS, PortLobbyPriv ? PortFrTx("PRIVADA", "PRIVATE") : PortFrTx("P\xc3\x9a" "BLICA", "PUBLIC"),
                 rx + rw - 92.0f, 111.0f, 82.0f, 16.0f, BT_NORMAL, a))
        PortLobbyPriv = !PortLobbyPriv;
    OnText(PortFrTx("JUGADORES", "PLAYERS"), rx + 12.0f, 133.0f, 0, 0.40f, rw * 0.45f, OnPale, a);
    if (OnButton(OB_LPL, "<", rx + rw - 92.0f, 131.0f, 18.0f, 16.0f,
                 PortLobbyMax > 2 ? BT_NORMAL : BT_OFF, a))
        PortLobbyMax--;
    snprintf(line, sizeof line, "%d", PortLobbyMax);
    OnText(line, rx + rw - 51.0f, 132.0f, 1, 0.50f, 30.0f, OnWhite, a);
    if (OnButton(OB_LPR, ">", rx + rw - 28.0f, 131.0f, 18.0f, 16.0f,
                 PortLobbyMax < MPLOBBY_MAX_MEMBERS ? BT_NORMAL : BT_OFF, a))
        PortLobbyMax++;
    /* the key: the host's own (Mary), or one made up when left empty */
    OnText(PortFrTx("CLAVE", "KEY"), rx + 12.0f, 153.0f, 0, 0.40f, rw * 0.30f, OnPale, a);
    OnTextBox(OB_LMYKEY, PortLobbyMyKey, MPLOBBY_KEY_MAX, TB_NAME, rx + rw * 0.36f, 151.0f,
              rw * 0.64f - 10.0f, 16.0f, PortFrTx("AL AZAR", "MADE UP"), a);
    PortLobbyKeyText(PortLobbyMyKey, sizeof PortLobbyMyKey);
    OnText(PortFrTx("REGLAS", "RULES"), rx + 12.0f, 172.0f, 0, 0.40f, rw - 24.0f, OnPale, a);
    {
        char t[ONLINE_RULES_TEXT];
        rules_encode(&PortLobbyDraft, t, sizeof t);
        PortLobbyRulesText(t, l1, sizeof l1, l2, sizeof l2);
    }
    OnText(l1, rx + 12.0f, 185.0f, 0, 0.34f, rw - 24.0f, OnDim, a);
    OnText(l2, rx + 12.0f, 195.0f, 0, 0.34f, rw - 24.0f, OnDim, a);
    if (OnButton(OB_LRULES, PortFrTx("EDITAR REGLAS", "EDIT RULES"), rx + 10.0f, 210.0f, rw - 20.0f, 17.0f,
                 BT_NORMAL, a))
        lobby_rules_open(&PortLobbyDraft, PortLobbyDraftDone);
    if (OnButton(OB_LCREATE, mplobby_state() == MPLOBBY_CREATING ? PortFrTx("CREANDO...", "CREATING...")
                                                                 : PortFrTx("CREAR SALA", "CREATE LOBBY"),
                 rx + 10.0f, 240.0f, rw - 20.0f, 26.0f,
                 busy || mpeos_state() != MPEOS_READY ? BT_OFF : BT_MAIN, a)) {
        char t[ONLINE_RULES_TEXT];
        rules_encode(&PortLobbyDraft, t, sizeof t);
        PortLobbyReady = 0;
        PortLobbyMe();
        if (PortLobbyMyKey[0] && !PortLobbyIsKey(PortLobbyMyKey))
            PortLobbySay(PortFrTx("CLAVE CORTA: SE USA UNA AL AZAR", "KEY TOO SHORT: ONE IS MADE UP"));
        mplobby_set_key(PortLobbyMyKey);
        mplobby_set_room("");           /* the default room, not QUICK MATCH's */
        if (!mplobby_create(PortLobbyName[0] ? PortLobbyName : "LOBBY", t, PortLobbyPriv, PortLobbyMax))
            PortLobbySay(PortFrTx("NO SE PUDO CREAR LA SALA", "THE LOBBY COULD NOT BE MADE"));
    }
}

/* the lobby this game is in */
static char PortLobbyInvite[16];        /* the code to invite */
static int  PortLobbyFriend = -1;       /* the friend the > button put there */

/* the leader moves the line at once (a player asks: mplobby_want) */
static void PortRoomSetLine(const lq_line *l)
{
    char t[LQ_TEXT];
    lq_encode(l, t, sizeof t);
    mplobby_set_line(t);
}

static void PortRoomLine(lq_line *l, const char *who, const char *act)
{
    if (!strcmp(act, "in") || !strcmp(act, "out"))
        lq_set_in(l, who, act[0] == 'i');
    else
        lq_move(l, who, act[0] == 'u' ? -1 : 1);
    PortRoomSetLine(l);
}

/* ---- the room's own page (Mary, 2026-11-12) ----
 *
 * Once in a lobby the ONLINE screen gives way to the room, a page of its
 * own over the whole screen: the lobby's name, key and players across the
 * top; three columns -- the two who fight next (their fighters, their
 * wins), the stage (its picture, arrows to its sides and CHOOSE for all of
 * them; who picks it is the room's option) with the rules, and the line
 * of those waiting. OPTIONS opens the room's settings in a window. BACK
 * leaves the lobby, back to LOBBIES. */
void stage_room_thumb(int place, float vw, float x, float y, float w, float h);   /* debug_menu.c */
const char *stage_room_name(int place);
int  stage_room_level(int place);

/* the stage options' names */
static const char *PortRoomStageWho(int s)
{
    switch (s) {
    case LQ_STAGE_LEADER:   return PortFrTx("EL L\xc3\x8d" "DER", "THE LEADER");
    case LQ_STAGE_VOTE:     return PortFrTx("VOTACI\xc3\x93N", "A VOTE");
    case LQ_STAGE_FIGHTERS: return PortFrTx("LOS QUE PELEAN", "THE FIGHTERS");
    case LQ_STAGE_LOSER:    return PortFrTx("EL PERDEDOR", "THE LOSER");
    case LQ_STAGE_RANDOM:   return PortFrTx("AL AZAR", "AT RANDOM");
    default:                return PortFrTx("EN LA PELEA", "IN THE FIGHT");
    }
}

/* May this player choose the stage now (the leader's pick or a vote)? */
static int PortRoomCanPick(const lq_opts *o, const lq_line *l, const char *mine, int owner)
{
    switch (o->stage) {
    case LQ_STAGE_LEADER:   return owner;
    case LQ_STAGE_VOTE:     return mine != NULL;
    case LQ_STAGE_FIGHTERS: return mine && lq_find(l, mine) >= 0 && lq_find(l, mine) < 2;
    case LQ_STAGE_LOSER:    return mine && (l->loser[0] ? !strcmp(l->loser, mine) : owner);
    default:                return 0;
    }
}

/* the stage shown: the leader's pick goes into the room at once; in a vote
 * it is only shown, VOTE casts it (Mary: a button that says so) */
static void PortRoomPick(lq_opts *o, int owner, int place)
{
    char t[LQ_OPTS_TEXT];

    PortRoomShowSt = place;
    if (o->stage == LQ_STAGE_LEADER && owner) {
        o->pick = place;
        lq_opts_encode(o, t, sizeof t);
        mplobby_set_room(t);
    }
}

/* The leader calls the first two, with the stage the room chose. */
static void PortRoomCallNext(const struct mplobby_member *m, int n, const lq_line *l, const lq_opts *o)
{
    char who[MPLOBBY_MAX_MEMBERS][LQ_ID];
    int votes[MPLOBBY_MAX_MEMBERS], i, st;

    if (l->n < 2)
        return;
    for (i = 0; i < n; i++) {
        snprintf(who[i], LQ_ID, "%s", m[i].who);
        votes[i] = m[i].vote;
    }
    st = lq_stage(o, l, (const char (*)[LQ_ID])who, votes, n, l->id[0], l->id[1],
                  (unsigned)rand() ^ ((unsigned)PortTick * 2654435761u));
    if (st < 0) {
        /* the fight's own way was the host's STAGE SELECT after the VS
         * screen; a room's stage is chosen in the room (Mary): drawn now */
        lq_opts r = *o;
        r.stage = LQ_STAGE_RANDOM;
        st = lq_stage(&r, l, (const char (*)[LQ_ID])who, votes, n, l->id[0], l->id[1],
                      (unsigned)rand() ^ ((unsigned)PortTick * 2246822519u));
    }
    if (st >= 0)
        printf("online: room: the stage %s (%s)\n", stage_room_name(st), PortRoomStageWho(o->stage));
    mplobby_call(l->id[0], l->id[1], st);
}

/* one player's banner in a column: their fighter, name, state; the leader
 * chooses them with it */
static void PortRoomCard(int id, const struct mplobby_member *p, const lq_line *l, const char *ga,
                         const char *gb, int busy, int owner, int mine, int sel,
                         float x, float y, float w, float h, float a)
{
    char state[96];
    const float *rgb;
    int place = lq_find(l, p->who), on = busy && (!strcmp(p->who, ga) || !strcmp(p->who, gb));

    if (on) {
        snprintf(state, sizeof state, "%s", PortFrTx("PELEANDO", "FIGHTING"));
        rgb = OnGold;
    } else {
        snprintf(state, sizeof state, "%s", p->ready ? PortFrTx("LISTO", "READY")
                                                     : PortFrTx("NO LISTO", "NOT READY"));
        rgb = p->ready ? OnGreen : OnDim;
    }
    if (p->owner)
        snprintf(state + strlen(state), sizeof state - strlen(state), ", %s",
                 PortFrTx("L\xc3\x8d" "DER", "LEADER"));
    if (OnCard(id, mine ? "" : p->code, p->name[0] ? p->name : "?", state, rgb, on,
               x, y, w, h, sel ? 1.0f : 0.0f, a) && owner)
        snprintf(PortLobbySel, sizeof PortLobbySel, "%s", p->who);
    {
        /* the wins, and the place in the line, on the banner's right */
        char t[24];
        const struct mplobby_info *inf = mplobby_info();
        int ks = 0;
        if (inf && inf->koth)
            PortKothParse(p, &ks, NULL, NULL, NULL, NULL);
        if (inf && inf->koth && ks > 0) {       /* port: the hill's king, his streak */
            snprintf(t, sizeof t, place == 0 ? PortFrTx("REY  RACHA %d", "KING  STREAK %d")
                                             : PortFrTx("RACHA %d", "STREAK %d"), ks);
            OnText(t, x + w - 6.0f, y + h - 13.0f, 2, 0.34f, 90.0f, OnGold, a);
        } else {
        snprintf(t, sizeof t, PortFrTx("%d GAN.", "%d WON"), p->wins);
        OnText(t, x + w - 6.0f, y + h - 13.0f, 2, 0.34f, 60.0f, p->wins ? OnGold : OnDim, a);
        }
        if (place >= 0) {
            snprintf(t, sizeof t, "%d", place + 1);
            OnText(t, x + w - 8.0f, y + 2.0f, 2, h > 30.0f ? 0.62f : 0.48f, 30.0f,
                   place < 2 ? OnGold : OnPale, a);
        }
    }
}

/* OPTIONS: the room's settings (the leader's; the others see them) and,
 * for everyone, INVITE; the leader also the key, PUBLIC / PRIVATE, the
 * rules and DISSOLVE. */
static void PortRoomOptionsWin(const struct mplobby_info *in, lq_opts *cur, int owner, float vw, float a)
{
    static const int streaks[] = { 0, 2, 3, 5 };
    lq_opts o = *cur;
    char v[64], t[LQ_OPTS_TEXT];
    float w = vw - 60.0f > 420.0f ? 420.0f : vw - 60.0f, h = 262.0f, x = (vw - w) * 0.5f, y = 26.0f;
    float lx = x + 12.0f, hw = w * 0.5f - 16.0f, bx = lx + hw * 0.44f, bw = hw * 0.56f;
    float rx = x + w * 0.5f + 6.0f, yy;
    int i, changed = 0, rot = o.mode == LQ_ROTATION, k = owner ? BT_NORMAL : BT_OFF;

    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.55f);
    OnShadow(x, y, w, h, a);
    OnPanel(x, y, w, h, a, 1);
    OnHeading(PortFrTx("OPCIONES DE LA SALA", "LOBBY OPTIONS"), -1, x + 10.0f, y + 5.0f, w - 90.0f, a);
    if (OnButton(OB_LCLOSE, PortFrTx("CERRAR", "CLOSE"), x + w - 74.0f, y + 6.0f, 64.0f, 14.0f, BT_MAIN, a)) {
        PortRoomWin = 0;
        PortRoomSure = 0.0f;
    }
    /* left: how the room plays */
    yy = y + 30.0f;
#define ROOM_ROW(label, on) \
    OnText(label, lx, yy + 2.0f, 0, 0.34f, bx - lx - 4.0f, (on) ? OnWhite : OnDim, a)
    ROOM_ROW(PortFrTx("MODO", "MODE"), 1);
    if (OnButton(OB_LO0, rot ? PortFrTx("ROTACI\xc3\x93N", "ROTATION") : "1 VS 1", bx, yy, bw, 15.0f, k, a) && owner) {
        o.mode = !o.mode;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("AL TERMINAR", "AFTER A FIGHT"), rot);
    if (OnButton(OB_LO0 + 1, !rot ? PortFrTx("SIGUEN LOS DOS", "BOTH STAY")
                             : o.after == LQ_BOTH_ROTATE ? PortFrTx("LOS DOS ROTAN", "BOTH ROTATE")
                                                         : PortFrTx("GANADOR SE QUEDA", "WINNER STAYS"),
                 bx, yy, bw, 15.0f, rot ? k : BT_OFF, a) && owner && rot) {
        o.after = !o.after;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("RACHA M\xc3\x81XIMA", "MAX STREAK"), rot && o.after == LQ_WINNER_STAYS);
    if (o.streak)
        snprintf(v, sizeof v, PortFrTx("%d VICTORIAS", "%d WINS"), o.streak);
    else
        snprintf(v, sizeof v, "%s", PortFrTx("SIN L\xc3\x8dMITE", "NO LIMIT"));
    if (OnButton(OB_LO0 + 2, v, bx, yy, bw, 15.0f, rot && o.after == LQ_WINNER_STAYS ? k : BT_OFF, a)
        && owner && rot && o.after == LQ_WINNER_STAYS) {
        for (i = 0; i < 4 && streaks[i] != o.streak; i++)
            ;
        o.streak = streaks[(i + 1) % 4];
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("LA FILA", "THE LINE"), 1);
    if (OnButton(OB_LO0 + 3, o.line == LQ_LINE_LEADER ? PortFrTx("SOLO EL L\xc3\x8d" "DER", "LEADER ONLY")
                             : o.line == LQ_LINE_INOUT ? PortFrTx("ENTRAR Y SALIR", "IN AND OUT")
                                                       : PortFrTx("LIBRE", "FREE"),
                 bx, yy, bw, 15.0f, k, a) && owner) {
        o.line = (o.line + 1) % 3;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("SIGUIENTE PELEA", "NEXT FIGHT"), 1);
    if (OnButton(OB_LO0 + 4, o.autostart ? PortFrTx("AUTOM\xc3\x81TICA", "BY ITSELF") : PortFrTx("A MANO", "BY HAND"),
                 bx, yy, bw, 15.0f, k, a) && owner) {
        o.autostart = !o.autostart;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("ESCENARIO", "STAGE"), 1);
    if (OnButton(OB_LO0 + 5, PortRoomStageWho(o.stage), bx, yy, bw, 15.0f, k, a) && owner) {
        o.stage = (o.stage + 1) % LQ_STAGE_N;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("PEDIR PASAR", "ASK TO PASS"), 1);
    if (OnButton(OB_LO0 + 7, o.cede ? PortFrTx("PERMITIDO", "ALLOWED") : PortFrTx("NO", "NO"),
                 bx, yy, bw, 15.0f, k, a) && owner) {
        o.cede = !o.cede;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("TIEMPO PARA LISTO", "TIME TO BE READY"), 1);
    if (o.readyt)
        snprintf(v, sizeof v, PortFrTx("%d SEGUNDOS", "%d SECONDS"), o.readyt);
    else
        snprintf(v, sizeof v, "%s", PortFrTx("SIN L\xc3\x8dMITE", "NO LIMIT"));
    if (OnButton(OB_LO0 + 8, v, bx, yy, bw, 15.0f, k, a) && owner) {
        o.readyt = o.readyt >= 30 ? 0 : o.readyt + 10;
        changed = 1;
    }
    yy += 19.0f;
    ROOM_ROW(PortFrTx("ENTRADA", "JOINING"), 1);
    if (OnButton(OB_LO0 + 6, o.ask ? PortFrTx("CON SOLICITUD", "ON REQUEST") : PortFrTx("LIBRE", "FREE"),
                 bx, yy, bw, 15.0f, k, a) && owner) {
        o.ask = !o.ask;
        changed = 1;
    }
#undef ROOM_ROW
    yy += 21.0f;
    OnText(o.line == LQ_LINE_LEADER ? PortFrTx("SOLO EL L\xc3\x8d" "DER MUEVE LA FILA", "ONLY THE LEADER MOVES THE LINE")
           : o.line == LQ_LINE_INOUT ? PortFrTx("CADA UNO ENTRA O SALE DE LA FILA", "EACH JOINS OR LEAVES THE LINE")
                                     : PortFrTx("CADA UNO ENTRA, SALE, SUBE O BAJA", "EACH JOINS, LEAVES, MOVES UP OR DOWN"),
           lx, yy, 0, 0.30f, hw, OnDim, a);
    OnText(o.stage == LQ_STAGE_FIGHT ? PortFrTx("ESCENARIO: AL AZAR AL LLAMAR LA PELEA",
                                                "STAGE: DRAWN WHEN THE FIGHT IS CALLED")
           : o.stage == LQ_STAGE_FIGHTERS ? PortFrTx("SI ELIGEN DISTINTO, UNO DE LOS DOS AL AZAR",
                                                     "IF THEY DIFFER, ONE OF THE TWO, DRAWN")
           : o.stage == LQ_STAGE_VOTE ? PortFrTx("EL M\xc3\x81S VOTADO; UN EMPATE, AL AZAR", "THE MOST VOTED; A TIE, DRAWN")
           : "", lx, yy + 11.0f, 0, 0.30f, hw, OnDim, a);
    if (!owner)
        OnText(PortFrTx("SOLO EL L\xc3\x8d" "DER LAS CAMBIA", "ONLY THE LEADER CHANGES THEM"),
               lx, yy + 22.0f, 0, 0.30f, hw, OnAmber, a);

    /* right: who comes in */
    yy = y + 30.0f;
    if (owner) {
        int r;
        OnText(in->priv ? PortFrTx("PRIVADA", "PRIVATE") : PortFrTx("P\xc3\x9a" "BLICA", "PUBLIC"),
               rx, yy + 2.0f, 0, 0.36f, hw * 0.4f, in->priv ? OnAmber : OnPale, a);
        if (OnButton(OB_LVIS, in->priv ? PortFrTx("HACER P\xc3\x9a" "BLICA", "MAKE PUBLIC")
                                       : PortFrTx("HACER PRIVADA", "MAKE PRIVATE"),
                     rx + hw * 0.44f, yy, hw * 0.56f, 15.0f, BT_NORMAL, a))
            mplobby_set_priv(!in->priv);
        yy += 19.0f;
        if (PortOnlineEdit != OB_LMYKEY)
            snprintf(PortLobbyKeyEdit, sizeof PortLobbyKeyEdit, "%s", in->key);
        OnText(PortFrTx("CLAVE", "KEY"), rx, yy + 2.0f, 0, 0.36f, 40.0f, OnWhite, a);
        r = OnTextBox(OB_LMYKEY, PortLobbyKeyEdit, MPLOBBY_KEY_MAX, TB_NAME, rx + 40.0f, yy,
                      hw - 40.0f, 16.0f, PortFrTx("ESCRIBE UNA", "TYPE ONE"), a);
        PortLobbyKeyText(PortLobbyKeyEdit, sizeof PortLobbyKeyEdit);
        if (r == 2) {
            if (PortLobbyIsKey(PortLobbyKeyEdit)) {
                mplobby_set_key(PortLobbyKeyEdit);
                PortLobbySay(PortFrTx("CLAVE CAMBIADA", "KEY CHANGED"));
            } else
                PortLobbySay(PortFrTx("LA CLAVE LLEVA DE 4 A 12 LETRAS O N\xc3\x9aMEROS",
                                      "A KEY IS 4 TO 12 LETTERS OR DIGITS"));
        }
        yy += 21.0f;
    }
    {
        /* invite: a player's code, or a friend's (>) */
        char fc[24][16], fn[24][32];
        int nf = PortOnlineList(FK_FRIEND, fc, fn, 24), ist = mplobby_invite_status();
        OnText(PortFrTx("INVITAR", "INVITE"), rx, yy, 0, 0.36f, hw, OnWhite, a);
        yy += 12.0f;
        OnTextBox(OB_LINVBOX, PortLobbyInvite, 14, TB_ID, rx, yy, hw - 82.0f, 16.0f,
                  PortFrTx("C\xc3\x93" "DIGO DE JUGADOR", "PLAYER CODE"), a);
        if (OnButton(OB_LINVFR, ">", rx + hw - 78.0f, yy, 16.0f, 16.0f, nf ? BT_NORMAL : BT_OFF, a) && nf) {
            PortLobbyFriend = (PortLobbyFriend + 1) % nf;
            snprintf(PortLobbyInvite, sizeof PortLobbyInvite, "%s", fc[PortLobbyFriend]);
        }
        if (OnButton(OB_LINV, PortFrTx("INVITAR", "INVITE"), rx + hw - 58.0f, yy, 58.0f, 16.0f,
                     strlen(PortLobbyInvite) == 14 && ist != 1 && ist != 3 ? BT_NORMAL : BT_OFF, a))
            mplobby_invite(PortLobbyInvite);
        yy += 19.0f;
        v[0] = 0;
        for (i = 0; i < nf; i++)
            if (!strcmp(fc[i], PortLobbyInvite))
                snprintf(v, sizeof v, "%s", OnName(fn[i]));
        if (ist == 1 || ist == 3)
            OnText(PortFrTx("INVITANDO...", "INVITING..."), rx, yy, 0, 0.30f, hw, OnGold, a);
        else if (ist == 2)
            OnText(PortFrTx("INVITACI\xc3\x93N ENVIADA", "INVITE SENT"), rx, yy, 0, 0.30f, hw, OnGreen, a);
        else if (ist == -1)
            OnText(PortFrTx("NO ENCONTRADO: DEBE TENER ABIERTA SU PANTALLA EN L\xc3\x8dNEA",
                            "NOT FOUND: THEIR ONLINE SCREEN MUST BE OPEN"), rx, yy, 0, 0.30f, hw, OnRed, a);
        else if (v[0])
            OnText(v, rx, yy, 0, 0.30f, hw, OnDim, a);
        yy += 16.0f;
    }
    if (owner) {
        if (OnButton(OB_LRULES, PortFrTx("EDITAR REGLAS", "EDIT RULES"), rx, yy, hw, 16.0f, BT_NORMAL, a)) {
            online_rules r;
            if (!rules_decode(in->rules, &r))
                rules_default(&r);
            lobby_rules_open(&r, PortLobbyRulesDone);
        }
        yy += 22.0f;
        if (OnButton(OB_LDISS, PortRoomSure > 0.0f ? PortFrTx("\xc2\xbFSEGURO? PULSA OTRA VEZ", "SURE? PRESS AGAIN")
                                                   : PortFrTx("DISOLVER SALA", "DISSOLVE THE LOBBY"),
                     rx, yy, hw, 18.0f, PortRoomSure > 0.0f ? BT_MAIN : BT_NORMAL, a)) {
            if (PortRoomSure > 0.0f) {
                mplobby_dissolve();
                PortLobbyReady = 0;
                PortRoomSure = 0.0f;
                PortRoomWin = 0;
                PortLobbySay(PortFrTx("DISOLVISTE LA SALA", "YOU DISSOLVED THE LOBBY"));
            } else
                PortRoomSure = 3.0f;
        }
    }
    if (changed) {
        lq_opts_encode(&o, t, sizeof t);
        mplobby_set_room(t);
        *cur = o;
    }
}

/* the stages' window: all fourteen with their pictures; one pressed is
 * picked (the leader's, or a vote) */
static void PortRoomStagesWin(lq_opts *o, int owner, const int *votes, int nv, float vw, float a)
{
    float w = vw - 40.0f > 460.0f ? 460.0f : vw - 40.0f, h = 248.0f, x = (vw - w) * 0.5f, y = 30.0f;
    float tw = (w - 20.0f - 6.0f * 6.0f) / 7.0f, th = tw * 0.5625f;
    int i, k, st;

    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.55f);
    OnShadow(x, y, w, h, a);
    OnPanel(x, y, w, h, a, 1);
    OnHeading(PortFrTx("ELIGE EL ESCENARIO", "CHOOSE THE STAGE"), -1, x + 10.0f, y + 5.0f, w - 90.0f, a);
    if (OnButton(OB_LCLOSE, PortFrTx("CERRAR", "CLOSE"), x + w - 74.0f, y + 6.0f, 64.0f, 14.0f, BT_MAIN, a))
        PortRoomWin = 0;
    for (i = 0; i < LQ_STAGES; i++) {
        float tx = x + 10.0f + (float)(i % 7) * (tw + 6.0f), ty = y + 34.0f + (float)(i / 7) * (th + 64.0f);
        int on = i == PortRoomShowSt, n = 0;
        stage_room_thumb(i, vw, tx, ty, tw, th);
        if (OnArea(OB_LST0 + i, tx, ty, tw, th + 26.0f, &st)) {
            PortRoomPick(o, owner, i);
            PortRoomWin = 0;
        }
        if (on || st)
            OnFrame(tx - 1.0f, ty - 1.0f, tw + 2.0f, th + 2.0f, on ? 1.4f : 0.8f, 1.0f, on ? 0.75f : 0.5f,
                    0.2f, a);
        OnText(stage_room_name(i), tx + tw * 0.5f, ty + th + 3.0f, 1, 0.30f, tw, on ? OnGold : OnWhite, a);
        for (k = 0; k < nv; k++)
            n += votes[k] == i;
        if (n && o->stage != LQ_STAGE_LEADER) {
            char t[24];
            snprintf(t, sizeof t, PortFrTx("%d VOTO%s", "%d VOTE%s"), n, n > 1 ? "S" : "");
            OnText(t, tx + tw * 0.5f, ty + th + 14.0f, 1, 0.30f, tw, OnGreen, a);
        }
    }
}

static void PortRoomPage(float vw, float a)
{
    const struct mplobby_info *in = mplobby_info();
    const struct profile *me = prof_get();
    struct mplobby_member m[MPLOBBY_MAX_MEMBERS];
    int n = mplobby_members(m, MPLOBBY_MAX_MEMBERS), owner = mplobby_am_owner();
    int i, sel = -1, myi = -1, busy, votes[MPLOBBY_MAX_MEMBERS], canpick, st, wait[MPLOBBY_MAX_MEMBERS], nw = 0;
    float gap = 8.0f, colw = (vw - 24.0f - 2.0f * gap) / 3.0f, x1 = 12.0f, x2 = x1 + colw + gap,
          x3 = x2 + colw + gap, top = 58.0f, ph = 214.0f;
    char gn[24], ga[40], gb[40], line[128], l1[64], l2[64];
    const char *mine = NULL;
    const struct mplobby_member *p0, *p1;
    lq_opts o;
    lq_line l;

    if (!in)
        return;
    for (i = 0; i < n; i++) {
        if (PortLobbySel[0] && !strcmp(m[i].who, PortLobbySel))
            sel = i;
        if (me && !strcmp(m[i].code, me->id))
            myi = i;
        votes[i] = m[i].vote;
    }
    if (sel < 0)
        PortLobbySel[0] = 0;
    if (myi >= 0)
        mine = m[myi].who;
    PortRoomOpts(&o);
    if (!lq_decode(mplobby_line(), &l))
        lq_clear(&l);
    if (!PortRoomCall(&l, gn, ga, gb, &busy))
        ga[0] = gb[0] = 0;
    p0 = l.n > 0 ? PortRoomMember(m, n, l.id[0]) : NULL;
    p1 = l.n > 1 ? PortRoomMember(m, n, l.id[1]) : NULL;
    canpick = PortRoomCanPick(&o, &l, mine, owner);
    if (PortRoomShowSt < 0 || PortRoomShowSt >= LQ_STAGES)
        PortRoomShowSt = o.stage == LQ_STAGE_LEADER ? o.pick : myi >= 0 && m[myi].vote >= 0 ? m[myi].vote : 0;
    if (o.stage == LQ_STAGE_LEADER && !owner)
        PortRoomShowSt = o.pick;        /* the leader's, as it changes */
    PortNoInput = PortRoomWin != 0;     /* under a window */

    /* ---- the top: the name, the key, the players, the mode, the leader ---- */
    OnText(OnName(in->name), vw * 0.5f, 4.0f, 1, 0.95f, vw * 0.5f, OnGold, 1.0f);
    snprintf(line, sizeof line, PortFrTx("CLAVE: %s", "KEY: %s"), in->key[0] ? in->key : "-");
    OnText(line, 12.0f, 8.0f, 0, 0.42f, colw - 50.0f, OnWhite, a);
    if (OnButton(OB_LCOPY, PortOnlineWord(PortOnlineCopied > 0.0f ? OT_COPIED : OT_COPY),
                 12.0f, 20.0f, 52.0f, 13.0f, in->key[0] ? BT_NORMAL : BT_OFF, a)) {
        plat_clipboard_set(in->key);
        PortOnlineCopied = 120.0f;
    }
    if (PortOnlineCopied > 0.0f)
        PortOnlineCopied -= 1.0f / limeFPSScaleFactor;
    snprintf(line, sizeof line, PortFrTx("%d / %d JUGADORES", "%d / %d PLAYERS"), n, in->max_members);
    OnText(line, vw - 12.0f, 8.0f, 2, 0.42f, colw, OnWhite, a);
    OnText(in->priv ? PortFrTx("PRIVADA", "PRIVATE") : PortFrTx("P\xc3\x9a" "BLICA", "PUBLIC"),
           vw - 12.0f, 21.0f, 2, 0.34f, colw, in->priv ? OnAmber : OnDim, a);
    OnText(PortFrTx("MODO", "MODE"), x1, 38.0f, 0, 0.32f, colw, OnAmber, a);
    OnText(in->koth ? PortFrTx("REY DE LA COLINA", "KING OF THE HILL") : PortRoomModeText(&o), x1 + 34.0f, 38.0f,
           0, 0.36f, colw - 34.0f, in->koth ? OnGold : OnWhite, a);
    if (in->koth && OnButton(OB_KSCORES, PortFrTx("MARCADOR", "SCOREBOARD"), 70.0f, 20.0f, 72.0f, 13.0f,
                             BT_MAIN, a))
        PortRoomWin = 3;                /* port: the hill's SCOREBOARD */
    OnText(PortFrTx("ESCENARIO", "STAGE"), x2, 38.0f, 0, 0.32f, colw, OnAmber, a);
    OnText(PortRoomStageWho(o.stage), x2 + 56.0f, 38.0f, 0, 0.36f, colw - 56.0f, OnWhite, a);
    for (i = 0; i < n; i++)
        if (m[i].owner) {
            OnText(PortFrTx("L\xc3\x8d" "DER", "LEADER"), x3, 38.0f, 0, 0.32f, colw, OnAmber, a);
            OnText(OnName(m[i].name), x3 + 40.0f, 38.0f, 0, 0.36f, colw - 40.0f, OnWhite, a);
        }

    if (PortRoomWin || (owner && l.npend > 0) || (mine && lq_is_pending(&l, mine)))
        goto window;    /* the columns not drawn under it: the banners' fighters are
                         * drawn last of all (online_ui.c), they came out over it */

    /* ---- left: the two who fight ---- */
    OnPanel(x1, top, colw, ph, a, 1);
    OnHeading(PortFrTx("PELEAN", "FIGHTING NEXT"), -1, x1 + 8.0f, top + 5.0f, colw - 16.0f, a);
    if (p0)
        PortRoomCard(OB_LCARD0, p0, &l, ga, gb, busy, owner, p0 == &m[myi < 0 ? 0 : myi] && myi >= 0,
                     p0 == &m[sel < 0 ? 0 : sel] && sel >= 0, x1 + 6.0f, top + 28.0f, colw - 12.0f, 40.0f, a);
    else
        OnText(PortFrTx("FALTA UN JUGADOR", "A PLAYER MISSING"), x1 + colw * 0.5f, top + 42.0f, 1, 0.36f,
               colw - 16.0f, OnDim, a);
    OnText("VS", x1 + colw * 0.5f, top + 71.0f, 1, 0.70f, 40.0f, OnRed, a);
    if (p1)
        PortRoomCard(OB_LCARD0 + 1, p1, &l, ga, gb, busy, owner, p1 == &m[myi < 0 ? 0 : myi] && myi >= 0,
                     p1 == &m[sel < 0 ? 0 : sel] && sel >= 0, x1 + 6.0f, top + 90.0f, colw - 12.0f, 40.0f, a);
    else
        OnText(PortFrTx("FALTA UN JUGADOR", "A PLAYER MISSING"), x1 + colw * 0.5f, top + 104.0f, 1, 0.36f,
               colw - 16.0f, OnDim, a);
    {
        int left = o.autostart && PortRoomAutoKey[0] && PortRoomAutoAt > 0.0f
                   ? (int)(PortRoomAutoAt - PortOnlineT) + 1 : 0;
        int ok2 = p0 && p1 && p0->ready && p1->ready;   /* both READY, the leader too (Mary) */
        if (busy && ga[0]) {
            int s2 = mplobby_go_stage(in->go);
            snprintf(line, sizeof line, PortFrTx("EN PELEA%s%s", "FIGHTING%s%s"), s2 >= 0 ? ": " : "",
                     s2 >= 0 ? stage_room_name(s2) : "");
            OnText(line, x1 + colw * 0.5f, top + 138.0f, 1, 0.36f, colw - 16.0f, OnGold, a);
        } else if (o.readyt > 0 && PortRoomReadyAt > 0.0f && owner) {
            snprintf(line, sizeof line, PortFrTx("LISTOS EN %d SEGUNDOS", "READY IN %d SECONDS"),
                     (int)(PortRoomReadyAt - PortOnlineT) + 1);
            OnText(line, x1 + colw * 0.5f, top + 138.0f, 1, 0.38f, colw - 16.0f, OnAmber, a);
        } else if (left > 0) {
            snprintf(line, sizeof line, PortFrTx("LA PELEA EMPIEZA EN %d", "THE FIGHT STARTS IN %d"), left);
            OnText(line, x1 + colw * 0.5f, top + 138.0f, 1, 0.38f, colw - 16.0f, OnGold, a);
        } else
            OnText(o.autostart ? PortFrTx("EMPIEZA SOLA CUANDO LOS DOS EST\xc3\x89N LISTOS",
                                          "STARTS BY ITSELF ONCE BOTH ARE READY")
                               : PortFrTx("EL L\xc3\x8d" "DER LLAMA LA PELEA", "THE LEADER CALLS THE FIGHT"),
                   x1 + colw * 0.5f, top + 138.0f, 1, 0.32f, colw - 16.0f, OnDim, a);
        if (owner) {
            if (busy)
                /* on while it lasts: a call that never became a fight ends
                 * by itself (45 s), one of the two leaving ends it at once */
                OnButton(OB_LFIGHT, PortFrTx("EN PELEA", "FIGHTING"), x1 + 8.0f, top + 154.0f,
                         colw - 16.0f, 22.0f, BT_OFF, a);
            else if (OnButton(OB_LFIGHT, PortFrTx("PELEAR", "FIGHT"), x1 + 8.0f, top + 154.0f, colw - 16.0f,
                                22.0f, ok2 ? BT_MAIN : BT_OFF, a) && ok2) {
                PortRoomCallNext(m, n, &l, &o);
                snprintf(line, sizeof line, PortFrTx("LLAMANDO: %s VS %s", "CALLING: %s VS %s"),
                         OnName(p0->name), OnName(p1->name));
                PortLobbySay(line);
                PortRoomAutoAt = 0.0f;
            }
        }
    }
    {
        /* READY is the two who fight next's alone (Mary); one who goes back
         * to wait is not ready any more */
        int up = mine && lq_find(&l, mine) >= 0 && lq_find(&l, mine) < 2;
        /* SPECTATORS (ONLINE stage 4c): one not in the fight on watches it
         * live, from the fight's host -- the call's A (rollback.c) */
        int watch = busy && ga[0] && mine && strcmp(mine, ga) && strcmp(mine, gb);
        if (!up && PortLobbyReady && !getenv("UMK3_LOBBY_TEST")) {
            PortLobbyReady = 0;
            mplobby_set_ready(0);
        }
        if (watch) {
            int ws = rb_watch_state();
            static int tested;          /* a test aid: UMK3_LOBBY_WATCH=1 presses it */
            if (getenv("UMK3_LOBBY_WATCH") && ws == 0 && !tested) {
                tested = 1;
                printf("lobby test: watching the fight\n");
                rb_watch_begin(ga);
            }
            if (OnButton(OB_LREADY, ws == 1 ? PortFrTx("CONECTANDO...", "CONNECTING...")
                                    : PortFrTx("VER LA PELEA", "WATCH THE FIGHT"),
                         x1 + 8.0f, top + ph - 30.0f, colw - 16.0f, 24.0f,
                         ws == 1 ? BT_OFF : BT_MAIN, a) && ws != 1) {
                rb_watch_begin(ga);
                PortLobbySay(PortFrTx("PIDIENDO LA PELEA AL ANFITRI\xc3\x93N...",
                                      "ASKING THE HOST FOR THE FIGHT..."));
            }
            if (ws == -1) {
                PortLobbySay(PortFrTx("NO HAY PELEA QUE VER AHORA", "NO FIGHT TO WATCH NOW"));
                rb_watch_stop();
            }
        } else if (OnButton(OB_LREADY, !up ? PortFrTx("ESPERA TU TURNO", "WAIT YOUR TURN")
                                : PortLobbyReady ? PortFrTx("NO LISTO", "NOT READY") : PortFrTx("LISTO", "READY"),
                     x1 + 8.0f, top + ph - 30.0f, colw - 16.0f, 24.0f,
                     !up ? BT_OFF : PortLobbyReady ? BT_NORMAL : BT_MAIN, a) && up) {
            PortLobbyReady = !PortLobbyReady;
            mplobby_set_ready(PortLobbyReady);
        }
    }

    /* ---- the middle: the stage and the rules ---- */
    OnPanel(x2, top, colw, ph, a, 0);
    OnHeading(PortFrTx("ESCENARIO", "STAGE"), -1, x2 + 8.0f, top + 5.0f, colw - 16.0f, a);
    {
        float tw = colw - 44.0f, th = tw * 0.5625f, tx = x2 + 22.0f, ty = top + 28.0f;
        int shown = o.stage == LQ_STAGE_FIGHT || o.stage == LQ_STAGE_RANDOM ? -1 : PortRoomShowSt;
        if (busy && mplobby_go_stage(in->go) >= 0)
            shown = mplobby_go_stage(in->go);   /* the fight on now: its stage */
        if (shown >= 0)
            stage_room_thumb(shown, vw, tx, ty, tw, th);
        else {
            OnFill(tx, ty, tw, th, 0.05f, 0.05f, 0.06f, 0.9f * a);
            OnText("?", tx + tw * 0.5f, ty + th * 0.5f - 12.0f, 1, 1.2f, tw, OnDim, a);
        }
        OnFrame(tx - 0.5f, ty - 0.5f, tw + 1.0f, th + 1.0f, 0.8f, 0.6f, 0.45f, 0.2f, a);
        if (canpick && !busy) {
            if (OnButton(OB_LSTL, "<", x2 + 4.0f, ty + th * 0.5f - 14.0f, 16.0f, 28.0f, BT_NORMAL, a))
                PortRoomPick(&o, owner, (PortRoomShowSt + LQ_STAGES - 1) % LQ_STAGES);
            if (OnButton(OB_LSTR, ">", x2 + colw - 20.0f, ty + th * 0.5f - 14.0f, 16.0f, 28.0f, BT_NORMAL, a))
                PortRoomPick(&o, owner, (PortRoomShowSt + 1) % LQ_STAGES);
        }
        ty += th + 3.0f;
        OnText(shown >= 0 ? stage_room_name(shown)
                          : o.stage == LQ_STAGE_RANDOM ? PortFrTx("AL AZAR", "AT RANDOM")
                                                       : PortFrTx("LO ELIGE EL ANFITRI\xc3\x93N DE LA PELEA",
                                                                  "THE FIGHT'S HOST PICKS IT"),
               x2 + colw * 0.5f, ty, 1, 0.40f, colw - 16.0f, OnWhite, a);
        ty += 12.0f;
        line[0] = 0;
        if (o.stage == LQ_STAGE_VOTE && shown >= 0) {
            int k, nv = 0;
            for (k = 0; k < n; k++)
                nv += votes[k] == shown;
            snprintf(line, sizeof line, PortFrTx("%d VOTO%s%s", "%d VOTE%s%s"), nv, nv == 1 ? "" : "S",
                     myi >= 0 && m[myi].vote == shown ? PortFrTx(", EL TUYO", ", YOURS") : "");
        } else if (o.stage == LQ_STAGE_LOSER) {
            const struct mplobby_member *lp = l.loser[0] ? PortRoomMember(m, n, l.loser) : NULL;
            snprintf(line, sizeof line, PortFrTx("LO ELIGE: %s", "PICKED BY: %s"),
                     lp ? OnName(lp->name) : PortFrTx("EL L\xc3\x8d" "DER (A\xc3\x9aN NADIE PERDI\xc3\x93)",
                                                     "THE LEADER (NOBODY LOST YET)"));
        } else if (o.stage == LQ_STAGE_FIGHTERS)
            snprintf(line, sizeof line, "%s", canpick ? PortFrTx("PELEAS: ELIGE EL TUYO", "YOU FIGHT: PICK YOURS")
                                                      : PortFrTx("LO ELIGEN LOS QUE PELEAN", "THE FIGHTERS PICK IT"));
        else if (o.stage == LQ_STAGE_LEADER && !owner)
            snprintf(line, sizeof line, "%s", PortFrTx("LO ELIGE EL L\xc3\x8d" "DER", "THE LEADER PICKS IT"));
        if (line[0])
            OnText(line, x2 + colw * 0.5f, ty, 1, 0.32f, colw - 16.0f, OnGreen, a);
        ty += 12.0f;
        if (o.stage == LQ_STAGE_LEADER) {
            if (OnButton(OB_LSTPICK, PortFrTx("ELEGIR ESCENARIO", "CHOOSE STAGE"), x2 + 22.0f, ty, colw - 44.0f,
                         15.0f, canpick && !busy ? BT_NORMAL : BT_OFF, a) && canpick && !busy)
                PortRoomWin = 2;
        } else if (o.stage != LQ_STAGE_FIGHT && o.stage != LQ_STAGE_RANDOM) {
            /* a vote: look through them (here or all at once), then VOTE */
            float bw = (colw - 28.0f) * 0.5f;
            int voted = myi >= 0 && m[myi].vote == PortRoomShowSt;
            if (OnButton(OB_LSTPICK, PortFrTx("VER TODOS", "SEE ALL"), x2 + 10.0f, ty, bw, 15.0f,
                         canpick && !busy ? BT_NORMAL : BT_OFF, a) && canpick && !busy)
                PortRoomWin = 2;
            if (OnButton(OB_LVOTE, voted ? PortFrTx("VOTADO", "VOTED") : PortFrTx("VOTAR", "VOTE"),
                         x2 + 18.0f + bw, ty, bw, 15.0f, canpick && !busy && !voted ? BT_MAIN : BT_OFF, a)
                && canpick && !busy && !voted) {
                mplobby_vote(PortRoomShowSt);
                snprintf(line, sizeof line, PortFrTx("VOTASTE: %s", "YOU VOTED: %s"), stage_room_name(PortRoomShowSt));
                PortLobbySay(line);
            }
        }
        ty += 21.0f;
        OnRule(x2 + 10.0f, ty, colw - 20.0f, a);
        PortLobbyRulesText(in->rules, l1, sizeof l1, l2, sizeof l2);
        OnText(PortFrTx("REGLAS", "RULES"), x2 + 10.0f, ty + 4.0f, 0, 0.32f, colw, OnAmber, a);
        OnText(l1, x2 + 10.0f, ty + 15.0f, 0, 0.32f, colw - 20.0f, OnPale, a);
        OnText(l2, x2 + 10.0f, ty + 25.0f, 0, 0.32f, colw - 20.0f, OnPale, a);
    }
    {
        float bw = (colw - 20.0f) * 0.5f;
        if (OnButton(OB_LOPTS, PortFrTx("OPCIONES", "OPTIONS"), x2 + 8.0f, top + ph - 30.0f, bw, 24.0f,
                     BT_NORMAL, a)) {
            PortRoomWin = 1;
            PortRoomSure = 0.0f;
        }
        if (OnButton(OB_LLEAVE, PortFrTx("SALIR", "LEAVE"), x2 + 12.0f + bw, top + ph - 30.0f, bw, 24.0f,
                     BT_NORMAL, a)) {
            mplobby_leave();
            PortLobbyReady = 0;
        }
    }

    /* ---- right: the line, those waiting; the actions ---- */
    for (i = 2; i < l.n; i++) {
        int k;
        for (k = 0; k < n; k++)
            if (!strcmp(m[k].who, l.id[i]))
                wait[nw++] = k;
    }
    for (i = 0; i < n; i++)
        if (lq_find(&l, m[i].who) < 0)
            wait[nw++] = i;
    OnPanel(x3, top, colw, ph, a, 1);
    OnHeading(PortFrTx("EN ESPERA", "WAITING"), nw, x3 + 8.0f, top + 5.0f, colw - 16.0f, a);
    /* the banners as tall as the others' (32): shorter, the name and the
     * state did not fit and sat off their places (Mary) */
    for (i = 0; i < nw && i < 4; i++) {
        const struct mplobby_member *p = &m[wait[i]];
        float ry = top + 26.0f + 35.0f * (float)i;
        PortRoomCard(OB_LCARD0 + 2 + i, p, &l, ga, gb, busy, owner, wait[i] == myi, wait[i] == sel,
                     x3 + 6.0f, ry, colw - 12.0f, 32.0f, a);
        if (lq_find(&l, p->who) < 0)
            OnText(PortFrTx("FUERA", "OUT"), x3 + colw - 10.0f, ry + 3.0f, 2, 0.34f, 40.0f, OnRed, a);
    }
    if (nw > 4) {
        snprintf(line, sizeof line, PortFrTx("Y %d M\xc3\x81S", "AND %d MORE"), nw - 4);
        OnText(line, x3 + colw * 0.5f, top + 26.0f + 35.0f * 4.0f, 1, 0.32f, colw, OnDim, a);
    }
    if (!nw)
        OnText(PortFrTx("NADIE ESPERA", "NOBODY WAITS"), x3 + colw * 0.5f, top + 60.0f, 1, 0.36f, colw - 16.0f,
               OnDim, a);
    {
        float ay = top + ph - 46.0f, bw = (colw - 20.0f) / 3.0f;
        OnRule(x3 + 8.0f, ay - 4.0f, colw - 16.0f, a);
        if (owner && sel >= 0) {
            /* the leader, for the player chosen (themself too) */
            int place = lq_find(&l, m[sel].who), self = sel == myi;
            snprintf(line, sizeof line, PortFrTx("ELEGIDO: %s", "CHOSEN: %s"), OnName(m[sel].name));
            OnText(line, x3 + 8.0f, ay - 17.0f, 0, 0.34f, colw - 16.0f, OnWhite, a);
            /* up to fight: the second place (the first stays), its own button */
            if (OnButton(OB_LPUT, PortFrTx("A PELEAR", "TO FIGHT"), x3 + 8.0f, ay, colw - 64.0f, 14.0f,
                         (place < 0 || place > 1) && !busy ? BT_MAIN : BT_OFF, a) && (place < 0 || place > 1) && !busy) {
                lq_put(&l, m[sel].who, l.n > 0 ? 1 : 0);
                PortRoomSetLine(&l);
                snprintf(line, sizeof line, PortFrTx("%s SUBE A PELEAR", "%s IS UP TO FIGHT"), OnName(m[sel].name));
                PortLobbySay(line);
            }
            if (OnButton(OB_LUP, "\xe2\x96\xb2", x3 + colw - 52.0f, ay, 20.0f, 14.0f, place > 0 ? BT_NORMAL : BT_OFF, a))
                PortRoomLine(&l, m[sel].who, "up");
            if (OnButton(OB_LDOWN, "\xe2\x96\xbc", x3 + colw - 28.0f, ay, 20.0f, 14.0f,
                         place >= 0 && place < l.n - 1 ? BT_NORMAL : BT_OFF, a))
                PortRoomLine(&l, m[sel].who, "down");
            ay += 19.0f;
            if (OnButton(OB_LLINE, place >= 0 ? PortFrTx("SACAR DE FILA", "OUT OF LINE")
                                              : PortFrTx("A LA FILA", "INTO LINE"),
                         x3 + 8.0f, ay, bw, 18.0f, BT_NORMAL, a))
                PortRoomLine(&l, m[sel].who, place >= 0 ? "out" : "in");
            if (OnButton(OB_LKICK, PortFrTx("EXPULSAR", "KICK"), x3 + 10.0f + bw, ay, bw, 18.0f,
                         self ? BT_OFF : BT_NORMAL, a) && !self) {
                mplobby_kick(m[sel].who);
                PortLobbySel[0] = 0;
            }
            if (OnButton(OB_LPROMO, PortFrTx("DAR L\xc3\x8d" "DER", "MAKE LEADER"), x3 + 12.0f + 2.0f * bw, ay, bw,
                         18.0f, self ? BT_OFF : BT_NORMAL, a) && !self) {
                mplobby_promote(m[sel].who);
                PortLobbySel[0] = 0;
                snprintf(line, sizeof line, PortFrTx("%s ES EL L\xc3\x8d" "DER", "%s LEADS NOW"), OnName(m[sel].name));
                PortLobbySay(line);
            }
        } else if (owner)
            OnText(PortFrTx("ELIGE A UN JUGADOR PARA MOVERLO, SACARLO O DARLE EL LIDERAZGO",
                            "CHOOSE A PLAYER TO MOVE, KICK OR MAKE LEADER"),
                   x3 + colw * 0.5f, ay + 10.0f, 1, 0.30f, colw - 16.0f, OnDim, a);
        else {
            /* a player: their place, and what the room lets them do */
            int place = mine ? lq_find(&l, mine) : -1;
            if (place == 0 || place == 1)
                snprintf(line, sizeof line, "%s", PortFrTx("PELEAS AHORA", "YOU FIGHT NOW"));
            else if (place > 1)
                snprintf(line, sizeof line, PortFrTx("EST\xc3\x81S EN LA FILA, %d\xc2\xba", "YOU ARE IN LINE, #%d"), place + 1);
            else
                snprintf(line, sizeof line, "%s", PortFrTx("EST\xc3\x81S FUERA DE LA FILA", "YOU ARE OUT OF THE LINE"));
            OnText(line, x3 + colw * 0.5f, ay + 2.0f, 1, 0.34f, colw - 16.0f, place >= 0 && place < 2 ? OnGold : OnPale, a);
            ay += 19.0f;
            if (o.cede && place != 0 && place != 1) {
                /* ask the two about to fight for a place */
                int asked = myi >= 0 && strstr(m[myi].want, ":pass") != NULL;
                if (OnButton(OB_LPASS, asked ? PortFrTx("PEDIDO", "ASKED") : PortFrTx("PEDIR PASAR", "ASK TO PASS"),
                             x3 + 8.0f, ay - 17.0f, colw - 16.0f, 14.0f, asked || busy ? BT_OFF : BT_MAIN, a)
                    && !asked && !busy)
                    mplobby_want("pass");
            }
            if (o.line == LQ_LINE_LEADER)
                OnText(PortFrTx("SOLO EL L\xc3\x8d" "DER MUEVE LA FILA", "ONLY THE LEADER MOVES THE LINE"),
                       x3 + colw * 0.5f, ay + 3.0f, 1, 0.30f, colw - 16.0f, OnDim, a);
            else if (mine) {
                int fr = o.line == LQ_LINE_FREE;
                if (OnButton(OB_LLINE, place >= 0 ? PortFrTx("SALIR DE FILA", "LEAVE LINE")
                                                  : PortFrTx("ENTRAR A FILA", "JOIN LINE"),
                             fr ? x3 + 8.0f : x3 + colw * 0.5f - bw * 0.75f, ay, fr ? bw : bw * 1.5f, 18.0f, BT_NORMAL, a))
                    mplobby_want(place >= 0 ? "out" : "in");
                if (fr) {
                    if (OnButton(OB_LUP, PortFrTx("\xe2\x96\xb2 SUBIR", "\xe2\x96\xb2 UP"), x3 + 10.0f + bw, ay, bw, 18.0f,
                                 place > 0 ? BT_NORMAL : BT_OFF, a))
                        mplobby_want("up");
                    if (OnButton(OB_LDOWN, PortFrTx("\xe2\x96\xbc BAJAR", "\xe2\x96\xbc DOWN"), x3 + 12.0f + 2.0f * bw, ay,
                                 bw, 18.0f, place >= 0 && place < l.n - 1 ? BT_NORMAL : BT_OFF, a))
                        mplobby_want("down");
                }
            }
        }
    }

    /* ---- a window over it all ---- */
window:
    PortNoInput = 0;
    if (owner && l.npend > 0 && PortRoomWin != 1) {
        /* someone asks to come in (Mary): ACCEPT, or REJECT -- they are
         * kicked out of the lobby */
        const struct mplobby_member *q = PortRoomMember(m, n, l.pend[0]);
        float w = 260.0f, h = 92.0f, x = (vw - w) * 0.5f, y = 100.0f;
        PortRoomWin = 0;
        OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.55f);
        OnShadow(x, y, w, h, a);
        OnPanel(x, y, w, h, a, 1);
        OnHeading(PortFrTx("SOLICITUD PARA ENTRAR", "ASKING TO COME IN"), l.npend, x + 10.0f, y + 5.0f,
                  w - 20.0f, a);
        snprintf(line, sizeof line, PortFrTx("%s QUIERE ENTRAR A LA SALA", "%s WANTS TO COME IN"),
                 q ? OnName(q->name) : "?");
        OnText(line, x + w * 0.5f, y + 34.0f, 1, 0.44f, w - 20.0f, OnWhite, a);
        if (q && q->code[0]) {
            snprintf(line, sizeof line, "%s", q->code);
            OnText(line, x + w * 0.5f, y + 48.0f, 1, 0.32f, w - 20.0f, OnDim, a);
        }
        if (OnButton(OB_LACCEPT, PortFrTx("ACEPTAR", "ACCEPT"), x + 12.0f, y + h - 30.0f, w * 0.5f - 18.0f, 22.0f,
                     BT_MAIN, a)) {
            printf("online: room: %s let in\n", q ? q->name : "?");
            lq_accept(&l, l.pend[0]);
            PortRoomSetLine(&l);
        }
        if (OnButton(OB_LREJECT, PortFrTx("RECHAZAR", "REJECT"), x + w * 0.5f + 6.0f, y + h - 30.0f,
                     w * 0.5f - 18.0f, 22.0f, BT_NORMAL, a)) {
            mplobby_kick(l.pend[0]);
            printf("online: room: %s turned away\n", q ? q->name : "?");
        }
        return;
    }
    if (o.cede && mine && !busy && lq_find(&l, mine) >= 0 && lq_find(&l, mine) < 2 && PortRoomWin == 0) {
        /* one waiting asks to pass: this fighter may give them their place */
        int k, slot = -1;
        for (k = 0; k < n && slot < 0; k++) {
            int seen = 0, j, pl = lq_find(&l, m[k].who);
            const char *c = strrchr(m[k].want, ':');
            if (!c || strcmp(c, ":pass") || pl == 0 || pl == 1)
                continue;
            for (j = 0; j < MPLOBBY_MAX_MEMBERS; j++)
                if (!strcmp(PortRoomPassSeen[j], m[k].want))
                    seen = 1;
            if (!seen)
                slot = k;
        }
        if (slot >= 0) {
            float w = 260.0f, h = 84.0f, x = (vw - w) * 0.5f, y = 104.0f;
            OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.55f);
            OnShadow(x, y, w, h, a);
            OnPanel(x, y, w, h, a, 1);
            OnHeading(PortFrTx("PIDEN PASAR", "ASKING TO PASS"), -1, x + 10.0f, y + 5.0f, w - 20.0f, a);
            snprintf(line, sizeof line, PortFrTx("%s TE PIDE TU PUESTO", "%s ASKS FOR YOUR PLACE"),
                     OnName(m[slot].name));
            OnText(line, x + w * 0.5f, y + 32.0f, 1, 0.42f, w - 20.0f, OnWhite, a);
            if (OnButton(OB_LCEDE, PortFrTx("CEDER PUESTO", "GIVE IT"), x + 12.0f, y + h - 28.0f,
                         w * 0.5f - 18.0f, 20.0f, BT_MAIN, a)) {
                char act[64];
                snprintf(act, sizeof act, "cede:%s", m[slot].who);
                mplobby_want(act);
                PortLobbyReady = 0;
                mplobby_set_ready(0);
            }
            if (OnButton(OB_LNOCEDE, PortFrTx("NO", "NO"), x + w * 0.5f + 6.0f, y + h - 28.0f,
                         w * 0.5f - 18.0f, 20.0f, BT_NORMAL, a)
                || (strstr(m[myi].want, "cede:") && strstr(m[myi].want, m[slot].who))) {
                for (k = 0; k < MPLOBBY_MAX_MEMBERS - 1; k++)
                    memcpy(PortRoomPassSeen[k], PortRoomPassSeen[k + 1], sizeof PortRoomPassSeen[k]);
                snprintf(PortRoomPassSeen[MPLOBBY_MAX_MEMBERS - 1], 72, "%s", m[slot].want);
            }
            return;
        }
    }
    if (mine && lq_is_pending(&l, mine)) {
        float w = 260.0f, h = 60.0f, x = (vw - w) * 0.5f, y = 110.0f;
        PortRoomWin = 0;
        OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.45f);
        OnShadow(x, y, w, h, a);
        OnPanel(x, y, w, h, a, 1);
        OnText(PortFrTx("ESPERANDO A QUE EL L\xc3\x8d" "DER TE ACEPTE", "WAITING FOR THE LEADER TO LET YOU IN"),
               x + w * 0.5f, y + 14.0f, 1, 0.44f, w - 20.0f, OnGold, a);
        OnText(PortFrTx("ATR\xc3\x81S PARA SALIR", "BACK TO LEAVE"), x + w * 0.5f, y + 34.0f, 1, 0.34f,
               w - 20.0f, OnDim, a);
        return;
    }
    if (PortRoomWin == 1)
        PortRoomOptionsWin(in, &o, owner, vw, a);
    else if (PortRoomWin == 3)
        PortKothScoresWin(m, n, &l, vw, a);     /* port: KING OF THE HILL */
    else if (PortRoomWin == 4)
        PortKothRespectWin(vw, a);
    else if (PortRoomWin == 2) {
        if (!canpick || busy)
            PortRoomWin = 0;
        else
            PortRoomStagesWin(&o, owner, votes, n, vw, a);
    }
    (void)st;
}

static void PortOnlineLobbies(float cx, float cw, float a)
{
    int st = mplobby_state();

    if (st == MPLOBBY_IN)
        ;                               /* the room's own page (FE_Task_Online) */
    else if (st == MPLOBBY_LEAVING) {
        OnPanel(cx, 64.0f, cw, 212.0f, a, 1);
        PortOnlineEmpty(PortFrTx("SALIENDO DE LA SALA...", "LEAVING THE LOBBY..."), "", cx, 150.0f, cw, a);
    } else
        PortLobbyBrowser(cx, cw, a);
}

/* QUICK MATCH's page: FIND OPPONENT, or the search with its clock and
 * CANCEL; the right panel how it works */
static void PortOnlineQuick(float cx, float cw, float a)
{
    float lw = cw * 0.60f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f;
    int on = mpeos_state() == MPEOS_READY, st = mplobby_state();
    char line[96], l1[96], l2[96];

    OnPanel(cx, 64.0f, lw, 212.0f, a, 1);
    OnHeading(PortFrTx("PARTIDA R\xc3\x81PIDA", "QUICK MATCH"), -1, cx + 10.0f, 69.0f, lw - 20.0f, a);
    if (PortQuick != QM_IDLE) {
        int s = (int)(PortOnlineT - PortQuickSince);
        const char *what = PortQuick == QM_WAIT
            ? PortFrTx("ESPERANDO UN RIVAL...", "WAITING FOR AN OPPONENT...")
            : PortQuick == QM_JOIN || PortQuick == QM_SWITCH
            ? PortFrTx("ENTRANDO A LA PARTIDA...", "JOINING THE MATCH...")
            : PortFrTx("BUSCANDO RIVAL...", "LOOKING FOR AN OPPONENT...");
        OnStatus(what, OnGold, cx + lw * 0.5f - 72.0f, 120.0f, 220.0f, a, 1);
        snprintf(line, sizeof line, "%d:%02d", s / 60, s % 60);
        OnText(line, cx + lw * 0.5f, 146.0f, 1, 0.80f, 0.0f, OnWhite, a);
        OnText(PortFrTx("LA PELEA EMPIEZA SOLA AL LLEGAR EL RIVAL",
                        "THE FIGHT STARTS BY ITSELF WHEN THEY ARRIVE"),
               cx + lw * 0.5f, 186.0f, 1, 0.36f, lw - 24.0f, OnDim, a);
        if (OnButton(OB_QCANCEL, PortFrTx("CANCELAR", "CANCEL"), cx + lw * 0.5f - 80.0f, 238.0f, 160.0f,
                     26.0f, BT_NORMAL, a))
            PortQuickCancel();
    } else {
        PortOnlineEmpty(on ? PortFrTx("UN RIVAL CON TU MISMA VERSI\xc3\x93N", "AN OPPONENT ON YOUR VERSION")
                           : PortFrTx("SIN CONEXI\xc3\x93N A INTERNET", "NOT CONNECTED TO THE INTERNET"),
                        on ? PortFrTx("CON TUS MISMAS REGLAS, ESCENARIO AL AZAR",
                                      "WITH YOUR SAME RULES, A RANDOM STAGE")
                           : PortFrTx("ACTIVA EL JUEGO EN L\xc3\x8dNEA EN AJUSTES",
                                      "TURN ON ONLINE PLAY IN SETTINGS"),
                        cx, 150.0f, lw, a);
        if (OnButton(OB_QFIND, PortFrTx("BUSCAR RIVAL", "FIND OPPONENT"), cx + lw * 0.5f - 80.0f, 238.0f,
                     160.0f, 26.0f, on && st == MPLOBBY_NONE ? BT_MAIN : BT_OFF, a))
            PortQuickStart();
    }

    OnPanel(rx, 64.0f, rw, 212.0f, a, 0);
    OnHeading(PortFrTx("C\xc3\x93MO FUNCIONA", "HOW IT WORKS"), -1, rx + 10.0f, 69.0f, rw - 20.0f, a);
    OnText(PortFrTx("1. BUSCA UNA PARTIDA ABIERTA", "1. FINDS AN OPEN MATCH"), rx + 12.0f, 96.0f, 0, 0.40f,
           rw - 24.0f, OnDim, a);
    OnText(PortFrTx("2. SI NO HAY, ABRE UNA Y ESPERA", "2. NONE: OPENS ONE AND WAITS"), rx + 12.0f, 112.0f, 0,
           0.40f, rw - 24.0f, OnDim, a);
    OnText(PortFrTx("3. PELEA EN 5 SEGUNDOS", "3. FIGHT IN 5 SECONDS"), rx + 12.0f, 128.0f, 0, 0.40f,
           rw - 24.0f, OnDim, a);
    OnText(PortFrTx("DESPU\xc3\x89S: LISTO PARA LA REVANCHA", "AFTER: READY FOR A REMATCH"), rx + 12.0f,
           144.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
    OnRule(rx + 12.0f, 160.0f, rw - 24.0f, a);
    {
        int preset = PortQuickIsPreset(), idle = PortQuick == QM_IDLE && st == MPLOBBY_NONE;
        char t[ONLINE_RULES_TEXT], tag[16];
        snprintf(line, sizeof line, "%s%s", PortFrTx("REGLAS", "RULES"),
                 preset ? PortFrTx(" (POR DEFECTO)", " (DEFAULT)") : PortFrTx(" (TUYAS)", " (YOURS)"));
        OnText(line, rx + 12.0f, 166.0f, 0, 0.40f, rw - 24.0f, OnPale, a);
        PortQuickRules(t, sizeof t, tag, sizeof tag);
        PortLobbyRulesText(t, l1, sizeof l1, l2, sizeof l2);
        OnText(l1, rx + 12.0f, 179.0f, 0, 0.34f, rw - 24.0f, OnDim, a);
        OnText(l2, rx + 12.0f, 189.0f, 0, 0.34f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("SOLO TE EMPAREJA CON QUIEN USE LAS MISMAS",
                        "ONLY MATCHES PLAYERS WITH THE SAME ONES"),
               rx + 12.0f, 200.0f, 0, 0.30f, rw - 24.0f, OnDim, a);
        /* the rules window (debug_menu.c), and back to the preset */
        if (OnButton(OB_QRULES, PortFrTx("EDITAR REGLAS", "EDIT RULES"), rx + 10.0f, 216.0f,
                     rw * 0.58f - 12.0f, 20.0f, idle ? BT_NORMAL : BT_OFF, a))
            lobby_rules_open(&PortQuickDraft, PortQuickDraftDone);
        if (OnButton(OB_QDEFAULT, PortFrTx("POR DEFECTO", "DEFAULT"), rx + rw * 0.58f + 2.0f, 216.0f,
                     rw * 0.42f - 12.0f, 20.0f, idle && !preset ? BT_NORMAL : BT_OFF, a)) {
            rules_default(&PortQuickDraft);
            PortLobbySay(PortFrTx("REGLAS POR DEFECTO", "DEFAULT RULES"));
        }
    }
}

/* PARTY's page: you as the leader, the invites received, CREATE PARTY and
 * its rules; right, the friends with INVITE */
static void PortOnlineParty(float cx, float cw, float a)
{
    const struct profile *me = prof_get();
    float lw = cw * 0.55f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f, y;
    int on = mpeos_state() == MPEOS_READY, st = mplobby_state(), idle = on && st == MPLOBBY_NONE;
    int i, ninv, nf, pages, rows = 6;
    struct mplobby_invite inv[8];
    char fc[24][16], fn[24][32], line[96], l1[96], l2[96];

    OnPanel(cx, 64.0f, lw, 212.0f, a, 1);
    OnHeading(PortFrTx("GRUPO", "PARTY"), -1, cx + 10.0f, 69.0f, lw - 20.0f, a);
    {
        float dx, t = OnEnter(0, &dx);
        OnCard(OB_CARD0, "", me ? me->name : "", PortFrTx("L\xc3\x8d" "DER", "LEADER"), OnGold, 0,
               cx + 12.0f + dx, 92.0f, lw - 20.0f, 36.0f, 0.0f, a * t);
    }
    y = 134.0f;
    ninv = mplobby_invites(inv, 8);
    if (ninv > 2)
        ninv = 2;
    for (i = 0; i < ninv; i++, y += 25.0f) {    /* an invite received: JOIN, X */
        static const float g0[4] = { 0.55f, 0.40f, 0.10f, 0.45f }, g1[4] = { 0.20f, 0.12f, 0.03f, 0.25f };
        OnVGrad(cx + 8.0f, y, lw - 16.0f, 23.0f, g0, g1, a);
        OnFrame(cx + 8.0f, y, lw - 16.0f, 23.0f, 0.8f, 1.0f, 0.70f, 0.25f, a);
        snprintf(line, sizeof line, PortFrTx("%s TE INVITA", "%s INVITES YOU"), OnName(inv[i].from));
        OnText(line, cx + 13.0f, y + 2.0f, 0, 0.46f, lw - 120.0f, OnWhite, a);
        OnText(OnName(inv[i].name), cx + 13.0f, y + 13.0f, 0, 0.32f, lw - 120.0f, OnAmber, a);
        if (OnButton(OB_PJOIN0 + i, PortFrTx("ENTRAR", "JOIN"), cx + lw - 100.0f, y + 3.0f, 60.0f, 17.0f,
                     idle ? BT_MAIN : BT_OFF, a)) {
            PortLobbyMe();
            if (mplobby_accept_invite(i))
                PortLobbySay(PortFrTx("ENTRANDO AL GRUPO...", "JOINING THE PARTY..."));
        }
        if (OnButton(OB_PNO0 + i, "X", cx + lw - 36.0f, y + 3.0f, 22.0f, 17.0f, BT_NORMAL, a))
            mplobby_drop_invite(i);
    }
    if (!ninv)
        OnText(PortFrTx("T\xc3\x9a ELIGES QUI\xc3\x89N PELEA; LOS DEM\xc3\x81S MIRAN Y ESPERAN",
                        "YOU PICK WHO FIGHTS; THE OTHERS WATCH AND WAIT"),
               cx + lw * 0.5f, 140.0f, 1, 0.34f, lw - 24.0f, OnDim, a);
    /* the rules: the preset or the leader's */
    snprintf(line, sizeof line, "%s%s", PortFrTx("REGLAS", "RULES"),
             PortPartyIsPreset() ? PortFrTx(" (POR DEFECTO)", " (DEFAULT)") : PortFrTx(" (TUYAS)", " (YOURS)"));
    OnText(line, cx + 12.0f, 188.0f, 0, 0.38f, lw * 0.5f, OnPale, a);
    {
        char t[ONLINE_RULES_TEXT];
        rules_encode(PortPartyRules(), t, sizeof t);
        PortLobbyRulesText(t, l1, sizeof l1, l2, sizeof l2);
    }
    OnText(l1, cx + 12.0f, 200.0f, 0, 0.32f, lw - 24.0f, OnDim, a);
    OnText(l2, cx + 12.0f, 209.0f, 0, 0.32f, lw - 24.0f, OnDim, a);
    if (OnButton(OB_PRULES, PortFrTx("EDITAR", "EDIT"), cx + lw - 132.0f, 186.0f, 60.0f, 14.0f,
                 st == MPLOBBY_NONE ? BT_NORMAL : BT_OFF, a))
        lobby_rules_open(PortPartyRules(), PortPartyDraftDone);
    if (OnButton(OB_PDEFAULT, PortFrTx("POR DEFECTO", "DEFAULT"), cx + lw - 70.0f, 186.0f, 60.0f, 14.0f,
                 st == MPLOBBY_NONE && !PortPartyIsPreset() ? BT_NORMAL : BT_OFF, a))
        rules_default(PortPartyRules());
    if (OnButton(OB_PCREATE, st == MPLOBBY_CREATING ? PortFrTx("CREANDO...", "CREATING...")
                                                    : PortFrTx("CREAR GRUPO", "CREATE PARTY"),
                 cx + lw * 0.5f - 80.0f, 238.0f, 160.0f, 26.0f, idle ? BT_MAIN : BT_OFF, a))
        PortPartyCreate();

    /* the friends, INVITE each */
    OnPanel(rx, 64.0f, rw, 212.0f, a, 0);
    OnHeading(PortFrTx("AMIGOS", "FRIENDS"), -1, rx + 10.0f, 69.0f, rw - 20.0f, a);
    nf = PortOnlineList(FK_FRIEND, fc, fn, 24);
    pages = (nf + rows - 1) / rows;
    if (PortPartyPage >= pages)
        PortPartyPage = pages ? pages - 1 : 0;
    if (pages > 1) {
        snprintf(line, sizeof line, "%d/%d", PortPartyPage + 1, pages);
        if (OnButton(OB_PUP, "<", rx + rw - 74.0f, 88.0f, 18.0f, 15.0f, PortPartyPage > 0 ? BT_NORMAL : BT_OFF, a))
            PortPartyPage--;
        OnText(line, rx + rw - 42.0f, 89.0f, 1, 0.38f, 28.0f, OnDim, a);
        if (OnButton(OB_PDOWN, ">", rx + rw - 28.0f, 88.0f, 18.0f, 15.0f,
                     PortPartyPage < pages - 1 ? BT_NORMAL : BT_OFF, a))
            PortPartyPage++;
    }
    if (!nf)
        PortOnlineEmpty(PortFrTx("SIN AMIGOS A\xc3\x9aN", "NO FRIENDS YET"),
                        PortFrTx("A\xc3\x91\xc3\x81" "DELOS EN PERFIL > AMIGOS", "ADD THEM IN PROFILE > FRIENDS"),
                        rx, 150.0f, rw, a);
    for (i = 0; i < rows && PortPartyPage * rows + i < nf; i++) {
        int k = PortPartyPage * rows + i, q, queued = 0;
        float yy = 108.0f + 22.0f * (float)i;
        for (q = 0; q < PortPartyQueued; q++)
            if (!strcmp(PortPartyQueue[q], fc[k]))
                queued = 1;
        OnText(OnName(fn[k]), rx + 12.0f, yy + 2.0f, 0, 0.40f, rw - 96.0f, OnWhite, a);
        OnText(fc[k], rx + 12.0f, yy + 11.0f, 0, 0.28f, rw - 96.0f, OnDim, a);
        if (OnButton(OB_PINV0 + i, queued ? PortFrTx("EN COLA", "QUEUED") : PortFrTx("INVITAR", "INVITE"),
                     rx + rw - 78.0f, yy + 2.0f, 66.0f, 16.0f, on && !queued && st != MPLOBBY_LEAVING
                     ? BT_NORMAL : BT_OFF, a)) {
            PortPartyInvite(fc[k]);
            snprintf(line, sizeof line, PortFrTx("INVITANDO A %s", "INVITING %s"), OnName(fn[k]));
            PortLobbySay(line);
        }
    }
    OnText(PortFrTx("DEBEN TENER ABIERTA SU PANTALLA EN L\xc3\x8dNEA", "THEIR ONLINE SCREEN MUST BE OPEN"),
           rx + rw * 0.5f, 258.0f, 1, 0.28f, rw - 20.0f, OnDim, a);
}

/* KING OF THE HILL's page: the hills open (JOIN), CREATE HILL, its rules and
 * MAX STREAK; right, how it works and this player's crowns */
static void PortOnlineKoth(float cx, float cw, float a)
{
    const struct prof_record *rec = prof_rec();
    float lw = cw * 0.58f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f, y;
    int on = mpeos_state() == MPEOS_READY, st = mplobby_state(), idle = on && st == MPLOBBY_NONE, i;
    char line[112], l1[96], l2[96];

    if (PortKothSearching) {
        int r = mplobby_results(PortKothRes, 6);
        if (r >= 0) {
            PortKothResN = r;
            PortKothSearching = 0;
        } else if (PortOnlineT - PortKothSearchAt > 10.0f)
            PortKothSearching = 0;
    } else if (idle && (PortKothResN < 0 || PortOnlineT - PortKothSearchAt > 8.0f))
        PortKothSearch();               /* the list kept fresh while the page is open */

    OnPanel(cx, 64.0f, lw, 212.0f, a, 1);
    OnHeading(PortFrTx("REY DE LA COLINA", "KING OF THE HILL"), PortKothResN > 0 ? PortKothResN : -1,
              cx + 10.0f, 69.0f, lw - 20.0f, a);
    y = 92.0f;
    if (!on)
        PortOnlineEmpty(PortFrTx("SIN CONEXI\xc3\x93N A INTERNET", "NOT CONNECTED TO THE INTERNET"),
                        PortFrTx("ACTIVA EL JUEGO EN L\xc3\x8dNEA EN AJUSTES", "TURN ON ONLINE PLAY IN SETTINGS"),
                        cx, 140.0f, lw, a);
    else if (PortKothResN <= 0)
        PortOnlineEmpty(PortKothResN < 0 || PortKothSearching ? PortFrTx("BUSCANDO COLINAS...", "LOOKING FOR HILLS...")
                                                              : PortFrTx("NO HAY COLINAS ABIERTAS", "NO HILLS OPEN"),
                        PortFrTx("CREA LA TUYA Y S\xc3\x89 EL PRIMER REY", "MAKE YOURS AND BE THE FIRST KING"),
                        cx, 140.0f, lw, a);
    for (i = 0; i < PortKothResN && i < 5; i++, y += 25.0f) {
        static const float g0[4] = { 0.45f, 0.32f, 0.08f, 0.40f }, g1[4] = { 0.16f, 0.10f, 0.03f, 0.22f };
        const struct mplobby_info *h = &PortKothRes[i];
        OnVGrad(cx + 8.0f, y, lw - 16.0f, 23.0f, g0, g1, a);
        OnFrame(cx + 8.0f, y, lw - 16.0f, 23.0f, 0.8f, 0.9f, 0.62f, 0.22f, a);
        OnText(OnName(h->name), cx + 13.0f, y + 2.0f, 0, 0.44f, lw - 120.0f, OnWhite, a);
        PortLobbyRulesText(h->rules, l1, sizeof l1, l2, sizeof l2);
        snprintf(line, sizeof line, "%d/%d  %s", h->members, h->max_members, l1);
        OnText(line, cx + 13.0f, y + 13.0f, 0, 0.30f, lw - 120.0f, OnAmber, a);
        if (OnButton(OB_KJOIN0 + i, PortFrTx("ENTRAR", "JOIN"), cx + lw - 78.0f, y + 3.0f, 64.0f, 17.0f,
                     idle && h->members < h->max_members ? BT_MAIN : BT_OFF, a))
            PortKothJoin(i);
    }
    if (OnButton(OB_KFIND, PortFrTx("ACTUALIZAR", "REFRESH"), cx + 12.0f, 244.0f, 90.0f, 22.0f,
                 idle && !PortKothSearching ? BT_NORMAL : BT_OFF, a))
        PortKothSearch();
    if (OnButton(OB_KCREATE, st == MPLOBBY_CREATING ? PortFrTx("CREANDO...", "CREATING...")
                                                   : PortFrTx("CREAR COLINA", "CREATE HILL"),
                 cx + lw - 172.0f, 240.0f, 160.0f, 26.0f, idle ? BT_MAIN : BT_OFF, a))
        PortKothCreate();

    OnPanel(rx, 64.0f, rw, 212.0f, a, 0);
    OnHeading(PortFrTx("C\xc3\x93MO FUNCIONA", "HOW IT WORKS"), -1, rx + 10.0f, 69.0f, rw - 20.0f, a);
    OnText(PortFrTx("EL QUE GANA SE QUEDA: ES EL REY", "THE WINNER STAYS: THE KING"), rx + 12.0f, 92.0f, 0, 0.36f,
           rw - 24.0f, OnDim, a);
    OnText(PortFrTx("EL QUE PIERDE VA AL FINAL DE LA FILA", "THE LOSER GOES TO THE BACK"), rx + 12.0f, 105.0f, 0,
           0.36f, rw - 24.0f, OnDim, a);
    OnText(PortFrTx("LOS QUE MIRAN DAN RESPETO (1 A 5)", "WATCHERS GIVE RESPECT (1 TO 5)"), rx + 12.0f, 118.0f, 0,
           0.36f, rw - 24.0f, OnDim, a);
    OnRule(rx + 12.0f, 133.0f, rw - 24.0f, a);
    snprintf(line, sizeof line, "%s%s", PortFrTx("REGLAS", "RULES"),
             PortKothIsPreset() ? PortFrTx(" (POR DEFECTO)", " (DEFAULT)") : PortFrTx(" (TUYAS)", " (YOURS)"));
    OnText(line, rx + 12.0f, 138.0f, 0, 0.38f, rw - 24.0f, OnPale, a);
    {
        char t[ONLINE_RULES_TEXT];
        rules_encode(PortKothRules(), t, sizeof t);
        PortLobbyRulesText(t, l1, sizeof l1, l2, sizeof l2);
    }
    OnText(l1, rx + 12.0f, 150.0f, 0, 0.30f, rw - 24.0f, OnDim, a);
    OnText(l2, rx + 12.0f, 159.0f, 0, 0.30f, rw - 24.0f, OnDim, a);
    if (OnButton(OB_KRULES, PortFrTx("EDITAR", "EDIT"), rx + 10.0f, 172.0f, rw * 0.5f - 13.0f, 16.0f,
                 st == MPLOBBY_NONE ? BT_NORMAL : BT_OFF, a))
        lobby_rules_open(PortKothRules(), PortKothDraftDone);
    if (OnButton(OB_KDEFAULT, PortFrTx("POR DEFECTO", "DEFAULT"), rx + rw * 0.5f + 3.0f, 172.0f, rw * 0.5f - 13.0f,
                 16.0f, st == MPLOBBY_NONE && !PortKothIsPreset() ? BT_NORMAL : BT_OFF, a))
        rules_default(PortKothRules());
    snprintf(line, sizeof line, PortFrTx("RACHA M\xc3\x81XIMA: %s", "MAX STREAK: %s"),
             PortKothStreak ? (PortKothStreak == 3 ? "3" : PortKothStreak == 5 ? "5" : "10")
                            : PortFrTx("SIN L\xc3\x8dMITE", "NO LIMIT"));
    if (OnButton(OB_KSTREAK, line, rx + 10.0f, 192.0f, rw - 20.0f, 16.0f, st == MPLOBBY_NONE ? BT_NORMAL : BT_OFF, a))
        PortKothStreak = PortKothStreak == 0 ? 3 : PortKothStreak == 3 ? 5 : PortKothStreak == 5 ? 10 : 0;
    OnRule(rx + 12.0f, 214.0f, rw - 24.0f, a);
    OnText(PortFrTx("TU REINADO", "YOUR REIGN"), rx + 12.0f, 219.0f, 0, 0.38f, rw - 24.0f, OnPale, a);
    snprintf(line, sizeof line, PortFrTx("CORONAS %d   MEJOR RACHA %d", "CROWNS %d   BEST REIGN %d"),
             rec->koth_crowns, rec->koth_best);
    OnText(line, rx + 12.0f, 232.0f, 0, 0.34f, rw - 24.0f, OnGold, a);
    snprintf(line, sizeof line, PortFrTx("VICTORIAS %d   RESPETO %d", "WINS %d   RESPECT %d"), rec->koth_wins,
             rec->koth_respect);
    OnText(line, rx + 12.0f, 245.0f, 0, 0.34f, rw - 24.0f, OnGold, a);
}

/* PROFILE > MY RECORD: the counts, KING OF THE HILL's, the message; right,
 * the last matches */
static char PortRecMsg[PROF_MSG_MAX * 4 + 1];
static int  PortRecMsgOn;

static const char *PortRecKind(int k)
{
    switch (k) {
    case PM_QUICK: return PortFrTx("R\xc3\x81PIDA", "QUICK");
    case PM_PARTY: return PortFrTx("GRUPO", "PARTY");
    case PM_KOTH:  return PortFrTx("COLINA", "HILL");
    default:       return PortFrTx("SALA", "LOBBY");
    }
}

static void PortOnlineRecord(float cx, float cw, float y0, float a)
{
    const struct prof_record *r = prof_rec();
    float lw = cw * 0.46f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f, y = y0 + 22.0f;
    char line[128];
    int i, pct = r->fights ? (r->wins * 100 + r->fights / 2) / r->fights : 0;

    if (!PortRecMsgOn) {
        snprintf(PortRecMsg, sizeof PortRecMsg, "%s", r->msg);
        PortRecMsgOn = 1;
    }
    OnPanel(cx, y0, lw, 276.0f - y0, a, 1);
    OnHeading(PortFrTx("MI R\xc3\x89" "CORD", "MY RECORD"), -1, cx + 10.0f, y0 + 4.0f, lw - 20.0f, a);
#define REC_ROW(es, en, fmt, ...)                                                          \
    do {                                                                                   \
        OnText(PortFrTx(es, en), cx + 12.0f, y, 0, 0.36f, lw * 0.55f, OnPale, a);        \
        snprintf(line, sizeof line, fmt, __VA_ARGS__);                                     \
        OnText(line, cx + lw - 12.0f, y, 2, 0.38f, lw * 0.4f, OnWhite, a);                \
        y += 12.0f;                                                                        \
    } while (0)
    REC_ROW("PELEAS EN L\xc3\x8dNEA", "ONLINE FIGHTS", "%d", r->fights);
    REC_ROW("GANADAS", "WON", "%d (%d%%)", r->wins, pct);
    REC_ROW("PERDIDAS", "LOST", "%d", r->losses);
    REC_ROW("EMPATES", "DRAWN", "%d", r->draws);
    REC_ROW("RACHA ACTUAL", "CURRENT STREAK", "%d", r->streak);
    REC_ROW("MEJOR RACHA", "BEST STREAK", "%d", r->best_streak);
    OnRule(cx + 12.0f, y + 1.0f, lw - 24.0f, a);
    y += 5.0f;
    OnText(PortFrTx("REY DE LA COLINA", "KING OF THE HILL"), cx + 12.0f, y, 0, 0.38f, lw - 24.0f, OnAmber, a);
    y += 12.0f;
    REC_ROW("CORONAS", "CROWNS", "%d", r->koth_crowns);
    REC_ROW("REINADO M\xc3\x81S LARGO", "LONGEST REIGN", "%d", r->koth_best);
    REC_ROW("RESPETO", "RESPECT", "%d", r->koth_respect);
    snprintf(line, sizeof line, PortFrTx("SALAS %d  R\xc3\x81PIDA %d  GRUPO %d  COLINA %d",
                                         "LOBBY %d  QUICK %d  PARTY %d  HILL %d"),
             r->kind_fights[PM_LOBBY], r->kind_fights[PM_QUICK], r->kind_fights[PM_PARTY], r->kind_fights[PM_KOTH]);
    OnText(line, cx + lw * 0.5f, y + 1.0f, 1, 0.28f, lw - 20.0f, OnDim, a);
#undef REC_ROW
    /* the message: shown with the player's banner in the lobbies */
    OnText(PortFrTx("TU MENSAJE (OPCIONAL)", "YOUR MESSAGE (OPTIONAL)"), cx + 12.0f, 232.0f, 0, 0.34f, lw - 24.0f,
           OnPale, a);
    {
        int r2 = OnTextBox(OB_RMSG, PortRecMsg, PROF_MSG_MAX, TB_NAME, cx + 10.0f, 244.0f, lw - 76.0f, 22.0f,
                           PortFrTx("ESCRIBE ALGO", "SAY SOMETHING"), a);
        int changed = strcmp(PortRecMsg, r->msg) != 0;
        if (OnButton(OB_RSAVE, PortFrTx("GUARDAR", "SAVE"), cx + lw - 62.0f, 244.0f, 52.0f, 22.0f,
                     changed ? BT_MAIN : BT_OFF, a) || (r2 == 2 && changed)) {
            prof_rec_set_msg(PortRecMsg);
            mplobby_set_msg(prof_rec()->msg);
            PortLobbySay(PortFrTx("MENSAJE GUARDADO", "MESSAGE SAVED"));
        }
    }

    OnPanel(rx, y0, rw, 276.0f - y0, a, 0);
    OnHeading(PortFrTx("\xc3\x9aLTIMAS PARTIDAS", "LAST MATCHES"), r->n ? r->n : -1, rx + 10.0f, y0 + 4.0f,
              rw - 20.0f, a);
    if (!r->n)
        PortOnlineEmpty(PortFrTx("A\xc3\x9aN NO HAS PELEADO EN L\xc3\x8dNEA", "NO ONLINE FIGHTS YET"),
                        PortFrTx("TUS PELEAS APARECEN AQU\xc3\x8d", "YOUR FIGHTS SHOW HERE"), rx, y0 + 70.0f, rw, a);
    for (i = 0; i < r->n && i < PROF_RECENT; i++) {
        const struct prof_match *mt = &r->recent[i];
        float yy = y0 + 24.0f + 16.0f * (float)i;
        long ago = (long)((long long)time(NULL) - mt->when);
        const float *rc = mt->res == 'W' ? OnGreen : mt->res == 'L' ? OnRed : OnDim;
        char when[24], who[96];
        if (ago < 3600)
            snprintf(when, sizeof when, PortFrTx("HACE %ld MIN", "%ld MIN AGO"), ago / 60);
        else if (ago < 86400)
            snprintf(when, sizeof when, PortFrTx("HACE %ld H", "%ld H AGO"), ago / 3600);
        else
            snprintf(when, sizeof when, PortFrTx("HACE %ld D", "%ld D AGO"), ago / 86400);
        OnText(mt->res == 'W' ? PortFrTx("G", "W") : mt->res == 'L' ? PortFrTx("P", "L") : PortFrTx("E", "D"),
               rx + 14.0f, yy, 1, 0.46f, 14.0f, rc, a);
        snprintf(who, sizeof who, "%s%s", OnName(mt->opp), mt->team == ONLINE_MODE_TAG ? "  TAG"
                                                           : mt->team == ONLINE_MODE_SIMUL ? "  SIMUL" : "");
        OnText(who, rx + 26.0f, yy, 0, 0.38f, rw * 0.42f, OnWhite, a);
        if (mt->mine >= 0 && mt->mine < 26 && mt->theirs >= 0 && mt->theirs < 26) {
            snprintf(line, sizeof line, "%s VS %s", CharacterNames[mt->mine], CharacterNames[mt->theirs]);
            OnText(line, rx + 26.0f + rw * 0.42f, yy + 1.0f, 0, 0.28f, rw * 0.30f, OnPale, a);
        }
        snprintf(line, sizeof line, "%s  %s", PortRecKind(mt->kind), when);
        OnText(line, rx + rw - 10.0f, yy + 1.0f, 2, 0.26f, rw * 0.22f, OnDim, a);
    }
}

/* the room's SCOREBOARD (a hill's): everyone's numbers, the king first */
static void PortKothScoresWin(const struct mplobby_member *m, int n, const lq_line *l, float vw, float a)
{
    float w = 380.0f, h = 70.0f + 18.0f * (float)n, x = (vw - w) * 0.5f, y = (320.0f - h) * 0.5f;
    int order[MPLOBBY_MAX_MEMBERS], i, j, king = PortKothKing(m, n, l);
    char line[96];

    if (h > 290.0f)
        h = 290.0f;
    for (i = 0; i < n; i++)
        order[i] = i;
    for (i = 0; i < n; i++)             /* by wins, the king on top */
        for (j = i + 1; j < n; j++) {
            int wi, wj;
            PortKothParse(&m[order[i]], NULL, NULL, NULL, NULL, &wi);
            PortKothParse(&m[order[j]], NULL, NULL, NULL, NULL, &wj);
            if ((order[j] == king && order[i] != king) || (order[i] != king && wj > wi)) {
                int t = order[i];
                order[i] = order[j];
                order[j] = t;
            }
        }
    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.55f);
    OnShadow(x, y, w, h, a);
    OnPanel(x, y, w, h, a, 1);
    OnHeading(PortFrTx("MARCADOR DE LA COLINA", "THE HILL'S SCOREBOARD"), -1, x + 10.0f, y + 5.0f, w - 20.0f, a);
    OnText(PortFrTx("GAN.", "WON"), x + w - 182.0f, y + 26.0f, 1, 0.30f, 40.0f, OnAmber, a);
    OnText(PortFrTx("RACHA", "STREAK"), x + w - 140.0f, y + 26.0f, 1, 0.30f, 44.0f, OnAmber, a);
    OnText(PortFrTx("MEJOR", "BEST"), x + w - 96.0f, y + 26.0f, 1, 0.30f, 40.0f, OnAmber, a);
    OnText(PortFrTx("CORONAS", "CROWNS"), x + w - 56.0f, y + 26.0f, 1, 0.30f, 44.0f, OnAmber, a);
    OnText(PortFrTx("RESP.", "RESP."), x + w - 18.0f, y + 26.0f, 1, 0.30f, 30.0f, OnAmber, a);
    for (i = 0; i < n && y + 40.0f + 18.0f * (float)i < y + h - 30.0f; i++) {
        const struct mplobby_member *p = &m[order[i]];
        float yy = y + 40.0f + 18.0f * (float)i;
        int s, b, c, r, wv;
        PortKothParse(p, &s, &b, &c, &r, &wv);
        if (order[i] == king)
            OnText(PortFrTx("REY", "KING"), x + 14.0f, yy, 0, 0.32f, 30.0f, OnGold, a);
        OnText(OnName(p->name), x + 44.0f, yy, 0, 0.38f, w - 250.0f, order[i] == king ? OnGold : OnWhite, a);
        if (p->msg[0]) {
            snprintf(line, sizeof line, "\"%s\"", p->msg);
            OnText(line, x + 44.0f, yy + 9.0f, 0, 0.24f, w - 250.0f, OnDim, a);
        }
#define SC_COL(v, cxo) do { snprintf(line, sizeof line, "%d", v); \
        OnText(line, x + w - (cxo), yy, 1, 0.38f, 40.0f, OnWhite, a); } while (0)
        SC_COL(wv, 182.0f);
        SC_COL(s, 140.0f);
        SC_COL(b, 96.0f);
        SC_COL(c, 56.0f);
        SC_COL(r, 18.0f);
#undef SC_COL
    }
    if (OnButton(OB_KSCLOSE, PortFrTx("CERRAR", "CLOSE"), x + w * 0.5f - 50.0f, y + h - 28.0f, 100.0f, 20.0f,
                 BT_NORMAL, a))
        PortRoomWin = 0;
}

/* RESPECT: the fight watched, rated 1 to 5 (both fighters get the points) */
static void PortKothRespectWin(float vw, float a)
{
    float w = 280.0f, h = 92.0f, x = (vw - w) * 0.5f, y = 104.0f, bw = (w - 36.0f) / 5.0f;
    int i, left = (int)(PortKothRateUntil - PortOnlineT) + 1;
    char line[64];

    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.45f);
    OnShadow(x, y, w, h, a);
    OnPanel(x, y, w, h, a, 1);
    OnHeading(PortFrTx("RESPETO", "RESPECT"), -1, x + 10.0f, y + 5.0f, w - 20.0f, a);
    snprintf(line, sizeof line, PortFrTx("\xc2\xbf" "QU\xc3\x89 TAL ESTUVO LA PELEA? (%d)", "HOW GOOD WAS THAT FIGHT? (%d)"),
             left > 0 ? left : 0);
    OnText(line, x + w * 0.5f, y + 30.0f, 1, 0.40f, w - 20.0f, OnWhite, a);
    for (i = 0; i < 5; i++) {
        char t[4];
        snprintf(t, sizeof t, "%d", i + 1);
        if (OnButton(OB_KRESP0 + i, t, x + 12.0f + (bw + 3.0f) * (float)i, y + 50.0f, bw, 24.0f,
                     i == 4 ? BT_MAIN : BT_NORMAL, a))
            PortKothRate(i + 1);
    }
}

static void PortOnlineLater(int section, float cx, float cw, float a)
{
    const struct profile *me = prof_get();
    float lw = cw * 0.60f, rx = cx + lw + 8.0f, rw = cw - lw - 8.0f;
    const char *title, *what, *how, *act;

    switch (section) {
    case OS_LOBBIES:
        title = PortFrTx("SALAS", "LOBBIES");
        what = PortFrTx("TODAV\xc3\x8d" "A NO HAY SALAS", "NO LOBBIES YET");
        how = PortFrTx("LLEGAN EN LA ETAPA 4: SALAS DE EPIC ONLINE SERVICES",
                       "THEY COME IN STAGE 4: EPIC ONLINE SERVICES LOBBIES");
        act = PortFrTx("CREAR SALA", "CREATE LOBBY");
        break;
    case OS_QUICK:
        title = PortFrTx("PARTIDA R\xc3\x81PIDA", "QUICK MATCH");
        what = PortFrTx("B\xc3\x9aSQUEDA NO DISPONIBLE A\xc3\x9aN", "SEARCH NOT AVAILABLE YET");
        how = PortFrTx("LLEGA EN LA ETAPA 7: UN RIVAL CON TU MISMA VERSI\xc3\x93N",
                       "COMES IN STAGE 7: AN OPPONENT ON YOUR VERSION");
        act = PortFrTx("BUSCAR RIVAL", "FIND OPPONENT");
        break;
    default:
        title = PortFrTx("GRUPO", "PARTY");
        what = PortFrTx("TU GRUPO: SOLO T\xc3\x9a", "YOUR PARTY: JUST YOU");
        how = PortFrTx("LLEGA EN LA ETAPA 7: AMIGOS JUNTOS, APARTE DE LAS SALAS",
                       "COMES IN STAGE 7: FRIENDS TOGETHER, APART FROM LOBBIES");
        act = PortFrTx("INVITAR AL GRUPO", "INVITE TO PARTY");
        break;
    }
    OnPanel(cx, 64.0f, lw, 212.0f, a, 1);
    OnHeading(title, -1, cx + 10.0f, 69.0f, lw - 20.0f, a);
    if (section == OS_PARTY) {
        float dx, t = OnEnter(0, &dx);
        OnCard(OB_CARD0, "", me ? me->name : "", PortFrTx("L\xc3\x8d" "DER", "LEADER"), OnGold, 0,
               cx + 12.0f + dx, 104.0f, lw - 20.0f, 40.0f, 0.0f, a * t);
        PortOnlineEmpty(what, how, cx, 170.0f, lw, a);
    } else
        PortOnlineEmpty(what, how, cx, 150.0f, lw, a);
    OnButton(OB_SOON, act, cx + lw * 0.5f - 80.0f, 238.0f, 160.0f, 26.0f, BT_OFF, a);

    OnPanel(rx, 64.0f, rw, 212.0f, a, 0);
    OnHeading(PortFrTx("PR\xc3\x93XIMAMENTE", "COMING SOON"), -1, rx + 10.0f, 69.0f, rw - 20.0f, a);
    if (section == OS_LOBBIES) {
        OnText(PortFrTx("REGLAS DE LA SALA", "LOBBY RULES"), rx + 12.0f, 96.0f, 0, 0.48f, rw - 24.0f, OnPale, a);
        OnText(PortFrTx("AL MEJOR DE 1 / 3 / 5", "BEST OF 1 / 3 / 5"), rx + 12.0f, 116.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("TIEMPO DEL ASALTO", "ROUND TIME"), rx + 12.0f, 132.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText("KOMBO SLIDE", rx + 12.0f, 148.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("MODOS ESPECIALES (KODES VS)", "SPECIAL MODES (VS KODES)"), rx + 12.0f, 164.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("VENTAJA DEL ANFITRI\xc3\x93N", "HOST ADVANTAGE"), rx + 12.0f, 180.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
    } else if (section == OS_QUICK) {
        OnText(PortFrTx("EMPAREJAMIENTO", "MATCHMAKING"), rx + 12.0f, 96.0f, 0, 0.48f, rw - 24.0f, OnPale, a);
        OnText(PortFrTx("MISMA VERSI\xc3\x93N DEL JUEGO", "SAME GAME VERSION"), rx + 12.0f, 116.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("TIEMPO DE B\xc3\x9aSQUEDA", "SEARCH TIME"), rx + 12.0f, 132.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("CANCELAR EN CUALQUIER MOMENTO", "CANCEL AT ANY TIME"), rx + 12.0f, 148.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
    } else {
        OnText(PortFrTx("EL GRUPO", "THE PARTY"), rx + 12.0f, 96.0f, 0, 0.48f, rw - 24.0f, OnPale, a);
        OnText(PortFrTx("UN L\xc3\x8d" "DER Y SUS AMIGOS", "A LEADER AND THEIR FRIENDS"), rx + 12.0f, 116.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
        OnText(PortFrTx("ENTRAR JUNTOS A UNA SALA", "JOIN A LOBBY TOGETHER"), rx + 12.0f, 132.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
    }
    /* the fight modes on Mary's roadmap, under every section */
    OnRule(rx + 12.0f, 199.0f, rw - 24.0f, a);
    OnText(PortFrTx("MODOS NUEVOS", "NEW FIGHT MODES"), rx + 12.0f, 205.0f, 0, 0.48f, rw - 24.0f, OnPale, a);
    OnText("TAG TEAM", rx + 12.0f, 223.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
    OnText("SIMUL", rx + 12.0f, 239.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
    OnText("KING OF THE HILL", rx + 12.0f, 255.0f, 0, 0.40f, rw - 24.0f, OnDim, a);
}


/* ---------------------------------------------------------- the screen */

/* The stage behind each section (Mary: more than the one picture, darkened):
 * the game's own select-screen sheets, CS_BG..CS_BG4 (960x640 on a 1024
 * sheet). HOME keeps the Graveyard the screen always had; changing section
 * crossfades. Loaded on entering the screen, freed on leaving it. */
static void *PortOnlineBG[OS_N];
static int   PortOnlineBGWas = -1;      /* the section shown before, fading out */
static float PortOnlineBGFade = 1.0f;

static void PortOnlineBGLoad(void)
{
    static const char *const file[OS_N] = { NULL, "CS_BG2.PNG", "CS_BG.PNG", "CS_BG1.PNG", "CS_BG4.PNG" };
    int i;
    for (i = 0; i < OS_N; i++)
        if (file[i] && !PortOnlineBG[i])
            PortOnlineBG[i] = limeLoadTexture(file[i], 0, 0);
}

static void PortOnlineBGFree(void)
{
    int i;
    for (i = 0; i < OS_N; i++)
        if (PortOnlineBG[i]) {
            limeDeleteTexture(PortOnlineBG[i]);
            PortOnlineBG[i] = NULL;
        }
}

static void *PortOnlineBGTex(int section)
{
    void *t = section >= 0 && section < OS_N ? PortOnlineBG[section] : NULL;
    if (!t)                             /* HOME, or a sheet that did not load */
        t = (&SelectBGTexture)[BGRandomised] ? (&SelectBGTexture)[BGRandomised] : *FEBackground;
    return t;
}

static void PortOnlineBackdrop(void)
{
    float c[4] = { col[0], col[1], col[2], 1.0f };

    if (PortOnlineBGWas != PortOnlineSection) {
        if (PortOnlineBGFade >= 1.0f || PortOnlineBGWas < 0)
            PortOnlineBGFade = PortOnlineBGWas < 0 ? 1.0f : 0.0f;
    }
    PortOnlineBGFade += 0.06f / limeFPSScaleFactor;
    if (PortOnlineBGFade >= 1.0f) {
        PortOnlineBGFade = 1.0f;
        PortOnlineBGWas = PortOnlineSection;
    }
    if (PortOnlineBGFade < 1.0f && PortOnlineBGWas >= 0)
        limeDrawSprite((TEXTURE *)PortOnlineBGTex(PortOnlineBGWas), 0.0f, 0.0f,
                       (float)limeScreenWidth, (float)limeScreenHeight, 0.0f, 0.0f, 0.9375f, 0.625f, col);
    c[3] = PortOnlineBGWas < 0 ? 1.0f : PortOnlineBGFade;
    limeDrawSprite((TEXTURE *)PortOnlineBGTex(PortOnlineSection), 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight, 0.0f, 0.0f, 0.9375f, 0.625f, c);
}

void FE_Task_Online(void)
{
    static const char *const tab_en[OS_N] = { "HOME", "PROFILE", "LOBBIES", "QUICK MATCH", "PARTY",
                                              "KING OF THE HILL" };
    static const char *const tab_es[OS_N] = { "INICIO", "PERFIL", "SALAS",
                                              "PARTIDA R\xc3\x81PIDA", "GRUPO",
                                              "REY DE LA COLINA" };
    static float tab_lit[OS_N];
    static int was_section = -1, was_sub = -1;
    const char *status = NULL;
    long back;
    int searching = mpnet_status() == MPNET_SEARCHING;
    int i, nfr, nin, ninv, fin = 0, finv = 0, st, players = mpeos_players(), in_room;
    float vw = OnVW(), cw, cx, a, tw;

    {
        /* BACK pops this screen deferred: it is drawn a few frames more on
         * the way out, and opening the session again there left it open
         * after leaving -- the settings menu (Esc), AUDIO and VIDEO
         * SETTINGS then stayed refused (Mary). A frame missed means the
         * screen was entered again. */
        static unsigned last_tick;
        if (PortTick - last_tick > 3) {
            PortOnlineLeaving = 0;
            PortDraftOn = 0;            /* a new visit edits a new draft */
            PortOnlineBGLoad();
            PortOnlineBGWas = -1;
            PortGradOpen = 0;
            PortGallery = 0;
            PortOnlineEdit = 0;
        }
        last_tick = PortTick;
    }
    if (!mpnet_session_exists() && !PortOnlineLeaving)  /* back here after a disconnection */
        startMP();
    {
        /* a test aid: UMK3_ONLINE_FIND=<code> presses FIND MATCH with that
         * code once, for two games driven by script */
        static int asked;
        const char *e = getenv("UMK3_ONLINE_FIND");
        int  port_online_join_code(char *out, size_t n);    /* gamecode_stubs.c */
        char code[16];
        if (e && !asked && mpnet_session_exists()) {
            asked = 1;
            mpnet_find(e);
        }
        /* port: a friend's invite, taken in the launcher (the game started
         * for it has UMK3_ONLINE_FIND; one already running, this file) */
        if (mpnet_session_exists() && !searching && port_online_join_code(code, sizeof code)) {
            strcpy(PortOnlineCode, code);
            PortOnlineFind();
            PortOnlineSection = OS_HOME;
        }
    }

    PortOnlineT += (1.0f / 60.0f) / limeFPSScaleFactor;
    if (PortOnlineFade < 1.0f)
        PortOnlineFade += 0.06f / limeFPSScaleFactor;
    if (PortOnlineFade > 1.0f)
        PortOnlineFade = 1.0f;
    a = OnClamp(PortOnlineFade * 2.0f);
    for (i = 0; i < 8; i++)
        if (PortOnlineDroppedT[i] > 0.0f)
            PortOnlineDroppedT[i] -= 1.0f / limeFPSScaleFactor;
    {
        char c[24][16], nm[24][32];
        nfr = PortOnlineList(FK_FRIEND, c, nm, 24);
    }
    nin = PortOnlineWaiting(FK_IN, &fin);
    ninv = PortOnlineWaiting(FK_INVITE, &finv);
    PortOnlineNotices();
    PortOnlineRenameAnswer();
    PortLobbyTick();                    /* LOBBIES: the lobby's rules, its end told */
    PortOnlinePicN = 0;
    PortOnlineFriendsOn = 0;
    if (PortOnlineSent > 0.0f) {
        /* SENT until the launcher has taken the invite, a second more, then
         * INVITE again (Mary: it stayed SENT) */
        if (PortOnlineSent > 60.0f && !port_online_tell_pending())
            PortOnlineSent = 60.0f;
        PortOnlineSent -= 1.0f / limeFPSScaleFactor;
    }
    if (PortOnlineSection != was_section || PortOnlineSub != was_sub) {
        PortOnlineEdit = 0;             /* a box of another page had the keys */
        PortRemoveArm = 0;
        was_section = PortOnlineSection;
        was_sub = PortOnlineSub;
    }

    if (PortOnlineSection != OS_PROFILE || PortOnlineSub != PS_ME)
        PortGradOpen = 0;
    PortNoInput = PortGradOpen;
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    PortOnlineBackdrop();
    {
        /* the night pressed down a little at the bottom, so the panels read */
        /* the night pressed down, darker at the edges, warmed by a lamp:
         * the cemetery seen from inside the fortress */
        static const float t0[4] = { 0.02f, 0.02f, 0.02f, 0.0f }, t1[4] = { 0.02f, 0.02f, 0.02f, 0.70f };
        static const float e0[4] = { 0.0f, 0.0f, 0.0f, 0.65f }, e1[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        static const float g0[4] = { 0.55f, 0.22f, 0.05f, 0.0f }, g1[4] = { 0.55f, 0.22f, 0.05f, 0.10f };
        OnFill(0.0f, 0.0f, vw, 320.0f, 0.20f, 0.23f, 0.21f, 0.42f);   /* the mist */
        OnFill(0.0f, 0.0f, vw, 320.0f, 0.02f, 0.03f, 0.025f, 0.30f);
        OnVGrad(0.0f, 140.0f, vw, 180.0f, t0, t1, 1.0f);
        OnHGrad(0.0f, 0.0f, vw * 0.18f, 320.0f, e0, e1, 1.0f);
        OnHGrad(vw * 0.82f, 0.0f, vw * 0.18f, 320.0f, e1, e0, 1.0f);
        OnVGrad(0.0f, 260.0f, vw, 60.0f, g0, g1, 1.0f);
    }
    {
        /* one world, each section its own air (Mary's brief): HOME warm
         * stone, PROFILE amber, LOBBIES cold iron, QUICK MATCH ember, PARTY
         * moss; lamplight from above, the top pressed down */
        static const float air[OS_N][3] = { { 0.30f, 0.26f, 0.20f }, { 0.36f, 0.24f, 0.14f },
                                            { 0.20f, 0.24f, 0.28f }, { 0.34f, 0.12f, 0.08f },
                                            { 0.20f, 0.26f, 0.20f } };
        static const float l0[4] = { 0.50f, 0.36f, 0.16f, 0.12f }, l1[4] = { 0.50f, 0.36f, 0.16f, 0.0f };
        static const float k0[4] = { 0.0f, 0.0f, 0.0f, 0.50f }, k1[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
        const float *c = air[PortOnlineSection >= 0 && PortOnlineSection < OS_N ? PortOnlineSection : 0];
        OnFill(0.0f, 0.0f, vw, 320.0f, c[0], c[1], c[2], 0.10f);
        OnVGrad(0.0f, 0.0f, vw, 100.0f, l0, l1, 1.0f);
        OnVGrad(0.0f, 0.0f, vw, 28.0f, k0, k1, 1.0f);
    }

    cw = vw - 24.0f;
    if (cw > 640.0f)
        cw = 640.0f;
    cx = (vw - cw) * 0.5f;
    tw = cw / (float)OS_N;
    in_room = mplobby_state() == MPLOBBY_IN && !PortQuickBusy();
    if (in_room) {
        /* a lobby's room: a page of its own over the whole screen (Mary) */
        PortOnlineSection = OS_LOBBIES;
        PortRoomPage(vw, a);
        goto room_drawn;
    }

    /* ---- the title, the players on line, the sections' bar ---- */
    OnText(PortOnlineWord(OT_ONLINE), vw * 0.5f, 4.0f, 1, 0.95f, 0.0f, OnWhite, 1.0f);
    if (players >= 0) {
        char line[48];
        snprintf(line, sizeof line, "%d%s %s", players, players >= 200 ? "+" : "",
                 PortFrTx("JUGADORES EN L\xc3\x8dNEA", "PLAYERS ONLINE"));
        OnStatus(line, OnGreen, cx + 2.0f, 9.0f, 170.0f, 1.0f, 0);
    }
    {
        static const float stone[3] = { 0.085f, 0.078f, 0.066f };
        static const float b0[4] = { 0.0f, 0.0f, 0.0f, 0.0f }, b1[4] = { 0.0f, 0.0f, 0.0f, 0.40f };
        int k;
        OnShadow(cx, 30.0f, cw, 26.0f, 1.0f);
        OnStone(cx, 30.0f, cw, 26.0f, stone, 0.80f);
        OnVGrad(cx, 30.0f, cw, 26.0f, b0, b1, 1.0f);
        OnGoldBar(cx - 4.0f, 28.0f, cw + 8.0f, 2.4f, 1.0f);
        OnMetal(cx - 4.0f, 55.4f, cw + 8.0f, 2.0f, MT_BRONZE, 1.0f);
        OnFrame(cx - 4.0f, 55.4f, cw + 8.0f, 2.0f, 0.4f, 0.06f, 0.04f, 0.02f, 0.7f);
        OnFrame(cx, 30.4f, cw, 25.0f, 0.6f, 0.0f, 0.0f, 0.0f, 0.9f);
        for (k = 0; k < 2; k++) {       /* the end caps, studded, a gold chevron out of each */
            float ex = k ? cx + cw - 2.0f : cx - 4.0f;
            OnMetalV(ex, 27.0f, 6.0f, 32.0f, MT_GOLD, 1.0f);
            OnFrame(ex, 27.0f, 6.0f, 32.0f, 0.5f, 0.0f, 0.0f, 0.0f, 0.8f);
            OnOrn(ORN_STUD, ex + 1.0f, 30.0f, 4.0f, 4.0f, 0, 0, MT_BRONZE, 1.0f);
            OnOrn(ORN_STUD, ex + 1.0f, 52.0f, 4.0f, 4.0f, 0, 0, MT_BRONZE, 1.0f);
            OnOrn(ORN_CHEVRON, k ? cx + cw + 4.0f : cx - 11.0f, 38.5f, 6.0f, 9.0f, !k, 0, MT_GOLD, 1.0f);
        }
    }
    for (i = 0; i < OS_N; i++) {
        static const float r0[4] = { 0.55f, 0.11f, 0.06f, 0.55f }, r1[4] = { 0.28f, 0.04f, 0.03f, 0.75f };
        static const float h0[4] = { 0.80f, 0.60f, 0.30f, 0.0f }, h1[4] = { 0.80f, 0.60f, 0.30f, 0.14f };
        float x = cx + tw * (float)i;
        int on = i == PortOnlineSection;
        const char *t = PortFrTx(tab_es[i], tab_en[i]);

        if (OnArea(OB_TAB0 + i, x, 30.0f, tw, 26.0f, &st) && !on) {
            PortOnlineSection = i;
            PortOnlineFade = 0.0f;
            PortOnlinePage = 0;
            /* PROFILE with a request new: straight to the requests */
            if (i == OS_PROFILE && fin)
                PortOnlineSub = PS_IN;
        }
        tab_lit[i] += ((on ? 1.0f : 0.0f) - tab_lit[i]) * 0.25f / limeFPSScaleFactor;
        if (i) {                        /* a bronze upright between sections, studded */
            OnMetalV(x - 0.4f, 32.0f, 0.8f, 22.0f, MT_BRONZE, 0.8f);
            OnOrn(ORN_STUD, x - 1.4f, 41.6f, 2.8f, 2.8f, 0, 0, MT_GOLD, 1.0f);
        }
        OnVGrad(x, 30.0f, tw, 26.0f, r0, r1, tab_lit[i]);
        if (st && !on)
            OnVGrad(x, 30.0f, tw, 26.0f, h0, h1, 1.0f);
        if (st == 2)
            OnFrame(x + 1.0f, 31.0f, tw - 2.0f, 24.0f, 1.0f, 1.0f, 0.30f, 0.22f, 1.0f);
        OnText(t, x + tw * 0.5f, 36.0f, 1, 0.48f, tw - 8.0f,
               on ? OnWhite : st ? OnAmber : OnPale, 1.0f);
        if (i == OS_PROFILE && nin + ninv > 0) {
            /* what waits: red and beating while some of it is new, quiet
             * once it has been seen */
            char nb[8];
            int fresh = fin + finv;
            float p = fresh ? 0.75f + 0.25f * sinf(PortOnlineT * 5.0f) : 1.0f;
            snprintf(nb, sizeof nb, "%d", nin + ninv);
            OnFill(x + tw - 15.0f, 32.0f, 12.0f, 10.0f, fresh ? 0.95f : 0.30f, fresh ? 0.12f : 0.36f,
                   fresh ? 0.08f : 0.50f, p);
            OnText(nb, x + tw - 9.0f, 32.5f, 1, 0.34f, 11.0f, OnWhite, 1.0f);
        }
    }
    {
        /* the red bar slides to the section, a glow above it */
        static const float g0[4] = { 1.0f, 0.15f, 0.08f, 0.0f }, g1[4] = { 1.0f, 0.15f, 0.08f, 0.45f };
        float want = cx + tw * (float)PortOnlineSection;
        if (PortOnlineBarX < 0.0f)
            PortOnlineBarX = want;
        PortOnlineBarX += (want - PortOnlineBarX) * 0.25f / limeFPSScaleFactor;
        OnVGrad(PortOnlineBarX + 6.0f, 47.0f, tw - 12.0f, 6.0f, g0, g1, 1.0f);
        OnMetal(PortOnlineBarX + 4.0f, 53.0f, tw - 8.0f, 2.5f, MT_GOLD, 1.0f);
    }

    /* ---- the section ---- */
    if (PortOnlineSection == OS_PROFILE && PortOnlineSub == PS_ME && PortGallery)
        PortOnlineGallery(cx, cw, 1.0f);
    else switch (PortOnlineSection) {
    case OS_HOME:    PortOnlineHome(cx, cw, a, searching, nfr, nin); break;
    case OS_PROFILE: PortOnlineProfile(cx, cw, a, searching, nin, fin); break;
    case OS_LOBBIES: PortOnlineLobbies(cx, cw, a); break;
    case OS_QUICK:   PortOnlineQuick(cx, cw, a); break;
    case OS_PARTY:   PortOnlineParty(cx, cw, a); break;
    case OS_KOTH:    PortOnlineKoth(cx, cw, a); break;
    default:         PortOnlineLater(PortOnlineSection, cx, cw, a); break;
    }
room_drawn:
    PortNoInput = 0;
    PortOnlineBoxActive = PortOnlineEdit != 0;
    if (!PortOnlineEdit)
        plat_text_clear();

    /* ---- a new request or invite: a notice, top right, for a while ---- */
    if (PortToastT > 0.0f) {
        static const float t0[4] = { 0.30f, 0.04f, 0.04f, 0.94f }, t1[4] = { 0.04f, 0.04f, 0.10f, 0.94f };
        float w = 210.0f, x = cx + cw - w, k = OnClamp(PortToastT / 30.0f);
        PortToastT -= 1.0f / limeFPSScaleFactor;
        OnShadow(x, 6.0f, w, 20.0f, k);
        OnHGrad(x, 6.0f, w, 20.0f, t0, t1, k);
        OnFill(x, 6.0f, 2.5f, 20.0f, 1.0f, 0.2f, 0.12f, k);
        OnText(PortToast, x + 8.0f, 9.5f, 0, 0.40f, w - 14.0f, OnWhite, k);
    }

    /* ---- the status line, under everything ---- */
    switch (mpnet_status()) {
    case MPNET_SEARCHING: status = PortOnlineWord(OT_SEARCHING); break;
    case MPNET_NOT_FOUND: status = PortOnlineWord(OT_NOTFOUND); break;
    case MPNET_BUSY:      status = PortOnlineWord(OT_BUSY); break;
    case MPNET_LOST:      status = PortOnlineWord(OT_LOST); break;
    case MPNET_CONNECTED: status = PortOnlineWord(OT_CONNECTED); break;
    }
    if (status) {
        static const float s0[4] = { 0.10f, 0.09f, 0.07f, 0.85f }, s1[4] = { 0.02f, 0.02f, 0.015f, 0.0f };
        float p = 0.6f + 0.4f * sinf(PortOnlineT * 5.0f);
        OnHGrad(cx, 283.0f, cw * 0.62f, 16.0f, s0, s1, 1.0f);
        OnFill(cx, 283.0f, 2.5f, 16.0f, 1.0f, 0.18f, 0.10f, searching ? p : 1.0f);
        OnText(status, cx + 8.0f, 284.5f, 0, 0.42f, cw * 0.62f - 12.0f,
               searching ? OnGold : OnWhite, searching ? p : 1.0f);
    }

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    if (back && PortOskOn) {
        PortOnlineEdit = 0;             /* the pad's B: the keyboard shuts first */
        PortOskOn = PortOskNow = 0;
    } else if (back && in_room) {
        mplobby_leave();                /* the room's BACK: out of the lobby, to LOBBIES */
        PortLobbyReady = 0;
    } else if (back && !PortOnlineLeaving) {
        mplobby_leave();                /* out of the screen, out of the lobby */
        mpnet_cancel_find();
        endMP();
        PopFETaskDeferred();
        PortOnlineLeaving = 1;
        PortOnlineBGFree();
    } else if (PortOnlineLeaving && mpnet_session_exists())
        endMP();

    /* ---- connected: on as the lobby goes on (FE_Task_Multiplayer) ---- */
    Character_SelectWait  = 0;
    CharacterConfirmed    = -1;
    CharacterSelected     = -1;
    opponentCharacter     = -1;
    playerCharacter       = -1;
    syncCharacters        = 0;
    syncCharactersOpponent = 0;
    if (GameMode != 1 && isMPConnected()) {
        GameMode = 1;
        PushFETask(0x2a);
        PortOnlineBGFree();
    }
}

/* A friend's "Join" on Discord (runtime/presence_game.c): the ONLINE screen
 * opened on LOBBIES, whose tick then joins the lobby. */
void PortOnlineOpenLobbies(void)
{
    PortPractice = 0;
    GameMode = PLAY_MODE_ARCADE;
    PortOnlineSection = OS_LOBBIES;
    PortOnlineFade = 0.0f;
    PushFETaskDeferred(PORT_TASK_ONLINE);
    mpnet_set_lan_only(0);
    startMP();
}

/* OPTIONS > EDIT PROFILE and the main menu's banner (Mary): the ONLINE
 * screen opened on PROFILE > MY PROFILE, the session up as PLAY > ONLINE
 * opens it. */
void PortOnlineOpenProfile(void)
{
    PortPractice = 0;
    GameMode = PLAY_MODE_ARCADE;
    PortOnlineSection = OS_PROFILE;
    PortOnlineSub = PS_ME;
    PortOnlineFade = 0.0f;
    PushFETaskDeferred(PORT_TASK_ONLINE);
    mpnet_set_lan_only(0);
    startMP();
}

/* The main menu's player banner, top right, where the badge was: the
 * fighter out of the profile's gradient and the name; a click opens MY
 * PROFILE. online_ui.c draws the fighter (it draws on FE task 0 too). */
void PortMainBanner(void)
{
    const struct profile *me = prof_get();
    float vw = OnVW(), w = 100.0f, h = 19.0f, art = 27.0f, x = vw - w - 8.0f, y = 8.0f;
    int st;

    PortOnlinePicN = 0;
    if (!me || FESlideOffset != 0.0f)
        return;
    PortOnlineT += (1.0f / 60.0f) / limeFPSScaleFactor;
    limeEnableAlphaBlending_Basic();
    if (OnArea(OB_MAINBAN, x, y, w, h, &st) && FE_FadeAdd == 0.0f)
        PortOnlineOpenProfile();
    OnBand("", x, y, w, h, art, 0.0f, st == 2 ? 2 : st ? 1 : 0, 1.0f);
    OnText(OnName(me->name), x + OnBandText(art), y + 1.5f, 0, 0.44f, w - OnBandText(art) - 16.0f,
           OnWhite, 1.0f);
    OnText(PortFrTx("EDITAR PERFIL", "EDIT PROFILE"), x + OnBandText(art), y + 11.0f, 0, 0.24f,
           w - OnBandText(art) - 16.0f, st ? OnWhite : OnPale, 1.0f);
}


/* The PLAY menu's ONLINE, in the game's language (FE_Task_Play). */
char *PortOnlineTitle(void)
{
    return PortUC(PortOnlineWord(OT_ONLINE));
}


/* ------------------------------------------------------ drawCharacterSelection
 *
 * armv7 0x000099a0, 3,116 bytes.  **Complete.**
 *
 * The character grid: 7 x 4 portraits out of `CS_Layout`, the highlights over
 * whoever is chosen, the tap handling for four different game modes, and the
 * two 3D fighters behind it all. Returns `CharacterConfirmed`.
 *
 * ### Two passes over the same grid, because the highlights go on top
 *
 * The first pass draws every cell's portrait and its border. The second walks
 * the identical 7 x 4 loop again and draws only the highlights and the "1"/"2"
 * labels. One pass with the highlight inline would have put each cell's
 * highlight under the next cell's portrait -- at 52 apart with 64-wide art the
 * cells overlap, so the order matters.
 *
 *      portrait  x = FE_X(60 + col * 52)   y = FE_Y(32 + row * 63)   64 x 64
 *      border    x = FE_X(56 + col * 52)   y = FE_Y(28 + row * 63)  128 x 128
 *      highlight   (60 + col * 52, 32 + row * 63, 48, 60, 4)
 *      "1"       x = FE_X(84 + col * 52)   y = FE_Y(44 + row * 63)
 *      "2"       same x                    y = FE_Y(64 + row * 63)
 *
 * The border is drawn at twice the portrait's size and four units up and left
 * of it, so the borders overlap each other heavily. Transcribed as written.
 *
 * ### Three portrait states, and the locked one is a different picture
 *
 *      CharacterAvailable[c] == 2   TowerPortraitTexture[c]    col
 *      CharacterAvailable[c] == 1   TowerPortraitTexture[c]    midcol
 *      anything else                TowerPortraitTexture[27]   midcol
 *
 * -- so slot 27 is the "?" card, and 1 is a character that exists but is shown
 * dimmed. A cell whose `CS_Layout` entry is -1 is skipped entirely, which is how
 * the grid leaves holes.
 *
 * ### Smoke is unlocked by holding on Human Smoke for three seconds
 *
 *      if (c == 14) {
 *          if (the touch is inside this cell)  SmokeCounter += 1 / limeFPSScaleFactor;
 *          else                                SmokeCounter = 0;
 *          if (SmokeCounter > 180) {
 *              SmokeCounter = 0;
 *              c = 22;                         <- the cell BECOMES character 22
 *              limeLastTouchScreenX = -1;      <- and a release is faked
 *          }
 *      }
 *
 * 180 frame-rate-corrected units is three seconds at 60fps. The counter is reset
 * by any frame the touch is outside the cell, so the hold has to be continuous.
 * Writing `limeLastTouchScreenX = -1` **fabricates a release**, which is exactly
 * what the tap test below is waiting for -- so the hold ends by selecting
 * character 22 through the ordinary path, as though it had been tapped.
 *
 * Its hit box is not the cell's: it runs from `FE_Y(32 + row * 63)` to
 * `FE_Y(row * 63 + 91)` and `FE_X(60 + col * 52)` to `FE_X(col * 52 + 108)`,
 * against the tap test's 91 and 108 measured from the same origins. The two
 * agree on the bottom and right and differ on the top: the hold box starts at
 * the portrait, the tap box starts four units above it.
 *
 * ### The tap: four modes, and one dead store
 *
 * Gated on `FE_FadeAdd == 0 && Character_SelectWait == 0 && sel == -1` before
 * the cell is even considered -- so the caller passing anything but -1 disables
 * the whole grid, which is what `pressedPlay ? 1 : -1` at the call site is for.
 *
 *      mode 6 (two players, one device)
 *          nothing chosen yet   CharacterSelected = c, PlayerSelectToggle = 0
 *          otherwise            PlayerSelectToggle ^= 1, and the toggle picks
 *                               opponentCharacter or CharacterSelected
 *
 *      already on this cell     CharacterConfirmed = c
 *
 *      otherwise                CharacterSelected = sel;   <- dead: c is never
 *                               CharacterSelected = c;        -1 here
 *
 * and in mode 1 (network) every path ends at `playerCharacter = CharacterSelected;
 * sendCharacterPacket(CharacterSelected); isParent();` -- with `isParent()`'s
 * answer thrown away. `FEPlayer1Offset = 4` is set on three separate paths to
 * restart the chosen fighter's slide-in.
 *
 * ### The click is one of four sounds
 *
 *      c == 0x18   SFXHandle[25]
 *      c == 0x16   SFXHandle[18]
 *      c == 0x15   SFXHandle[8]
 *      otherwise   SFXHandle[4] + c        <- a handle computed by ADDING the
 *                                             character index to a base handle
 *
 * at `MusicVol[Settings[3]] / 100`, and only when `Settings[3]` is non-zero.
 * The three special cases are the three characters whose voice clip is not in
 * the contiguous run.
 *
 * ### The highlights answer to who you are on the network
 *
 *      mode 6      red "1" on CharacterSelected, green "2" on opponentCharacter
 *      mode 1 parent   the same
 *      mode 1 child    **swapped** -- green "2" on CharacterSelected, red "1"
 *                      on opponentCharacter
 *      other modes     red on CharacterSelected, and no label at all
 *
 * so each machine paints itself green and the other red only when it is the
 * child; the parent paints itself red. Every test is against **both**
 * `CS_Layout[row][col]` and `CS_Layout2[row][col]` -- a second 4 x 7 table at
 * 0x001016a0 giving each cell an alternate character id, which is how one cell
 * can stand for two fighters.
 *
 * ### The fighters animate on a fixed step, not on the frame time
 *
 *      FrameCompensationFE += 2 / limeFPSScaleFactor;
 *      while (FrameCompensationFE > 1) {
 *          AnimateFECharacters(1.0f);
 *          FrameCompensationFE -= 1;
 *      }
 *
 * -- the animation is always advanced by exactly 1.0, as many times as the
 * accumulated time allows, so it never takes a variable-sized step. Two units a
 * frame at 60fps means two animation ticks a frame.
 *
 * The slide-ins run the other way: `FEPlayer1Offset` starts at 4 and walks to 0
 * at -0.2 a frame, `FEPlayer2Offset` starts at -4 and walks up to 0 at +0.2.
 * Whichever side has nothing chosen is pinned at its start value, and
 * `FEPlayer2Offset` is re-pinned to -4 whenever `opponentCharacter` changes.
 */

#define CS_COLS         7
#define CS_ROWS         4
#define CS_COL_STEP     52
#define CS_ROW_STEP     63
#define CS_PORTRAIT     64.0f
#define CS_BORDER       128.0f
#define CS_UNKNOWN      27      /* the "?" card */
#define CS_SMOKE_CELL   14
#define CS_SMOKE_GRANT  22
#define CS_SMOKE_HOLD   180.0f
#define CS_ANIM_RATE    2.0f
#define CS_SLIDE_IN     -0.2
#define CS_SLIDE_OUT    0.2
#define CS_SLIDE_START  4.0f

extern long  CS_Layout[CS_ROWS][CS_COLS];   /* 0x00101630 */
extern long  CS_Layout2[CS_ROWS][CS_COLS];  /* 0x001016a0 */
/* Four floats in __data, like `col` sixteen bytes before it -- not a pointer
 * slot. Declared `float *` it got zeroed storage, and every locked character's
 * "?" card was drawn in (0, 0, 0, 0): invisible. The binary has 0.5 0.5 0.5 1.
 * darkcol, semicol and semidarkcol, the next three, had the same fault. */
extern float  midcol[4];                    /* 0x0014fa10, RGBA 0.5 0.5 0.5 1 */
extern long  lastopponentCharacter;         /* 0x0010171c */
extern long  PlayerSelectToggle;            /* 0x00101720 */
extern float SmokeCounter;                  /* 0x00101724 */
extern float FrameCompensationFE;           /* 0x000ff82c */

void AnimateFECharacters(float step);
void sendCharacterPacket(long which);

/* ------------------------------------------------ the colour picker (port)
 *
 * Port only, not in the binary. Under each fighter on the select screen a
 * "< COLOR 1 >" box; a click on it switches that player between the
 * character's two palettes -- anim+0x14 and anim+0x24, the two skins
 * RenderFECharacters already chooses between -- and the 3D model, the
 * versus portrait and the fight (LoadLevelCharacters) all follow it.
 *
 * PortPalette[side] is 0 until the player clicks: then the binary's own
 * rule stands (player two takes the second palette in a mirror match). A
 * pick stays until the player changes it, and runtime/game_main.c keeps it
 * in save/palette.txt across sessions. VS only (GameMode 6): elsewhere
 * player one's pick lasts the session (PortSoloPalette) and the computer's
 * fighter takes either palette by chance, but Motaro and Shao Kahn, who have
 * only theirs. In a network match each side picks its own fighter's
 * (PortNetPalette) and the other machine is told (sendPalettePacket). */
int PortPalette[2];
int PortSoloPalette;

#define PP_MOTARO 0x18
#define PP_KAHN   0x19

static int cpu_look(long ch, int *slot);    /* below, with the outfits */

/* The computer's palette for c2 against c1, drawn once per opponent with
 * his outfit (cpu_look); never player one's own in a mirror match. */
static int cpu_palette(long c1, long c2, int p0)
{
    int pick = cpu_look(c2, NULL);

    if (c2 == PP_MOTARO || c2 == PP_KAHN)
        return 1;
    if (c1 == c2)                       /* never player one's own */
        return pick != p0 ? pick : (p0 == 1 ? 2 : 1);
    return pick;
}

/* Port, not in the binary: TAG TEAM and SIMUL online (online_rules.h's
 * mode). Each player picks two on the online select screen, the point
 * fighter (the binary's playerCharacter) then the partner: [0] this
 * machine's partner, [1] the other's (packet 27, limeMPGameSpecific.c),
 * -1 none yet. */
long PortNetPartner[2] = { -1, -1 };
void sendPartnerPacket(long who);       /* limeMPGameSpecific.c */
int  rb_local_p1(void);                 /* rollback.c */
int  rb_watch_partners(long *p1, long *p2);   /* rollback.c: a spectator's */

/* the lobby's mode, ONLINE_MODE_1V1 when there is none */
int PortOnlineMode(void)
{
    const online_rules *r = rules_online();
    return r ? r->mode : ONLINE_MODE_1V1;
}

/* PortTag, PortSimul and the teams for an online fight. `fight` 0: the
 * select screen's layout (side 0 this machine, as it draws them); 1: the
 * fight's, side 0 player one -- this machine's side as the gate left it
 * (rb_local_p1), or a spectator's from the host's setup. A 1 VS 1 online
 * fight turns TAG TEAM off: a local TAG TEAM left it on. */
void PortOnlineTeams(int fight)
{
    int mode = PortOnlineMode();
    long p1, p2;

    PortTag = mode != ONLINE_MODE_1V1;
    PortSimul = mode == ONLINE_MODE_SIMUL;
    if (!PortTag)
        return;
    if (fight && rb_watch_partners(&p1, &p2)) {
        PortTagTeam[0][0] = Character1;
        PortTagTeam[0][1] = p1;
        PortTagTeam[1][0] = Character2;
        PortTagTeam[1][1] = p2;
        return;
    }
    if (!fight) {
        PortTagTeam[0][0] = playerCharacter;
        PortTagTeam[0][1] = PortNetPartner[0];
        PortTagTeam[1][0] = opponentCharacter;
        PortTagTeam[1][1] = PortNetPartner[1];
        return;
    }
    {
        int me = rb_local_p1() ? 0 : 1;
        PortTagTeam[me][0] = me ? Character2 : Character1;
        PortTagTeam[me][1] = PortNetPartner[0];
        PortTagTeam[me ^ 1][0] = me ? Character1 : Character2;
        PortTagTeam[me ^ 1][1] = PortNetPartner[1];
    }
}

/* A network match: [0] this machine's pick, [1] the other's (packet 23,
 * limeMPGameSpecific.c); 0 none. With none, the binary's rule: the guest
 * takes the second palette in a mirror match. Two equal picks in a mirror
 * match leave the guest the other one. */
int PortNetPalette[2];

/* The palette of this machine's fighter (local) or the other's, c_this
 * against c_other. */
int PortNetPaletteOf(int local, long c_this, long c_other)
{
    int host_pick = isParent() ? PortNetPalette[0] : PortNetPalette[1];
    int guest_pick = isParent() ? PortNetPalette[1] : PortNetPalette[0];
    int mirror = c_this == c_other;
    int host = host_pick ? host_pick : 1;
    int guest = guest_pick ? guest_pick : (mirror ? 2 : 1);

    if (mirror && guest == host)
        guest = host == 1 ? 2 : 1;      /* (3 - host, with colours past 2) */
    return (local ? isParent() : !isParent()) ? host : guest;
}

/* The palette player one confirmed an Arcade ladder with (0 = none yet).
 * Every Arcade fight uses it -- also a ladder continued after a restart,
 * which never passes the select screen -- and game_main.c keeps it in
 * save/palette.txt with the picks. */
int PortArcadePalette;

/* 1 or 2: the palette `side` gets with characters c1 against c2. */
int PortPaletteOf(int side, long c1, long c2)
{
    int p0 = PortPalette[0] ? PortPalette[0] : 1;

    /* side 0 is the host's fighter, unless HOST ADVANTAGE OFF drew the
     * host onto the right for the fight (rollback.c rb_local_p1) */
    if (GameMode == 1)
        return PortNetPaletteOf((side == 0) == (rb_local_p1() != 0),
                           side == 0 ? c1 : c2, side == 0 ? c2 : c1);
    if (GameMode != 6) {
        p0 = PortSoloPalette ? PortSoloPalette : 1;
        return side == 0 ? p0 : cpu_palette(c1, c2, p0);
    }
    if (side == 0)
        return p0;
    if (PortPalette[1])
        return PortPalette[1];
    return c1 == c2 ? (p0 == 2 ? 1 : 2) : 1;
}

/* The same for a fight: in Arcade, the palette its ladder began with. */
int PortFightPalette(int side, long c1, long c2)
{
    int p0;

    if (GameMode != 0 || PortArcadePalette == 0)
        return PortPaletteOf(side, c1, c2);
    p0 = PortArcadePalette;
    if (side == 0)
        return p0;
    return cpu_palette(c1, c2, p0);
}

/* the COLOR picked on `side`: by hand (VS), this machine's (online), or
 * player one's alone (the rest) */
static void set_palette(int side, int to)
{
    if (GameMode == 1) {
        PortNetPalette[0] = to;
        sendPalettePacket(to);
    } else if (GameMode == 6)
        PortPalette[side] = to;
    else
        PortSoloPalette = to;
}

/* Port, not in the binary: DUELO against the CPU (Mary). A box beside OK,
 * left of it: PLAYER 2 (a person) or CPU and its level, 1..10 -- the
 * drone's difficulty (RoundParam+0x0c, 0..9) plus one. A click on it
 * changes who player two is; with the CPU, a click on its arrows changes
 * the level. Player two's START (the pad's, or the keypad's pause key)
 * joins. Kept in umk3.ini as vs_p2= and vs_cpu_level=; GameCode.c starts
 * the fight with AIOn 1. */
extern int  PortVsCpu, PortVsCpuLevel;  /* GameCode.c */
int  PortP2Join(void);                  /* game_main.c: player two's START */
void set_menu_put_key(const char *k, const char *v);   /* settings_menu.c */

static void vs_cpu_save(void)
{
    char v[8];

    set_menu_put_key("vs_p2", PortVsCpu ? "cpu" : "human");
    snprintf(v, sizeof v, "%d", PortVsCpuLevel);
    set_menu_put_key("vs_cpu_level", v);
    printf("versus: player two is %s (level %d)\n",
           PortVsCpu ? "the CPU" : "a person", PortVsCpuLevel);
}

static void p2_slot(void)
{
    char buf[40];
    const int es = Language[0] == 'E' && Language[1] == 'S';
    float L = (float)FE_X(104.0f), w = (float)FE_W(76.0f), t = (float)FE_W(2.0f);
    float mid = L + w * 0.5f;
    float T = FE_Y(290.0f), H = FE_H(22.0f);
    float tx = limeTouchScreenX[0];
    int hit;

    if (PortP2Join() && PortVsCpu && FE_FadeAdd == 0.0f) {
        PortVsCpu = 0;                  /* player two pressed START: in */
        vs_cpu_save();
        if (Settings[3] != 0)
            limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
    }
    if (PortVsCpuLevel < 1 || PortVsCpuLevel > 10)
        PortVsCpuLevel = 5;

    /* the COLOR boxes' frame: green for a person, as player two's mark on
     * the grid; red for the CPU */
    limeFillRect(L, T, w, H, 0.0f, 0.0f, 0.0f, 0.6f);
    {
        float r = PortVsCpu ? 1.0f : 0.0f, g = PortVsCpu ? 0.0f : 0.8f;
        limeFillRect(L, T, w, FE_H(2.0f), r, g, 0.0f, 1.0f);
        limeFillRect(L, T + H - FE_H(2.0f), w, FE_H(2.0f), r, g, 0.0f, 1.0f);
        limeFillRect(L, T, t, H, r, g, 0.0f, 1.0f);
        limeFillRect(L + w - t, T, t, H, r, g, 0.0f, 1.0f);
    }
    if (PortVsCpu) {
        snprintf(buf, sizeof buf, "CPU %d", PortVsCpuLevel);
        limeDrawFONT(&GameFont, "<", L + FE_W(8.0f), FE_Y(293.0f), 1, FE_WidthScale, fontcol);
        limeDrawFONT(&GameFont, buf, mid, FE_Y(293.0f), 1, FE_WidthScale, fontcol);
        limeDrawFONT(&GameFont, ">", L + w - FE_W(8.0f), FE_Y(293.0f), 1, FE_WidthScale, fontcol);
        /* above it: player two's way in */
        limeDrawFONT(&GameFont, es ? "J2: START" : "P2: START", mid, FE_Y(276.0f), 1,
                     FE_WidthScale * 0.8f, fontcol);
    } else
        limeDrawFONT(&GameFont, es ? "JUGADOR 2" : "PLAYER 2", mid, FE_Y(294.0f), 1,
                     FE_WidthScale * 0.8f, fontcol);

    PortNavTarget(L, T, w, H, 0);
    hit = FE_FadeAdd == 0.0f && limeLastTouchScreenX[0] == -1.0f
          && tx >= L && tx <= L + w
          && limeTouchScreenY[0] >= T && limeTouchScreenY[0] <= T + H;
    if (!hit)
        return;
    if (PortVsCpu && !PortNavPick && tx < L + w * 0.3f)
        PortVsCpuLevel = PortVsCpuLevel <= 1 ? 10 : PortVsCpuLevel - 1;
    else if (PortVsCpu && !PortNavPick && tx > L + w * 0.7f)
        PortVsCpuLevel = PortVsCpuLevel >= 10 ? 1 : PortVsCpuLevel + 1;
    else if (PortVsCpu && PortNavPick && PortVsCpuLevel < 10)
        PortVsCpuLevel++;               /* a pad: up the levels, then a person */
    else {
        PortVsCpu ^= 1;
        if (PortVsCpu && PortNavPick)
            PortVsCpuLevel = 1;
    }
    vs_cpu_save();
    limeLastTouchScreenX[0] = tx;       /* one change a tap */
    if (Settings[3] != 0)
        limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
}

/* Port, not in the binary: the SKIN box. A fighter with skins that add
 * (mods.c, mod.ini type=skin) gets a box above his COLOR box: ORIGINAL, the
 * game's, then each skin by its name. The COLOR box then picks the skin's
 * colour 1 or 2. Remembered per side and fighter while the game runs. Not
 * online, where both machines show the game's. */
#include "../../runtime/mods.h"

#define SKINS_MAX 16
static int PortSkinPick[2][32];         /* 0 the game's, k the k-th skin */

static int skins_of(long ch, int *ids)
{
    if (ch < 0 || ch >= 26)
        return 0;
    return mods_skin_list(PlayerDefs[ch == 0x17 ? 0 : ch].texBase, ids, SKINS_MAX);
}

/* the mods.c id of the skin `side` shows fighter `ch` in, 0 the game's */
/* Online: the other machine's skin for its fighter, as it named it
 * (packet 26, limeMPGameSpecific.c). Shown when this machine has the same
 * skin (mods_skin_by_key), else the other player is seen in the game's --
 * the fight is the same either way, a skin only changes what is drawn. */
static char PortNetSkin[60];
static long PortNetSkinChar = -1;

void PortNetSkinGot(long who, const char *key)
{
    if (who == PortNetSkinChar && strcmp(key, PortNetSkin) == 0)
        return;
    PortNetSkinChar = who;
    snprintf(PortNetSkin, sizeof PortNetSkin, "%s", key);
    if (*key)
        printf("online: the other player's %ld in the skin %s -- %s here\n",
               who, key, mods_skin_by_key(key) ? "shown" : "not");
}

static int net_skin_of(long ch)
{
    int ids[SKINS_MAX], n, i, id;

    if (ch != PortNetSkinChar || !(id = mods_skin_by_key(PortNetSkin)))
        return 0;
    n = skins_of(ch, ids);
    for (i = 0; i < n; i++)
        if (ids[i] == id)
            return id;
    return 0;                           /* another fighter's skin */
}

/* The computer's look for fighter ch, drawn once per opponent: his colour
 * and outfit together, every colour of the original (1..6, palettes.c) and
 * of each added outfit (mods_skin_colors) equally likely (Mary, 0.4.10: a
 * random fight shows all of them). *slot: 0 the original, k the k-th of
 * skins_of. Returns the colour. */
static int cpu_look(long ch, int *slot)
{
    static long last = -2;
    static int pal = 1, sk;

    if (ch != last) {
        static unsigned seed;
        int ids[SKINS_MAX], n = 0, i, own = 2, total, r;

        if (!seed)                      /* its own, not the game's rand() */
            seed = ((unsigned)time(NULL) * 2654435761u) | 1u;
        seed = seed * 1103515245u + 12345u;
        last = ch;
        if (ch >= 0 && ch < 26) {
            int pc = pal_count(PlayerDefs[ch == 0x17 ? 0 : ch].texBase);
            own = pc > 2 ? pc : 2;
            n = skins_of(ch, ids);
        }
        total = own;
        for (i = 0; i < n; i++)
            total += mods_skin_colors(ids[i]) > 0 ? mods_skin_colors(ids[i]) : 1;
        r = (int)((seed >> 8) % (unsigned)total);
        sk = 0;
        pal = r + 1;
        if (r >= own) {
            r -= own;
            for (i = 0; i < n; i++) {
                int c = mods_skin_colors(ids[i]) > 0 ? mods_skin_colors(ids[i]) : 1;
                if (r < c) {
                    sk = i + 1;
                    pal = r + 1;
                    break;
                }
                r -= c;
            }
        }
    }
    if (slot)
        *slot = sk;
    return pal;
}

/* The computer's outfit for fighter ch, from the same draw as his colour.
 * 0 when it is the original (or he has none). */
static int PortSkinTouched[2][32];      /* the SKIN box changed by hand */

static int cpu_skin(long ch, const int *ids, int n)
{
    int slot;

    cpu_look(ch, &slot);
    return slot >= 1 && slot <= n ? ids[slot - 1] : 0;
}

int PortSkinOf(int side, long ch)
{
    int ids[SKINS_MAX], n, k;

    if (ch < 0 || ch >= 26)
        return 0;
    if (GameMode == 1 && side == 1)
        return net_skin_of(ch);
    n = skins_of(ch, ids);
    k = PortSkinPick[side][ch];
    /* a test aid: UMK3_SKIN="p1,p2", each side's skin by its place in the
     * fighter's list (0 the game's), over the picks and for a --fight */
    if (getenv("UMK3_SKIN") && GameMode != 1) {
        const char *e = getenv("UMK3_SKIN");
        k = side == 0 ? atoi(e) : (strchr(e, ',') ? atoi(strchr(e, ',') + 1) : 0);
    } else if (side == 1 && (GameMode != 6 || (PortVsCpu && !PortSkinTouched[1][ch])))
        return cpu_skin(ch, ids, n);    /* the CPU: by chance (cpu_look) */
    return k >= 1 && k <= n ? ids[k - 1] : 0;
}

int PortFightSkin(int side, long c1, long c2)
{
    /* online, side 0 is the host's fighter: this machine's own skin or
     * the other's (as PortPaletteOf, rb_local_p1) */
    if (GameMode == 1)
        return PortSkinOf((side == 0) == (rb_local_p1() != 0) ? 0 : 1,
                          side == 0 ? c1 : c2);
    return PortSkinOf(side, side == 0 ? c1 : c2);
}

void sendSkinPacket(long who, const char *key);   /* limeMPGameSpecific.c */

/* online: this machine's fighter's skin, to the other */
void PortSendMySkin(void)
{
    char key[60];

    if (GameMode != 1 || playerCharacter < 0 || playerCharacter >= 26)
        return;
    mods_skin_key(PortSkinOf(0, playerCharacter), key, sizeof key);
    sendSkinPacket(playerCharacter, key);
}

/* ---- the OUTFIT and COLOR lists (port, not in the binary; Mary 2026-11-13)
 *
 * In the select screen's top corners -- player one's left, player two's right
 * in VS -- as the newer games show them: two pictures, a gi for the OUTFIT
 * and a palette for the COLOR, each with its button beside it (the pad's
 * north and west, or the keys T and C). Nothing more shows until one is
 * pressed or clicked: then its list drops beside it -- ORIGINAL and the
 * fighter's added outfits, or COLOR 1 and COLOR 2 -- in slanted bars, the
 * one under the cursor dark with white words, the one worn in gold. Up and
 * down move, ACCEPT takes, BACK (or the same button) closes; a click on a
 * row takes it, a click anywhere else only closes the list. While a list is
 * open its player's pad and keys are the list's (game_main.c drop_input).
 * The right stick still turns the colour at once. */
TEXTURE *lime_load_extra_texture(const char *file);
void lime_extra_texture_size(const TEXTURE *t, int *w, int *h);
void limeFillQuadGrad(const float *xy, const float *c);
extern float PortMouseX, PortMouseY;    /* game_main.c: the mouse, -1 off */

enum { DROP_OUTFIT = 1, DROP_COLOR = 2 };
enum { DI_OUTFIT = 1, DI_COLOR = 2, DI_UP = 4, DI_DOWN = 8, DI_OK = 16, DI_BACK = 32 };
int  PortDropIn[2];                     /* game_main.c: this frame's presses */
int  PortDropOpen[2];                   /* the list open on each side, 0 none */
char PortDropGlyph[2][2][160];          /* game_main.c: the buttons' pictures */
static int  drop_cur[2];                /* the row under the cursor */
static long drop_ch[2] = { -1, -1 };    /* whose list it is */
static int  drop_click;                 /* a press this frame, taken from the portraits */
static float drop_cx, drop_cy;

typedef struct {
    int  n, chosen;
    char item[SKINS_MAX + 1][24];
    int  ids[SKINS_MAX];
} DropList;

/* which sides show their pictures, and for which fighter */
static int drop_side(int side, long *ch, long *c1, long *c2)
{
    long p1 = (CharacterConfirmed != -1) ? CharacterConfirmed : CharacterSelected;

    if (GameMode == 1) {                /* online: this machine's fighter only */
        *ch = *c1 = playerCharacter;
        *c2 = opponentCharacter;
        return side == 0 && playerCharacter >= 0 && playerCharacter < 26;
    }
    *c1 = p1;
    *c2 = opponentCharacter;
    *ch = side == 0 ? p1 : opponentCharacter;
    if (side == 1 && GameMode != 6)
        return 0;
    return *ch >= 0 && *ch < 26;
}

static void drop_items(int side, int what, long ch, long c1, long c2, DropList *L)
{
    int i, k, n;

    memset(L, 0, sizeof *L);
    if (what == DROP_COLOR) {
        int shown = GameMode == 1 ? PortNetPaletteOf(1, c1, c2) : PortPaletteOf(side, c1, c2);

        /* colours past 2 (palettes.c): not for an added outfit */
        L->n = PortSkinOf(side, ch) ? mods_skin_colors(PortSkinOf(side, ch))
                                    : pal_count(PlayerDefs[ch == 0x17 ? 0 : ch].texBase);
        for (i = 0; i < L->n; i++)
            snprintf(L->item[i], sizeof L->item[i], "COLOR %d", i + 1);
        L->chosen = shown >= 1 && shown <= L->n ? shown - 1 : 0;
        return;
    }
    n = skins_of(ch, L->ids);
    k = PortSkinPick[side][ch];
    if (k < 0 || k > n)
        k = PortSkinPick[side][ch] = 0;
    /* the CPU's, until it is changed by hand: what chance gave it */
    if (side == 1 && PortVsCpu && !PortSkinTouched[1][ch]) {
        int id = cpu_skin(ch, L->ids, n);
        for (k = 0, i = 0; i < n; i++)
            if (L->ids[i] == id)
                k = i + 1;
    }
    L->n = n + 1;
    snprintf(L->item[0], sizeof L->item[0], "ORIGINAL");
    for (i = 0; i < n; i++) {
        char *p;
        snprintf(L->item[i + 1], sizeof L->item[0], "%s", mods_skin_title(L->ids[i]));
        for (p = L->item[i + 1]; *p; p++)
            if (*p >= 'a' && *p <= 'z')
                *p = (char)(*p - 32);
    }
    L->chosen = k;
}

static void drop_take(int side, int what, long ch, const DropList *L, int row)
{
    if (what == DROP_COLOR)
        set_palette(side, row + 1);
    else {
        PortSkinPick[side][ch] = row;
        PortSkinTouched[side][ch] = 1;
        PortSendMySkin();               /* online: the other sees it */
        printf("select: side %d, %s in %s\n", side, PlayerDefs[ch].texBase,
               row ? mods_skin_title(L->ids[row - 1]) : "the game's skin");
    }
    if (Settings[3] != 0)
        limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
}

/* the sizes, in the screen's pixels: u is one 480x320 unit, square */
#define DROP_CW  32.0f                  /* a picture and its button */
#define DROP_CH  16.0f
#define DROP_GAP 8.0f
#define DROP_RW  110.0f                 /* a row of the list */
#define DROP_RH  15.0f

/* the two pictures one above the other in the corner (Mary: both stay
 * while a list is open, the list drops beside them); player one's under the
 * RULES button (VS) or the banner (online) */
static void drop_cell(int side, int i, float *x, float *y, float *w, float *h)
{
    float u = FE_HeightScale, cw = DROP_CW * u;
    float top = (side == 0 && (GameMode == 1 || (GameMode == 6 && !PortPractice)))
                ? 46.0f : 6.0f;

    *w = cw;
    *h = DROP_CH * u;
    *y = FE_Y(top + (float)i * (DROP_CH + DROP_GAP * 0.5f));
    if (side == 0)
        *x = 8.0f * u;
    else
        *x = (float)limeScreenWidth - 8.0f * u - cw;
}

static void drop_row(int side, int what, int j, float *x, float *y, float *w, float *h)
{
    float u = FE_HeightScale, cx, cy, cw, chh;

    drop_cell(side, what - 1, &cx, &cy, &cw, &chh);
    *w = DROP_RW * u;
    *h = DROP_RH * u;
    *x = side == 0 ? cx + cw + 3.0f * u : cx - 3.0f * u - *w;
    *y = cy + (chh - *h) * 0.5f + (float)j * (*h + 2.0f * u);
}

static int drop_in(float px, float py, float x, float y, float w, float h)
{
    return px >= x && px <= x + w && py >= y && py <= y + h;
}

/* Before the portraits: a press on the pictures or the open list, or any
 * press while a list is open, is the lists' -- the portraits never see it. */
static void drop_catch(void)
{
    float tx = limeTouchScreenX[0], ty = limeTouchScreenY[0], x, y, w, h;
    long ch, c1, c2;
    int side, i, mine = 0;

    drop_click = 0;
    if (FE_FadeAdd != 0.0f || tx == -1.0f || limeLastTouchScreenX[0] != -1.0f)
        return;
    for (side = 0; side < 2; side++) {
        if (!drop_side(side, &ch, &c1, &c2))
            continue;
        if (PortDropOpen[side])
            mine = 1;
        for (i = 0; i < 2; i++) {
            drop_cell(side, i, &x, &y, &w, &h);
            if (drop_in(tx, ty, x, y, w, h))
                mine = 1;
        }
    }
    if (!mine)
        return;
    drop_click = 1;
    drop_cx = tx;
    drop_cy = ty;
    limeLastTouchScreenX[0] = tx;       /* taken: not a fresh press below */
}

static void drop_bar(int side, float x, float y, float w, float h, int lit)
{
    float s = h * 0.55f, xy[8], c[16];
    float a0 = lit ? 0.92f : 0.55f, a1 = lit ? 0.55f : 0.18f;
    float r = lit ? 0.04f : 0.62f, g = lit ? 0.04f : 0.62f, b = lit ? 0.06f : 0.66f;
    int i;

    if (side == 0) {                    /* slanted at the left, fading right */
        xy[0] = x + s; xy[1] = y;  xy[2] = x + w; xy[3] = y;
        xy[4] = x + w; xy[5] = y + h;  xy[6] = x;  xy[7] = y + h;
    } else {                            /* mirrored */
        xy[0] = x; xy[1] = y;  xy[2] = x + w - s; xy[3] = y;
        xy[4] = x + w; xy[5] = y + h;  xy[6] = x; xy[7] = y + h;
    }
    for (i = 0; i < 4; i++) {
        int near = side == 0 ? (i == 0 || i == 3) : (i == 1 || i == 2);
        c[i * 4] = r; c[i * 4 + 1] = g; c[i * 4 + 2] = b;
        c[i * 4 + 3] = near ? a0 : a1;
    }
    limeFillQuadGrad(xy, c);
    if (lit) {                          /* a thin light edge along the top */
        float e[8], ec[16];
        float t = h * 0.08f;

        for (i = 0; i < 8; i++)
            e[i] = xy[i];
        e[5] = e[7] = y + t;
        if (side == 0)
            e[6] = x + s - s * (t / h);
        else
            e[4] = x + w - s + s * (t / h);
        for (i = 0; i < 4; i++) {
            int near = side == 0 ? (i == 0 || i == 3) : (i == 1 || i == 2);
            ec[i * 4] = ec[i * 4 + 1] = ec[i * 4 + 2] = 0.85f;
            ec[i * 4 + 3] = near ? 0.7f : 0.0f;
        }
        limeFillQuadGrad(e, ec);
    }
}

static void drop_draw_cell(int side, int i, int open, int over)
{
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    static const float gold[4] = { 1.0f, 0.82f, 0.30f, 1.0f };
    float x, y, w, h, u = FE_HeightScale, gx, ix;
    TEXTURE *t = lime_load_extra_texture(i == 0 ? "ui/outfit.png" : "ui/color.png");
    const char *gl = PortDropGlyph[side][i];

    drop_cell(side, i, &x, &y, &w, &h);
    limeFillRect(x, y, w, h, over || open ? 0.18f : 0.0f, over || open ? 0.18f : 0.0f,
                 over || open ? 0.22f : 0.0f, over || open ? 0.75f : 0.5f);
    /* player one: the button, then the picture; player two mirrored */
    gx = side == 0 ? x + 1.0f * u : x + w - 1.0f * u - 14.0f * u;
    ix = side == 0 ? x + 16.5f * u : x + 1.5f * u;
    if (gl[0])
        nav_glyph(gl, gx, y + 1.0f * u, 14.0f * u);
    if (t)
        limeDrawSprite(t, ix, y + 1.0f * u, 14.0f * u, 14.0f * u,
                       0.0f, 0.0f, 1.0f, 1.0f, open ? gold : white);
    PortNavTarget(x, y, w, h, 0);
}

static void drop_one(int side)
{
    static const float txt[4] = { 0.80f, 0.80f, 0.84f, 1.0f };
    static const float lit_txt[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    static const float worn[4] = { 1.0f, 0.82f, 0.30f, 1.0f };
    long ch, c1, c2;
    int i, j, in = PortDropIn[side], open, hover = -1;
    DropList L;
    float x, y, w, h, u = FE_HeightScale;

    PortDropIn[side] = 0;
    if (!drop_side(side, &ch, &c1, &c2)) {
        PortDropOpen[side] = 0;
        return;
    }
    if (ch != drop_ch[side])            /* another fighter: the list shuts */
        PortDropOpen[side] = 0;
    drop_ch[side] = ch;
    if (FE_FadeAdd != 0.0f)
        in = 0;

    /* port: the right stick turns the colour at once, as before */
    if (PortPadPalette[side] && FE_FadeAdd == 0.0f) {
        drop_items(side, DROP_COLOR, ch, c1, c2, &L);
        drop_take(side, DROP_COLOR, ch, &L, L.chosen ? 0 : 1);
    }
    PortPadPalette[side] = 0;

    /* the buttons: open, move, take, shut */
    for (i = 0; i < 2; i++) {
        int what = i + 1;

        if (!(in & (i == 0 ? DI_OUTFIT : DI_COLOR)))
            continue;
        if (PortDropOpen[side] == what)
            PortDropOpen[side] = 0;
        else {
            drop_items(side, what, ch, c1, c2, &L);
            PortDropOpen[side] = what;
            drop_cur[side] = L.chosen;
        }
        if (Settings[3] != 0)
            limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
        in &= ~(DI_UP | DI_DOWN | DI_OK | DI_BACK);
    }
    open = PortDropOpen[side];

    /* a click (taken from the portraits by drop_catch) */
    if (drop_click) {
        int hit = 0;

        for (i = 0; i < 2 && !hit; i++) {
            drop_cell(side, i, &x, &y, &w, &h);
            if (drop_in(drop_cx, drop_cy, x, y, w, h)) {
                hit = 1;
                if (open == i + 1)
                    open = 0;
                else {
                    open = i + 1;
                    drop_items(side, open, ch, c1, c2, &L);
                    drop_cur[side] = L.chosen;
                }
                if (Settings[3] != 0)
                    limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
            }
        }
        if (!hit && open) {
            drop_items(side, open, ch, c1, c2, &L);
            for (j = 0; j < L.n; j++) {
                drop_row(side, open, j, &x, &y, &w, &h);
                if (drop_in(drop_cx, drop_cy, x, y, w, h)) {
                    drop_take(side, open, ch, &L, j);
                    break;
                }
            }
            open = 0;                   /* a row taken, or a click outside */
        }
        PortDropOpen[side] = open;
    }

    if (open) {
        drop_items(side, open, ch, c1, c2, &L);
        if (drop_cur[side] < 0 || drop_cur[side] >= L.n)
            drop_cur[side] = L.chosen;
        if (in & DI_UP)
            drop_cur[side] = (drop_cur[side] + L.n - 1) % L.n;
        if (in & DI_DOWN)
            drop_cur[side] = (drop_cur[side] + 1) % L.n;
        if ((in & (DI_UP | DI_DOWN)) && Settings[3] != 0)
            limePlaySound(SFXHandle[0x68 / 4], MusicVol[Settings[3]] / 100.0f * 0.5f, 1.0f, 0);
        if (in & DI_OK) {
            drop_take(side, open, ch, &L, drop_cur[side]);
            PortDropOpen[side] = 0;
        } else if (in & DI_BACK)
            PortDropOpen[side] = 0;
        open = PortDropOpen[side];
    }

    /* the pictures, both always; the open one's list beside it */
    for (i = 0; i < 2; i++) {
        int over;

        drop_cell(side, i, &x, &y, &w, &h);
        over = drop_in(PortMouseX, PortMouseY, x, y, w, h);
        drop_draw_cell(side, i, open == i + 1, over);
    }
    if (!open)
        return;
    drop_items(side, open, ch, c1, c2, &L);
    for (j = 0; j < L.n; j++) {
        drop_row(side, open, j, &x, &y, &w, &h);
        if (drop_in(PortMouseX, PortMouseY, x, y, w, h))
            hover = j;
    }
    if (hover >= 0)
        drop_cur[side] = hover;         /* the mouse moves the cursor too */
    for (j = 0; j < L.n; j++) {
        float sc = FE_WidthScale * 0.64f, tw, tx;
        int lit = j == drop_cur[side];
        const float *c = lit ? lit_txt : j == L.chosen ? worn : txt;

        drop_row(side, open, j, &x, &y, &w, &h);
        drop_bar(side, x, y, w, h, lit);
        tw = (float)limeGetStringWidth(&GameFont, L.item[j]) * sc;
        if (tw > w - h * 0.55f - 8.0f * u)  /* a long name: smaller */
            sc *= (w - h * 0.55f - 8.0f * u) / tw, tw = w - h * 0.55f - 8.0f * u;
        tx = side == 0 ? x + h * 0.55f + 5.0f * u : x + w - h * 0.55f - 5.0f * u - tw;
        limeDrawFONT(&GameFont, L.item[j], tx, y + 1.6f * u, 0, sc, c);
    }
}

static void palette_picker(void)
{
    if (GameMode == 0 && CharacterConfirmed != -1)    /* a new ladder */
        PortArcadePalette = PortPaletteOf(0, CharacterConfirmed, -1);
    drop_one(0);
    drop_one(1);
    drop_click = 0;
}

int port_noob_saibot;                   /* port: umk3.ini noob_saibot= */
/* port: umk3.ini human_smoke_cell= -- 1 Human Smoke has his own cell, 0 he
 * stays the original's secret: Smoke's cell held for three seconds */
int port_human_smoke_cell = 1;

/* Port, not in the binary: HUMAN SMOKE's portrait on the select grid, the
 * face alone (drawn in the 48 x 59 the game's sheets keep theirs in), in
 * place of the game's IPADOLDSMOKEPORTRAIT:
 *
 *   1. a mod that gives IPADOLDSMOKEPORTRAIT (an HD pack): NULL, the
 *      game's slot, which takes the mod's;
 *   2. a mod that gives OLDSMOKE_SELECTPORTRAIT (ESSENTIALS);
 *   3. the player's own `aditional textures/smoke.png`.
 *
 * None of them is in the repository: the picture is the arcade's. */
TEXTURE *lime_load_extra_texture(const char *file);
TEXTURE *lime_load_res_picture(const char *file);
int mods_find_texture(const char *stem, char *out, size_t n);

TEXTURE *PortHumanSmokePortrait(void)
{
    static int checked;
    static TEXTURE *t;
    char path[1200];

    if (!checked) {
        checked = 1;
        if (mods_find_texture("IPADOLDSMOKEPORTRAIT", path, sizeof path))
            return NULL;
        if (mods_find_texture("OLDSMOKE_SELECTPORTRAIT", path, sizeof path))
            t = lime_load_res_picture("OLDSMOKE_SELECTPORTRAIT.PNG");
        if (!t)
            t = lime_load_extra_texture("smoke.png");
    }
    return t;
}

long drawCharacterSelection(long sel)
{
    long row, cx;

    if (GameMode != 1 && GameMode != 6)
        opponentCharacter = -1;
    if (GameMode == 6)
        PortNavDual();                  /* port: both pads choose at once */

    SetupLockedCharacters();
    drop_catch();                       /* port: the OUTFIT and COLOR lists */

    /* Port, not in the binary: NOOB SAIBOT ON THE ROSTER (umk3.ini
     * noob_saibot=1; the launcher's PLAY page and the settings
     * menu's GAME tab). SetupLockedCharacters already makes him available
     * (23 = 2); the grid just has no cell for him. He takes the empty cell
     * under Scorpion (Mary), never online (GameMode 1: both machines' grids
     * must match) nor in the one-character mode 2.
     *
     * And HUMAN SMOKE in a cell of his own, under Kitana (Mary), where the
     * binary has him only as Smoke's cell held for three seconds
     * (CS_SMOKE_HOLD): Smoke's cell is Smoke alone then. Offline only,
     * for the same reason. */
    {
        int extra = GameMode != 1 && GameMode != 2;

        CS_Layout[1][6] = CS_Layout2[1][6] = extra && port_noob_saibot ? 23 : -1;
        int cell = extra && port_human_smoke_cell;  /* port: or the secret (Mary) */

        CS_Layout[1][0] = CS_Layout2[1][0] = cell ? CS_SMOKE_GRANT : -1;
        CS_Layout[3][6] = CS_Layout2[3][6] = -1;
        CS_Layout2[3][5] = cell ? CS_SMOKE_CELL : CS_SMOKE_GRANT;
    }

    /* ---- pass one: the portraits ---- */
    for (row = 0; row < CS_ROWS; row++) {
        for (cx = 0; cx < CS_COLS; cx++) {
            long c = CS_Layout[row][cx];
            long avail;
            const float *colour;
            void *portrait;
            long x = 60 + cx * CS_COL_STEP;
            long y = 32 + row * CS_ROW_STEP;

            if (c == -1)
                continue;

            avail = CharacterAvailable[c];

            if (avail == 2) {
                portrait = TowerPortraitTexture[c];
                colour   = col;
            } else if (avail == 1) {
                portrait = TowerPortraitTexture[c];
                colour   = midcol;
            } else {
                portrait = TowerPortraitTexture[CS_UNKNOWN];
                colour   = midcol;
            }

            if (c == CS_SMOKE_GRANT && avail && PortHumanSmokePortrait()) {
                /* port: HUMAN SMOKE's own picture (PortHumanSmokePortrait)
                 * is the face alone, where the game's 64 x 64 sheets keep
                 * theirs in the top-left 48 x 59 -- the cell the border and
                 * the tap test frame -- so it fills that, not the 64 */
                limeDrawSprite(PortHumanSmokePortrait(),
                               FE_X((float)x), FE_Y((float)y),
                               FE_WidthScale * 48.0f, FE_HeightScale * 59.0f,
                               0.0f, 0.0f, 1.0f, 1.0f, colour);
            } else
                limeDrawSprite((TEXTURE *)portrait,
                               FE_X((float)x), FE_Y((float)y),
                               FE_WidthScale * CS_PORTRAIT,
                               FE_HeightScale * CS_PORTRAIT,
                               0.0f, 0.0f, 1.0f, 1.0f, colour);

            limeDrawSprite((TEXTURE *)PortraitBorderTexture,
                           FE_X((float)(cx * CS_COL_STEP + 56)),
                           FE_Y((float)(row * CS_ROW_STEP + 28)),
                           FE_WidthScale * CS_BORDER,
                           FE_HeightScale * CS_BORDER,
                           0.0f, 0.0f, 1.0f, 1.0f, col);

            /* ---- hold on Human Smoke to unlock Smoke ---- */
            /* (port: not where he has a cell of his own, above) */
            if (c == CS_SMOKE_CELL && CS_Layout[1][0] != CS_SMOKE_GRANT) {
                if (PortNavHover                /* port: a pad's highlight */
                    || limeTouchScreenY[0] < FE_Y((float)y)
                    || limeTouchScreenY[0] > FE_Y((float)(row * CS_ROW_STEP + 91))
                    || limeTouchScreenX[0] < FE_X((float)x)
                    || limeTouchScreenX[0] > FE_X((float)(cx * CS_COL_STEP
                                                        + 108))) {
                    SmokeCounter = 0.0f;
                } else {
                    SmokeCounter += 1.0f / limeFPSScaleFactor;

                    if (SmokeCounter > CS_SMOKE_HOLD) {
                        SmokeCounter = 0.0f;
                        c = CS_SMOKE_GRANT;
                        limeLastTouchScreenX[0] = -1.0f;  /* a faked release */
                    }
                }
            }

            if (CharacterAvailable[c] != 0)
                PortNavTarget(FE_X((float)x), FE_Y((float)y),
                              FE_X((float)(cx * CS_COL_STEP + 108)) - FE_X((float)x),
                              FE_Y((float)(row * CS_ROW_STEP + 91)) - FE_Y((float)y), 4);

            /* ---- the tap ---- */
            if (FE_FadeAdd != 0.0f || Character_SelectWait != 0.0f || sel != -1)
                continue;

            if (CharacterAvailable[c] == 0)
                continue;

            if (limeLastTouchScreenX[0] != -1.0f)
                continue;

            if (limeTouchScreenY[0] < FE_Y((float)y)
                || limeTouchScreenY[0] > FE_Y((float)(row * CS_ROW_STEP + 91))
                || limeTouchScreenX[0] < FE_X((float)x)
                || limeTouchScreenX[0] > FE_X((float)(cx * CS_COL_STEP + 108)))
                continue;

            if (GameMode == 6 && PortTag) {
                tag_pick((int)PortNavPick, c);  /* port: TAG TEAM, two a side */
            } else if (GameMode == 6 && PortNavPick == 1 && !PortPractice && !PortVsCpu) {
                /* port: player one's pad or keys pick player one */
                if (c != CharacterSelected)
                    FEPlayer1Offset = CS_SLIDE_START;
                CharacterSelected = c;
                PlayerSelectToggle = 0;
            } else if (GameMode == 6 && PortNavPick == 2 && !PortPractice && !PortVsCpu) {
                opponentCharacter = c;  /* port: and player two's, two */
                PlayerSelectToggle = 1;
            } else if (GameMode == 6 && (PortPractice || PortVsCpu) && PortNavPick
                       && CharacterSelected != -1) {
                opponentCharacter = c;  /* port: training, the pad's cross
                                         * after the first is the rival */
                PlayerSelectToggle = 1;
            } else if (GameMode == 6) {
                if (CharacterSelected == -1) {
                    CharacterSelected  = c;
                    PlayerSelectToggle = 0;
                } else {
                    PlayerSelectToggle ^= 1;

                    if (PlayerSelectToggle != 0) {
                        opponentCharacter = c;
                    } else {
                        if (c != CharacterSelected)
                            FEPlayer1Offset = CS_SLIDE_START;
                        CharacterSelected = c;
                    }
                }
            } else if (CharacterSelected == c && PortNavPick) {
                c = -1;                 /* port: the pad's cross only picks;
                                         * START plays */
            } else if (CharacterSelected == c) {
                CharacterConfirmed = c;

                if (GameMode == 1) {
                    playerCharacter = CharacterSelected;
                    sendCharacterPacket(CharacterSelected);
                    isParent();                 /* answer discarded */
                } else {
                    c = -1;
                }
            } else {
                CharacterSelected = sel;        /* dead -- c is never -1 here */
                CharacterSelected = c;

                if (CharacterConfirmed == -1)
                    FEPlayer1Offset = CS_SLIDE_START;

                if (GameMode == 1) {
                    FEPlayer1Offset = CS_SLIDE_START;
                    playerCharacter = CharacterSelected;
                    sendCharacterPacket(CharacterSelected);
                    isParent();
                }
            }

            /* ---- the click ---- */
            if (Settings[3] == 0 || c == -1)
                continue;

            if (c == 0x18)
                limePlaySound(SFXHandle[0x64 / 4],
                              MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
            else if (c == 0x16)
                limePlaySound(SFXHandle[0x48 / 4],
                              MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
            else if (c == 0x15)
                limePlaySound(SFXHandle[0x20 / 4],
                              MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
            else
                limePlaySound(SFXHandle[0x10 / 4] + c,
                              MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
        }
    }

    /* ---- pass two: the highlights, on top ---- */
    for (row = 0; row < CS_ROWS; row++) {
        for (cx = 0; cx < CS_COLS; cx++) {
            long a = CS_Layout[row][cx];
            long b = CS_Layout2[row][cx];
            long hx = 60 + cx * CS_COL_STEP;
            long hy = 32 + row * CS_ROW_STEP;
            long tx = 84 + cx * CS_COL_STEP;
            long y1 = 44 + row * CS_ROW_STEP;
            long y2 = 64 + row * CS_ROW_STEP;
            long mine, theirs;

            if (a == -1)
                continue;

            mine   = (CharacterSelected != -1
                      && (CharacterSelected == a || CharacterSelected == b));
            theirs = (opponentCharacter != -1
                      && (opponentCharacter == a || opponentCharacter == b));
            if (GameMode == 6 && PortTag) {     /* port: TAG TEAM, the partners too */
                mine   |= PortTagTeam[0][1] != -1
                          && (PortTagTeam[0][1] == a || PortTagTeam[0][1] == b);
                theirs |= PortTagTeam[1][1] != -1
                          && (PortTagTeam[1][1] == a || PortTagTeam[1][1] == b);
            }

            if (GameMode == 6 || (GameMode == 1 && isParent())) {
                if (mine) {
                    DrawRedHighlight(hx, hy, 0x30, 0x3c, 4);
                    limeDrawFONT(&GameFont, "1", FE_X((float)tx),
                                 FE_Y((float)y1), 1, FE_WidthScale, fontcol);
                }
                if (theirs) {
                    DrawGreenHighlight(hx, hy, 0x30, 0x3c, 4);
                    limeDrawFONT(&GameFont, "2", FE_X((float)tx),
                                 FE_Y((float)y2), 1, FE_WidthScale, fontcol);
                }
            } else if (GameMode == 1) {
                /* the child paints itself green -- see the header */
                if (mine) {
                    DrawGreenHighlight(hx, hy, 0x30, 0x3c, 4);
                    limeDrawFONT(&GameFont, "2", FE_X((float)tx),
                                 FE_Y((float)y2), 1, FE_WidthScale, fontcol);
                }
                if (theirs) {
                    DrawRedHighlight(hx, hy, 0x30, 0x3c, 4);
                    limeDrawFONT(&GameFont, "1", FE_X((float)tx),
                                 FE_Y((float)y1), 1, FE_WidthScale, fontcol);
                }
            } else if (mine) {
                DrawRedHighlight(hx, hy, 0x30, 0x3c, 4);   /* no label */
            }
        }
    }

    /* ---- the two fighters ---- */
    if (lastopponentCharacter != opponentCharacter)
        FEPlayer2Offset = -CS_SLIDE_START;

    lastopponentCharacter = opponentCharacter;

    FrameCompensationFE += CS_ANIM_RATE / limeFPSScaleFactor;

    while (FrameCompensationFE > 1.0f) {
        AnimateFECharacters(1.0f);      /* always exactly one step */
        FrameCompensationFE -= 1.0f;
    }

    if (CharacterSelected == -1) {
        FEPlayer1Offset = CS_SLIDE_START;
    } else {
        FEPlayer1Offset = (float)((double)FEPlayer1Offset
                                  + CS_SLIDE_IN / (double)limeFPSScaleFactor);
        if (FEPlayer1Offset < 0.0f)
            FEPlayer1Offset = 0.0f;
    }

    if (opponentCharacter == -1) {
        FEPlayer2Offset = -CS_SLIDE_START;
    } else {
        FEPlayer2Offset = (float)((double)FEPlayer2Offset
                                  + CS_SLIDE_OUT / (double)limeFPSScaleFactor);
        if (FEPlayer2Offset > 0.0f)
            FEPlayer2Offset = 0.0f;
    }

    RenderFECharacters((GameMode != 1 && CharacterConfirmed != -1)
                       ? CharacterConfirmed : CharacterSelected,
                       opponentCharacter);

    limeSet2DDrawing();
    limeEnableAlphaBlending_Basic();

    palette_picker();                   /* port, not in the binary */

    return CharacterConfirmed;
}


/* ----------------------------------------------------------------- EditButtons
 *
 * armv7 0x000145d8, 3,268 bytes.  **Complete.**
 *
 * The on-screen control editor: drag a button, and if you drop it somewhere it
 * is not allowed it snaps back. Three button layouts (4, 5 and 6 buttons) live
 * in three separate arrays, and every step of this function is written out three
 * times, once per array. That is most of the 3,268 bytes.
 *
 * ### Three states, decided by two globals
 *
 *      LastDraggingButton = DraggingButton;
 *      if (limeTouchScreenX == -1) DraggingButton = -1;
 *
 *      LastDraggingButton == -1   nothing was held -> the pick-up/move sweep
 *      DraggingButton     == -1   the finger just lifted -> validate the drop
 *      otherwise                  still held -> the pick-up/move sweep
 *
 * so the first and third state run the *same* code; only the drop is different.
 *
 * ### Picking up and moving are one loop
 *
 *      for (i = 0; i < 6; i++) {
 *          if (b[i].id == -1 || b[i].x == -1) continue;
 *          if (limeTouchScreenX == -1) continue;
 *          if (hypot(b[i].x - touchX, b[i].y - touchY) < ButtonSize * 0.5) {
 *              if (held == -1) { remember b[i].x, b[i].y; held = i; }
 *          } else if (held != i) continue;
 *          b[held].x = (int)touchX;  b[held].y = (int)touchY;
 *      }
 *
 * -- the same pass grabs the button under the finger and moves whichever button
 * is already grabbed, so a fresh press and a continuing drag are one path. The
 * pick-up radius is half a button, measured with a real `vsqrt.f32`.
 *
 * `LastButtonPosX/Y` is written at the *end* of the sweep, every frame, from the
 * position recorded when the button was picked up. That is what the snap-back
 * restores.
 *
 * ### Dropping validates against every other button and against the edges
 *
 *      for (i = 0; i < 6; i++) {
 *          if (i == held || b[i].id == -1 || b[i].x == -1) continue;
 *          if (hypot(b[i].x - b[held].x, b[i].y - b[held].y) < ButtonSize - 2)
 *              reject = 1;
 *      }
 *
 * -- note `ButtonSize - 2`, not `ButtonSize`: two buttons may sit exactly two
 * units closer than touching before the drop is refused. Then the same four edge
 * tests the live overlay uses, and if anything rejected:
 *
 *      b[held].x = LastButtonPosX;  b[held].y = LastButtonPosY;
 *
 * Both outcomes then fall back into the move sweep, which does nothing because
 * the touch has already been released.
 *
 * ### The four bounds, and the red bands that show them
 *
 *      x <  FE_W(200)                    too far left
 *      x >  screenWidth  - size / 2      too far right
 *      y >  screenHeight - size / 2      too far down
 *      y <  FE_H(48) + size / 2          too far up
 *
 * and while a button is held out of bounds the forbidden area is painted in four
 * `limeFillRect` calls at `(1, 0, 0, 0.4)`. `FE_W(200)` is a wide left margin --
 * on a 480-wide screen that is the left 200 units, reserved for the stick.
 *
 * The four bands do not all use the same transform for the same number: the top
 * band's height uses `FE_H(48)` and the right band's origin uses **`FE_W(48)`**
 * for what is a vertical measurement. On 4:3, where the two scales are equal,
 * they agree; anywhere else the right band starts in the wrong place.
 *
 * ### Layout 6 checks one bound fewer, in one place
 *
 * When no button is held the code still runs a bounds check to decide whether to
 * paint -- and for layout 6 that check is only the top edge, where layouts 4 and
 * 5 get all four. With nothing held the result is discarded anyway (the paint
 * needs `held != -1`), so it is dead either way.
 */

#define EB_BUTTONS      6
#define EB_STRIDE       20
#define EB_LEFT_MARGIN  200.0f
#define EB_TOP_MARGIN   48.0f
#define EB_BAND_R       1.0f
#define EB_BAND_G       0.0f
#define EB_BAND_B       0.0f
#define EB_BAND_A       0.4f
#define EB_DROP_SLACK   2.0f

/* Twenty bytes an entry, six entries: the three CustomButtonsPos arrays above
 * are declared as 0x78 bytes of blob and this is their shape. */
typedef struct CUSTOMBUTTON {
    long x;                             /* 0x00 */
    long y;                             /* 0x04 */
    long size;                          /* 0x08 */
    long pad;                           /* 0x0c -- not read here */
    long id;                            /* 0x10, -1 for an unused slot */
} CUSTOMBUTTON;

extern long  DraggingButton;            /* 0x00100f80 */
extern long  LastDraggingButton;        /* 0x00100f7c */
extern long  LastButtonPosX;            /* 0x00185d50 */
extern long  LastButtonPosY;            /* 0x00185d54 */
extern float  ButtonSize;               /* pointer slot -> 0x0014ff48 */

/* `vsqrt.f32`, one instruction -- not a call. Declared so the C says what the
 * instruction does. */
float sqrtf(float x);

/* The binary writes the same code out once per layout; this is the choice it
 * makes each time, and a layout that is not 4, 5 or 6 does nothing at all. */
static CUSTOMBUTTON *EB_Layout(long layout)
{
    if (layout == 4)
        return (CUSTOMBUTTON *)CustomButtonsPos4;
    if (layout == 5)
        return (CUSTOMBUTTON *)CustomButtonsPos5;
    if (layout == 6)
        return (CUSTOMBUTTON *)CustomButtonsPos6;
    return 0;
}

/* Port, not in the binary: the editor's controls for the chosen button or
 * the stick (PortEditSel 6), top centre between SAVE and CANCEL: RESET, and
 * two bars, k 0 the opacity and k 1 the size. */
extern float JSIZE;
extern long  JoystickStatePosX, JoystickStatePosY;
static int   PortStickDrag;

/* This layout's stick record, filled with the game's place and size the
 * first time it is touched. */
static long *PortEditStick(void)
{
    long *st;

    if (Settings[4] < 4 || Settings[4] > 6)
        return 0;
    st = PortStick[Settings[4] - 4];
    if (st[2] <= 0) {
        st[0] = (long)ButtonSize;
        st[1] = (long)((float)limeScreenHeight - ButtonSize);
        st[2] = (long)ButtonSize;
    }
    return st;
}

static int PortEditBar(int k, float *x, float *y, float *w, float *h)
{
    CUSTOMBUTTON *b = EB_Layout(Settings[4]);

    *x = (float)FE_X(150.0f);
    *y = (float)FE_Y(62.0f + 36.0f * k);
    *w = (float)FE_W(180.0f);
    *h = (float)FE_H(8.0f);
    if (b == 0)
        return 0;
    if (PortEditSel == 6)
        return 1;
    return PortEditSel >= 0 && PortEditSel < EB_BUTTONS
        && b[PortEditSel].id != -1 && b[PortEditSel].x != -1;
}

static void PortEditReset(float *x, float *y, float *w, float *h)
{
    *w = (float)FE_W(110.0f);
    *h = (float)FE_H(26.0f);
    *x = (float)FE_X(240.0f) - *w * 0.5f;
    *y = (float)FE_Y(4.0f);
}

/* Which bar (0 or 1) the point is on, 2 for RESET, -1 for none. */
static int PortEditBarAt(float tx, float ty)
{
    float x, y, w, h;
    int k;

    for (k = 0; k < 2; k++)
        if (PortEditBar(k, &x, &y, &w, &h)
            && tx >= x - FE_W(10.0f) && tx <= x + w + FE_W(10.0f)
            && ty >= y - FE_H(12.0f) && ty <= y + h + FE_H(12.0f))
            return k;
    PortEditReset(&x, &y, &w, &h);
    if (tx >= x && tx <= x + w && ty >= y && ty <= y + h)
        return 2;
    return -1;
}

static int PortAlphaBarHit(float tx, float ty)
{
    return PortEditBarAt(tx, ty) != -1;
}

/* The stick in the editor: picked up where no button is, moved while held,
 * kept whole on the screen when let go. Runs after the buttons' sweep. */
static void PortEditStickDrag(long held, float tx, float ty)
{
    long *st;
    float dx, dy;

    if (tx == -1.0f) {
        if (PortStickDrag && (st = PortEditStick()) != 0) {
            long h2 = st[2];
            if (st[0] < h2) st[0] = h2;
            if (st[0] > limeScreenWidth - h2) st[0] = limeScreenWidth - h2;
            if (st[1] < h2) st[1] = h2;
            if (st[1] > limeScreenHeight - h2) st[1] = limeScreenHeight - h2;
        }
        PortStickDrag = 0;
        return;
    }
    if (!PortStickDrag) {
        if (held != -1 || LastDraggingButton != -1 || PortAlphaBarHit(tx, ty))
            return;
        st = PortEditStick();
        if (st == 0)
            return;
        dx = tx - (float)st[0];
        dy = ty - (float)st[1];
        if (sqrtf(dx * dx + dy * dy) >= (float)st[2])
            return;
        PortStickDrag = 1;
        PortEditSel = 6;
    }
    st = PortEditStick();
    st[0] = (long)tx;
    st[1] = (long)ty;
}

/* One bar at fraction f, with its label and value above it. */
static void PortEditBarDraw(int k, float f, const char *label, long pct)
{
    float x, y, w, h;
    char s[32];

    PortEditBar(k, &x, &y, &w, &h);
    limeFillRect(x, y, w, h, 0.0f, 0.0f, 0.0f, 0.6f);
    limeFillRect(x, y, w * f, h, 1.0f, 0.85f, 0.0f, 1.0f);
    limeFillRect(x + w * f - FE_W(2.0f), y - FE_H(3.0f),
                 FE_W(4.0f), h + FE_H(6.0f), 1.0f, 1.0f, 1.0f, 1.0f);
    limeDrawFONT(&GameFont, label, (float)FE_X(236.0f),
                 y - FE_H(22.0f), 2, FE_WidthScale, fontcol);
    snprintf(s, sizeof s, "%d%%", (int)pct);
    limeDrawFONT(&GameFont, s, (float)FE_X(244.0f),
                 y - FE_H(22.0f), 0, FE_WidthScale, fontcol);
}

/* RESET (this layout back to the game's: places, sizes, opacities, the
 * stick), the chosen button or stick framed, and its two bars: the opacity
 * (the game's OPACITY word), 10 to 100 %, and the size, 50 to 200 % of the
 * game's. A press or a drag on a bar sets it. */
void PortAlphaBarDraw(void)
{
    static const char *const def[3] = { DEFAULT_CustomButtonsPos4,
                                        DEFAULT_CustomButtonsPos5,
                                        DEFAULT_CustomButtonsPos6 };
    CUSTOMBUTTON *b = EB_Layout(Settings[4]);
    int es = Language[0] == 'E' && Language[1] == 'S';
    float x, y, w, h, hs, k, f, cx, cy;
    long *a, *sz, v, pct, l = Settings[4] - 4;
    int on;

    if (b == 0)
        return;

    PortEditReset(&x, &y, &w, &h);
    limeFillRect(x, y, w, h, 0.0f, 0.0f, 0.0f, 0.6f);
    limeDrawFONT(&GameFont, es ? "REINICIAR" : "RESET", (float)FE_X(240.0f),
                 y + FE_H(3.0f), 1, FE_WidthScale, fontcol);
    if (limeTouchScreenX[0] == -1.0f && LastDraggingButton == -1
        && !PortStickDrag
        && PortEditBarAt(limeLastTouchScreenX[0], limeLastTouchScreenY[0]) == 2
        && limeLastTouchScreenX[0] != -1.0f) {
        memcpy(b, def[l], 0x78);
        memset(PortButtonAlpha[l], 0, sizeof PortButtonAlpha[l]);
        memset(PortStick[l], 0, sizeof PortStick[l]);
        PortEditSel = -1;
        limeLastTouchScreenX[0] = -1.0f;    /* once a release */
    }

    if (!PortEditBar(0, &x, &y, &w, &h))
        return;
    if (PortEditSel == 6) {
        long *st = PortEditStick();
        a  = &st[3];
        sz = &st[2];
        cx = (float)st[0];
        cy = (float)st[1];
        hs = (float)st[2] + 2.0f;
    } else {
        a  = &PortButtonAlpha[l][PortEditSel];
        sz = &b[PortEditSel].size;
        cx = (float)b[PortEditSel].x;
        cy = (float)b[PortEditSel].y;
        hs = b[PortEditSel].size * 0.5f + 2.0f;
    }
    on = limeTouchScreenX[0] != -1.0f && DraggingButton == -1 && !PortStickDrag
       ? PortEditBarAt(limeTouchScreenX[0], limeTouchScreenY[0]) : -1;
    if (on == 0 || on == 1) {
        PortEditBar(on, &x, &y, &w, &h);
        f = (limeTouchScreenX[0] - x) / w;
        f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
        if (on == 0)
            *a = 10 + (long)(f * 18.0f + 0.5f) * 5;
        else {
            long *px = PortEditSel == 6 ? PortEditStick()
                     : &b[PortEditSel].x;   /* x, y: the first two words */
            long h2;

            *sz = (long)(ButtonSize * (50 + (long)(f * 30.0f + 0.5f) * 5)
                         / 100.0f);
            h2 = PortEditSel == 6 ? *sz : *sz / 2;     /* kept on the screen */
            if (px[0] < h2) px[0] = h2;
            if (px[0] > limeScreenWidth - h2) px[0] = limeScreenWidth - h2;
            if (px[1] < h2) px[1] = h2;
            if (px[1] > limeScreenHeight - h2) px[1] = limeScreenHeight - h2;
            cx = (float)px[0];
            cy = (float)px[1];
            hs = (PortEditSel == 6 ? (float)*sz : *sz * 0.5f) + 2.0f;
        }
    }
    v   = *a ? *a : PortEditSel == 6 ? 100
        : Settings[6] == 1 ? 75 : Settings[6] == 2 ? 100 : 50;
    pct = ButtonSize > 0.0f ? (long)(*sz * 20.0f / ButtonSize + 0.5f) * 5 : 100;

    k = FE_W(1.5f);
    limeFillRect(cx - hs, cy - hs, hs * 2, k, 1.0f, 0.85f, 0.0f, 1.0f);
    limeFillRect(cx - hs, cy + hs - k, hs * 2, k, 1.0f, 0.85f, 0.0f, 1.0f);
    limeFillRect(cx - hs, cy - hs, k, hs * 2, 1.0f, 0.85f, 0.0f, 1.0f);
    limeFillRect(cx + hs - k, cy - hs, k, hs * 2, 1.0f, 0.85f, 0.0f, 1.0f);

    PortEditBarDraw(0, (v - 10) / 90.0f, GameText(0xe6), v);
    PortEditBarDraw(1, (pct < 50 ? 0 : pct > 200 ? 150 : pct - 50) / 150.0f,
                    es ? "TAMA\xd1O" : "SIZE", pct);
}

static long EB_OutOfBounds(const CUSTOMBUTTON *b)
{
    long half = b->size / 2;
    long bad  = 0;

    if ((float)b->x < FE_W(EB_LEFT_MARGIN))
        bad = 1;
    if (b->x > limeScreenWidth - half)
        bad = 1;
    if (b->y > limeScreenHeight - half)
        bad = 1;
    if ((float)b->y < (float)half + FE_H(EB_TOP_MARGIN))
        bad = 1;

    return bad;
}

void EditButtons(void)
{
    CUSTOMBUTTON *b;
    long  layout, held, i;
    long  pickedX, pickedY;
    float touchX, touchY;
    float half;

    if (Settings[5] == 0)
        return;

    LastDraggingButton = DraggingButton;

    touchX = limeTouchScreenX[0];
    if (touchX == -1.0f)
        DraggingButton = -1;

    /* Port, not in the binary: a button goes wherever it is dropped, only
     * kept whole on the screen; no snap-back, no red area (the binary's
     * check is kept below, unused). */
    if (LastDraggingButton != -1 && DraggingButton == -1) {
        b    = EB_Layout(Settings[4]);
        held = LastDraggingButton;
        if (b != 0) {
            long h2 = b[held].size / 2;

            if (b[held].x < h2) b[held].x = h2;
            if (b[held].x > limeScreenWidth - h2) b[held].x = limeScreenWidth - h2;
            if (b[held].y < h2) b[held].y = h2;
            if (b[held].y > limeScreenHeight - h2) b[held].y = limeScreenHeight - h2;
        }
    }

    /* ---- the drop: validate, and snap back if anything objects ---- */
    if (0 && LastDraggingButton != -1 && DraggingButton == -1) {
        long reject = 0;

        layout = Settings[4];
        b      = EB_Layout(layout);
        held   = LastDraggingButton;

        if (b != 0) {
            float apart = ButtonSize - EB_DROP_SLACK;

            for (i = 0; i < EB_BUTTONS; i++) {
                float dx, dy;

                if (i == held || b[i].id == -1 || b[i].x == -1)
                    continue;

                dx = (float)(b[i].x - b[held].x);
                dy = (float)(b[i].y - b[held].y);

                if (sqrtf(dx * dx + dy * dy) < apart)
                    reject = 1;
            }

            if (EB_OutOfBounds(&b[held]))
                reject = 1;

            if (reject) {
                b[held].x = LastButtonPosX;
                b[held].y = LastButtonPosY;
            }
        }
        /* and fall into the sweep below, which does nothing: the touch is gone */
    }

    /* ---- the sweep: pick a button up, and move whichever one is held ---- */
    layout  = Settings[4];
    b       = EB_Layout(layout);
    held    = DraggingButton;
    half    = ButtonSize * 0.5f;
    pickedX = LastButtonPosX;
    pickedY = LastButtonPosY;
    touchY  = limeTouchScreenY[0];
    if (b != 0 && !PortStickDrag) {     /* port: not while the stick moves */
        for (i = 0; i < EB_BUTTONS; i++) {
            float dx, dy;

            if (b[i].id == -1 || b[i].x == -1)
                continue;

            if (touchX == -1.0f)
                continue;

            /* port: a press on the opacity bar is the bar's, not a pick-up */
            if (held == -1 && PortAlphaBarHit(touchX, touchY))
                continue;

            dx = (float)b[i].x - touchX;
            dy = (float)b[i].y - touchY;

            /* port: each button by its own size (the editor resizes) */
            if (sqrtf(dx * dx + dy * dy) < b[i].size * 0.5f) {
                if (held == -1) {
                    pickedX = b[i].x;       /* where it came from */
                    pickedY = b[i].y;
                    held    = i;
                    PortEditSel = i;    /* port: the bar's button */
                }
            } else if (held != i) {
                continue;
            }

            b[held].x = (long)touchX;
            b[held].y = (long)touchY;
        }
    }

    LastButtonPosY = pickedY;
    LastButtonPosX = pickedX;
    DraggingButton = held;
    PortEditStickDrag(held, touchX, touchY);    /* port: the stick too */

    /* ---- the forbidden area, while a button is held outside it ---- */
    if (held == -1 || b == 0 || 1)      /* port: no forbidden area, see above */
        return;

    if (!EB_OutOfBounds(&b[held]))
        return;

    {
        /* The bands measure against CustomButtonsPos4[0] whatever the layout --
         * the drawing code is written once and never re-reads the array. */
        const CUSTOMBUTTON *m = (const CUSTOMBUTTON *)CustomButtonsPos4;
        long half2 = m[0].size / 2;

        /* left */
        limeFillRect(0.0f, 0.0f,
                     FE_W(EB_LEFT_MARGIN), (float)limeScreenHeight,
                     EB_BAND_R, EB_BAND_G, EB_BAND_B, EB_BAND_A);

        /* top */
        limeFillRect(FE_W(EB_LEFT_MARGIN), 0.0f,
                     (float)limeScreenWidth - FE_W(EB_LEFT_MARGIN),
                     (float)half2 + FE_H(EB_TOP_MARGIN),
                     EB_BAND_R, EB_BAND_G, EB_BAND_B, EB_BAND_A);

        /* bottom */
        limeFillRect(FE_W(EB_LEFT_MARGIN),
                     (float)(limeScreenHeight - half2),
                     (float)limeScreenWidth - FE_W(EB_LEFT_MARGIN),
                     (float)half2,
                     EB_BAND_R, EB_BAND_G, EB_BAND_B, EB_BAND_A);

        /* right -- FE_W where the others use FE_H; see the header */
        limeFillRect((float)(limeScreenWidth - half2),
                     (float)half2 + FE_W(EB_TOP_MARGIN),
                     (float)half2,
                     (float)(limeScreenHeight - m[0].size)
                     - FE_W(EB_TOP_MARGIN),
                     EB_BAND_R, EB_BAND_G, EB_BAND_B, EB_BAND_A);
    }
}


/* ----------------------------------------------------- FE_Task_Select_Treasure
 *
 * armv7 0x000109c0, 3,596 bytes.  **Complete.**
 *
 * The reward screen after a tower run: the same ten-tile row `FE_Task_Treasure`
 * draws, but here you *pick* one, and how many of them are on offer depends on
 * how far you got.
 *
 * ### The difficulty you finished on decides how many tiles are live
 *
 *      LastDestiny == 0   1 tile
 *                 == 1   4
 *                 == 2   9
 *      anything else     10
 *
 * The other tiles are still drawn, in `semicol` / `semidarkcol` instead of
 * `col` / `darkcol`, so the whole row is always visible and the unreachable part
 * of it is simply dimmer.
 *
 * ### Slot 0 is not a treasure -- it is the ending for your character
 *
 * Every test that reads `TreasureGained[i]` for `i != 0` reads
 * `EndingsGained[PLAYER1MODEL]` for `i == 0` instead, and claiming slot 0 sets
 * that flag rather than a treasure flag. Claiming it then counts the whole
 * endings table, and if more than 22 of the 23 are set it grants
 * `TreasureGained[0]` as well -- the "see every ending" reward, awarded from
 * here rather than from wherever the endings are viewed.
 *
 * ### Picking one fires all ten particles, not the one you picked
 *
 *      TreasureSelected = i;
 *      ...grant it...
 *      for (k = 0; k < 10; k++) KodeSelectorParticle[k] = 0.001f;
 *
 * `FE_Task_Treasure` kicks off only the tile that was tapped. This one lights
 * the whole row at once.
 *
 * ### The particles only ever advance after something is picked
 *
 * While `TreasureSelected == -1` the frame goes straight from the row's tap
 * handling to the tile draw and skips the advance entirely. Since nothing sets a
 * particle before a pick, that costs nothing -- but it means the advance and the
 * tap test are mutually exclusive, which is why the tile-drawing code appears
 * twice in the binary and one of the two copies is only reached the long way
 * round.
 *
 * ### The red box behind the portrait is filled with FE_WidthScale as its red
 *
 *      limeFillRect(WS * 212, HS * 54, WS * 52, HS * 63,
 *                   FE_WidthScale, 0, 0, 1.0f);
 *
 * The colour argument is the *scale factor*, not a constant. On a 480-wide
 * screen `FE_WidthScale` is 1.0 and the box is pure red, which is why it was
 * never noticed; on anything wider it is brighter than full red and on anything
 * narrower it is darker. Transcribed as written -- a port should use 1.0f.
 *
 * ### Leaving takes 300 units, and the destination depends on what you picked
 *
 *      if (TreasureSelected != -1 || everything claimed)      0x113ba
 *          TreasureSelectTime += 1 / limeFPSScaleFactor;
 *
 *      once past 300:
 *          picked -1, 0, 2 or 3   -> unwind to the tower, save, and stop
 *          anything else          -> fade out into GameMode 5 with
 *                                    TreasurePlayed = TreasureSelected + 1
 *
 * The clock starts once a tile is picked (or at once, when this run's lot was
 * already claimed and there is nothing to pick): `r3 = (sel == -1) ? allDone
 * : 1` at 0x113ba. Transcribed inverted, the clock stopped at the pick and the
 * screen never left (Mary, 2026-10-09). Slots 0, 2 and 3 have nothing to play
 * and go back to the tower; the others fade into GameMode 5.
 *
 * ### Three different bottom lines
 *
 *      all ten claimed        GameText(0x4e)
 *      this run's lot claimed GameText(0x4d)
 *      otherwise              GameText(0x4f) and GameText(0x50), plus
 *                             GameText(0x4c) while nothing is picked
 */

#define ST_TILES        10
#define ST_ATLAS_COL    5
#define ST_CELL         48
#define ST_ROW_Y        140.0f
#define ST_BAND_TOP     124.0f
#define ST_BAND_BOT     204.0f
#define ST_U            0.1875f
#define ST_V            0.375f
#define ST_PART_STEP    0.05
#define ST_PART_ON      0.001f
#define ST_PART_MOVE    24.0f
#define ST_ENDINGS      23
#define ST_ALL_ENDINGS  22
#define ST_TIMEOUT      300.0f
#define ST_FADE_STEP    -0.033333335f

extern long   LastDestiny;              /* pointer slot -> 0x0014e210 */
extern long   PLAYER1MODEL;             /* pointer slot -> 0x0014e1b4 */
extern long   TreasureSelected;         /* 0x00101160 */
extern float  TreasureSelectTime;       /* 0x0010118c */

void SaveUnclaimedTreasure(long which);

void FE_Task_Select_Treasure(void)
{
    long  count, claimed = 0, i, x, n = 0, allDone;

    if (LastDestiny == 0)
        count = 1;
    else if (LastDestiny == 1)
        count = 4;
    else if (LastDestiny == 2)
        count = 9;
    else
        count = ST_TILES;

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     0, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    DrawAnimAsSprite((long)((float)limeScreenWidth
                            + FE_WidthScale * -128.0f),
                     0, FE_WidthScale, 0x80,
                     0x80, (long)(uintptr_t)SpotlightTextures,
                     spotlight_SpriteDef, spotlight_Anim,
                     1, (long)GameCounter,
                     0, spotlight_Anim[0] - 1, 1, col);

    limeEnableAlphaBlending_Basic();

    /* the red component is FE_WidthScale, not 1.0f -- see the header */
    limeFillRect(FE_XC + FE_WidthScale * 212.0f, FE_HeightScale * 54.0f,
                 FE_WidthScale * 52.0f, FE_HeightScale * 63.0f,
                 FE_WidthScale, 0.0f, 0.0f, 1.0f);

    limeDrawSprite((TEXTURE *)TowerPortraitTexture[Character1],
                   FE_XC + FE_WidthScale * 214.0f, FE_HeightScale * 56.0f,
                   FE_WidthScale * 64.0f, FE_HeightScale * 64.0f,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    for (i = 0, x = 0; i < ST_TILES; i++, x += ST_CELL) {
        long  gained;
        float u, v, t;
        const float *colour;

        gained = (i != 0) ? TreasureGained[i]
                          : EndingsGained[PLAYER1MODEL];

        if (TreasureSelected == -1) {
            if (gained)
                claimed++;

            /* port: the pad's highlight stops on the tiles on offer, as on
             * the roster, framing the picture (x 2..46, y 6..42 of a cell) */
            if (i < count && gained == 0)
                PortNavTarget(FE_XC + FE_WidthScale * (float)(x + 2),
                              FE_HeightScale * (ST_ROW_Y + 6.0f),
                              FE_WidthScale * 44.0f,
                              FE_HeightScale * 36.0f, 4);

            /* ---- the tap, for the tiles this run actually offers ---- */
            if (i < count && gained == 0
                && limeLastTouchScreenX[0] == -1.0f
                && limeTouchScreenY[0] >= FE_HeightScale * ST_BAND_TOP
                && limeTouchScreenY[0] <= FE_HeightScale * ST_BAND_BOT
                && limeTouchScreenX[0] >= FE_XC + FE_WidthScale * (float)x
                && limeTouchScreenX[0] <= FE_XC + FE_WidthScale
                                        * (float)(x + ST_CELL)) {
                long k;

                TreasureSelected = i;

                if (i != 0) {
                    TreasureGained[i] = 1;
                } else {
                    long e, seen = 0;

                    EndingsGained[PLAYER1MODEL] = 1;

                    for (e = 0; e < ST_ENDINGS; e++)
                        if (EndingsGained[e])
                            seen++;

                    if (seen > ST_ALL_ENDINGS)
                        TreasureGained[0] = 1;   /* saw every ending */
                }

                for (k = 0; k < ST_TILES; k++)   /* the WHOLE row lights up */
                    KodeSelectorParticle[k] = ST_PART_ON;
            }
        } else if (KodeSelectorParticle[i] != 0.0f) {
            KodeSelectorParticle[i] =
                (float)((double)KodeSelectorParticle[i]
                        + ST_PART_STEP / (double)limeFPSScaleFactor);

            if (KodeSelectorParticle[i] >= 1.0f)
                KodeSelectorParticle[i] = 0.0f;
        }

        /* ---- the tile ---- */
        u = (float)((double)((i % ST_ATLAS_COL) * ST_CELL) * 0.00390625);
        v = (float)((double)((i / ST_ATLAS_COL) * ST_CELL) * 0.0078125);

        colour = 0;

        if (TreasureSelected == -1) {
            if (i < count)
                colour = gained ? darkcol : col;
            else
                colour = gained ? semidarkcol : semicol;
        } else if (TreasureSelected == i) {
            colour = col;
        }

        if (colour != 0)
            limeDrawSprite((TEXTURE *)KodesTexture,
                           FE_XC + FE_WidthScale * (float)x,
                           FE_HeightScale * ST_ROW_Y,
                           FE_WidthScale * (float)ST_CELL,
                           FE_HeightScale * (float)ST_CELL,
                           u, v, ST_U, ST_V, colour);

        t = KodeSelectorParticle[i];

        if (t != 0.0f) {
            float part[4] = { 1.0f, 1.0f, 1.0f, 1.0f };   /* C.685 0x000ddf5c */

            part[3] = 1.0f - t;

            limeDrawSprite((TEXTURE *)KodesTexture,
                           FE_XC + ((float)x - ST_PART_MOVE * t) * FE_WidthScale,
                           (ST_ROW_Y - ST_PART_MOVE * t) * FE_HeightScale,
                           FE_WidthScale * ((t + 1.0f) * (float)ST_CELL),
                           FE_HeightScale * ((t + 1.0f) * (float)ST_CELL),
                           u, v, ST_U, ST_V, part);
        }
    }

    /* ---- has this run's whole allowance been claimed? ---- */
    for (i = 0; i < count; i++) {
        if (i == 0) {
            if (EndingsGained[PLAYER1MODEL])
                n++;
        } else {
            n += TreasureGained[i];     /* a SUM, not a count */
        }
    }

    allDone = (n == count);

    if (TreasureSelected != -1 || allDone)     /* 0x113ba */
        TreasureSelectTime += 1.0f / limeFPSScaleFactor;

    if (TreasureSelectTime > ST_TIMEOUT) {
        long s = TreasureSelected;

        if ((unsigned long)(s + 1) <= 1 || s == 2 || s == 3) {
            /* nothing to play: unwind to the tower */
            PopAllFETasksDeferred(0);
            GameStarted = 0;
            PopulateTower();
            Destiny = -1;
            Stage   = 0;
            Write_SaveData();
            SaveUnclaimedTreasure(0);
            TreasureSelectTime = 0.0f;

            s = TreasureSelected;
        }

        if (!((unsigned long)(s + 1) <= 1 || s == 2 || s == 3)) {
            FE_FadeAdd   = ST_FADE_STEP;
            FadeMusicOut = 1;
        }

        if (FE_FadeAdd <= 0.0f && FE_Fade == 0.0f) {
            Destiny = -1;
            Stage   = 0;
            Write_SaveData();
            SaveUnclaimedTreasure(0);
            TreasureSelectTime = 0.0f;
            GameMode           = 5;
            TreasurePlayed     = TreasureSelected + 1;
            CurrentTask        = 4;
        }
    }

    /* ---- the bottom line ---- */
    if (claimed == ST_TILES) {
        limeDrawFONT(&GameFont, GameText(0x4e),
                     (float)(limeScreenWidth / 2), FE_HeightScale * 240.0f,
                     1, FE_WidthScale, fontcol);
    } else if (allDone) {
        limeDrawFONT(&GameFont, GameText(0x4d),
                     (float)(limeScreenWidth / 2), FE_HeightScale * 240.0f,
                     1, FE_WidthScale, fontcol);
    } else {
        limeDrawFONT(&GameFont, GameText(0x4f),
                     (float)(limeScreenWidth / 2), FE_HeightScale * 230.0f,
                     1, FE_HeightScale, fontcol);
        limeDrawFONT(&GameFont, GameText(0x50),
                     (float)(limeScreenWidth / 2), FE_HeightScale * 248.0f,
                     1, FE_HeightScale, fontcol);

        if (TreasureSelected == -1)
            limeDrawFONT(&GameFont, GameText(0x4c),
                         (float)(limeScreenWidth / 2),
                         FE_HeightScale * 280.0f,
                         1, FE_HeightScale, fontcol);
    }
}


/* ------------------------------------------- FE_Task_Multiplayer_Versus_Screen
 *
 * armv7 0x00016410, 3,808 bytes.  **Complete.**
 *
 * The network versus screen: the two portraits slide in, a countdown runs, and
 * along the bottom sits a **six-digit kode row that both machines share** -- each
 * side owns three digits and every change is sent over the link. If the opponent
 * pauses, the whole thing is replaced by a wrapped message and an exit target.
 *
 * ### Which portrait is "yours" depends on a speed test, not on who you are
 *
 *      if (isParentBasedOnSpeed() ? isParent() : !isParent())
 *          left = Character1, right = Character2;
 *      else
 *          left = Character2, right = Character1;
 *
 * so the two devices agree on a left/right ordering by combining the real
 * parent/child role with a *separate* speed-derived one. Both machines run this
 * and land on opposite answers, which is what keeps the two screens mirrored.
 *
 * ### The kode row is six digits, not ten, and the gap is in the middle
 *
 *      for (i = 0; i <= 9; i++) {
 *          ...draw digit i...
 *          if (3 <= i && i <= 6) { i++; continue; }   <- skipped, four at once
 *      }
 *
 * Slots 3, 4, 5 and 6 are stepped over, leaving 0, 1, 2 and 7, 8, 9: three
 * digits at each end of the screen with the VS badge between them. The tiles use
 * the same 256x128 `KodesTexture` atlas as `FE_Task_Enter_Kode`, at
 * `FE_X(i * 48)` and `screenHeight - 48 * FE_HeightScale`.
 *
 * ### Only your own three digits answer to a touch, and the range is asymmetric
 *
 *      parent   i <= 4
 *      child    i <= 5
 *
 * -- reached through a chain of `isParent` / `isParentBasedOnSpeed` calls that
 * ends in two different bounds. Since the drawn slots are 0..2 and 7..9, `<= 4`
 * is the low three and `<= 5` is also the low three; the difference never shows.
 *
 * A hit steps the digit `(n + 1) % 10` and sends it:
 *
 *      isParent()  ->  sendKodePacket(&KodeSelector[0], i)
 *      otherwise   ->  sendKodePacket(&KodeSelector[7], i - 7)
 *
 * and `isParentBasedOnSpeed()` is called first to choose between two arms that
 * do exactly the same thing. Then `checkIfKode()` and the tile's particle.
 *
 * ### The countdown is authoritative on one side and echoed on the other
 *
 *      speed-parent:  sendTimerPacket(vsScreenTimer, VSWait);
 *                     vsScreenTimer -= 1 / limeFPSScaleFactor;
 *                     once it passes zero: FadeMusicOut = 1,
 *                     FE_FadeAdd = -1/30, sendMenuPacket(4)
 *      otherwise:     vsScreenTimer -= 1 / limeFPSScaleFactor, and stop at zero
 *
 * so one machine owns the clock and tells the other; the other still counts
 * locally so the display does not stutter between packets. The number shown is
 * `snprintf(buf, 128, "%d", (int)(vsScreenTimer / 60))` at 2.5x scale.
 *
 * ### A paused opponent replaces the screen, and the exit is a bare rectangle
 *
 *      CreateWrappedTextArrays(GameText(0x3bb), MPVersusSplitText, ...);
 *      ...one line every 16 units from FE_Y(48)...
 *      GameText(9) at 2.5x
 *
 *      released, x in (FE_X(160), FE_X(320)), y > FE_Y(272)
 *          -> puts("PRESSED EXIT!");
 *             PopAllFETasksDeferred(0); disableHeartbeat(); endMP();
 *             thisSessionId++; otherPlayerPaused = 0;
 *
 * The `puts` is in retail. The exit target is a plain coordinate box with no
 * button behind it, and the release test here reads `limeTouchScreenX == -1`
 * with the position taken from `limeLastTouchScreenX/Y` -- the opposite spelling
 * from the rest of this file, which tests `limeLastTouchScreenX == -1` and reads
 * `limeTouchScreenX`.
 *
 * ### Leaving into the match
 *
 *      once the fade has run out and neither side is paused:
 *          CurrentTask = 4; checkIfKode(); preprocessPreloadKode();
 *          disableHeartbeat();
 */

#define MVS_DIGITS       10
#define MVS_SKIP_LO      3      /* slots 3..6 are stepped over */
#define MVS_SKIP_HI      6
#define MVS_CELL         48
#define MVS_U            0.1875f
#define MVS_V            0.375f
#define MVS_PART_STEP    0.05
#define MVS_PART_ON      0.001f
#define MVS_PART_MOVE    24.0f
#define MVS_HOLD_FRAMES  30.0f
#define MVS_SLIDE_RATE   16.0f
#define MVS_FADE_STEP    -0.033333335f
#define MVS_BIG_TEXT     2.5f
#define MVS_LOG_MATCH    0x7555
/* Port, not in the binary: a wheel's x on the screen. The host's wheels at the
 * left edge and the guest's at the right, under their portraits, where the
 * binary's FE_X kept the whole row in the middle 480 of a wide screen. */
#define MVS_KX(x)  ((x) < 240.0f ? FE_WidthScale * (x) \
                    :(float)limeScreenWidth - FE_WidthScale * (480.0f - (x)))

extern long  SpritelistReceived;        /* pointer slot -> 0x0010deac */
extern float  limeLastTouchScreenY[];     /* 0x00171b6c, four slots */
extern char  MPVersusSplitText[];       /* 0x00185950, 256 bytes a line */

long isHeartbeatOn(void);
void enableHeartbeat(long seconds);
void disableHeartbeat(void);
void sendTimerPacket(long timer, long wait);
void sendMenuPacket(long which);
void sendKodePacket(const int *digits, long index);   /* KodeSelector is int[] */
void checkIfKode(void);
int  puts(const char *s);
int  snprintf(char *buf, size_t n, const char *fmt, ...);

void FE_Task_Multiplayer_Versus_Screen(void)
{
    char  timerText[128];               /* sp+0x7c */
    long  lines = 0;                    /* sp+0x10c */
    long  left, right, i;

    PortOnlineTeams(1);                 /* port: TAG TEAM online, the fight's sides */

    /* ---- who is drawn on the left ---- */
    if (isParentBasedOnSpeed() ? (isParent() != 0) : (isParent() == 0)) {
        left  = Character1;
        right = Character2;
    } else {
        left  = Character2;
        right = Character1;
    }

    if (characterReported == 0) {
        characterReported = 1;

        if (Character1 >= 0)
            EASDK_LogEventEnumEnumString(MVS_LOG_MATCH, 15,
                                         CharacterNames[Character1], 15,
                                         "Multiplayer");
    }

    charSelectButtonPressed = 0;
    SpritelistReceived     = 0;
    syncCharactersOpponent  = 0;
    syncCharacters          = 0;

    if (GamePaused == 0 && otherPlayerPaused == 0 && isHeartbeatOn() == 0)
        enableHeartbeat(5);

    if (VSAssetsLoaded == 0)
        FE_Task_VS_Screen_Init();

    limeDrawSprite((TEXTURE *)MetalScreenTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    /* the binary puts it at FE_WidthScale * 208, the middle of a 480-wide
     * screen only; centred on the screen as FE_Task_VS_Screen does (port,
     * Mary) */
    limeDrawSprite((TEXTURE *)VSTexture,
                   ((float)limeScreenWidth + FE_WidthScale * -64.0f) * 0.5f,
                   FE_HeightScale * 80.0f,
                   FE_WidthScale * 64.0f, FE_HeightScale * 128.0f,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeEnableAlphaBlending_Additive();

    if (otherPlayerPaused == 0) {
        DrawAnimAsSprite(0, 0, FE_WidthScale, 0x80,
                         0x80, (long)(uintptr_t)SpotlightTextures,
                         spotlight_SpriteDef, spotlight_Anim,
                         0, (long)GameCounter,
                         0, spotlight_Anim[0] - 1, 1, col);

        DrawAnimAsSprite((long)((float)limeScreenWidth
                                + FE_WidthScale * -128.0f),
                         0, FE_WidthScale, 0x80,
                         0x80, (long)(uintptr_t)SpotlightTextures,
                         spotlight_SpriteDef, spotlight_Anim,
                         1, (long)GameCounter,
                         0, spotlight_Anim[0] - 1, 1, col);
    }

    limeEnableAlphaBlending_Basic();

    /* Port, not in the binary: TAG TEAM / SIMUL online, each side's
     * partner behind its point fighter, as the local VERSUS screen draws
     * them (Mary: the online one showed no partners) */
    if (PortTag) {
        int k;
        for (k = 0; k < 2; k++) {
            long pt = k == 0 ? left : right;
            long c = PortTagTeam[pt == Character1 ? 0 : 1][1];
            float w = VS_PORTRAIT * 0.78f;
            float x = k == 0 ? 0.0f - FE_WidthScale * VSScroll + FE_WidthScale * VS_PORTRAIT * 0.52f
                             : (float)limeScreenWidth + FE_WidthScale * VSScroll
                               - FE_WidthScale * (VS_PORTRAIT * 0.52f + w);
            static const float dim[4] = { 0.62f, 0.62f, 0.62f, 1.0f };
            if (c < 0 || c >= VS_BOSS_FIRST)
                continue;
            limeDrawSprite((TEXTURE *)CharacterVSTexture[c], x,
                           (float)limeScreenHeight + FE_HeightScale * -(w * 0.86f),
                           FE_WidthScale * w, FE_HeightScale * w,
                           k == 0 ? VS_EDGE : 1.0f - VS_EDGE, 0.0f,
                           k == 0 ? 1.0f - 2.0f * VS_EDGE : -(1.0f - 2.0f * VS_EDGE), 1.0f, dim);
        }
    }

    /* ---- the two portraits ---- */
    /* The binary draws them through FE_X / FE_W / FE_H, inside the middle
     * 480 of a wide screen; at the screen's edges as FE_Task_VS_Screen has
     * them (port, Mary) */
    limeDrawSprite((TEXTURE *)pal_sheet(PortPaletteOf(0, Character1, Character2), left,
                                        CharacterVSTexture[left], CharacterVSTexture2[left]),
                   0.0f - FE_WidthScale * VSScroll,
                   (float)limeScreenHeight + FE_HeightScale * -256.0f,
                   FE_WidthScale * 256.0f, FE_HeightScale * 256.0f,
                   VS_EDGE, 0.0f, 1.0f - 2.0f * VS_EDGE, 1.0f, col);

    /* (port: the colour picks; the binary's own rule with none) */
    limeDrawSprite((TEXTURE *)pal_sheet(PortPaletteOf(1, Character1, Character2), right,
                                        CharacterVSTexture[right], CharacterVSTexture2[right]),
                   (float)limeScreenWidth + FE_WidthScale * VSScroll
                   + FE_WidthScale * -256.0f,
                   (float)limeScreenHeight + FE_HeightScale * -256.0f,
                   FE_WidthScale * 256.0f, FE_HeightScale * 256.0f,
                   1.0f - VS_EDGE, 0.0f, -(1.0f - 2.0f * VS_EDGE), 1.0f, col);   /* mirrored */

    /* ---- the shared kode row: six digits, 3..6 skipped ---- */
    for (i = 0; i < MVS_DIGITS; i++) {
        long  n;
        float u, v, t;
        long  x = i * MVS_CELL;

        if (GamePaused == 0 && otherPlayerPaused == 0) {
            /* the host's wheels are 0..4, the guest's 6 and up (armv7
             * 0x16b98..0x1708c: four branches on isParent and
             * isParentBasedOnSpeed, one test each) */
            long mine = isParent() ? (i <= 4) : (i > 5);

            if (mine && limeLastTouchScreenX[0] == -1.0f
                && limeTouchScreenY[0] >= (float)limeScreenHeight
                                        + FE_HeightScale * -64.0f
                && limeTouchScreenY[0] <= (float)limeScreenHeight
                                        + FE_HeightScale * 16.0f
                && limeTouchScreenX[0] >= MVS_KX((float)x)
                && limeTouchScreenX[0] <= MVS_KX((float)x) + FE_WidthScale * MVS_CELL) {

                KodeSelector[i] = (KodeSelector[i] + 1) % 10;

                /* isParentBasedOnSpeed() is asked here and both answers
                 * lead to the same pair of calls */
                if (isParent())
                    sendKodePacket(&KodeSelector[0], i);
                else
                    sendKodePacket(&KodeSelector[7], i - 7);

                checkIfKode();
                KodeSelectorParticle[i] = MVS_PART_ON;
            }
        }

        if (KodeSelectorParticle[i] != 0.0f) {
            KodeSelectorParticle[i] =
                (float)((double)KodeSelectorParticle[i]
                        + MVS_PART_STEP / (double)limeFPSScaleFactor);

            if (KodeSelectorParticle[i] >= 1.0f)
                KodeSelectorParticle[i] = 0.0f;
        }

        n = KodeSelector[i];
        u = (float)((double)((n % 5) * MVS_CELL) * 0.00390625);
        v = (float)((double)((n / 5) * MVS_CELL) * 0.0078125);

        limeDrawSprite((TEXTURE *)KodesTexture,
                       MVS_KX((float)x),
                       (float)limeScreenHeight + FE_HeightScale * -48.0f,
                       FE_WidthScale * MVS_CELL, FE_HeightScale * MVS_CELL,
                       u, v, MVS_U, MVS_V, col);

        t = KodeSelectorParticle[i];

        if (t != 0.0f) {
            float part[4] = { 1.0f, 1.0f, 1.0f, 1.0f };  /* C.360 0x000ddfcc */

            part[3] = 1.0f - t;

            limeDrawSprite((TEXTURE *)KodesTexture,
                           MVS_KX((float)x) - FE_WidthScale * MVS_PART_MOVE * t,
                           (float)limeScreenHeight
                           + FE_HeightScale * -48.0f
                           - FE_HeightScale * MVS_PART_MOVE * t,
                           FE_WidthScale * ((t + 1.0f) * (float)MVS_CELL),
                           FE_HeightScale * ((t + 1.0f) * (float)MVS_CELL),
                           u, v, MVS_U, MVS_V, part);
        }

        if (i >= MVS_SKIP_LO && i <= MVS_SKIP_HI)
            i = MVS_SKIP_HI;            /* four slots at once -- see the header */
    }

    /* ---- the slide, shared with FE_Task_VS_Screen ---- */
    if (VSWait > MVS_HOLD_FRAMES)
        VSScroll += -MVS_SLIDE_RATE / limeFPSScaleFactor;

    if (VSScroll <= 0.0f)
        VSScroll = 0.0f;

    VSWait += 1.0f / limeFPSScaleFactor;

    /* ---- handing over into the match ---- */
    if (FE_FadeAdd == 0.0f && FE_Fade == 0.0f
        && otherPlayerPaused == 0 && GamePaused == 0) {
        CurrentTask = 4;
        checkIfKode();
        preprocessPreloadKode();
        disableHeartbeat();
    }

    if (otherPlayerPaused != 0) {
        /* ---- the opponent paused: a wrapped message and a bare exit box ---- */
        CreateWrappedTextArrays(GameText(0x3bb), MPVersusSplitText, &lines,
                                limeScreenWidth - 0x20,
                                &GameFont, FE_WidthScale);

        for (i = 0; i < lines; i++)
            limeDrawFONT(&GameFont, limeUC(&MPVersusSplitText[i * 256]),
                         (float)(limeScreenWidth / 2),
                         FE_Y((float)(i * 16 + 0x30)),
                         1, FE_WidthScale, fontcol);

        limeDrawFONT(&GameFont, GameText(9),
                     (float)(limeScreenWidth / 2),
                     (float)limeScreenHeight + FE_HeightScale * -48.0f,
                     1, FE_WidthScale * MVS_BIG_TEXT, fontcol);

        if (limeTouchScreenX[0] == -1.0f
            && limeLastTouchScreenX[0] > FE_X(160.0f)
            && limeLastTouchScreenX[0] < FE_X(320.0f)
            && limeLastTouchScreenY[0] > FE_Y(272.0f)) {
            puts("PRESSED EXIT!");
            PopAllFETasksDeferred(0);
            disableHeartbeat();
            endMP();
            thisSessionId++;
            otherPlayerPaused = 0;
        }

        return;
    }

    if (GamePaused == 0) {
        /* ---- the clock ---- */
        if (isParentBasedOnSpeed()) {
            sendTimerPacket((long)vsScreenTimer, (long)VSWait);

            if (vsScreenTimer > 0.0f) {
                vsScreenTimer += -1.0f / limeFPSScaleFactor;

                if (vsScreenTimer <= 0.0f) {
                    vsScreenTimer = 0.0f;
                    FadeMusicOut  = 1;
                    FE_FadeAdd    = MVS_FADE_STEP;
                    sendMenuPacket(4);
                }
            }
        } else if (vsScreenTimer > 0.0f) {
            vsScreenTimer += -1.0f / limeFPSScaleFactor;

            if (vsScreenTimer < 0.0f)
                vsScreenTimer = 0.0f;
        }
    }

    /* ---- the number, in whole seconds ---- */
    snprintf(timerText, sizeof timerText, "%d",
             (int)(vsScreenTimer / 60.0f));

    limeDrawFONT(&GameFont, timerText,
                 (float)(limeScreenWidth / 2),
                 (float)limeScreenHeight + FE_HeightScale * -48.0f,
                 1, FE_WidthScale * MVS_BIG_TEXT, fontcol);
}


/* -------------------------------------------------------------- FEInit_LoadABit
 *
 * armv7 0x00003958, 4,284 bytes.  **Complete.**
 *
 * The front end's loader, one slice at a time. The caller passes a step number
 * and gets back 0 for "more to do" and 1 for "finished", so the whole front end
 * can be brought in without ever blocking a frame. Eighty-nine steps, dispatched
 * through a single `tbh [pc, r0, lsl #1]` table at 0x00003964.
 *
 * ### The step numbers are not in loading order
 *
 * Step 0 is the setup, 1..26 pull in the character models, 27..39 the voices,
 * 40 the versus portraits, 44..70 the textures, 71..84 the meshes, 85 the music,
 * 86 the close-out -- and **87 sends a heartbeat while 88 is the one that
 * returns 1**. The table is walked upwards, so the order above is the order the
 * work happens in; the switch arms are simply laid out backwards in the binary,
 * highest case at the lowest address.
 *
 * Steps 41, 42 and 43 do nothing at all, and so does any step above 88. Three
 * dead slots in the middle of the sequence.
 *
 * ### The heartbeat is kicked eight times during the load
 *
 *      heartbeatSetIncoming(9); heartbeatSend();
 *
 * appears at the end of steps 0, 27, 39, 50, 68, 87 and inside two others. A
 * load that takes several seconds would otherwise let a connected peer time out,
 * so the loader pings it between slices. Step 87 exists only to do this.
 *
 * ### `UseLOWAssets` picks between two files at four points
 *
 *      step 40   Versus_Names_LOW / Versus_Names2_LOW  vs  Versus_Names / Versus_Names2
 *      step 48   FENEW1_LOW.PNG        vs  FENEW1.PNG
 *      step 53   FE_GAMEOVER_BOTTOM_LOW / FE_TITLE_BG_LOW  vs  the full-size pair
 *      step 69   FELOGO_LOW.PVR        vs  FELOGO.PVR
 *      step 52   FE_GAMEOVER_TOP_LOW.PNG  vs  FE_GAMEOVER_TOP.PNG
 *      step 70   CS_BG3_LOW.PNG           vs  CS_BG3.PNG
 *
 * -- and in step 40 the test is made **per character**, inside the loop, rather
 * than once outside it.
 *
 * ### Two debug `puts` survived: "F" at step 0 and "G" at step 27
 *
 * Single letters, no newline, straight to stdout. They mark the two ends of the
 * character-model load.
 *
 * ### The voice handles are laid out by character index plus four
 *
 *      SFXHandle[0]        Skdestin
 *      SFXHandle[4 + c]    character c's voice, Kano first
 *
 * which is exactly the `SFXHandle[4] + c` that `drawCharacterSelection` uses to
 * play a click. Indices 1, 2 and 3 are not written by this function.
 */

#define FELOAD_STEPS      89
#define FELOAD_CHARACTERS 26
#define FELOAD_HB_SECS    9

extern long  UseLOWAssets;             /* 0x0010df10 */
extern char  *Versus_Names[];           /* 0x000ffbf4 */
extern char  *Versus_Names2[];          /* 0x000ffe74 */
extern char  *Versus_Names_LOW[];       /* 0x00100140 */
extern char  *Versus_Names2_LOW[];      /* 0x00100420 */

void  LoadFrontEndCharacters(long which);
void *LIME_LoadMeshSet(const char *name, int useLighting);
void *limeLoadTexture(const char *name, long a, long b);
long  limeLoadSound(const char *name);
void  limePlayTune(const char *name, long volume, long loop);
void  limeMemoryReport(const char *tag);
void  EASOC_debugFunc(void);
void  EASOC_FBInit(void);
void  heartbeatSetIncoming(long seconds);
void  heartbeatSend(void);

static void FELoad_Ping(void)
{
    heartbeatSetIncoming(FELOAD_HB_SECS);
    heartbeatSend();
}

int FEInit_LoadABit(long step)
{
    long i;

    switch (step) {
    case 0:
        puts("F");

        if (FE_CurrentTask == 0x2a || FE_CurrentTask == 0x1b)
            FETuneSelection = 1;
        else if (FE_CurrentTask == 0x1c)
            FETuneSelection = 2;
        else
            FETuneSelection = 0;

        EASOC_debugFunc();
        limeMemoryReport("Start OF FRONTEND Init Memory report");
        FELoad_Ping();
        return 0;

    /* ---- 1..26: one character model a step ---- */
    case 1:  case 2:  case 3:  case 4:  case 5:  case 6:  case 7:
    case 8:  case 9:  case 10: case 11: case 12: case 13:
    case 14: case 15: case 16: case 17: case 18: case 19:
    case 20: case 21: case 22: case 23: case 24: case 25:
    case 26:
        LoadFrontEndCharacters(step - 1);
        return 0;

    case 27:
        puts("G");
        FELoad_Ping();
        return 0;

    /* ---- 28..39: the voices, two a step ---- */
    case 28:
        SFXHandle[0]  = limeLoadSound("Skdestin");
        SFXHandle[4]  = limeLoadSound("Skkano");
        return 0;
    case 29:
        SFXHandle[5]  = limeLoadSound("Sksonya");
        SFXHandle[6]  = limeLoadSound("Skjax");
        return 0;
    case 30:
        SFXHandle[7]  = limeLoadSound("Sknitwlf");
        SFXHandle[8]  = limeLoadSound("Sksubz");
        return 0;
    case 31:
        SFXHandle[9]  = limeLoadSound("Skstrkr2");
        SFXHandle[10] = limeLoadSound("Sksindel");
        return 0;
    case 32:
        SFXHandle[11] = limeLoadSound("Sksector");
        SFXHandle[12] = limeLoadSound("Skcyrax");
        return 0;
    case 33:
        SFXHandle[13] = limeLoadSound("Skknglao");
        SFXHandle[14] = limeLoadSound("Skcabal");
        return 0;
    case 34:
        SFXHandle[15] = limeLoadSound("Sksheeva");
        SFXHandle[16] = limeLoadSound("Skshang");
        return 0;
    case 35:
        SFXHandle[17] = limeLoadSound("Skliukng");
        SFXHandle[18] = limeLoadSound("Sksmoke");
        return 0;
    case 36:
        SFXHandle[19] = limeLoadSound("Kitana");
        SFXHandle[20] = limeLoadSound("Jade");
        return 0;
    case 37:
        SFXHandle[21] = limeLoadSound("Malena");
        SFXHandle[22] = limeLoadSound("Scorpion");
        return 0;
    case 38:
        SFXHandle[23] = limeLoadSound("Reptile");
        SFXHandle[24] = limeLoadSound("Skermac");
        return 0;
    case 39:
        SFXHandle[25] = limeLoadSound("Skmotaro");
        FELoad_Ping();
        return 0;

    /* ---- 40: the versus portraits, all twenty-six in one step ---- */
    case 40:
        for (i = 0; i < FELOAD_CHARACTERS; i++) {
            /* the LOW test is made per character, inside the loop */
            if (UseLOWAssets) {
                CharacterVSTexture[i]  = limeLoadTexture(Versus_Names_LOW[i],
                                                         0, 0);
                CharacterVSTexture2[i] = limeLoadTexture(Versus_Names2_LOW[i],
                                                         0, 0);
            } else {
                CharacterVSTexture[i]  = limeLoadTexture(Versus_Names[i], 0, 0);
                CharacterVSTexture2[i] = limeLoadTexture(Versus_Names2[i],
                                                         0, 0);
            }
        }
        return 0;

    case 41:
    case 42:
    case 43:
        return 0;                       /* three dead steps */

    /* ---- 44..53: the front end's own art ---- */
    case 44:
        *GreenFrameTexture = limeLoadTexture("FRAMEGREEN.PNG", 0, 0);
        *RedFrameTexture   = limeLoadTexture("FRAMERED.PNG", 0, 0);
        return 0;
    case 45:
        *FBIconTexture  = limeLoadTexture("FBICON.PNG", 0, 0);
        *FBLoginTexture = limeLoadTexture("LOGIN.PNG", 0, 0);
        return 0;
    case 46:
        *FBLogoutTexture = limeLoadTexture("LOGOUT.PNG", 0, 0);
        *FEBackground   = limeLoadTexture("FE_BG_MARBLE.PNG", 0, 0);
        return 0;
    case 47:
        *FEBits1 = limeLoadTexture("FE_BUTTONS_01.PNG", 0, 0);
        *FEBits2 = limeLoadTexture("FE_BUTTONS_02.PNG", 0, 0);
        return 0;
    case 48:
        *FEBits3 = limeLoadTexture("FE_BUTTONS_03.PNG", 0, 0);
        FENew1Texture = UseLOWAssets
                        ? limeLoadTexture("FENEW1_LOW.PNG", 0, 1)
                        : limeLoadTexture("FENEW1.PNG", 0, 0);
        return 0;
    case 49:
        Vortex1Texture = limeLoadTexture("VORTEX1.PNG", 0, 0);
        Vortex2Texture = limeLoadTexture("VORTEX2.PNG", 0, 0);
        return 0;
    case 50:
        LightningTexture = limeLoadTexture("LIGHTNING.PNG", 0, 0);
        FELoad_Ping();
        KodesTexture = limeLoadTexture("KOMBAT_KODES_TPAGE.PNG", 0, 0);
        return 0;
    case 51:
        SpotlightTextures[1] = limeLoadTexture("SPOTLIGHT_1.PNG", 0, 0);
        SpotlightTextures[0] = limeLoadTexture("SPOTLIGHT_0.PNG", 0, 0);
        return 0;
    case 52:
        MetalScreenTexture = limeLoadTexture("FE_METAL_BG.PNG", 0, 0);
        GameOverTopTexture = UseLOWAssets
                             ? limeLoadTexture("FE_GAMEOVER_TOP_LOW.PNG", 0, 1)
                             : limeLoadTexture("FE_GAMEOVER_TOP.PNG", 0, 0);
        return 0;
    case 53:
        GameOverBottomTexture =
            UseLOWAssets ? limeLoadTexture("FE_GAMEOVER_BOTTOM_LOW.PNG", 0, 1)
                          : limeLoadTexture("FE_GAMEOVER_BOTTOM.PNG", 0, 0);
        MainMenuBGTexture =
            UseLOWAssets ? limeLoadTexture("FE_TITLE_BG_LOW.PNG", 0, 1)
                          : limeLoadTexture("FE_TITLE_BG.PNG", 0, 0);
        return 0;

    /* ---- 54..68: the tower portraits ---- */
    case 54:
        VSTexture              = limeLoadTexture("VS.PNG", 0, 0);
        TowerPortraitTexture[0] = limeLoadTexture("IPADKANOPORTRAIT.PNG", 0, 0);
        return 0;
    case 55:
        TowerPortraitTexture[1] = limeLoadTexture("IPADSONYAPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[2] = limeLoadTexture("IPADJAXPORTRAIT.PNG", 0, 0);
        return 0;
    case 56:
        TowerPortraitTexture[3] =
            limeLoadTexture("IPADNIGHTWOLFPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[4] =
            limeLoadTexture("IPADSUBZEROPORTRAIT.PNG", 0, 0);
        return 0;
    case 57:
        TowerPortraitTexture[5] =
            limeLoadTexture("IPADSTRYKERPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[6] =
            limeLoadTexture("IPADSINDELPORTRAIT.PNG", 0, 0);
        return 0;
    case 58:
        TowerPortraitTexture[7] =
            limeLoadTexture("IPADSEKTORPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[8] =
            limeLoadTexture("IPADCYRAXPORTRAIT.PNG", 0, 0);
        return 0;
    case 59:
        TowerPortraitTexture[9] =
            limeLoadTexture("IPADKUNGLAOPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[10] =
            limeLoadTexture("IPADKABALPORTRAIT.PNG", 0, 0);
        return 0;
    case 60:
        TowerPortraitTexture[11] =
            limeLoadTexture("IPADSHEEVAPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[12] =
            limeLoadTexture("IPADSHANGTSUNGPORTRAIT.PNG", 0, 0);
        return 0;
    case 61:
        TowerPortraitTexture[13] =
            limeLoadTexture("IPADLIUKANGPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[14] =
            limeLoadTexture("IPADSMOKEPORTRAIT.PNG", 0, 0);
        return 0;
    case 62:
        TowerPortraitTexture[15] =
            limeLoadTexture("IPADKITANAPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[16] =
            limeLoadTexture("IPADJADEPORTRAIT.PNG", 0, 0);
        return 0;
    case 63:
        TowerPortraitTexture[17] =
            limeLoadTexture("IPADMILEENAPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[18] =
            limeLoadTexture("IPADSCORPIONPORTRAIT.PNG", 0, 0);
        return 0;
    case 64:
        TowerPortraitTexture[19] =
            limeLoadTexture("IPADREPTILEPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[20] =
            limeLoadTexture("IPADERMACPORTRAIT.PNG", 0, 0);
        return 0;
    case 65:
        TowerPortraitTexture[21] =
            limeLoadTexture("IPADOLDSUBZEROPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[22] =
            limeLoadTexture("IPADOLDSMOKEPORTRAIT.PNG", 0, 0);
        return 0;
    case 66:
        TowerPortraitTexture[23] =
            limeLoadTexture("IPADNOOBSAIBOTPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[24] =
            limeLoadTexture("IPADMOTAROPORTRAIT.PNG", 0, 0);
        return 0;
    case 67:
        TowerPortraitTexture[25] =
            limeLoadTexture("IPADSHAOKAHNPORTRAIT.PNG", 0, 0);
        TowerPortraitTexture[26] =
            limeLoadTexture("IPADENDURANCEPORTRAIT.PNG", 0, 0);
        return 0;
    case 68:
        TowerPortraitTexture[27] =
            limeLoadTexture("HIDDENPORTRAIT.PNG", 0, 0);
        FELoad_Ping();
        FloorTexture = limeLoadTexture("PLATFORM_CMAP.PNG", 0, 0);
        return 0;

    case 69:
        *SmokeTexture  = limeLoadTexture("SMOKEPARTICLE2.PNG", 0, 0);
        BricksTexture = limeLoadTexture("TWO-BRICKS_CMAP.PNG", 0, 0);
        MainLogoTexture = UseLOWAssets
                          ? limeLoadTexture("FELOGO_LOW.PVR", 0, 1)
                          : limeLoadTexture("FELOGO.PVR", 0, 0);
        return 0;
    case 70:
        SelectBGTexture = UseLOWAssets
                          ? limeLoadTexture("CS_BG3_LOW.PNG", 0, 1)
                          : limeLoadTexture("CS_BG3.PNG", 0, 0);
        PortraitBorderTexture = limeLoadTexture("FE_PORTRAIT_BORDER.PNG", 0, 0);
        return 0;

    /* ---- 71..84: the meshes, and the burning logo ---- */
    case 71:
        /* Port, not in the binary: from texture quality IPAD up, the iPad
         * build's sheet at twice the size -- that build's own FEInit_LoadABit
         * keeps BUTTONS_TPAGE here. Its even cells are a pressed glow, so
         * drawSingleButton takes the odd one (GameCode.c). */
        ButtonsTPage = limeLoadTexture(PortTextureQuality >= 1
                                       ? "BUTTONS_TPAGE_IPAD.PNG"
                                       : "BUTTONS_TPAGE.PNG", 0, 0);
        OrangeTexture = limeLoadTexture("ORANGEPORTAL.PNG", 0, 0);
        return 0;
    case 72:
        FireLogo[0] = limeLoadTexture("UMK_LOGOONFIRE_000.PNG", 0, 0);
        FireLogo[1] = limeLoadTexture("UMK_LOGOONFIRE_001.PNG", 0, 0);
        return 0;
    case 73:
        FireLogo[2] = limeLoadTexture("UMK_LOGOONFIRE_002.PNG", 0, 0);
        FireLogo[3] = limeLoadTexture("UMK_LOGOONFIRE_003.PNG", 0, 0);
        return 0;
    case 74:
        FireLogo[4] = limeLoadTexture("UMK_LOGOONFIRE_004.PNG", 0, 0);
        FireLogo[5] = limeLoadTexture("UMK_LOGOONFIRE_005.PNG", 0, 0);
        return 0;
    case 75:
        FireLogo[6] = limeLoadTexture("UMK_LOGOONFIRE_006.PNG", 0, 0);
        FireLogo[7] = limeLoadTexture("UMK_LOGOONFIRE_007.PNG", 0, 0);
        return 0;
    case 76:
        FireLogo[8] = limeLoadTexture("UMK_LOGOONFIRE_008.PNG", 0, 0);
        FireLogo[9] = limeLoadTexture("UMK_LOGOONFIRE_009.PNG", 0, 0);
        return 0;
    case 77:
        MeshSet_VS_BRICK    = LIME_LoadMeshSet("VS_BRICK.meshset", 0);
        MeshSet_SINGLEBRICK = LIME_LoadMeshSet("SINGLEBRICK.meshset", 0);
        return 0;
    case 78:
        MeshSet_PLAYERFACE   = LIME_LoadMeshSet("PLAYERFACE.meshset", 0);
        MeshSet_OPPONENTFACE = LIME_LoadMeshSet("OPPONENTFACE.meshset", 0);
        return 0;
    case 79:
        MeshSet_FLOOR   = LIME_LoadMeshSet("FLOOR.meshset", 0);
        MeshSet_VORTEX1 = LIME_LoadMeshSet("VORTEX1.meshset", 0);
        return 0;
    case 80:
        MeshSet_VORTEX2 = LIME_LoadMeshSet("VORTEX2.meshset", 0);
        MeshSet_VORTEX3 = LIME_LoadMeshSet("VORTEX3.meshset", 0);
        return 0;
    case 81:
        MeshSet_VORTEX4 = LIME_LoadMeshSet("VORTEX4.meshset", 0);
        MeshSet_VORTEX5 = LIME_LoadMeshSet("VORTEX5.meshset", 0);
        return 0;
    case 82:
        MeshSet_SPIRAL     = LIME_LoadMeshSet("SPIRAL.meshset", 0);
        MeshSet_LIGHTNING1 = LIME_LoadMeshSet("LIGHTNING1.meshset", 0);
        return 0;
    case 83:
        MeshSet_LIGHTNING2 = LIME_LoadMeshSet("LIGHTNING2.meshset", 0);
        MeshSet_LIGHTNING3 = LIME_LoadMeshSet("LIGHTNING3.meshset", 0);
        return 0;
    case 84:
        MeshSet_LIGHTNING4 = LIME_LoadMeshSet("LIGHTNING4.meshset", 0);
        MeshSet_LIGHTNING5 = LIME_LoadMeshSet("LIGHTNING5.meshset", 0);
        return 0;

    case 85:
        if (Settings[2] != 0)
            limePlayTune("MainMenu.mp3", (long)MusicVol[Settings[2]], 1);
        return 0;

    case 86:
        EASOC_FBInit();
        limeMemoryReport("END OF FRONTEND Init Memory report");
        return 0;

    case 87:
        FELoad_Ping();                  /* this step exists only for this */
        return 0;

    case 88:
        return 1;                       /* done */

    default:
        return 0;
    }
}


/* ---------------------------------------------------------------- FE_Task_Tower
 *
 * armv7 0x00008310, 4,696 bytes.  **Complete.**
 *
 * The tower screen: `DrawTower3D` paints the tower and the vortex, and this runs
 * a five-state machine over the camera that flies from a pulled-back view down
 * to the player's rung and then up it. Four flaming torches along the bottom are
 * the difficulty picker.
 *
 * ### The camera is smoothed, frame-rate corrected, at 1/32 a frame
 *
 *      k = 1 / limeFPSScaleFactor;
 *      FECamPos[i] = ((32 - k) * FECamPos[i] + target[i] * k) * 0.03125;
 *
 * -- a weighted average with the weights summing to 32 and the result divided by
 * 32, so at `limeFPSScaleFactor == 1` it is a plain `1/32` lerp and at half the
 * frame rate the step doubles. The x and z axes are computed in **double**
 * precision and the y axis in single; the two outer axes also carry a per-rung
 * bias (`Destiny * 0.3` on x, `Destiny * 0.1` on z) that the y axis does not.
 *
 * A state finishes when x and y are both within **0.001** of the target.
 *
 * ### The five states
 *
 *      -1  entry. GameStarted == 0: snap to TowerPulledPos, DestinyToSelect = -1,
 *          TowerState = 0 and play the click. Otherwise hold at TowerPulledPos
 *          for sixty frame-rate-corrected units and then go to state 1 --
 *          unless Stage is non-zero, which jumps straight to the climb.
 *       0  the difficulty picker: four torches, four labels, four touch bands
 *       1  fly in to TowerSelect1TopPos, biased by Destiny
 *       2  fly down to TowerSelect1BottomPos (x by Destiny, z by Stage - 1);
 *          arriving starts the fade
 *       3  wait for the fade to finish, then hand over to the match
 *       4  the climb: x by Destiny, z by Stage - 2, with
 *          MoveUpTower walking 0 -> 1 at 1/120 a frame, then the fade
 *          after 360 units of TowerWait
 *
 * States 1, 2 and 4 all end the same way: any release above the bottom
 * `64 * FE_HeightScale` sets `TowerState = 3`, `FadeMusicOut = 1` and
 * `FE_FadeAdd = -1/30`. The screen is impatient -- a tap anywhere skips the
 * camera move.
 *
 * ### The picker is two taps, and the first column is the odd one
 *
 *      x band 74..150 * FE_WidthScale    destiny 0
 *             150..230                   destiny 1
 *             230..308                   destiny 2
 *             308..386                   destiny 3
 *
 * A tap arms a column (`DestinyToSelect = n`) and a second tap on the same
 * column commits it (`Destiny = n; TowerState = 1; Stage = 0`). Because
 * `DestinyToSelect` starts at 0 after the entry state sets it to -1 and the
 * first column's test is `DestinyToSelect == 0`, **column 0 commits on the first
 * tap** whenever the value happens to be 0 already.
 *
 * Committing destiny 3 also clears `playerLostRound`; the other three do not.
 *
 * The click is `limePlaySound(SFXHandle[26], MusicVol[Settings[3]] / 100, 1.0f,
 * <the Back button's return value>)` -- the fourth argument is whatever
 * `DrawButtonNew` said about Back this frame, which is not a sound parameter.
 *
 * ### The torches are one ten-frame animation on a shared counter
 *
 *      TowerFireCount += 1 / limeFPSScaleFactor;      (every frame, every state)
 *      frame = (long)(TowerFireCount * 0.25) % 10;
 *
 * so all four torches burn in step, at a quarter of the counter's rate.
 *
 * ### Handing over logs twice
 *
 *      EASDK_LogEventEnumEnumString(0x7549, 15, DestinyNames[Destiny], 15,
 *                                   getStageName(Destiny, Stage));
 *      EASDK_LogEventEnumEnumString(0x7555, 15, DestinyNames[Destiny], 15,
 *                                   CharacterNames[Character1]);
 *
 * -- the difficulty with the arena, then the difficulty with the fighter.
 */

#define TOWER_SMOOTH_N   32.0f
#define TOWER_SMOOTH_R   0.03125       /* 1/32 */
#define TOWER_SETTLED    0.001
#define TOWER_X_BIAS     0.3
#define TOWER_Z_BIAS     0.1
#define TOWER_ENTRY_WAIT 60.0f
#define TOWER_CLIMB_RATE 0.008333333f  /* 1/120 */
#define TOWER_CLIMB_WAIT 360.0f
#define TOWER_FIRE_RATE  0.25f
#define TOWER_FIRE_FRAMES 10
#define TOWER_FADE_STEP  -0.033333335f
#define TOWER_BOTTOM     64.0f
#define TOWER_CLICK_SFX  (0x68 / 4)

extern long  TowerState;                /* 0x000ff9ac */
extern long  DestinyToSelect;           /* 0x0010175c */
extern float TowerFireCount;            /* 0x00101760 */
extern float TowerWait;                 /* 0x00101750 */
extern float FECamPos[3];               /* 0x000ff954 */
extern float TowerPulledPos[3];         /* 0x00101728 */
/* The iPad build's data has the pulled-back tower camera at y -2.739, not
 * -2.239 (its _TowerPulledPos). On 4:3 only: on 16:9 and 21:9 the towers
 * spread as Tower_X expects with the iPhone's camera, and the labels and
 * torches stayed off their towers with this one (Mary). */
#define TOWER_PULLED_Y  (PortIPadTall ? -2.739f : TowerPulledPos[1])
extern float TowerSelect1TopPos[3];     /* 0x00101734 */
extern float TowerSelect1BottomPos[3];  /* 0x00101740 */
extern long  playerLostRound;           /* 0x000ff8b8 */


/* The three axes are written out longhand in the binary, x and z in double and
 * y in single; this is that shape with the axis-specific bias passed in. */
static void Tower_Approach(const float *target, double xBias, double zBias,
                           float k)
{
    float  weight = TOWER_SMOOTH_N - k;
    double tx = (double)target[0] + xBias;
    double tz = (double)target[2] + zBias;

    FECamPos[0] = (float)(((double)(weight * FECamPos[0]) + tx * (double)k)
                          * TOWER_SMOOTH_R);

    /* the y axis: single precision, and no bias */
    FECamPos[1] = (weight * FECamPos[1] + k * target[1]) * 0.03125f;

    FECamPos[2] = (float)(((double)(weight * FECamPos[2]) + tz * (double)k)
                          * TOWER_SMOOTH_R);
}

/* x, then y, then z: all three within 0.001 (0x8ac0, 0x8c5a, 0x8fb2). */
static long Tower_Settled(const float *target, double xBias, double zBias)
{
    if (fabs((double)FECamPos[0] - ((double)target[0] + xBias)) >= TOWER_SETTLED)
        return 0;
    if (fabs((double)(float)(FECamPos[1] - target[1])) >= TOWER_SETTLED)
        return 0;

    return fabs((double)FECamPos[2] - ((double)target[2] + zBias)) < TOWER_SETTLED;
}

/* The three ways into the fade all write the same three globals. */
static void Tower_StartFade(void)
{
    TowerState   = 3;
    FadeMusicOut = 1;
    FE_FadeAdd   = TOWER_FADE_STEP;
}

/* Any release above the bottom strip drops straight into the fade. */
static long Tower_TappedToSkip(void)
{
    if (limeLastTouchScreenX[0] != -1.0f)
        return 0;
    if (limeTouchScreenY[0] == -1.0f)
        return 0;

    return limeTouchScreenY[0] < (float)limeScreenHeight
                               - FE_HeightScale * TOWER_BOTTOM;
}

/* Port, not in the binary: where layout x and y land on the tower screen.
 * The towers are 3D, and LIMEDS_Set3dMode keeps the iPhone's vertical view on
 * every aspect ratio, so they spread from the screen centre by the height
 * (h / 320 per layout unit), measured on 3:2, 4:3, 16:9 and 21:9 captures.
 * On 3:2 this is FE_X / FE_Y as the binary has it; elsewhere the 2D layout's
 * own scale and offset do not follow the towers. The torches and the four tap
 * columns go through it, so they stay on their towers. */
static float Tower_S(void)
{
    return (float)limeScreenHeight / 320.0f;
}

/* The towers spread inversely to the pulled-back camera's distance: on 4:3
 * the iPad's camera (y -2.739, not -2.239) draws them 2.239 / 2.739 as far
 * apart, and the torches, labels and tap columns follow (port). */
static float Tower_X(float v)
{
    float k = PortIPadTall ? TowerPulledPos[1] / TOWER_PULLED_Y : 1.0f;

    return (float)(limeScreenWidth / 2) + (v - 240.0f) * Tower_S() * k;
}

static void Tower_DrawTorch(long slot, float x, float y, long text,
                            float labelX, float labelY)
{
    long  frame = (long)(TowerFireCount * TOWER_FIRE_RATE) % TOWER_FIRE_FRAMES;
    float s     = Tower_S();

    (void)slot;

    limeDrawSprite((TEXTURE *)FireLogo[frame],
                   Tower_X(x), y * s, s * 64.0f, s * 64.0f,
                   0.0f, 0.0f, 1.0f, 1.0f, col);

    limeDrawFONT(&GameFont, GameText(text),
                 Tower_X(labelX), labelY * s, 1, s, fontcol);
}

void FE_Task_Tower(void)
{
    float k;
    long  back;

    CharacterConfirmed = -1;
    CharacterSelected  = -1;

    DrawTower3D();
    limeSet2DDrawing();
    limeDisableDepthTest();
    limeDisableDepthWrites();

    k = 1.0f / limeFPSScaleFactor;
    TowerFireCount += k;

    switch (TowerState) {
    case -1:
        if (GameStarted == 0) {
            FECamPos[0] = TowerPulledPos[0];
            FECamPos[1] = TOWER_PULLED_Y;
            FECamPos[2] = TowerPulledPos[2];

            DestinyToSelect = -1;
            TowerState      = 0;

            if (Settings[3] != 0)
                limePlaySound(SFXHandle[TOWER_CLICK_SFX],
                              MusicVol[Settings[3]] / 100.0f, 1.0f, 0);
            return;
        }

        if (Stage != 0)
            break;                      /* straight into the climb, below */

        FECamPos[0] = TowerPulledPos[0];
        FECamPos[1] = TOWER_PULLED_Y;
        FECamPos[2] = TowerPulledPos[2];

        TowerWait += k;

        if (TowerWait > TOWER_ENTRY_WAIT) {
            TowerWait  = 0.0f;
            TowerState = 1;
        }
        return;

    case 0:
        limeDrawFONT(&GameFont, GameText(0x49),
                     (float)(limeScreenWidth / 2), FE_Y(8.0f),
                     1, FE_WidthScale, fontcol);

        back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);

        limeDrawFONT(&GameFont, GameText(7),
                     FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

        /* one torch and one label per difficulty */
        if (DestinyToSelect == 0)
            Tower_DrawTorch(0, 86.0f, 176.0f, 0x53, 118.0f, 192.0f);
        else if (DestinyToSelect == 1)
            Tower_DrawTorch(1, 162.0f, 176.0f, 0x54, 194.0f, 192.0f);
        else if (DestinyToSelect == 2)
            Tower_DrawTorch(2, 240.0f, 176.0f, 0x55, 272.0f, 192.0f);
        else if (DestinyToSelect == 3)
            Tower_DrawTorch(3, 318.0f, 176.0f, 0x56, 350.0f, 192.0f);

        if (back) {
            PopFETaskDeferred();
            return;
        }

        /* Port, not in the binary: the four towers are the pad's buttons,
         * and its resting finger on one lights it as the first tap does
         * (the second, cross, picks it). */
        {
            static const float plo[4] = { 74.0f, 150.0f, 230.0f, 308.0f };
            static const float phi[4] = { 150.0f, 230.0f, 308.0f, 386.0f };
            float bottom = (float)limeScreenHeight - FE_HeightScale * TOWER_BOTTOM;
            long  n;

            for (n = 0; n < 4; n++) {
                PortNavTarget(Tower_X(plo[n]), bottom * 0.25f,
                              Tower_X(phi[n]) - Tower_X(plo[n]), bottom * 0.5f, 0);
                if (PortNavHover && limeTouchScreenX[0] > Tower_X(plo[n])
                    && limeTouchScreenX[0] < Tower_X(phi[n]))
                    DestinyToSelect = n;
            }
        }

        if (limeLastTouchScreenX[0] != -1.0f
            || limeTouchScreenY[0] == -1.0f
            || limeTouchScreenY[0] <= 0.0f
            || limeTouchScreenY[0] >= (float)limeScreenHeight
                                    - FE_HeightScale * TOWER_BOTTOM)
            return;

        /* ---- four columns, two taps each ---- */
        {
            float tx = limeTouchScreenX[0];
            long  n;

            for (n = 0; n < 4; n++) {
                static const float lo[4] = { 74.0f, 150.0f, 230.0f, 308.0f };
                static const float hi[4] = { 150.0f, 230.0f, 308.0f, 386.0f };

                /* port: Tower_X, the binary's FE_WidthScale * lo/hi on 3:2 */
                if (tx <= Tower_X(lo[n])
                    || tx >= Tower_X(hi[n]))
                    continue;

                if (Settings[3] != 0)
                    limePlaySound(SFXHandle[TOWER_CLICK_SFX],
                                  MusicVol[Settings[3]] / 100.0f, 1.0f, back);

                if (DestinyToSelect == n) {
                    Destiny   = n;
                    TowerState = 1;
                    Stage     = 0;

                    if (n == 3)
                        playerLostRound = 0;    /* only this one */
                } else {
                    DestinyToSelect = n;
                }

                tx = limeTouchScreenX[0];         /* reloaded between bands */
            }
        }

        if (TowerState == 1) {
            EASDK_LogEventEnumEnumString(0x7549, 15, DestinyNames[Destiny],
                                         15, getStageName(Destiny, Stage));
            EASDK_LogEventEnumEnumString(0x7555, 15, DestinyNames[Destiny],
                                         15, CharacterNames[Character1]);
        }
        return;

    case 1:
        Tower_Approach(TowerSelect1TopPos,
                       (double)Destiny * TOWER_X_BIAS,
                       (double)Destiny * TOWER_Z_BIAS, k);

        if (Tower_Settled(TowerSelect1TopPos,
                          (double)Destiny * TOWER_X_BIAS,
                          (double)Destiny * TOWER_Z_BIAS))
            TowerState = 2;

        if (Tower_TappedToSkip())
            Tower_StartFade();
        return;

    case 2:
        /* x stays on the Destiny column; only z walks down the rungs
         * (0x8b76: Destiny from slot 0xf3624, Stage - 1 from 0xf3654). */
        Tower_Approach(TowerSelect1BottomPos,
                       (double)Destiny * TOWER_X_BIAS,
                       (double)(Stage - 1) * TOWER_Z_BIAS, k);

        if (Tower_TappedToSkip()) {
            Tower_StartFade();
            return;
        }

        /* Arriving at the rung starts the fight on its own (0x8c56). */
        if (Tower_Settled(TowerSelect1BottomPos,
                          (double)Destiny * TOWER_X_BIAS,
                          (double)(Stage - 1) * TOWER_Z_BIAS))
            Tower_StartFade();
        return;

    case 3:
        if (FE_FadeAdd != 0.0f || FE_Fade != 0.0f)
            return;

        GameStarted = 1;
        TowerState  = -1;

        if (GameMode == 4) {
            /* survival: any opponent from the first TowerRand row (0x9342) */
            long r = limeRand();

            if (r < 0)
                r = -r;
            Character2 = TowerRand[r % TOWERRAND_ROW];
        } else if (GameMode != 1) {
            /* the tower's own opponent for this rung */
            Character2 = OpponentTowerList[Destiny * 11 + Stage];
        }

        CurrentTask = 4;
        preprocessPreloadKode();
        LevelSelect = GetNextLevel(LevelSelect);

        /* The two bosses have their own arenas (0x932e, 0x9336). */
        if (Character2 == 0x18)
            LevelSelect = 0;
        else if (Character2 == 0x19)
            LevelSelect = 3;

        VSWait = 0.0f;
        Write_SaveData();
        return;

    case 4:
    climb:
        Tower_Approach(TowerSelect1BottomPos,
                       (double)Destiny * TOWER_X_BIAS,
                       (double)(Stage - 2) * TOWER_Z_BIAS, k);

        MoveUpTower += TOWER_CLIMB_RATE / limeFPSScaleFactor;

        if (MoveUpTower > 1.0f)
            MoveUpTower = 1.0f;

        if (Tower_TappedToSkip())
            Tower_StartFade();

        /* ...and with no tap, the climb holds for 360 units and then fades
         * into the fight by itself (0x8f6e). */
        TowerWait += k;
        if (TowerWait > TOWER_CLIMB_WAIT) {
            TowerWait = 0.0f;
            Tower_StartFade();
        }
        return;

    default:
        return;
    }

    /* ---- Stage != 0 on entry: go to the climb ----
     *
     * 0x8d98. The camera snaps to the rung below -- x on the Destiny column,
     * z at max(Stage - 3, -1) -- so the climb starts already at the tower.
     * MoveUpTower starts at 0 only after a win (JustWon), which is what
     * animates the portrait up one rung; otherwise it sits at 1. */
    {
        long below = Stage - 3;

        if (below < 0)
            below = -1;                 /* orr ip, ip, ip, asr #31 */

        FECamPos[0] = (float)((double)TowerSelect1BottomPos[0]
                              + (double)Destiny * TOWER_X_BIAS);
        FECamPos[1] = TowerSelect1BottomPos[1];
        FECamPos[2] = (float)((double)TowerSelect1BottomPos[2]
                              + (double)below * TOWER_Z_BIAS);
    }
    TowerState  = 4;
    TowerWait   = 0.0f;
    MoveUpTower = JustWon ? 0.0f : 1.0f;
    goto climb;
}


/* ----------------------------------------------------------- FE_Task_About_Help
 *
 * armv7 0x0000b4d8, 10,360 bytes.  **Complete.** The largest function in
 * `gamecode`, and almost all of it is one seventeen-line block written out
 * thirty-seven times.
 *
 * Five pages of help text, cycled by Next. Every page is a run of wrapped
 * `GameText` blocks stacked on a shared line counter, alternating between a
 * heading scale and a body scale:
 *
 *      page 0   922  884* 885  886* 887  888  889* 890
 *      page 1   891* 892  893* 894  895* 896
 *      page 2   897* 898  899* 900  901* 902  903* 904
 *      page 3   905* 907  908  909  910* 911  912  913  914
 *      page 4   915* 916  1016 917  918* 919
 *
 * (`*` = drawn at the heading scale.) **906 is missing** -- page 3 goes 905, 907,
 * 908, so either that string was dropped or a block was deleted and the ids were
 * never closed up.
 *
 * ### One block, thirty-seven times
 *
 *      CreateWrappedTextArrays(GameText(id), HelpSpiltText, &lines,
 *                              screenWidth - 32, GameFont, FE_WidthScale * s);
 *      for (i = 0; i < lines; i++)
 *          limeDrawFONT(GameFont, limeUC(&HelpSpiltText[i * 256]),
 *                       screenWidth / 2, FE_Y((i + running) * 16 + 8),
 *                       1, FE_WidthScale * s, fontcol);
 *      running += lines + gap;
 *
 * `HelpSpiltText` is one buffer reused by every block, so each is wrapped, drawn
 * and then overwritten -- the running line count is the only thing carried
 * between them, and an empty block still costs a blank line. It is the same
 * shape `FE_Task_About_About` uses, at a different pitch.
 *
 * ### The gap between blocks is a **half** line as often as a whole one
 *
 * Twenty-three of the thirty-seven blocks advance the counter by `lines + 0.5`
 * and the rest by `lines + 1`, and the first block of a page **replaces** the
 * counter instead of adding to it -- with its own constant: 1 on page 0, 1.5 on
 * page 1, 0.5 on pages 2, 3 and 4. Every one of those is a separate literal in
 * the binary. The half-line gaps are computed in double precision and the whole
 * ones in single, which is the clearest sign these were hand-tuned one block at
 * a time rather than generated.
 *
 * ### The CJK carve-out is the third different one in this file
 *
 *      headScale = 1.0;  bodyScale = 0.75;
 *      if (Language is "ZH" or "KO") { headScale = 1.25; bodyScale = 1.0; }
 *
 * `FE_Task_Bios` distinguishes ZH and KO at 0.95, `FE_Task_About_About` singles
 * out ZH at 0.8, and this one scales *up* for both -- three screens, three
 * rules, none of them shared.
 *
 * The two `strcmp` calls are made unconditionally and the Korean one only ever
 * re-applies the values the Chinese one would have set, so the observable rule
 * is the one above.
 *
 * ### Next wraps through five pages and Back is a plain pop
 *
 *      HelpPage = (HelpPage + 1) % 5;
 *
 * with the two labels drawn after their buttons as everywhere else in this file,
 * and the Back press falling through to draw them anyway -- the pop is deferred.
 */

#define HELP_PAGES      5
#define HELP_PITCH      16.0f
#define HELP_TOP        8.0f
#define HELP_SPLIT      256
#define HELP_HEAD_CJK   1.25f
#define HELP_BODY_CJK   1.0f
#define HELP_HEAD       1.0f
#define HELP_BODY       0.75f

extern long HelpPage;                   /* 0x000ff840 */

/* The binary writes this out thirty-seven times; `running` is the shared line
 * counter each copy reads and then advances by its own gap. The first block of a
 * page REPLACES the counter rather than adding to it, which is why `keep` is a
 * parameter and not an assumption. */
static float Help_Block(long id, float scale, float running,
                        double gap, int keep)
{
    long lines = 0;
    long i;

    CreateWrappedTextArrays(GameText(id), HelpSpiltText, &lines,
                            limeScreenWidth - 0x20,
                            &GameFont, FE_WidthScale * scale);

    for (i = 0; i < lines; i++)
        limeDrawFONT(&GameFont, limeUC(&HelpSpiltText[i * HELP_SPLIT]),
                     (float)(limeScreenWidth / 2),
                     FE_Y(((float)i + running) * HELP_PITCH + HELP_TOP),
                     1, FE_WidthScale * scale, fontcol);

    if (keep)
        return (float)((double)lines + gap + (double)running);

    return (float)((double)lines + gap);
}

void FE_Task_About_Help(void)
{
    float head, body, running = 0.0f;

    limeDrawSprite((TEXTURE *)*FEBackground, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0234375f, 1.0f, 0.703125f, col);

    /* ---- the CJK carve-out ---- */
    if (strcmp(Language, "ZH") == 0) {
        head = HELP_HEAD_CJK;
        body = HELP_BODY_CJK;
    } else {
        head = HELP_HEAD;
        body = HELP_BODY;
    }

    if (strcmp(Language, "KO") == 0) {
        head = HELP_HEAD_CJK;
        body = HELP_BODY_CJK;
    }

    switch (HelpPage) {
    case 0:
        running = Help_Block(922, body, running, 1.0, 0);
        running = Help_Block(884, head, running, 0.5, 1);
        running = Help_Block(885, body, running, 1.0, 1);
        running = Help_Block(886, head, running, 0.5, 1);
        running = Help_Block(887, body, running, 0.5, 1);
        running = Help_Block(888, body, running, 1.0, 1);
        running = Help_Block(889, head, running, 0.5, 1);
        Help_Block(890, body, running, 0.0, 1);
        break;

    case 1:
        running = Help_Block(891, head, running, 1.5, 0);
        running = Help_Block(892, body, running, 1.0, 1);
        running = Help_Block(893, head, running, 0.5, 1);
        running = Help_Block(894, body, running, 1.0, 1);
        running = Help_Block(895, head, running, 0.5, 1);
        Help_Block(896, body, running, 0.0, 1);
        break;

    case 2:
        running = Help_Block(897, head, running, 0.5, 0);
        running = Help_Block(898, body, running, 1.0, 1);
        running = Help_Block(899, head, running, 0.5, 1);
        running = Help_Block(900, body, running, 1.0, 1);
        running = Help_Block(901, head, running, 0.5, 1);
        running = Help_Block(902, body, running, 1.0, 1);
        running = Help_Block(903, head, running, 0.5, 1);
        Help_Block(904, body, running, 0.0, 1);
        break;

    case 3:
        running = Help_Block(905, head, running, 0.5, 0);
        running = Help_Block(907, body, running, 0.5, 1);    /* 906 is not used */
        running = Help_Block(908, body, running, 0.5, 1);
        running = Help_Block(909, body, running, 1.0, 1);
        running = Help_Block(910, head, running, 0.5, 1);
        running = Help_Block(911, body, running, 0.5, 1);
        running = Help_Block(912, body, running, 0.5, 1);
        running = Help_Block(913, body, running, 0.5, 1);
        Help_Block(914, body, running, 0.0, 1);
        break;

    case 4:
        running = Help_Block(915, head, running, 0.5, 0);
        running = Help_Block(916, body, running, 0.5, 1);
        running = Help_Block(1016, body, running, 0.5, 1);
        running = Help_Block(917, body, running, 1.0, 1);
        running = Help_Block(918, head, running, 0.5, 1);
        Help_Block(919, body, running, 0.0, 1);
        break;

    default:
        break;
    }

    /* Port, not in the binary: as the bios, with the on-screen controls
     * off. */
    if (PortHideControls) {
        int d = PortMovesTurn();
        char line[600];

        if (d)
            HelpPage = (HelpPage + HELP_PAGES + d) % HELP_PAGES;
        if (PortPagesExit())
            PopFETaskDeferred();
        PortPagesLine(line, sizeof line, 0);
        PortNavDrawLine(line, 1);
        return;
    }

    if (DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1))
        PopFETaskDeferred();            /* deferred: the labels still draw */

    limeDrawFONT(&GameFont, GameText(9),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);

    if (DrawButtonNew(&BUTTON_NEXTSTATS, 0x39, 0x130, 1))
        HelpPage = (HelpPage + 1) % HELP_PAGES;

    limeDrawFONT(&GameFont, GameText(8),
                 FE_X(57.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
}


/* ------------------------------------------------------ the pad's hints (port)
 *
 * Port only, not in the binary. With the on-screen controls off and a pad or
 * the keys driving the menus (runtime/pad_nav.c): the ACCEPT and BACK
 * buttons' pictures in the bottom right corner (the profile's badge has
 * the top one), as every pad game shows
 * them, and BACK's beside the screen's own BACK button. `ok` and `back` are
 * files under "aditional textures/", the pad's buttons or Enter and
 * Backspace, whichever was used last. Drawn after the frame, over it. */
TEXTURE *lime_load_extra_texture(const char *file);
void lime_extra_texture_size(const TEXTURE *t, int *w, int *h);

static float nav_glyph(const char *file, float x, float y, float h)
{
    TEXTURE *t = lime_load_extra_texture(file);
    int tw, th;
    float w;

    if (!t)
        return 0.0f;
    lime_extra_texture_size(t, &tw, &th);
    w = th > 0 ? h * (float)tw / (float)th : h;
    limeDrawSprite(t, x, y, w, h, 0.0f, 0.0f, 1.0f, 1.0f, col);
    return w;
}

/* The hints' words with a soft dark shadow under them, so they do not melt
 * into the background. Port. */
static void nav_text(const char *t, float x, float y, float sc, const float *c)
{
    static const float sh[4] = { 0.0f, 0.0f, 0.0f, 0.35f };
    float d = sc * 2.2f;
    int i;

    for (i = 0; i < 4; i++)
        limeDrawFONT(&GameFont, t, x + d * (0.6f + (i & 1) * 0.8f),
                     y + d * (0.8f + (i >> 1) * 0.8f), 0, sc, sh);
    limeDrawFONT(&GameFont, t, x, y, 0, sc, c);
}

void PortNavDraw(const char *ok, const char *back, int left)
{
    int es = Language[0] == 'E' && Language[1] == 'S';
    const char *a = es ? "ACEPTAR" : "ACCEPT", *b = es ? "ATR\xc1S" : "BACK";
    /* sized by the height, as on 4:3 (where the width is 480 x 320's 4/3 of
     * 1.5: the 0.889), so it is no wider on 16:9 and 21:9 */
    float k = FE_HeightScale * (8.0f / 9.0f);
    float g = k * 16.0f, sc = 0.7f * k;
    float y = (float)limeScreenHeight - k * 22.0f;
    float x = (float)limeScreenWidth - k * 10.0f, w;
    float bx, by, bw, bh;

    limeSet2DDrawing();
    limeEnableAlphaBlending_Basic();

    /* inside the screen's OK or PLAY and its BACK, before the word */
    if (pad_nav_ok(&bx, &by, &bw, &bh)) {
        float h = bh * 0.5f;

        nav_glyph(ok, bx + bw * 0.1f, by + (bh - h) * 0.5f, h);
    }
    /* (not in the continue screen's GAME OVER, a big box: the corner) */
    if (FE_CurrentTask != 29 && pad_nav_back(&bx, &by, &bw, &bh)) {
        float h = bh * 0.5f;

        nav_glyph(back, bx + bw * 0.1f, by + (bh - h) * 0.5f, h);
        return;                         /* the screen says BACK itself */
    }

    /* the corner: [ok] ACCEPT  [back] BACK, right-aligned -- or from the
     * left in the pause menu, whose panel fills the right */
    if (left) {
        x = k * 10.0f;
        x += nav_glyph(ok, x, y, g) + k * 3.0f;
        nav_text(a, x, y + k * 2.0f, sc, fontcol);
        x += (float)limeGetStringWidth(&GameFont, a) * sc + k * 12.0f;
        x += nav_glyph(back, x, y, g) + k * 3.0f;
        nav_text(b, x, y + k * 2.0f, sc, fontcol);
        return;
    }
    if (back[0]) {                      /* "": no BACK (port) */
    w = (float)limeGetStringWidth(&GameFont, b) * sc;
    x -= w;
    nav_text(b, x, y + k * 2.0f, sc, fontcol);
    x -= g * 1.6f + k * 3.0f;
    nav_glyph(back, x, y, g);
    x -= k * 12.0f;
    }
    w = (float)limeGetStringWidth(&GameFont, a) * sc;
    x -= w;
    nav_text(a, x, y + k * 2.0f, sc, fontcol);
    x -= g * 1.6f + k * 3.0f;
    nav_glyph(ok, x, y, g);
}


/* ------------------------------------------------ the controls panel (port)
 *
 * Port only, not in the binary. With the on-screen controls off, the
 * button setup (Options, and the pause menu's shortcut) is the settings
 * menu's CONTROLS page (runtime/settings_menu.c) in the game's own dress:
 * the marble, the frame the two-player lobby uses (FE_BUTTONS_03.PNG), the
 * title above it, the rows inside in the game's font -- the chosen one
 * yellow, headings red -- and the hints under it. Its own copies of the two
 * pictures, so it works in a fight too, where the front end's are gone.
 * Key and button pictures in the text ("\001set/name\001") are drawn as
 * pictures. Returns the rows' box in the touch's units for the mouse. */
static float rich_width(const char *s, float h, float sc)
{
    char buf[256], file[160];
    float w = 0.0f;
    int n = 0;

    while (*s) {
        if (*s == 1) {
            const char *z = strchr(s + 1, 1);
            TEXTURE *t;
            int tw, th;

            if (!z)
                break;
            snprintf(file, sizeof file, "glyphs/%.*s.png", (int)(z - s - 1), s + 1);
            t = lime_load_extra_texture(file);
            if (t) {
                lime_extra_texture_size(t, &tw, &th);
                w += th > 0 ? h * (float)tw / (float)th : h;
            }
            s = z + 1;
            continue;
        }
        n = 0;
        while (*s && *s != 1 && n < (int)sizeof buf - 1)
            buf[n++] = *s++;
        buf[n] = 0;
        w += limeGetStringWidth(&GameFont, buf) * sc;
    }
    return w;
}

static void rich_draw(const char *s, float x, float y, float h, float sc,
                      const float *colour)
{
    char buf[256], file[160];
    int n;

    while (*s) {
        if (*s == 1) {
            const char *z = strchr(s + 1, 1);

            if (!z)
                break;
            snprintf(file, sizeof file, "glyphs/%.*s.png", (int)(z - s - 1), s + 1);
            x += nav_glyph(file, x, y - h * 0.15f, h);
            s = z + 1;
            continue;
        }
        n = 0;
        while (*s && *s != 1 && n < (int)sizeof buf - 1)
            buf[n++] = *s++;
        buf[n] = 0;
        nav_text(buf, x, y, sc, colour);
        x += limeGetStringWidth(&GameFont, buf) * sc;
    }
}

/* The bottom corner's hints as one line with pictures
 * ("\001set/name\001"), the size of PortNavDraw's: the moves list's at the
 * left, the bios' and the endings' at the right. Port. */
/* the same line centred at y, `scale` times its size (the FATALITY
 * TRAINER's keys, GameCode.c) */
void PortNavDrawLineC(const char *s, float y, float scale)
{
    float k = FE_HeightScale * (8.0f / 9.0f) * scale;
    float x = ((float)limeScreenWidth - rich_width(s, k * 16.0f, 0.7f * k)) * 0.5f;

    limeSet2DDrawing();
    limeEnableAlphaBlending_Basic();
    rich_draw(s, x, y, k * 16.0f, 0.7f * k, fontcol);
}

/* the same centred on cx, in a colour of its own: a button's label with
 * its key's or pad button's picture (PHOTO MODE's HIDE MENU). Port. */
void PortNavDrawLineAt(const char *s, float cx, float y, float scale, const float rgb[3])
{
    float k = FE_HeightScale * (8.0f / 9.0f) * scale;
    float c[4] = { rgb[0], rgb[1], rgb[2], 1.0f };

    limeSet2DDrawing();
    limeEnableAlphaBlending_Basic();
    rich_draw(s, cx - rich_width(s, k * 16.0f, 0.7f * k) * 0.5f, y, k * 16.0f, 0.7f * k, c);
}

void PortNavDrawLine(const char *s, int right)
{
    float k = FE_HeightScale * (8.0f / 9.0f);
    float x = right ? (float)limeScreenWidth - k * 10.0f
                      - rich_width(s, k * 16.0f, 0.7f * k) : k * 10.0f;

    limeSet2DDrawing();
    limeEnableAlphaBlending_Basic();
    rich_draw(s, x, (float)limeScreenHeight - k * 20.0f, k * 16.0f,
              0.7f * k, fontcol);
}

void PortControlsPanel(const char *title, const char *const *label,
                       const char *const *value, const int *enabled, int rows,
                       int sel, const char *footer, int split, float *bx,
                       float *top, float *bw, float *rowh, float *colw,
                       float *gap)
{
    static TEXTURE *bg, *frame;
    static const float yellow[4] = { 1.0f, 1.0f, 0.0f, 1.0f };
    static const float red[4] = { 1.0f, 0.15f, 0.1f, 1.0f };
    static const float grey[4] = { 0.5f, 0.5f, 0.5f, 1.0f };
    float fx = FE_WidthScale * 6.0f + FE_XC, fy = FE_HeightScale * 46.0f;
    float fw = FE_WidthScale * 468.0f, fh = FE_HeightScale * 236.0f;
    float rh = FE_HeightScale * 14.0f, sc = 0.55f * FE_WidthScale;
    float l = fx + FE_WidthScale * 24.0f, r = fx + fw - FE_WidthScale * 24.0f;
    float y0 = fy + FE_HeightScale * 14.0f, g = FE_WidthScale * 12.0f, cw;
    int i;

    if (split <= 0 || split >= rows)
        split = rows;                   /* one column */
    cw = split < rows ? (r - l - g) * 0.5f : r - l;
    if (split < rows)
        sc *= 0.92f;
    if (!bg)
        bg = (TEXTURE *)limeLoadTexture("FE_BG_MARBLE.PNG", 0, 0);
    if (!frame)
        frame = (TEXTURE *)limeLoadTexture("FE_BUTTONS_03.PNG", 0, 0);
    limeSet2DDrawing();
    limeEnableAlphaBlending_Basic();
    if (bg)
        limeDrawSprite(bg, 0.0f, 0.0f, (float)limeScreenWidth,
                       (float)limeScreenHeight, 0.0f, 0.0234375f, 1.0f,
                       0.703125f, col);
    if (frame)
        limeDrawSprite(frame, fx, fy, fw, fh, 0.0f, 0.0f, 0.9140625f,
                       0.42578125f, col);
    limeDrawFONT(&GameFont, title, (float)(int)(FE_WidthScale * 240.0f + FE_XC),
                 (float)(int)(FE_HeightScale * 12.0f), 1, FE_WidthScale, col);

    for (i = 0; i < rows; i++) {
        const char *lab = label[i];
        const float *c = !enabled[i] ? grey : i == sel ? yellow : fontcol;
        int k = i >= split;             /* rows 0..split-1 left, the rest right */
        float y = y0 + (i - k * split) * rh, cl = l + k * (cw + g), s = sc;

        if (lab[0] == 2) {              /* a heading */
            limeDrawFONT(&GameFont, lab + 1, cl, y, 0, sc * 0.9f, red);
            continue;
        }
        if (value[i][0] == 3) {         /* a bar: "\003" + 000..100 + its text */
            const char *src = value[i][1] && value[i][2] && value[i][3] ? value[i] + 4 : "";
            char txt[32];
            int o = 0;

            while (*src && o < (int)sizeof txt - 1) {   /* the font is ASCII: no degree sign */
                if ((unsigned char)*src < 0x80)
                    txt[o++] = *src;
                src++;
            }
            txt[o] = 0;
            float pct = (float)atoi((char[4]){ value[i][1], value[i][2], value[i][3], 0 }) / 100.0f;
            float bx0 = cl + cw * 0.04f, bx1 = cl + cw * 0.96f;   /* UI_BAR_X0..X1 */
            float by = y + rh * 0.62f, bh = rh * 0.22f, kx;
            int q;

            s *= 0.8f;
            while (s > sc * 0.45f
                   && rich_width(lab, rh * 0.8f, s) + rich_width(txt, rh * 0.8f, s)
                      + FE_WidthScale * 16.0f > cw)
                s *= 0.94f;
            rich_draw(lab, cl + FE_WidthScale * 8.0f, y - rh * 0.12f, rh * 0.7f, s, c);
            rich_draw(txt, cl + cw - rich_width(txt, rh * 0.7f, s), y - rh * 0.12f,
                      rh * 0.7f, s, c);
            pct = pct < 0 ? 0 : pct > 1 ? 1 : pct;
            kx = bx0 + (bx1 - bx0) * pct;
            limeFillRect(bx0, by, bx1 - bx0, bh, 0.05f, 0.06f, 0.09f, 0.9f);
            for (q = 0; q < 24; q++) {      /* red into gold, up to the value */
                float a = bx0 + (bx1 - bx0) * q / 24.0f, b2 = bx0 + (bx1 - bx0) * (q + 1) / 24.0f;
                float t = (float)q / 23.0f;
                if (a >= kx)
                    break;
                limeFillRect(a, by, (b2 < kx ? b2 : kx) - a, bh,
                             0.80f + 0.20f * t, 0.10f + 0.68f * t, 0.08f + 0.10f * t,
                             enabled[i] ? 1.0f : 0.4f);
            }
            limeFillRect(kx - rh * 0.2f, by - rh * 0.14f, rh * 0.4f, bh + rh * 0.28f,
                         i == sel ? 1.0f : 0.85f, i == sel ? 1.0f : 0.85f,
                         i == sel ? 0.2f : 0.85f, enabled[i] ? 1.0f : 0.4f);
            continue;
        }
        while (s > sc * 0.6f            /* label and value never overlap */
               && rich_width(lab, rh * 0.8f, s) + rich_width(value[i], rh * 0.8f, s)
                  + FE_WidthScale * 16.0f > cw)
            s *= 0.94f;
        rich_draw(lab, cl + FE_WidthScale * 8.0f, y, rh * 0.8f, s, c);
        if (value[i][0])
            rich_draw(value[i], cl + cw - rich_width(value[i], rh * 0.8f, s), y,
                      rh * 0.8f, s, c);
    }
    if (footer && footer[0])
        rich_draw(footer, FE_X(240.0f) - rich_width(footer, rh * 0.8f, sc) * 0.5f,
                  fy + fh + FE_HeightScale * 10.0f, rh * 0.8f, sc, fontcol);
    *bx = l;
    *bw = r - l;
    *top = fy + FE_HeightScale * 14.0f;
    *rowh = rh;
    *colw = cw;
    *gap = g;
}


/* ------------------------------------------------ the ONLINE skin, lent
 *
 * Port, not in the binary. STAGE SELECT (runtime/debug_menu.c) is drawn in
 * the ONLINE screen's materials (Mary, 0.4.2): panels, headings, the steel
 * and blood plates, gold frames and chevrons, the game's font. It draws in
 * its own space, 320 high -- the menu's units -- so between PortSkinBegin
 * and PortSkinEnd the front end's scales are one: a unit here is a unit
 * there. PortSkinBegin also moves the pulses on a frame. */
static float PortSkinSave[3];

void PortSkinBegin(void)
{
    PortSkinSave[0] = FE_WidthScale;
    PortSkinSave[1] = FE_HeightScale;
    PortSkinSave[2] = FE_YOffset;
    FE_WidthScale = 1.0f;
    FE_HeightScale = 1.0f;
    FE_YOffset = 0.0f;
    PortOnlineT += 1.0f / 60.0f;
}

void PortSkinEnd(void)
{
    FE_WidthScale = PortSkinSave[0];
    FE_HeightScale = PortSkinSave[1];
    FE_YOffset = PortSkinSave[2];
}

float PortSkinTime(void) { return PortOnlineT; }

void PortSkinPanel(float x, float y, float w, float h, float a, int red)
{
    OnPanel(x, y, w, h, a, red);
}

void PortSkinHeading(const char *title, float x, float y, float w, float a)
{
    OnHeading(title, -1, x, y, w, a);
}

/* `st` 0 none, 1 under the mouse, 2 chosen, 3 pressed; `main` the red one */
void PortSkinButton(const char *text, float x, float y, float w, float h,
                    int main, int st, float lit, float a)
{
    OnButtonLook(text, x, y, w, h, main ? BT_MAIN : BT_NORMAL, st, lit, a);
}

/* `kind` 0 bone white, 1 lamp gold, 2 pale, 3 alarm red */
void PortSkinText(const char *s, float x, float y, int align, float size,
                  float maxw, int kind, float a)
{
    static const float red[3] = { 1.0f, 0.36f, 0.28f };
    OnText(s, x, y, align, size, maxw,
           kind == 1 ? OnGold : kind == 2 ? OnPale : kind == 3 ? red : OnWhite, a);
}

/* a metal frame `t` thick: gold, or bronze */
void PortSkinFrame(float x, float y, float w, float h, float t, int gold, float a)
{
    OnMetalFrame(x, y, w, h, t, gold ? MT_GOLD : MT_BRONZE, a);
}

void PortSkinShadow(float x, float y, float w, float h, float a) { OnShadow(x, y, w, h, a); }

void PortSkinGlow(float x, float y, float w, float h, float a)
{
    OnGlow(x, y, w, h, 1.0f, 0.16f, 0.08f, a);
}

void PortSkinRule(float x, float y, float w, float a) { OnRule(x, y, w, a); }

/* a gold chevron pointing left, or right */
void PortSkinChevron(float x, float y, float w, float h, int right, float a)
{
    OnOrn(ORN_CHEVRON, x, y, w, h, right, 0, MT_GOLD, a);
}

/* the player's banner without its fighter (the caller draws him, in its own
 * space): the gradient on steel, the name, the id -- Esc's settings menu
 * shows it under its categories (debug_menu.c, ui_profile_banner) */
void PortSkinBand(float x, float y, float w, float h, float art, float a)
{
    const struct profile *me = prof_get();
    int n = PortOnlinePicN;
    float tx = x + OnBandText(art);

    OnBand("", x, y, w, h, art, 0.0f, 0, a);
    PortOnlinePicN = n;                 /* no fighter from here */
    if (!me)
        return;
    OnText(OnName(me->name[0] ? me->name : "-"), tx, y + h * 0.14f, 0, h * 0.020f, x + w - tx - 6.0f,
           OnWhite, a);
    OnText(me->id, tx, y + h * 0.60f, 0, h * 0.012f, x + w - tx - 6.0f, OnGold, a);
}

/* Any player's banner, their look given (icon, alt, colour, dark, colour2,
 * angle, as struct profile has them) -- online_ui.c, the online select
 * screen and the fight (Mary: the badges in the banner's design). `sub`
 * the line under the name, NULL none. Without its fighter, as above. */
int PortBandLook[6];

void PortSkinBandOf(float x, float y, float w, float h, float art, float a, const char *name,
                    const char *sub, const int look[6])
{
    int n = PortOnlinePicN;
    float tx = x + OnBandText(art);

    memcpy(PortBandLook, look, sizeof PortBandLook);
    OnBand("@", x, y, w, h, art, 0.0f, 0, a);
    PortOnlinePicN = n;
    OnText(OnName(name && name[0] ? name : "-"), tx, y + (sub ? h * 0.10f : (h - h * 0.62f) * 0.5f), 0,
           h * (sub ? 0.022f : 0.026f), x + w - tx - 4.0f, OnWhite, a);
    if (sub)
        OnText(sub, tx, y + h * 0.60f, 0, h * 0.013f, x + w - tx - 4.0f, OnGold, a);
}


/* ----------------------------------------------------- FE_Task_FatalTrainer
 *
 * Port, not in the binary: EXTRAS > FATALITY TRAINER (Mary's brief, after
 * Legacy Kollection's trainer). The fighter, the opponent, the stage and the
 * finisher, then the trainer's switches, and FIGHT!. Every text centred.
 * The finishers listed are the fighter's own, read from the fight's tables
 * (runtime/fatal_trainer.c): what is not there is not offered. FIGHT! hands
 * the fight to game_main.c (PortFTGo), which starts it as a training fight
 * and puts it in the finishing window.
 *
 * The ONLINE screen's pieces: the stone panel in its gold frame, the iron
 * buttons, the red main one. A row is a button: a click or the pad's ACCEPT
 * turns it to the next value, a click on its left third to the previous. */
const char *PortStageName(int i);       /* debug_menu.c */
void set_menu_open_controls(void);     /* settings_menu.c */

static int ft_next(int v, int d, int n)
{
    return ((v + d) % n + n) % n;
}

/* a row: its label and value, centred; 1 when pressed (*dir -1 or 1) */
static int ft_put_tile;                 /* a window just opened: the pad on its choice */
static float ft_row_at[4];              /* the row that opened it, to go back to */
static int ft_row_back;                 /* ...on the frame after it shut, when the
                                         * rows are buttons again */
void PortNavPut(float x, float y, float w, float h);   /* pad_nav.c */

static int ft_row_button(int id, const char *label, const char *value, float x, float y,
                         float w, int *dir)
{
    char line[160];
    int st = 0, hit;
    float *lit = &PortOnlineLit[id];

    snprintf(line, sizeof line, "%s:  %s", label, value);
    hit = OnArea(id, x, y, w, 19.0f, &st);
    if (hit) {                          /* it opens a window: come back here */
        ft_row_at[0] = OnX(x);
        ft_row_at[1] = OnY(y);
        ft_row_at[2] = OnW(w);
        ft_row_at[3] = OnH(19.0f);
        ft_put_tile = 1;
    }
    *lit += ((st ? 1.0f : 0.0f) - *lit) * 0.35f / limeFPSScaleFactor;
    OnButtonLook(line, x, y, w, 19.0f, BT_NORMAL, st, *lit, 1.0f);
    if (st && w > 0.0f)                 /* it opens a list */
        OnText("...", x + w - 12.0f, y + 3.0f, 1, 0.46f, 0.0f, OnAmber, 0.9f);
    *dir = 1;
    return hit;
}

/* Every option in a window of its own over the screen (Mary): `ft_picking`
 * 1 the fighter, 2 the opponent -- their portraits, and the colour and
 * outfit each fights in -- 3 the stage, with its picture, 4 the finisher,
 * 5..8 the four switches. The fighter's list leaves out those with no
 * finisher. A choice closes it, as CLOSE and BACK do. */
static int ft_picking;
int PortFTPal[2];                       /* 0 the game's rule, 1..n (DbgPalette) */
extern int DbgPalette[2];
TEXTURE *PortFighterPortrait(long character);   /* GameCode.c */
void stage_level_thumb(int level, float vw, float x, float y, float w, float h);
const char *stage_level_title(int level);
TEXTURE *lime_load_extra_texture(const char *file);

/* a tile: a picture (a portrait, or a stage by stage_level_thumb) and a
 * name under it, framed in gold when chosen; 1 when pressed */
static int ft_tile(int id, const char *name, long ch, int level, float x, float y,
                   float w, float h, int chosen, int off)
{
    int st = 0, hit = 0;
    float *lit = &PortOnlineLit[id];
    float ph = h - 9.0f;

    if (chosen && ft_put_tile) {
        ft_put_tile = 0;
        PortNavPut(OnX(x), OnY(y), OnW(w), OnH(h));
    }

    if (!off)
        hit = OnArea(id, x, y, w, h, &st);
    *lit += ((st ? 1.0f : 0.0f) - *lit) * 0.35f / limeFPSScaleFactor;
    OnShadow(x, y, w, h, 0.6f);
    OnFill(x, y, w, h, 0.02f, 0.02f, 0.02f, 0.9f);
    if (ch >= 0) {
        TEXTURE *t = PortFighterPortrait(ch);
        if (t) {
            int tw, th;
            float pw, k;
            lime_extra_texture_size(t, &tw, &th);
            k = th > 0 ? (float)tw / (float)th : 1.0f;
            pw = ph * k;
            if (pw > w - 2.0f)
                pw = w - 2.0f;
            limeDrawSprite(t, OnX(x + (w - pw) * 0.5f), OnY(y + 1.0f), OnW(pw), OnH(ph - 1.0f),
                           0.0f, 0.0f, 1.0f, 1.0f, col);
            limeEnableAlphaBlending_Basic();
            limeSet2DDrawing();
        }
    } else if (level >= 0) {
        stage_level_thumb(level, OnVW(), x + 1.0f, y + 1.0f, w - 2.0f, ph - 1.0f);
        limeEnableAlphaBlending_Basic();
        limeSet2DDrawing();
    }
    if (off)
        OnFill(x, y, w, h, 0.0f, 0.0f, 0.0f, 0.65f);
    else if (*lit > 0.01f)
        OnFill(x, y, w, h, 1.0f, 0.85f, 0.5f, 0.12f * *lit);
    OnFill(x, y + h - 9.0f, w, 9.0f, 0.0f, 0.0f, 0.0f, 0.75f);
    OnText(name, x + w * 0.5f, y + h - 8.6f, 1, 0.30f, w - 3.0f,
           chosen ? OnGold : off ? OnDim : OnWhite, 1.0f);
    if (chosen)
        OnMetalFrame(x, y, w, h, 1.2f, MT_GOLD, 1.0f);
    else if (st)
        OnMetalFrame(x, y, w, h, 0.9f, MT_GOLD, 0.8f);
    else
        OnFrame(x, y, w, h, 0.5f, 0.55f, 0.42f, 0.22f, 0.8f);
    return hit;
}

static void ft_pick_window(int es)
{
    static const char *const kind_es[FT_KINDS] = { "FATALITY 1", "FATALITY 2",
        "FATALITY DE ESCENARIO", "ANIMALITY", "MERCY", "FRIENDSHIP", "BABALITY" };
    static const char *const kind_en[FT_KINDS] = { "FATALITY 1", "FATALITY 2",
        "STAGE FATALITY", "ANIMALITY", "MERCY", "FRIENDSHIP", "BABALITY" };
    float vw = OnVW(), a = 1.0f, w, h, x, y;
    int id = OB_FTPICK0, i;
    const char *title;

    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.6f);

    if (ft_picking == 1 || ft_picking == 2) {
        int side = ft_picking - 1, *v = side ? &PortFTP2 : &PortFTP1;
        float tw = 46.0f, th = 62.0f, gap = 3.0f;
        int ids[SKINS_MAX], nsk, ncol, skin;

        {
            /* the tiles as wide as the portraits are (Mary): the frame fits
             * the picture, the name under it */
            TEXTURE *pt = PortFighterPortrait(0);
            int pw, ph;
            if (pt) {
                lime_extra_texture_size(pt, &pw, &ph);
                if (ph > 0)
                    tw = (th - 9.0f) * (float)pw / (float)ph;
            }
            if (tw > 52.0f)
                tw = 52.0f;
            if (tw < 30.0f)
                tw = 30.0f;
        }

        w = 8.0f * tw + 7.0f * gap + 20.0f;
        h = 3.0f * (th + gap) + 104.0f;
        x = (vw - w) * 0.5f;
        y = (320.0f - h) * 0.5f - 6.0f;
        OnPanel(x, y, w, h, a, 1);
        title = side ? (es ? "ELIGE EL RIVAL" : "CHOOSE THE OPPONENT")
                     : (es ? "ELIGE TU LUCHADOR" : "CHOOSE YOUR FIGHTER");
        OnText(title, vw * 0.5f, y + 5.0f, 1, 0.6f, w - 20.0f, OnAmber, a);
        for (i = 0; i < 24; i++) {
            int n = 1;
            if (!side)
                ft_moves_of(i, &n);
            float tx = x + 10.0f + (float)(i % 8) * (tw + gap);
            float ty = y + 22.0f + (float)(i / 8) * (th + gap);
            if (ft_tile(id + i, OnName(CharacterNames[i]), i, -1, tx, ty, tw, th - 8.0f,
                        i == *v, n == 0)) {
                if (*v != i)
                    PortFTPal[side] = 0;
                *v = i;
                if (!side)
                    PortFTMove = 0;
            }
            if (n > 0) {                /* under the name: how many done (Mary) */
                int tot, k = ft_done_count(i, &tot);
                char c[16];
                snprintf(c, sizeof c, "%d/%d", k, tot);
                OnText(c, tx + tw * 0.5f, ty + th - 7.6f, 1, 0.30f, tw,
                       tot && k == tot ? OnGreen : k ? OnGold : OnDim, 1.0f);
            }
        }
        id += 24;
        /* the colour and the outfit, as the select screen's lists have them */
        y += 22.0f + 3.0f * (th + gap) + 4.0f;
        nsk = skins_of(*v, ids);
        skin = PortSkinPick[side][*v];
        if (skin < 0 || skin > nsk)
            skin = PortSkinPick[side][*v] = 0;
        ncol = skin ? mods_skin_colors(ids[skin - 1])
                    : pal_count(PlayerDefs[*v == 0x17 ? 0 : *v].texBase);
        if (ncol > 6)
            ncol = 6;
        if (PortFTPal[side] > ncol)
            PortFTPal[side] = 0;
        OnText(es ? "PALETA" : "COLOR", x + 14.0f, y + 4.0f, 0, 0.42f, 60.0f, OnAmber, a);
        {
            float bx = x + 74.0f, bw2 = (w - 88.0f - (float)ncol * 3.0f) / (float)(ncol + 1);
            char nm[16];
            if (OnButton(id, "AUTO", bx, y, bw2, 17.0f, PortFTPal[side] == 0 ? BT_MAIN : BT_NORMAL, a))
                PortFTPal[side] = 0;
            for (i = 1; i <= ncol; i++) {
                snprintf(nm, sizeof nm, "%d", i);
                if (OnButton(id + i, nm, bx + (float)i * (bw2 + 3.0f), y, bw2, 17.0f,
                             PortFTPal[side] == i ? BT_MAIN : BT_NORMAL, a))
                    PortFTPal[side] = i;
            }
        }
        id += 7;
        y += 21.0f;
        OnText(es ? "TRAJE" : "OUTFIT", x + 14.0f, y + 4.0f, 0, 0.42f, 60.0f, OnAmber, a);
        {
            int nb = nsk + 1 > 6 ? 6 : nsk + 1;
            float bx = x + 74.0f, bw2 = (w - 88.0f - (float)(nb - 1) * 3.0f) / (float)nb;
            if (bw2 > 110.0f)
                bw2 = 110.0f;           /* ORIGINAL alone: the note fits beside it */
            for (i = 0; i < nb; i++) {
                char nm[32];
                if (i == 0)
                    snprintf(nm, sizeof nm, "ORIGINAL");
                else
                    snprintf(nm, sizeof nm, "%s", OnName(mods_skin_title(ids[i - 1])));
                if (OnButton(id + i, nm, bx + (float)i * (bw2 + 3.0f), y, bw2, 17.0f,
                             skin == i ? BT_MAIN : BT_NORMAL, a))
                    PortSkinPick[side][*v] = i;
            }
            if (!nsk)
                OnText(es ? "(NO HAY TRAJES A\xc3\x91" "ADIDOS)" : "(NO ADDED OUTFITS)",
                       bx + bw2 + 8.0f, y + 4.0f, 0, 0.34f,
                       x + w - 16.0f - (bx + bw2 + 8.0f), OnDim, a);   /* inside (Mary) */
        }
        id += 7;
        y += 24.0f;
        if (OnButton(id, es ? "LISTO" : "DONE", vw * 0.5f - 50.0f, y, 100.0f, 18.0f, BT_MAIN, a))
            ft_picking = 0;
        return;
    }

    if (ft_picking == 3) {
        float tw = 92.0f, th = 58.0f, gap = 4.0f;

        w = 4.0f * tw + 3.0f * gap + 20.0f;
        h = 4.0f * (th + gap) + 50.0f;
        x = (vw - w) * 0.5f;
        y = (320.0f - h) * 0.5f - 6.0f;
        OnPanel(x, y, w, h, a, 1);
        OnText(es ? "ELIGE EL ESCENARIO" : "CHOOSE THE STAGE", vw * 0.5f, y + 5.0f, 1, 0.6f,
               w - 20.0f, OnAmber, a);
        for (i = 0; i < 16; i++)
            if (ft_tile(id + i, OnName(stage_level_title(i)), -1, i,
                        x + 10.0f + (float)(i % 4) * (tw + gap),
                        y + 22.0f + (float)(i / 4) * (th + gap), tw, th, i == PortFTStage, 0)) {
                PortFTStage = i;
                ft_picking = 0;
            }
        if (OnButton(id + 16, es ? "CERRAR" : "CLOSE", vw * 0.5f - 50.0f, y + h - 23.0f, 100.0f,
                     18.0f, BT_NORMAL, a))
            ft_picking = 0;
        return;
    }

    if (ft_picking == 4) {
        int n;
        const FT_MOVE *mv = ft_moves_of(PortFTP1, &n);

        w = 240.0f;
        h = (float)n * 22.0f + 70.0f;
        x = (vw - w) * 0.5f;
        y = (320.0f - h) * 0.5f;
        OnPanel(x, y, w, h, a, 1);
        OnText(es ? "ELIGE EL REMATE" : "CHOOSE THE FINISHER", vw * 0.5f, y + 5.0f, 1, 0.6f,
               w - 20.0f, OnAmber, a);
        {
            int tot, k = ft_done_count(PortFTP1, &tot);
            char c[48];
            snprintf(c, sizeof c, es ? "%s: %d DE %d HECHOS" : "%s: %d OF %d DONE",
                     OnName(CharacterNames[PortFTP1]), k, tot);
            OnText(c, vw * 0.5f, y + h - 44.0f, 1, 0.38f, w - 20.0f,
                   tot && k == tot ? OnGreen : OnPale, a);
        }
        for (i = 0; i < n; i++) {
            float ry = y + 22.0f + (float)i * 22.0f;
            int done = ft_done(PortFTP1, mv[i].kind);
            if (OnButton(id + i, es ? kind_es[mv[i].kind] : kind_en[mv[i].kind], x + 12.0f,
                         ry, w - 24.0f, 19.0f, i == PortFTMove ? BT_MAIN : BT_NORMAL, a)) {
                PortFTMove = i;
                ft_picking = 0;
            }
            /* the checklist's box: lit green once done by hand (Mary) */
            OnFill(x + 17.0f, ry + 5.0f, 9.0f, 9.0f, 0.0f, 0.0f, 0.0f, 0.8f);
            OnFrame(x + 17.0f, ry + 5.0f, 9.0f, 9.0f, 0.6f, 0.84f, 0.66f, 0.34f, 1.0f);
            if (done) {
                OnFill(x + 18.5f, ry + 6.5f, 6.0f, 6.0f, 0.30f, 0.95f, 0.35f, 1.0f);
                OnText(es ? "HECHO" : "DONE", x + w - 18.0f, ry + 4.5f, 2, 0.32f, 50.0f,
                       OnGreen, a);
            }
        }
        if (OnButton(id + 20, es ? "CERRAR" : "CLOSE", vw * 0.5f - 50.0f, y + h - 25.0f, 100.0f,
                     18.0f, BT_NORMAL, a))
            ft_picking = 0;
        return;
    }

    /* 5..8: a switch, what it does and ON / OFF */
    {
        static const char *const t_es[4] = { "TIEMPO DE FATALITY ILIMITADO", "DISTANCIA DE FATALITY",
            "FATALITY DE UN BOT\xc3\x93N", "MOSTRAR ENTRADAS" };
        static const char *const t_en[4] = { "UNLIMITED FATALITY TIME", "FATALITY DISTANCE",
            "ONE-BUTTON FATALITY", "DISPLAY INPUT" };
        static const char *const d_es[4] = {
            "EL FINISH HIM NO SE ACABA: PRACTICA SIN PRISA.",
            "LA DISTANCIA ARRIBA Y EL RECT\xc3\x81NGULO EN EL SUELO.",
            "C O SELECT HACE EL REMATE ELEGIDO SI LA DISTANCIA ES LA CORRECTA.",
            "LA COLUMNA DE LO QUE PULSAS, A LA DERECHA." };
        static const char *const d_en[4] = {
            "FINISH HIM NEVER RUNS OUT: PRACTISE WITHOUT HURRY.",
            "THE DISTANCE AT THE TOP AND THE FRAME ON THE FLOOR.",
            "C OR SELECT DOES THE CHOSEN FINISHER WHEN THE DISTANCE IS RIGHT.",
            "THE COLUMN OF WHAT YOU PRESS, ON THE RIGHT." };
        int *vals[4] = { &PortFTUnlimited, &PortFTDistance, &PortFTOneButton, &PortFTInput };
        int k = ft_picking - 5;

        if (k < 0 || k > 3) {
            ft_picking = 0;
            return;
        }
        w = 300.0f;
        h = 104.0f;
        x = (vw - w) * 0.5f;
        y = (320.0f - h) * 0.5f;
        OnPanel(x, y, w, h, a, 1);
        OnText(es ? t_es[k] : t_en[k], vw * 0.5f, y + 5.0f, 1, 0.55f, w - 20.0f, OnAmber, a);
        OnText(es ? d_es[k] : d_en[k], vw * 0.5f, y + 26.0f, 1, 0.36f, w - 20.0f, OnPale, a);
        if (OnButton(id, es ? "S\xc3\x8d" : "ON", vw * 0.5f - 104.0f, y + 46.0f, 100.0f, 20.0f,
                     *vals[k] ? BT_MAIN : BT_NORMAL, a)) {
            *vals[k] = 1;
            ft_picking = 0;
        }
        if (OnButton(id + 1, es ? "NO" : "OFF", vw * 0.5f + 4.0f, y + 46.0f, 100.0f, 20.0f,
                     *vals[k] ? BT_NORMAL : BT_MAIN, a)) {
            *vals[k] = 0;
            ft_picking = 0;
        }
        if (OnButton(id + 2, es ? "CERRAR" : "CLOSE", vw * 0.5f - 50.0f, y + h - 26.0f, 100.0f,
                     18.0f, BT_NORMAL, a))
            ft_picking = 0;
    }
}

void FE_Task_FatalTrainer(void)
{
    static const char *const kind_es[FT_KINDS] = { "FATALITY 1", "FATALITY 2",
        "FATALITY DE ESCENARIO", "ANIMALITY", "MERCY", "FRIENDSHIP", "BABALITY" };
    static const char *const kind_en[FT_KINDS] = { "FATALITY 1", "FATALITY 2",
        "STAGE FATALITY", "ANIMALITY", "MERCY", "FRIENDSHIP", "BABALITY" };
    int es = Language[0] == 'E' && Language[1] == 'S';
    float vw = OnVW(), w = 300.0f, x = (vw - w) * 0.5f, y, a = 1.0f;
    const FT_MOVE *mv;
    int n, d, i, id = OB_FT0;
    char val[64];
    long back;

    {
        static int once;                /* a test aid: UMK3_FT_PICK=1|2 opens the list */
        if (!once && getenv("UMK3_FT_PICK")) {
            ft_picking = atoi(getenv("UMK3_FT_PICK"));
            once = 1;
        }
    }
    PortOnlineT += (1.0f / 60.0f) / limeFPSScaleFactor;
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);
    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.45f);

    OnPanel(x - 14.0f, 30.0f, w + 28.0f, 252.0f, a, 1);
    OnText(es ? "PR\xc3\x81" "CTICA DE FATALITY" : "FATALITY TRAINER", vw * 0.5f, 6.0f, 1,
           0.95f, vw - 40.0f, OnGold, a);

    if (PortFTP1 < 0 || PortFTP1 > 23)
        PortFTP1 = 0;
    if (PortFTP2 < 0 || PortFTP2 > 23)
        PortFTP2 = 0;
    if (PortFTStage < 0 || PortFTStage > 15)
        PortFTStage = 0;
    mv = ft_moves_of(PortFTP1, &n);
    if (PortFTMove >= n)
        PortFTMove = 0;

    y = 38.0f;
    if (ft_row_back && !ft_picking) {
        ft_row_back = 0;
        PortNavPut(ft_row_at[0], ft_row_at[1], ft_row_at[2], ft_row_at[3]);
    }
    PortNoInput = ft_picking != 0;      /* the list's window has the input */
    if (ft_row_button(id++, es ? "LUCHADOR" : "FIGHTER", OnName(CharacterNames[PortFTP1]),
                      x, y, w, &d))
        ft_picking = 1;                 /* a list of its own (Mary) */
    y += 22.0f;
    if (ft_row_button(id++, es ? "RIVAL" : "OPPONENT", OnName(CharacterNames[PortFTP2]),
                      x, y, w, &d))
        ft_picking = 2;
    y += 22.0f;
    if (ft_row_button(id++, es ? "ESCENARIO" : "STAGE", OnName(stage_level_title(PortFTStage)),
                      x, y, w, &d))
        ft_picking = 3;
    y += 22.0f;
    mv = ft_moves_of(PortFTP1, &n);
    if (n > 0) {
        int same = 0, nth = 0;
        for (i = 0; i < n; i++)
            if (mv[i].kind == mv[PortFTMove].kind) {
                same++;
                if (i < PortFTMove)
                    nth++;
            }
        if (same > 1)
            snprintf(val, sizeof val, "%s (%d)", es ? kind_es[mv[PortFTMove].kind]
                                                    : kind_en[mv[PortFTMove].kind], nth + 1);
        else
            snprintf(val, sizeof val, "%s", es ? kind_es[mv[PortFTMove].kind]
                                               : kind_en[mv[PortFTMove].kind]);
    } else
        snprintf(val, sizeof val, "%s", es ? "NINGUNO" : "NONE");
    if (ft_row_button(id++, es ? "REMATE" : "FINISHER", val, x, y, w, &d) && n > 0)
        ft_picking = 4;
    y += 26.0f;
    OnRule(x, y - 3.0f, w, a);
    {
        struct { const char *es, *en; int *v; } sw[4] = {
            { "TIEMPO DE FATALITY ILIMITADO", "UNLIMITED FATALITY TIME", &PortFTUnlimited },
            { "DISTANCIA DE FATALITY", "FATALITY DISTANCE", &PortFTDistance },
            { "FATALITY DE UN BOT\xc3\x93N", "ONE-BUTTON FATALITY", &PortFTOneButton },
            { "MOSTRAR ENTRADAS", "DISPLAY INPUT", &PortFTInput },
        };
        for (i = 0; i < 4; i++) {
            if (ft_row_button(id++, es ? sw[i].es : sw[i].en,
                              *sw[i].v ? (es ? "S\xc3\x8d" : "ON") : (es ? "NO" : "OFF"),
                              x, y, w, &d))
                ft_picking = 5 + i;     /* a window of its own (Mary) */
            y += 22.0f;
        }
    }
    if (OnButton(id++, es ? "CONTROLES" : "CONTROLS", x, y, w * 0.5f - 4.0f, 19.0f,
                 BT_NORMAL, a))
        set_menu_open_controls();
    OnText(es ? "R / L3 REINICIA EN LA PELEA" : "R / L3 RESTARTS IN THE FIGHT", x + w * 0.75f, y + 4.0f, 1,
           0.36f, w * 0.5f - 4.0f, OnDim, a);
    y += 28.0f;
    if (OnButton(id++, "FIGHT!", vw * 0.5f - 70.0f, y, 140.0f, 30.0f,
                 n > 0 ? BT_MAIN : BT_OFF, a)) {
        PortFT = 1;
        PortFTGo = 1;
        DbgPalette[0] = PortFTPal[0];   /* the colours picked; a --fight's (Players.c) */
        DbgPalette[1] = PortFTPal[1];
        printf("trainer: %s vs %s, stage %d, finisher %d\n", CharacterNames[PortFTP1],
               CharacterNames[PortFTP2], PortFTStage, PortFTMove);
    }

    PortNoInput = 0;
    if (ft_picking)
        ft_pick_window(es);
    {
        /* the window shut: the pad's highlight back on the row that opened
         * it, not wherever the nearest button was */
        static int was;
        if (was && !ft_picking && ft_row_at[2] > 0.0f)
            ft_row_back = 1;
        if (!ft_picking)
            ft_put_tile = 0;
        was = ft_picking;
    }

    back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    if (back && ft_picking)
        ft_picking = 0;                 /* BACK closes the list first */
    else if (back)
        PopFETaskDeferred();
    DrawTicker();
}

/* ----------------------------------- FE_Task_Mods / FE_Task_Replays
 *
 * Port, not in the binary (Mary): three pages of EXTRAS.
 *
 *   MODS            53   the mods in mods/, each on or off -- mods.ini, as
 *                        the launcher's MOD MANAGER writes it (runtime/mods.c
 *                        mods_set). ESSENTIAL ones (essential=1) are always on
 *                        and cannot be touched: the game's working needs them.
 *   TEXTURE PACKS   54   the same for the mods of category=textures (the HD
 *                        characters among them), a section of their own.
 *   REPLAYS         55   the fights REPLAYS kept (replays/recent, /saved), as
 *                        the launcher lists them, played without leaving the
 *                        game (game_main.c PortReplayGo); the player's X goes
 *                        back here. PHOTO MODE (F3) works in them.
 *
 * The ONLINE screen's pieces, as the FATALITY TRAINER's page. A mod turned
 * on or off counts from the game's next start, and the page says so. */
int plat_mouse_wheel(void);           /* platform.h */
#define XP_ROWS 9                       /* the rows a page shows at once */
static int xp_top[3];                   /* each list's first row shown */

static void xp_frame(const char *title, float *x, float *w)
{
    float vw = OnVW();

    PortOnlineT += (1.0f / 60.0f) / limeFPSScaleFactor;
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    limeDrawSprite((TEXTURE *)MainMenuBGTexture, 0.0f, 0.0f,
                   (float)limeScreenWidth, (float)limeScreenHeight,
                   0.0f, 0.0f, 1.0f, 0.75f, col);
    DrawVortex3D();
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    OnFill(0.0f, 0.0f, vw, 320.0f, 0.0f, 0.0f, 0.0f, 0.45f);
    *w = 330.0f;
    *x = (vw - *w) * 0.5f;
    OnPanel(*x - 14.0f, 30.0f, *w + 28.0f, 252.0f, 1.0f, 1);
    OnText(title, vw * 0.5f, 6.0f, 1, 0.95f, vw - 40.0f, OnGold, 1.0f);
}

/* the arrows of a list longer than the page, and the wheel; the top row */
static void xp_scroll(int which, int n, float x, float w, int id_up, int id_dn)
{
    int wheel = plat_mouse_wheel();
    int top = xp_top[which], most = n > XP_ROWS ? n - XP_ROWS : 0;

    if (n > XP_ROWS) {
        if (OnButton(id_up, "\xe2\x96\xb2", x + w + 2.0f, 40.0f, 14.0f, 40.0f, top > 0 ? BT_NORMAL : BT_OFF, 1.0f))
            top--;
        if (OnButton(id_dn, "\xe2\x96\xbc", x + w + 2.0f, 228.0f, 14.0f, 40.0f, top < most ? BT_NORMAL : BT_OFF, 1.0f))
            top++;
        top -= wheel;
    }
    xp_top[which] = top < 0 ? 0 : top > most ? most : top;
}

static void xp_back(void)
{
    long back = DrawButtonNew(&BUTTON_BACK, 0x1a7, 0x130, 1);
    limeDrawFONT(&GameFont, GameText(7),
                 FE_X(423.0f), FE_Y(296.0f), 1, FE_WidthScale, fontcol);
    if (back)
        PopFETaskDeferred();
    DrawTicker();
}

/* MODS: two pages, MODS and TEXTURE PACKS (Mary: the same section, pages
 * apart), each mod a card as the launcher's MOD MANAGER draws it -- its
 * picture, name, version, author, category and description, and its
 * switch. ESSENTIAL ones: the switch locked on. */
TEXTURE *lime_load_mod_picture(const char *folder);   /* draw_gl.c */
#define XP_CARDS 4                      /* the cards a page shows at once */
static int xp_tab;                      /* 0 MODS, 1 TEXTURE PACKS */

static const char *xp_cat(const char *c, int es)
{
    static const char *const k[] = { "textures", "audio", "music", "models", "mixed", "skin" };
    static const char *const v_es[] = { "TEXTURAS", "AUDIO", "MUSICA", "MODELOS", "MIXTO", "TRAJE" };
    static const char *const v_en[] = { "TEXTURES", "AUDIO", "MUSIC", "MODELS", "MIXED", "OUTFIT" };
    int i;
    for (i = 0; i < 6; i++)
        if (strcmp(c, k[i]) == 0)
            return es ? v_es[i] : v_en[i];
    return es ? "MIXTO" : "MIXED";
}

static void xp_cat_rgb(const char *c, float *r, float *g, float *b)
{
    /* the launcher's metals: textures blood, audio verdigris, music
     * oxblood-violet, models bronze, mixed steel */
    *r = 0.64f; *g = 0.13f; *b = 0.10f;
    if (strcmp(c, "audio") == 0)       { *r = 0.18f; *g = 0.48f; *b = 0.45f; }
    else if (strcmp(c, "music") == 0)  { *r = 0.43f; *g = 0.16f; *b = 0.33f; }
    else if (strcmp(c, "models") == 0 || strcmp(c, "skin") == 0) { *r = 0.66f; *g = 0.45f; *b = 0.16f; }
    else if (strcmp(c, "mixed") == 0)  { *r = 0.36f; *g = 0.43f; *b = 0.53f; }
}

static void FE_Task_ModsPage(int packs)
{
    static MODS_ITEM list[96];
    static TEXTURE *pic[96];
    static char pic_of[96][128];
    static int n_all, age, tab_set;
    int es = Language[0] == 'E' && Language[1] == 'S';
    int idx[96], n = 0, i, slot;
    float x, w, y;

    if (!tab_set) {                     /* --screen packs: the second page */
        xp_tab = packs;
        tab_set = 1;
    }
    if (age-- <= 0) {                   /* the folders read twice a second */
        n_all = mods_list(list, 96);
        for (i = 0; i < n_all; i++)
            if (strcmp(pic_of[i], list[i].folder)) {
                snprintf(pic_of[i], sizeof pic_of[i], "%s", list[i].folder);
                pic[i] = lime_load_mod_picture(list[i].folder);
            }
        age = 30;
    }
    for (i = 0; i < n_all; i++)
        if (list[i].pack == xp_tab)
            idx[n++] = i;
    xp_frame("MODS", &x, &w);

    /* the two pages */
    if (OnButton(OB_XPTAB0, "MODS", x, 36.0f, w * 0.5f - 2.0f, 16.0f,
                 xp_tab == 0 ? BT_MAIN : BT_NORMAL, 1.0f))
        xp_tab = 0;
    if (OnButton(OB_XPTAB0 + 1, "TEXTURE PACKS", x + w * 0.5f + 2.0f, 36.0f, w * 0.5f - 2.0f, 16.0f,
                 xp_tab == 1 ? BT_MAIN : BT_NORMAL, 1.0f))
        xp_tab = 1;

    /* the list, a card each */
    {
        int top = xp_top[xp_tab], most = n > XP_CARDS ? n - XP_CARDS : 0, wheel = plat_mouse_wheel();
        if (n > XP_CARDS) {
            if (OnButton(OB_XPUP, "\xe2\x96\xb2", x + w + 2.0f, 58.0f, 14.0f, 40.0f, top > 0 ? BT_NORMAL : BT_OFF, 1.0f))
                top--;
            if (OnButton(OB_XPDN, "\xe2\x96\xbc", x + w + 2.0f, 196.0f, 14.0f, 40.0f, top < most ? BT_NORMAL : BT_OFF, 1.0f))
                top++;
            top -= wheel;
        }
        xp_top[xp_tab] = top < 0 ? 0 : top > most ? most : top;
    }
    if (!n)
        OnText(xp_tab ? (es ? "NO HAY TEXTURE PACKS EN LA CARPETA MODS." : "NO TEXTURE PACKS IN THE MODS FOLDER.")
                      : (es ? "NO HAY MODS EN LA CARPETA MODS." : "NO MODS IN THE MODS FOLDER."),
               x + w * 0.5f, 120.0f, 1, 0.5f, w, OnDim, 1.0f);
    y = 58.0f;
    for (slot = 0, i = xp_top[xp_tab]; i < n && slot < XP_CARDS; i++, slot++, y += 46.0f) {
        MODS_ITEM *m = &list[idx[i]];
        TEXTURE *t = pic[idx[i]];
        float h = 43.0f, ix = x + 3.0f, iy = y + 3.0f, isz = h - 6.0f, tx0 = ix + isz + 6.0f;
        float cr, cg, cb;
        char line[160], desc[96];

        /* the plate */
        OnFill(x, y, w, h, 0.05f, 0.05f, 0.06f, m->on ? 0.82f : 0.6f);
        OnFrame(x, y, w, h, 0.8f, m->essential ? 0.85f : 0.36f, m->essential ? 0.66f : 0.33f,
                m->essential ? 0.34f : 0.30f, 0.9f);
        xp_cat_rgb(m->category, &cr, &cg, &cb);
        OnFill(x, y, 1.6f, h, cr, cg, cb, 1.0f);
        /* its picture, or its kind's metal with its first letter */
        if (t) {
            float c[4] = { 1.0f, 1.0f, 1.0f, m->on ? 1.0f : 0.55f };
            limeDrawSprite(t, OnX(ix), OnY(iy), OnW(isz), OnH(isz), 0.0f, 0.0f, 1.0f, 1.0f, c);
        } else {
            char l[2] = { m->name[0] >= 'a' && m->name[0] <= 'z' ? (char)(m->name[0] - 32) : m->name[0], 0 };
            OnFill(ix, iy, isz, isz, cr, cg, cb, 0.9f);
            OnText(l, ix + isz * 0.5f, iy + isz * 0.5f - 9.0f, 1, 0.8f, 0.0f, OnWhite, 1.0f);
        }
        OnFrame(ix, iy, isz, isz, 0.6f, 0.0f, 0.0f, 0.0f, 0.8f);
        /* the words */
        OnText(OnName(m->name), tx0, y + 3.0f, 0, 0.56f, w - (tx0 - x) - 84.0f, m->on ? OnWhite : OnDim, 1.0f);
        snprintf(line, sizeof line, "%s%s%s%s", m->version[0] ? "V" : "", m->version,
                 m->author[0] && m->version[0] ? "  -  " : "", OnName(m->author));
        snprintf(line + strlen(line), sizeof line - strlen(line), "%s%s", line[0] ? "  -  " : "",
                 xp_cat(m->category, es));
        OnText(line, tx0, y + 17.0f, 0, 0.36f, w - (tx0 - x) - 84.0f, OnAmber, 1.0f);
        {
            /* the description, upper case as the cards are, to its 72nd
             * letter (OnName keeps 39) */
            size_t k;
            for (k = 0; m->desc[k] && k < sizeof desc - 1; k++)
                desc[k] = m->desc[k] >= 'a' && m->desc[k] <= 'z' ? (char)(m->desc[k] - 32) : m->desc[k];
            desc[k] = 0;
            if (k > 72)
                memcpy(desc + 69, "...", 4);
        }
        OnText(desc, tx0, y + 29.0f, 0, 0.32f, w - (tx0 - x) - 6.0f, OnDim, 1.0f);
        /* the switch */
        if (OnButton(OB_XP0 + slot, m->essential ? (es ? "ESENCIAL" : "ESSENTIAL")
                                                 : m->on ? (es ? "ACTIVADO" : "ON") : (es ? "DESACTIVADO" : "OFF"),
                     x + w - 78.0f, y + 4.0f, 74.0f, 15.0f,
                     m->essential ? BT_OFF : m->on ? BT_MAIN : BT_NORMAL, 1.0f)
            && !m->essential && mods_set(m->folder, !m->on)) {
            m->on = !m->on;
            age = 0;
        }
    }
    OnRule(x, 245.0f, w, 1.0f);
    if (mods_changed())
        OnText(es ? "LOS CAMBIOS SE APLICAN AL REINICIAR EL JUEGO" : "THE CHANGES TAKE EFFECT WHEN THE GAME RESTARTS",
               x + w * 0.5f, 252.0f, 1, 0.42f, w, OnGold, 1.0f);
    else
        OnText(xp_tab ? (es ? "CADA PACK CAMBIA TEXTURAS DEL JUEGO. SE APLICA AL REINICIAR."
                            : "EACH PACK CHANGES THE GAME'S TEXTURES. IT APPLIES ON A RESTART.")
                      : (es ? "ACTIVA O DESACTIVA CADA MOD. ESSENTIALS SIEMPRE ESTA ACTIVO."
                            : "TURN EACH MOD ON OR OFF. ESSENTIALS IS ALWAYS ON."),
               x + w * 0.5f, 252.0f, 1, 0.40f, w, OnDim, 1.0f);
    xp_back();
}

void FE_Task_Mods(void)  { FE_Task_ModsPage(0); }
void FE_Task_Packs(void) { FE_Task_ModsPage(1); }

/* REPLAYS */
void PortReplayGo(const char *rel);     /* game_main.c */

int rp_replay_mode(const char *rel);    /* rollback_probe.c, port */

void FE_Task_Replays(void)
{
    static char rel[16][176], label[16][48];
    static int n, recent, age, mode[16], tab;
    int es = Language[0] == 'E' && Language[1] == 'S';
    int i, k, idx[16], m = 0;
    float x, w, y = 58.0f;
    static const char *const tabs[3] = { "1 VS 1", "TAG TEAM", "SIMUL" };

    if (age-- <= 0) {
        n = rp_menu_list(rel, label, 16, &recent);
        for (i = 0; i < n; i++)
            mode[i] = rp_replay_mode(rel[i]);
        age = 60;
    }
    /* port (Mary): a page for each mode -- one each, TAG TEAM and SIMUL */
    for (i = 0; i < n; i++)
        if (mode[i] == tab)
            idx[m++] = i;
    xp_frame(es ? "REPETICIONES" : "REPLAYS", &x, &w);
    for (k = 0; k < 3; k++)
        if (OnButton(OB_XPTAB0 + k, tabs[k], x + (w / 3.0f) * (float)k, 36.0f,
                     w / 3.0f - 2.0f, 16.0f, tab == k ? BT_MAIN : BT_NORMAL, 1.0f)) {
            tab = k;
            xp_top[2] = 0;
        }
    xp_scroll(2, m, x, w, OB_XPUP, OB_XPDN);
    if (!m)
        OnText(n == 0 ? (es ? "AUN NO HAY REPETICIONES: CADA PELEA SE GUARDA SOLA AL TERMINAR."
                            : "NO REPLAYS YET: EVERY FIGHT IS KEPT WHEN IT ENDS.")
                      : (es ? "NO HAY REPETICIONES DE ESTE MODO." : "NO REPLAYS OF THIS MODE."),
               x + w * 0.5f, 120.0f, 1, 0.46f, w, OnDim, 1.0f);
    for (k = xp_top[2]; k < m && k < xp_top[2] + XP_ROWS - 1; k++, y += 22.0f) {
        char line[96];
        i = idx[k];
        snprintf(line, sizeof line, "%s%s", i < recent ? "" : (es ? "GUARDADA: " : "KEPT: "),
                 OnName(label[i]));
        if (OnButton(OB_XP0 + (k - xp_top[2]), line, x, y, w, 19.0f, BT_NORMAL, 1.0f)) {
            printf("replays: %s from EXTRAS\n", rel[i]);
            PortReplayGo(rel[i]);
        }
    }
    OnRule(x, 245.0f, w, 1.0f);
    OnText(es ? "ESPACIO / A: PAUSA    F / Y: CAMARA LIBRE    F3 / L3+R3: MODO FOTO    B: VOLVER"
              : "SPACE / A: PAUSE    F / Y: FREE CAMERA    F3 / L3+R3: PHOTO MODE    B: BACK",
           x + w * 0.5f, 252.0f, 1, 0.36f, w, OnDim, 1.0f);
    xp_back();
}
