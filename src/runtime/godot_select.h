/* godot_select.h -- the Godot version's own character select (godot/select.gd).
 * Port, not in the binary. Included at the end of FrontEnd.c, whose skins and
 * palettes it needs.
 *
 * The screen is Godot's: THE ROOFTOP in 3D, the roster, the outfits. The game
 * stays at its own Character Select under it (task 0x1b: the music, the fades
 * and what choosing a fighter sets), and draws one thing: the fighter, alone,
 * over nothing (alpha 0), seen by the camera Godot sees the roof with. Godot
 * lays that picture over the roof.
 *
 * It also makes the outfits' pictures: a frame asked for as a "shot" is that
 * fighter in that outfit and colour, standing, by a camera of its own. What the
 * last frame drew is godot_select_get(SEL_DRAWN).
 *
 * VERSUS (training for now, GameMode 6) chooses both here, one after the other
 * (SEL_SIDE), and its stage (godot/stages.gd), which the fight takes without
 * opening STAGE SELECT (stage_menu_preset). */

#include <math.h>
#include "tex_ahead.h"
#include "platform/godot_host.h"

__declspec(dllimport) void __stdcall Sleep(unsigned long ms);

enum {                                  /* godot_select_set; godot/select.gd has the same */
    SEL_WHO, SEL_OUTFIT, SEL_PALETTE, SEL_CONFIRM, SEL_BACK, SEL_WALK, SEL_VOICE,
    SEL_EYE = 8,                        /* 8..10 the eye, 11..13 what it looks at, from his feet, */
    SEL_FOV = 14,                       /* in Godot's axes, millimetres; its fov in hundredths */
    SEL_SHOT = 16, SEL_SHOT_WHO, SEL_SHOT_OUTFIT, SEL_SHOT_PALETTE,
    SEL_SIDE,                           /* VERSUS: who chooses, 0 player one, 1 the rival. CONFIRM is then the stage and one */
    SEL_EYE2,                           /* 21..26 VERSUS: the same eye from the feet of the one on the right */
    SEL_OTHER = 27,                     /* VERSUS: who stands across from the one who chooses, and one */
    SEL_N
};
enum { SEL_HERE, SEL_DRAWN, SEL_WALKING, SEL_OUTFIT_NOW, SEL_PALETTE_NOW, SEL_X, SEL_WHO_NOW, SEL_VERSUS, SEL_DRAWN2 };

void stage_menu_preset(int level);      /* debug_menu.c */
int  stage_menu_list(const char *path);

#define SEL_METRE (1.0f / 0.95f)        /* the game's units in one of Godot's metres */

extern float PortProjScale;
extern float limePerspectiveMatrix[16];
extern uint32_t walk_forward_info[];
void LIMEDS_SetCameraOrientation(float ex, float ey, float ez, float ax, float ay, float az,
                                 float ux, float uy, float uz);
void LIME_GLAPI glClearColor(float r, float g, float b, float a);
void rgl_sky_stage(const char *name, int loaded);
void port_mkx_stage(int on, float floor);
int  port_fe_walk_list(long who, long *out, int max);   /* Players.c */
int  port_hd_look(void);                /* mods.c: 1 HD, 0 the game's own, -1 none */
extern long port_fe_walk_who, port_fe_walk_fid;

static int   g_sel[SEL_N] = { -1 };
static int   g_sel_drawn = -1;
static int   g_sel_drawn2 = -1;         /* VERSUS: who was given away across from him */
static int   g_sel_who = -1;            /* the fighter given away last */
static int   g_sel_lit;                 /* the roof's light is on */
static float g_sel_x;                   /* how far he is from his place, in units; 0 there */
static float g_sel_step;                /* ticks since his last step's frame */
static int   g_sel_frame;
static int   g_sel_steps;               /* his walk begins */

static int sel_versus(void) { return GameMode == 6 && !PortTag; }
static int sel_side(void)   { return sel_versus() && g_sel[SEL_SIDE] == 1; }

int godot_select_here(void)
{
    return CurrentTask == 3 && (GameMode == 0 || sel_versus())
        && ((FE_CurrentTask == 0x1b) || (FE_CurrentTask == 0 && PendingPush == 0x1b));
}

