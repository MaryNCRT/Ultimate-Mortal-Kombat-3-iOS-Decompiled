/*
 * game_main.c -- the whole game, booted the way the device boots it.
 *
 *   umk3-game.exe <path to UMK3.app/res>
 *
 * runtime/menu_main.c drives the front end by hand: it calls the loader and
 * then Task_FEMain, and nothing past the menu can happen. This one runs the
 * game's own frame instead, so the menu, the loading screen and the fight
 * follow each other the way the binary sequences them. The order is read off
 * the binary:
 *
 *   -[UMK3AppDelegate startAppWithOptions:application:]   0x00064ae8
 *       limeGetLanguage(Language, 10)
 *       sprintf(buf, "TOS_URL_%s", Language)
 *       if (!limeGetPropertyString(buf)) Language = "EN"
 *       Load_SettingsData(); EASDK_Init(); ...
 *
 *   -[EAGLView createFramebuffer]                          0x0006190c
 *       GameCodeInit()     -- limeInit, the event manager, the debug window
 *
 *   -[EAGLView drawView], once per display-link tick       0x00061668
 *       glViewport; glClearColor(0, 0, 0, 1); glClear(colour | depth)
 *       GameCodeMain()     -- limeBegin, TaskFunctionList[CurrentTask](),
 *                             limeFinish, heartbeatUpdate
 *
 * CurrentTask starts at 0, Task_LoadSplashScreen, as it does in __common.
 *
 * The fight logic stores addresses in 32-bit words, so this program is built
 * for i686, with its data tables generated from the user's binary by
 * tools/logic_tables.py and verified by tools/check_logic_tables.py (see the
 * umk3-game target in CMakeLists.txt).
 *
 * Environment, for testing:
 *   UMK3_SHOT=<n>     tick n times, write umk3-game.ppm, quit
 *   UMK3_TAPS=<list>  scripted taps, "tick:x,y;tick:x,y;..." in game
 *                     coordinates (480x320), each a press held for 3 ticks;
 *                     the mouse is ignored while a script runs
 *   UMK3_SKIP_INTRO=1 no publisher logos (umk3.ini skip_intro=1)
 *   UMK3_BUTTONS=5|6  the button layout, over umk3.ini's buttons=
 *   UMK3_LOG_TASKS=1  print every change of CurrentTask and FE_CurrentTask
 *   UMK3_SCREEN=<n|name>  open that front-end screen once the menu is up
 *   UMK3_DBG_OPEN=<n> open the debug menu at tick n (with debug_keys)
 *   UMK3_DBG_KEY=<tick:k;...>  press F9+k at that tick (with debug_keys)
 *   UMK3_CRASH_TEST=<tick>     crash on purpose (the crash report)
 *   UMK3_LOG_P1=1              player one frame and buttons, every change
 *   UMK3_LOG_PACE=1            the frame pacing (input lag), once a second
 *   UMK3_LOG_PAD=1             the pad's buttons, every change (pad= in umk3.ini)
 *   UMK3_TEXQ=0|1|2          texture quality iphone / ipad / max (texture_quality=)
 *   UMK3_ASPECT=4:3|16:9|21:9  aspect ratio (aspect=); UMK3_UI=0|1 UI size (ui_size=)
 *   UMK3_HIDE_CONTROLS=0|1   on-screen controls (hide_controls=)
 *   UMK3_PAD=<auto|off|xinput|vvvv:pppp>  the pad, over umk3.ini's pad=
 *   UMK3_FRAME_DELAY=0         no late key read before a 60 Hz refresh
 *   UMK3_PACE_HZ=<hz>          pace as if the screen ran at <hz>
 *   UMK3_DBG_HITBOX=1          the hitboxes on (as the debug menu's TOOLS)
 *   UMK3_DBG_SPEED=<percent>   the fight's speed (TOOLS: FIGHT SPEED)
 *   UMK3_DBG_STATE="t:s1;t:l1" save / load a state slot by script
 *   UMK3_SHOTS=<t,t,...>       write umk3-shot-<t>.ppm at each tick, go on
 *   UMK3_ARCADE=<destiny,stage> with --fight: that rung of an Arcade ladder
 *   UMK3_PRACTICE=1            with --fight: as TRAINING, player two stands still
 *   UMK3_TWOUP=1               with --fight: two players on one PC, the clock running
 *   UMK3_TAG=<p1b,p2b>         with --fight: TAG TEAM, these the two partners
 *   UMK3_SIMUL=1               with UMK3_TAG: SIMUL, both of a team at once
 *   UMK3_TAG_SELECT=1          with UMK3_SCREENS: the screen opened is TAG TEAM's
 *   UMK3_FT="p1,p2,stage,n"    the FATALITY TRAINER's fight, finisher n of p1's
 *   UMK3_LOG_FT=1              its measuring, every change (distance, range, yes)
 *   UMK3_FT_FIRE=<t,t,...>     its ONE-BUTTON at those ticks (with UMK3_FT)
 *   UMK3_VSRULES_PREVIEW=<tick>[:hint]  the local versus's VS RULES window at that tick
 *   UMK3_RULES=<block>         an online fight's rules for every versus fight
 *                              ("r1;b5;t30;k-1;s1;h1", online_rules.h)
 *   UMK3_PADS=<tick:buttons:hold;...>  player one's pad by script (scripted_pad)
 *   UMK3_PALETTE=<p1,p2>       each side's colour 1..6 (palettes.c), also a --fight
 *   UMK3_SCREENS=<tick:n;...>  open front-end screen n at that tick, so one
 *                              session can walk the whole menu
 *
 * Keyboard, player 1, during a fight (runtime/platform's defaults):
 *   W A S D or the arrows   the joystick
 *   U  high punch   I  low punch   O  block
 *   J  high kick    K  low kick    L  run
 *   H  special (the S button of the five-button layout)
 *   P  pause menu   M  moves list   (Esc no longer quits)
 * umk3.ini key_up= ... key_moves= rebinds them (virtual-key codes).
 * The keys go straight into ReadControls' button and dial state (see
 * keyboard_buttons), so they do not need the on-screen controls.
 *
 * Debug, to skip the menus:
 *   umk3-game --fight <p1> <p2> [stage]     (or UMK3_FIGHT="p1,p2,stage")
 *   umk3-game --replay replays/saved/x.umkr a recorded fight, with the player
 *                                           (rollback_probe.c; the launcher's REPLAYS)
 *   umk3-game --list-pads                   the pads attached (for the launcher)
 *   umk3-game --list-monitors               the monitors (for the launcher)
 *   umk3-game --list-gpus / --list-audio    the GPUs and sound outputs (same)
 * goes straight from the main menu into a fight. A fighter is a name from
 * CharacterNames ("kitana", "kunglao", "sub-zero") or its number 0..25; the
 * stage is a Level_Info row, 0..15 (default 0). It sets what the select
 * screen would -- PLAYER1MODEL, PLAYER2MODEL, Character1/2, LevelSelect --
 * and hands the front end to Task_FEDestroy the way the tower does.
 *
 * A game started by double-click (stdout not redirected) writes everything it
 * prints -- task changes, loading steps, a crash's addresses -- to
 * logs/umk3-<date>-<time>.log beside the exe, one file per session. A log is
 * deleted once the error it shows has been found and fixed.
 */

extern int godot_menu;                  /* platform/godot_host.c */
int godot_select_here(void);
int godot_tower_over(void);             /* godot_tower.h */
int godot_over_over(void);              /* godot_over.h */
int godot_pause_over(void);             /* godot_pause.h */
void godot_pause_set(int k, int v);
int godot_pause_esc(void);
int godot_pause_busy(void);
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "rollback.h"
#include "online_rules.h"

#include "platform/platform.h"
#include "platform/gl.h"
#include "mods.h"
#include "debug_menu.h"
#include "settings_menu.h"
#include "profiles.h"
void mayhem_set_dir(const char *ini_path);     /* gamecode_stubs.c */
#include "mp_net.h"
#include "online_ui.h"
#include "pad_nav.h"
#include "render/rgl.h"
#include "smooth_models.h"
#include "hd_rig.h"
#include "neural_mod.h"
#include "fatal_trainer.h"
#include "photo_mode.h"
#include "gfx_preset.h"
#if !defined(_WIN32) && !defined(__EMSCRIPTEN__)
#include <unistd.h>                 /* readlink, setenv */
#endif

/* A scripted run (UMK3_SHOT) ignores the real keyboard, as it ignores the
 * mouse: a test window takes the focus when it opens, and whoever is typing
 * in another window would otherwise be pressing keys in the test. */
static int g_keys_off;
static long g_tick;                     /* the tick count, for UMK3_KEYS */

/* UMK3_KEYS="tick:keys:hold;..." -- player one's keys pressed by script, so a
 * test can type a move: keys joined with '+' from up down left right hp lp
 * bl hk lk run s (the special button), or p b k r for five buttons, esc
 * (the settings menu), ok (Enter) and tab (the next tab); held
 * for `hold` ticks (default 4).
 * Example, Scorpion's spear: "1000:left:4;1005:left:4;1010:lp:4". */
/* UMK3_PADS="tick:buttons:hold;..." -- player one's pad by script, for
 * testing the pad on the menus without one: up down left right and the
 * PB_* names in lower case (south east west north l1 r1 ... home), joined
 * with '+'; the pad counts as connected while the script runs. */
static void scripted_pad(PLAT_PAD *p)
{
    static const char *const pb[PB_COUNT] = {
        "south", "east", "west", "north", "l1", "r1", "l2", "r2",
        "select", "start", "l3", "r3", "home",
    };
    const char *q = getenv("UMK3_PADS");

    if (!q)
        return;
    memset(p, 0, sizeof *p);            /* the script's alone */
    p->connected = 1;
    p->kind = 2;
    while (*q) {
        long t = atol(q), hold = 4;
        const char *a = strchr(q, ':'), *b, *end = strchr(q, ';');

        if (!a || (end && a > end))
            break;
        a++;
        b = strchr(a, ':');
        if (b && (!end || b < end))
            hold = atol(b + 1);
        else
            b = end ? end : a + strlen(a);
        if (g_tick >= t && g_tick < t + hold) {
            const char *s = a;
            while (s < b) {
                size_t i, n = strcspn(s, "+:;");
                if (n == 2 && strncmp(s, "up", 2) == 0) p->up = 1;
                if (n == 4 && strncmp(s, "down", 4) == 0) p->down = 1;
                if (n == 4 && strncmp(s, "left", 4) == 0) p->left = 1;
                if (n == 5 && strncmp(s, "right", 5) == 0) p->right = 1;
                if (n == 5 && strncmp(s, "rleft", 5) == 0) p->rx = -1;
                if (n == 6 && strncmp(s, "rright", 6) == 0) p->rx = 1;
                for (i = 0; i < PB_COUNT; i++)
                    if (strlen(pb[i]) == n && strncmp(s, pb[i], n) == 0)
                        p->buttons |= 1u << i;
                s += n;
                if (*s == '+')
                    s++;
                else
                    break;
            }
        }
        q = end ? end + 1 : q + strlen(q);
    }
}

long port_tick_now(void) { return g_tick; }

static int scripted_key(int code)
{
    static const struct { const char *n; int code; } k_names[] = {
        { "up", PK_UP }, { "down", PK_DOWN }, { "left", PK_LEFT },
        { "right", PK_RIGHT }, { "hp", PK_HP }, { "lp", PK_LP },
        { "bl", PK_BL }, { "hk", PK_HK }, { "lk", PK_LK },
        { "run", PK_RUN }, { "s", PK_SPECIAL },
        { "p", PK_5_P }, { "b", PK_5_B }, { "k", PK_5_K }, { "r", PK_5_R },
        { "esc", PK_SETTINGS }, { "ok", PK_OK },
        { "tab", PK_DBG_PAGE_NEXT },
        /* PHOTO MODE (photo_mode.c) */
        { "hdview", PK_HDVIEW }, { "photo", PK_PHOTO }, { "shot", PK_PH_SHOT }, { "phtab", PK_PH_TAB },
        { "phhide", PK_PH_HIDE }, { "phreset", PK_PH_RESET },
        { "phrise", PK_PH_RISE }, { "phsink", PK_PH_SINK },
        { "phrolll", PK_PH_ROLL_L }, { "phrollr", PK_PH_ROLL_R },
        { "phup", PK_PH_NAV_UP }, { "phdown", PK_PH_NAV_DOWN },
        { "phleft", PK_PH_NAV_LEFT }, { "phright", PK_PH_NAV_RIGHT },
        { "pause", PK_PAUSE }, { "phplay", PK_PH_PLAY }, { "hdview", PK_HDVIEW },
    };
    const char *q = getenv("UMK3_KEYS");

    while (q && *q) {
        long t = atol(q);
        const char *a = strchr(q, ':'), *b, *end = strchr(q, ';');
        long hold = 4;

        if (!a || (end && a > end))
            break;
        a++;
        b = strchr(a, ':');
        if (b && (!end || b < end))
            hold = atol(b + 1);
        else
            b = end ? end : a + strlen(a);
        if (g_tick >= t && g_tick < t + hold) {
            const char *p = a;
            while (p < b) {
                size_t i, n = strcspn(p, "+:;");
                for (i = 0; i < sizeof k_names / sizeof k_names[0]; i++)
                    if (strlen(k_names[i].n) == n
                        && strncmp(p, k_names[i].n, n) == 0
                        && k_names[i].code == code)
                        return 1;
                p += n;
                if (*p == '+')
                    p++;
                else
                    break;
            }
        }
        q = end ? end + 1 : NULL;
    }
    return 0;
}
#define plat_key(code) (g_keys_off ? scripted_key(code) \
                        : ((plat_key)(code) || scripted_key(code)))
static int game_key(int code) { return plat_key(code); }

#define VIRT_W 480
#define VIRT_H 320
#define SCALE    2

/* The surface the game lays itself out on. Port, not in the binary: the
 * launcher's UI size (umk3.ini ui_size=) picks it. IPHONE is the retail
 * 480x320. IPAD is 960x640, the same 3:2 at twice the size: SetupFEScale
 * then gives FE_WidthScale 2 and HUD_Scale 1.75 -- the binary's own path for
 * a big screen -- so the menus fill the window as before and the fight's
 * buttons and bars come out at 1.75/2 of their iPhone size. Touches,
 * scripted taps and the pad's HUD taps are given in 480x320 and scaled by
 * g_ui_k. */
static int   g_virt_w = VIRT_W, g_virt_h = VIRT_H;
static float g_ui_k = 1.0f;
/* aspect= (launcher): the surface's shape, w/h. 3:2 is the device's. */
static float g_aspect = 1.5f;

/* The front end lays itself out by its width and, on a surface wider than
 * 3:2, would crop its own top and bottom (SetupFEScale's FE_YOffset goes
 * negative). So from 16:9 up the menus keep 3:2 -- centred, the bars black
 * or the marco= picture -- and only the fight (CurrentTask 6) gets the wide
 * surface: its HUD is anchored to limeScreenWidth's edges at the menus'
 * FE and HUD scales, and LIMEDS_Set3dMode widens the view. 4:3 is one
 * surface for both, as the iPad build has it. Port, not in the binary. */
static int g_menu_w = VIRT_W, g_menu_h = VIRT_H;
static int g_fight_w = VIRT_W, g_fight_h = VIRT_H;
static int g_surface = -1;              /* 0 menus, 1 fight */

void lime_gl_set_screen(int w, int h);
void lime_menu_set_screen(int w, int h);

static void use_surface(int fight)
{
    if (fight == g_surface)
        return;
    g_surface = fight;
    g_virt_w = fight ? g_fight_w : g_menu_w;
    g_virt_h = fight ? g_fight_h : g_menu_h;
    lime_menu_set_screen(g_virt_w, g_virt_h);
    lime_gl_set_screen(g_virt_w, g_virt_h);
}

/* the picture's shape, for a menu drawn over the whole window (debug_menu.c
 * draw_ios): 4:3 shows only the middle of a 16:9 window */
float port_aspect(void) { return g_aspect; }

static float parse_aspect(const char *v)
{
    float a = 0.0f, b = 0.0f;

    if (sscanf(v, "%f:%f", &a, &b) == 2 && a > 0.0f && b > 0.0f && a / b >= 1.0f && a / b <= 4.0f)
        return a / b;
    return 1.5f;
}

void  lime_platform_set_asset_root(const char *path);
void  lime_gl_set_screen(int w, int h);
void  lime_menu_set_screen(int w, int h);

void  limeGetLanguage(char *dst, int len);
const char *limeGetPropertyString(const char *key);
void  Load_SettingsData(void);
void  GameCodeInit(void);
void  fight_runtime_init(void);
void  GameCodeMain(void);

void  lime_menu_advance_clock(double seconds);
void  lime_touch_began(float x, float y);
void  lime_touch_moved(float x, float y, float prev_x, float prev_y);
void  lime_touch_ended(float x, float y, float prev_x, float prev_y);
void  lime_app_resign_active(void);
void  lime_app_become_active(void);

extern char Language[10];
extern int  CurrentTask;
extern umk3_long SplashCount;                /* Task_LoadSplashScreen's frame */
extern float StaticMeshAmbient[3];      /* CreateFadedRGBS's offset */
extern int  FE_CurrentTask;
extern int  PortPractice;             /* FrontEnd.c: training */
extern umk3_long PLAYER1MODEL, PLAYER2MODEL, Character1, Character2, LevelSelect,
            Character2Override;
extern const char *CharacterNames[27];

/* A fighter's name for a log line, or "?" when c is no fighter: a debug or
 * watched fight put back Character1/2 = -1 (none picked), and
 * CharacterNames[-1 % 26] -- C's remainder keeps the sign -- read before the
 * table. That printf crashed the game as an online fight watched from
 * SPECTATORS ended (crash report 2026-12-12, "debug: fight over, " then
 * ucrtbase reading 0xffffffff). */
static const char *char_name(long c)
{
    return (c >= 0 && c < 27 && CharacterNames[c]) ? CharacterNames[c] : "?";
}

extern float limeTouchScreenX[10], limeTouchScreenY[10];
extern void *G;                         /* GAMESTATE *, the fight engine's state */
extern umk3_long  Player1NumButtons;        /* 5 or 6, Settings[4] */
extern umk3_long  Player2NumButtons;
extern umk3_long  GameMode;
extern int   PortKeyButtonsP2[7], PortKeyDialP2;
extern int   Settings[10];

/* Keyboard -> player 1, straight into the engine's button state: no
 * synthetic touches, so it does not depend on where the on-screen controls
 * are, or on them being shown (hide_controls=1). ReadControls (GameCode.c)
 * ORs PortKeyButtons into ButtonStates after its touch scan and takes
 * PortKeyDial as JoystickState, every tick, so a held key is a held button
 * -- what the hold-and-release moves need. The mouse is still a finger.
 *
 * Button indices: six buttons HP LP BL HK LK RN = 0 1 2 3 4 5, five buttons
 * (DEFAULT_CustomButtonsPos5) P = 0, B = 2, K = 3, R = 5, and the special
 * button S = 6. Each layout has its own keys: key_hp .. key_run for six,
 * key5_p/b/k/r and key_special for five. */
extern int PortKeyButtons[7], PortKeyDial;

static PLAT_PAD g_pad;                  /* player one's pad, read each tick */
static PLAT_PAD g_pad2;                 /* player two's (p2pad=), port */

/* The pad combination that opens the debug menu: umk3.ini pad_dbg_menu=,
 * button names joined by "+" (SOUTH EAST WEST NORTH L1 R1 L2 R2 SELECT START
 * L3 R3 HOME). L3+R3 unless it says otherwise; empty = none. */
static unsigned g_pad_dbg_mask = (1u << PB_L3) | (1u << PB_R3);

static unsigned pad_combo(const char *v)
{
    static const char *const names[PB_COUNT] = {
        "SOUTH", "EAST", "WEST", "NORTH", "L1", "R1", "L2", "R2",
        "SELECT", "START", "L3", "R3", "HOME",
    };
    unsigned m = 0;
    int i;

    while (*v) {
        size_t n = strcspn(v, "+");
        for (i = 0; i < PB_COUNT; i++)
            if (strlen(names[i]) == n && _strnicmp(v, names[i], n) == 0)
                m |= 1u << i;
        v += n;
        if (*v)
            v++;
    }
    return m;
}

/* The pad's buttons for each action, as masks of PB_* bits (any one of
 * them presses it). By position unless umk3.ini says otherwise: the face
 * buttons as the arcade's -- punches on the left, kicks on the right, high
 * on top -- R1 block, L1 / L2 run, R2 the special button, START pause and
 * SELECT the moves list. With five buttons both left ones punch and both
 * right ones kick. The launcher's GAMEPAD tab writes pad_<action>= (pad_hp
 * .. pad_run, pad_special, pad_pause, pad_moves) and pad5_<p|b|k|r>=, button
 * names joined by "+"; an empty value leaves the action without a button.
 * Indices as PortKeyButtons: HP LP BL HK LK RN S. */
static unsigned g_pad6[7] = {
    1u << PB_WEST, 1u << PB_SOUTH, 1u << PB_R1, 1u << PB_NORTH,
    1u << PB_EAST, (1u << PB_L1) | (1u << PB_L2), 1u << PB_R2,
};
static unsigned g_pad5[7] = {
    (1u << PB_WEST) | (1u << PB_NORTH), 0, 1u << PB_R1,
    (1u << PB_SOUTH) | (1u << PB_EAST), 0,
    (1u << PB_L1) | (1u << PB_L2), 1u << PB_R2,
};
static unsigned g_pad_pause = 1u << PB_START;
/* port: the pad's button for the settings menu (pad_settings=, HOME unless
 * the player binds another) */
static unsigned g_pad_settings = 1u << PB_HOME;
static unsigned g_p2pad_settings = 1u << PB_HOME;
static unsigned g_pad_moves = 1u << PB_SELECT;
/* port: the pad's VERSUS RULES (pad_rules=, SELECT unless bound) */
static unsigned g_pad_rules = 1u << PB_SELECT;
/* PHOTO MODE in and out (pad_photo=, photo_mode.c): both sticks pressed */
static unsigned g_pad_photo = (1u << PB_L3) | (1u << PB_R3);
static unsigned g_p2pad_rules = 1u << PB_SELECT;
/* TAG TEAM (port, logic/port_tag.h): change fighter and the assist, each
 * player's own (pad_tag=, pad_assist=): the left and the right stick
 * pressed. HP+HK and LP+LK do the same with any layout. */
static unsigned g_pad_tag = 1u << PB_L3, g_pad_assist = 1u << PB_R3;
static unsigned g_p2pad_tag = 1u << PB_L3, g_p2pad_assist = 1u << PB_R3;

/* Player two's pad, the same actions and defaults: the launcher's GAMEPAD
 * tab for player two writes p2pad_<action>= and p2pad5_<p|b|k|r>= (port). */
static unsigned g_p2pad6[7] = {
    1u << PB_WEST, 1u << PB_SOUTH, 1u << PB_R1, 1u << PB_NORTH,
    1u << PB_EAST, (1u << PB_L1) | (1u << PB_L2), 1u << PB_R2,
};
static unsigned g_p2pad5[7] = {
    (1u << PB_WEST) | (1u << PB_NORTH), 0, 1u << PB_R1,
    (1u << PB_SOUTH) | (1u << PB_EAST), 0,
    (1u << PB_L1) | (1u << PB_L2), 1u << PB_R2,
};
static unsigned g_p2pad_pause = 1u << PB_START;
static unsigned g_p2pad_moves = 1u << PB_SELECT;

int rb_active(void);                    /* rollback.c */

static int g_keys_swapped;              /* godot_pads_set, below */

/* A key of one player's set, or the other's when VERSUS gave player two the
 * first one (player one plays with a pad) */
static int vs_key(int c)
{
    static const int set[][2] = {
        { PK_UP, PK_P2_UP }, { PK_DOWN, PK_P2_DOWN }, { PK_LEFT, PK_P2_LEFT }, { PK_RIGHT, PK_P2_RIGHT },
        { PK_HP, PK_P2_HP }, { PK_LP, PK_P2_LP }, { PK_BL, PK_P2_BL }, { PK_HK, PK_P2_HK }, { PK_LK, PK_P2_LK },
        { PK_RUN, PK_P2_RUN }, { PK_SPECIAL, PK_P2_SPECIAL }, { PK_5_P, PK_P2_5_P }, { PK_5_B, PK_P2_5_B },
        { PK_5_K, PK_P2_5_K }, { PK_5_R, PK_P2_5_R }, { PK_TAG, PK_P2_TAG }, { PK_ASSIST, PK_P2_ASSIST },
    };
    int i;

    for (i = 0; g_keys_swapped && GameMode == 6 && i < (int)(sizeof set / sizeof set[0]); i++)
        if (set[i][0] == c || set[i][1] == c)
            return plat_key(set[i][set[i][0] == c]);
    return plat_key(c);
}

static void keyboard_buttons(void)
{
    static const int keys6[7][2] = {    /* button index 0..6, two keys each */
        { PK_HP, PK_P2_HP }, { PK_LP, PK_P2_LP }, { PK_BL, PK_P2_BL },
        { PK_HK, PK_P2_HK }, { PK_LK, PK_P2_LK }, { PK_RUN, PK_P2_RUN },
        { PK_SPECIAL, PK_P2_SPECIAL },
    };
    static const int keys5[7][2] = {    /* P - B K - R S; -1: no button */
        { PK_5_P, PK_P2_5_P }, { -1, -1 }, { PK_5_B, PK_P2_5_B },
        { PK_5_K, PK_P2_5_K }, { -1, -1 }, { PK_5_R, PK_P2_5_R },
        { PK_SPECIAL, PK_P2_SPECIAL },
    };
    /* (dx, dy) -> CheckLeftDial + 1: 1 up, 2 up-right ... 8 up-left */
    static const int dial[3][3] = {     /* [dy + 1][dx + 1] */
        { 8, 1, 2 }, { 7, 0, 3 }, { 6, 5, 4 },
    };
    /* The layout this machine's player plays with. Online (rollback.c,
     * rb_game_buttons) Player1NumButtons is the host's on both machines, so
     * a guest with 6 buttons and a host with 5 had his keys read with the 5
     * layout -- no LP, no LK (Mary, 2026-12-19: Stryker's low punch and low
     * kick did nothing); his own setting is what he presses. */
    int mine = rb_active() ? (Settings[4] == 5 ? 5 : 6) : (int)Player1NumButtons;
    const int (*keys)[2] = (mine == 6) ? keys6 : keys5;
    const int (*keys2)[2] = (Player2NumButtons == 6) ? keys6 : keys5;
    const unsigned *padb = (mine == 6) ? g_pad6 : g_pad5;
    int dx, dy, b, live = CurrentTask == 6;
    /* GameMode 6 (DUELO, two players on one device): player one has the
     * first key set and the first pad, player two the second set and the
     * second pad. Otherwise both sets and both pads drive player one. */
    int duel = GameMode == 6, two = !duel;
    const unsigned *padb2 =
        ((duel ? (int)Player2NumButtons : mine) == 6)
        ? g_p2pad6 : g_p2pad5;
    PLAT_PAD p2 = g_pad2;

    dx = (vs_key(PK_RIGHT) || (two && (vs_key(PK_P2_RIGHT) || p2.right))
          || g_pad.right)
       - (vs_key(PK_LEFT) || (two && (vs_key(PK_P2_LEFT) || p2.left))
          || g_pad.left);
    dy = (vs_key(PK_DOWN) || (two && (vs_key(PK_P2_DOWN) || p2.down))
          || g_pad.down)
       - (vs_key(PK_UP) || (two && (vs_key(PK_P2_UP) || p2.up))
          || g_pad.up);
    PortKeyDial = live ? dial[dy + 1][dx + 1] : 0;

    unsigned p1b = g_pad.buttons;
    for (b = 0; b < 7; b++)
        PortKeyButtons[b] = live && keys[b][0] >= 0
            && (vs_key(keys[b][0])
                || (two && (vs_key(keys[b][1]) || (p2.buttons & padb2[b])))
                || (p1b & padb[b]));

    dx = (vs_key(PK_P2_RIGHT) || p2.right) - (vs_key(PK_P2_LEFT) || p2.left);
    dy = (vs_key(PK_P2_DOWN) || p2.down) - (vs_key(PK_P2_UP) || p2.up);
    PortKeyDialP2 = live && duel ? dial[dy + 1][dx + 1] : 0;
    for (b = 0; b < 7; b++)
        PortKeyButtonsP2[b] = live && duel && keys2[b][1] >= 0
            && (vs_key(keys2[b][1]) || (p2.buttons & padb2[b]));

    /* TAG TEAM's two (GameCode.c puts them in the fight's word, and in
     * what an online fight sends): player one's, and in a duel player
     * two's from the second set and pad, as the buttons above */
    {
        extern int PortTagBtn[2], PortAssistBtn[2];
        PortTagBtn[0] = live && (vs_key(PK_TAG) || (p1b & g_pad_tag)
                                 || (two && (vs_key(PK_P2_TAG) || (p2.buttons & g_p2pad_tag))));
        PortAssistBtn[0] = live && (vs_key(PK_ASSIST) || (p1b & g_pad_assist)
                                    || (two && (vs_key(PK_P2_ASSIST) || (p2.buttons & g_p2pad_assist))));
        PortTagBtn[1] = live && duel && (vs_key(PK_P2_TAG) || (p2.buttons & g_p2pad_tag));
        PortAssistBtn[1] = live && duel && (vs_key(PK_P2_ASSIST) || (p2.buttons & g_p2pad_assist));
    }
}

/* --fight: -1 until parsed. */
static long g_fight_p1 = -1, g_fight_p2 = -1, g_fight_stage = 0;
static int  g_rp_hover = -1;            /* REPLAYS: the button under the mouse */
static int  g_rp_hidden;                /* REPLAYS: HIDE, the fight alone */
static int  g_rp_hint;                  /* frames left of the "how back" line */
static int  g_rp_hide_wait;             /* HIDE: the click that hid it still down */
static int  g_quit_now;                 /* REPLAYS: the player's X */
static int  g_fight_override;           /* Character2Override is ours */
extern int  DbgPalette[2], DbgFightActive;      /* runtime/debug_menu.c */

/* A debug fight is a visit: what the player had chosen -- fighters, stage,
 * mode and the Arcade rung -- is saved when it starts and put back once the
 * game is in the front end again, so neither its fighters nor the ladder
 * step its win or loss took stay for any mode after it. A port feature, not
 * in the binary. The boss jump and UMK3_ARCADE climb a ladder on purpose
 * and keep what the fight did. */
static struct {
    int  on, keep, fought;
    long c1, c2, m1, m2, level, mode, destiny;
    int  stage;
} g_dbg_saved;

/* A fighter by number or by name, ignoring case, spaces and hyphens. */
static long fighter_id(const char *s)
{
    long i;
    char *end;

    i = strtol(s, &end, 10);
    if (*s && *end == 0)
        return (i >= 0 && i < 27) ? i : -1;
    for (i = 0; i < 27; i++) {
        const char *a = CharacterNames[i], *b = s;
        for (;;) {
            while (*a == ' ' || *a == '-') a++;
            while (*b == ' ' || *b == '-' || *b == '_') b++;
            if (!*a || !*b || (*a | 0x20) != (*b | 0x20))
                break;
            a++, b++;
        }
        if (!*a && !*b)
            return i;
    }
    return -1;
}

static void parse_fight(const char *p1, const char *p2, const char *stage)
{
    g_fight_p1 = fighter_id(p1);
    g_fight_p2 = fighter_id(p2);
    g_fight_stage = stage ? atol(stage) : 0;
    if (g_fight_p1 < 0 || g_fight_p2 < 0 || g_fight_stage < 0
        || g_fight_stage > 15) {
        fprintf(stderr, "--fight: unknown fighter or stage (%s %s %s)\n",
                p1, p2, stage ? stage : "0");
        g_fight_p1 = g_fight_p2 = -1;
    }
}

static void save_shot_as(const char *name, int w, int h);

static void save_shot(int w, int h)
{
    save_shot_as("umk3-game.ppm", w, h);
}

static void save_shot_as(const char *name, int w, int h)
{
    unsigned char *px = (unsigned char *)malloc((size_t)w * h * 3);
    FILE *f;
    int y;

    if (px == NULL)
        return;
    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, w, h, GL_RGB, GL_UNSIGNED_BYTE, px);
    f = fopen(name, "wb");
    if (f) {
        fprintf(f, "P6\n%d %d\n255\n", w, h);
        for (y = h - 1; y >= 0; y--)
            fwrite(px + (size_t)y * w * 3, 1, (size_t)w * 3, f);
        fclose(f);
        printf("wrote %s (%dx%d)\n", name, w, h);
    }
    free(px);
}

static int  g_cfg_buttons;            /* buttons=5|6: the launcher's layout */
/* 1 for a tick when one of the game's menus changed Settings[4] (FrontEnd.c
 * OPTIONS, GameCode.c the pause menu): the player's choice (issue #253) */
int PortButtonsChosen;
int port_tick_unseen;                   /* this tick's picture is not shown (smooth_models.c) */
/* KOMBO SLIDE (umk3.ini kombo_slide=, the settings menu's GAME): 1 the
 * original's push apart mid-kombo, 0 none -- offline only (mkreact.c) */
int port_kombo_slide = 1;

/* -[UMK3AppDelegate startAppWithOptions:application:], the part that is the
 * game's: the language, with English when the bundle has no terms-of-service
 * URL for it, and the settings. The rest is UIKit and the EA SDK. */
static void start_app(void)
{
    char key[30];

    limeGetLanguage(Language, 10);
    snprintf(key, sizeof key, "TOS_URL_%s", Language);
    if (limeGetPropertyString(key) == NULL)
        memcpy(Language, "EN", 3);
    Load_SettingsData();
    /* port: the layout chosen in the launcher wins over the saved one; the
     * pause menu can still change it for the session */
    if (g_cfg_buttons == 5 || g_cfg_buttons == 6)
        Settings[4] = g_cfg_buttons;
}