static int tower_get(int k);              /* godot_tower.h */
int  godot_train_get(int k);              /* godot_trainer.h */
void godot_train_set(int k, int v);
int  godot_pads_get(int k);               /* game_main.c: VERSUS, whose each pad is */
void godot_pads_set(int k, int v);
int  godot_photo_get(int k);              /* godot_photo.h */
void godot_photo_set(int k, int v);
static int over_get(int k);               /* godot_over.h */
static void over_set(int k, int v);
int  godot_pause_get(int k);              /* godot_pause.h */
void godot_pause_set(int k, int v);
int  godot_settings_get(int k);           /* godot_settings.h */
void godot_settings_set(int k, int v);

void godot_select_set(int k, int v)
{
    if (k >= 200)
        godot_photo_set(k, v);
    else if (k >= 112)
        godot_train_set(k, v);
    else if (k >= 96)
        godot_pads_set(k, v);
    else if (k >= 80)
        godot_settings_set(k, v);
    else if (k >= 64)
        godot_pause_set(k, v);
    else if (k >= 48)
        over_set(k, v);
    if (k == 32)                        /* Godot's towers are over the game's */
        godot_tower = v;
    if (k >= 0 && k < SEL_N)
        g_sel[k] = v;
}

int godot_select_get(int k)
{
    int who = g_sel[SEL_WHO];

    if (k >= 200)
        return godot_photo_get(k);
    if (k >= 112)
        return godot_train_get(k);
    if (k >= 96)
        return godot_pads_get(k);
    if (k >= 80)
        return godot_settings_get(k);
    if (k >= 64)
        return godot_pause_get(k);
    if (k >= 48)
        return over_get(k);
    if (k >= 32)
        return tower_get(k);
    switch (k) {
    case SEL_HERE:       return godot_select_here();
    case SEL_DRAWN:      return g_sel_drawn;
    case SEL_WALKING:    return g_sel_x != 0.0f;
    case SEL_WHO_NOW:    return g_sel_who;
    case SEL_VERSUS:     return !sel_versus() ? 0 : godot_trainer ? 3 : PortPractice ? 1 : 2;   /* 1 training, 2 two players, 3 the finishers */
    case SEL_DRAWN2:     return g_sel_drawn2;
    case SEL_X:          return (int)(g_sel_x / SEL_METRE * 1000.0f);
    }
    if (who < 0 || who >= 27)
        return 0;
    if (k == SEL_OUTFIT_NOW)
        return PortSkinPick[sel_side()][who];
    return k == SEL_PALETTE_NOW ? *pick_of(sel_side(), who) : 0;
}

static void sel_text(FILE *f, const char *s)
{
    fputc('"', f);
    for (; s && *s; s++) {
        if (*s == '"' || *s == '\\')
            fputc('\\', f);
        if ((unsigned char)*s >= 32)
            fputc(*s, f);
    }
    fputc('"', f);
}

static const char *sel_base(int ch)
{
    return ch == 0x17 ? "NOOBSAIBOT" : ch == 0x1a ? "RAIN" : PlayerDefs[ch].texBase;
}

/* Who can be chosen, with his outfits and the palettes made for him: a file
 * Godot reads (a method here gives back numbers only). */
int godot_select_roster(const char *path)
{
    static const signed char order[] = { 15, 19, 1, 2, 3, 16, 18, 0, 17, 20, 21, 4, 23, 7, 6, 5, 8, 9, 26,
                                         10, 11, 12, 13, 14, 22 };
    FILE *f = fopen(path, "wb");
    size_t i;
    int k;
    const int side = sel_side();

    if (!f)
        return 0;
    fputs("[", f);
    for (i = 0; i < sizeof order; i++) {
        int ch = order[i], ids[SKINS_MAX], uids[SKINS_MAX], n, made;
        char key[128];

        n = skins_of(ch, ids);
        made = cp_of(ch, uids, SKINS_MAX);
        fprintf(f, "%s\n{\"who\":%d,\"id\":", i ? "," : "", ch);
        sel_text(f, sel_base(ch));
        fputs(",\"name\":", f);
        sel_text(f, ch == 0x16 ? "HUMAN SMOKE" : ch == 0x15 ? "CLASSIC SUB-ZERO" : ch == 0x1a ? "RAIN" : CharacterNames[ch]);
        key[0] = 0;
        if (mods_skin_hd(sel_base(ch)) > 0)     /* the model that stands in for his own */
            mods_skin_key(mods_skin_hd(sel_base(ch)), key, sizeof key);
        fprintf(f, ",\"outfit\":%d,\"palette\":%d,\"outfits\":[{\"id\":0,\"name\":\"\",\"key\":",
                PortSkinPick[side][ch], *pick_of(side, ch));
        sel_text(f, key);
        fprintf(f, ",\"colours\":%d}", pal_count(PlayerDefs[ch].texBase));
        for (k = 0; k < n; k++) {
            fprintf(f, ",{\"id\":%d,\"name\":", ids[k]);
            sel_text(f, mods_skin_title(ids[k]));
            fputs(",\"key\":", f);
            key[0] = 0;
            mods_skin_key(ids[k], key, sizeof key);
            sel_text(f, key);
            fprintf(f, ",\"colours\":%d}", mods_skin_colors(ids[k]));
        }
        fputs("],\"made\":[", f);
        for (k = 0; k < made; k++) {
            const CPAL *p = cp_find(uids[k]);
            if (!p)
                continue;
            fprintf(f, "%s{\"uid\":%d,\"skin\":%d,\"name\":", k ? "," : "", uids[k], p->from / 16);
            sel_text(f, p->name);
            fprintf(f, ",\"mark\":\"%.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %.2f %d\"}",
                    p->hue, p->sat, p->light, p->str1, p->hue2, p->sat2, p->light2, p->str2,
                    p->hue3, p->sat3, p->light3, p->str3, p->from);
        }
        fputs("]}", f);
    }
    fputs("\n]\n", f);
    return fclose(f) == 0;
}

static void sel_voice(long c)
{
    float v = MusicVol[Settings[3]] / 100.0f;
    long s;

    if (Settings[3] == 0)
        return;
    if (c == 23 && PortNoobVoice == -2)
        PortNoobVoice = lime_port_tune_exists("Sknoob.wav") ? limeLoadSound("Sknoob") : -1;
    if (c == 26 && PortRainVoice == -2)
        PortRainVoice = lime_port_tune_exists("Skrain.wav") ? limeLoadSound("Skrain") : -1;
    s = c == 23 ? PortNoobVoice : c == 26 ? PortRainVoice : c == 0x16 ? SFXHandle[0x48 / 4]
      : c == 0x15 ? SFXHandle[0x20 / 4] : SFXHandle[0x10 / 4] + c;
    if (s >= 0)
        limePlaySound(s, v, 1.0f, 0);
}

/* He walks in as he walks in a fight: his own steps, their ticks and his own
 * speed (walk_forward_info), so the feet hold the floor. An HD model takes
 * his last steps slower and comes to stand meanwhile, all in SEL_STOP ticks;
 * the game's own ends his walk on its last step, from which its stance goes. */
#define SEL_STOP 34.0f
void port_hdrig_select(int on, float units, float ease);     /* hd_rig.c: only while he is drawn here */
static float g_sel_pace = -1.0f, g_sel_ease;

static void sel_walk(long who, int hd)
{
    float per = PlayerDefs[who].scale * PlayerSize, stop;
    long fids[24];
    int n = port_fe_walk_list(who, fids, 24);
    long rate = (long)walk_forward_info[who * 2];
    float speed = (float)(int32_t)(walk_forward_info[who * 2 + 1] << 4) / 65536.0f * PlayerSize;
    float tick = 1.0f / limeFPSScaleFactor;

    port_fe_walk_fid = -1;
    g_sel_pace = g_sel_x == 0.0f ? -1.0f : 0.0f;
    g_sel_ease = hd ? SEL_STOP / 60.0f : 0.0f;
    if (g_sel_x == 0.0f)
        return;
    if (n < 2 || speed <= 0.0f || rate <= 0) {
        g_sel_x = 0.0f;
        return;
    }
    g_sel_step += tick;
    while (g_sel_step >= (float)rate) {
        g_sel_step -= (float)rate;
        g_sel_frame = (g_sel_frame + 1) % n;
    }
    if (g_sel_steps && !hd) {           /* from as far as his whole steps take */
        float all = speed * (float)rate * (float)n;
        g_sel_x = -all * ceilf(-g_sel_x / all - 0.25f);
        if (g_sel_x == 0.0f)
            g_sel_x = -all;
    }
    g_sel_steps = 0;
    stop = hd ? speed * SEL_STOP * 0.5f : 0.0f;
    if (-g_sel_x < stop)
        speed *= sqrtf(-g_sel_x / stop);
    g_sel_x += speed * tick;
    if (g_sel_x >= -0.001f) {
        g_sel_x = 0.0f;
        g_sel_pace = -1.0f;
        return;
    }
    g_sel_pace = speed * 60.0f / per;
    if (-g_sel_x < stop)                /* his stance already, his legs still going */
        return;
    port_fe_walk_who = who;
    port_fe_walk_fid = fids[g_sel_frame % n];
}