/* What a report needs to be read: the build, the system and the settings.
 * Written into every crash report and at the top of every session log (so a
 * Linux run, which has no crash report, has it too). UMK3_VERSION comes from
 * the launcher that compiled the game (lib/compile.js, its package.json). */
#define UMK3_STR2(x) #x
#define UMK3_STR(x)  UMK3_STR2(x)
#ifdef UMK3_VERSION
#define UMK3_VERSION_STR UMK3_STR(UMK3_VERSION)
#else
#define UMK3_VERSION_STR "dev"
#endif

static char g_gpu[200];                 /* GL_RENDERER / GL_VERSION, read at start */

#ifdef _WIN32
#include <windows.h>
#include <process.h>                   /* _cexit (the exit with DLSS 5) */
#else
#include <sys/utsname.h>
#endif

int lime_texture_count(long *pixels);   /* draw_gl.c */

/* Every five minutes, the process's memory and the textures loaded, to the
 * log: whether a long session grows, and in what (Mary: lag and memory after
 * the game has been open a long time). Port. */
static void mem_log(void)
{
    static double start, next;
    double now = plat_time();
    long px = 0, mb = -1;
    int n;

    if (start == 0.0)
        start = next = now;
    if (now < next)
        return;
    next = now + 300.0;
#ifdef _WIN32
    {
        typedef struct { DWORD cb, faults; SIZE_T peak_ws, ws, q[4], pagefile, peak_pagefile; } pmc_t;
        typedef BOOL (WINAPI *pmi_t)(HANDLE, pmc_t *, DWORD);
        pmi_t pmi = (pmi_t)(void *)GetProcAddress(GetModuleHandleA("kernel32.dll"), "K32GetProcessMemoryInfo");
        pmc_t c;
        memset(&c, 0, sizeof c);
        c.cb = sizeof c;
        if (pmi && pmi(GetCurrentProcess(), &c, sizeof c))
            mb = (long)(c.pagefile >> 20);
    }
#elif !defined(__EMSCRIPTEN__)
    {
        FILE *f = fopen("/proc/self/statm", "r");
        long pages = 0, rss = 0;
        if (f) {
            if (fscanf(f, "%ld %ld", &pages, &rss) == 2)
                mb = rss * (sysconf(_SC_PAGESIZE) / 1024) / 1024;
            fclose(f);
        }
    }
#endif
    n = lime_texture_count(&px);
    printf("memory: %ld MB, %d textures (%ld MB of pixels), after %.0f min\n",
           mb, n, px * 4 / (1024 * 1024), (now - start) / 60.0);
}

static void system_name(char *out, int n)
{
#ifdef _WIN32
    /* RtlGetVersion: GetVersionEx stops at 6.2 for an exe without a
     * manifest. Wine says so through wine_get_version. */
    typedef LONG (WINAPI *rtlver)(OSVERSIONINFOW *);
    typedef const char *(*winever)(void);
    HMODULE nt = GetModuleHandleA("ntdll.dll");
    rtlver rv = nt ? (rtlver)(void *)GetProcAddress(nt, "RtlGetVersion") : NULL;
    winever wv = nt ? (winever)(void *)GetProcAddress(nt, "wine_get_version") : NULL;
    OSVERSIONINFOW vi;

    memset(&vi, 0, sizeof vi);
    vi.dwOSVersionInfoSize = sizeof vi;
    if (rv && rv(&vi) == 0)
        snprintf(out, (size_t)n, "Windows %lu.%lu build %lu%s%s",
                 (unsigned long)vi.dwMajorVersion, (unsigned long)vi.dwMinorVersion,
                 (unsigned long)vi.dwBuildNumber, wv ? ", Wine " : "", wv ? wv() : "");
    else
        snprintf(out, (size_t)n, "Windows (version not read)");
#else
    struct utsname u;

    if (uname(&u) == 0)
        snprintf(out, (size_t)n, "%s %s %s", u.sysname, u.release, u.machine);
    else
        snprintf(out, (size_t)n, "Linux (uname failed)");
#endif
}

static int port_report_context(char *out, int n)
{
    static const char *const mode[3] = { "window", "borderless", "fullscreen" };
    static const char *const texq[3] = { "IPHONE", "IPAD", "NO LIMIT" };
    static const char *const rend[3] = { "OpenGL", "Vulkan", "Direct3D 12" };
    struct port_gfx g;
    char sys[160], rres[32], aa[16], sm[16];

    system_name(sys, sizeof sys);
    port_gfx_get(&g);
    if (g.rw > 0)
        snprintf(rres, sizeof rres, "%dx%d", g.rw, g.rh);
    else
        snprintf(rres, sizeof rres, "the window's");
    if (g.aa)
        snprintf(aa, sizeof aa, "x%d", g.aa);
    else
        snprintf(aa, sizeof aa, "off");
    if (port_smooth_models)
        snprintf(sm, sizeof sm, "level %d", port_smooth_models);
    else
        snprintf(sm, sizeof sm, "off");
    return snprintf(out, (size_t)n,
                    "Version %s, %d-bit, built %s\r\n"
                    "System: %s\r\n"
                    "Renderer: %s (asked: %s)\r\n"
                    "GPU: %s\r\n"
                    "Video: %dx%d %s, 3D resolution %s, antialiasing %s, aspect %s, "
                    "interface %s, textures %s\r\n"
                    "Language %s, smooth animations %s, smooth models %s, enhanced lighting %s, "
                    "mods on %d\r\n\r\n",
                    UMK3_VERSION_STR, (int)(sizeof(void *) * 8), __DATE__,
                    sys,
                    rend[rgl_renderer % 3], rend[port_renderer() % 3],
                    g_gpu[0] ? g_gpu : "(not read yet)",
                    g.w, g.h, mode[g.mode % 3], rres, aa,
                    g.aspect, g.ui ? "IPAD" : "IPHONE", texq[g.texq % 3],
                    port_language()[0] ? port_language() : "system",
                    port_smooth_anims ? "on" : "off", sm, rgl_shadows ? "on" : "off",
                    mods_count(NULL));
}

#ifdef _WIN32
/* A crash prints where it happened, as offsets into the executable, so that
 *   i686-w64-mingw32-addr2line -f -e umk3-game.exe 0x<image base + offset>
 * names the function. Bringing up a fight engine of two thousand functions
 * crashes in places no log line was planned for; this is the log line. */
#include <windows.h>
#include <io.h>
#include <stdint.h>



/* The function an address falls in, from the exe's own COFF symbol table
 * (the build does not strip it): the nearest function symbol at or below
 * the address. Read from the file on disk, so it works after any crash
 * that leaves the file system usable. "?" when nothing matches. */
static void crash_symbol(const void *addr, char *out, size_t n)
{
    HMODULE self = GetModuleHandleA(NULL);
    unsigned long rva = (unsigned long)((uintptr_t)addr - (uintptr_t)self);
    unsigned long best = 0;
    char path[MAX_PATH], name[9];
    unsigned char h[24], *syms = NULL, *sec = NULL;
    unsigned long pe, symtab, nsym, nsec, opt, strsz = 0, i;
    char *strs = NULL;
    FILE *f;

    snprintf(out, n, "?");
    {
        /* outside the exe: name the DLL instead (opengl32, a driver...) */
        HMODULE m = NULL;
        if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS
                               | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                               (LPCSTR)addr, &m) && m != self) {
            char *base;
            if (!GetModuleFileNameA(m, path, MAX_PATH))
                strcpy(path, "?");
            base = strrchr(path, '\\');
            snprintf(out, n, "%s+0x%lx", base ? base + 1 : path,
                     (unsigned long)((uintptr_t)addr - (uintptr_t)m));
            return;
        }
        if (!m) {
            snprintf(out, n, "0x%08lx (no module)",
                     (unsigned long)(uintptr_t)addr);
            return;
        }
    }
    if (!GetModuleFileNameA(NULL, path, MAX_PATH) || !(f = fopen(path, "rb")))
        return;
    if (fseek(f, 0x3c, SEEK_SET) || fread(h, 1, 4, f) != 4)
        goto done;
    pe = h[0] | h[1] << 8 | (unsigned long)h[2] << 16 | (unsigned long)h[3] << 24;
    if (fseek(f, (long)pe, SEEK_SET) || fread(h, 1, 24, f) != 24)
        goto done;
    nsec   = h[6] | h[7] << 8;
    symtab = h[12] | h[13] << 8 | (unsigned long)h[14] << 16 | (unsigned long)h[15] << 24;
    nsym   = h[16] | h[17] << 8 | (unsigned long)h[18] << 16 | (unsigned long)h[19] << 24;
    opt    = h[20] | h[21] << 8;
    if (!symtab || !nsym || nsym > 1000000 || !nsec || nsec > 96)
        goto done;
    sec  = malloc(nsec * 40);
    syms = malloc(nsym * 18);
    if (!sec || !syms || fseek(f, (long)(pe + 24 + opt), SEEK_SET)
        || fread(sec, 40, nsec, f) != nsec
        || fseek(f, (long)symtab, SEEK_SET) || fread(syms, 18, nsym, f) != nsym
        || fread(h, 1, 4, f) != 4)
        goto done;
    strsz = h[0] | h[1] << 8 | (unsigned long)h[2] << 16 | (unsigned long)h[3] << 24;
    if (strsz >= 4 && strsz < (64ul << 20) && (strs = malloc(strsz)) != NULL) {
        memset(strs, 0, 4);
        if (fread(strs + 4, 1, strsz - 4, f) != strsz - 4)
            strsz = 0;
    }
    for (i = 0; i < nsym; i++) {
        const unsigned char *s = syms + i * 18;
        unsigned secno = s[12] | s[13] << 8;
        unsigned long v = s[8] | s[9] << 8 | (unsigned long)s[10] << 16
                        | (unsigned long)s[11] << 24;
        unsigned type = s[14] | s[15] << 8;

        if (secno >= 1 && secno <= nsec && (type & 0x20)) {   /* a function */
            const unsigned char *sh = sec + (secno - 1) * 40;
            unsigned long at = v + (sh[12] | sh[13] << 8
                                    | (unsigned long)sh[14] << 16
                                    | (unsigned long)sh[15] << 24);
            if (at <= rva && at >= best) {
                best = at;
                if (s[0] | s[1] | s[2] | s[3]) {
                    memcpy(name, s, 8);
                    name[8] = 0;
                    snprintf(out, n, "%s+0x%lx", name, rva - at);
                } else {
                    unsigned long o = s[4] | s[5] << 8
                                    | (unsigned long)s[6] << 16
                                    | (unsigned long)s[7] << 24;
                    snprintf(out, n, "%s+0x%lx",
                             (strs && o < strsz) ? strs + o : "?", rva - at);
                }
            }
        }
        i += s[17];                     /* skip the aux records */
    }
done:
    free(sec);
    free(syms);
    free(strs);
    fclose(f);
}

static const char *crash_reason(unsigned long code)
{
    switch (code) {
    case EXCEPTION_ACCESS_VIOLATION:      return "memory access violation";
    case EXCEPTION_ARRAY_BOUNDS_EXCEEDED: return "array index out of bounds";
    case EXCEPTION_DATATYPE_MISALIGNMENT: return "misaligned access";
    case EXCEPTION_FLT_DIVIDE_BY_ZERO:    return "float division by zero";
    case EXCEPTION_INT_DIVIDE_BY_ZERO:    return "integer division by zero";
    case EXCEPTION_ILLEGAL_INSTRUCTION:   return "illegal instruction";
    case EXCEPTION_PRIV_INSTRUCTION:      return "privileged instruction";
    case EXCEPTION_STACK_OVERFLOW:        return "stack overflow";
    case EXCEPTION_IN_PAGE_ERROR:         return "page error (file read failed)";
    default:                              return "unknown exception";
    }
}

void plat_crash_restore(void);          /* win32_gl.c: desktop mode, no window */

/* A crash writes logs\crash-<date>-<time>.log beside the exe -- the reason,
 * the function, the call stack by name, what the game was doing -- copies it
 * to the session log, and shows the reason in a message box, so a player can
 * send the file and the next fix starts from a name instead of an address. */