/* a text of the game's, UTF-16 with its mark first, as a line of JSON */
static void sel_game_text(FILE *f, long id)
{
    const unsigned short *u = (const unsigned short *)(const void *)GameText(id);

    fputc('"', f);
    if (id != -1 && u && *(const char *)u) {
        if (*u == 0xfeff)
            u++;
        for (; *u; u++) {
            unsigned c = *u;
            if (c == '"' || c == '\\')
                fputc('\\', f);
            if (c < 32)
                fputc(' ', f);
            else if (c < 0x80)
                fputc((int)c, f);
            else if (c < 0x800)
                fprintf(f, "%c%c", 0xc0 | c >> 6, 0x80 | (c & 63));
            else
                fprintf(f, "%c%c%c", 0xe0 | c >> 12, 0x80 | (c >> 6 & 63), 0x80 | (c & 63));
        }
    }
    fputc('"', f);
}

/* KOMBATANTS (godot/fighters.gd): what the game tells of each and how his story
 * ends, its own two pages of MORE (FE_Task_Bios, FE_Task_Endings) */
int godot_select_tales(const char *path)
{
    FILE *f = fopen(path, "wb");
    int i, n = 0;

    if (!f)
        return 0;
    fputs("{", f);
    for (i = 0; i < 27; i++) {
        if (BioText[i] == -1 && EndingsText[i] == -1)
            continue;
        fprintf(f, "%s\n\"%d\":{\"bio\":", n++ ? "," : "", i);
        sel_game_text(f, BioText[i]);
        fputs(",\"ending\":", f);
        sel_game_text(f, EndingsText[i]);
        fputs("}", f);
    }
    fputs("\n}\n", f);
    return fclose(f) == 0;
}

void rgl_catch(int on);

#define SEL_TURN 38.0f                  /* degrees */

static char sel_seen[27][64];           /* 1 his sheets are on their way, 2 they are here */
static double sel_since[27][64];
static int sel_warm;                    /* the stances' ring is filled */

/* His sheets are read by threads and go to the card a few a frame
 * (tex_ahead_tick). Until they are there he is not drawn: the one before him
 * stands on the roof, and the game, its music and the menu go on. */
static int sel_ready(long who, int outfit)
{
    double plat_time(void);
    int ids[SKINS_MAX], n = skins_of(who, ids), skin;
    char *seen;

    if (port_hd_look() == 1 && fe_hd(0, who))
        outfit = 0;
    skin = fe_hd(outfit > 0 && outfit <= n ? ids[outfit - 1] : 0, who) & 63;
    if (!skin)
        return 1;
    seen = &sel_seen[who][skin];
    if (!*seen) {
        *seen = 1;
        sel_since[who][skin] = plat_time();
        tex_ahead_skin(skin, sel_base((int)who));
    }
    if (*seen == 1 && (tex_ahead_skin_ready(skin) || plat_time() - sel_since[who][skin] > 6.0))
        *seen = 2;
    return *seen == 2;
}

/* give: to Godot, which draws him in its own scene, and not here; 2 the one on
 * the right, looking the other way, as the fight mirrors him (RenderPlayer) */
static void sel_draw(int give, int right, long who, int outfit, int palette, float x, const int *cam, int fov)
{
    char *ch = TheFECharacters + who * FE_CHARACTER_STRIDE;
    const PLAYERDEF *def = &PlayerDefs[who];
    int ids[SKINS_MAX], n = skins_of(who, ids), skin;
    void *lent, *P32 *anim;
    void *P32 own;
    float near_ = 1.0f - fminf(fabsf(x) / 0.6f, 1.0f), turn = -SEL_TURN * near_ * near_ * (3.0f - 2.0f * near_);  /* he walks in sideways */
    float scale = def->scale * PlayerSize, was = PortProjScale, base;

    if (port_hd_look() == 1 && fe_hd(0, who))   /* the HD models and the game's own are never mixed */
        outfit = 0;
    skin = fe_hd(outfit > 0 && outfit <= n ? ids[outfit - 1] : 0, who);
    lent = skin ? PortFESkinAnim(who, skin) : NULL;
    if (port_fe_walk_fid < 0 && !HaveFrameInList((const long *)(ch + 0x5f4), *(const long *)(ch + 0x664)))
        return;
    PortProjScale = 1.0f;
    LIMEDS_Set3dMode();
    base = fabsf(limePerspectiveMatrix[0] / limePerspectiveMatrix[11]);   /* its w is 2 z, not z */
    PortProjScale = base > 0.0f ? 1.0f / tanf(fov / 100.0f * 0.5f * 0.01745329f) / base : 1.0f;
    LIMEDS_Set3dMode();
    PortProjScale = was;
    SceneGroundOffset = 0.0f;
    ShadowOffset = 0.0f;
    LIMEDS_SetCameraOrientation(cam[0] * 0.001f * SEL_METRE, -cam[2] * 0.001f * SEL_METRE, cam[1] * 0.001f * SEL_METRE,
                                cam[3] * 0.001f * SEL_METRE, -cam[5] * 0.001f * SEL_METRE, cam[4] * 0.001f * SEL_METRE,
                                0.0f, 0.0f, 1.0f);

    *(long *)ch = who;
    GetCharacterOffsetPos((int)who, (limeVECTOR3 *)(ch + 0x5c8));
    *(float *)(ch + 0x5c8) = x;         /* his feet where Godot's roof has them (the old screen's are its own) */
    *(float *)(ch + 0x5cc) = 0.0f;
    *(float *)(ch + 0x5d0) = 0.0f;
    LIME_PushMatrix();
    glMatrixMode(0x1700);
    glLoadIdentity();
    glScalef(right ? -scale : scale, scale, scale);
    glRotatef(turn, 0.0f, 0.0f, 1.0f);  /* from the side, as he fights, towards who looks */
    glRotatef(90.0f, 1.0f, 0.0f, 0.0f);
    *(long *)(ch + 0x540) = right;
    limeGetCurrentModelMatrix((float *)(ch + 0x548));
    *(long *)(ch + 0x578) = *(const long *)(ch + 0x5c8);
    *(long *)(ch + 0x57c) = *(const long *)(ch + 0x5d0);
    *(long *)(ch + 0x580) = *(const long *)(ch + 0x5cc);
    LIME_PopMatrix(1);
    *(float *)(ch + 0x5d8) = 0.65f;
    *(float *)(ch + 0x5dc) = 0.65f;
    *(float *)(ch + 0x5e0) = 0.7f;
    *(float *)(ch + 0x5d4) = 1.0f;

    own = *(void *P32 *)(ch + 4);
    if (lent)
        *(void *P32 *)(ch + 4) = (void *P32)lent;
    anim = *(void *P32 *P32 *)(ch + 4);
    *(long *)(ch + 0x52c) = 0;
    *(void *P32 *)(ch + 0x528) = pal_sheet_of(0, palette > 0 ? palette : 1, who, anim[0x14 / 4], anim[0x24 / 4], 0);
    if (give)
        rgl_catch(1 + right);
    port_hdrig_select(give ? 1 + right : 3, g_sel_pace, g_sel_ease);
    RenderPlayer(ch, 1, 0);
    port_hdrig_select(0, 0.0f, 0.0f);
    if (give)
        rgl_catch(0);
    *(long *)(ch + 0x540) = 0;
    *(void *P32 *)(ch + 4) = own;
}