static LONG WINAPI on_crash(EXCEPTION_POINTERS *ep)
{
    fflush(stdout);                     /* the session log's last lines */
    static char path[MAX_PATH + 64], msg[2048];
    HMODULE self = GetModuleHandleA(NULL);
    unsigned long code = (unsigned long)ep->ExceptionRecord->ExceptionCode;
    void *at = ep->ExceptionRecord->ExceptionAddress;
    char fn[160], detail[96] = "";
    FILE *f = NULL;
    SYSTEMTIME t;
    DWORD len;
    char *slash;
    int pos;

    crash_symbol(at, fn, sizeof fn);
    if (code == EXCEPTION_ACCESS_VIOLATION
        && ep->ExceptionRecord->NumberParameters >= 2)
        snprintf(detail, sizeof detail, " (%s address 0x%08lx)",
                 ep->ExceptionRecord->ExceptionInformation[0] == 1 ? "writing"
                 : ep->ExceptionRecord->ExceptionInformation[0] == 8 ? "running"
                 : "reading",
                 (unsigned long)ep->ExceptionRecord->ExceptionInformation[1]);

    pos = snprintf(msg, sizeof msg,
                   "Reason: %s%s\r\nException 0x%08lx in %s\r\n"
                   "Address %p (exe offset 0x%lx)\r\n"
                   "Tick %ld, task %d, screen %d, %s vs %s, stage %ld\r\n\r\n"
                   "Call stack:\r\n  %s\r\n",
                   crash_reason(code), detail, code, fn, at,
                   (unsigned long)((uintptr_t)at - (uintptr_t)self),
                   g_tick, CurrentTask, FE_CurrentTask,
                   char_name(PLAYER1MODEL),
                   char_name(PLAYER2MODEL),
                   LevelSelect, fn);
#if defined(_M_IX86) || defined(__i386__)
    if (code != EXCEPTION_STACK_OVERFLOW) {
        /* Walk the frame-pointer chain from the faulting context. */
        unsigned long *fp = (unsigned long *)ep->ContextRecord->Ebp;
        int i;
        for (i = 0; i < 24 && fp && !IsBadReadPtr(fp, 8)
                    && pos < (int)sizeof msg - 200; i++) {
            crash_symbol((void *)fp[1], fn, sizeof fn);
            pos += snprintf(msg + pos, sizeof msg - pos, "  %s\r\n", fn);
            fp = (unsigned long *)fp[0];
        }
    }
#elif defined(_M_X64) || defined(__x86_64__)
    if (code != EXCEPTION_STACK_OVERFLOW) {
        /* Unwind from the faulting context by the exe's .pdata; each frame
         * as an exe offset, for llvm-symbolizer against the .pdb. */
        CONTEXT c = *ep->ContextRecord;
        int i;
        for (i = 0; i < 24 && c.Rip && pos < (int)sizeof msg - 200; i++) {
            DWORD64 base = 0, frame = 0;
            void *handler = NULL;
            PRUNTIME_FUNCTION rf = RtlLookupFunctionEntry(c.Rip, &base, NULL);

            crash_symbol((void *)c.Rip, fn, sizeof fn);
            pos += snprintf(msg + pos, sizeof msg - pos, "  %s (exe offset 0x%lx)\r\n",
                            fn, (unsigned long)(c.Rip - (DWORD64)(uintptr_t)self));
            if (!rf) {                  /* a leaf: the return address on top */
                if (IsBadReadPtr((void *)(uintptr_t)c.Rsp, 8))
                    break;
                c.Rip = *(DWORD64 *)c.Rsp;
                c.Rsp += 8;
                continue;
            }
            RtlVirtualUnwind(0, base, c.Rip, rf, &c, &handler, &frame, NULL);
        }
    }
#endif

    {
        static char ctx[1024];
        port_report_context(ctx, sizeof ctx);
        fprintf(stderr, "\ncrash:\n%s%s", ctx, msg);
        fflush(stderr);
    }

    len = GetModuleFileNameA(NULL, path, MAX_PATH);
    slash = (len > 0 && len < MAX_PATH) ? strrchr(path, '\\') : NULL;
    if (slash) {
        strcpy(slash + 1, "logs");
        CreateDirectoryA(path, NULL);
        GetLocalTime(&t);
        sprintf(slash + 1, "logs\\crash-%04d%02d%02d-%02d%02d%02d.log",
                t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
        f = fopen(path, "wb");
        if (f) {
            static char ctx[1024];
            port_report_context(ctx, sizeof ctx);
            fputs("UMK3 crash report\r\n\r\n", f);
            fputs(ctx, f);
            fputs(msg, f);
            fclose(f);
        }
    }

    /* scripted runs (UMK3_SHOT) never wait on a dialog */
    if (!g_keys_off) {
        char box[2600];
        plat_crash_restore();
        snprintf(box, sizeof box,
                 "The game stopped because of an error.\r\n\r\n%s\r\n"
                 "Saved to:\r\n%s", msg, f ? path : "(could not write the file)");
        MessageBoxA(NULL, box, "UMK3 - crash",
                    MB_OK | MB_ICONERROR | MB_TOPMOST | MB_SETFOREGROUND);
    }
    return EXCEPTION_EXECUTE_HANDLER;
}

#ifdef UMK3_GODOT
/* The log emptied by a thread of its own, a few times a second: written in
 * the frame, each frame that printed waited for the disk (~4 ms), so a slow
 * frame, which prints that it was slow, made the next one slower. A crash
 * report empties it first, as ever. */
static HANDLE g_log_go;
static DWORD WINAPI log_thread(LPVOID p)
{
    (void)p;
    for (;;) {
        WaitForSingleObject(g_log_go, INFINITE);
        fflush(stdout);
        Sleep(250);
    }
    return 0;
}

static void log_flush(void)
{
    if (!g_log_go) {
        HANDLE h;
        g_log_go = CreateEventA(NULL, FALSE, FALSE, NULL);
        h = g_log_go ? CreateThread(NULL, 0, log_thread, NULL, 0, NULL) : NULL;
        if (h)
            CloseHandle(h);
    }
    if (g_log_go)
        SetEvent(g_log_go);
}
#else
static void log_flush(void) { fflush(stdout); }
#endif

/* stdout and stderr into logs/umk3-<date>-<time>.log beside the exe, unless
 * they already go to a file or pipe (a scripted run's `> x.log`). Returns
 * whether it did, so task changes are logged in every session. */
static int open_session_log(void)
{
    static char path[MAX_PATH + 64];
    DWORD type = GetFileType(GetStdHandle(STD_OUTPUT_HANDLE));
    DWORD len;
    char *slash;
    SYSTEMTIME t;

    if (type == FILE_TYPE_DISK || type == FILE_TYPE_PIPE)
        return 0;
    len = GetModuleFileNameA(NULL, path, MAX_PATH);
    slash = (len > 0 && len < MAX_PATH) ? strrchr(path, '\\') : NULL;
    if (!slash)
        return 0;
    strcpy(slash + 1, "logs");
    CreateDirectoryA(path, NULL);
    GetLocalTime(&t);
    sprintf(slash + 1, "logs\\umk3-%04d%02d%02d-%02d%02d%02d.log",
            t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    if (!freopen(path, "w", stdout))
        return 0;
    /* Buffered, emptied once a frame (the main loop) and before a crash
     * report: unbuffered, every line was a write to the disk, ~4 ms each,
     * and a hit prints several (its sounds and voices) -- the hits' frame
     * drops, measured 2026-11-05. */
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);
    if (_dup2(_fileno(stdout), _fileno(stderr)) == 0)
        setvbuf(stderr, NULL, _IONBF, 0);
    printf("session log %04d-%02d-%02d %02d:%02d:%02d\n",
           t.wYear, t.wMonth, t.wDay, t.wHour, t.wMinute, t.wSecond);
    return 1;
}
#else
static void log_flush(void) { fflush(stdout); }
#endif

/* UMK3_TAPS: "120:240,160;300:100,40" taps (240,160) at tick 120, and so on.
 * A fourth number holds the press that many ticks: "120:240,160,200". */
typedef struct { long tick; float x, y; long hold; } TAP;
static TAP  g_taps[64];
static int  g_ntaps;

static void parse_taps(const char *s)
{
    while (s && *s && g_ntaps < 64) {
        TAP t;
        t.hold = 3;
        if (sscanf(s, "%ld:%f,%f,%ld", &t.tick, &t.x, &t.y, &t.hold) < 3)
            break;
        g_taps[g_ntaps++] = t;
        s = strchr(s, ';');
        if (s)
            s++;
    }
}

void umk3_relocate_level_info(void);   /* build/level_info.c */
void umk3_logic_tables_fixup(void);    /* build/logic_tables.c */
void st_init(void);                    /* savestate.c */
void umk3_globals_fixup(void);         /* the 64-bit build's gamecode_globals.c */
void lime_low_init(void);              /* lime_platform.c */
extern int PortHideControls;           /* GameCode.c: hide_controls=1 */

/* umk3.ini beside the exe, written by the launcher (tools/launcher):
 *
 *     width=1440
 *     height=960
 *     fullscreen=0
 *     language=ES
 *     renderer=opengl    (vulkan, d3d12: render/rgl.h; from the next start)
 *     rt_shadows=0       (1: REAL-TIME SHADOWS, experimental, render/rgl.h)
 *     graphics_preset=original  (enhanced, custom: gfx_preset.c; bloom=, tonemap=,
 *                        contact_shadows= the switches it sets)
 *
 *     render_width=960
 *     render_height=640
 *     borderless=0
 *
 *     antialiasing=4
 *     aspect=3:2
 *
 * width/height are the window. render_width/render_height are the 3D
 * resolution: the game draws into a buffer that size and it is scaled to the
 * window (see render_init); missing or 0, the game's area on the window.
 * antialiasing= is the multisampling, 0 or 2..16. fullscreen=1 is exclusive
 * fullscreen at the window's size; borderless=1 covers the monitor without a
 * border at the desktop's mode. aspect= is 3:2 (the iPhone's), 4:3, 16:9
 * or 21:9: the surface's shape (see g_aspect), and fit_view's.
 * Missing file or keys keep the defaults. */
static int  g_cfg_w = VIRT_W * SCALE, g_cfg_h = VIRT_H * SCALE, g_cfg_full;
static int  g_cfg_rw, g_cfg_rh, g_cfg_borderless, g_cfg_aa;
static int  g_cfg_debug_keys;          /* debug_keys=1: F9..F12, see debug_keys() */
static int  g_cfg_skip_intro;          /* skip_intro=1: no publisher logos */
static char g_cfg_lang[8];
/* renderer= as asked (the ini, then the settings menu): taken at the next
 * start, since the window and everything on the GPU would have to be made
 * again; rgl_renderer is what draws, OpenGL when the one asked did not start */
static int g_cfg_renderer = -1;
static char g_cfg_frame[1024];        /* marco=: the picture behind the bars */
/* What the settings menu (settings_menu.c) writes back: umk3.ini's path,
 * aspect= as written, pad= and p2pad= (port). */
static char g_ini_path[1100];
static char g_cfg_aspect[8] = "3:2";
static char g_cfg_pad[2][32] = { "auto", "auto" };

/* Player two's lines, "p2" and then the name player one's would have:
 * p2pad=, p2pad_<action>=, p2pad5_<p|b|k|r>=,
 * p2key_<up..run|special|pause|moves|ok>=,
 * p2key5_<p|b|k|r>= (the launcher's controls for player two, port). */
static void read_config_p2(const char *n, const char *v)
{
    static const char *const names[] = {
        "up", "down", "left", "right", "hp", "lp", "block", "hk", "lk", "run"
    };
    static const char *const names5[] = { "p", "b", "k", "r" };
    static const int at5[] = { 0, 2, 3, 5 };
    int i;

    if (strcmp(n, "pad") == 0) {
        plat_pad2_select(v);
        snprintf(g_cfg_pad[1], sizeof g_cfg_pad[1], "%s", v);
    }
    else if (strncmp(n, "pad5_", 5) == 0) {
        for (i = 0; i < 4; i++)
            if (strcmp(n + 5, names5[i]) == 0)
                g_p2pad5[at5[i]] = pad_combo(v);
    } else if (strncmp(n, "pad_", 4) == 0) {
        for (i = 0; i < 6; i++)
            if (strcmp(n + 4, names[4 + i]) == 0)
                g_p2pad6[i] = pad_combo(v);
        if (strcmp(n + 4, "special") == 0)
            g_p2pad6[6] = g_p2pad5[6] = pad_combo(v);
        else if (strcmp(n + 4, "pause") == 0)
            g_p2pad_pause = pad_combo(v);
        else if (strcmp(n + 4, "moves") == 0)
            g_p2pad_moves = pad_combo(v);
        else if (strcmp(n + 4, "settings") == 0)
            g_p2pad_settings = pad_combo(v);
        else if (strcmp(n + 4, "rules") == 0)
            g_p2pad_rules = pad_combo(v);
        else if (strcmp(n + 4, "tag") == 0)
            g_p2pad_tag = pad_combo(v);
        else if (strcmp(n + 4, "assist") == 0)
            g_p2pad_assist = pad_combo(v);
    } else if (strcmp(n, "key_tag") == 0) {
        plat_bind_key(PK_P2_TAG, atoi(v));
    } else if (strcmp(n, "key_assist") == 0) {
        plat_bind_key(PK_P2_ASSIST, atoi(v));
    } else if (strncmp(n, "key5_", 5) == 0) {
        for (i = 0; i < 4; i++)
            if (strcmp(n + 5, names5[i]) == 0)
                plat_bind_key(PK_P2_5_P + i, atoi(v));
    } else if (strncmp(n, "key_", 4) == 0) {
        for (i = 0; i < 10; i++)
            if (strcmp(n + 4, names[i]) == 0)
                plat_bind_key(PK_P2_UP + i, atoi(v));
        if (strcmp(n + 4, "special") == 0)
            plat_bind_key(PK_P2_SPECIAL, atoi(v));
        else if (strcmp(n + 4, "pause") == 0)
            plat_bind_key(PK_P2_PAUSE, atoi(v));
        else if (strcmp(n + 4, "moves") == 0)
            plat_bind_key(PK_P2_MOVES, atoi(v));
        else if (strcmp(n + 4, "ok") == 0)
            plat_bind_key(PK_P2_OK, atoi(v));
    }
}

/* Port: DLSS 5's one-time preparation. Our AIO build waits 1.5 s for a
 * stable picture (tools/neural/patch_aio.py #6; the stock one 15 s), then
 * makes NVIDIA's neural model inside a Present: 4-6 s in which the screen
 * cannot change. It cannot be made shorter from here; it can be said, and
 * now it comes as the game starts rather than in the menus. From half a
 * second a line at the foot of the screen says it, so the frame the screen
 * holds carries it; it goes when a frame has taken over a second (the
 * preparation done), or after 30 s. 2D, so the neural pass never touches it. */
static void dlss5_notice(void)
{
    extern int limeScreenWidth, limeScreenHeight;
    void limeEnableAlphaBlending_Basic(void);
    void limeSet2DDrawing(void);
    void limeFillRect(float x, float y, float w, float h, float r, float g, float b, float a);
    void PortPhotoText(const char *s, float x, float y, int align, float scale, const float rgb[3]);
    static double first, last;
    static int done;
    static const float white[3] = { 0.93f, 0.90f, 0.85f };
    double now = plat_time(), t;
    float W = (float)limeScreenWidth, H = (float)limeScreenHeight;
    int es = Language[0] == 'E' && Language[1] == 'S';

    if (!neural_mod_loaded() || done)
        return;
    if (first == 0.0)
        first = now;
    t = now - first;
    if (last != 0.0 && now - last > 1.0 && t > 1.0) {
        done = 1;                       /* the long Present: the model is made */
        printf("dlss5: the neural model was prepared (%.1f s without a frame, %.0f s after start)\n",
               now - last, t);
        return;
    }
    last = now;
    if (t < 0.5 || t > 30.0) {
        if (t > 30.0)
            done = 1;
        return;
    }
    limeEnableAlphaBlending_Basic();
    limeSet2DDrawing();
    limeFillRect(0.0f, H - 22.0f, W, 22.0f, 0.0f, 0.0f, 0.0f, 0.65f);
    PortPhotoText(es ? "DLSS 5: PREPARANDO EL MODELO NEURONAL DE NVIDIA (UNOS SEGUNDOS)..."
                     : "DLSS 5: PREPARING NVIDIA'S NEURAL MODEL (A FEW SECONDS)...",
                  W * 0.5f, H - 17.0f, 1, 0.45f, white);
}

static void read_config(const char *dir)
{
    char path[1100], line[128];
    FILE *f;
    int preset = -1, own = 0;           /* GRAPHICS QUALITY (gfx_preset.c): the key, and
                                         * whether a switch it sets was given too */

    snprintf(path, sizeof path, "%s%s", dir, "umk3.ini");
    snprintf(g_ini_path, sizeof g_ini_path, "%s", path);
    snprintf(rgl_dir, sizeof rgl_dir, "%s", dir);  /* the pipeline caches beside it */
    f = fopen(path, "r");
    if (!f)
        return;
    while (fgets(line, sizeof line, f)) {
        char *v = strchr(line, '='), *e;
        if (!v)
            continue;
        *v++ = 0;
        for (e = v + strlen(v); e > v && (unsigned char)e[-1] <= 32; )
            *--e = 0;
        if (strcmp(line, "width") == 0 && atoi(v) >= VIRT_W)
            g_cfg_w = atoi(v);
        else if (strcmp(line, "height") == 0 && atoi(v) >= VIRT_H)
            g_cfg_h = atoi(v);
        else if (strcmp(line, "fullscreen") == 0)
            g_cfg_full = atoi(v) != 0;
        else if (strcmp(line, "borderless") == 0)
            g_cfg_borderless = atoi(v) != 0;
        else if (strcmp(line, "gpu") == 0)         /* port: auto or a card's name */
            snprintf(rgl_gpu, sizeof rgl_gpu, "%s", v);
        else if (strcmp(line, "audio_device") == 0)    /* port: auto or a name */
            plat_audio_device(v);
        else if (strcmp(line, "music_volume") == 0 || strcmp(line, "sfx_volume") == 0) {
            extern int port_music_pct, port_sfx_pct;   /* lime_menu.c, 0..100 */
            int pc = atoi(v) < 0 ? 0 : atoi(v) > 100 ? 100 : atoi(v);
            if (line[0] == 'm') port_music_pct = pc; else port_sfx_pct = pc;
        }
        else if (strcmp(line, "dynamic_music") == 0) {  /* port: adaptive_music.c */
            extern int port_dynamic_music;
            port_dynamic_music = atoi(v) != 0;
        }
        else if (strcmp(line, "monitor") == 0)     /* port: 0 auto, 1..n */
            plat_monitor_select(atoi(v));
        else if (strcmp(line, "antialiasing") == 0)
            g_cfg_aa = atoi(v) >= 2 ? (atoi(v) > 16 ? 16 : atoi(v)) : 0;
        else if (strcmp(line, "render_width") == 0)
            g_cfg_rw = atoi(v) >= VIRT_W ? atoi(v) : 0;
        else if (strcmp(line, "render_height") == 0)
            g_cfg_rh = atoi(v) >= VIRT_H ? atoi(v) : 0;
        else if (strcmp(line, "language") == 0)
            snprintf(g_cfg_lang, sizeof g_cfg_lang, "%s", v);
        else if (strcmp(line, "renderer") == 0)        /* render/rgl.h */
            rgl_renderer = g_cfg_renderer = rgl_parse(v);
        else if (strcmp(line, "vsync") == 0)            /* render/rgl.h */
            rgl_vsync = atoi(v) != 0;
        else if (strcmp(line, "low_latency") == 0)      /* render/rgl.h */
            rgl_low_latency = atoi(v) != 0;
        else if (strcmp(line, "smooth_anims") == 0) {  /* GameCode.c */
            extern int port_smooth_anims;
            port_smooth_anims = atoi(v) == 1;
        }
        else if (strcmp(line, "kombo_slide") == 0)     /* mkreact.c, offline only */
            port_kombo_slide = atoi(v) != 0;
        else if (strcmp(line, "menu_clicks") == 0) {       /* lime_menu.c limePlaySound */
            extern int port_menu_clicks;
            port_menu_clicks = atoi(v) != 0;
        }
        else if (strcmp(line, "corner_buttons") == 0) {    /* GameCode.c */
            extern int port_corner_buttons;
            port_corner_buttons = atoi(v) != 0;
        }
        else if (strcmp(line, "tag_regen") == 0) {     /* logic/port_tag.c */
            extern int PortTagRegen;
            PortTagRegen = atoi(v) != 0;
        }
        else if (strcmp(line, "tag_time_team") == 0) {
            extern int PortTagTimeTeam;
            PortTagTimeTeam = atoi(v) != 0;
        }
        else if (strcmp(line, "select_grid") == 0) {  /* FrontEnd.c: 1 MKX's rows, 0 the game's 7 x 4 */
            extern int port_select_mkx;
            port_select_mkx = atoi(v) != 0;
        }
        else if (strcmp(line, "xmas_hat") == 0) {      /* xmas_hat.c: 0 off, 1 on, 2 by the date */
            extern int port_xmas_hat;
            port_xmas_hat = atoi(v) >= 0 && atoi(v) <= 2 ? atoi(v) : 2;
        }
        else if (strcmp(line, "human_smoke_cell") == 0) {  /* FrontEnd.c */
            extern int port_human_smoke_cell;
#if defined(UMK3_GODOT) && !defined(UMK3_LEGACY)
            port_human_smoke_cell = 1;          /* the new version: no fighter can be taken out (Mary) */
#else
            port_human_smoke_cell = atoi(v) != 0;
#endif
        }
        else if (strcmp(line, "noob_saibot") == 0) {   /* FrontEnd.c */
            extern int port_noob_saibot;
            port_noob_saibot = atoi(v) == 1;
        }
        else if (strcmp(line, "dlss5_mod") == 0)       /* neural_mod.c */
            neural_mod_enabled = atoi(v) != 0;
        else if (strcmp(line, "dlss5") == 0)           /* neural_mod.c: GRAPHICS > DLSS 5 */
            neural_dlss5 = atoi(v) != 0;
        else if (strcmp(line, "dlss5_neural") == 0)    /* neural_mod.c: the neural rendering on/off */
            neural_nr = atoi(v) != 0;
        else if (strcmp(line, "dlss5_scale") == 0)     /* neural_mod.c: DLAA, quality, balanced, performance */
            neural_scale = atoi(v) < 0 ? 0 : atoi(v) > 3 ? 3 : atoi(v);
        /* neural_mod.c: the interface kept out, experimental and off. The old
         * key dlss5_layers= is no longer read: every umk3.ini had it at 1, and
         * with it on the neural rendering did not show (Mary, 2026-12-05) */
        else if (strcmp(line, "dlss5_hud_layer") == 0)
            neural_layers = atoi(v) != 0;
        else if (strcmp(line, "dlss5_preset") == 0)    /* neural_mod.c: GRAPHICS > DLSS 5 > PRESET */
            neural_preset_index = neural_preset_parse(v);
        else if (strcmp(line, "dlss5_stage") == 0 || strcmp(line, "dlss5_fighters") == 0) {
            float f = (float)atof(v);                   /* neural_mod.c: the layers */
            f = f < 0.0f ? 0.0f : f > 1.0f ? 1.0f : f;
            if (line[6] == 's') neural_stage = f; else neural_fighters = f;
        }
        else if (strcmp(line, "rt_shadows") == 0)      /* render/rgl.h */
            rgl_shadows = atoi(v) == 1, own = 1;
        /* GRAPHICS QUALITY (gfx_preset.c): the preset, and the switches of
         * its own (the rest, rt_shadows and ao, are above and below) */
        else if (strcmp(line, "graphics_preset") == 0)
            preset = gfx_preset_parse(v);
        else if (strcmp(line, "bloom") == 0)            /* percent */
            gfx_bloom = atoi(v) < 0 ? 0 : atoi(v) > 100 ? 100 : atoi(v), own = 1;
        else if (strcmp(line, "tonemap") == 0)
            gfx_tonemap = atoi(v) != 0, own = 1;
        else if (strcmp(line, "contact_shadows") == 0)  /* render/rgl.h */
            rgl_contact_shadows = atoi(v) != 0, own = 1;
        else if (strcmp(line, "rt") == 0)               /* render/rgl.h: RTX shadows, next start */
            rgl_rt = atoi(v) != 0;
        else if (strcmp(line, "tess") == 0)             /* render/rgl.h: RTX DISPLACEMENT (in progress) */
            rgl_tess = atoi(v) != 0;
        /* AMBIENT OCCLUSION (render/rgl.h, research/AMBIENT-OCCLUSION.md) */
        else if (strcmp(line, "ao") == 0)              /* 0 off, 1 Crytek, 2 HBAO, 3 Alchemy */
            rgl_ao = atoi(v) < 0 ? 0 : atoi(v) > 3 ? 3 : atoi(v);
        else if (strcmp(line, "ao_radius") == 0)       /* world units */
            rgl_ao_radius = (float)atof(v) < 0.05f ? 0.05f : (float)atof(v) > 5.0f ? 5.0f : (float)atof(v);
        else if (strcmp(line, "ao_intensity") == 0)
            rgl_ao_intensity = (float)atof(v) < 0.0f ? 0.0f : (float)atof(v) > 3.0f ? 3.0f : (float)atof(v);
        else if (strcmp(line, "ao_bias") == 0)
            rgl_ao_bias = (float)atof(v) < 0.0f ? 0.0f : (float)atof(v) > 0.5f ? 0.5f : (float)atof(v);
        else if (strcmp(line, "ao_samples") == 0)      /* 4..32 */
            rgl_ao_samples = atoi(v) < 4 ? 4 : atoi(v) > 32 ? 32 : atoi(v);
        else if (strcmp(line, "ao_blur") == 0)         /* 0 off, 1 on */
            rgl_ao_blur = atoi(v) != 0;
        else if (strcmp(line, "ao_scale") == 0)        /* of the 3D resolution */
            rgl_ao_scale = (float)atof(v) < 0.25f ? 0.25f : (float)atof(v) > 1.0f ? 1.0f : (float)atof(v);
        else if (strcmp(line, "ao_debug") == 0)        /* 0-5, render/rgl.h */
            rgl_ao_debug = atoi(v) < 0 ? 0 : atoi(v) > 5 ? 5 : atoi(v);
        else if (strcmp(line, "ao_floor") == 0)        /* the darkest it makes anything */
            rgl_ao_floor = (float)atof(v) < 0.0f ? 0.0f : (float)atof(v) > 1.0f ? 1.0f : (float)atof(v);
        else if (strcmp(line, "hd_models") == 0) {      /* mods.c mods_skin_hd */
            extern int port_hd_models;
            port_hd_models = atoi(v) == 1;
        }
        else if (strcmp(line, "mkx_light") == 0) {      /* mkx_light.c */
            extern int port_mkx_light;
            port_mkx_light = atoi(v) == 1;
        }
        else if (strcmp(line, "smooth_models") == 0) { /* smooth_models.c */
            extern int port_smooth_models;
            port_smooth_models = atoi(v) < 0 ? 0 : atoi(v) > 2 ? 2 : atoi(v);
        }
        else if (strcmp(line, "sharp_edge_angle") == 0) {      /* degrees */
            extern float port_sharp_angle;
            port_sharp_angle = (float)(atoi(v) < 0 ? 0 : atoi(v) > 180 ? 180 : atoi(v));
        }
        else if (strcmp(line, "sharp_edge_strength") == 0) {   /* percent */
            extern float port_sharp_strength;
            port_sharp_strength = (float)(atoi(v) < 0 ? 0 : atoi(v) > 100 ? 100 : atoi(v)) / 100.0f;
        }
        else if (strcmp(line, "buttons") == 0)
            g_cfg_buttons = atoi(v);
        else if (strncmp(line, "key5_", 5) == 0) {
            static const char *const names5[] = { "p", "b", "k", "r" };
            int i;

            for (i = 0; i < 4; i++)
                if (strcmp(line + 5, names5[i]) == 0)
                    plat_bind_key(PK_5_P + i, atoi(v));
        }
        else if (strcmp(line, "marco") == 0)
            snprintf(g_cfg_frame, sizeof g_cfg_frame, "%s", v);
        else if (strcmp(line, "debug_keys") == 0)
            g_cfg_debug_keys = atoi(v) != 0;
        else if (strcmp(line, "replays") == 0)     /* REPLAYS: keep the last fights */
            rb_replay_auto(atoi(v) != 0);
        else if (strcmp(line, "replay_scale") == 0)  /* the player's SIZE, % */
            dbg_replay_pct = atoi(v) < 50 ? 50 : atoi(v) > 200 ? 200 : atoi(v);
        else if (strcmp(line, "skip_intro") == 0)
            g_cfg_skip_intro = atoi(v) != 0;
        else if (strcmp(line, "discord") == 0) {   /* Discord Rich Presence (discord_presence.h) */
            void discord_presence_enable(int on);
            discord_presence_enable(atoi(v) != 0);
        }
        else if (strcmp(line, "aspect") == 0) {
            g_aspect = parse_aspect(v);
            snprintf(g_cfg_aspect, sizeof g_cfg_aspect, "%s",
                     g_aspect == 1.5f ? "3:2" : v);
        }
        else if (strcmp(line, "ui_size") == 0)        /* iphone or ipad */
            g_ui_k = _stricmp(v, "ipad") == 0 ? 2.0f : 1.0f;
        else if (strcmp(line, "texture_quality") == 0) {
            /* iphone, ipad or max: see draw_gl.c */
            extern int PortTextureQuality;
            PortTextureQuality = _stricmp(v, "max") == 0 ? 2
                               : _stricmp(v, "ipad") == 0 ? 1 : 0;
        }
        else if (strcmp(line, "pad_icons") == 0 || strcmp(line, "p2pad_icons") == 0)
            /* port: the pictures of each player's pad */
            plat_pad_glyph_style(line[1] == '2', strcmp(v, "xbox") == 0 ? 1
                                 : strcmp(v, "ps5") == 0 ? 2
                                 : strcmp(v, "nintendo") == 0 ? 3
                                 : strcmp(v, "ps4") == 0 ? 4
                                 : strcmp(v, "dreamcast") == 0 ? 5 : 0);
        else if (strncmp(line, "p2", 2) == 0)
            read_config_p2(line + 2, v);
        else if (strcmp(line, "pad_dbg_menu") == 0)
            g_pad_dbg_mask = pad_combo(v);
        else if (strncmp(line, "pad5_", 5) == 0) {
            static const char *const names5[] = { "p", "b", "k", "r" };
            static const int at5[] = { 0, 2, 3, 5 };
            int i;

            for (i = 0; i < 4; i++)
                if (strcmp(line + 5, names5[i]) == 0)
                    g_pad5[at5[i]] = pad_combo(v);
        }
        else if (strncmp(line, "pad_", 4) == 0 && strcmp(line, "pad_name") != 0) {
            static const char *const names[] = {
                "hp", "lp", "block", "hk", "lk", "run", "special"
            };
            int i;

            for (i = 0; i < 7; i++)
                if (strcmp(line + 4, names[i]) == 0) {
                    g_pad6[i] = pad_combo(v);
                    if (i == 6)
                        g_pad5[6] = g_pad6[6];  /* one special button for both */
                }
            if (strcmp(line + 4, "pause") == 0)
                g_pad_pause = pad_combo(v);
            else if (strcmp(line + 4, "moves") == 0)
                g_pad_moves = pad_combo(v);
            else if (strcmp(line + 4, "settings") == 0)
                g_pad_settings = pad_combo(v);
            else if (strcmp(line + 4, "rules") == 0)
                g_pad_rules = pad_combo(v);
            else if (strcmp(line + 4, "photo") == 0)
                g_pad_photo = pad_combo(v);
            else if (strcmp(line + 4, "tag") == 0)
                g_pad_tag = pad_combo(v);
            else if (strcmp(line + 4, "assist") == 0)
                g_pad_assist = pad_combo(v);
        }
        else if (strcmp(line, "pad") == 0) {  /* auto, off, xinput, vvvv:pppp */
            plat_pad_select(v);
            snprintf(g_cfg_pad[0], sizeof g_cfg_pad[0], "%s", v);
        }
        else if (strcmp(line, "hide_controls") == 0)
            PortHideControls = atoi(v) != 0;
        else if (strcmp(line, "train_moves") == 0) {   /* training's window */
            extern int PortTrainMoves;
            int n = atoi(v);
            PortTrainMoves = n >= 0 && n <= 3 ? n : 1;
        }
        else if (strcmp(line, "train_inputs") == 0) {
            extern int PortTrainInputs;
            PortTrainInputs = atoi(v) != 0;
        }
        else if (strcmp(line, "vs_p2") == 0) {     /* DUELO: a person or the CPU */
            extern int PortVsCpu;
            PortVsCpu = strcmp(v, "cpu") == 0;
        }
        else if (strcmp(line, "vs_cpu_level") == 0) {
            extern int PortVsCpuLevel;
            int n = atoi(v);
            PortVsCpuLevel = n >= 1 && n <= 10 ? n : 5;
        }
        else if (strcmp(line, "vs_rules") == 0) {  /* the local versus's rules */
            online_rules r;
            if (v[0] && rules_decode(v, &r))
                rules_set_local(&r);
        }
        else if (strncmp(line, "key_", 4) == 0) {
            /* key_<name>=<virtual-key code>, from the launcher's key setup */
            static const char *const names[] = {
                "up", "down", "left", "right",
                "hp", "lp", "block", "hk", "lk", "run"
            };
            int i;

            for (i = 0; i < 10; i++)
                if (strcmp(line + 4, names[i]) == 0)
                    plat_bind_key(PK_UP + i, atoi(v));
            if (strcmp(line + 4, "pause") == 0)
                plat_bind_key(PK_PAUSE, atoi(v));
            else if (strcmp(line + 4, "moves") == 0)
                plat_bind_key(PK_MOVES, atoi(v));
            else if (strcmp(line + 4, "rules") == 0)
                plat_bind_key(PK_RULES, atoi(v));
            else if (strcmp(line + 4, "outfit") == 0)
                plat_bind_key(PK_OUTFIT, atoi(v));
            else if (strcmp(line + 4, "color") == 0)
                plat_bind_key(PK_COLOR, atoi(v));
            else if (strcmp(line + 4, "special") == 0)
                plat_bind_key(PK_SPECIAL, atoi(v));
            else if (strcmp(line + 4, "photo") == 0)
                plat_bind_key(PK_PHOTO, atoi(v));
            else if (strcmp(line + 4, "hdview") == 0)
                plat_bind_key(PK_HDVIEW, atoi(v));
            else if (strcmp(line + 4, "tag") == 0)
                plat_bind_key(PK_TAG, atoi(v));
            else if (strcmp(line + 4, "assist") == 0)
                plat_bind_key(PK_ASSIST, atoi(v));
            else {
                /* debug mode's keys, from the launcher's CONTROLS section */
                static const struct { const char *n; int code; } dbg[] = {
                    { "dbg_menu", PK_TEST }, { "dbg_info", PK_BACK },
                    { "dbg_page_prev", PK_DBG_PAGE_PREV },
                    { "dbg_page_next", PK_DBG_PAGE_NEXT },
                    { "dbg_ko_p2", PK_DBG_KO_P2 }, { "dbg_ko_p1", PK_DBG_KO_P1 },
                    { "dbg_win", PK_DBG_WIN }, { "dbg_lose", PK_DBG_LOSE },
                    { "dbg_scr_prev", PK_DBG_SCR_PREV },
                    { "dbg_scr_next", PK_DBG_SCR_NEXT },
                    { "dbg_scr_menu", PK_DBG_SCR_MENU },
                    { "settings", PK_SETTINGS },
                };
                for (i = 0; i < (int)(sizeof dbg / sizeof dbg[0]); i++)
                    if (strcmp(line + 4, dbg[i].n) == 0)
                        plat_bind_key(dbg[i].code, atoi(v));
            }
        }
    }
    fclose(f);
    /* GRAPHICS QUALITY: the switches are what is drawn; a preset given with
     * none of them (a hand-written umk3.ini) sets them */
    if (!own && gfx_preset_selectable(preset))
        gfx_preset_set(preset);
}

/* Fight debug keys, a test aid and not part of the game -- off unless
 * umk3.ini says debug_keys=1 (or UMK3_DEBUG_KEYS is set).
 *
 *     F9   player 2's health to 0: you win the round
 *     F10  player 1's health to 0: you lose the round
 *     F11  you win the match  (rounds to one short, then F9)
 *     F12  you lose the match (rounds to one short, then F10) -> Continue
 *
 * The health written is the ENGINE's (G + 0x368 / 0x36c, 166 = full) --
 * t_clock4 polls both for <= 0 every tick and goes to t_round_is_over, so the
 * round ends through the game's own path -- plus the HUD's Health[], which
 * DrawHUD's round-end test reads. */
extern umk3_long RoundWins[2], WinsNeeded;
extern char *H;                         /* the fight engine's state, 0x0038c674 */
extern int  Health[2];

/* P and M (umk3.ini can rebind them): the HUD's corner buttons, pressed the
 * way a finger presses them -- a three-tick tap on the spot TogglePauseMenu,
 * UpdateInGamePauseMenu and the moves list test, in 480x320 units.
 *
 *      P   not paused: top right (pause)   menu open: RESUME   list: CANCEL
 *      M   not paused: top left (list)     list open: CANCEL
 */
extern umk3_long GamePaused;

extern int limeScreenWidth;
float FE_X(float v);
#define R_EDGE 1.0e6f                   /* "the right edge", resolved below */

static float g_ktap_x, g_ktap_y;
static int   g_ktap_left;              /* ticks the synthetic finger stays down */
static int   g_ktap_nav;                /* it is the pad's: down while held */
extern float limeLastTouchScreenX[10], limeLastTouchScreenY[10];

/* Port, not in the binary: who opened the pause menu or the moves list --
 * 1 player one (P / M or the first pad), 2 player two (the second pad), 0 a
 * click or a tap. The moves list shows that player's controls (below). */
static int   g_moves_who;

/* Port, not in the binary (FrontEnd.c): which player's pad or keys made
 * the tap in flight (0 a finger or the mouse), and the right stick's
 * palette turns, one per side. */
extern int PortNavPick, PortNavHover;
float PortMouseX = -1.0f, PortMouseY = -1.0f;   /* the ONLINE screen's hover (port) */
extern int PortPadPalette[2];
void PortNavDraw(const char *ok, const char *back, int left);
void PortNavDrawLine(const char *s, int right);    /* FrontEnd.c */
void PortPagesLine(char *line, int n, int sel);

/* The right stick, left or right, turns the palette on the select screen:
 * player one's side with the first pad, player two's with the second in
 * VS, player one's with either elsewhere. */
static void nav_stick(void)
{
    static int was[2];
    int i;

    for (i = 0; i < 2; i++) {
        const PLAT_PAD *p = i ? &g_pad2 : &g_pad;
        int now = p->connected ? p->rx : 0;

        if (now && now != was[i] && CurrentTask == 3)
            PortPadPalette[i && GameMode == 6 ? 1 : 0] = 1;
        was[i] = now;
    }
}

/* The select screen's OUTFIT and COLOR lists (FrontEnd.c drop_one, port):
 * each side's presses this frame -- its button to open a list (the pad's
 * north and west, the keys T and C), up and down, ACCEPT, BACK -- and the
 * buttons' pictures. Player one's side takes the first pad and the keyboard
 * (both pads, off VS); player two's the second pad and player two's keys.
 * While a side's list is open, and until its ACCEPT or BACK is let go after,
 * drop_hold says so and that side's pad and keys do not move the highlight
 * nor pick a fighter. */
extern int  PortDropIn[2], PortDropOpen[2];
extern char PortDropGlyph[2][2][160];
static int  g_drop_hold[2];

static int drop_screen(void)
{
    return CurrentTask == 3 && (FE_CurrentTask == 0x1b || FE_CurrentTask == 0x2a);
}

static void drop_glyph(char *out, const char *tok)
{
    const char *a = strchr(tok, 1), *z = a ? strchr(a + 1, 1) : NULL;

    if (z)
        snprintf(out, 160, "glyphs/%.*s.png", (int)(z - a - 1), a + 1);
    else
        out[0] = 0;
}

static void drop_input(void)
{
    static unsigned was[2];
    int side, dual = GameMode == 6;

    if (!drop_screen()) {
        was[0] = was[1] = 0;
        g_drop_hold[0] = g_drop_hold[1] = 0;
        PortDropIn[0] = PortDropIn[1] = 0;
        return;
    }
    for (side = 0; side < 2; side++) {
        const PLAT_PAD *pa = side == 0 ? &g_pad : (dual ? &g_pad2 : NULL);
        const PLAT_PAD *pb = side == 0 && !dual ? &g_pad2 : NULL;
        unsigned now = 0, hit;
        int keys = side == 0, keys2 = side == 1 || !dual;
        char tok[128];
        int i;

        for (i = 0; i < 2; i++) {
            const PLAT_PAD *p = i ? pb : pa;

            if (!p || !p->connected)
                continue;
            if (p->buttons & (1u << PB_NORTH)) now |= 1;
            if (p->buttons & (1u << PB_WEST))  now |= 2;
            if (p->up)                         now |= 4;
            if (p->down)                       now |= 8;
            if (p->buttons & (1u << PB_SOUTH)) now |= 16;
            if (p->buttons & (1u << PB_EAST))  now |= 32;
        }
        if (keys) {
            if (plat_key(PK_OUTFIT)) now |= 1;
            if (plat_key(PK_COLOR))  now |= 2;
            if (plat_key(PK_UP))     now |= 4;
            if (plat_key(PK_DOWN))   now |= 8;
            if (plat_key(PK_OK))     now |= 16;
            if (plat_key_backspace()) now |= 32;
        }
        if (keys2) {                    /* player two's keys: the arrows */
            if (plat_key(PK_P2_UP))   now |= 4;
            if (plat_key(PK_P2_DOWN)) now |= 8;
            if (plat_key(PK_P2_OK) || plat_key(PK_P2_HP) || plat_key(PK_P2_LP))
                now |= 16;
            if (plat_key(PK_P2_BL))   now |= 32;
        }
        hit = now & ~was[side];
        was[side] = now;
        PortDropIn[side] |= (int)hit;   /* FrontEnd.c's DI_* bits, the same */
        /* held for the list: open, or its ACCEPT / BACK not let go yet */
        if (PortDropOpen[side])
            g_drop_hold[side] = 1;
        else if (!(now & (16 | 32 | 4 | 8)))
            g_drop_hold[side] = 0;
        if (PortDropIn[side] & (1 | 2))
            g_drop_hold[side] = 1;      /* the press that opens it */

        /* the pictures: that side's pad's, else the keys' */
        if (pa && pa->connected && (side == 1 || pad_nav_device() == 1 || !keys)) {
            int kind = plat_pad_glyph_kind(side, pa->kind);

            plat_pad_glyph(kind, PB_NORTH, tok, sizeof tok);
            drop_glyph(PortDropGlyph[side][0], tok);
            plat_pad_glyph(kind, PB_WEST, tok, sizeof tok);
            drop_glyph(PortDropGlyph[side][1], tok);
        } else if (keys) {
            plat_key_glyph(PK_OUTFIT, tok, sizeof tok);
            drop_glyph(PortDropGlyph[side][0], tok);
            plat_key_glyph(PK_COLOR, tok, sizeof tok);
            drop_glyph(PortDropGlyph[side][1], tok);
        } else {
            /* player two with no pad of his own yet (Mary: his buttons
             * showed no picture): the pad's buttons all the same, in the
             * first pad's style, Xbox's with none */
            int kind = plat_pad_glyph_kind(side, g_pad.connected ? g_pad.kind : 0);

            plat_pad_glyph(kind, PB_NORTH, tok, sizeof tok);
            drop_glyph(PortDropGlyph[side][0], tok);
            plat_pad_glyph(kind, PB_WEST, tok, sizeof tok);
            drop_glyph(PortDropGlyph[side][1], tok);
        }
    }
}

/* With the on-screen controls off: the pictures of ACCEPT and BACK in the
 * corner, and of BACK beside the screen's BACK -- the pad's buttons or
 * Enter and Backspace, whichever was used last. */
static void nav_hints(void)
{
    char ok[160], back[160], tok[128], *a, *z;
    int i;

    /* the moves list has no buttons left for the pad, but its hints */
#if defined(UMK3_GODOT) && !defined(UMK3_LEGACY)
    if (godot_pause_over() || godot_over_over())    /* its screen has its own */
        return;
#endif
    if (!PortHideControls
        || (!pad_nav_on() && !(CurrentTask == 6 && GamePaused == 2)))
        return;
    if (pad_nav_device() == 1 && (g_pad.connected || g_pad2.connected)) {
        const PLAT_PAD *p = g_pad.connected ? &g_pad : &g_pad2;

        for (i = 0; i < 2; i++) {
            plat_pad_glyph(plat_pad_glyph_kind(p == &g_pad2, p->kind),
                           i ? PB_EAST : PB_SOUTH, tok, sizeof tok);
            a = strchr(tok, 1);
            z = a ? strchr(a + 1, 1) : NULL;
            if (!z)
                return;
            *z = 0;
            snprintf(i ? back : ok, 160, "glyphs/%s.png", a + 1);
        }
    } else {
        snprintf(ok, sizeof ok, "glyphs/kb/T_Enter_Key_Vintage.png");
        snprintf(back, sizeof back, "glyphs/kb/T_BackSpace_Key_Vintage.png");
    }
    /* the moves list: its pages (L1 R1, Q E) and the way out (select or
     * circle, M or Backspace) in place of ACCEPT and BACK */
    if (CurrentTask == 6 && GamePaused == 2) {
        char line[600];

        PortPagesLine(line, sizeof line, 1);
        PortNavDrawLine(line, 0);
        return;
    }
    /* the Karnage and Survival summaries draw their own BACK */
    if (CurrentTask == 3 && (FE_CurrentTask == 38 || FE_CurrentTask == 39))
        return;
    /* the lost treasure won in Arcade has no way back: ACCEPT alone */
    PortNavDraw(ok, CurrentTask == 3 && FE_CurrentTask == 36 ? "" : back,
                CurrentTask == 6);
}

/* Port, not in the binary: the hints of a screen of pages with the
 * on-screen controls off -- the moves list, the bios, the endings: its
 * pages (L1 R1, Q E), with the pad's pictures or the keys'. The way out
 * (select or circle, M or Backspace) is no longer named: the window's X and
 * every screen's BACK say it (Mary, 0.5.6). `with_sel` is kept for the
 * callers. */
void PortPagesLine(char *line, int n, int with_sel)
{
    char l1[128], r1[128];

    (void)with_sel;
    if (pad_nav_device() == 1 && (g_pad.connected || g_pad2.connected)) {
        const PLAT_PAD *p = g_pad.connected ? &g_pad : &g_pad2;
        int kind = plat_pad_glyph_kind(p == &g_pad2, p->kind);

        plat_pad_glyph(kind, PB_L1, l1, sizeof l1);
        plat_pad_glyph(kind, PB_R1, r1, sizeof r1);
    } else {
        plat_key_glyph(PK_DBG_PAGE_PREV, l1, sizeof l1);
        plat_key_glyph(PK_DBG_PAGE_NEXT, r1, sizeof r1);
    }
    snprintf(line, n, "%s%s %s", l1, r1,
             Language[0] == 'E' && Language[1] == 'S' ? "P\xc1GINA" : "PAGE");
}

/* Port, not in the binary: the way out alone -- circle or Backspace and
 * BACK -- for the Karnage and Survival summaries with the on-screen
 * controls off. */
void PortBackLine(char *line, int n)
{
    char east[128];

    if (pad_nav_device() == 1 && (g_pad.connected || g_pad2.connected)) {
        const PLAT_PAD *p = g_pad.connected ? &g_pad : &g_pad2;

        plat_pad_glyph(plat_pad_glyph_kind(p == &g_pad2, p->kind), PB_EAST,
                       east, sizeof east);
    } else {
        snprintf(east, sizeof east, "\001kb/T_BackSpace_Key_Vintage\001");
    }
    snprintf(line, n, "%s %s", east,
             Language[0] == 'E' && Language[1] == 'S' ? "ATR\xc1S" : "BACK");
}

/* corner_buttons= and the pad's taps (GameCode.c TogglePauseMenu); here,
 * outside the save states, so a rollback never turns the setting back */
int port_corner_buttons = 1;
int port_menu_clicks = 1;           /* AUDIO: the menus' click, on (umk3.ini menu_clicks=) */
int PortKeyTap;

/* Port (Mary: "the pause button sometimes does not work"): a press is kept
 * up to a second while the game cannot take it -- the round's fade
 * (TogglePauseMenu and the options refuse one then), another touch in the
 * first slot (they read that one only) or a tap in flight -- and tapped as
 * soon as it can. Over once the screen it was for has changed. */
#define KTAP_KEEP 60
void PortFERightEdgeSet(int on);        /* FrontEnd.c */
int rb_active(void);
extern umk3_long DoIntro, PauseMenuAreYouSure;
extern float FE_FadeAdd;

static void hud_keys(void)
{
    static int was[2], keep[2];
    static umk3_long keep_paused, keep_sure;
    int k;

    if (g_ktap_left > 0 && --g_ktap_left == 0)
        lime_touch_ended(g_ktap_x, g_ktap_y, g_ktap_x, g_ktap_y);
    if (PortKeyTap > 0)
        PortKeyTap--;
    if (CurrentTask != 6 || GamePaused != keep_paused
        || PauseMenuAreYouSure != keep_sure)
        keep[0] = keep[1] = 0;

    for (k = 0; k < 2; k++) {
        /* the pad: start is P, select (Back / Share / Create) is M */
        /* port: SELECT is the FATALITY TRAINER's ONE BUTTON when on */
        unsigned moves1 = PortFT && PortFTOneButton && CurrentTask == 6 ? 0u : g_pad_moves;
        int down = plat_key(PK_PAUSE + k) || plat_key(PK_P2_PAUSE + k)
                   || (g_pad.buttons & (k ? moves1 : g_pad_pause))
                   || (g_pad2.buttons & (k ? g_p2pad_moves : g_p2pad_pause))
                   /* the moves list without NEXT (on-screen controls off):
                    * circle or Backspace close it, as select does */
                   || (k && PortHideControls && GamePaused == 2
                       && ((g_pad.connected && (g_pad.buttons & (1u << PB_EAST)))
                           || (g_pad2.connected && (g_pad2.buttons & (1u << PB_EAST)))
                           || plat_key_backspace()));
        int hit = down && !was[k];
        /* that circle or Backspace is the way back in Godot's screen, which reads it */
        int east = !plat_key(PK_PAUSE + k) && !plat_key(PK_P2_PAUSE + k)
                   && !(g_pad.buttons & (k ? moves1 : g_pad_pause))
                   && !(g_pad2.buttons & (k ? g_p2pad_moves : g_p2pad_pause));
        float x = -1.0f, y = 10.0f;

        was[k] = down;
        if (CurrentTask != 6)
            continue;
        if (hit) {
            keep[k] = KTAP_KEEP;
            keep[!k] = 0;               /* the last one pressed */
            keep_paused = GamePaused;
            keep_sure = PauseMenuAreYouSure;
        } else if (keep[k] > 0)
            keep[k]--;
        if (keep[k] == 0 || g_ktap_left > 0)
            continue;
        /* the intro takes a tap as its skip, and an online fight has no
         * pause: one tap, not kept */
        if (DoIntro || rb_active())
            keep[k] = 0;
        else if (FE_FadeAdd != 0.0f || limeTouchScreenX[0] != -1.0f
                 || limeLastTouchScreenX[0] != -1.0f)
            continue;
        if (hit)
            g_moves_who = ((g_pad2.buttons & (k ? g_p2pad_moves : g_p2pad_pause))
                       || plat_key(PK_P2_PAUSE + k))
                      && !plat_key(PK_PAUSE + k)
                      && !(g_pad.buttons & (k ? g_pad_moves : g_pad_pause)) ? 2 : 1;
        /* the right corner is the screen's own edge: on 16:9 and 21:9 the
         * surface is wider than 480 and TogglePauseMenu tests
         * x > limeScreenWidth - 80, so a tap at 470 missed it */
        if (k == 0) {
            if (GamePaused == 0 || GamePaused == 2) x = R_EDGE;
            else if (GamePaused == 1) {
                x = 384.0f;
                y = PauseMenuAreYouSure ? 244.0f : 18.0f;  /* its NO, or RESUME */
            }
        } else {
            if (GamePaused == 0) x = 10.0f;
            else if (GamePaused == 2) x = R_EDGE;
        }
#if defined(UMK3_GODOT) && !defined(UMK3_LEGACY)
        if (godot_pause_over()) {       /* Godot's own screen: said, not touched */
            if (hit && !set_menu_is_open() && !godot_pause_busy() && (k == 0 || !east))
                godot_pause_set(65, k && GamePaused == 1 ? 3 : 1);
            keep[k] = 0;
            continue;
        }
#endif
        if (x < 0.0f)
            continue;
        if (x == R_EDGE)
            g_ktap_x = (float)limeScreenWidth - 10.0f * g_ui_k;
        else if (x == 384.0f) {
            /* the pause panel's RESUME, drawn against the right edge
             * (UpdateInGamePauseMenu): without it the tap fell 44 units
             * short on 16:9, beside a short word */
            PortFERightEdgeSet(1);
            g_ktap_x = FE_X(384.0f);
            PortFERightEdgeSet(0);
        } else
            g_ktap_x = x * g_ui_k;
        g_ktap_y = y * g_ui_k;
        g_ktap_left = 3;
        PortKeyTap = 8;                 /* GameCode.c: not a finger's */
        lime_touch_began(g_ktap_x, g_ktap_y);
    }
}

/* Port, not in the binary: any pad button skips what a tap skips before a
 * fight -- the fight's intro (DoIntro, GameCode.c) and Arcade's tower
 * (FE_Task_Tower, 28) -- with the same three-tick tap, high in the middle
 * of the screen, where nothing else is touched. */
extern umk3_long DoIntro;

static void pad_skip(void)
{
    static unsigned was;
    unsigned now = (g_pad.connected ? g_pad.buttons : 0)
                 | (g_pad2.connected ? g_pad2.buttons : 0);
    unsigned hit = now & ~was;

    was = now;
    if (!hit || g_ktap_left > 0)
        return;
    if (!((CurrentTask == 6 && DoIntro) || (CurrentTask == 3 && FE_CurrentTask == 28)))
        return;
    /* the tower: while it offers its choices the highlight has them (cross
     * picks, circle goes back); only its climb is skipped, and only with
     * cross */
    if (CurrentTask == 3 && (pad_nav_on() || !(hit & (1u << PB_SOUTH))))
        return;
    g_ktap_x = (float)limeScreenWidth * 0.5f;
    g_ktap_y = 100.0f * g_ui_k;
    lime_touch_began(g_ktap_x, g_ktap_y);
    g_ktap_left = 3;
}

/* Port, not in the binary: the moves list (DrawMoveListEntry, GameCode.c)
 * with the on-screen controls hidden draws the player's own controls
 * instead of the P K B R S letters: the pad's pictures when that player has
 * a pad, else the keyboard's. In DUELO it shows the player who paused, both
 * when it was opened with a click or a tap; elsewhere player one. With the
 * on-screen controls showing it keeps the letters. */
extern umk3_long Player1NumButtons, Player2NumButtons;

/* Who opened the moves list, for its fighter (GameCode.c MovesList): 2
 * player two, in VS. Port only. */
int PortMovesWho(void)
{
    return GameMode == 6 ? g_moves_who : 0;
}

int PortMovePlayers(void)
{
    if (!PortHideControls)
        return 0;
    if (GameMode != 6 || PortPractice)
        return 1;                       /* training: player one's alone */
    return g_moves_who == 1 ? 1 : g_moves_who == 2 ? 2 : 3;
}

/* Port, not in the binary: the moves list's pages with the pad or the keys
 * -- L1 / R1, left / right on the d-pad or either stick of either pad, the
 * settings menu's page keys (Q / E) or the movement keys (A / D): -1 a
 * page back, 1 forward. */
int PortMovesTurn(void)
{
    static int was;
    int l = (g_pad.connected && (g_pad.buttons & (1u << PB_L1)))
            || (g_pad2.connected && (g_pad2.buttons & (1u << PB_L1)))
            || plat_key(PK_DBG_PAGE_PREV)
            || (g_pad.connected && (g_pad.left || g_pad.rx < 0))
            || (g_pad2.connected && (g_pad2.left || g_pad2.rx < 0))
            || plat_key(PK_LEFT) || plat_key(PK_P2_LEFT);
    int r = (g_pad.connected && (g_pad.buttons & (1u << PB_R1)))
            || (g_pad2.connected && (g_pad2.buttons & (1u << PB_R1)))
            || plat_key(PK_DBG_PAGE_NEXT)
            || (g_pad.connected && (g_pad.right || g_pad.rx > 0))
            || (g_pad2.connected && (g_pad2.right || g_pad2.rx > 0))
            || plat_key(PK_RIGHT) || plat_key(PK_P2_RIGHT);
    int now = l | r << 1, hit = now & ~was;

    was = now;
    return hit & 1 ? -1 : hit & 2 ? 1 : 0;
}

/* Port, not in the binary: the way out of the bios and the endings with
 * the on-screen controls off -- circle of either pad or Backspace -- once
 * a press. */
int PortPagesExit(void)
{
    static int was;
    int now = (g_pad.connected && (g_pad.buttons & (1u << PB_EAST)))
              || (g_pad2.connected && (g_pad2.buttons & (1u << PB_EAST)))
              || plat_key_backspace();
    int hit = now && !was;

    was = now;
    return hit;
}

/* Port, not in the binary: START of either pad or the pause keys, once a
 * press -- the select screen's PLAY. */
/* Player two's START: the second pad's, or the keypad's pause key. */
static int p2_start_down(void)
{
    return (g_pad2.connected && (g_pad2.buttons & (1u << PB_START)))
           || plat_key(PK_P2_PAUSE);
}

static int g_start_was2;                /* player two's START, last frame */

int PortStartPress(void)
{
    static int was1;
    extern int PortVsCpu;               /* GameCode.c: DUELO against the CPU */
    int now1 = (g_pad.connected && (g_pad.buttons & (1u << PB_START)))
               || plat_key(PK_PAUSE);
    int now2 = p2_start_down();
    /* against the CPU, player two's START joins (PortP2Join), it is not OK */
    int hit = (now1 && !was1) || (now2 && !g_start_was2 && !(PortVsCpu && GameMode == 6));

    was1 = now1;
    g_start_was2 = now2;
    return hit;
}

/* DUELO against the CPU (FrontEnd.c p2_slot, port): player two's START,
 * pressed this frame -- they join. */
int PortP2Join(void)
{
    extern int PortVsCpu;               /* GameCode.c */
    static int was;
    int now = p2_start_down();
    int hit = now && !was;

    was = now;
    if (hit && PortVsCpu)
        g_start_was2 = 1;               /* the press that joins is not OK too */
    return hit;
}

/* START's picture ("glyphs/....png") for the device in use: the pad's, or
 * the pause key's. 0 when there is none. */
int PortStartGlyph(char *out, int n)
{
    char tok[128], *a, *z;

    if (pad_nav_device() == 1 && (g_pad.connected || g_pad2.connected)) {
        const PLAT_PAD *p = g_pad.connected ? &g_pad : &g_pad2;
        plat_pad_glyph(plat_pad_glyph_kind(p == &g_pad2, p->kind), PB_START,
                       tok, sizeof tok);
    } else
        plat_key_glyph(PK_PAUSE, tok, sizeof tok);
    a = strchr(tok, 1);
    z = a ? strchr(a + 1, 1) : NULL;
    if (!z)
        return 0;
    *z = 0;
    snprintf(out, n, "glyphs/%s.png", a + 1);
    return 1;
}

/* The picture for atlas value `value` (6..14, a button) for player p (0 or
 * 1), as a file under "aditional textures/" in `out`; 0 when there is none. */
/* Port: TAG TEAM's switch (assist 0) or assist button, as PortMoveGlyph
 * draws the others: the pad's picture when one is in, else the key's */
int PortTagGlyph(int assist, int p, char *out, int n)
{
    const PLAT_PAD *pad = p ? &g_pad2 : &g_pad;
    char tok[128], *a, *z;

    if (n <= 0)
        return 0;
    if (pad->connected) {
        unsigned mask = *port_pad_action(p, assist ? 19 : 18);
        int pb;

        for (pb = 0; pb < PB_COUNT && !(mask & (1u << pb)); pb++)
            ;
        if (pb == PB_COUNT)
            return 0;
        plat_pad_glyph(plat_pad_glyph_kind(p, pad->kind), pb, tok, sizeof tok);
    } else
        plat_key_glyph(p ? (assist ? PK_P2_ASSIST : PK_P2_TAG)
                         : (assist ? PK_ASSIST : PK_TAG), tok, sizeof tok);
    a = strchr(tok, 1);
    z = a ? strchr(a + 1, 1) : NULL;
    if (!z)
        return 0;
    *z = 0;
    snprintf(out, (size_t)n, "glyphs/%s.png", a + 1);
    return 1;
}

int PortMoveGlyph(umk3_long value, int p, char *out, int n)
{
    /* the atlas's buttons: 6-button pad action and key, 5-button ones */
    static const struct { int a6, k6, a5, k5; } m[9] = {
        { 0, PK_HP, 7, PK_5_P },        /* 6  HP */
        { 1, PK_LP, 7, PK_5_P },        /* 7  LP */
        { 3, PK_HK, 10, PK_5_K },       /* 8  HK */
        { 4, PK_LK, 10, PK_5_K },       /* 9  LK */
        { 2, PK_BL, 9, PK_5_B },        /* 10 B  */
        { 5, PK_RUN, 12, PK_5_R },      /* 11 R  */
        { 6, PK_SPECIAL, 13, PK_SPECIAL },  /* 12 S */
        { 4, PK_LK, 10, PK_5_K },       /* 13 K  */
        { 1, PK_LP, 7, PK_5_P },        /* 14 P  */
    };
    const PLAT_PAD *pad = p ? &g_pad2 : &g_pad;
    int six = (p ? Player2NumButtons : Player1NumButtons) == 6, i;
    char tok[128], *a, *z;

    if (value < 6 || value > 14 || n <= 0)
        return 0;
    i = (int)value - 6;
    if (pad->connected) {
        unsigned mask = *port_pad_action(p, six ? m[i].a6 : m[i].a5);
        int pb;

        for (pb = 0; pb < PB_COUNT && !(mask & (1u << pb)); pb++)
            ;
        if (pb == PB_COUNT)
            return 0;
        plat_pad_glyph(plat_pad_glyph_kind(p, pad->kind), pb, tok, sizeof tok);
    } else {
        int code = six ? m[i].k6 : m[i].k5;

        if (p)                          /* player two's keys */
            code = code == PK_SPECIAL ? PK_P2_SPECIAL
                 : code >= PK_5_P && code <= PK_5_R ? PK_P2_5_P + (code - PK_5_P)
                 : PK_P2_HP + (code - PK_HP);
        plat_key_glyph(code, tok, sizeof tok);
    }
    a = strchr(tok, 1);
    z = a ? strchr(a + 1, 1) : NULL;
    if (!z)
        return 0;
    *z = 0;
    snprintf(out, (size_t)n, "glyphs/%s.png", a + 1);
    return 1;
}

/* A round is in play: past the intro, nobody down, not between rounds, no
 * finisher on, not paused. The debug keys only act then -- pressed during
 * a round's end they ended it a second time, with the other fighter, and
 * both got the round. */
extern umk3_long DoIntro, IsInFinishing, RoundSummary;
int dbg_round_live(void)
{
    /* RoundSummary is 1 from a round's end to the next round's fade-in and
     * 2 (RoundSummaryUpdate, 0x2abbc) while the next round plays -- not 0,
     * which only the first round starts from. */
    return CurrentTask == 6 && G != NULL && RoundSummary != 1
        && Health[0] > 0 && Health[1] > 0;
}

/* Arcade, with a ladder chosen: GameMode 0 and Destiny 0..3. */
extern umk3_long GameMode, Destiny;
extern int  Stage;
int dbg_in_arcade(void)
{
    return GameMode == 0 && Destiny >= 0 && Destiny <= 3;
}

static void fit_view(int ww, int wh, int *vx, int *vy, int *vw, int *vh);

/* The 3D resolution (render_width/render_height) and antialiasing
 * (antialiasing=2..16): the game's area is drawn into a framebuffer object
 * at that size -- multisampled, then resolved, when antialiasing is on --
 * and stretched onto its place in the window by render_present. Without a
 * 3D resolution the buffer follows the game's area on the window, so
 * antialiasing alone does not scale anything. GL 3.0 / ARB_framebuffer_object
 * entry points, fetched at run time; a driver without them, or a buffer that
 * will not complete, leaves g_rs_on 0 and the game draws into the window as
 * before. A port feature, not in the binary (the iPhone drew at the screen's
 * size, without antialiasing). */
#ifdef _WIN32
#define RS_API __stdcall
#else
#define RS_API
#endif
typedef void   (RS_API *rs_gen_t)(GLsizei, GLuint *);
typedef void   (RS_API *rs_del_t)(GLsizei, const GLuint *);
typedef void   (RS_API *rs_bind_t)(GLenum, GLuint);
typedef void   (RS_API *rs_storage_t)(GLenum, GLenum, GLsizei, GLsizei);
typedef void   (RS_API *rs_storage_ms_t)(GLenum, GLsizei, GLenum, GLsizei, GLsizei);
typedef void   (RS_API *rs_attach_t)(GLenum, GLenum, GLenum, GLuint);
typedef GLenum (RS_API *rs_status_t)(GLenum);
typedef void   (RS_API *rs_blit_t)(GLint, GLint, GLint, GLint, GLint, GLint,
                                   GLint, GLint, GLbitfield, GLenum);
static rs_gen_t        g_rs_gen_fb, g_rs_gen_rb;
static rs_del_t        g_rs_del_fb, g_rs_del_rb;
static rs_bind_t       g_rs_bind_fb, g_rs_bind_rb;
static rs_storage_t    g_rs_storage;
static rs_storage_ms_t g_rs_storage_ms;
static rs_attach_t     g_rs_attach;
static rs_status_t     g_rs_status;
static rs_blit_t       g_rs_blit;
static int       g_rs_on;                       /* buffers in use */
static int       g_rs_samples;                  /* 0, or 2..16 */
static GLuint    g_rs_fbo, g_rs_ms_fbo;         /* resolved, multisampled */
static GLuint    g_rs_rb[4];
static int       g_rs_w, g_rs_h;                /* the buffers' size */
static int       g_rs_vx, g_rs_vy, g_rs_vw, g_rs_vh;  /* where it goes */

#define RS_FRAMEBUFFER       0x8D40
#define RS_READ_FRAMEBUFFER  0x8CA8
#define RS_DRAW_FRAMEBUFFER  0x8CA9
#define RS_RENDERBUFFER      0x8D41
#define RS_COLOR_ATTACHMENT0 0x8CE0
#define RS_DEPTH_ATTACHMENT  0x8D00
#define RS_COMPLETE          0x8CD5
#define RS_RGBA8             0x8058
#define RS_DEPTH24           0x81A6
#define RS_MAX_SAMPLES       0x8D57

static void render_init(void)
{
    GLint max = 0;

    if (g_cfg_rw <= 0 && g_cfg_aa <= 0)
        return;
    g_rs_gen_fb     = (rs_gen_t)plat_gl_proc("glGenFramebuffers");
    g_rs_gen_rb     = (rs_gen_t)plat_gl_proc("glGenRenderbuffers");
    g_rs_del_fb     = (rs_del_t)plat_gl_proc("glDeleteFramebuffers");
    g_rs_del_rb     = (rs_del_t)plat_gl_proc("glDeleteRenderbuffers");
    g_rs_bind_fb    = (rs_bind_t)plat_gl_proc("glBindFramebuffer");
    g_rs_bind_rb    = (rs_bind_t)plat_gl_proc("glBindRenderbuffer");
    g_rs_storage    = (rs_storage_t)plat_gl_proc("glRenderbufferStorage");
    g_rs_storage_ms = (rs_storage_ms_t)plat_gl_proc("glRenderbufferStorageMultisample");
    g_rs_attach     = (rs_attach_t)plat_gl_proc("glFramebufferRenderbuffer");
    g_rs_status     = (rs_status_t)plat_gl_proc("glCheckFramebufferStatus");
    g_rs_blit       = (rs_blit_t)plat_gl_proc("glBlitFramebuffer");
    if (!g_rs_gen_fb || !g_rs_gen_rb || !g_rs_del_fb || !g_rs_del_rb
        || !g_rs_bind_fb || !g_rs_bind_rb || !g_rs_storage || !g_rs_attach
        || !g_rs_status || !g_rs_blit) {
        printf("render resolution: no framebuffer objects, drawing into the window\n");
        return;
    }
    if (g_cfg_aa > 0 && g_rs_storage_ms) {
        glGetIntegerv(RS_MAX_SAMPLES, &max);
        g_rs_samples = g_cfg_aa < max ? g_cfg_aa : max;
        if (g_rs_samples < 2)
            g_rs_samples = 0;
    }
    if (g_rs_samples && neural_mod_loaded())
        /* port: the player's antialiasing is kept with DLSS 5 (Mary). The
         * feeder cannot read a multisampled depth buffer, so its motion
         * estimator works from the picture alone */
        printf("antialiasing x%d kept with DLSS 5: the feeder works without the scene's depth\n",
               g_rs_samples);
    printf("antialiasing x%d (asked x%d, the card allows x%d)\n",
           g_rs_samples, g_cfg_aa, (int)max);
    g_rs_on = 1;
}

/* (Re)make the buffers at w x h. 0 if they will not complete -- the game
 * then draws into the window. */
static int render_alloc(int w, int h)
{
    int ms = g_rs_samples > 0;

    if (g_rs_fbo) {
        g_rs_del_fb(1, &g_rs_fbo);
        if (g_rs_ms_fbo)
            g_rs_del_fb(1, &g_rs_ms_fbo);
        g_rs_del_rb(4, g_rs_rb);
        g_rs_fbo = g_rs_ms_fbo = 0;
    }
    g_rs_w = w;
    g_rs_h = h;
    g_rs_gen_rb(4, g_rs_rb);

    /* the resolved buffer, the one that is shown: colour, and depth only
     * when the game draws into it directly */
    g_rs_gen_fb(1, &g_rs_fbo);
    g_rs_bind_fb(RS_FRAMEBUFFER, g_rs_fbo);
    g_rs_bind_rb(RS_RENDERBUFFER, g_rs_rb[0]);
    g_rs_storage(RS_RENDERBUFFER, RS_RGBA8, w, h);
    g_rs_attach(RS_FRAMEBUFFER, RS_COLOR_ATTACHMENT0, RS_RENDERBUFFER, g_rs_rb[0]);
    if (!ms) {
        g_rs_bind_rb(RS_RENDERBUFFER, g_rs_rb[1]);
        g_rs_storage(RS_RENDERBUFFER, RS_DEPTH24, w, h);
        g_rs_attach(RS_FRAMEBUFFER, RS_DEPTH_ATTACHMENT, RS_RENDERBUFFER, g_rs_rb[1]);
    }
    if (g_rs_status(RS_FRAMEBUFFER) != RS_COMPLETE)
        goto fail;

    if (ms) {
        g_rs_gen_fb(1, &g_rs_ms_fbo);
        g_rs_bind_fb(RS_FRAMEBUFFER, g_rs_ms_fbo);
        g_rs_bind_rb(RS_RENDERBUFFER, g_rs_rb[2]);
        g_rs_storage_ms(RS_RENDERBUFFER, g_rs_samples, RS_RGBA8, w, h);
        g_rs_attach(RS_FRAMEBUFFER, RS_COLOR_ATTACHMENT0, RS_RENDERBUFFER, g_rs_rb[2]);
        g_rs_bind_rb(RS_RENDERBUFFER, g_rs_rb[3]);
        g_rs_storage_ms(RS_RENDERBUFFER, g_rs_samples, RS_DEPTH24, w, h);
        g_rs_attach(RS_FRAMEBUFFER, RS_DEPTH_ATTACHMENT, RS_RENDERBUFFER, g_rs_rb[3]);
        if (g_rs_status(RS_FRAMEBUFFER) != RS_COMPLETE)
            goto fail;
    }
    g_rs_bind_fb(RS_FRAMEBUFFER, 0);
    printf("render buffer %dx%d, antialiasing x%d\n", w, h, g_rs_samples);
    {
        /* which OpenGL draws: a window moved to a monitor on another
         * adapter, or Windows' own 1.1 renderer, has other limits */
        GLint max = 0;
        glGetIntegerv(GL_MAX_TEXTURE_SIZE, &max);
        printf("opengl: %s / %s / %s, textures up to %d\n",
               (const char *)glGetString(GL_VENDOR),
               (const char *)glGetString(GL_RENDERER),
               (const char *)glGetString(GL_VERSION), (int)max);
    }
    return 1;

fail:
    printf("render resolution: framebuffer incomplete, drawing into the window\n");
    g_rs_bind_fb(RS_FRAMEBUFFER, 0);
    g_rs_on = 0;
    return 0;
}

/* After the game's frame: the multisampled buffer resolved into the shown
 * one, which is then bound -- the debug menu draws there and reads it back
 * (glReadPixels cannot read a multisampled buffer). */
static void render_resolve(void)
{
    if (!g_rs_on || !g_rs_ms_fbo)
        return;
    g_rs_bind_fb(RS_READ_FRAMEBUFFER, g_rs_ms_fbo);
    g_rs_bind_fb(RS_DRAW_FRAMEBUFFER, g_rs_fbo);
    g_rs_blit(0, 0, g_rs_w, g_rs_h, 0, 0, g_rs_w, g_rs_h,
              GL_COLOR_BUFFER_BIT, GL_NEAREST);
    g_rs_bind_fb(RS_FRAMEBUFFER, g_rs_fbo);
}

/* The game's area on the window, filtered (GL_LINEAR): a smaller buffer is
 * scaled up, a bigger one down (supersampling). */
static void render_present(void)
{
    if (!g_rs_on || !g_rs_fbo)
        return;
    g_rs_bind_fb(RS_READ_FRAMEBUFFER, g_rs_fbo);
    g_rs_bind_fb(RS_DRAW_FRAMEBUFFER, 0);
    g_rs_blit(0, 0, g_rs_w, g_rs_h,
              g_rs_vx, g_rs_vy, g_rs_vx + g_rs_vw, g_rs_vy + g_rs_vh,
              GL_COLOR_BUFFER_BIT, GL_LINEAR);
    g_rs_bind_fb(RS_FRAMEBUFFER, 0);
}

/* PHOTO MODE (photo_mode.c): a photo is read from the render buffer, at
 * the 3D resolution, when the game draws into one; else from the game's
 * area on the window. Once the frame is presented there, before the swap. */
static void photo_capture(int vx, int vy, int vw, int vh)
{
    if (g_rs_on && g_rs_fbo) {
        g_rs_bind_fb(RS_READ_FRAMEBUFFER, g_rs_fbo);
        photo_after_present(0, 0, g_rs_w, g_rs_h);
        g_rs_bind_fb(RS_FRAMEBUFFER, 0);
    } else
        photo_after_present(vx, vy, vw, vh);
}

/* plat_ask draws its box on the window over the frame so far: put the
 * frame there first, and draw into the buffer again after. */
static void render_ask_hook(int begin)
{
    if (!g_rs_on || !g_rs_fbo)
        return;
    if (begin) {
        render_resolve();
        render_present();
    } else {
        g_rs_bind_fb(RS_FRAMEBUFFER, g_rs_ms_fbo ? g_rs_ms_fbo : g_rs_fbo);
        glViewport(0, 0, g_rs_w, g_rs_h);
    }
}

/* -[EAGLView drawView]: one tick is one clear and one frame. The clear
 * covers the whole window; in fullscreen (either kind) the frame picture,
 * if any, fills the bars, and the game's own area is cleared to black
 * again -- a stage leaves gaps (sky) it never draws, and the frame showed
 * through them. Leaves the viewport on the game's area, or on the render
 * buffer when there is one. */
static void clear_frame(int ww, int wh, int vx, int vy, int vw, int vh)
{
    if (g_rs_on && g_rs_fbo)
        g_rs_bind_fb(RS_FRAMEBUFFER, 0);
    glViewport(0, 0, ww, wh);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    if ((g_cfg_full || g_cfg_borderless) && (vw != ww || vh != wh)) {
        dbg_frame_draw(ww, wh);
        glEnable(GL_SCISSOR_TEST);
        glScissor(vx, vy, vw, vh);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        glDisable(GL_SCISSOR_TEST);
    }
    if (!g_rs_on) {
        int cw, ch;                     /* PHOTO MODE: no buffer to draw larger in */
        if (photo_capture_size(vw, vh, &cw, &ch))
            photo_capture_ready(0);
    }
    if (g_rs_on) {
        int bw = vw, bh = vh, x, y, cw, ch;

        if (g_cfg_rw > 0 && g_cfg_rh > 0)
            fit_view(g_cfg_rw, g_cfg_rh, &x, &y, &bw, &bh);
        /* PHOTO MODE (photo_mode.c): the photo's frame drawn at 1440p, 4K
         * or twice the size, at once and with at most 4 samples, for that
         * frame; the game's size again a quarter of a second after */
        if (photo_capture_size(bw, bh, &cw, &ch)) {
            if (cw != g_rs_w || ch != g_rs_h || !g_rs_fbo) {
                int keep = g_rs_samples;
                if (g_rs_samples > 4)
                    g_rs_samples = 4;
                render_alloc(cw, ch);
                g_rs_samples = keep;
            }
            photo_capture_ready(g_rs_fbo != 0);
            bw = g_rs_w;
            bh = g_rs_h;
        }
        /* While the window is being resized its size changes every frame,
         * and so did the buffers -- multisampled, window-sized, made and
         * dropped sixty times a second (Mary: resizing the window a few
         * times closed the game). The old buffer is stretched onto the
         * window meanwhile; a new one once the size has held a quarter of a
         * second. */
        if ((bw != g_rs_w || bh != g_rs_h || !g_rs_fbo) && bw > 0 && bh > 0) {
            static int want_w, want_h;
            static double since;
            double now = plat_time();

            if (bw != want_w || bh != want_h) {
                want_w = bw;
                want_h = bh;
                since = now;
            }
            if (!g_rs_fbo || now - since >= 0.25)
                render_alloc(bw, bh);
        }
    }
    if (g_rs_on) {
        g_rs_vx = vx;
        g_rs_vy = vy;
        g_rs_vw = vw;
        g_rs_vh = vh;
        g_rs_bind_fb(RS_FRAMEBUFFER, g_rs_ms_fbo ? g_rs_ms_fbo : g_rs_fbo);
        glViewport(0, 0, g_rs_w, g_rs_h);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        return;
    }
    glViewport(vx, vy, vw, vh);
}

/* the run had the debug menu's help (dbg_taint_watch below) */
int PortDbgTainted;
static int g_taint_loaded;              /* a save state just loaded (state_load) */

static void fight_key(int k)
{
    {
        if (!dbg_round_live())
            return;
        PortDbgTainted = 1;
        if (k >= 2 && WinsNeeded > 0) {                 /* F11 / F12 */
            RoundWins[k - 2] = WinsNeeded - 1;
            /* ...and the engine's own tally, H[0] / H[1], which
             * t_player_1_won / t_player_2_won count and t_results_retp
             * compares with 2 before it starts t_game_finished -- Shao
             * Kahn's death at the end of an Arcade ladder. Without it a
             * debug win never ended the ladder the way a real one does. */
            ((unsigned int *)H)[k - 2] = (unsigned int)(WinsNeeded - 1);
        }
        *(unsigned int *)((char *)G + ((k & 1) ? 0x368 : 0x36c)) = 0;
        /* ...and the HUD's copy, which only a hit's MKEvent_Add(3, 0, ..)
         * refreshes: RoundEndedAgainst tests Health[], so without this the
         * winner banner came up and the round never closed. */
        Health[(k & 1) ? 0 : 1] = 0;
        printf("debug key F%d: %s\n", 9 + k,
               k == 0 ? "KO player 2" : k == 1 ? "KO player 1"
             : k == 2 ? "win the match" : "lose the match");
    }
}

static void debug_keys(void)
{
    static int was[4];
    int k;

    for (k = 0; k < 4; k++) {
        int down = plat_key(PK_DBG_KO_P2 + k);
        if (down && !was[k])
            fight_key(k);
        was[k] = down;
    }
}

/* Debug mode (debug_keys=1, the launcher's "Debug mode" box):
 *
 *     F2   the debug menu, drawn over the game (runtime/debug_menu.c):
 *          any fight -- both fighters, Motaro and Shao Kahn included, and
 *          the stage -- any of the front end's 51 screens, the main menu,
 *          and the four fight keys above
 *     F3   the info line: task, front-end screen, fighters, rounds
 *     F6   previous screen     F7   next screen     F8   main menu
 *     F9..F12  as above (F11 wins the match: the whole fight skipped)
 * The menu's DIRECT KEYS row turns F3 and F6..F12 off and on; F2 stays.
 *
 * A screen is opened with the game's own PushFETaskDeferred -- the fade, the
 * push, then FE_Special_Inits -- so Back leaves it the normal way. A screen
 * that needs state its menu would have set first (the tower, the VS screen,
 * the summaries) may not draw right; that is the point of looking. From a
 * fight, a screen or a new fight goes through the fight's own exit, the way
 * QuitAsLose's mode 5 does it (0x269d0): FE_TaskStackPointer = 0, the screen
 * in FE_CurrentTask, a fade out, and Task_GameMain's fade end hands over to
 * Task_GameDestroy. --screen <n|name> (or UMK3_SCREEN) opens one screen once
 * at start. */
extern const char *FETaskNames[DBG_SCREENS];
extern int   PendingPush, FE_TaskStackPointer;
extern float FE_FadeAdd;
extern umk3_long  DontQuitAfterFade, RoundSummary;
extern float FE_Fade;
void PushFETaskDeferred(int task);

static int g_screen_jump = -1;          /* --screen: the screen to open */

static int parse_screen(const char *s)
{
    int i;

    /* 51 is the port's ONLINE screen, past the game's: the launcher's
     * invites open the game with --screen 51, which up to 0.2.0 read as no
     * screen ("debug: screen -1") */
    if (s[0] >= '0' && s[0] <= '9' && atoi(s) != 52)
        return atoi(s) <= DBG_SCREENS ? atoi(s) : -1;
    if (_stricmp(s, "online") == 0)     /* the port's ONLINE screen */
        return 51;
    if (s[0] >= '0' && s[0] <= '9' && atoi(s) == 52)
        return 52;                      /* the FATALITY TRAINER's (FrontEnd.c) */
    if (_stricmp(s, "trainer") == 0)
        return 52;
    if (_stricmp(s, "mods") == 0)       /* EXTRAS' pages (FrontEnd.c, port) */
        return 53;
    if (_stricmp(s, "packs") == 0)
        return 54;
    if (_stricmp(s, "replays") == 0)
        return 55;
    if (_stricmp(s, "palettes") == 0)   /* PALETAS PERSONALIZADAS */
        return 56;
    for (i = 0; i < DBG_SCREENS; i++)   /* "treasure" -> FE_Task_Treasure */
        if (_stricmp(FETaskNames[i] + 8, s) == 0
            || _stricmp(FETaskNames[i], s) == 0)
            return i;
    return -1;
}

/* Out of the fight to front-end screen `task`. */
static void leave_fight(int task)
{
    FE_TaskStackPointer = 0;
    FE_CurrentTask = task;
    GamePaused = 0;
    DontQuitAfterFade = 0;
    FE_FadeAdd = -0.033333335f;
}

/* SPECTATORS (rollback.c rb_watch_*): out of the watched fight onto the
 * ONLINE screen it was started from -- its stack as it was, so the room is
 * there again, and its BACK goes where it went. */
static int g_watch_start;               /* the next --fight is a watched one */
static void watch_leave(const char *why)
{
    printf("spectators: back to the room (%s)\n", why);
    rb_watch_stop();
    FE_CurrentTask = 51;                /* FrontEnd.c PORT_TASK_ONLINE */
    GamePaused = 0;
    DontQuitAfterFade = 0;
    FE_FadeAdd = -0.033333335f;
}

static void jump_screen(int task)
{
    if (task < 0)
        return;
    printf("debug: screen %d %s\n", task,
           task < DBG_SCREENS ? FETaskNames[task] : "FE_Task_Online");
    /* UMK3_TAG_SELECT=1: a screen opened by script is TAG TEAM's (the
     * select screen as the PLAY menu's TAG TEAM opens it), a test aid */
    if (getenv("UMK3_TAG_SELECT")) {
        extern int PortTag;
        void tag_select_reset(void);
        GameMode = 6;
        PortTag = 1;
        tag_select_reset();
    }
    if (CurrentTask == 6)
        leave_fight(task);
    else if (CurrentTask == 3)
        PushFETaskDeferred(task);
    else
        g_screen_jump = task;           /* still loading: once the menu is up */
}

static void screen_keys(void)
{
    static int was[3];
    int k;

    for (k = 0; k < 3; k++) {
        int down = plat_key(PK_DBG_SCR_PREV + k);
        int hit = down && !was[k];
        int t = FE_CurrentTask;

        was[k] = down;
        if (!hit || CurrentTask != 3 || PendingPush != -1)
            continue;
        if (k == 0)
            t = (t + DBG_SCREENS - 1) % DBG_SCREENS;
        else if (k == 1)
            t = (t + 1) % DBG_SCREENS;
        else
            t = 0;
        jump_screen(t);
    }
}

extern char *Plyr;
long t_dizzy_sleep(void *thread);

/* Player two's thread sits in t_dizzy_sleep: mercy_xfer (moves.c, armv7
 * 0x54ac4), which every finisher goes through, starts nothing until the loser
 * is there -- q_is_he_dizzy's walk, Plyr[1] (stride 108) -> thread (+4) ->
 * the handler of its current frame (+0xa4 the index, 8 bytes a frame). */
static int opponent_dizzy(void)
{
    /* 32-bit words, as the engine stores them (the x64 build keeps its
     * heap below 4 GB): reading them as 8-byte pointers crashed there */
    char *t = (char *)(uintptr_t)*(uint32_t *)(Plyr + 108 + 4);
    unsigned f;

    if (!t)
        return 0;
    f = *(unsigned *)(t + 0xa4);
    return *(uint32_t *)(t + f * 8 + 4)
           == (uint32_t)(uintptr_t)t_dizzy_sleep;
}

int dbg_finishing(void)
{
    return CurrentTask == 6 && IsInFinishing != 0 && opponent_dizzy();
}

/* DoASpecial (moves.c, armv7 0x51830) is where a typed finisher lands: which
 * 0xd..0x13 = pit, mercy, fatality 1, fatality 2, animality, babality,
 * friendship. Called for player one as the joystick code would, with the
 * finishing window open, so it takes the same gated path (the distance walk,
 * the mercy and friendship conditions). */
void DoASpecial(void *obj, unsigned int which);
void stop_him(void *obj);

/* ------------------------------------------------- debug tools (port only)
 *
 * Save states: runtime/savestate.c holds the copies; here is when they are
 * allowed and what has to follow a load -- the voices were reading sounds
 * the state put back, and the tune has to be the state's. In the menus and
 * in a fight, not while something loads. */
void limeRestartPlayTune(void);

int dbg_state_can_save(void)
{
    return st_available() && (CurrentTask == 3 || CurrentTask == 6);
}

int dbg_state_has(int slot)
{
    return st_has(slot);
}

static void state_save(int slot)
{
    const char *why;

    if (!dbg_state_can_save()) {
        printf("debug: state %d not saved (%s)\n", slot + 1,
               st_available() ? "only in a fight or the menus"
                              : "save states are off");
        return;
    }
    if (st_save(slot, &why) == 0)
        printf("debug: state %d saved, %.1f MB\n", slot + 1,
               st_size(slot) / 1048576.0);
    else
        printf("debug: state %d not saved (%s)\n", slot + 1, why);
}

static void state_load(int slot)
{
    const char *why;

    if (st_load(slot, &why) != 0) {
        printf("debug: state %d not loaded (%s)\n", slot + 1, why);
        return;
    }
    plat_audio_stop_all();
    plat_music_stop();
    limeRestartPlayTune();
    g_taint_loaded = 1;
    printf("debug: state %d loaded, task %d\n", slot + 1, CurrentTask);
}

/* Hitboxes: the boxes the fight engine itself tests, in its own arcade
 * coordinates (x right, y down, 64 to a world unit), drawn into the 3D
 * scene at the fighters' depth: x/64 plus or minus the character's
 * posOffsetX by facing (PlayerDefs, the character at +0x24 of the object),
 * as ArcadePosTo3dPos does, and up from the engine's floor, (floor - y)/64.
 *
 *   - Each fighter's body: the extents of its current frame (+0x34 left,
 *     +0x3c right, +0x38 top, +0x40 bottom, from x +0x0e and y +0x12,
 *     mirrored by bit 0x10 of +0x28), what leftmost/rightmost/highest/
 *     lowest_mpart_ob read for a strike. Player one blue, player two green.
 *   - Every strike strike_check_regs tests (PortStrikeHook): the attack's
 *     box red, and the target's box as squeezed for that test (cbox_squeeze)
 *     yellow; both white when they met. Shown for a third of a second. */
struct hb_box { int32_t l, t, r, b; };
struct hb_off { float dx, dz; };        /* arcade -> world, per character */
static struct {
    struct hb_box atk, tgt;
    struct hb_off atk_off, tgt_off;
    long tick;
    int hit;
} g_hb[24];
static int g_hb_next;

/* PlayerDefs' entry as the host lays it out (GameCode.c's PLAYERDEF). */
struct hb_def {
    long id;
    float scale, posOffsetX, height, renderOffsetX, renderOffsetZ;
    const char *P32 names[7];
};
extern const struct hb_def PlayerDefs[27];

static struct hb_off hb_offset(const char *o)
{
    struct hb_off f = { 0.0f, 0.0f };
    uint32_t c;

    /* the engine's floor (G +0xac, RoundParam[2] + 0xf7 in mk3_update)
     * is the arena's ground, z 0: the models' own height would put the
     * boxes a body lower */
    f.dz = G ? *(const int32_t *)((const char *)G + 0xac) / 64.0f : 0.0f;
    if (!o)
        return f;
    c = *(const uint32_t *)(o + 0x24);
    if (c >= 27)
        return f;
    f.dx = (*(const uint32_t *)(o + 0x28) & 0x10) ? -PlayerDefs[c].posOffsetX
                                                 : PlayerDefs[c].posOffsetX;
    return f;
}

/* A strike's boxes: from the floor, without a character's posOffsetX (at
 * most 0.24 of a unit, 15 arcade pixels) -- the hook does not say whose. */
static void hb_strike(const void *attack, const void *target, umk3_long hit)
{
    g_hb[g_hb_next].atk = *(const struct hb_box *)attack;
    g_hb[g_hb_next].tgt = *(const struct hb_box *)target;
    g_hb[g_hb_next].atk_off = hb_offset(NULL);
    g_hb[g_hb_next].tgt_off = hb_offset(NULL);
    g_hb[g_hb_next].tick = g_tick;
    g_hb[g_hb_next].hit = hit != 0;
    g_hb_next = (g_hb_next + 1) % (int)(sizeof g_hb / sizeof g_hb[0]);
}

static void hb_draw_box(struct hb_box b, struct hb_off f, float depth,
                        float r, float g, float bl, int fill)
{
    float v[12];
    float x0 = b.l / 64.0f + f.dx, x1 = b.r / 64.0f + f.dx;
    float z0 = -b.t / 64.0f + f.dz, z1 = -b.b / 64.0f + f.dz;

    v[0] = x0; v[1] = depth; v[2]  = z0;
    v[3] = x1; v[4] = depth; v[5]  = z0;
    v[6] = x1; v[7] = depth; v[8]  = z1;
    v[9] = x0; v[10] = depth; v[11] = z1;
    glVertexPointer(3, GL_FLOAT, 0, v);
    if (fill) {
        glColor4f(r, g, bl, 0.22f);
        glDrawArrays(GL_TRIANGLE_FAN, 0, 4);
    }
    glColor4f(r, g, bl, 1.0f);
    glDrawArrays(GL_LINE_LOOP, 0, 4);
}

static struct hb_box hb_body(const char *o)
{
    struct hb_box b;
    int32_t x = *(const int16_t *)(o + 0x0e), y = *(const int16_t *)(o + 0x12);
    int32_t l = *(const int32_t *)(o + 0x34), r = *(const int32_t *)(o + 0x3c);

    if (*(const uint32_t *)(o + 0x28) & 0x10) {     /* facing left */
        b.l = x - r;
        b.r = x - l;
    } else {
        b.l = x + l;
        b.r = x + r;
    }
    b.t = y + *(const int32_t *)(o + 0x38);
    b.b = y + *(const int32_t *)(o + 0x40);
    return b;
}

static void hb_draw(void)
{
    extern unsigned char PlayerZPos[4];
    static const GLenum arrays[3] = {
        GL_TEXTURE_COORD_ARRAY, GL_COLOR_ARRAY, GL_NORMAL_ARRAY
    };
    GLint was[3], vert;
    float depth;
    int i;

    if (CurrentTask != 6 || !G)
        return;
    memcpy(&depth, PlayerZPos, 4);
    depth -= 0.5f;                      /* in front of the fighters */

    glPushAttrib(GL_ALL_ATTRIB_BITS);
    for (i = 0; i < 3; i++) {
        glGetIntegerv(arrays[i], &was[i]);
        glDisableClientState(arrays[i]);
    }
    glGetIntegerv(GL_VERTEX_ARRAY, &vert);
    glEnableClientState(GL_VERTEX_ARRAY);
    glDisable(GL_TEXTURE_2D);
    glDisable(GL_LIGHTING);
    glDisable(GL_FOG);
    glDisable(GL_CULL_FACE);
    glDisable(GL_ALPHA_TEST);
    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glLineWidth(2.0f);

    for (i = 0; i < 2; i++) {
        /* 32-bit words in the engine's G (an 8-byte read crashed x64) */
        const char *o = *(const char *P32 const *)((const char *)G
                                                   + (i ? 0x214 : 0xbc));
        if (o)
            hb_draw_box(hb_body(o), hb_offset(o), depth, i ? 0.2f : 0.25f,
                        i ? 1.0f : 0.55f, i ? 0.3f : 1.0f, 1);
    }
    for (i = 0; i < (int)(sizeof g_hb / sizeof g_hb[0]); i++) {
        if (g_hb[i].tick == 0 || g_tick - g_hb[i].tick > 20)
            continue;
        if (g_hb[i].hit) {
            hb_draw_box(g_hb[i].tgt, g_hb[i].tgt_off, depth - 0.1f,
                        1.0f, 1.0f, 1.0f, 0);
            hb_draw_box(g_hb[i].atk, g_hb[i].atk_off, depth - 0.2f,
                        1.0f, 1.0f, 1.0f, 1);
        } else {
            hb_draw_box(g_hb[i].tgt, g_hb[i].tgt_off, depth - 0.1f,
                        1.0f, 0.9f, 0.1f, 0);
            hb_draw_box(g_hb[i].atk, g_hb[i].atk_off, depth - 0.2f,
                        1.0f, 0.15f, 0.15f, 1);
        }
    }

    for (i = 0; i < 3; i++)
        if (was[i])
            glEnableClientState(arrays[i]);
    if (!vert)
        glDisableClientState(GL_VERTEX_ARRAY);
    glPopAttrib();
}

/* The select screen's colour picker (PortPalette, FrontEnd.c) survives a
 * restart, and so does the palette an Arcade ladder began with
 * (PortArcadePalette), for a ladder continued later: "p1 p2 arcade" in
 * save/palette.txt, read at start, written whenever one changes. A scripted
 * run neither reads nor writes it, unless UMK3_SAVE_DIR points it
 * elsewhere. Port only. */
extern int PortPalette[2], PortArcadePalette;
void port_save_path(char *out, size_t n, const char *file);

static int palette_scripted(void)
{
    return (getenv("UMK3_SHOT") || getenv("UMK3_SHOTS"))
           && !getenv("UMK3_SAVE_DIR");
}

static void palette_load(void)
{
    char path[1100];
    FILE *f;
    int a = 0, b = 0, c = 0;

    /* a test aid: UMK3_PALETTE="p1,p2", each side's colour (1..6) */
    if (getenv("UMK3_PALETTE")) {
        extern int PortSoloPalette;
        const char *e = getenv("UMK3_PALETTE");
        PortPalette[0] = PortSoloPalette = atoi(e);
        PortPalette[1] = strchr(e, ',') ? atoi(strchr(e, ',') + 1) : 0;
        DbgPalette[0] = PortPalette[0];  /* a --fight is the debug menu's */
        DbgPalette[1] = PortPalette[1];
        return;
    }
    if (palette_scripted())
        return;
    port_save_path(path, sizeof path, "palette.txt");
    f = fopen(path, "r");
    if (!f)
        return;
    if (fscanf(f, "%d %d %d", &a, &b, &c) >= 2) {
        PortPalette[0] = (a >= 1 && a <= 6) ? a : 0;   /* 3..6: palettes.c */
        PortPalette[1] = (b >= 1 && b <= 6) ? b : 0;
        PortArcadePalette = (c >= 1 && c <= 6) ? c : 0;
    }
    fclose(f);
}

static void palette_sync(void)
{
    static int last[3], init;
    char path[1100];
    FILE *f;

    if (palette_scripted())
        return;
    if (init && last[0] == PortPalette[0] && last[1] == PortPalette[1]
        && last[2] == PortArcadePalette)
        return;
    init = 1;
    last[0] = PortPalette[0];
    last[1] = PortPalette[1];
    last[2] = PortArcadePalette;
    port_save_path(path, sizeof path, "palette.txt");
    f = fopen(path, "w");
    if (f) {
        fprintf(f, "%d %d %d\n", PortPalette[0], PortPalette[1],
                PortArcadePalette);
        fclose(f);
    }
}

/* What is drawn into the scene at its end: the hitboxes, the FATALITY
 * TRAINER's floor marker (fatal_trainer.c). */
static int g_hb_on;

static void after_scene(void)
{
    if (g_hb_on)
        hb_draw();
    if (PortFT)
        ft_draw3d();
}

/* On every tick: the hooks on while HITBOXES is (or UMK3_DBG_HITBOX=1). */

static void hb_update(void)
{
    extern void (*PortAfterScene)(void);
    extern void (*PortStrikeHook)(const void *, const void *, umk3_long);
    int on = (g_cfg_debug_keys && dbg_hitboxes_on())
             || getenv("UMK3_DBG_HITBOX");

    g_hb_on = on;
    PortAfterScene = on || PortFT ? after_scene : NULL;
    PortStrikeHook = on ? hb_strike : NULL;
    {
        /* the menu's cheats (logic/other.c); never in an online fight,
         * where the other player's game would not have them */
        extern int PortDbgClock, PortDbgHealth;
        int dbg = g_cfg_debug_keys && GameMode != 1;

        PortDbgHealth = dbg ? dbg_health_mask() : 0;
        PortDbgClock = dbg ? dbg_clock_frozen() : 0;
        if (PortFT && PortFTUnlimited)  /* the trainer's time without end */
            PortDbgClock = 1;
    }
}

/* The fight's speed, from FIGHT SPEED (or UMK3_DBG_SPEED=<percent>): the
 * clock that feeds the ticks runs that much faster or slower. */
/* the FATALITY TRAINER (below): until its finishing window opens, the
 * fight runs ten times as fast, under a black screen (PortFTSkipping), so
 * the mode starts at FINISH HIM (Mary) */
int PortFTSkipping;

static double fight_speed(void)
{
    int pct = getenv("UMK3_DBG_SPEED") ? atoi(getenv("UMK3_DBG_SPEED"))
            : g_cfg_debug_keys ? dbg_speed_percent() : 100;

    /* never online: the other machine runs at 60 and would hold for this
     * one (or this one for it) all fight */
    if (CurrentTask == 6 && PortFT && PortFTSkipping)
        return 10.0;
    if (CurrentTask != 6 || dbg_menu_is_open() || pct <= 0 || rb_active())
        return 1.0;
    return pct / 100.0;
}

/* Port: a Survival or Shao Kahn Karnage run that had the debug menu's help
 * -- a pick from it other than SAVE STATE, a direct fight key, INFINITE
 * HEALTH, FREEZE CLOCK or another FIGHT SPEED during a fight -- is not
 * posted to the leaderboards (gamecode_stubs.c). Having the menu, or its
 * display options, on is fine. It is cleared when a run starts: each
 * Karnage fight, and Survival's first. */

/* the Survival run in the save had the menu's help: 1 or 0 written, -1 read */
static int surv_mark(int set)
{
    extern void port_save_path(char *out, size_t n, const char *file);
    static int now = -1;
    char p[1200];
    FILE *f;

    if (now < 0) {
        port_save_path(p, sizeof p, "survival_dbg");
        f = fopen(p, "rb");
        now = f && fgetc(f) == '1';
        if (f)
            fclose(f);
    }
    if (set >= 0 && set != now) {
        now = set;
        port_save_path(p, sizeof p, "survival_dbg");
        f = fopen(p, "wb");
        if (f) {
            fputc('0' + set, f);
            fclose(f);
        }
    }
    return now;
}

static void dbg_taint_watch(void)
{
    extern int PortDbgClock, PortDbgHealth;
    extern umk3_long SurvivalStage;
    static int task = -1, said;

    if (g_taint_loaded) {               /* a state: its own run, from the menu */
        g_taint_loaded = 0;
        PortDbgTainted = 1;
        said = 0;
        task = CurrentTask;
    }
    if (CurrentTask == 6 && task != 6) {
        /* a fight starts: a Karnage is a run of its own, a Survival goes on
         * with what it had (it may have been left halfway and resumed). Only
         * here: the summary posts after the fight, with the mode put back */
        if (GameMode == 4 && SurvivalStage == 0)
            surv_mark(0);               /* a new run */
        PortDbgTainted = said = GameMode == 4 && surv_mark(-1);
        if (DbgFightActive && (GameMode == 3 || GameMode == 4))
            PortDbgTainted = 1;         /* the debug menu's own fight */
    }
    if (CurrentTask == 6 && (PortDbgHealth || PortDbgClock || fight_speed() != 1.0))
        PortDbgTainted = 1;
    if (!PortDbgTainted)
        said = 0;
    else if (CurrentTask == 6 && (GameMode == 3 || GameMode == 4)) {
        if (GameMode == 4)
            surv_mark(1);
        if (!said) {                    /* Shao Kahn's word on it (Mary) */
            long lime_port_sound(const char *name);
            void limePlaySound(long h, float v, float p, long f);

            said = 1;
            if (Settings[3] != 0)
                limePlaySound(lime_port_sound("Skpathet"), 1.0f, 1.0f, 0);
        }
    }
    task = CurrentTask;
}

/* ------------------------------------------------ the FATALITY TRAINER
 *
 * Port (fatal_trainer.c has the moves and the measuring). Its fight is a
 * --fight in training (player two stands still); here it is put into the
 * finishing window and kept there:
 *
 *   - once the round is live, the debug key F11 (fight_key 2): player one's
 *     rounds one short of the match and player two's health to 0, so the
 *     game's own FINISH HIM follows;
 *   - until then the fight runs fast under a black screen (fight_speed,
 *     PortFTSkipping): the mode is seen to start at FINISH HIM;
 *   - the finishing window as it opens kept in the trainer's save state
 *     (savestate.c), and put back with R / the pad's L3 -- the round, the
 *     timer, both fighters, everything of the fight as it was. Nothing
 *     starts again by itself (Mary: no loop): a finisher played, the match
 *     ends as the game ends it and the trainer's screen comes back;
 *   - with ONE-BUTTON FATALITY, C / the pad's R3 does the chosen finisher
 *     through its own entry (ft_fire) -- SELECT opens no moves list then;
 *     L2 stays RUN, which finishers use (Mary) -- and T / the pad's R3
 *     turns to the next finisher.
 *
 * Out of the fight, by the pause menu or at its end, the trainer's screen
 * comes back. */
#define FT_SCREEN 52                    /* FrontEnd.c, after ONLINE's 51 */
static int  g_ft_fought, g_ft_forced, g_ft_saved, g_ft_after, g_ft_paused;
static int  g_ft_success;               /* a finisher started this window */
/* the ANIMALITY's two steps: 0 the MERCY to do, 1 given (the fight goes on
 * until the second FINISH HIM, forced), 2 that window kept in place of the
 * first -- RESTART then goes back to the animality, not the mercy */
static int  g_ft_mercy, g_ft_mercy_wait;

static void ft_restart(void)
{
    if (g_ft_saved != 1 || st_trainer_load() != 0)
        return;
    plat_audio_stop_all();
    plat_music_stop();
    limeRestartPlayTune();
    g_ft_after = 0;
    g_ft_success = 0;
    PortFTMatched = 0;
    if (g_ft_mercy != 2)
        g_ft_mercy = 0;
    g_ft_mercy_wait = 0;
    printf("trainer: back to the finishing window\n");
}

static int ft_edge(int down, int *was)
{
    int hit = down && !*was;
    *was = down;
    return hit;
}

static void ft_raw_input(void);         /* below: DISPLAY INPUT */
static int g_raw_n;

/* the screen it is set up in: its own, or Godot's select (godot_select.h) */
static int ft_screen(void)
{
#ifdef UMK3_GODOT
    extern int godot_menu, godot_trainer, PortPractice;
    if (godot_menu) {
        godot_trainer = 1;
        GameMode = 6;
        PortPractice = 1;
        return 0x1b;
    }
#endif
    return FT_SCREEN;
}

/* Out of the trainer's fight onto its own screen, not the main menu first
 * (Mary): the menus under it as EXTRAS put them, MAIN MENU then EXTRAS, so
 * its BACK goes where it went before. */
static void ft_leave(void)
{
    extern int FE_CurrentTaskStack[];
    extern int FE_TaskStackPointer;

    const int to = ft_screen();

    printf("debug: screen %d FE_Task_FatalTrainer\n", to);
    leave_fight(to);
    FE_CurrentTaskStack[0] = 0;         /* FE_Task_Main_Menu */
    FE_CurrentTaskStack[1] = 6;         /* FE_Task_Extras */
    FE_TaskStackPointer = to == FT_SCREEN ? 2 : 1;
}

/* EXTRAS > REPLAYS (FrontEnd.c FE_Task_Replays, port): a replay played
 * from the menu, started as --replay starts one, and its X back to that
 * page -- the main menu and EXTRAS under it, as the trainer's way out */
#define REPLAYS_SCREEN 55
void PortReplayGo(const char *rel)
{
    int32_t c1, c2, lv;

    if (CurrentTask != 3 || !rp_menu_play(rel, &c1, &c2, &lv))
        return;
    g_fight_p1 = c1;
    g_fight_p2 = c2;
    g_fight_stage = lv >= 0 && lv <= 15 ? lv : 0;
}

/* EXTRAS > PALETAS PERSONALIZADAS' studio (FrontEnd.c, palette_studio.c):
 * its keys and the pad, every frame it is up -- the front end has no other
 * way to the scripted keys (UMK3_KEYS) and the pad's sticks */
void ps_tick(const PLAT_PAD *pad, int (*key)(int));
void port_ps_tick(void)
{
    ps_tick(&g_pad, game_key);
}

static void replay_leave(void)
{
    extern int FE_CurrentTaskStack[];
    extern int FE_TaskStackPointer;

    rp_menu_stop();
    printf("debug: screen %d FE_Task_Replays\n", REPLAYS_SCREEN);
    leave_fight(REPLAYS_SCREEN);
    FE_CurrentTaskStack[0] = 0;         /* FE_Task_Main_Menu */
    FE_CurrentTaskStack[1] = 6;         /* FE_Task_Extras */
    FE_TaskStackPointer = 2;
}

static void ft_frame(void)
{
    static int was_r, was_c, was_t, was_fin;
    const FT_MOVE *m;
    int pad_l3 = g_pad.connected && (g_pad.buttons & (1u << PB_L3));

    if (!PortFT) {
        extern int PortPractice;
        if (CurrentTask != 6)
            g_raw_n = 0;
        else if (GameMode == 6 && PortPractice && !GamePaused)
            ft_raw_input();             /* training's, as pressed (godot_trainer.h) */
        return;
    }
    if (CurrentTask != 6) {
        PortFTSkipping = 0;
        g_raw_n = 0;
        if (g_ft_fought && CurrentTask == 3 && g_fight_p1 < 0 && !g_dbg_saved.on) {
            /* out of the trainer's fight: its screen again, never another
             * fight by itself */
            g_ft_fought = 0;
            g_ft_forced = g_ft_saved = g_ft_after = 0;
            g_ft_mercy = g_ft_mercy_wait = 0;
            st_trainer_forget();
            PortFT = 0;
            if (FE_CurrentTask != ft_screen())  /* the pause menu's way out */
                g_screen_jump = ft_screen();
        }
        return;
    }
    /* the pad's buttons as the game reads them, every change, in the log:
     * what each press is (Mary: L2 and R2) */
    {
        static unsigned was_b = ~0u;
        if (g_pad.connected && g_pad.buttons != was_b) {
            static const char *const nm[PB_COUNT] = { "SOUTH", "EAST", "WEST", "NORTH",
                "L1", "R1", "L2", "R2", "SELECT", "START", "L3", "R3", "HOME" };
            char line[160] = "";
            int b;
            for (b = 0; b < PB_COUNT; b++)
                if (g_pad.buttons & (1u << b)) {
                    strcat(line, " ");
                    strcat(line, nm[b]);
                }
            printf("trainer: pad%s\n", line[0] ? line : " (none)");
            was_b = g_pad.buttons;
        }
    }
    g_ft_fought = 1;
    g_ft_paused = GamePaused != 0;
    ft_hook();
    if (!g_ft_forced && dbg_round_live()) {
        fight_key(2);                   /* the game's own FINISH HIM follows */
        /* ...and player two one round short as well: the deciding round,
         * which a MERCY asks for (q_mercy_req: both of H's tallies set) */
        if (WinsNeeded > 0) {
            RoundWins[1] = WinsNeeded - 1;
            ((unsigned int *)H)[1] = ((unsigned int *)H)[0];
        }
        g_ft_forced = 1;
        g_ft_mercy = g_ft_mercy_wait = 0;
        if (getenv("UMK3_LOG_FT")) {
            int n, i;
            const FT_MOVE *mm = ft_moves_of((int)PLAYER1MODEL, &n);
            for (i = 0; i < n; i++)
                printf("trainer: %s finisher %d: kind %d button %d\n",
                       char_name(PLAYER1MODEL), i, mm[i].kind, mm[i].button);
        }
    }
    PortFTSkipping = !(g_ft_forced && dbg_finishing()) && !g_ft_saved;
    if (g_ft_forced && !g_ft_saved && dbg_finishing()) {
        stop_him(Plyr);
        PortFTMatched = 0;              /* the checklist: nothing typed yet */
        g_ft_saved = st_trainer_save() == 0 ? 1 : -1;
        if (getenv("UMK3_FT_VERIFY"))
            ft_verify_dump();
        printf("trainer: finishing window %s\n", g_ft_saved == 1 ? "kept" : "not kept (no save states)");
    }
    m = ft_selected();
    ft_tick(m);
    if (!GamePaused)
        ft_raw_input();                 /* DISPLAY INPUT, as pressed */
    {
        /* the checklist: a finisher starting that the player typed (the
         * search matched it; ONE BUTTON goes past the search) */
        static int was_playing;
        int playing = ft_live()->playing;
        if (playing && !was_playing) {
            printf("trainer: a finisher started, tick %ld: matched handler %08x, kind %d\n",
                   g_tick, PortFTMatched, PortFTMatched ? ft_kind_of(PortFTMatched) : -1);
            if (PortFTMatched && ft_kind_of(PortFTMatched) == FT_MERCY) {
                PortFTMatched = 0;      /* step one: nothing to tick yet */
            } else if (PortFTMatched) {
                ft_mark_done((int)PLAYER1MODEL, ft_kind_of(PortFTMatched));
                g_ft_success = 1;
            }
        }
        was_playing = playing;
    }
    if (getenv("UMK3_LOG_FT") && m) {
        static int last[6] = { -9, -9, -9, -9, -9, -9 };
        const FT_LIVE *L = ft_live();
        int now[6] = { L->d, L->lo, L->hi, L->now, L->window, m->kind };
        if (memcmp(now, last, sizeof now)) {
            memcpy(last, now, sizeof now);
            printf("trainer: tick %ld kind %d d %d range %d..%d in %d now %d window %d mercy %d\n",
                   g_tick, m->kind, L->d, L->lo, L->hi, L->in, L->now, L->window, L->mercy);
        }
    }
    if (getenv("UMK3_FT_FIRE") && m) {  /* t,t,...: an animality's two steps */
        const char *f = getenv("UMK3_FT_FIRE");
        for (; f && *f; f = strchr(f, ',') ? strchr(f, ',') + 1 : NULL)
            if (g_tick == atol(f) && !g_ft_success) {   /* as C does: the success counts */
                g_ft_success = ft_fire(m);
                printf("trainer: scripted one-button %s\n", g_ft_success ? "done" : "refused");
            }
    }
    if (GamePaused)
        return;
    /* a try that failed -- an attack in the window, the game's "no
     * fatality" (G+0x452, t_fatality_wait) -- back to the same FINISH HIM,
     * not on to another round or fight (Mary) */
    if (g_ft_saved == 1 && *(uint16_t *)((char *)G + 0x452) != 0 && !g_ft_success) {
        printf("trainer: the try failed (no fatality); the window again\n");
        ft_restart();
        return;
    }
    /* the MERCY given (t_do_mercy: G+0x45a 1): the fight goes on with his
     * bit of health back -- once it is under way again, the second FINISH
     * HIM, forced as the first, and that window kept (step two) */
    if (g_ft_saved == 1 && g_ft_mercy == 0 && *(uint16_t *)((char *)G + 0x45a) != 0) {
        printf("trainer: the mercy is given; step two, the animality\n");
        g_ft_mercy = 1;
        g_ft_mercy_wait = 0;
    }
    if (g_ft_mercy == 1 && g_ft_mercy_wait >= 0 && dbg_round_live() && !IsInFinishing
        && ++g_ft_mercy_wait > 45) {
        fight_key(2);
        g_ft_mercy_wait = -1;
    }
    if (g_ft_mercy == 1 && g_ft_mercy_wait < 0 && dbg_finishing()) {
        stop_him(Plyr);
        PortFTMatched = 0;
        g_ft_success = 0;
        if (st_trainer_save() == 0)
            g_ft_mercy = 2;
        printf("trainer: the animality's window %s\n", g_ft_mercy == 2 ? "kept" : "not kept");
    }
    if (PortFTWrong) {                  /* another finisher typed: not done */
        printf("trainer: finisher %d typed, not the chosen one; the window again\n",
               PortFTWrong - 1);
        PortFTWrong = 0;
        ft_restart();
        return;
    }
    /* the chosen finisher played to its end (death_blow_complete marks G+0x450
     * -1): a moment for it to be seen, then the trainer's menu (Mary) */
    if (g_ft_success && *(int16_t *)((char *)G + 0x450) == -1) {
        /* ...until its sign has shown: FATALITY, ANIMALITY, BABALITY or
         * FRIENDSHIP comes at the end of "X WINS" (t_bonus_count), some
         * 150 frames after the finisher -- leaving at 120 the trainer
         * never showed it. Two seconds of the sign, or 9 s at most. */
        extern long FatalityMessage, AnimalityMessage, BabalityMessage, FriendshipMessage;
        static int sign;
        int on = FatalityMessage || AnimalityMessage || BabalityMessage || FriendshipMessage;
        sign = on ? sign + 1 : 0;
        if (++g_ft_after > 540 || sign > 120) {
            sign = 0;
            printf("trainer: the finisher is over; back to the trainer's menu\n");
            g_ft_after = 0;
            g_ft_paused = 1;
            ft_leave();                 /* straight to its screen (Mary) */
        }
    }
    if (ft_edge(plat_key(PK_RULES) || pad_l3, &was_r))
        ft_restart();
    if (ft_edge(plat_key(PK_OUTFIT)
                || (g_pad.connected && (g_pad.buttons & (1u << PB_R3))), &was_t)) {
        int n;
        ft_moves_of((int)PLAYER1MODEL, &n);
        if (n > 0)
            PortFTMove = (PortFTMove + 1) % n;
    }
    if (ft_edge(plat_key(PK_COLOR) || (g_pad.connected && (g_pad.buttons & (1u << PB_SELECT))), &was_c)
        && PortFTOneButton && dbg_finishing())
        printf("trainer: one-button %s\n", (g_ft_success = ft_fire(m)) ? "done" : "refused (distance or condition)");
    was_fin = IsInFinishing != 0;
}

/* The trainer's keys as one line with the buttons' pictures, the pad's when
 * a pad is what is being used, else the keyboard's (PortPagesLine's way) */
static int g_ft_pad;                    /* what was used last: the pad or the keys */
void PortFTHintLine(char *out, int n)
{
    int pad_used = g_ft_pad;
    char r[160], t[160], c[160];
    int es = Language[0] == 'E' && Language[1] == 'S';
    int k;

    if (g_pad.connected && (g_pad.buttons || g_pad.up || g_pad.down || g_pad.left
                            || g_pad.right))
        pad_used = 1;
    for (k = PK_UP; k <= PK_RUN; k++)
        if (plat_key(k))
            pad_used = 0;
    if (plat_key(PK_SPECIAL) || plat_key(PK_RULES) || plat_key(PK_OUTFIT) || plat_key(PK_COLOR))
        pad_used = 0;
    if (!g_pad.connected && !g_pad2.connected)
        pad_used = 0;
    g_ft_pad = pad_used;
    /* the pad's buttons in the icons the player chose (pad_icons=,
     * BUTTON ICONS), or the keyboard's keys as bound (Mary) */
    if (pad_used) {
        const PLAT_PAD *p = g_pad.connected ? &g_pad : &g_pad2;
        int kind = plat_pad_glyph_kind(p == &g_pad2, p->kind);
        plat_pad_glyph(kind, PB_L3, r, sizeof r);
        plat_pad_glyph(kind, PB_R3, t, sizeof t);    /* NEXT FINISHER (Mary) */
        plat_pad_glyph(kind, PB_SELECT, c, sizeof c);    /* ONE BUTTON: L2 runs (Mary) */
    } else {
        plat_key_glyph(PK_RULES, r, sizeof r);
        plat_key_glyph(PK_OUTFIT, t, sizeof t);
        plat_key_glyph(PK_COLOR, c, sizeof c);
    }
    snprintf(out, n, "%s %s     %s %s%s%s%s",
             r, es ? "REINICIAR" : "RESTART", t, es ? "SIGUIENTE REMATE" : "NEXT FINISHER",
             PortFTOneButton ? "     " : "", PortFTOneButton ? c : "",
             PortFTOneButton ? (es ? " UN BOT\xd3N" : " ONE BUTTON") : "");
}

/* DISPLAY INPUT, as pressed (Mary: "show what you press, invent
 * nothing"): the pad's own buttons, or the keys, and the directions,
 * before anything is made of them -- the five-button layout turns S and a
 * direction into another button for the engine (GetArcadeJoyBits), and the
 * engine's word showed buttons nobody pressed. One line a press, newest on
 * top, with how many frames it was held. GameCode.c draws them. */
#define FT_RAW 16
static struct {
    int dirs;                           /* 1 up 2 down 4 left 8 right */
    unsigned held;                      /* what made the line (to count it) */
    int n, frames;
    char file[8][96];                   /* the buttons' pictures */
} g_raw[FT_RAW];
static unsigned g_raw_now;
static const int k_raw_keys[] = { PK_HP, PK_LP, PK_BL, PK_HK, PK_LK, PK_RUN, PK_SPECIAL,
                                  PK_5_P, PK_5_B, PK_5_K, PK_5_R };

static int raw_file(const char *tok, char *out, int n)
{
    const char *a = strchr(tok, 1), *z = a ? strchr(a + 1, 1) : NULL;
    if (!z)
        return 0;
    snprintf(out, n, "glyphs/%.*s.png", (int)(z - a - 1), a + 1);
    return 1;
}

static void ft_raw_input(void)
{
    static unsigned was;
    unsigned now = 0, fresh;
    int dirs = 0, i, k;
    int kind = g_pad.connected ? plat_pad_glyph_kind(0, g_pad.kind) : 0;

    if (g_pad.connected) {
        dirs |= g_pad.up | g_pad.down << 1 | g_pad.left << 2 | g_pad.right << 3;
        now |= (g_pad.buttons & ~((1u << PB_START) | (1u << PB_HOME))) << 4;
    }
    dirs |= plat_key(PK_UP) | plat_key(PK_DOWN) << 1 | plat_key(PK_LEFT) << 2
            | plat_key(PK_RIGHT) << 3;
    for (k = 0; k < (int)(sizeof k_raw_keys / sizeof k_raw_keys[0]); k++)
        if (plat_key(k_raw_keys[k]))
            now |= 1u << (20 + k);
    now |= (unsigned)dirs;
    g_raw_now = now;
    fresh = now & ~was;
    if (fresh) {
        for (i = FT_RAW - 1; i > 0; i--)
            g_raw[i] = g_raw[i - 1];
        memset(&g_raw[0], 0, sizeof g_raw[0]);
        g_raw[0].dirs = dirs;
        g_raw[0].held = now;
        g_raw[0].frames = 1;
        for (k = 0; k < PB_COUNT && g_raw[0].n < 8; k++)
            if (now >> (4 + k) & 1) {
                char tok[160];
                plat_pad_glyph(kind, k, tok, sizeof tok);
                if (raw_file(tok, g_raw[0].file[g_raw[0].n], 96))
                    g_raw[0].n++;
            }
        for (k = 0; k < (int)(sizeof k_raw_keys / sizeof k_raw_keys[0]) && g_raw[0].n < 8; k++)
            if (now >> (20 + k) & 1) {
                char tok[160];
                plat_key_glyph(k_raw_keys[k], tok, sizeof tok);
                if (raw_file(tok, g_raw[0].file[g_raw[0].n], 96))
                    g_raw[0].n++;
            }
        if (g_raw_n < FT_RAW)
            g_raw_n++;
    } else if (now && g_raw_n && g_raw[0].frames < 99 && (now & g_raw[0].held))
        g_raw[0].frames++;
    was = now;
}

int PortFTRawLines(void) { return g_raw_n; }

/* the same for Godot: bits 0..3 up down left right, 4.. the pad's buttons, 20..
 * the keys; i -1 what is held now */
int PortFTRawHeld(int i, int *frames)
{
    if (i < 0)
        return (int)g_raw_now;
    if (i >= g_raw_n)
        return 0;
    *frames = g_raw[i].frames;
    return (int)g_raw[i].held;
}

int PortFTRawPicture(int bit, char *out, int n)
{
    char tok[160];

    if (bit >= 4 && bit < 4 + PB_COUNT)
        plat_pad_glyph(g_pad.connected ? plat_pad_glyph_kind(0, g_pad.kind) : 0, bit - 4, tok, sizeof tok);
    else if (bit >= 20 && bit < 20 + (int)(sizeof k_raw_keys / sizeof k_raw_keys[0]))
        plat_key_glyph(k_raw_keys[bit - 20], tok, sizeof tok);
    else
        return 0;
    return raw_file(tok, out, n);
}

/* the trainer's keys (PortFTHintLine): 0 again, 1 the next finisher, 2 one button */
int PortFTKeyPicture(int k, char *out, int n)
{
    static const int pb[3] = { PB_L3, PB_R3, PB_SELECT }, pk[3] = { PK_RULES, PK_OUTFIT, PK_COLOR };
    char tok[160];

    if (g_ft_pad) {
        const PLAT_PAD *p = g_pad.connected ? &g_pad : &g_pad2;
        plat_pad_glyph(plat_pad_glyph_kind(p == &g_pad2, p->kind), pb[k], tok, sizeof tok);
    } else
        plat_key_glyph(pk[k], tok, sizeof tok);
    return raw_file(tok, out, n);
}

/* VERSUS (godot/select.gd): which pad each player holds, for the fights to
 * come and not for the settings. 96 and 97 a player's: 0 as the settings have it,
 * 1 the keyboard, 0x10 + n the XInput pad n, else a pad's vendor << 16 | product.
 * 98 both as the settings have them. 99: 1 player two plays with player one's keys.
 * 100 who player two is: 0 a person, 1..10 the CPU and its level. 101.. the
 * duel's rules (debug_menu.c vs_rules_put). */
extern int PortVsCpu, PortVsCpuLevel;   /* GameCode.c */
int  vs_rules_get(int k);
void vs_rules_put(int k, int v);
void set_menu_put_key(const char *k, const char *v);   /* settings_menu.c */

void godot_pads_set(int k, int v)
{
    char w[32];
    int s;

    if (k == 100) {                     /* kept as the old select keeps it (FrontEnd.c vs_cpu_save) */
        PortVsCpu = v > 0;
        if (v > 0 && v <= 10)
            PortVsCpuLevel = v;
        snprintf(w, sizeof w, "%d", PortVsCpuLevel);
        set_menu_put_key("vs_p2", PortVsCpu ? "cpu" : "human");
        set_menu_put_key("vs_cpu_level", w);
        printf("versus: player two is %s (level %d)\n", PortVsCpu ? "the CPU" : "a person", PortVsCpuLevel);
    }
    if (k > 100)
        vs_rules_put(k - 101, v);
    if (k == 99)
        g_keys_swapped = v;
    if (k == 98) {
        g_keys_swapped = 0;
        plat_pad_select(g_cfg_pad[0]);
        plat_pad2_select(g_cfg_pad[1]);
    }
    if (k != 96 && k != 97)
        return;
    s = k - 96;
    if (v == 0)
        snprintf(w, sizeof w, "%s", g_cfg_pad[s]);
    else if (v == 1)
        snprintf(w, sizeof w, "keyboard");
    else if (v >= 0x10 && v < 0x14)
        snprintf(w, sizeof w, "xinput%d", v - 0x10);
    else
        snprintf(w, sizeof w, "%04x:%04x", (unsigned)v >> 16, v & 0xffff);
    printf("versus: player %d holds %s\n", s + 1, w);
    if (s)
        plat_pad2_select(w);
    else
        plat_pad_select(w);
}

int godot_pads_get(int k)
{
    return k == 99 ? g_keys_swapped : k == 100 ? (PortVsCpu ? PortVsCpuLevel : -PortVsCpuLevel)
         : k > 100 ? vs_rules_get(k - 101) : 0;
}

const char *PortFTRawLine(int i, int *dirs, int *frames, int *n)
{
    if (i < 0 || i >= g_raw_n)
        return NULL;
    *dirs = g_raw[i].dirs;
    *frames = g_raw[i].frames;
    *n = g_raw[i].n;
    return g_raw[i].file[0];
}

/* the rows of the newer modes: TAG TEAM, SIMUL, SURVIVAL; never online */
int dbg_mode_can(int what)
{
    extern int PortTag, PortSimul;

    if (CurrentTask != 6 || GameMode == 1 || !dbg_round_live())
        return 0;
    switch (what) {
    case DBG_M_TAG1: case DBG_M_TAG2: case DBG_M_MATE_OUT: return PortTag && !PortSimul;
    case DBG_M_TEAMS_FULL: return PortTag;
    case DBG_M_STREAK:     return GameMode == 4;
    }
    return 1;                           /* DBG_M_HEAL */
}

static void debug_mode(int what)
{
    extern umk3_long SurvivalStage, survivalWinStreak;
    extern int PortDbgTag[2];
    void tag_dbg_full(void), tag_dbg_out(int side);

    if (!dbg_mode_can(what))
        return;
    printf("debug: mode row %d\n", what);
    switch (what) {
    case DBG_M_TAG1: case DBG_M_TAG2:
        PortDbgTag[what - DBG_M_TAG1] = 180;    /* three seconds to be free */
        break;
    case DBG_M_MATE_OUT:
        tag_dbg_out(1);
        break;
    case DBG_M_STREAK:
        SurvivalStage += 5;
        survivalWinStreak += 5;
        break;
    case DBG_M_TEAMS_FULL:
        tag_dbg_full();
        Health[1] = 100;
        /* fall through */
    case DBG_M_HEAL:                    /* the engine's bar and the HUD's copy */
        *(unsigned int *)((char *)G + 0x368) = 0xa6;
        Health[0] = 100;
        break;
    }
}

static void debug_request(const struct dbg_request *rq)
{
    /* a screen opened from the menus gives a run nothing */
    if (rq->what != DBG_SAVE_STATE && !(rq->what == DBG_SCREEN && CurrentTask != 6))
        PortDbgTainted = 1;
    switch (rq->what) {
    case DBG_SAVE_STATE:
        state_save(rq->a);
        break;
    case DBG_LOAD_STATE:
        state_load(rq->a);
        break;
    case DBG_FINISHER:
        if (!dbg_finishing())
            break;
        printf("debug: finisher %d (DoASpecial 0x%x), G+0x45c %d G+0x450 %d\n",
               rq->a, 0xd + rq->a, *(short *)((char *)G + 0x45c),
               *(short *)((char *)G + 0x450));
        /* Forced the moment FINISH HIM comes up, the loser can still be
         * running from before the KO, and the run went on into the
         * finisher (Mary: Sonya slid towards Reptile). A player cannot
         * type a finisher that fast. Stop them first, with the game's
         * own stop_him (0x55c20: stop_me_player on the opponent, which
         * zeroes the x velocity), then the finisher. Port, debug only. */
        stop_him(Plyr);
        DoASpecial(Plyr, 0xd + (unsigned int)rq->a);
        break;
    case DBG_FIGHT:
        g_fight_p1 = rq->a;
        g_fight_p2 = rq->b;
        g_fight_stage = rq->c;
        printf("debug: fight %s vs %s, stage %d\n",
               char_name(rq->a), char_name(rq->b), rq->c);
        /* Started by the --fight code once the front end has been up for
         * half a second -- so a pick made while loading just waits. */
        if (CurrentTask == 6)
            leave_fight(0);
        break;
    case DBG_SCREEN:
        if (rq->a == DBG_SCREEN_LAN || rq->a == 51) {   /* the menu's row: from the menus only */
            void PortLanOpen(void), PortOnlineOpenLobbies(void);
            if (CurrentTask == 3) {
                if (rq->a == 51)
                    PortOnlineOpenLobbies();
                else
                    PortLanOpen();
            }
            break;
        }
        jump_screen(rq->a);
        break;
    case DBG_FIGHT_KEY:
        fight_key(rq->a);
        break;
    case DBG_MODE:
        debug_mode(rq->a);
        break;
    case DBG_BOSS:
        /* PopulateTower puts Motaro at rung Destiny + 6 and Shao Kahn at
         * Destiny + 7; QuitAsWin moves Stage up one on a win. In a fight:
         * the rung below the boss, then win, and the game climbs to it by
         * its own path. Elsewhere: that rung, and the tower again. */
        if (!dbg_in_arcade())
            break;
        g_dbg_saved.keep = 1;           /* the climb is the point */
        if (CurrentTask == 6) {
            Stage = Destiny + (rq->a == 24 ? 6 : 7) - 1;
            if (dbg_round_live())
                fight_key(2);
        } else {
            Stage = Destiny + (rq->a == 24 ? 6 : 7);
            if (CurrentTask == 3)
                jump_screen(28);
        }
        printf("debug: arcade, next fight %s (rung %d)\n",
               rq->a == 24 ? "Motaro" : "Shao Kahn", Stage);
        break;
    }
}

/* The largest 3:2 rectangle centred in the window: the game is drawn for a
 * 480x320 screen, so a fullscreen 16:9 monitor gets bars, not a stretch. */
static void fit_view(int ww, int wh, int *vx, int *vy, int *vw, int *vh)
{
    if ((long)ww * g_virt_h > (long)wh * g_virt_w) {
        *vh = wh;
        *vw = (int)((long)wh * g_virt_w / g_virt_h);
    } else {
        *vw = ww;
        *vh = (int)((long)ww * g_virt_h / g_virt_w);
    }
    *vx = (ww - *vw) / 2;
    *vy = (wh - *vh) / 2;
}

/* Input lag: a port's own, nothing of this is in the binary.
 *
 * With vsync the swap returns at the screen's refresh. Reading the keys
 * right then and drawing at once leaves the finished frame waiting most of
 * a refresh for the next one, and the keys it shows are that old. Instead
 * wait here until just before the refresh -- the screen's period less the
 * longest a frame has lately taken to tick and draw, less a margin -- and
 * only then read the keys, tick and draw. The press reaches the screen in
 * about the time the frame takes to make, not a whole refresh later.
 * Without vsync the swap does not wait, the period measured is about the
 * work itself, and this never sleeps. UMK3_FRAME_DELAY=0 turns it off. */
static double g_pace_vbl = -1.0, g_pace_gap, g_pace_work = 0.004;
static double g_pace_start;
static double g_pace_cpu;               /* this frame's work before the swap */

/* Only on a screen of about 60 Hz. A faster one already shows a tick within
 * a few ms of making it: the loop spins, reading the keys, until the tick is
 * due, and the next refresh is close. */
static void pace_frame(void)
{
    static int off = -1, hz, screen_hz = -1, forced;
    static double next_look;
    double now = plat_time(), period;

    if (off < 0) {
        off = getenv("UMK3_FRAME_DELAY") && atoi(getenv("UMK3_FRAME_DELAY")) == 0;
        forced = getenv("UMK3_PACE_HZ") ? atoi(getenv("UMK3_PACE_HZ")) : 0;   /* for tests */
    }
    /* The screen's refresh, looked at twice a second: the window can be
     * moved to another monitor (a 60 Hz one beside a 180 Hz main ran at 20
     * frames a second with the main's interval, Mary). */
    if (now >= next_look) {
        int s = forced ? forced : plat_refresh_hz();
        next_look = now + 0.5;
        if (s != screen_hz) {
            screen_hz = s;
            hz = s;
            rgl_swap_interval = 1;
            /* Vulkan and Direct3D 12 on a 120/180/240 Hz screen: each frame
             * stays up 2/3/4 refreshes (rgl_swap_interval), and the screen is
             * paced as one of 60 Hz. Presented once per tick at one refresh, a
             * frame that ended near a refresh now and then waited one more:
             * 22 ms, then 11, several times a second (Mary, 180 Hz). */
            if (rgl_renderer != RGL_OPENGL && hz >= 100) {
                int n = (hz + 30) / 60;
                if (n <= 4 && hz >= n * 60 - 3 * n && hz <= n * 60 + 3 * n) {
                    rgl_swap_interval = n;
                    hz /= n;
                }
            }
            g_pace_vbl = -1.0;          /* the gap measured anew */
            if (getenv("UMK3_LOG_PACE"))
                printf("pace: screen now %d Hz, each frame %d refresh(es)\n", s,
                       rgl_swap_interval);
        }
    }
    period = (hz >= 50 && hz <= 65) ? 1.0 / hz : 0.0;
    {
        /* the frame's work: before the swap, and the swap's own (the GPU's
         * commands, the Present call with DLSS 5 in it: rgl_present_work_ms).
         * Counted from the CPU's part alone, the wait after the swap left
         * no room for the GPU's 5-13 ms with RTX or DLSS 5, a refresh was
         * missed, the margin grew 1 ms and shrank again: a 33 ms frame every
         * second or so -- the "lag" (Mary, 2026-11-22) */
        double w = g_pace_cpu + rgl_present_work_ms * 1e-3;
        if (w > 0.014)                  /* a load, not a frame: do not wait for long */
            w = 0.014;
        /* the longest lately: up at once, down over a second or so */
        g_pace_work = w > g_pace_work ? w : g_pace_work * 0.98 + w * 0.02;
    }
    if (g_pace_vbl >= 0.0) {
        double d = now - g_pace_vbl;
        g_pace_gap = g_pace_gap * 0.95 + d * 0.05;
        if (period > 0.0 && d > period * 1.5 && d < 0.1) {
            /* a refresh missed: the wait was too long, keep more margin */
            g_pace_work += 0.001;
            if (g_pace_work > 0.014)
                g_pace_work = 0.014;
        }
    }
    g_pace_vbl = now;
    if (getenv("UMK3_LOG_PACE")) {      /* UMK3_LOG_PACE=1: once a second */
        static int n, late;
        static double prev = -1.0;
        /* a swap over 20 ms after the last: a frame the screen held twice */
        if (prev >= 0.0 && now - prev > 0.020)
            late++;
        prev = now;
        if (++n % 60 == 0)
            printf("pace: %d late, screen %d Hz, between swaps %.2f ms, frame work %.2f ms, wait %.2f ms\n",
                   late, hz * rgl_swap_interval, g_pace_gap * 1e3, g_pace_work * 1e3,
                   off || !period ? 0.0
                                  : (period - g_pace_work - 0.003) * 1e3);
        if (n % 60 == 0)
            late = 0;
    }
    /* the swap waited for the refresh only if it took a while: with vsync
     * off it returns at once and there is nothing to wait for */
    if (!off && period > 0.0 && g_pace_gap > period * 0.8) {
        double wake = now + period - g_pace_work - 0.003;
        if (wake > now)
            plat_wait_until(wake);
    }
}

/* The frame's work starts here, once a tick is due: not the spin before. */
static void pace_work_start(void)
{
    g_pace_start = plat_time();
}

static void pace_work_end(void)
{
    double w = plat_time() - g_pace_start;

    g_pace_cpu = w;         /* pace_frame adds the swap's and keeps the estimate */
}

/* ------------------------------------------------- the settings menu's side
 *
 * Port, not in the binary: what settings_menu.c changes while the game
 * runs, and the startup code it shares. */
static char g_root[1100];
static int  g_frame_loaded;

/* The picture for the bars: marco= in umk3.ini, else marco.png beside the
 * exe; none, and the bars stay black. Once, when a fullscreen first needs
 * it. */
static void load_frame(void)
{
    if (g_frame_loaded)
        return;
    g_frame_loaded = 1;
    if (!dbg_frame_load(g_cfg_frame[0] ? g_cfg_frame : NULL)) {
        char p[1100];
        snprintf(p, sizeof p, "%s", g_root);
        if (strlen(p) > 3 && (strrchr(p, '\\') || strrchr(p, '/'))) {
            char *sl = strrchr(p, '\\') ? strrchr(p, '\\') : strrchr(p, '/');
            snprintf(sl + 1, sizeof p - (size_t)(sl + 1 - p), "marco.png");
            dbg_frame_load(p);
        }
    }
}

/* The surfaces from g_aspect and g_ui_k. Narrower than 3:2 keeps the width
 * and grows the height (4:3 at 480 wide is 480x360, the iPad's shape);
 * wider keeps the height (16:9 at 320 high is 568x320, the iPhone 5's).
 * Even sizes. */
static void setup_surfaces(void)
{
    extern int PortIPad, PortIPadTall, PortWideMenus;

    PortIPadTall = 0;
    PortWideMenus = 0;
    if (g_aspect <= 1.5f) {
        /* 4:3: the iPad build's menus */
        PortIPadTall = g_aspect > 1.32f && g_aspect < 1.35f;
        g_fight_w = (int)(VIRT_W * g_ui_k);
        g_fight_h = ((int)(g_fight_w / g_aspect + 0.5f)) & ~1;
    } else {
        g_fight_h = (int)(VIRT_H * g_ui_k);
        g_fight_w = ((int)(g_fight_h * g_aspect + 0.5f)) & ~1;
        /* the menus wide too, their buttons out to the corners (FE_X) */
        PortWideMenus = 1;
    }
    g_menu_w = g_fight_w;
    g_menu_h = g_fight_h;
    /* the iPad build's layout: interface size IPAD, and always on 4:3 */
    PortIPad = g_ui_k > 1.5f || PortIPadTall;
}

/* The render buffers again for the antialiasing and 3D resolution the menu
 * set: made if there were none, dropped when both are off, and remade at
 * the next clear_frame. */
static void render_reconfig(void)
{
    if (g_cfg_rw <= 0 && g_cfg_aa <= 0) {
        if (g_rs_on && g_rs_bind_fb)
            g_rs_bind_fb(RS_FRAMEBUFFER, 0);
        g_rs_on = 0;
        return;
    }
    if (!g_rs_gen_fb) {
        render_init();
        g_rs_w = 0;
        return;
    }
    g_rs_samples = 0;
    if (g_cfg_aa > 0 && g_rs_storage_ms) {
        GLint max = 0;
        glGetIntegerv(RS_MAX_SAMPLES, &max);
        g_rs_samples = g_cfg_aa < max ? g_cfg_aa : max;
        if (g_rs_samples < 2)
            g_rs_samples = 0;
    }
    g_rs_on = 1;
    g_rs_w = 0;                         /* remade at the next clear_frame */
}

void port_gfx_get(struct port_gfx *g)
{
    extern int PortTextureQuality;

    g->mode = g_cfg_full ? 2 : g_cfg_borderless ? 1 : 0;
    g->w = g_cfg_w;
    g->h = g_cfg_h;
    g->rw = g_cfg_rw;
    g->rh = g_cfg_rh;
    g->aa = g_cfg_aa;
    g->texq = PortTextureQuality;
    g->ui = g_ui_k > 1.5f;
    g->hidectl = PortHideControls;
    snprintf(g->aspect, sizeof g->aspect, "%s", g_cfg_aspect);
    g->monitor = plat_monitor();
}

void port_gfx_set(const struct port_gfx *g, int display)
{
    extern int PortTextureQuality;
    extern void *ButtonsTPage;
    void *limeLoadTexture(const char *path, int a, int b);
    void  SetupFEScale(void);
    float k = g->ui ? 2.0f : 1.0f;

    if (display) {
        g_cfg_full = g->mode == 2;
        g_cfg_borderless = g->mode == 1;
        g_cfg_w = g->w;
        g_cfg_h = g->h;
        plat_monitor_select(g->monitor);
        plat_display(g->mode, g->w, g->h);
        if (g->mode)
            load_frame();
    }
    if (g->aa != g_cfg_aa || g->rw != g_cfg_rw || g->rh != g_cfg_rh) {
        g_cfg_aa = g->aa;
        g_cfg_rw = g->rw;
        g_cfg_rh = g->rh;
        render_reconfig();
    }
    int   texq_was = PortTextureQuality;

    if ((g->texq >= 1) != (PortTextureQuality >= 1) && ButtonsTPage) {
        /* the HUD buttons' sheet, loaded at boot for the quality then:
         * drawSingleButton picks its cell by PortTextureQuality */
        PortTextureQuality = g->texq;
        ButtonsTPage = limeLoadTexture(g->texq >= 1 ? "BUTTONS_TPAGE_IPAD.PNG"
                                                    : "BUTTONS_TPAGE.PNG", 0, 0);
    }
    PortTextureQuality = g->texq;
    PortHideControls = g->hidectl;
    if (strcmp(g->aspect, g_cfg_aspect) != 0 || k != g_ui_k) {
        /* the on-screen controls are laid out in the surface's pixels:
         * InitAllGameData again for the new one (ButtonsPos4/5/6, the two
         * players', ButtonSize, which DrawControls reads every frame), and
         * the player's own layouts moved onto it */
        extern char CustomButtonsPos4[0x78], CustomButtonsPos5[0x78],
                    CustomButtonsPos6[0x78];
        extern int limeScreenWidth, limeScreenHeight;
        void InitAllGameData(void);
        void Write_PresetButtonData(void);
        void PortRemapButtons(char *layout, long ow, long oh, long nw, long nh);
        char keep[3][0x78];
        long ow = limeScreenWidth, oh = limeScreenHeight;

        memcpy(keep[0], CustomButtonsPos4, 0x78);
        memcpy(keep[1], CustomButtonsPos5, 0x78);
        memcpy(keep[2], CustomButtonsPos6, 0x78);
        snprintf(g_cfg_aspect, sizeof g_cfg_aspect, "%s", g->aspect);
        g_aspect = parse_aspect(g_cfg_aspect);
        g_ui_k = k;
        setup_surfaces();
        g_surface = -1;
        use_surface(CurrentTask == 6);
        SetupFEScale();
        /* InitAllGameData scales ButtonSize by itself (B = BW / 640 *
         * ButtonSize, then ButtonSize = B): from its __data value, 80, as
         * at boot, or the stick and buttons grow with every change */
        {
            extern float ButtonSize;
            ButtonSize = 80.0f;
        }
        InitAllGameData();
        PortRemapButtons(keep[0], ow, oh, limeScreenWidth, limeScreenHeight);
        PortRemapButtons(keep[1], ow, oh, limeScreenWidth, limeScreenHeight);
        PortRemapButtons(keep[2], ow, oh, limeScreenWidth, limeScreenHeight);
        memcpy(CustomButtonsPos4, keep[0], 0x78);
        memcpy(CustomButtonsPos5, keep[1], 0x78);
        memcpy(CustomButtonsPos6, keep[2], 0x78);
        Write_PresetButtonData();
    } else
        SetupFEScale();                 /* UseLOWAssets follows the quality */
    if (g->texq != texq_was) {
        /* every texture so far again, at the new quality (draw_gl.c) */
        extern umk3_long UseLOWAssets;
        void lime_textures_requality(int use_low);
        lime_textures_requality(UseLOWAssets != 0);
    }
    printf("settings: %s %dx%d render %dx%d aa %d tex %d aspect %s ui %d\n",
           g_cfg_full ? "fullscreen" : g_cfg_borderless ? "borderless" : "window",
           g_cfg_w, g_cfg_h, g_cfg_rw, g_cfg_rh, g_cfg_aa, PortTextureQuality,
           g_cfg_aspect, g->ui);
}

unsigned *port_pad_action(int player, int i)
{
    static unsigned none;

    if (i >= 0 && i < 7)
        return player ? &g_p2pad6[i] : &g_pad6[i];
    if (i >= 7 && i < 14)
        return player ? &g_p2pad5[i - 7] : &g_pad5[i - 7];
    if (i == 14)
        return player ? &g_p2pad_pause : &g_pad_pause;
    if (i == 15)
        return player ? &g_p2pad_moves : &g_pad_moves;
    if (i == 16)
        return player ? &g_p2pad_settings : &g_pad_settings;
    if (i == 17)
        return player ? &g_p2pad_rules : &g_pad_rules;
    if (i == 18)
        return player ? &g_p2pad_tag : &g_pad_tag;
    if (i == 19)
        return player ? &g_p2pad_assist : &g_pad_assist;
    none = 0;
    return &none;
}

const char *port_pad_device(int player) { return g_cfg_pad[player ? 1 : 0]; }

void port_pad_device_set(int player, const char *v)
{
    snprintf(g_cfg_pad[player ? 1 : 0], sizeof g_cfg_pad[0], "%s", v);
    if (player)
        plat_pad2_select(v);
    else
        plat_pad_select(v);
}

/* the CPU's difficulty for a fight: the debug menu's, else UMK3_CPU_DIFF
 * (scripted runs), else -1 the ladder's (GameCode.c Task_GameInit) */
int port_cpu_difficulty(void)
{
    int d = dbg_cpu_difficulty();

    if (d < 0 && getenv("UMK3_CPU_DIFF"))
        d = atoi(getenv("UMK3_CPU_DIFF"));
    return d < 0 ? -1 : d > 9 ? 9 : d;
}

int port_buttons(void)
{
    return Settings[4] == 5 ? 5 : 6;
}

int rb_active(void);                    /* rollback.c */

/* The settings menu's LAYOUT: at once, in a fight too (the game's pause menu
 * does the same); an online fight keeps the host's (rb_game_buttons). */
void port_buttons_set(int n)
{
    g_cfg_buttons = n;
    Settings[4] = n;
    if (!rb_active())
        Player1NumButtons = n;
}

const char *port_ini_path(void) { return g_ini_path; }

/* language= (port): "" follows the system. Changed from the settings menu,
 * it takes at once: `Language` as start_app sets it (English when the bundle
 * has no TOS_URL_ for it), then the game's text table loaded again as
 * Task_LoadGeneralData loads it. The old table stays allocated, since a
 * screen may still hold a string from it. */
void LoadTextData(const char *file);

const char *port_language(void) { return g_cfg_lang; }

int port_renderer(void) { return g_cfg_renderer >= 0 ? g_cfg_renderer : rgl_renderer; }
void port_renderer_set(int r) { g_cfg_renderer = r; }

void port_language_set(const char *code)
{
    char key[40], lang[16] = "";
    const char *file;
    int i;

    snprintf(g_cfg_lang, sizeof g_cfg_lang, "%s", code ? code : "");
    if (g_cfg_lang[0])
        snprintf(lang, sizeof lang, "%s", g_cfg_lang);
    else
        plat_language(lang, (int)sizeof lang);
    for (i = 0; lang[i]; i++)
        if (lang[i] >= 'a' && lang[i] <= 'z')
            lang[i] = (char)(lang[i] - 'a' + 'A');
    lang[2] = 0;
    snprintf(key, sizeof key, "TOS_URL_%s", lang);
    if (!lang[0] || limeGetPropertyString(key) == NULL)
        snprintf(lang, sizeof lang, "EN");
    snprintf(Language, 10, "%s", lang);
    snprintf(key, sizeof key, "LANGUAGE_TEXT_%s", Language);
    file = limeGetPropertyString(key);
    if (file)
        LoadTextData(file);
}

int main(int argc, char **argv)
{
    const char *root = (argc > 1 && argv[1][0] != '-') ? argv[1] : "res";
    const char *shot = getenv("UMK3_SHOT");
    int    shot_at = shot ? atoi(shot) : 0;
    int    log_tasks = getenv("UMK3_LOG_TASKS") != NULL;
    long   ticks = 0;
    int    focused = 1, was_down = 0, last_task = -1, last_fe = -1;
    double last, acc = 0.0;

    /* The tables' addresses, first of all: in the 64-bit build they are
     * written here (tools/logic_tables.py); a no-op in the 32-bit one. */
    umk3_logic_tables_fixup();
#ifdef UMK3_LOW32
    /* the 32-bit pointers of the runtime's static tables (tools/
     * low32_static.py), and the game's two heaps reserved below 4 GB before
     * anything else (the graphics driver) takes the room */
    umk3_globals_fixup();
    st_init();
    lime_low_init();
#endif

#ifdef UMK3_GODOT
    setvbuf(stdout, NULL, _IOFBF, 1 << 16);     /* emptied once a frame, as the session log */
#else
    setvbuf(stdout, NULL, _IONBF, 0);
#endif
    /* --list-pads: the pads attached, one "pad=value<TAB>name" a line, and
     * out -- the launcher's CONTROLS > GAMEPAD list comes from here */
    if (argc > 1 && strcmp(argv[1], "--list-pads") == 0) {
        plat_pad_list();
        return 0;
    }
    /* --list-monitors: the monitors, "index<TAB>name" a line (the launcher's
     * GRAPHICS > MONITOR) */
    if (argc > 1 && strcmp(argv[1], "--list-monitors") == 0) {
        plat_monitor_list();
        return 0;
    }
    /* --list-gpus / --list-audio: the launcher's GPU and SOUND OUTPUT */
    if (argc > 1 && strcmp(argv[1], "--list-gpus") == 0) {
        rgl_gpu_list();
        return 0;
    }
    if (argc > 1 && strcmp(argv[1], "--list-audio") == 0) {
        plat_audio_list();
        return 0;
    }
#ifdef _WIN32
    /* No argument: `res` beside the exe, wherever it was started from, so a
     * double-click in the game folder just works. */
    static char exe_res[MAX_PATH + 8];
    if (argc <= 1 || argv[1][0] == '-') {
        DWORD len = GetModuleFileNameA(NULL, exe_res, MAX_PATH);
        char *slash = (len > 0 && len < MAX_PATH) ? strrchr(exe_res, '\\') : NULL;
        if (slash) {
            slash[1] = 0;
            read_config(exe_res);
            strcpy(slash + 1, "res");
            root = exe_res;
        }
    }
    /* --dlss5-status: the launcher's VIDEO > DLSS 5 -- "dlss5<TAB>status
     * number<TAB>its name<TAB>dlss5= on" (neural_mod.h NEURAL_*), umk3.ini read */
    for (int a = 1; a < argc; a++)
        if (strcmp(argv[a], "--dlss5-status") == 0) {
            printf("dlss5\t%d\t%s\t%d\n",
                   neural_dlss5_status(rgl_dir, rgl_renderer == RGL_D3D12),
                   neural_status_name(neural_dlss5_status(rgl_dir, rgl_renderer == RGL_D3D12)),
                   neural_dlss5);
            fflush(stdout);
            return 0;
        }
    if (g_cfg_lang[0] && !getenv("UMK3_LANG")) {
        static char env[24];
        snprintf(env, sizeof env, "UMK3_LANG=%s", g_cfg_lang);
        _putenv(env);
    }
    /* The game reads only this folder. Say what to do instead of opening a
     * black window when it is missing or was set up without Info.plist. */
    {
        char probe[MAX_PATH + 32];
        FILE *f;
        _snprintf(probe, sizeof probe, "%s\\Info.plist", root);
        probe[sizeof probe - 1] = 0;
        f = fopen(probe, "rb");
        if (!f) {
            MessageBoxA(NULL,
                "No se encontro la carpeta res completa junto a umk3-game.exe.\n\n"
                "Abre UMK3-Launcher.exe, elige tu UMK3 .ipa y pulsa Compilar.\n\n"
                "The res folder beside umk3-game.exe is missing or incomplete.\n"
                "Open UMK3-Launcher.exe, choose your UMK3 .ipa and press Compilar.",
                "Ultimate Mortal Kombat 3", MB_OK | MB_ICONERROR);
            return 1;
        }
        fclose(f);
    }
    SetUnhandledExceptionFilter(on_crash);
    if (open_session_log())
        log_tasks = 1;
#elif !defined(__EMSCRIPTEN__)
    /* Linux: the same as on Windows -- `res` and umk3.ini beside the
     * executable, wherever it was started from. Without this the game read
     * `res` from the current folder and never read umk3.ini, so nothing the
     * launcher set (window, keys, language, renderer) reached it. */
    static char exe_res[4096 + 8];
    if (argc <= 1 || argv[1][0] == '-') {
        ssize_t len = readlink("/proc/self/exe", exe_res, 4096);
        char *slash;
        if (len > 0 && len < 4096) {
            exe_res[len] = 0;
            slash = strrchr(exe_res, '/');
            if (slash) {
                slash[1] = 0;
                read_config(exe_res);
                strcpy(slash + 1, "res");
                root = exe_res;
            }
        }
    }
    if (g_cfg_lang[0] && !getenv("UMK3_LANG"))
        setenv("UMK3_LANG", g_cfg_lang, 1);
    {
        char probe[4096 + 32];
        FILE *f;
        snprintf(probe, sizeof probe, "%s/Info.plist", root);
        f = fopen(probe, "rb");
        if (!f) {
            fprintf(stderr,
                "The res folder beside umk3-game is missing or incomplete (%s).\n"
                "Build the game first: ./UMK3-Launcher, or ./build-game.sh <your .ipa>.\n",
                root);
            return 1;
        }
        fclose(f);
    }
#endif
    if (getenv("UMK3_DEBUG_KEYS"))
        g_cfg_debug_keys = 1;
    if (getenv("UMK3_WINDOW")) {        /* WxH: a window of that size, over
                                         * umk3.ini (two games side by side,
                                         * to test ONLINE) */
        int w = 0, h = 0;
        if (sscanf(getenv("UMK3_WINDOW"), "%dx%d", &w, &h) == 2
            && w >= VIRT_W && h >= VIRT_H) {
            g_cfg_w = w;
            g_cfg_h = h;
            g_cfg_full = 0;
            g_cfg_borderless = 0;
        }
    }
    if (getenv("UMK3_SKIP_INTRO"))
        g_cfg_skip_intro = 1;
    if (getenv("UMK3_HIDE_CONTROLS"))   /* 0 1, over hide_controls= */
        PortHideControls = atoi(getenv("UMK3_HIDE_CONTROLS")) != 0;
    if (getenv("UMK3_ASPECT")) {        /* 4:3 16:9 21:9, over aspect= */
        g_aspect = parse_aspect(getenv("UMK3_ASPECT"));
        snprintf(g_cfg_aspect, sizeof g_cfg_aspect, "%s", getenv("UMK3_ASPECT"));
    }
    if (getenv("UMK3_UI"))              /* 0 1, over ui_size= */
        g_ui_k = atoi(getenv("UMK3_UI")) ? 2.0f : 1.0f;
    if (getenv("UMK3_TEXQ")) {          /* 0 1 2, over texture_quality= */
        extern int PortTextureQuality;
        PortTextureQuality = atoi(getenv("UMK3_TEXQ"));
    }
    if (getenv("UMK3_PAD"))             /* over umk3.ini's pad= */
        plat_pad_select(getenv("UMK3_PAD"));
    if (getenv("UMK3_BUTTONS"))         /* 5 or 6, over umk3.ini's buttons= */
        g_cfg_buttons = atoi(getenv("UMK3_BUTTONS"));
    g_keys_off = shot_at != 0;
    if (getenv("UMK3_SCREEN"))
        g_screen_jump = parse_screen(getenv("UMK3_SCREEN"));
    parse_taps(getenv("UMK3_TAPS"));
    palette_load();
    {
        int i;
        for (i = 1; i < argc; i++)
            if (strcmp(argv[i], "--fight") == 0 && i + 2 < argc) {
                parse_fight(argv[i + 1], argv[i + 2],
                            i + 3 < argc ? argv[i + 3] : NULL);
                break;
            }
        for (i = 1; i + 1 < argc; i++)
            if (strcmp(argv[i], "--screen") == 0)
                g_screen_jump = parse_screen(argv[i + 1]);
        /* --replay <file>: straight into the recorded fight, as --fight
         * goes; Task_GameInit puts the rest of its setup back */
        for (i = 1; i + 1 < argc; i++)
            if (strcmp(argv[i], "--replay") == 0) {
                int32_t c1, c2, lv;

                rb_replay_open(argv[i + 1]);
                if (rb_replay_peek(&c1, &c2, &lv) && c1 >= 0 && c1 < 27
                    && c2 >= 0 && c2 < 27) {
                    g_fight_p1 = c1;
                    g_fight_p2 = c2;
                    g_fight_stage = lv >= 0 && lv <= 15 ? lv : 0;
                } else {
                    fprintf(stderr, "--replay: %s is not a replay inside the "
                            "game's folder\n", argv[i + 1]);
                    rb_replay_open("");
                }
                break;
            }
        /* UMK3_FT="p1,p2,stage,finisher": the FATALITY TRAINER's fight
         * started by script (the fighters by name or number) */
        if (getenv("UMK3_FT")) {
            char buf[128], *q[4] = { 0 };
            int k = 0;
            snprintf(buf, sizeof buf, "%s", getenv("UMK3_FT"));
            q[0] = strtok(buf, ",");
            while (q[k] && k < 3)
                q[++k] = strtok(NULL, ",");
            if (q[0] && q[1]) {
                PortFTP1 = fighter_id(q[0]);
                PortFTP2 = fighter_id(q[1]);
                PortFTStage = q[2] ? atoi(q[2]) : 0;
                PortFTMove = q[3] ? atoi(q[3]) : 0;
                PortFT = PortFTGo = PortFTP1 >= 0 && PortFTP2 >= 0;
            }
        }
        if (g_fight_p1 < 0 && getenv("UMK3_FIGHT")) {
            char buf[128], *a, *b, *c;
            snprintf(buf, sizeof buf, "%s", getenv("UMK3_FIGHT"));
            a = buf;
            b = strchr(a, ',');
            if (b) {
                *b++ = 0;
                c = strchr(b, ',');
                if (c)
                    *c++ = 0;
                parse_fight(a, b, c);
            }
        }
    }

    /* --make-colors: colours 3..6 written out as pictures (palettes.c,
     * draw_gl.c port_pal_make_files) -- the launcher runs it after a build; no window */
    for (int a = 1; a < argc; a++)
        if (strcmp(argv[a], "--make-colors") == 0) {
            int port_pal_make_files(void);
            lime_platform_set_asset_root(root);
            port_pal_make_files();
            printf("colours: %d profile pictures written\n", prof_make_files());
            return 0;
        }
#ifdef UMK3_GODOT
    /* the same in Godot, where nothing is built: once a game folder, on its
     * first start (the .ipa's screen waits, godot/main.gd) */
    {
        char mark[1200];
        FILE *f;

        snprintf(mark, sizeof mark, "%s/.colours", root);
        if ((f = fopen(mark, "r")) == NULL) {
            int port_pal_make_files(void);
            lime_platform_set_asset_root(root);
            port_pal_make_files();
            printf("colours: %d profile pictures written\n", prof_make_files());
            f = fopen(mark, "w");
        }
        if (f)
            fclose(f);
    }
#endif
    plat_open_borderless = g_cfg_borderless && !g_cfg_full;
    if (!plat_open("Ultimate Mortal Kombat 3", g_cfg_w, g_cfg_h)) {
        fprintf(stderr, "could not open a window\n");
        return 1;
    }
    /* --compile-shaders: the launcher's PLAY > COMPILE SHADERS. Opening the
     * renderer made every pipeline of its list (render/rgl.h); closing it
     * keeps them on disk for the game. */
    for (int a = 1; a < argc; a++)
        if (strcmp(argv[a], "--compile-shaders") == 0) {
            printf("shaders: compiled for %s\n", rgl_label(rgl_renderer));
            plat_close();
            return 0;
        }
    render_init();
    plat_ask_hook = render_ask_hook;
    snprintf(g_root, sizeof g_root, "%s", root);
    set_menu_key = game_key;
    if (g_cfg_full || g_cfg_borderless) {
        if (g_cfg_full)
            plat_fullscreen_exclusive();
        else
            plat_fullscreen();
        load_frame();
    }
    lime_platform_set_asset_root(root);
    {
        /* the sheets the last boot took long over, read on threads now
         * (draw_gl.c); umk3-preload.txt beside the game */
        void lime_tex_prefetch_start(const char *dir);
        lime_tex_prefetch_start(rgl_dir);
    }
    mods_apply_data();                  /* the mods' numbers (mods.c) */
    setup_surfaces();
    use_surface(0);

    start_app();
    /* the player's profile: made, with this installation's id, the first
     * time (profiles.c, port) */
    prof_load(g_ini_path, Language[0] == 'E' && Language[1] == 'S' ? "JUGADOR" : "PLAYER");
    mayhem_set_dir(g_ini_path);         /* the leaderboards' files (gamecode_stubs.c) */
    /* Before GameCodeInit: the front end and the fight engine have to share
     * one G, H, MKEventQueue and RoundParam -- the storage the fight's tables
     * point into -- before anything is written through them. */
    fight_runtime_init();
    /* Level_Info's scene and layer names are iOS addresses until this runs
     * (tools/level_info.py); GameInit_LoadABit reads them at steps 27-29. */
    umk3_relocate_level_info();
    GameCodeInit();
    /* Port, not in the binary: in a fight PlayerAutoSmoothAnims draws each
     * fighter's pose AnimSmoothWindowSize ticks late (2 at 0x171368) while
     * positions, hits, blood and sound are immediate -- felt as input delay,
     * and seen as the victim reacting before the blow lands. 0 draws the
     * current frame (a hard cut every tick). The front end and the intro
     * borrow their own window (40, 20) around each call and put this back. */
    {
        extern umk3_long AnimSmoothWindowSize;
        AnimSmoothWindowSize = 0;
    }

    {   /* port: what a report needs (port_report_context), in the log too */
        const char *r = (const char *)glGetString(GL_RENDERER);
        const char *v = (const char *)glGetString(GL_VERSION);
        static char ctx[1024];

        snprintf(g_gpu, sizeof g_gpu, "%s / %s", r ? r : "?", v ? v : "?");
        port_report_context(ctx, sizeof ctx);
        printf("%s", ctx);
    }

    last = plat_time();
    while (plat_poll() && !g_quit_now) {
        int mx, my, down, ww, wh, vx, vy, vw, vh;

        /* The window's focus is the app's foreground; see runtime/lime_app.c. */
        {
            /* port: no pause on a focus loss (Mary). The game keeps running
             * behind another window -- an online opponent's game waits for
             * this one, and a window in the background is not an iPhone
             * going to the background. The keys still let go when the
             * focus goes (win32_gl.c). */
            int f = 1;
            (void)plat_focused;
            if (f != focused) {
                focused = f;
                if (f) {
                    lime_app_become_active();
                    last = plat_time();
                    acc = 0.0;
                } else {
                    lime_app_resign_active();
                }
            }
            if (!f) {
                plat_swap();
                continue;
            }
        }

        {
            /* A frame that took one tick's time, give or take 2 ms, counts
             * as exactly one tick: on a 60 Hz screen the clock and the
             * refresh would otherwise drift apart and now and then run two
             * ticks in one frame and none in the next -- a press that
             * waits a whole frame to show. */
            double now = plat_time(), dt = now - last;
            if (dt > 1.0 / 60.0 - 0.002 && dt < 1.0 / 60.0 + 0.002)
                dt = 1.0 / 60.0;
            acc += dt * fight_speed();  /* the debug menu's FIGHT SPEED */
            last = now;
        }
        if (acc > 0.25)
            acc = 0.25;
        /* The menus (anything but a fight) never catch up more than two
         * ticks in one frame (Mary 2026-12-05: the ONLINE screen's MY RECORD
         * fell to 4 FPS and faded in for seconds). A menu tick that costs
         * more than its 16 ms -- the ONLINE pages draw hundreds of texts,
         * and DLSS 5 adds its own time to every frame -- made the next frame
         * catch up more ticks, each drawn and thrown away, up to 15 a frame.
         * A menu has nothing to keep in step with the clock: it runs a
         * little slower instead. Fights and replays keep every tick. */
        if (CurrentTask != 6 && acc > 2.0 / 60.0)
            acc = 2.0 / 60.0;
        if (acc < 1.0 / 60.0)
            continue;
        pace_work_start();

        use_surface(CurrentTask == 6);
        plat_size(&ww, &wh);
        fit_view(ww, wh, &vx, &vy, &vw, &vh);

        /* The mouse as one finger, on its edges; see runtime/menu_main.c. */
        /* A scripted run is the script's alone: a click on the window
         * would be a second finger nobody asked for. */
        down = plat_mouse(&mx, &my) && g_ntaps == 0 && !dbg_menu_is_open()
               && !set_menu_is_open() && !rp_playing() && !rp_switching();
        {
            static float prev_tx = -1.0f, prev_ty = -1.0f;
            float tx = (float)(mx - vx) * g_virt_w / (vw ? vw : 1);
            float ty = (float)(my - vy) * g_virt_h / (vh ? vh : 1);

            /* port: where the mouse is, pressed or not, in the touch's
             * units: the ONLINE screen lights the button under it */
            {
                extern float PortMouseX, PortMouseY;
                int in = mx >= vx && my >= vy && mx < vx + vw && my < vy + vh;
                PortMouseX = in ? tx : -1.0f;
                PortMouseY = in ? ty : -1.0f;
                {
                    extern unsigned PortTick;  /* FrontEnd.c: frames, for the ONLINE screen */
                    PortTick++;
                }
            }

            if (dbg_menu_is_open())     /* the debug menu takes the mouse, as fractions */
                dbg_menu_mouse(tx / g_virt_w, ty / g_virt_h,
                               plat_mouse(&mx, &my) && g_ntaps == 0);
            if (set_menu_is_open())     /* and so does the settings menu */
                set_menu_mouse(tx / g_virt_w, ty / g_virt_h,
                               plat_mouse(&mx, &my) && g_ntaps == 0);
            else if (stage_menu_is_open())      /* STAGE SELECT */
                stage_menu_mouse(tx / g_virt_w, ty / g_virt_h,
                                 plat_mouse(&mx, &my) && g_ntaps == 0);
            else if (vs_rules_is_open())        /* VS RULES */
                vs_rules_mouse(tx / g_virt_w, ty / g_virt_h,
                               plat_mouse(&mx, &my) && g_ntaps == 0);
            else if (CurrentTask == 3 && FE_CurrentTask == 0x1b && GameMode == 6
                     && !PortPractice && !dbg_menu_is_open()
                     && vs_rules_button_mouse(tx / g_virt_w, ty / g_virt_h,
                                              plat_mouse(&mx, &my) && g_ntaps == 0))
                down = 0;               /* the RULES button's, not the game's */
            else if (rp_playing() && !dbg_menu_is_open() && g_rp_hidden) {
                /* HIDE: a click anywhere has the player back -- a new one:
                 * the click that hid it is let go first (a toggle, not a
                 * button held down) */
                static int was;
                int now = plat_mouse(&mx, &my) && g_ntaps == 0;

                g_rp_hover = -1;
                if (g_rp_hide_wait) {
                    if (!now)
                        g_rp_hide_wait = 0;
                    was = 0;
                } else {
                    if (was && !now)
                        g_rp_hidden = 0;
                    was = now;
                }
            }
            else if (rp_playing() && !dbg_menu_is_open() && !photo_on()) {  /* the replay's panel */
                const char *labels[16];
                float at;
                int nr, cur, n = rp_list(labels, 16, &nr, &cur), r;
                int click = plat_mouse(&mx, &my) && g_ntaps == 0;

                /* CINEMA: while it has faded a click only brings it back */
                g_rp_hover = dbg_replay_alpha > 0.5f
                             ? dbg_replay_hit(tx / g_virt_w, ty / g_virt_h, &at, n, nr) : -1;
                r = rp_ui(g_rp_hover, at, click && dbg_replay_alpha > 0.5f);
                if (r == RPB_HIDE) {
                    g_rp_hidden = 1;
                    g_rp_hide_wait = 1;
                    g_rp_hint = 180;
                } else if (r == RPB_SIZE) {
                    dbg_replay_size();
                    set_menu_save();    /* umk3.ini replay_scale */
                } else if (r == RPB_SETTINGS)
                    set_menu_toggle();
                else if (r == RPB_CAMERA)   /* FREE CAMERA (port: PHOTO MODE's) */
                    photo_free_toggle();
                else if (r == RPB_MOVES)    /* the moves panel (port) */
                    dbg_replay_moves_hidden ^= 1;
                else if (r == RPB_CINEMA)   /* CINEMA (port) */
                    dbg_replay_cine ^= 1;
                else if (r == RPB_CLOSE && rp_menu())  /* the X: back to EXTRAS > REPLAYS */
                    replay_leave();
                else if (r == RPB_CLOSE)    /* the X */
                    g_quit_now = 1;
                else if (r == RPB_SWITCH) { /* another replay: its fight, here */
                    int32_t c1, c2, lv;

                    rb_replay_peek(&c1, &c2, &lv);
                    g_fight_p1 = c1;
                    g_fight_p2 = c2;
                    g_fight_stage = lv >= 0 && lv <= 15 ? lv : 0;
                    leave_fight(0);
                }
            }

            if (down && !was_down) {
                lime_touch_began(tx, ty);
                g_moves_who = 0;        /* a click: the moves list shows both */
                pad_nav_hide();         /* and the pad's highlight goes */
            }
            else if (down && (tx != prev_tx || ty != prev_ty))
                lime_touch_moved(tx, ty, prev_tx, prev_ty);
            else if (!down && was_down)
                lime_touch_ended(prev_tx, prev_ty, prev_tx, prev_ty);
            if (down) {
                prev_tx = tx;
                prev_ty = ty;
            }
        }
        was_down = down;

        {
            /* SMOOTH MODELS: a fight's first frame starts every fighter's
             * build, the second waits for them (smooth_models.c) */
            extern int port_smooth_wait;
            static int fight_frames;
            fight_frames = CurrentTask == 6 ? fight_frames + 1 : 0;
            port_smooth_wait = fight_frames == 2;
        }
        rgl_game_ms = plat_time() * 1000.0;   /* the slow-frame line's (rgl_front.c) */
        rgl_game_ticks = 0;
        while (acc >= 1.0 / 60.0) {
            int i;
            double tick_t0 = plat_time();

            rgl_game_ticks++;
            {
                /* KOMBO SLIDE off: offline and outside a replay only */
                extern int PortNoKomboSlide;            /* mkreact.c */
                PortNoKomboSlide = !port_kombo_slide && !rb_active()
                                   && !rp_playing() && GameMode != 1;
                /* an online fight's KOMBO SLIDE rule (online_rules.h),
                 * the same on both machines; a local versus' VS RULES
                 * turn it off as well, but never back on over the
                 * settings menu's OFF (issue #252: VS RULES, ON by
                 * default, hid the settings menu's choice in versus and
                 * training) */
                if (GameMode == 1 && rules_active())
                    PortNoKomboSlide = !rules_kombo_slide(1);
                else if (GameMode == 6 && rules_active() && !rules_kombo_slide(1))
                    PortNoKomboSlide = 1;
            }
            /* another tick follows in this frame: this one's picture is
             * cleared unseen, so its models are drawn as made, not smoothed
             * (smooth_models.c). Smoothing every catch-up tick made a late
             * frame later still: 3 to 15 ticks a frame, measured, a fight
             * at 15 FPS. */
            port_tick_unseen = acc >= 2.0 / 60.0;
            /* nor is the rest of its picture drawn at all: the stage, its
             * effects and what a finisher throws about cost as much unseen,
             * and a frame that came late made the next one later still
             * (12 pictures drawn for one shown in a fatality, ~4 FPS) */
            rgl_unseen = port_tick_unseen && CurrentTask == 6;
            port_hdrig_skipped = 0;
            port_hdrig_tick++;
            /* UMK3_CRASH_TEST=<tick>: crash on purpose, to check the
             * crash report and its message box */
            if (getenv("UMK3_CRASH_TEST")
                && ticks == atol(getenv("UMK3_CRASH_TEST")))
                *(volatile int *)(uintptr_t)16 = 1;
            if (g_cfg_debug_keys && getenv("UMK3_DBG_OPEN")
                && ticks == atol(getenv("UMK3_DBG_OPEN")))
                dbg_menu_toggle();      /* a test opens the menu by script */
            if (g_cfg_debug_keys && getenv("UMK3_DBG_BOSS")) {
                /* "tick:24|25" -- the menu's Arcade boss row, once, at the
                 * first round in play from that tick on */
                static int done;
                const char *q = getenv("UMK3_DBG_BOSS");
                if (!done && ticks >= atol(q) && strchr(q, ':')
                    && dbg_round_live()) {
                    struct dbg_request rq = { DBG_BOSS, 0, 0, 0 };
                    rq.a = atoi(strchr(q, ':') + 1);
                    debug_request(&rq);
                    done = 1;
                }
            }
            if (g_cfg_debug_keys && getenv("UMK3_DBG_SPECIAL")) {
                /* "tick:n" -- player one does special move n, the call the
                 * joystick code makes (DoASpecial; 0 is Scorpion's spear) */
                const char *q = getenv("UMK3_DBG_SPECIAL");
                if (CurrentTask == 6 && atol(q) == ticks && strchr(q, ':'))
                    DoASpecial(Plyr, (unsigned int)atoi(strchr(q, ':') + 1));
            }
            if (g_cfg_debug_keys && getenv("UMK3_DBG_FIN")) {
                /* "tick:n;tick:n" -- the menu's FINISHER row (0..6), each
                 * once, at the first FINISH HIM from its tick on (a mercy,
                 * then the animality it allows) */
                static int done;
                const char *q = getenv("UMK3_DBG_FIN");
                int i;

                for (i = 0; q && *q && i < 8; i++) {
                    if (!(done & (1 << i)) && ticks >= atol(q)
                        && strchr(q, ':') && dbg_finishing()
                        && (i == 0 || (done & (1 << (i - 1))))) {
                        struct dbg_request rq = { DBG_FINISHER, 0, 0, 0 };
                        rq.a = atoi(strchr(q, ':') + 1);
                        debug_request(&rq);
                        done |= 1 << i;
                        break;
                    }
                    q = strchr(q, ';');
                    if (q)
                        q++;
                }
            }
            if (getenv("UMK3_MOVES") && CurrentTask == 6  /* the moves list, a script's */
                && ticks == atol(getenv("UMK3_MOVES")))
                GamePaused = 2;
            {   /* scripts': "tick[:page[.n]];tick:page..." -- the settings menu
                 * open at that page, its nth row chosen; "v" before the page:
                 * the game's own panel; "x": closed. UMK3_DBG_PAGES the debug
                 * menu's, the same way. One game shows every page. */
                static const char *const e[2] = { "UMK3_SETTINGS", "UMK3_DBG_PAGES" };
                int m;
                for (m = 0; m < 2; m++) {
                    const char *q = getenv(e[m]);
                    int open = m ? dbg_menu_is_open() : set_menu_is_open();
                    for (; q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : "") {
                        const char *c = q + strspn(q, "0123456789");
                        if (atol(q) != ticks)
                            continue;
                        if (c[0] == ':' && c[1] == 'x') {
                            if (open && m)
                                dbg_menu_toggle();
                            else if (open)
                                set_menu_toggle();
                            continue;
                        }
                        if (!open) {
                            if (m)
                                dbg_menu_toggle();
                            else if (c[0] == ':' && c[1] == 'v')
                                set_menu_open_video();
                            else
                                set_menu_toggle();
                        }
                        if (c[0] == ':') {
                            c += 1 + (c[1] == 'v');
                            (m ? dbg_menu_script : set_menu_script)(atoi(c),
                                c[1] == '.' ? atoi(c + 2) : -1);
                        }
                    }
                }
            }
            if (g_cfg_debug_keys && getenv("UMK3_DBG_STATE")) {
                /* "tick:s1;tick:l1" -- save / load state slot 1..4 */
                const char *q = getenv("UMK3_DBG_STATE");
                while (q && *q) {
                    const char *c = strchr(q, ':');
                    if (atol(q) == ticks && c && (c[1] == 's' || c[1] == 'l')) {
                        if (c[1] == 's')
                            state_save(atoi(c + 2) - 1);
                        else
                            state_load(atoi(c + 2) - 1);
                    }
                    q = strchr(q, ';');
                    if (q)
                        q++;
                }
            }
            if (g_cfg_debug_keys && getenv("UMK3_DBG_MODE")) {
                /* "tick:n;..." -- the newer modes' rows, DBG_M_* */
                const char *q;
                for (q = getenv("UMK3_DBG_MODE"); q && *q; q = strchr(q, ';') ? strchr(q, ';') + 1 : "")
                    if (atol(q) == ticks && strchr(q, ':')) {
                        struct dbg_request rq = { DBG_MODE, 0, 0, 0 };
                        rq.a = atoi(strchr(q, ':') + 1);
                        debug_request(&rq);
                    }
            }
            if (g_cfg_debug_keys && getenv("UMK3_DBG_KEY")) {
                /* "tick:k;tick:k" -- F9..F12 (k = 0..3) pressed by script */
                const char *q = getenv("UMK3_DBG_KEY");
                while (q && *q) {
                    if (atol(q) == ticks && strchr(q, ':'))
                        fight_key(atoi(strchr(q, ':') + 1));
                    q = strchr(q, ';');
                    if (q)
                        q++;
                }
            }
            scripted_pad(&g_pad);       /* UMK3_PADS, a test's pad */
            /* a script ignores the pad too, unless UMK3_LOG_PAD asks to
             * watch it */
            if (!g_keys_off || getenv("UMK3_LOG_PAD")) {
                static int was_on = -1;
                static unsigned was_b;

                plat_pad_read(&g_pad);
                plat_pad2_read(&g_pad2);
                scripted_pad(&g_pad);
                if (g_pad.connected != was_on)
                    printf(g_pad.connected ? "pad: %s\n" : "pad: none\n",
                           g_pad.name);
                if (getenv("UMK3_LOG_PAD") && g_pad.buttons != was_b)
                    printf("pad buttons %04x dirs %d%d%d%d\n", g_pad.buttons,
                           g_pad.up, g_pad.down, g_pad.left, g_pad.right);
                was_on = g_pad.connected;
                was_b = g_pad.buttons;
            }
            {
                /* Esc (key_settings=) or either pad's pad_settings=
                 * button: the settings menu, port */
                static int was_esc;
                int esc = plat_key(PK_SETTINGS)
                          || (g_pad_settings && (g_pad.buttons & g_pad_settings)
                                                == g_pad_settings)
                          || (g_p2pad_settings && (g_pad2.buttons & g_p2pad_settings)
                                                  == g_p2pad_settings);
                if (esc && !was_esc && g_rp_hidden && rp_playing())
                    g_rp_hidden = 0;    /* HIDE: Esc has the player back */
                else if (esc && !was_esc && photo_on())
                    photo_close();      /* PHOTO MODE: Esc goes back */
#if defined(UMK3_GODOT) && !defined(UMK3_LEGACY)
                else if (esc && !was_esc && godot_pause_esc())
                    ;                   /* over Godot's pause: its own options */
#endif
                else if (esc && !was_esc && !set_menu_is_open()
                    && !dbg_menu_is_open())
                    set_menu_toggle();
                was_esc = esc;
            }
            if (set_menu_is_open()) {
                clear_frame(ww, wh, vx, vy, vw, vh);
                set_menu_pads(&g_pad, &g_pad2);
                set_menu_tick();
                if (set_menu_is_open()) {
                    /* a change of aspect or display moves the view */
                    use_surface(CurrentTask == 6);
                    set_menu_draw();
                }
                render_resolve();
                acc -= 1.0 / 60.0;
                g_tick = ++ticks;       /* UMK3_KEYS' clock goes on */
                continue;               /* the game does not tick */
            }
            /* STAGE SELECT (debug_menu.c): the frame is its own while it is
             * up, as the settings menu's; Task_GameInit waits for it */
            /* VS RULES (port): the RULES key (CONTROLS, R unless bound),
             * the pad's VERSUS RULES button (SELECT unless bound) or the
             * RULES button in the top left corner on the local versus's
             * select screen opens the fight's rules; the game stands still
             * under it, as under STAGE SELECT */
            {
                static int sel_was;
                int sel = plat_key(PK_RULES)
                          || (g_pad.connected && g_pad_rules
                              && (g_pad.buttons & g_pad_rules) == g_pad_rules)
                          || (g_pad2.connected && g_p2pad_rules
                              && (g_pad2.buttons & g_p2pad_rules) == g_p2pad_rules);
                extern int FE_CurrentTask;
#if defined(UMK3_GODOT) && !defined(UMK3_LEGACY)
                extern int godot_menu;
                if (godot_menu)         /* they are godot/rules.gd's there */
                    sel = 0;
#endif

                if (sel && !sel_was && !vs_rules_is_open() && !set_menu_is_open()
                    && !dbg_menu_is_open() && CurrentTask == 3
                    && FE_CurrentTask == 0x1b && GameMode == 6 && !PortPractice)
                    vs_rules_open();
                sel_was = sel;
            }
            if (vs_rules_is_open() && !set_menu_is_open()) {
                const unsigned pb = g_pad.buttons | g_pad2.buttons;
                /* a lobby's rules over the ONLINE screen: the lobby goes
                 * on under it (port) */
                {
                    void mpeos_tick(void);
                    mpeos_tick();
                }
                vs_rules_keys(plat_key(PK_LEFT) || g_pad.left || g_pad2.left,
                              plat_key(PK_RIGHT) || g_pad.right || g_pad2.right,
                              plat_key(PK_UP) || g_pad.up || g_pad2.up,
                              plat_key(PK_DOWN) || g_pad.down || g_pad2.down,
                              plat_key(PK_OK) || (pb & (1u << PB_SOUTH))
                                  || (pb & (1u << PB_START)),
                              plat_key(PK_BACK) || (pb & (1u << PB_EAST))
                                  || (g_pad_rules && (g_pad.buttons & g_pad_rules) == g_pad_rules)
                                  || (g_p2pad_rules && (g_pad2.buttons & g_p2pad_rules) == g_p2pad_rules)
                                  || plat_key(PK_RULES));
                clear_frame(ww, wh, vx, vy, vw, vh);
                if (vs_rules_is_open()) {
                    use_surface(0);
                    vs_rules_draw();
                }
                render_resolve();
                acc -= 1.0 / 60.0;
                g_tick = ++ticks;
                continue;
            }
            if (stage_menu_is_open() && !set_menu_is_open()) {
                const unsigned pb = g_pad.buttons | g_pad2.buttons;
                stage_menu_keys(plat_key(PK_LEFT) || g_pad.left || g_pad2.left,
                                plat_key(PK_RIGHT) || g_pad.right || g_pad2.right,
                                plat_key(PK_UP) || g_pad.up || g_pad2.up,
                                plat_key(PK_DOWN) || g_pad.down || g_pad2.down,
                                plat_key(PK_OK) || (pb & (1u << PB_SOUTH))
                                    || (pb & (1u << PB_START)),
                                plat_key(PK_BACK) || (pb & (1u << PB_EAST)),
                                plat_key(PK_NEXT) || (pb & (1u << PB_NORTH)));
                clear_frame(ww, wh, vx, vy, vw, vh);
                if (stage_menu_is_open()) {
                    use_surface(0);
                    stage_menu_draw();
                }
                render_resolve();
                acc -= 1.0 / 60.0;
                g_tick = ++ticks;
                continue;
            }
            /* port: no debug menu or debug keys in an online fight (Mary):
             * the other player's game would not see what they change */
            /* nor on the ONLINE screens (Mary): from the moment the network
             * session opens, as the settings menu */
            if (((GameMode == 1 && (CurrentTask == 6 || CurrentTask == 9))
                 || mpnet_session_exists()) && dbg_menu_is_open())
                dbg_menu_toggle();
#ifdef UMK3_GODOT
            {
                void godot_options_take(void);  /* platform/godot_host.c */
                godot_options_take();
            }
#endif
            {   /* F4 (key_hdview=): the fighters' HD models or the game's own.
                 * Only what is drawn, so in any fight, online too */
                extern int port_hd_view_any(void);          /* Players.c */
                static int was_f4;
                int f4 = plat_key(PK_HDVIEW);
                if (f4 && !was_f4 && !set_menu_is_open()
                    && (CurrentTask != 6 || port_hd_view_any())) {
                    int  port_hd_look(void);        /* mods.c: the menus' too */
                    void port_hd_look_set(int on);
                    port_hd_look_set(port_hd_look() != 1);
                }
                was_f4 = f4;
            }
            if (g_cfg_debug_keys && !set_menu_is_open() && !mpnet_session_exists()
                && !(GameMode == 1 && (CurrentTask == 6 || CurrentTask == 9))) {
                static int was_f2, was_f3;
                /* the pad's combination (pad_dbg_menu=, L3+R3 unless the
                 * launcher set another) opens and closes the menu too */
                /* in a fight PHOTO MODE comes first where its shortcut is
                 * the same key or combination (F3, L3+R3 by default) */
                int photo_too = CurrentTask == 6 && (photo_allowed() || photo_on());
                int f2 = plat_key(PK_TEST)
                         || (g_pad_dbg_mask
                             && (g_pad.buttons & g_pad_dbg_mask)
                                == g_pad_dbg_mask
                             && !(photo_too && g_pad_dbg_mask == g_pad_photo)),
                    f3 = plat_key(PK_BACK)
                         && !(photo_too && plat_key_bound(PK_BACK) == plat_key_bound(PK_PHOTO));
                if (f2 && !was_f2)
                    dbg_menu_toggle();
                if (f3 && !was_f3 && dbg_keys_on())
                    dbg_info_toggle();
                was_f2 = f2;
                was_f3 = f3;
            }
            if (dbg_menu_is_open()) {
                struct dbg_request rq;

                /* glClear ignores the viewport: this cleared the whole
                 * window and the frame picture with it */
                clear_frame(ww, wh, vx, vy, vw, vh);
                dbg_menu_pad(&g_pad);
                if (dbg_menu_tick(&rq))
                    debug_request(&rq);
                dbg_menu_draw();
                /* drawn into the multisampled buffer: resolve it, or
                 * render_present shows the last frame without the menu */
                render_resolve();
                acc -= 1.0 / 60.0;
                ticks++;                /* the clock UMK3_SHOT counts */
                continue;               /* the game does not tick */
            }

            /* Scripted taps: press on the tick, release three later. */
            for (i = 0; i < g_ntaps; i++) {
                float x = g_taps[i].x * g_ui_k, y = g_taps[i].y * g_ui_k;

                if (g_taps[i].tick == ticks)
                    lime_touch_began(x, y);
                if (g_taps[i].tick + g_taps[i].hold == ticks)
                    lime_touch_ended(x, y, x, y);
            }

            clear_frame(ww, wh, vx, vy, vw, vh);
            hb_update();
            dbg_taint_watch();
            palette_sync();
            lime_menu_advance_clock(1.0 / 60.0);
            keyboard_buttons();
            if (rp_switching())
                ;               /* on the way to another replay: no keys */
            else if (rp_playing()) {    /* a replay: the player's keys, no pause menu */
                /* PHOTO MODE over the replay (Mary): while it is up the
                 * keys are its own */
                int photo_was = photo_on();
                /* the pad too (Mary): A or START play / pause, left and
                 * right back and on, L1 / R1 slower and faster, SELECT
                 * from the start, Y the FREE CAMERA (photo_tick), B out of
                 * a replay played from EXTRAS */
                unsigned pb = g_pad.connected ? g_pad.buttons : 0;
                static int was_b;
                int b = (pb & (1u << PB_EAST)) != 0;
                photo_tick(&g_pad, g_pad_photo, game_key);
                {
                    /* the moves panel (TAB, the d-pad's up) and CINEMA (H,
                     * the d-pad's down); CINEMA fades the player after
                     * three seconds of nothing while it plays, and anything
                     * -- the mouse moved, a key, the pad -- has it back */
                    static int was_tab, was_h, was_up, was_dn, idle, lmx, lmy;
                    static unsigned lpb;
                    int tab = plat_key(PK_PH_TAB), h = plat_key(PK_PH_HIDE);
                    int up = g_pad.connected && g_pad.up && fabsf(g_pad.ax[1]) < 0.3f;
                    int dn = g_pad.connected && g_pad.down && fabsf(g_pad.ax[1]) < 0.3f;
                    int cmx, cmy, cst;
                    float want;

                    if (!photo_on()) {
                        if (tab && !was_tab) dbg_replay_moves_hidden ^= 1;
                        if (h && !was_h) dbg_replay_cine ^= 1;
                        if (up && !was_up) dbg_replay_moves_hidden ^= 1;
                        if (dn && !was_dn) dbg_replay_cine ^= 1;
                    }
                    was_tab = tab; was_h = h; was_up = up; was_dn = dn;
                    plat_mouse(&cmx, &cmy);
                    if (pb != lpb || cmx != lmx || cmy != lmy || plat_key_any() || plat_mouse_buttons()
                        || fabsf(g_pad.ax[0]) > 0.3f || fabsf(g_pad.ax[1]) > 0.3f
                        || fabsf(g_pad.ax[2]) > 0.3f || fabsf(g_pad.ax[3]) > 0.3f)
                        idle = 0;
                    else
                        idle++;
                    if (pb != lpb && pb)
                        dbg_replay_pad = 1;
                    else if (cmx != lmx || cmy != lmy || plat_key_any())
                        dbg_replay_pad = 0;
                    lpb = pb; lmx = cmx; lmy = cmy;
                    rp_info(NULL, 0, &cst);
                    want = dbg_replay_cine && idle > 180 && !(cst & (RPS_PAUSED | RPS_END)) ? 0.0f : 1.0f;
                    dbg_replay_alpha += (want - dbg_replay_alpha) * (want > dbg_replay_alpha ? 0.25f : 0.06f);
                    if (fabsf(want - dbg_replay_alpha) < 0.01f)
                        dbg_replay_alpha = want;
                    {
                        extern int PortReplayHideMoves;     /* GameCode.c */
                        PortReplayHideMoves = dbg_replay_moves_hidden
                                              || (dbg_replay_cine && dbg_replay_alpha < 0.5f);
                    }
                }
                if (!photo_was && !photo_on()) {
                    /* the FREE CAMERA's left stick is its own: the d-pad
                     * seeks then */
                    int stick = photo_free_on() && fabsf(g_pad.ax[0]) > 0.3f;
                    photo_free_tick(&g_pad, game_key);
                    rp_keys(plat_key(PK_OK) || plat_key(PK_PAUSE)
                                || (pb & ((1u << PB_SOUTH) | (1u << PB_START))),
                            plat_key(PK_LEFT) || (g_pad.connected && g_pad.left && !stick),
                            plat_key(PK_RIGHT) || (g_pad.connected && g_pad.right && !stick),
                            plat_key(PK_UP) || (pb & (1u << PB_R1)),
                            plat_key(PK_DOWN) || (pb & (1u << PB_L1)),
                            plat_key(PK_MOVES) || (pb & (1u << PB_SELECT)));
                    if (b && !was_b && rp_menu())
                        replay_leave();
                }
                was_b = b;
            }
            else {
                hud_keys();
                {   /* tests: UMK3_PHOTO=<tick> opens it then */
                    static int at = -1;
                    if (at < 0)
                        at = getenv("UMK3_PHOTO") ? atoi(getenv("UMK3_PHOTO")) : 0;
                    if (at > 0 && g_tick >= at && photo_allowed()) {
                        at = 0;
                        photo_open(0);
                    }
                }
                photo_tick(&g_pad, g_pad_photo, game_key);  /* PHOTO MODE */
            }
            pad_skip();
            if (g_cfg_debug_keys && dbg_keys_on()
                && !(GameMode == 1 && (CurrentTask == 6 || CurrentTask == 9))) {
                debug_keys();
                screen_keys();
            }
            /* The front end has no stage, so LightPlayers (MaintainLevelScenes,
             * Task_GameMain) never runs there and StaticMeshAmbient, its only
             * writer, stays 0 (__common) until the first fight. A fighter's
             * attachments take their colour from it (LIME_RenderMeshSingle ->
             * CreateFadedRGBS over baked lighting averaging ~15/255), so Kung
             * Lao's hat drew black on the select screen. Give it what
             * LightPlayers would derive from the light RenderFECharacters
             * already sets on the body (+0x5d8: 0.65 0.65 0.7) x 255. A port
             * fix, not in the binary. */
            if (CurrentTask == 3) {
                StaticMeshAmbient[0] = 0.65f * 255.0f;
                StaticMeshAmbient[1] = 0.65f * 255.0f;
                StaticMeshAmbient[2] = 0.7f * 255.0f;
            }
            /* the pad drives the front end and the pause menu (pad_nav.c) */
            pad_nav_begin(!set_menu_is_open() && !dbg_menu_is_open()
                          && (CurrentTask == 3 || (CurrentTask == 6 && GamePaused
                                                   && !photo_on())));
            /* the pad's highlight lights its button as a resting finger
             * does: the touch held there for this frame, neither a press
             * (the last place is the same) nor a release, and lifted again
             * after it. The frame after the highlight goes, the finger
             * rests off every button, so none takes its going as a release.
             * Only while no real finger is down. */
            {
                static int hovered;
                float hx, hy;
                int idle = limeTouchScreenX[0] == -1.0f && limeLastTouchScreenX[0] == -1.0f;
                int on = idle && pad_nav_hover(&hx, &hy);

                if (!on && hovered && idle) {
                    hx = hy = -10000.0f;
                    on = 1;
                }
                hovered = on && hx > -10000.0f;
                nav_stick();
                drop_input();       /* the select screen's OUTFIT / COLOR */
                PortNavHover = on;
                if (on) {
                    limeTouchScreenX[0] = limeLastTouchScreenX[0] = hx;
                    limeTouchScreenY[0] = limeLastTouchScreenY[0] = hy;
                }
                mpnet_poll();       /* ONLINE: the other game's packets (port) */
                rb_poll();          /* rollback: inputs after a fight */
                if (rp_playing())   /* REPLAYS: the player steps the fight */
                    rp_frame(GameCodeMain);
                else
                    GameCodeMain();

                PortPadPalette[0] = PortPadPalette[1] = 0;  /* off the select screen */
                if (on) {
                    limeTouchScreenX[0] = limeLastTouchScreenX[0] = -1.0f;
                    limeTouchScreenY[0] = limeLastTouchScreenY[0] = -1.0f;
                }
            }
            {
                extern int limeScreenHeight;
                float tx, ty, fx, fy, fw, fh;
                struct nav_keys k1, k2;
                int who;

                /* the keyboard too: the movement keys, Enter, Backspace */
                k1.dir = plat_key(PK_UP) ? 1 : plat_key(PK_DOWN) ? 2
                       : plat_key(PK_LEFT) ? 3 : plat_key(PK_RIGHT) ? 4 : 0;
                k1.ok = plat_key(PK_OK);
                k1.back = plat_key_backspace();
                k2.dir = plat_key(PK_P2_UP) ? 1 : plat_key(PK_P2_DOWN) ? 2
                       : plat_key(PK_P2_LEFT) ? 3 : plat_key(PK_P2_RIGHT) ? 4 : 0;
                /* player two's keys have no Enter or Backspace: their
                 * punches accept and their block goes back */
                k2.ok = plat_key(PK_P2_OK) || plat_key(PK_P2_HP)
                        || plat_key(PK_P2_LP) || plat_key(PK_P2_5_P);
                k2.back = plat_key(PK_P2_BL) || plat_key(PK_P2_5_B);
                /* the moves list: left / right turn its pages
                 * (PortMovesTurn), not the highlight */
                PLAT_PAD q1 = g_pad, q2 = g_pad2;

                {
                    /* port: the ONLINE screen's code box takes the keyboard
                     * while it listens -- Backspace deletes a character
                     * there, it does not go back, and W A S D are letters */
                    extern int PortOnlineBoxActive;
                    if (CurrentTask == 3 && FE_CurrentTask == 51
                        && PortOnlineBoxActive) {
                        memset(&k1, 0, sizeof k1);
                        memset(&k2, 0, sizeof k2);
                    }
                }
                /* the select screen's lists take their player's pad and
                 * keys while open (drop_input) */
                if (drop_screen() && (g_drop_hold[0] || g_drop_hold[1])) {
                    int dual = GameMode == 6;

                    if (g_drop_hold[0]) {
                        memset(&q1, 0, sizeof q1);
                        memset(&k1, 0, sizeof k1);
                        if (!dual) {
                            memset(&q2, 0, sizeof q2);
                            memset(&k2, 0, sizeof k2);
                        }
                    }
                    if (g_drop_hold[1] && dual) {
                        memset(&q2, 0, sizeof q2);
                        memset(&k2, 0, sizeof k2);
                    }
                }
                if (CurrentTask == 6 && GamePaused == 2) {
                    q1.left = q1.right = q2.left = q2.right = 0;
                    q1.up = q1.down = q2.up = q2.down = 0;
                    k1.dir = k2.dir = 0;
                }
                if (pad_nav_end(&q1, &q2, &k1, &k2, &tx, &ty, &who)
                    && g_ktap_left == 0) {
                    g_ktap_x = tx;      /* a finger's tap, there */
                    g_ktap_y = ty;
                    lime_touch_began(tx, ty);
                    g_ktap_left = 3;
                    g_ktap_nav = who;
                    PortNavPick = who;  /* whose choice, on the VS select */
                } else if (g_ktap_nav && g_ktap_left > 0 && pad_nav_held(g_ktap_nav)) {
                    g_ktap_left = 2;    /* held: the finger stays down */
                } else if (g_ktap_left == 0) {
                    g_ktap_nav = 0;     /* let go: up within two frames */
                    PortNavPick = 0;
                }
#ifdef UMK3_GODOT
                if (godot_tower_over() || godot_over_over())
                    ;                   /* Godot's towers say it themselves */
                else
#endif
                {
                if (pad_nav_focus(1, &fx, &fy, &fw, &fh))
                    ui_nav_frame(fx, fy, fw, fh, (float)limeScreenHeight, 0);
                if (pad_nav_focus(2, &fx, &fy, &fw, &fh))
                    ui_nav_frame(fx, fy, fw, fh, (float)limeScreenHeight, 1);
                nav_hints();
                }
            }
            /* skip_intro=1 (the launcher's box, or UMK3_SKIP_INTRO): once
             * Task_LoadSplashScreen's first frame has loaded both logos,
             * jump its counter to 491, the frame that deletes them and
             * hands over to the loading screen. The game's own path, only
             * sooner; a port option, not in the binary. */
#ifdef UMK3_GODOT
            g_cfg_skip_intro = 1;       /* its START screen is the opening (godot/menu.gd) */
#endif
            if (g_cfg_skip_intro && CurrentTask == 0 && SplashCount > 0
                && SplashCount < 491)
                SplashCount = 491;
            /* the player's badge on the main menu (port) is now a banner
             * the front end draws and takes clicks on (FrontEnd.c
             * PortMainBanner, Mary): online_after_frame draws its fighter */
            if (CurrentTask == 3) {     /* the boot is over: the list kept */
                void lime_tex_prefetch_end(void);
                lime_tex_prefetch_end();
            }
            stage_menu_watch_draw();    /* the host's STAGE SELECT, online's guest */
            if (CurrentTask == 3 && FE_CurrentTask == 0x1b && GameMode == 6
                && !PortPractice)
                vs_rules_hint();        /* the RULES button, the local versus (port) */
            online_after_frame();   /* the ONLINE screens' badges (port) */
            {
                void PortOskLate(void);     /* FrontEnd.c: the pad's keys, over all */
                PortOskLate();
            }
            /* the front end's fade, last: over the pictures, banners,
             * frames and hints above too (FrontEnd.c PortFadeOnTop) */
#ifdef UMK3_GODOT
            if (godot_menu && godot_select_here())
                ;                       /* its picture goes over Godot's own screen */
            else
#endif
            if (CurrentTask == 3 && FE_Fade < 1.0f)
                ui_fade_layer(1.0f - FE_Fade);
            dlss5_notice();             /* port: DLSS 5's one-time preparation, said */
            render_resolve();
            if (rp_playing() && g_rp_hidden) {          /* HIDE: the fight alone */
                if (g_rp_hint > 0)
                    g_rp_hint--;
                dbg_replay_hidden(g_rp_hint > 60 ? 1.0f : (float)g_rp_hint / 60.0f);
            } else if (rp_playing() && !set_menu_is_open() && !photo_on()) {  /* REPLAYS: the player's panel */
                char clock[48];
                int state;
                float at = rp_info(clock, sizeof clock, &state);

                const char *labels[16];
                int nr, cur, n = rp_list(labels, 16, &nr, &cur);

                dbg_replay_draw(at, clock, state, g_rp_hover, rp_title(),
                                labels, n, nr, cur);
                if (dbg_replay_alpha > 0.5f) {  /* its keys, with their pictures */
                    extern int limeScreenHeight;
                    photo_replay_hints(dbg_replay_pad, dbg_replay_hint_y() * (float)limeScreenHeight,
                                       0.42f * (float)dbg_replay_pct / 100.0f);
                }
            } else if (rp_switching())  /* the front end, hidden on the way */
                dbg_replay_loading(rp_title());
            if (g_cfg_debug_keys) {
                if (dbg_info_on()) {
                    char line[96];
                    snprintf(line, sizeof line,
                             "TASK %d  SCREEN %d %s  P1 %s  P2 %s  ROUNDS %ld-%ld",
                             CurrentTask, FE_CurrentTask,
                             FE_CurrentTask >= 0 && FE_CurrentTask < DBG_SCREENS
                                 ? FETaskNames[FE_CurrentTask] + 8 : "?",
                             char_name(PLAYER1MODEL),
                             char_name(PLAYER2MODEL),
                             RoundWins[0], RoundWins[1]);
                    dbg_info_draw(line);
                }
                {
                    /* FRAMES PER SECOND and ONLINE NUMBERS, under it */
                    static double t0;
                    static int frames, fps;
                    char line[160];
                    int at = dbg_info_on();

                    frames++;
                    if (plat_time() - t0 >= 1.0) {
                        fps = frames;
                        frames = 0;
                        t0 = plat_time();
                    }
                    if (dbg_fps_on()) {
                        snprintf(line, sizeof line, "%d FPS", fps);
                        dbg_info_draw_at(line, at++);
                    }
                    if (dbg_net_on()) {
                        if (!rb_stats(line, sizeof line))
                            snprintf(line, sizeof line, "%s", GameMode == 1
                                     ? "ONLINE: CLASSIC (NO ROLLBACK)"
                                     : "ONLINE: NOT IN AN ONLINE FIGHT");
                        dbg_info_draw_at(line, at++);
                    }
                }
                if (g_rs_on)        /* the menu draws in the game's buffer */
                    dbg_menu_after_frame(0, 0, g_rs_w, g_rs_h,
                                         CurrentTask, FE_CurrentTask);
                else
                    dbg_menu_after_frame(vx, vy, vw, vh, CurrentTask, FE_CurrentTask);
            }
            if (g_rs_on)
                set_menu_after_frame(0, 0, g_rs_w, g_rs_h);
            else
                set_menu_after_frame(vx, vy, vw, vh);

            /* the FATALITY TRAINER's FIGHT!: its fight, as --fight goes */
            if (PortFTGo && CurrentTask == 3 && g_fight_p1 < 0) {
                PortFTGo = 0;
                g_fight_p1 = PortFTP1;
                g_fight_p2 = PortFTP2;
                g_fight_stage = PortFTStage;
            }
            ft_frame();

            /* SPECTATORS: the host's setup arrived -- the fight starts as a
             * --fight does, as an online one (below); in it, the host's
             * last frame, the host gone, or B / Esc go back to the room */
            {
                int wc1, wc2, wlv, w = rb_watch_poll(&wc1, &wc2, &wlv);
                static int was_back;
                int back = plat_key(PK_SETTINGS) || plat_key(PK_BACK)
                           || (g_pad.connected && (g_pad.buttons & ((1u << PB_EAST) | (1u << PB_START))));
                if (w == 1 && CurrentTask == 3) {
                    g_fight_p1 = wc1;
                    g_fight_p2 = wc2;
                    g_fight_stage = wlv;
                    g_watch_start = 1;
                }
                if (CurrentTask == 6 && rb_watching()) {
                    extern int PortWatchQuit;   /* GameCode.c: its bar's button */
                    if (PortWatchQuit) {
                        PortWatchQuit = 0;
                        watch_leave("its button");
                    } else if (rb_watch_over())
                        watch_leave("the fight is over");
                    else if (w == -1)
                        watch_leave("the host is gone");
                    else if (back && !was_back)
                        watch_leave("B / Esc");
                }
                was_back = back;
            }

            /* --fight: once the main menu is up, do what the select screen
             * and the tower would, and leave the front end. */
            {
                static long in_fe;
                in_fe = (CurrentTask == 3) ? in_fe + 1 : 0;
                if (g_fight_p1 >= 0 && in_fe < 30)
                    goto no_fight_yet;  /* the front end's first frames */
            }
            if (g_fight_p1 >= 0 && CurrentTask == 3) {
                if (!g_dbg_saved.on) {
                    g_dbg_saved.c1 = Character1;
                    g_dbg_saved.c2 = Character2;
                    g_dbg_saved.m1 = PLAYER1MODEL;
                    g_dbg_saved.m2 = PLAYER2MODEL;
                    g_dbg_saved.level = LevelSelect;
                    g_dbg_saved.mode = GameMode;
                    g_dbg_saved.destiny = Destiny;
                    g_dbg_saved.stage = Stage;
                    g_dbg_saved.on = 1;
                    g_dbg_saved.keep = getenv("UMK3_ARCADE") != NULL;
                }
                g_dbg_saved.fought = 0;
                DbgFightActive = 1;
                PLAYER1MODEL = Character1 = g_fight_p1;
                PLAYER2MODEL = Character2 = Character2Override = g_fight_p2;
                LevelSelect = g_fight_stage;
                printf("--fight: %s vs %s, stage %ld\n",
                       char_name(g_fight_p1), char_name(g_fight_p2),
                       g_fight_stage);
                /* the debug menu's MODE: ARCADE, its first rung */
                if (dbg_fight_mode() == 1 && !getenv("UMK3_ARCADE") && !PortFT) {
                    GameMode = 0;
                    Destiny = 0;
                    Stage = 0;
                }
                /* UMK3_ARCADE="destiny,stage": the fight as that rung of
                 * an Arcade ladder, so a test reaches the last one */
                if (getenv("UMK3_ARCADE")) {
                    GameMode = 0;
                    Destiny = atol(getenv("UMK3_ARCADE"));
                    if (strchr(getenv("UMK3_ARCADE"), ','))
                        Stage = atoi(strchr(getenv("UMK3_ARCADE"), ',') + 1);
                }
                /* UMK3_MODE=3 / 4: the fight as a Karnage or a Survival
                 * run's first, for the runs' own rules */
                if (getenv("UMK3_MODE"))
                    GameMode = atoi(getenv("UMK3_MODE")), DbgFightActive = 0;
                /* UMK3_PRACTICE=1: the fight as TRAINING (player two
                 * stands still), so a test can land a kombo */
                if (getenv("UMK3_PRACTICE") || dbg_fight_mode() == 2 || PortFT) {
                    extern int PortPractice;
                    GameMode = 6;               /* PLAY_MODE_TWOUP */
                    PortPractice = 1;
                }
                /* UMK3_TWOUP=1: two players on one PC, the clock running --
                 * for testing an online fight's rules (UMK3_RULES) alone */
                else if (getenv("UMK3_TWOUP"))
                    GameMode = 6;
                /* UMK3_TAG="p1-partner,p2-partner": TAG TEAM, the two
                 * --fight fighters on point (logic/port_tag.h) */
                {
                    extern int PortTag;
                    extern int PortTagTeam[2][2];
                    const char *t = getenv("UMK3_TAG");
                    PortTag = 0;
                    if (t && strchr(t, ',')) {
                        char a1[32];
                        snprintf(a1, sizeof a1, "%.*s", (int)(strchr(t, ',') - t), t);
                        PortTagTeam[0][0] = g_fight_p1;
                        PortTagTeam[1][0] = g_fight_p2;
                        PortTagTeam[0][1] = fighter_id(a1);
                        PortTagTeam[1][1] = fighter_id(strchr(t, ',') + 1);
                        if (PortTagTeam[0][1] >= 0 && PortTagTeam[1][1] >= 0) {
                            extern int PortSimul;
                            GameMode = 6;
                            PortTag = 1;
                            /* UMK3_SIMUL=1: the same teams, both at once */
                            PortSimul = getenv("UMK3_SIMUL") != NULL;
                        }
                    }
                }
                /* the debug menu's MODE: TAG TEAM, SIMUL */
                if (dbg_fight_mode() >= 3 && !getenv("UMK3_TAG") && !PortFT && !g_watch_start) {
                    extern int PortTag, PortSimul, PortTagTeam[2][2];
                    PortTagTeam[0][0] = g_fight_p1;
                    PortTagTeam[1][0] = g_fight_p2;
                    PortTagTeam[0][1] = dbg_mate(0);
                    PortTagTeam[1][1] = dbg_mate(1);
                    GameMode = 6;
                    PortTag = 1;
                    PortSimul = dbg_fight_mode() == 4;
                }
                /* UMK3_VS_SCREEN=1: the local versus' VERSUS screen
                 * first (FrontEnd.c PortVsGate), a capture aid */
                if (getenv("UMK3_VS_SCREEN") && GameMode == 6) {
                    extern int PortVsPending;
                    PortVsPending = 1;
                }
                if (g_watch_start) {            /* SPECTATORS: an online fight, watched */
                    extern int PortPractice;
                    GameMode = 1;
                    PortPractice = 0;
                    DbgFightActive = 0;
                    g_watch_start = 0;
                }
                CurrentTask = 4;                /* Task_FEDestroy */
                g_fight_p1 = -1;
                g_fight_override = 1;
            }
            /* Character2Override is what makes Task_GameInit take our player
             * two; only the VS screen clears it (FrontEnd.c, -1 on its
             * entry), so a debug fight's opponent stayed for every Arcade
             * fight after it. Task_GameInit has copied it once the fight is
             * up: clear it then, so nothing of the debug fight remains. */
            if (g_fight_override && CurrentTask == 6) {
                Character2Override = -1;
                g_fight_override = 0;
            }
            if (g_dbg_saved.on && CurrentTask == 6)
                g_dbg_saved.fought = 1;
            if (g_dbg_saved.on && g_dbg_saved.fought && CurrentTask == 3
                && g_fight_p1 < 0) {
                if (!g_dbg_saved.keep) {
                    Character1 = g_dbg_saved.c1;
                    Character2 = g_dbg_saved.c2;
                    PLAYER1MODEL = g_dbg_saved.m1;
                    PLAYER2MODEL = g_dbg_saved.m2;
                    LevelSelect = g_dbg_saved.level;
                    GameMode = g_dbg_saved.mode;
                    Destiny = g_dbg_saved.destiny;
                    Stage = g_dbg_saved.stage;
                    printf("debug: fight over, %s vs %s and the mode put back\n",
                           char_name(Character1),
                           char_name(Character2));
                }
                if (dbg_fight_mode() >= 3) {    /* the debug menu's TAG TEAM ends with its fight */
                    extern int PortTag, PortSimul;
                    PortTag = PortSimul = 0;
                }
                g_dbg_saved.on = 0;
                DbgFightActive = 0;
                DbgPalette[0] = DbgPalette[1] = 0;      /* back to AUTO */
            }
        no_fight_yet:
            if (getenv("UMK3_SCREENS")) {
                const char *q = getenv("UMK3_SCREENS");
                while (q && *q) {
                    if (atol(q) == ticks && strchr(q, ':'))
                        jump_screen(parse_screen(strchr(q, ':') + 1));
                    q = strchr(q, ';');
                    if (q)
                        q++;
                }
            }
            {
                static long in_menu;
                in_menu = (CurrentTask == 3) ? in_menu + 1 : 0;
                if (g_screen_jump >= 0 && in_menu > 30 && PendingPush == -1) {
                    jump_screen(g_screen_jump);
                    g_screen_jump = -1;
                }
            }

            /* UMK3_LOG_P1=1: in a fight, every change of player one's
             * frame (Players +0x14) or of the engine's button word
             * (G +0x1c, TranslateJoybits' output), for input tests. */
            if (getenv("UMK3_LOG_P1") && CurrentTask == 6 && G) {
                extern char Players[];
                static long last_fr = -1, last_bits = -1, last_2 = -1;
                long fr = *(umk3_long *)(Players + 0x14), two = *(umk3_long *)(Players + 0x5f0 + 0x14);
                long bits = *(umk3_long *)((char *)G + 0x1c);
                extern umk3_long ButtonStates[7], JoystickState;
                if (two != last_2)
                    printf("tick %ld: p2 frame %ld\n", ticks, two);
                last_2 = two;
                if (fr != last_fr || bits != last_bits)
                    printf("tick %ld: p1 frame %ld bits %06lx btn %ld%ld%ld%ld%ld%ld%ld dial %ld keys %ld\n",
                           ticks, fr, bits, ButtonStates[0], ButtonStates[1],
                           ButtonStates[2], ButtonStates[3], ButtonStates[4],
                           ButtonStates[5], ButtonStates[6], JoystickState,
                           Player1NumButtons);
                last_fr = fr;
                last_bits = bits;
            }
            {
                /* Task_LoadGeneralData (task 1, once at boot) loads the
                 * saved settings again, after start_app, and put the saved
                 * layout back over the launcher's: buttons=6 played with
                 * five. Apply it again the tick the loading screen after
                 * it (task 8, boot order 0, 1, 8, 2) hands over. */
                static int was8, booted;
                void port_ini_put_buttons(int n);   /* settings_menu.c */
                if (!booted && was8 && CurrentTask != 8) {
                    booted = 1;
                    if (g_cfg_buttons == 5 || g_cfg_buttons == 6)
                        Settings[4] = g_cfg_buttons;
                }
                was8 = CurrentTask == 8;
                /* After that, the game's own menus (OPTIONS, the pause
                 * menu) change it: theirs is the layout from then on,
                 * kept in umk3.ini, and never put back by the launcher's
                 * (it was, at every loading screen: 5 and 6 swapped back) */
                /* Issue #253 (a Steam Deck: buttons=6, fights with five,
                 * the launcher's choice lost): only the menus' change is
                 * the player's (PortButtonsChosen, set by OPTIONS'
                 * NUMBER OF BUTTONS and the pause menu's). Anything else
                 * that leaves another count -- a replay's own settings
                 * (rb_setup), a settings file loaded again -- is put back
                 * to the layout chosen, and named in the log, instead of
                 * being written into umk3.ini as the player's. */
                extern int PortButtonsChosen;
                if (booted && !rp_playing() && (Settings[4] == 5 || Settings[4] == 6)
                    && Settings[4] != g_cfg_buttons
                    && (g_cfg_buttons == 5 || g_cfg_buttons == 6)) {
                    if (PortButtonsChosen) {
                        g_cfg_buttons = (int)Settings[4];
                        port_ini_put_buttons(g_cfg_buttons);
                    } else {
                        void mk3_set_four_button(long side, long four);
                        printf("buttons: %d set outside the menus (task %d), the layout "
                               "stays %d\n", (int)Settings[4], CurrentTask, g_cfg_buttons);
                        Settings[4] = g_cfg_buttons;
                        if (CurrentTask == 6 && !rb_active()) {
                            Player1NumButtons = g_cfg_buttons;
                            mk3_set_four_button(0, g_cfg_buttons != 6);
                        }
                    }
                }
                PortButtonsChosen = 0;
            }
            /* UMK3_LOG_FADE=1: every start of a screen fade, for finding
             * who starts one. FE_FadeAdd < 0 fades out, > 0 back in. */
            if (getenv("UMK3_LOG_FADE")) {
                static float last_add;
                static long  last_dq = -1;
                if (FE_FadeAdd != last_add || DontQuitAfterFade != last_dq)
                    printf("tick %ld: fade add %+.4f fade %.3f dontquit %ld task %d round summary %ld\n",
                           ticks, FE_FadeAdd, FE_Fade, DontQuitAfterFade,
                           CurrentTask, RoundSummary);
                last_add = FE_FadeAdd;
                last_dq = DontQuitAfterFade;
            }
            if (log_tasks && (CurrentTask != last_task
                              || FE_CurrentTask != last_fe)) {
                printf("tick %ld: task %d, front-end task %d\n",
                       ticks, CurrentTask, FE_CurrentTask);
                last_task = CurrentTask;
                last_fe = FE_CurrentTask;
            }
            acc -= 1.0 / 60.0;
            ticks++;
            g_tick = ticks;
            /* 0.5.2 (Mary: black for a second or two after the VS
             * screen): a tick that loaded -- the fight's init steps, a
             * stage, a menu's pictures -- is shown before the next one
             * runs. The catch-up ran the loading steps back to back in one
             * frame, 1.5-2 s with nothing presented. A fight's own ticks
             * stay well under this. */
            if (plat_time() - tick_t0 > 0.15 && !port_hdrig_skipped)
                break;
        }
        rgl_game_ms = plat_time() * 1000.0 - rgl_game_ms;
        plat_input_used();      /* the taps this frame's ticks have seen */
        plat_audio_update();
        render_present();
        photo_capture(vx, vy, vw, vh);  /* PHOTO MODE: a photo asked for */

        if (getenv("UMK3_SHOTS")) {
            static long done_upto = -1;
            const char *q = getenv("UMK3_SHOTS");
            while (q && *q) {
                long t = atol(q);
                if (t <= ticks && t > done_upto) {
                    char nm[40];
                    snprintf(nm, sizeof nm, "umk3-shot-%ld.ppm", t);
                    save_shot_as(nm, ww, wh);
                    done_upto = t;
                }
                q = strchr(q, ',');
                if (q)
                    q++;
            }
        }
        {   /* UMK3_STAGE_PREVIEW=<tick>[:list]: STAGE SELECT for a screenshot */
            static const char *sp;
            static int sp_read;
            if (!sp_read) { sp = getenv("UMK3_STAGE_PREVIEW"); sp_read = 1; }
            if (sp && ticks == atol(sp))
                stage_menu_preview(strstr(sp, "list") != NULL);
        }
        {   /* UMK3_VSRULES_PREVIEW=<tick>[:hint]: the local versus (GameMode
             * 6) and its VS RULES window, for a screenshot; with UMK3_SCREEN=27
             * the select screen under it. :hint leaves the window shut. */
            static const char *vp;
            static int vp_read;
            if (!vp_read) { vp = getenv("UMK3_VSRULES_PREVIEW"); vp_read = 1; }
            if (vp && ticks == atol(vp)) {
                GameMode = 6;
                if (!strstr(vp, "hint"))
                    vs_rules_open();
            }
        }
        if (shot_at > 0 && ticks >= shot_at) {
            save_shot(ww, wh);
            break;
        }
        mem_log();
        {   /* Discord Rich Presence: the game's state, sent when it changes;
             * never waits (discord_presence.c) */
            void presence_game_tick(double now);
            presence_game_tick(plat_time());
        }
        pace_work_end();
        port_smooth_frame();
        {   void tex_ahead_tick(void);
            tex_ahead_tick();
        }
        log_flush();            /* the session log, once a frame */
        {
            extern long InGame;         /* GameCode.c */
            rgl_in_fight = InGame != 0; /* DLSS 5's layers: menus are never the scene */
        }
        if (!plat_swap())
            break;
        pace_frame();
    }

    {
        void discord_presence_shutdown(void);
        void mplobby_leave_now(void);   /* mp_eos.c: out of a lobby, so its place empties at once */
        double t0 = plat_time();
        printf("exit: the loop left\n");
        mplobby_leave_now();
        printf("exit: lobby left, %.0f ms\n", (plat_time() - t0) * 1000.0);
        discord_presence_shutdown();
        printf("exit: discord, %.0f ms\n", (plat_time() - t0) * 1000.0);
        fflush(stdout);
#ifdef _WIN32
        if (neural_mod_loaded()) {
            /* port: with DLSS 5 loaded the Direct3D 12 device's release, with
             * the AIO add-on hooked into it, took 17 s, and the add-on's
             * unloading 5 s more: the closed game froze (Mary). The game's
             * own exit work is done by here (plat_close only releases the
             * renderer and the window); the atexit handlers (a replay being
             * written) and the files are finished by _cexit, and the process
             * ends without the release and the DLLs' unloading. */
            printf("exit: DLSS 5 loaded -- leaving without releasing the renderer\n");
            fflush(stdout);
            _cexit();
            TerminateProcess(GetCurrentProcess(), 0);
        }
#endif
        plat_close();
        printf("exit: window and renderer closed, %.0f ms\n", (plat_time() - t0) * 1000.0);
    }
    return 0;
}

/* A Patreon address in the system's browser: only the two kinds built
 * below, never text from a file as it is. */
static void port_open_url(const char *url)
{
#ifdef _WIN32
    char cmd[300];
    STARTUPINFOA si;
    PROCESS_INFORMATION pi;
    snprintf(cmd, sizeof cmd, "rundll32.exe url.dll,FileProtocolHandler %s", url);
    memset(&si, 0, sizeof si);
    si.cb = sizeof si;
    if (CreateProcessA(NULL, cmd, NULL, NULL, FALSE, 0, NULL, NULL, &si, &pi)) {
        CloseHandle(pi.hThread);
        CloseHandle(pi.hProcess);
    }
#else
    char cmd[300];
    snprintf(cmd, sizeof cmd, "xdg-open '%s' >/dev/null 2>&1 &", url);
    if (system(cmd) != 0)
        printf("about: could not open %s\n", url);
#endif
}

/* ABOUT > PC PORT's link: MaryNCRT Projects' Patreon. */
void port_open_patreon(void)
{
    port_open_url("https://www.patreon.com/cw/MaryNCRTProjects");
}

/* ABOUT > PC PORT's posts: one post, from the link patrons.txt gives
 * ("https://www.patreon.com/posts/<name>"). Only that form, and the post's
 * name only letters, digits, "-" and "_": nothing else reaches the shell. */
void port_open_patreon_post(const char *link)
{
    static const char pre[] = "https://www.patreon.com/posts/";
    char url[200];
    size_t i, n = sizeof pre - 1;
    if (!link || strncmp(link, pre, n) != 0 || !link[n] || strlen(link + n) > 120)
        return;
    for (i = n; link[i]; i++)
        if (!((link[i] >= 'a' && link[i] <= 'z') || (link[i] >= 'A' && link[i] <= 'Z')
              || (link[i] >= '0' && link[i] <= '9') || link[i] == '-' || link[i] == '_'))
            return;
    snprintf(url, sizeof url, "%s", link);
    port_open_url(url);
}