static void sel_light(int on)
{
    if (on == g_sel_lit)
        return;
    g_sel_lit = on;
    rgl_sky_stage("IPAD_ROOFTOP_LEVEL_SCENE", on);  /* THE ROOFTOP's own, as in a fight there */
    if (!on)
        port_mkx_stage(0, 0.0f);
}

/* The FATALITY TRAINER's FIGHT (FE_Task_FatalTrainer), its two as they are chosen here */
static void trainer_fight(int one, int two, int level)
{
    PortFTP1 = one;
    PortFTP2 = two;
    PortFTStage = level;
    PortFT = PortFTGo = 1;
    DbgPalette[0] = PortFightPalette(0, one, two);
    DbgPalette[1] = PortFightPalette(1, one, two);
    printf("trainer (godot): %s vs %s, stage %d, finisher %d\n", CharacterNames[one], CharacterNames[two], level, PortFTMove);
}

/* 0: Godot's screen is not over this one, the game's own is drawn */
static int PortGodotSelect(void)
{
    static const int face[7] = { 0, 1190, 4500, 0, 1060, 0, 3100 };
    long who = g_sel[SEL_WHO];
    int k, ready;
    const int vs = sel_versus(), side = sel_side();

    if (!godot_menu || (GameMode != 0 && !vs))
        return 0;
    if (vs && CharacterConfirmed != -1 && FE_FadeAdd == 0.0f && FE_Fade == 0.0f) {
        LevelSelect = GetNextLevel(LevelSelect);    /* chosen, and dark: FE_Task_Character_Select's way to the fight */
        vs_quiet();
        CurrentTask = 4;
        PortVsPending = 0;              /* Godot has shown both already: VERSUS (select.gd) */
        return 1;
    }
    g_sel_drawn = g_sel_drawn2 = -1;
    SetupLockedCharacters();
    if (g_sel[SEL_BACK]) {
        g_sel[SEL_BACK] = 0;
        if (PendingPop == -1 && FE_TaskStackPointer > 0) {
            PopFETaskDeferred();
            Character_SelectWait = 0;
            CharacterConfirmed = CharacterSelected = opponentCharacter = -1;
        }
    }
    if (who < 0 || who >= 27)
        return 1;
    if (g_sel[SEL_OUTFIT] >= 0) {
        PortSkinPick[side][who] = g_sel[SEL_OUTFIT];
        PortSkinTouched[side][who] = 1;
        g_sel[SEL_OUTFIT] = -1;
    }
    if (g_sel[SEL_PALETTE] >= 0) {
        *pick_of(side, who) = g_sel[SEL_PALETTE];
        g_sel[SEL_PALETTE] = -1;
    }
    if ((side ? opponentCharacter : CharacterSelected) != who
        || (vs ? PortPalette[side] : PortSoloPalette) != *pick_of(side, who))
        set_palette(side, 0, who, *pick_of(side, who));
    if (side)
        opponentCharacter = who;
    else
        CharacterSelected = who;
    if (g_sel[SEL_VOICE]) {
        if (g_sel[SEL_VOICE] == 1)
            sel_voice(who);
        else                            /* 2 and 3: the two sounds of the VS screen (PortVsGate) */
            vs_announce(g_sel[SEL_VOICE] == 2 ? -3 : -2);
        g_sel[SEL_VOICE] = 0;
    }
    ready = sel_ready(who, PortSkinPick[side][who]);
    if (ready && g_sel[SEL_WALK]) {              /* in from that many millimetres to his left */
        g_sel_x = -g_sel[SEL_WALK] * 0.001f * SEL_METRE;
        g_sel_step = 0.0f;
        g_sel_frame = 0;
        g_sel_steps = 1;
        g_sel[SEL_WALK] = 0;
    }
    if (!sel_warm) {
        /* the smoothing plays 40 ticks behind, from a ring of 64 that is empty
         * here (or a fight's): until it filled he stood in frame 0, a pose of
         * some move. His stance all through it, before anyone is drawn */
        int i;
        sel_warm = 1;
        port_fe_walk_fid = -1;
        for (i = 0; i < 64; i++)
            AnimateFECharacters(1.0f);
    }
    if (ready)
        sel_walk(who, port_hd_look() == 1 && fe_hd(0, who));
    FrameCompensationFE += 2.0f / limeFPSScaleFactor;
    while (FrameCompensationFE > 1.0f) {
        FrameCompensationFE -= 1.0f;
        AnimateFECharacters(1.0f);
    }

    sel_light(port_hd_look() == 1);
    limeSetColourMask(1, 1, 1, 1);
    limeEnableDepthWrites();
    glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
    glClear(0x4100);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    if (g_sel_lit)
        port_mkx_stage(1, 0.0f);
    k = g_sel[SEL_SHOT];
    if (k > 0 && g_sel[SEL_SHOT_WHO] >= 0 && g_sel[SEL_SHOT_WHO] < 27
        && !sel_ready(g_sel[SEL_SHOT_WHO], g_sel[SEL_SHOT_OUTFIT]))
        k = 0;                          /* asked again next frame: it stays set */
    if (k > 0) {
        long w = g_sel[SEL_SHOT_WHO];
        g_sel[SEL_SHOT] = 0;
        if (w >= 0 && w < 27)
            sel_draw(0, 0, w, g_sel[SEL_SHOT_OUTFIT], g_sel[SEL_SHOT_PALETTE], 0.0f, face, face[6]);
        g_sel_drawn = k;
    } else if (ready && g_sel[SEL_FOV] > 0) {
        sel_draw(1, side, who, PortSkinPick[side][who], *pick_of(side, who), g_sel_x, &g_sel[side ? SEL_EYE2 : SEL_EYE], g_sel[SEL_FOV]);
        g_sel_drawn = 0;
        g_sel_who = (int)who;
    }
    k = g_sel[SEL_OTHER] - 1;           /* the one across, standing there */
    if (vs && g_sel_drawn <= 0 && k >= 0 && k < 27 && g_sel[SEL_FOV] > 0 && sel_ready(k, PortSkinPick[!side][k])) {
        const float pace = g_sel_pace, ease = g_sel_ease;
        const long fid = port_fe_walk_fid;

        g_sel_pace = -1.0f;             /* he does not walk with the other */
        g_sel_ease = 0.0f;
        port_fe_walk_fid = -1;
        sel_draw(1, !side, k, PortSkinPick[!side][k], *pick_of(!side, k), 0.0f, &g_sel[side ? SEL_EYE : SEL_EYE2], g_sel[SEL_FOV]);
        g_sel_pace = pace;
        g_sel_ease = ease;
        port_fe_walk_fid = fid;
        g_sel_drawn2 = k;
    }
    if (g_sel_lit)
        port_mkx_stage(0, 0.0f);

    if (vs && godot_trainer && g_sel[SEL_CONFIRM] && side && CharacterSelected >= 0) {
        trainer_fight((int)CharacterSelected, (int)opponentCharacter, g_sel[SEL_CONFIRM] - 1);
        g_sel[SEL_CONFIRM] = 0;
        return 1;
    }
    if (vs && g_sel[SEL_CONFIRM] && FE_FadeAdd >= 0.0f && side && CharacterSelected >= 0) {
        stage_menu_preset(g_sel[SEL_CONFIRM] - 1);
        g_sel[SEL_CONFIRM] = 0;
        CharacterConfirmed = Character1 = CharacterSelected;
        Character2 = opponentCharacter;
        FE_FadeAdd = -0.033333335f;
        printf("select (godot): %s vs %s\n", PlayerDefs[Character1].texBase, PlayerDefs[Character2].texBase);
    }
    if (!vs && g_sel[SEL_CONFIRM] && FE_FadeAdd >= 0.0f && PendingPush == -1) {
        g_sel[SEL_CONFIRM] = 0;
        CharacterConfirmed = who;
        Character1 = who;
        PortArcadePalette = PortPaletteOf(0, who, -1);
        if (newGameFlag != 0) {
            Write_SaveData();
            PopulateTower();
            newGameFlag = 0;
        }
        TowerState = -1;
        PushFETaskDeferred(0x1c);
        printf("select (godot): %s, outfit %d, palette %d\n", PlayerDefs[who].texBase,
               PortSkinPick[0][who], *pick_of(0, who));
    }
    return 1;
}

/* the screen left: the roof's light goes with it */
void godot_select_rest(void)
{
    if (!(CurrentTask == 3 && FE_CurrentTask == 0x1b)) {
        g_sel_drawn = -1;               /* what it drew last is not him coming in again */
        g_sel_who = -1;
        sel_warm = 0;
        memset(sel_seen, 0, sizeof sel_seen);   /* a fight's load can let their sheets go */
    }
    if (g_sel_lit && !(CurrentTask == 3 && FE_CurrentTask == 0x1b))
        sel_light(0);
}

static const char *const sel_eyes_name[27] = {
    "KANO", "SONYA", "JAX", "NIGHTWOLF", "SUBZERO", "STRYKER", "SINDEL", "SEKTOR", "CYRAX",
    "KUNGLAO", "KABAL", "SHEEVA", "SHANGTSUNG", "LIUKANG", "SMOKE", "KITANA", "JADE", "MILEENA",
    "SCORPION", "REPTILE", "ERMAC", "OLDSUBZERO", "OLDSMOKE", "NOOBSAIBOT", "MOTARO", "SHAOKAHN", "RAIN",
};

/* The eyes of the fighter at `side` for the fight's bars (hud_bars.c), from
 * portraits/eyes/ (tools/art/hud_eyes.py): the HD model's in his colour, or,
 * for the game's own model, portraits/eyes/original/. The two are never mixed.
 * NULL when there is none: the fire burns alone. */
void *PortHudEyes(int side, long c1, long c2)
{
    int port_hd_look(void);
    int mods_skin_is_hd(int id);
    static struct { long c, c2; int look, skin, pal, age, known; void *t; } was[2];
    const long c = side ? c2 : c1;
    const int look = port_hd_look();
    int skin, pal, hd, i;
    char face[160], file[200], *dot;
    void *t = NULL;

    side &= 1;
    if (c < 0 || c >= 27)
        return NULL;
    if (was[side].known && was[side].c == c && was[side].c2 == c2 && was[side].look == look && ++was[side].age < 60)
        return was[side].t;             /* asked again once a second: a rematch in another colour */
    skin = fe_hd(PortFightSkin(side, c1, c2), c);
    pal = DbgFightActive ? DbgPalette[side] : PortFightPalette(side, c1, c2);
    was[side].age = 0;
    if (was[side].known && was[side].c == c && was[side].c2 == c2 && was[side].look == look
        && was[side].skin == skin && was[side].pal == pal)
        return was[side].t;
    hd = skin > 0 && mods_skin_is_hd(skin);
    for (i = skin > 0 && !hd ? 0 : 1; i < 3 && !t; i++) {
        if (i == 0) {                   /* an added outfit's own */
            mods_skin_portrait(skin, face, sizeof face);
            snprintf(file, sizeof file, "portraits/eyes/%s", strncmp(face, "portraits/", 10) == 0 ? face + 10 : face);
        } else {
            snprintf(file, sizeof file, "portraits/eyes/%s%s.png", hd ? "" : "original/",
                     sel_eyes_name[c]);
            if (i == 1 && pal >= 2 && pal <= 6 && (dot = strrchr(file, '.')) != NULL)
                snprintf(dot, 8, "_C%d.png", pal);
        }
        t = lime_load_extra_texture(file);
    }
    was[side].known = 1;
    was[side].c = c;
    was[side].c2 = c2;
    was[side].look = look;
    was[side].skin = skin;
    was[side].pal = pal;
    was[side].t = t;
    return t;
}

/* What the pause shows of a fighter (godot_pause.h): 1 when his model is an HD
 * one, his colour, and an added outfit's own picture. A partner who waits is
 * seen in his first outfit. */
extern long PLAYER1MODEL, PLAYER2MODEL;   /* GameCode.c */
int PortPictureOf(int side, long c, int in_play, char *own, int n, int *pal)
{
    int mods_skin_is_hd(int id);
    int skin = fe_hd(in_play ? PortFightSkin(side, PLAYER1MODEL, PLAYER2MODEL) : 0, c), hd;

    *pal = !in_play ? 1 : DbgFightActive ? DbgPalette[side] : PortFightPalette(side, PLAYER1MODEL, PLAYER2MODEL);
    hd = skin > 0 && mods_skin_is_hd(skin);
    own[0] = 0;
    if (skin > 0 && !hd)
        mods_skin_portrait(skin, own, (size_t)n);
    return hd;
}
