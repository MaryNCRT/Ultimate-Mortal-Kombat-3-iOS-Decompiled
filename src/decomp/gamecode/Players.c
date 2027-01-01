/*
 * Players.c — src/gamecode/Players.cpp
 *
 * 28 functions in the original. Verified against the oracle by
 * tests/test_gamecode2_diff.c.
 */

#include <stdint.h>
#include "lime_glapi.h"   /* the GL calls' calling convention */
#include <string.h>
#include <math.h>   /* memcpy, strcmp, strcpy */
#include <stdio.h>    /* sprintf */
#include <stdlib.h>   /* malloc, free: the bakes kept */
#include "../../runtime/smooth_models.h"   /* port: SMOOTH MODELS */
#include "../../runtime/skin_mats.h"       /* port: a modded skin's textures */
#include "../../runtime/mods.h"            /* port: skins that add */
#include "../../runtime/custom_palettes.h" /* port: CP_BASE, a player's own palette */
#include "../../runtime/xmas_hat.h"        /* port */
#include "../../runtime/hd_rig.h"          /* port: a model with its own skeleton */
#include "../../runtime/hd_hat.h"
#include "../../runtime/hd_spear.h"
#include "../../runtime/hd_statue.h"
#include "../../runtime/hd_smoke.h"
int rgl_shadow_active(void);            /* port: REAL-TIME SHADOWS, render/rgl.h */

typedef struct TEXTURE TEXTURE;
void limeDeleteTexture(TEXTURE *tex);

/* Only the one field this file touches is named. */
typedef struct PLAYER {
    uint8_t  _pad000[0x530];
    TEXTURE *P32 altCostume;         /* 0x530 */
} PLAYER;

void DumpAltCostume(PLAYER *p);


/* ----------------------------------------------------------- DumpAltCostume
 *
 * armv7 0x0005bef0, 24 bytes.
 *
 * Frees the alternate-costume texture and clears the pointer. The clear is
 * inside the guard, so a player who never had one is left alone rather than
 * written to -- and a second call after the first is a no-op rather than a
 * double free. Both of those fall out of `cbz` skipping the store as well as
 * the call, which is easy to lose when the guard is rewritten as an early
 * return.
 */
void DumpAltCostume(PLAYER *p)
{
    if (p->altCostume != NULL) {
        limeDeleteTexture(p->altCostume);
        p->altCostume = NULL;
    }
}


/* Declared here rather than pulled from a header gamecode does not have. */
extern long WantedFrames[];             /* 0x00295cd4, terminated by -1 */
int printf(const char *fmt, ...);


/* --------------------------------------------------------------------- Error
 *
 * armv7 0x0005c334, 20 bytes.  **Complete.**
 *
 *      mov r1, r0
 *      ldr r0, ="!!!!! FATAL ERROR: %s\n"
 *      blx _printf
 *      b   .                       <- 0x5c342 branches to ITSELF
 *
 * **It does not return, and it does not exit.** The last instruction is a
 * branch to its own address: a deliberate hang, with the message already
 * printed. On a 2011 iPhone that is a frozen screen and a watchdog kill, which
 * is a reasonable thing to do when there is no console to read.
 *
 * A port must not quietly turn this into a return. Anything calling Error()
 * has decided the process is finished, and callers are written on that
 * assumption -- there is no error path after the call because the original
 * never comes back from it.
 */
void Error(const char *msg)
{
    printf("!!!!! FATAL ERROR: %s\n", msg);
    for (;;)
        ;                           /* b 0x5c342 -- the branch is to itself */
}


/* ------------------------------------------------------------- WantThisFrame
 *
 * armv7 0x0005b9b4, 40 bytes.  **Complete.**
 *
 * Linear search of `_WantedFrames` for `frame`, with -1 ending the list.
 * Returns 1 on a hit and 0 otherwise.
 *
 * The disassembly reads oddly because the compiler peeled the first iteration:
 * the entry test loads [r2] and jumps straight into the comparison, and only
 * the loop body advances by 4 and re-checks for the terminator. Written as a
 * plain loop below, which is the same thing.
 */
int WantThisFrame(long frame)
{
    long i;

    for (i = 0; WantedFrames[i] != -1; i++)
        if (WantedFrames[i] == frame)
            return 1;
    return 0;
}


/* ----------------------------------------------------------- IsOstrichProblem
 *
 * armv7 0x0005bb1c, 40 bytes.  **Complete.**
 *
 *      ldr  r3, [r0]
 *      cmp  r3, #0xc               <- character 12 and no other
 *      bne  return 0
 *      ldr  r3, [r0, #0x51c]
 *      movw r2, #0x127             <- 295
 *      cmp  r3, r2
 *      beq  return 1
 *      ldr  r0, [r0, #0x520]
 *      cmp  r0, r2
 *      -> r0 = (equal)
 *
 * Character 12 with either of two adjacent fields equal to 295. The name is the
 * developers': something about that character's animation misbehaves and this
 * is the test that spots it. Which character 12 is, and what 295 indexes, are
 * not established here -- the shape of the test is, and inventing names for the
 * two fields would be inventing the finding.
 */
int IsOstrichProblem(PLAYER *p)
{
    const long *w = (const long *)p;

    if (w[0] != 12)
        return 0;
    if (w[0x51c / 4] == 295)
        return 1;
    return w[0x520 / 4] == 295;
}


/* `_FrameRemapTable` — 0x002003d4. Pairs of words, and the loop below gives its
 * length: it runs from the base to base + 0xe268 in steps of 8, so 7,245
 * entries of two words. */
#define FRAME_REMAP_ENTRIES  7245

extern long FrameRemapTable[FRAME_REMAP_ENTRIES][2];    /* 0x002003d4 */


/* ------------------------------------------------------- ClearAnimRemapTables
 *
 * armv7 0x0005b8dc, 40 bytes.  **Complete.**
 *
 *      movs r3, #0
 *      str  r3, [r2, #-0x8]        <- first word: 0
 *      subs r3, #1
 *      str  r3, [r2, #-0x4]        <- second word: -1
 *      adds r2, #8
 *
 * **The two words are cleared to different values**, and that is the point: 0
 * in the first and -1 in the second. `subs r3, #1` on a register holding zero
 * is how the compiler produced the -1 without a second literal, which is easy
 * to read past.
 *
 * A memset would put zero in both and quietly change what an empty entry means.
 */
void ClearAnimRemapTables(void)
{
    int i;

    for (i = 0; i < FRAME_REMAP_ENTRIES; i++) {
        FrameRemapTable[i][0] = 0;
        FrameRemapTable[i][1] = -1;
    }
}


typedef int EPLAYER;
typedef struct FRONTEND_CHARACTER FRONTEND_CHARACTER;
void Preload1Character(EPLAYER who, FRONTEND_CHARACTER *fe, long a, long b);


/* ------------------------------------------------------ PreloadGameCharacters
 *
 * armv7 0x0005ce74, 40 bytes.  **Complete.**
 *
 * Walks a -1 terminated list of player ids and preloads each one, passing NULL
 * for the front-end character and 0 for the third argument, with the caller's
 * argument going through unchanged as the fourth.
 *
 * `ldr r0, [r4, #4]!` is the advance: pre-indexed with writeback, so the
 * terminator check at the bottom sees the NEXT entry and the loop needs no
 * separate increment.
 */
void PreloadGameCharacters(const EPLAYER *list, long arg)
{
    long i;

    for (i = 0; list[i] != -1; i++)
        Preload1Character(list[i], 0, 0, arg);
}


/* **26, measured rather than assumed.** `_TheFECharacters` runs from 0x0020e634
 * to the next common symbol `_AllFramesTable` at 0x00218cc4 -- 0xa690 bytes,
 * which is 26 * 0x668 exactly. This said 25 until AnimateFECharacters was read:
 * its loop ends when the cursor reaches base + 0xa028, and the compare sits
 * AFTER the body, so slot 25 is processed. With 25 slots that would have been a
 * one-entry overrun in shipping code; with 26 it is simply the last entry. */
#define FE_CHARACTER_SLOTS  27  /* port: 27, Rain (26) */
#define FE_CHARACTER_STRIDE 0x668

typedef struct ANIMATEDCHARACTER {
    long        meshCount;      /* 0x00 */
    void       *P32 meshes;         /* 0x04  meshCount records of 0x58 */
    long        id;             /* 0x08  the character, for the frame gates */
    long        field0c;        /* 0x0c  nothing reads it */
    void       *P32 scene;          /* 0x10 */
    void       *P32 diffuse;        /* 0x14 */
    void       *P32 diffuseIce;     /* 0x18 */
    void       *P32 jadeGreen;      /* 0x1c  JADE only */
    void       *P32 sindelHair;     /* 0x20  SINDEL only */
    void       *P32 diffuse2;       /* 0x24  the lite path's second sheet */
    void       *P32 babality;       /* 0x28  may stay NULL */
    void       *P32 frameList;      /* 0x2c */
    void       *P32 skin;           /* 0x30 */
    void       *P32 bones;          /* 0x34 */
    const long *P32 meshbase;       /* 0x38  kept so it can be freed */
    const long *P32 meshTable;      /* 0x3c */
    const long *P32 meshNames;      /* 0x40 */
} ANIMATEDCHARACTER;            /* 0x44 = 68 bytes, the size limeMalloc asks */

int  FreeAnimatedCharacter(ANIMATEDCHARACTER *c);
static void twin_drop(ANIMATEDCHARACTER *c);    /* port */
void LIME_FreeScene(void *scene);

extern char TheFECharacters[FE_CHARACTER_SLOTS][FE_CHARACTER_STRIDE];  /* 0x0020e634 */


/* ------------------------------------------------------ FreeFrontEndCharacters
 *
 * armv7 0x0005bff8, 60 bytes.  **Complete.**
 *
 * Twenty-five slots of 0x668 bytes -- the loop runs from the base to base +
 * 0xa028 in steps of 0x668, which is where both numbers come from.
 *
 * Per slot, the character pointer lives at +4:
 *
 *      if (!c) continue
 *      if (c->scene) { LIME_FreeScene(c->scene); c->scene = 0; }
 *      FreeAnimatedCharacter(c)
 *
 * **The pointer is re-read from the slot after the scene is freed** (`ldr r2,
 * [r4, #4]` and again `ldr r0, [r4, #4]`), rather than being kept in a
 * register across the call. Transcribed as written: LIME_FreeScene taking a
 * path that could touch the slot is not something this function assumes it
 * cannot.
 */
void PortFESkinFree(void);              /* port: below */

void FreeFrontEndCharacters(void)
{
    int i;

    PortFESkinFree();                   /* port: the added skins' fighters */

    for (i = 0; i < FE_CHARACTER_SLOTS; i++) {
        void *P32 *slot = (void *P32 *)(TheFECharacters[i] + 4);
        void *P32 *c = (void *P32 *)*slot;

        if (c == 0)
            continue;

        if (c[0x10 / 4] != 0) {
            LIME_FreeScene(c[0x10 / 4]);
            ((void *P32 *)*slot)[0x10 / 4] = 0;
        }
        FreeAnimatedCharacter((ANIMATEDCHARACTER *)*slot);
    }
}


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
void Load1Character(PLAYER *p, EPLAYER who, FRONTEND_CHARACTER *fe, long a, long b);


/* ---------------------------------------------------------- LoadGameCharacter
 *
 * armv7 0x0005cd70, 48 bytes.  **Complete.**
 *
 *      Load1Character(p, def[0], fe, 0, arg)
 *      p->[0x5e8] = 0
 *      p->[0]     = def[0]
 *      p->[0x5ec] = -1
 *      p->[0x530] = 0
 *
 * **`def[0]` is re-read from memory after the call** rather than kept in a
 * register, so Load1Character is allowed to change it and the value stored into
 * the player is whatever it holds afterwards. Caching it would be a different
 * program.
 *
 * +0x5ec starts at -1, the same "nobody" sentinel GameCodeInit uses for the
 * camera. +0x530 is the alt-costume texture DumpAltCostume frees, cleared here
 * so a freshly loaded character never inherits the previous one's.
 */
void LoadGameCharacter(PLAYER *p, const PLAYERDEF *def,
                       FRONTEND_CHARACTER *fe,
                       long arg)
{
    long *pw = (long *)p;
    const long *dw = (const long *)def;

    Load1Character(p, (EPLAYER)dw[0], fe, 0, arg);

    pw[0x5e8 / 4] = 0;
    pw[0]         = dw[0];          /* re-read, not cached across the call */
    pw[0x5ec / 4] = -1;
    pw[0x530 / 4] = 0;              /* the alt costume DumpAltCostume frees */
}


#define PRELOAD_STRIDE 0x5f4

extern int  NumPreloadedCharacters;     /* 0x00171358 */
extern char PreloadedCharacters[][PRELOAD_STRIDE];  /* 0x0028bc10 */
int IsAFrameVisible(ANIMATEDCHARACTER *c, long frame);


/* -------------------------------------------------------------- IsFrameVisible
 *
 * armv7 0x0005ba54, 68 bytes.  **Complete.**
 *
 *      if (c->field8 == 12 && (a == 295 || b == 295))
 *          return 0
 *      return IsAFrameVisible(c, b) | IsAFrameVisible(c, a)
 *
 * **The same 12 and 295 that IsOstrichProblem tests**, in a different file and
 * for a different purpose: that one asks whether a player is in the broken
 * state, this one refuses to draw the frame. Two functions independently
 * special-casing the same character and the same id says 295 is a real frame
 * that character 12 must not show, not a coincidence of constants.
 *
 * Note the argument order in the tail call: `b` is tested first, then `a`. The
 * OR makes it irrelevant to the result and it is transcribed as written.
 */
int IsFrameVisible(ANIMATEDCHARACTER *c, long a, long b)
{
    if (((const long *)c)[2] == 12 && (a == 295 || b == 295))
        return 0;

    return IsAFrameVisible(c, b) | IsAFrameVisible(c, a);
}


/* ------------------------------------------------- FreePreloadedCharacters
 *
 * armv7 0x0005c038, 56 bytes.  **Complete.**
 *
 * Frees the character at +8 of each of `NumPreloadedCharacters` slots, stride
 * 0x5f4, then zeroes the count.
 *
 * **The count is re-read from memory every iteration** (`mov r3, r6; add r3,
 * pc; ldr r3, [r3]`) rather than held in a register, so FreeAnimatedCharacter
 * is allowed to change it and the loop would notice. Hoisting it is the obvious
 * optimisation and it is a different program.
 */
void FreePreloadedCharacters(void)
{
    int i;

    if (NumPreloadedCharacters == 0)
        return;

    for (i = 0; i != NumPreloadedCharacters; i++)
        FreeAnimatedCharacter(*(ANIMATEDCHARACTER *P32 *)
                              (PreloadedCharacters[i] + 8));

    NumPreloadedCharacters = 0;
}


/* --------------------------------------------------- HavePreloadedCharacter
 *
 * armv7 0x0005b90c, 84 bytes.  **Complete.**
 *
 * Linear search of the preloaded slots for one whose first word is `who`,
 * returning the ANIMATEDCHARACTER at +8 of that slot, or NULL.
 *
 * The stride is built out of shifts rather than a multiply: `i*12`, then
 * `(i*12) << 7` for `i*1536`, then a subtract for `i*1524` -- 0x5f4, the same
 * stride FreePreloadedCharacters walks.
 *
 * The compiler peeled the first comparison, which is why slot 0 is tested
 * before the loop and the loop body starts at slot 1.
 */
ANIMATEDCHARACTER *HavePreloadedCharacter(EPLAYER who)
{
    int i;

    for (i = 0; i < NumPreloadedCharacters; i++)
        if (*(const long *)PreloadedCharacters[i] == (long)who)
            return *(ANIMATEDCHARACTER *P32 *)(PreloadedCharacters[i] + 8);

    return 0;
}


#define PLAYER_STRIDE  0x5f0

extern ANIMATEDCHARACTER *OrigLoadedPlayers[2];  /* 0x00295ccc */
extern char Players[];                           /* 0x001fa4d4 */


/* --------------------------------------------------------- FreeLevelCharacters
 *
 * armv7 0x0005c080, 68 bytes.  **Complete.**
 *
 *      FreePreloadedCharacters()
 *      if (OrigLoadedPlayers[0]) FreeAnimatedCharacter(it)
 *      if (OrigLoadedPlayers[1]) FreeAnimatedCharacter(it)
 *      OrigLoadedPlayers[1] = 0
 *      OrigLoadedPlayers[0] = 0                <- cleared in that order
 *      if (Players[0xb20]) DumpAltCostume(&Players[0x5f0])
 *
 * **The last test cross-checks two numbers from elsewhere in the file.** It
 * reads `Players + 0xb20` and, if set, calls DumpAltCostume on `Players +
 * 0x5f0`. 0xb20 - 0x5f0 = 0x530, which is exactly the field LoadGameCharacter
 * clears and DumpAltCostume frees. So the PLAYER stride is 0x5f0 and the alt
 * costume lives at +0x530 -- three functions in agreement, none of which
 * mentions the other.
 *
 * Only player TWO is checked. Player one's alt costume is not dumped here.
 */
void FreeLevelCharacters(void)
{
    FreePreloadedCharacters();

    if (OrigLoadedPlayers[0])
        FreeAnimatedCharacter(OrigLoadedPlayers[0]);
    if (OrigLoadedPlayers[1])
        FreeAnimatedCharacter(OrigLoadedPlayers[1]);

    OrigLoadedPlayers[1] = 0;
    OrigLoadedPlayers[0] = 0;

    /* player two only: 0x5f0 + 0x530 = 0xb20 */
    if (*(const long *)(Players + PLAYER_STRIDE + 0x530) != 0)
        DumpAltCostume((PLAYER *)(Players + PLAYER_STRIDE));
}


extern int *DoIntroPtr;                 /* pointer slot -> 0x0014e1c0 */
extern int *CurrentTaskPtr;             /* pointer slot -> 0x00150590 */


/* ------------------------------------------------------------- IsLiaProblem
 *
 * armv7 0x0005ba98, 132 bytes.  **Complete.**
 *
 *      if (DoIntro)          return 0
 *      if (CurrentTask == 3) return 0
 *      if (p->field00 != 6)  return 0
 *      return  p->field51c is one of {0xf1, 0x101, 0x105, 0xf8, 0xf9}
 *           || p->field520 is one of the same five
 *
 * **The same shape as IsOstrichProblem, one character over.** That one tests
 * character 12 against a single id; this tests character 6 against five, in the
 * same two adjacent fields at +0x51c and +0x520, and IsFrameVisible tests the
 * pair again from a third file. Four functions, three files, one pattern: a
 * character id plus an animation id, checked in two neighbouring slots.
 *
 * The two extra guards are this one's own. It gives up during the intro and
 * during task 3, so whatever "the Lia problem" is, it is a fight-time artefact
 * and the code that asks about it runs in both places.
 *
 * The compiler built each set of comparisons as `ite` pairs OR-ed together
 * rather than a switch, which is why the disassembly reads as arithmetic.
 */
int IsLiaProblem(PLAYER *p)
{
    const long *w = (const long *)p;
    long a, b;

    if (*DoIntroPtr != 0)
        return 0;
    if (*CurrentTaskPtr == 3)
        return 0;
    if (w[0] != 6)
        return 0;

    a = w[0x51c / 4];
    if (a == 0xf1 || a == 0x105 || a == 0xf8 || a == 0xf9 || a == 0x101)
        return 1;

    b = w[0x520 / 4];
    return (b == 0xf1 || b == 0x105 || b == 0xf8 || b == 0xf9 || b == 0x101);
}


/* ---------------------------------------------------- CreateFramesWeWantFromFIDs
 *
 * armv7 0x0005b960, 84 bytes.  **Complete.**
 *
 *      n = 0
 *      while (fids[n] != -1) {
 *          v = 0
 *          if (FrameRemapTable[fids[n]][0] == who
 *              && FrameRemapTable[fids[n]][1] != -1)
 *              v = FrameRemapTable[fids[n]][1]
 *          out[n] = v
 *          n++
 *      }
 *      out[n] = -1
 *      return n
 *
 * Translates a -1 terminated list of frame IDs into the frames THIS character
 * actually has, writing 0 where it has none.
 *
 * **Both halves of the remap pair are checked, and 0 is the miss value while -1
 * is the terminator.** ClearAnimRemapTables fills the table with exactly that
 * pair -- 0 in the first word, -1 in the second -- so an entry nobody has
 * claimed fails the first test and an entry claimed but not resolved fails the
 * second. Two functions in two files agreeing on what an empty slot looks like.
 *
 * The output list is always terminated, including when the input was empty:
 * the -1 store is past the loop, not inside it.
 */
/* Port, not in the binary: whose frames a fighter plays. Rain (26) is drawn
 * on Scorpion's model and frame list (docs/research/RAIN.md), so the frame
 * ids are Scorpion's and the remap's owner word stays Scorpion's (0x12):
 * one fight can have both, and a second claim on the same ids would leave
 * the first fighter's frames unresolved. */
#define PORT_FRAME_OWNER(w) ((long)(w) == 26 ? 0x12L : (long)(w))

long CreateFramesWeWantFromFIDs(long *out, EPLAYER who, const long *fids)
{
    long n = 0;

    while (fids[n] != -1) {
        long fid = fids[n];
        long v = 0;

        if (FrameRemapTable[fid][0] == PORT_FRAME_OWNER(who) &&
            FrameRemapTable[fid][1] != -1)
            v = FrameRemapTable[fid][1];

        out[n] = v;
        n++;
    }
    out[n] = -1;                        /* always, even for an empty input */
    return n;
}


typedef struct limeVECTOR3 limeVECTOR3;


typedef struct limeVECTOR2 limeVECTOR2;
typedef struct SKININFO SKININFO;
typedef struct BONESINFO BONESINFO;

extern limeVECTOR2   *RenderUVs;        /* slot -> 0x003498c8 */
extern unsigned char *RenderRGBs;       /* slot -> 0x00366d88 */

void GenerateMatrices(char *dst, BONESINFO *bones, long a, long b, float t,
                      long arg);
/* Returns a byte count. It was declared `void` here until LoadAnimatedCharacter
 * was read and turned out to use the result -- and `mov r0, r4` does sit
 * immediately before the epilogue at 0x00060f58. The same trap as the seven
 * other wrong types in this project: a signature written from a call site that
 * happened to ignore what came back. */
long DrawSkinnedMesh2(SKININFO *skin, unsigned a, unsigned b, long c,
                      limeVECTOR3 *out, limeVECTOR2 *uv, unsigned char *rgb,
                      long d, long e);


/* ------------------------------------- GenerateFrameVertsBySkinning / ...SKIN2
 *
 * armv7 0x0005c118 and 0x0005c0d8, 84 and 64 bytes.  **Complete.**
 *
 * Two thin wrappers over DrawSkinnedMesh2, sharing the same three globals --
 * `_RenderUVs` and `_RenderRGBs` for the output arrays -- and differing in one
 * thing: **the plain version poses the skeleton first and SKIN2 does not.**
 *
 *      GenerateFrameVertsBySkinning:
 *          GenerateMatrices(c->[0x3c], c->[0x34], a, b, t, c->[0x40])
 *          DrawSkinnedMesh2(c->[0x30], 0, 0, 0, out, RenderUVs, RenderRGBs,
 *                           c->[4][0], 0)
 *
 *      GenerateFrameVertsBySkinningSKIN2:
 *          DrawSkinnedMesh2(*(c->[0x30]), 0, 0, 0, out, RenderUVs, RenderRGBs,
 *                           c->[4][2], 0)
 *
 * Two differences beyond that, and both are easy to read past:
 *
 *  - SKIN2 **dereferences** +0x30 one level further (`ldr r3, [r0,#0x30]` then
 *    `ldr r2, [r3]`) where the plain one passes it straight through. So +0x30
 *    holds a pointer to a pointer for the second skin and a pointer for the
 *    first, or the two skins live at different depths of the same field.
 *
 *  - the eighth argument comes from `c->[4][0]` in one and `c->[4][2]` in the
 *    other -- offsets 0 and 8 of the same sub-structure.
 *
 * A port that shares one body between them has to keep both differences, and
 * neither is visible from the names.
 */
extern char MatrixPalette2[];            /* port: lime_globals.c */
void GenerateFrameVertsBySkinning(ANIMATEDCHARACTER *c, long a, long b,
                                  float t, limeVECTOR3 *out)
{
    char *P32 *w = (char *P32 *)c;
    const long *n = (const long *)c;

    GenerateMatrices(w[0x3c / 4], (BONESINFO *)w[0x34 / 4], a, b, t,
                     n[0x40 / 4]);
    port_hdrig_pose(w[0x30 / 4], a, MatrixPalette2, 150);           /* port */

    DrawSkinnedMesh2((SKININFO *)w[0x30 / 4], 0, 0, 0, out,
                     RenderUVs, RenderRGBs,
                     ((const long *)w[4 / 4])[0], 0);
}

void GenerateFrameVertsBySkinningSKIN2(ANIMATEDCHARACTER *c, long a, long b,
                                       float t, limeVECTOR3 *out)
{
    char *P32 *w = (char *P32 *)c;

    (void)a;
    (void)b;
    (void)t;                            /* no pose: SKIN2 skips GenerateMatrices */

    DrawSkinnedMesh2(*(SKININFO *P32 *)w[0x30 / 4], 0, 0, 0, out,
                     RenderUVs, RenderRGBs,
                     ((const long *)w[4 / 4])[2], 0);
}


void limeFree(void *p);


#define ANIM_ENTRY_STRIDE 0x58

void  LIME_FreeSkin(void *skin);
void  LIME_FreeBones(void *bones);
void  LIME_FreeMeshSetTextures(void *set);
void  LIME_FreeScene(void *scene);
int   LIME_SceneExists(void *scene);


/* ------------------------------------------------------- FreeAnimatedCharacter
 *
 * armv7 0x0005bf08, 240 bytes.  **Complete.**
 *
 * Two loops' worth of frees, and three details make it worth reading rather
 * than skimming.
 *
 * **The per-entry loop runs n-1 times, not n.** `subs r3, #1; cmp r3, r6; bne`
 * -- so the LAST entry of the array is never processed, and when n == 1 the
 * loop is skipped entirely by the `cmp r3, #1; beq` at the top. Whatever the
 * final entry is, it is not owned by this character.
 *
 * **Four of the six per-entry frees happen only on entry ZERO.** +0x1c, +0x20,
 * +0x2c and +0x30 are guarded by `cbnz r6` on the loop index; +0x24 and +0x34
 * are freed for every entry. So two of the pointers are shared across entries
 * and only the first one owns them.
 *
 * **The entry base is re-read from `c->[4]` after every free.** Not cached in a
 * register across the calls, which is transcribed as written: limeFree is
 * allowed to move it.
 *
 * The scene is freed only if LIME_SceneExists agrees -- reference counting, the
 * same the loader does on the way in -- and its meshset textures go first.
 *
 * Returns 1 unconditionally. No caller in this tree checks it.
 */
int FreeAnimatedCharacter(ANIMATEDCHARACTER *c)
{
    char  *base = (char *)c;
    long   n    = *(const long *)base;
    long   i;

    twin_drop(c);                       /* port */
    for (i = 0; n != 1 && i < n - 1; i++) {
        char *e;

        e = *(char *P32 *)(base + 4) + i * ANIM_ENTRY_STRIDE;
        if (*(void *P32 *)(e + 0x24)) limeFree(*(void *P32 *)(e + 0x24));

        if (i == 0) {                   /* entry zero owns these two */
            e = *(char *P32 *)(base + 4) + i * ANIM_ENTRY_STRIDE;
            if (*(void *P32 *)(e + 0x1c)) limeFree(*(void *P32 *)(e + 0x1c));
            e = *(char *P32 *)(base + 4) + i * ANIM_ENTRY_STRIDE;
            if (*(void *P32 *)(e + 0x20)) limeFree(*(void *P32 *)(e + 0x20));
        }

        e = *(char *P32 *)(base + 4) + i * ANIM_ENTRY_STRIDE;
        if (*(void *P32 *)(e + 0x34)) limeFree(*(void *P32 *)(e + 0x34));

        if (i == 0) {                   /* and these two */
            e = *(char *P32 *)(base + 4) + i * ANIM_ENTRY_STRIDE;
            if (*(void *P32 *)(e + 0x2c)) limeFree(*(void *P32 *)(e + 0x2c));
            e = *(char *P32 *)(base + 4) + i * ANIM_ENTRY_STRIDE;
            if (*(void *P32 *)(e + 0x30)) limeFree(*(void *P32 *)(e + 0x30));
        }
    }

    if (*(void *P32 *)(base + 0x2c)) limeFree(*(void *P32 *)(base + 0x2c));
    LIME_FreeSkin(*(void *P32 *)(base + 0x30));
    LIME_FreeBones(*(void *P32 *)(base + 0x34));
    limeFree(*(void *P32 *)(base + 0x38));
    limeFree(*(void *P32 *)(base + 4));

    /* six textures, each only if present */
    if (*(TEXTURE *P32 *)(base + 0x14)) limeDeleteTexture(*(TEXTURE *P32 *)(base + 0x14));
    if (*(TEXTURE *P32 *)(base + 0x18)) limeDeleteTexture(*(TEXTURE *P32 *)(base + 0x18));
    if (*(TEXTURE *P32 *)(base + 0x1c)) limeDeleteTexture(*(TEXTURE *P32 *)(base + 0x1c));
    if (*(TEXTURE *P32 *)(base + 0x20)) limeDeleteTexture(*(TEXTURE *P32 *)(base + 0x20));
    if (*(TEXTURE *P32 *)(base + 0x24)) limeDeleteTexture(*(TEXTURE *P32 *)(base + 0x24));
    if (*(TEXTURE *P32 *)(base + 0x28)) limeDeleteTexture(*(TEXTURE *P32 *)(base + 0x28));

    if (LIME_SceneExists(*(void *P32 *)(base + 0x10))) {
        LIME_FreeMeshSetTextures(
            *(void *P32 *)(*(char *P32 *)(base + 0x10) + 0x80));
        LIME_FreeScene(*(void *P32 *)(base + 0x10));
    }

    limeFree(c);
    return 1;                           /* always; nothing checks it */
}


/* An ANIMATEDCHARACTER as far as IsAFrameVisible reaches. The frame stride is
 * 88 bytes and the compiler spells it out rather than multiplying:
 * `r1*12 - r1` shifted left three, which is 88. */
#define ANIMCHAR_FRAME_STRIDE  88

/* ----------------------------------------------------------- IsAFrameVisible
 *
 * armv7 0x0005b9dc, 120 bytes.  **Complete.**
 *
 * Whether one frame of one character may be drawn. Three things decide it, and
 * two of them are hardcoded per-character hacks:
 *
 *      character 3, frame 290   ->  NEVER visible
 *      character 6, frame 365   ->  ALWAYS visible
 *      otherwise                ->  read the frame own flags
 *
 * `c[2]` -- offset +8 -- is the character id. That was already established by
 * IsFrameVisible above, which special-cases character 12 and frame 295 for a
 * different purpose. **Three separate per-character frame exceptions across the
 * two functions**: 3/290, 6/365 and 12/295. None of them is derivable from
 * data; they are patches somebody made late and they have to be carried across.
 *
 * The general path clamps the frame id twice over: negatives to zero
 * (`bic r3, r1, r1, asr #31`), and anything past `c[0] - 2` down to that. Note
 * **minus two**, not minus one -- the last frame is not reachable here at all.
 *
 * Then, of the frame record at `c[1] + idx * 88`:
 *
 *      +0x18 == 1                          ->  visible
 *      else if *(void**)c[0x30/4] == NULL  ->  not visible
 *      else                                ->  visible if +0x28 == 1
 *
 * So the second flag is only consulted when the pointer at +0x30 has something
 * behind it -- a second table that may not be loaded.
 */
int IsAFrameVisible(ANIMATEDCHARACTER *c, long frame)
{
    const long *a = (const long *)c;
    long count = a[0];
    /* The fields at +4 and +0x30 are POINTERS in a 32-bit image, and `long` is
     * how the rest of this file reaches a record it has no struct for. The
     * uintptr_t hop is what keeps that honest on a 64-bit host; it is not a
     * reinterpretation of the data. */
    const char *frames = (const char *)(uintptr_t)(unsigned long)a[1];
    long id = a[2];
    long idx;
    const long *f;

    if (frame == 290 && id == 3)
        return 0;                       /* the hack, first */
    if (frame == 365 && id == 6)
        return 1;

    idx = (frame < 0) ? 0 : frame;      /* bic rN, rN, rN asr #31 */
    if (idx >= count - 2)
        idx = count - 2;

    f = (const long *)(frames + idx * ANIMCHAR_FRAME_STRIDE);

    if (f[0x18 / 4] == 1)
        return 1;

    if (*(void *P32 *)(uintptr_t)(unsigned long)a[0x30 / 4] == 0)
        return 0;

    return f[0x28 / 4] == 1;
}


/* `_PlayerDefs` -- 0x00170950, **52 bytes** an entry. Three functions now spell
 * that stride out the same way, `(n*16 - n*4 + n) << 2`, which is 13 << 2.
 *
 * Word 0 is the character id. The seven words from +0x18 to +0x30 are asset
 * name pointers; Load1Character passes all seven on and the ORDER it passes
 * them in is not the order they sit in. */
extern const PLAYERDEF PlayerDefs[];   /* 0x00170950, 26 entries */
#define PLAYERDEF_STRIDE  52

/* `_Players` -- 0x001fa4d4, and the second player is at +0x5f0. */
#define PLAYER_STRIDE  0x5f0

ANIMATEDCHARACTER *LoadAnimatedCharacter(char *a, char *b, char *c, char *d,
                                         char *e, char *f, char *g,
                                         EPLAYER who, FRONTEND_CHARACTER *fe,
                                         long p, long q, long r);


/* ------------------------------------------------------------ Load1Character
 *
 * armv7 0x0005ccec, 132 bytes.  **Complete.**
 *
 * Unpacks one PLAYERDEF into the twelve-argument LoadAnimatedCharacter call and
 * hangs the result off the player.
 *
 * **The seven asset names are not passed in memory order.** The def holds them
 * at +0x18 through +0x30 and they go out as
 *
 *      +0x30, +0x24, +0x20, +0x18, +0x28, +0x2c, +0x1c
 *
 * There is no pattern to recover and no way to guess it back; it is transcribed
 * from the register assignments and it has to stay exactly this.
 *
 * **The EPLAYER handed to LoadAnimatedCharacter is `def[0]`, not the `who` this
 * function was called with.** The caller argument is used only to index the
 * table and then to stamp the loaded character. Normally the two agree -- but
 * nothing here makes them, and the code goes out of its way to read the def.
 *
 * The tenth argument is a hardcoded 1; only the fifth argument of this function
 * reaches the twelfth.
 *
 * Afterwards:
 *
 *      p->anim   = result          (+0x04)
 *      result[8] = who             (+0x08)
 *
 * **That +0x08 store is where the character id in an ANIMATEDCHARACTER comes
 * from** -- the same field IsAFrameVisible and IsFrameVisible read to decide
 * their per-character frame exceptions. Written here, read there.
 */
void Load1Character(PLAYER *p, EPLAYER who, FRONTEND_CHARACTER *fe,
                    long a, long b)
{
    const PLAYERDEF *def = &PlayerDefs[who];
    ANIMATEDCHARACTER *c;

    c = LoadAnimatedCharacter(def->scene, def->skin, def->bones,
                              def->lighting, def->skinAnim, def->texBase,
                              def->frameList,
                              (EPLAYER)def->id, fe, a, 1, b);

    ((long *)p)[1] = (long)(uintptr_t)c;    /* p->anim, +0x04 */
    c->id = who;                   /* the character id, +0x08 */
}


void LoadGameCharacterCheckCache(PLAYER *p, const PLAYERDEF *def,
                                 FRONTEND_CHARACTER *fe);
int  puts(const char *s);
void LoadAllFramesTXT(void);


/* ------------------------------------------------ LoadGameCharacterCheckCache
 *
 * armv7 0x0005ce9c, 136 bytes.  **Complete.**
 *
 * LoadGameCharacter with two cache lookups in front of it:
 *
 *      printf("loading character %s...\n", def->name)
 *
 *      1. if OrigLoadedPlayers[1] is live and its id matches, reuse it
 *         OUTRIGHT -- p->anim points at the other player character and the
 *         function returns without touching anything else.
 *      2. otherwise ask HavePreloadedCharacter; on a hit, puts("Found in
 *         cache!") and take it.
 *      3. otherwise Load1Character, then **ask HavePreloadedCharacter again**
 *         and store THAT as p->anim.
 *
 * Case 1 returning early is the one that matters: it is the only path that does
 * not stamp `p->id`, `p->[0x5e8]` and `p->[0x5ec]`. A mirror match leaves those
 * three fields holding whatever the previous character left there.
 *
 * The second HavePreloadedCharacter in case 3 overwrites the pointer
 * Load1Character has already written into p->anim. The two agree in practice,
 * but the code asks rather than assuming, and that is transcribed.
 *
 * Note it checks `OrigLoadedPlayers[1]` only -- slot 0 is never consulted.
 */
void LoadGameCharacterCheckCache(PLAYER *p, const PLAYERDEF *def,
                                 FRONTEND_CHARACTER *fe)
{
    long *pw = (long *)p;
    const long *dw = (const long *)def;
    ANIMATEDCHARACTER *c;

    printf("loading character %s...\n", ((char *P32 const *)def)[0x18 / 4]);

    if (OrigLoadedPlayers[1] != 0 &&
        dw[0] == ((const long *)OrigLoadedPlayers[1])[2]) {
        pw[1] = (long)(uintptr_t)OrigLoadedPlayers[1];
        return;                         /* the three fields below are NOT set */
    }

    c = HavePreloadedCharacter((EPLAYER)dw[0]);
    if (c != 0) {
        puts("Found in cache!");
        pw[1] = (long)(uintptr_t)c;
    } else {
        Load1Character(p, (EPLAYER)dw[0], fe, 0, 1);
        c = HavePreloadedCharacter((EPLAYER)dw[0]);
        pw[1] = (long)(uintptr_t)c;     /* asked again, not reused */
    }

    pw[0x5e8 / 4] = 0;
    pw[0]         = dw[0];
    pw[0x5ec / 4] = -1;
}


/* ------------------------------------------------------- LoadLevelCharacters
 *
 * armv7 0x0005d078, 160 bytes.  **Complete.**
 *
 *      printf("Loading characters... (%s vs %s)...\n", nameA, nameB)
 *      ClearAnimRemapTables()
 *      LoadAllFramesTXT()
 *      LoadGameCharacter(&Players[0], &PlayerDefs[a], NULL, 0)
 *      LoadGameCharacter(&Players[1], &PlayerDefs[b], NULL, a == b)
 *      Players[0].altCostume = 0
 *      Players[1].altCostume = 0
 *      OrigLoadedPlayers[0] = Players[0].anim
 *      OrigLoadedPlayers[1] = Players[1].anim
 *
 * **The fourth argument to the second load is `a == b`** -- the mirror-match
 * flag, computed right there from the two ids. That is what tells the loader
 * the second fighter is the same character as the first, and it is the only
 * place the flag comes from.
 *
 * The two `altCostume` stores are redundant: LoadGameCharacter clears +0x530
 * for each player already, and these clear the same two words a second time
 * (0xb20 being 0x5f0 + 0x530, player two's copy of the field). Transcribed
 * because they are there, not because they do anything.
 *
 * The remap tables are cleared and the frame text reloaded BEFORE either
 * character is touched, so a level load always starts from a blank remap.
 */
extern int DbgPalette[2];              /* runtime/debug_menu.c, port only */
extern int DbgFightActive;             /* the same, while a debug fight runs */
int PortFightPalette(int side, long c1, long c2);  /* FrontEnd.c, port only */
int PortFightSkin(int side, long c1, long c2);     /* the same, the SKIN box */
extern int PortSkinLoad;                           /* below, port only */
extern int PortPalLoad;                            /* the same: colours 3..6 */
int  pal_base(const char *texBase);                /* runtime/palettes.c */
TEXTURE *port_pal_texture(TEXTURE *t, int n);      /* runtime/draw_gl.c */

void LoadLevelCharacters(EPLAYER a, EPLAYER b)
{
    PLAYER *p0 = (PLAYER *)Players;
    PLAYER *p1 = (PLAYER *)(Players + PLAYER_STRIDE);
    const PLAYERDEF *da = &PlayerDefs[a];
    const PLAYERDEF *db = &PlayerDefs[b];

    printf("Loading characters... (%s vs %s)...\n",
           da->lighting, db->lighting);

    ClearAnimRemapTables();
    LoadAllFramesTXT();

    /* Port only: in a debug fight the menu's PALETTE rows (DbgPalette,
     * 0 = the binary's own rule), otherwise the select screen's colour
     * picker (PortFightPalette, FrontEnd.c; in Arcade the palette the
     * ladder began with), pick each fighter's palette.
     * With nothing picked both give the binary's rule: 0, and 1 for
     * player two when a == b. */
    {
        int pa = DbgFightActive ? DbgPalette[0] : PortFightPalette(0, a, b);
        int pb = DbgFightActive ? DbgPalette[1] : PortFightPalette(1, a, b);

        /* port: and the SKIN box's pick, a skin that adds (mods.c); a
         * colour past 2 loads its base sheet and recolours it (palettes.c,
         * PortPalLoad) */
        /* an added outfit: its own colour 3..6 sheet (no recolouring),
         * colour 1 when it has fewer */
        PortSkinLoad = PortFightSkin(0, a, b);
        if (!PortSkinLoad)              /* the game's look: HD MODELS' (mods.c) */
            PortSkinLoad = mods_skin_hd(da->texBase);
        if (PortSkinLoad && pa < CP_BASE && pa > mods_skin_colors(PortSkinLoad))
            pa = 1;
        PortPalLoad = pa >= 3 ? pa : 0;
        LoadGameCharacter(p0, da, 0, pa >= 3 ? (PortSkinLoad ? 0 : pal_base(da->texBase) == 2)
                                             : pa ? pa == 2 : 0);
        PortSkinLoad = PortFightSkin(1, a, b);
        if (!PortSkinLoad)
            PortSkinLoad = mods_skin_hd(db->texBase);
        if (PortSkinLoad && pb < CP_BASE && pb > mods_skin_colors(PortSkinLoad))
            pb = 1;
        PortPalLoad = pb >= 3 ? pb : 0;
        LoadGameCharacter(p1, db, 0, pb >= 3 ? (PortSkinLoad ? 0 : pal_base(db->texBase) == 2)
                                             : pb ? pb == 2 : (a == b) ? 1 : 0);
        PortSkinLoad = 0;
        PortPalLoad = 0;
    }

    p0->altCostume = 0;                 /* already cleared, twice over */
    p1->altCostume = 0;

    OrigLoadedPlayers[0] = (ANIMATEDCHARACTER *)(uintptr_t)((long *)p0)[1];
    OrigLoadedPlayers[1] = (ANIMATEDCHARACTER *)(uintptr_t)((long *)p1)[1];
}


/* `_AllFramesTable` -- 0x00218cc4, **65 bytes** an entry: one byte at +0 that
 * nothing here writes, then a 64-byte name. The compiler spells the stride as
 * `i*64 + i`. */
#define ALLFRAMES_STRIDE  65
#define ALLFRAMES_COUNT   0x1c4c        /* 7244 */

/* An ARRAY, not a pointer, and the symbol table settles it: `_AllFramesTable`
 * is a `__DATA,__common` object at 0x00218cc4 and the gap to the next symbol --
 * `_PreloadedCharacters` at 0x0028bc10 -- is 470,860 bytes, which is
 * ALLFRAMES_COUNT * ALLFRAMES_STRIDE to the byte. A pointer slot would live in
 * the 0x000f3xxx region and hold an address; this holds the table.
 *
 * Spelled `char *` it reads the table's first bytes as a pointer and
 * LoadAllFramesTXT's sscanf then writes through whatever that is. */
extern char AllFramesTable[ALLFRAMES_COUNT * ALLFRAMES_STRIDE]; /* 0x00218cc4 */

void *limeLoadFile(const char *name);
void  limeFree(void *p);
int   sscanf(const char *s, const char *fmt, ...);
size_t strlen(const char *s);


/* ---------------------------------------------------------- LoadAllFramesTXT
 *
 * armv7 0x0005cf24, 176 bytes.  **Complete.**
 *
 * Reads `framelists/allframes.txt` into `_AllFramesTable`, one whitespace-
 * delimited name per entry, with `sscanf(p, "%32s", entry + 1)`.
 *
 * **7244 entries, and that is the third place this number turns up.**
 * FrameID_GetBBox rejects a frame id above 7244 and ClearAnimRemapTables walks
 * 7245. So the table holds 7245 slots and this fills the first 7244 of them --
 * the numbers do not quite meet, and the difference is recorded rather than
 * smoothed: one slot is left as it was.
 *
 * The name field is 64 bytes but `%32s` caps a name at 32 characters plus its
 * terminator, so half the field is unreachable through this loader.
 *
 * After each successful token the cursor advances by `strlen` of what was
 * written -- not by what sscanf consumed -- and then any run of `\n` and
 * `\r` is skipped. A line that does not scan leaves the cursor where it
 * was, so the loop spends the rest of its 7244 iterations reading the same
 * bytes. It is bounded, so it terminates; it just stops making progress.
 *
 * ### The failure path only looks like it falls through
 *
 * If limeLoadFile returns NULL it calls
 *
 *      Error("Couldn't load master frames list!!\n")
 *
 * and then branches back into the parse loop with the null pointer still in
 * hand -- which reads like a crash waiting to happen. It is not: `Error` above
 * ends in a branch to its own address and never comes back. The loop head is
 * simply where the compiler pointed the unreachable edge.
 */
void LoadAllFramesTXT(void)
{
    char *buf = (char *)limeLoadFile("framelists/allframes.txt");
    char *p;
    long i;

    if (buf == 0)
        Error("Couldn't load master frames list!!\n");   /* never returns */

    p = buf;
    for (i = 0; i != ALLFRAMES_COUNT; i++) {
        char *dst = AllFramesTable + i * ALLFRAMES_STRIDE + 1;

        if (sscanf(p, "%32s", dst) == 1)
            p += strlen(dst);

        while (*p == 10 || *p == 13)    /* newline, carriage return */
            p++;
    }

    limeFree(buf);
}


/* `_IdlesPerPlayer` -- 0x00171288, eight bytes an entry.
 *
 * Spelled as a struct because the two words are not the same kind of thing and
 * an array of one type cannot hold both. The loader indexes it with
 * `lsls r3, r4, #3` -- who * 8, one entry -- then `ldr r2, [r3]` takes the
 * first word as a VALUE and `ldr r1, [r3, #4]` the second as an address it
 * walks. The first word is a float: the table reads 0x3f800000 and 0x3f000000,
 * which are 1.0f and 0.5f, and DrawFrontEndCharacter below loads the field it
 * lands in with `*(const float *)(fc + 0x660)`. Two independent readings, and
 * they agree.
 *
 * This was `long *IdlesPerPlayer[]` and every entry was one dereference of the
 * bits of 1.0f. */
typedef struct {
    float       speed;      /* idle playback rate: 1.0f, and 0.5f for a few */
    const long *frames;     /* frame numbers, terminated by -1 */
} IdleSet;

/* `_TheFECharacters` is already declared above as [25][0x668]; slot 23 is the
 * one this function loads as character 0. */
extern const IdleSet IdlesPerPlayer[];  /* 0x00171288 */


/* ----------------------------------------------------- LoadFrontEndCharacters
 *
 * armv7 0x0005cfd4, 164 bytes.  **Complete.**
 *
 * Sets up one front-end character slot and loads its model.
 *
 * **Character 0 gets a preamble nobody else gets**: ClearAnimRemapTables and
 * LoadAllFramesTXT run first, then it falls into the same body. So the frame
 * tables are rebuilt on the first character of a front-end load and not again.
 *
 * The body clears +4 and +0x65c, copies `IdlesPerPlayer[who].speed` into +0x660,
 * and then copies that entry second word -- a **-1-terminated list** -- into
 * the slot at +0x5f4, terminating it with its own -1.
 *
 * **Character 23 is loaded as character 0.** `(who == 0x17) ? 0 : who` is the
 * id handed to Load1Character, while the destination slot and the id stamped
 * into +0 afterwards stay 23. So slot 23 holds character 0 geometry under its
 * own name.
 *
 * The same pointer is passed as both the PLAYER and the FRONTEND_CHARACTER
 * argument -- one struct playing both parts.
 */
extern long *IdleLists[27];             /* 0x0014e0d8, below */
extern long  SizeofIdleLists[27];       /* 0x0014e140 */

#ifdef UMK3_GODOT
/* Port, not in the binary: the select screen's fighter walks in (Godot's,
 * runtime/godot_select.h), so his walk's frames are loaded beside the idle
 * ones. His walk is animation 1 of his table, ended by 0 or a jump (1). */
extern uint32_t *P32 character_anitabs1[];      /* logic/other.c */
long port_fe_walk_who = -1, port_fe_walk_fid = -1;

int port_fe_walk_list(long who, long *out, int max)
{
    const uint32_t *p = (const uint32_t *)(uintptr_t)character_anitabs1[who][1];
    int n = 0;

    while (p && n < max && *p > 0x12) {
        long fid = (long)(*p++ & 0x3fff);      /* ani2_ob: the rest are flags */
        if (fid >= FRAME_REMAP_ENTRIES)
            return 0;
        out[n++] = fid;
    }
    return n;
}
#endif

void LoadFrontEndCharacters(long who)
{
    char *fc;
    long *dst;
    const long *src;

    if (who == 0) {
        ClearAnimRemapTables();
        LoadAllFramesTXT();
    }

    fc = TheFECharacters[who];

    ((long *)fc)[1]            = 0;             /* +0x04 */
    *(long *)(fc + 0x650 + 0xc) = 0;            /* +0x65c */
    *(float *)(fc + 0x660)      = IdlesPerPlayer[who].speed;

    src = IdlesPerPlayer[who].frames;
    dst = (long *)(fc + 0x5f0 + 4);
    while (*src != -1)
        *dst++ = *src++;
#ifdef UMK3_GODOT
    {
        long *end = (long *)(fc + 0x650) - 1;
        int n = port_fe_walk_list(who, dst, (int)(end - dst));
        if (n == 0)
            printf("select: no walk for fighter %ld\n", who);
        dst += n;
    }
#endif
    *dst = -1;

    /* Port, not in the binary: NOOB SAIBOT ON THE ROSTER (FrontEnd.c).
     * The binary loads slot 23 with character 0's model and has no idle
     * list for it (IdleLists[23] is NULL), so he never stood on the
     * select screen -- it never offered him. His own model, then, and the
     * idle list of Human Smoke, whose idle frames are his (IdlesPerPlayer
     * 22 and 23 are the same list, 351-359). */
    if (who == 0x17 && IdleLists[0x17] == NULL) {
        IdleLists[0x17] = IdleLists[0x16];
        SizeofIdleLists[0x17] = SizeofIdleLists[0x16];
    }
    Load1Character((PLAYER *)fc, (EPLAYER)who, (FRONTEND_CHARACTER *)fc, 0, 0);

    ((long *)fc)[0] = who;              /* stamped AFTER the load */
}


/* Port, not in the binary: the select screen's fighter in a skin that adds
 * (mods.c, the SKIN box in FrontEnd.c). Loaded the first time it is shown,
 * as LoadFrontEndCharacters loads the game's -- the same slot passed as the
 * front-end character, so its frames are the ones the slot plays -- and
 * kept beside the slot's own until the front end's fighters are freed.
 * RenderFECharacters lends it the slot while it draws. */
#ifdef UMK3_GODOT
#define FESKIN_MAX 27                   /* everybody seen once is there at once the second time */
#else
#define FESKIN_MAX 8
#endif
static struct { long slot; int id; ANIMATEDCHARACTER *c; } g_feskin[FESKIN_MAX];
extern int PortSkinLoad;

void *PortFESkinAnim(long slot, int id)
{
    const PLAYERDEF *def;
    ANIMATEDCHARACTER *c;
    long who;
    int i, k = -1;

    if (slot < 0 || slot >= FE_CHARACTER_SLOTS || id <= 0)
        return NULL;
    for (i = 0; i < FESKIN_MAX; i++) {
        if (g_feskin[i].c && g_feskin[i].slot == slot && g_feskin[i].id == id)
            return g_feskin[i].c;
        if (!g_feskin[i].c && k < 0)
            k = i;
    }
    if (k < 0) {                        /* full: the oldest goes */
        c = g_feskin[0].c;
        if (*(void *P32 *)((char *)c + 0x10))
            LIME_FreeScene(*(void *P32 *)((char *)c + 0x10));
        FreeAnimatedCharacter(c);
        memmove(&g_feskin[0], &g_feskin[1], sizeof g_feskin[0] * (FESKIN_MAX - 1));
        k = FESKIN_MAX - 1;
        g_feskin[k].c = NULL;
    }
    /* Noob Saibot's own definition, not character 0's that the front end
     * shows him in (LoadFrontEndCharacters): his skins are made on his
     * bones, and on Kano's they drew nothing (Mary: the other skins are not
     * shown in the menu) */
    who = slot;
    def = &PlayerDefs[who];
    PortSkinLoad = id;
    c = LoadAnimatedCharacter((char *)def->scene, (char *)def->skin,
                              (char *)def->bones, (char *)def->lighting,
                              (char *)def->skinAnim, (char *)def->texBase,
                              (char *)def->frameList, (EPLAYER)def->id,
                              (FRONTEND_CHARACTER *)TheFECharacters[slot], 0, 1, 0);
    PortSkinLoad = 0;
    if (c == NULL)
        return NULL;
    c->id = (EPLAYER)who;               /* as Load1Character stamps it */
    g_feskin[k].slot = slot;
    g_feskin[k].id = id;
    g_feskin[k].c = c;
    return c;
}

void PortFESkinFree(void)
{
    int i;

    for (i = 0; i < FESKIN_MAX; i++) {
        ANIMATEDCHARACTER *c = g_feskin[i].c;
        if (!c)
            continue;
        if (*(void *P32 *)((char *)c + 0x10))
            LIME_FreeScene(*(void *P32 *)((char *)c + 0x10));
        FreeAnimatedCharacter(c);
        g_feskin[i].c = NULL;
    }
}


extern long PLAYER1MODEL;               /* 0x0014e1b4 */

/* The preload array and its 0x5f4 stride are declared above. This function
 * builds that stride as `((n*16 - n*4) << 7) - (n*16 - n*4)` -- 12n * 127 --
 * which is 1524, and 1524 is 0x5f4. Two functions, two spellings, same number.
 * Note it is the PLAYER stride 0x5f0 plus four. */


/* --------------------------------------------------------- Preload1Character
 *
 * armv7 0x0005cda0, 212 bytes.  **Complete.**
 *
 * Load1Character's sibling for the preload cache: same seven asset names in the
 * same out-of-order order, same `def[0]` rather than the caller's `who` as the
 * EPLAYER argument. It returns immediately if the character is already
 * preloaded.
 *
 * **The two differ in the last three arguments.** Load1Character passes
 * `(a, 1, b)`; this passes `(a, b, who == PLAYER1MODEL)`. So the flag
 * Load1Character hardcodes to 1 is the caller `b` here, and the twelfth
 * argument -- constant in the other function -- is a live test against the
 * global `_PLAYER1MODEL`. Whatever that twelfth argument selects, it is on for
 * exactly one character per preload pass.
 *
 * `NumPreloadedCharacters` is read into a local BEFORE the load and the new
 * entry is written at that saved index afterwards, so a nested preload during
 * LoadAnimatedCharacter would be overwritten by this one. Transcribed as the
 * save-then-use it is.
 */
void Preload1Character(EPLAYER who, FRONTEND_CHARACTER *fe, long a, long b)
{
    const PLAYERDEF *def;
    long slot;
    ANIMATEDCHARACTER *c;

    if (HavePreloadedCharacter(who) != 0)
        return;

    slot = NumPreloadedCharacters;      /* read before the load */
    def = &PlayerDefs[who];

    /* port: endurance's next ones in their HD models too, HD MODELS on (b is
     * 1 for them; Stryker's three, with 0, are only passers-by) */
    PortSkinLoad = b == 1 && fe == NULL ? mods_skin_hd(def->texBase) : 0;
    PortPalLoad = 0;
    c = LoadAnimatedCharacter(def->scene, def->skin, def->bones,
                              def->lighting, def->skinAnim, def->texBase,
                              def->frameList,
                              (EPLAYER)def->id, fe, a, b,
                              (who == PLAYER1MODEL) ? 1 : 0);
    PortSkinLoad = 0;

    *(long *)&PreloadedCharacters[slot][0] = who;
    *(long *)&PreloadedCharacters[slot][8] = (long)(uintptr_t)c;

    NumPreloadedCharacters++;
}


/* Both are ARRAYS in __data, 26 words each, not pointer slots. 0x0014e0d8 holds
 * 26 distinct addresses -- _KanoIdleFrames, _ReptileIdleFrames and the rest,
 * with 0 for character 23 -- and 0x0014e140 holds 26 byte counts (0xd4,
 * 0xcc, ...). Declared as slots they were given zeroed storage, every list was
 * NULL, AnimateFECharacters set every frame to -1 and RenderFECharacters drew
 * nobody. */
extern long *IdleLists[27];             /* 0x0014e0d8 */
extern long  SizeofIdleLists[27];       /* 0x0014e140 */
extern long   AnimSmoothWindowSize;     /* 0x00171368 */

void PlayerAutoSmoothAnims(PLAYER *p);


/* ------------------------------------------------------- AnimateFECharacters
 *
 * armv7 0x0005bdd4, 284 bytes.  **Complete.**
 *
 * Advances the idle animation of every front-end character slot, all 26 of
 * them, every frame.
 *
 * Per slot:
 *
 *      cursor += dt * speed * 0.5f                 (+0x65c += , speed at +0x660)
 *      if (IdleLists[who] == NULL) { frame = -1; }
 *      else {
 *          if (list[(long)cursor] == -1) cursor = 0.0f      <- end marker
 *          while ((float)(SizeofIdleLists[who] / 4) <= cursor)
 *              cursor -= SizeofIdleLists[who] / 4           <- wrap
 *          frame = list[(long)cursor]
 *      }
 *      p->[0x14] = frame
 *      p->[0x5d4] = 1.0f
 *
 * ### The half
 *
 * The step is `dt * speed * 0.5`, not `dt * speed`. The 0.5 is a `vmov.f32
 * s10, #0.5` immediate, separate from anything in the data, so it is a
 * hardcoded halving of every front-end idle -- the menus run their characters
 * at half the rate their own speed field asks for.
 *
 * ### The wrap is a loop
 *
 * When the cursor runs past the end of the list it is brought back by
 * subtracting the LIST LENGTH until it is in range: `vsub.f32 d6, d6, d7` at
 * 0x5be54, where s14 is the entry count just converted at 0x5be70. The idle
 * lists in the image carry no -1 end marker, so this is what loops them. An
 * earlier reading subtracted the step instead, which parked every fighter on
 * the last frame of its idle after one pass.
 *
 * The bound is `SizeofIdleLists[who] / 4` -- a byte size turned into an entry
 * count, with the signed-division rounding the compiler emits (`n + 3` when
 * negative, then `asr #2`) transcribed rather than simplified to `/ 4`.
 *
 * ### It borrows a global around the call
 *
 * `_AnimSmoothWindowSize` is saved, set to **0x28**, `PlayerAutoSmoothAnims` is
 * called, and the old value is put back -- the same save-write-restore shape
 * `drawPage2x2BigForSettings` uses on `Settings[3]`. So front-end characters
 * smooth over a 40-frame window whatever the game is using, and nothing else
 * ever sees the change.
 *
 * A slot with no idle list gets frame -1 and still goes through the smoothing.
 */
void AnimateFECharacters(float dt)
{
    long i;

    for (i = 0; i < FE_CHARACTER_SLOTS; i++) {
        char  *fc    = TheFECharacters[i];
        long   who   = ((long *)fc)[0];
        float *cursor = (float *)(fc + 0x65c);
        float  speed  = *(const float *)(fc + 0x660);
        float  step   = dt * speed * 0.5f;
        const long *list = IdleLists[who];
        long   saved;

        *cursor += step;

        if (list == 0) {
            *(long *)(fc + 0x664) = -1;
        } else {
            long n;

            if (list[(long)*cursor] == -1)
                *cursor = 0.0f;         /* the end marker */

            n = SizeofIdleLists[who];
            if (n < 0)
                n += 3;                 /* the signed /4 rounding, as emitted */
            n >>= 2;

            while ((float)n <= *cursor)
                *cursor -= (float)n;    /* wrap by the list length (0x5be54) */

            *(long *)(fc + 0x664) = list[(long)*cursor];
        }

#ifdef UMK3_GODOT
        if (i == port_fe_walk_who && port_fe_walk_fid >= 0)
            *(long *)(fc + 0x664) = ((const short *)((ANIMATEDCHARACTER *)(uintptr_t)(unsigned long)((long *)fc)[1])->frameList)[port_fe_walk_fid];
#endif
        ((long *)fc)[0x14 / 4] = *(long *)(fc + 0x664);

        saved = AnimSmoothWindowSize;
        AnimSmoothWindowSize = 0x28;    /* borrowed for one call */
        PlayerAutoSmoothAnims((PLAYER *)fc);
        AnimSmoothWindowSize = saved;

        *(float *)(fc + 0x5d0 + 4) = 1.0f;
    }
}


extern float  ShadowOffset;             /* pointer slot */
extern float  ShadowHeightFromGround;   /* 0x00171364 */
extern limeVECTOR3 *RenderVerts;        /* pointer slot */

/* The two skinning generators are defined above. */
/* armv7 0x0005e358, five parameters: the frame record, the texture, the grey
 * level, the fade vector and which half of the record. The binary is
 * soft-float, so `grey` travels in r2 and the fifth argument is the first
 * stack word -- the "sixth parameter" an earlier note inferred came from
 * reading it as hard-float. The definition is in lime/RenderMesh.c. */
void LIME_RenderMeshSingleIndexed(void *frame, TEXTURE *tex, float grey,
                                  const limeVECTOR3 *fade, long second);
void LIME_printf(int window, const char *fmt, ...);
void LIME_GLAPI glColor4f(float r, float g, float b, float a);
void LIME_GLAPI glTranslatef(float x, float y, float z);
void LIME_GLAPI glScalef(float x, float y, float z);
void LIME_GLAPI glEnable(unsigned int cap);
void LIME_GLAPI glPushMatrix(void);
void LIME_GLAPI glPopMatrix(void);
#define GL_DEPTH_TEST 0x0B71


/* ---------------------------------------------------- RenderAnimatedCharacter
 *
 * armv7 0x0005c16c, 456 bytes.  **Complete.**
 *
 * Draws one fighter: the body, the optional second skin, and the shadow --
 * three matrix-bracketed passes over the same frame record.
 *
 * Both frame indices are clamped the same way `IsAFrameVisible` clamps its own:
 * negatives to zero via `bic rN, rN, rN asr #31`, then down to `count - 2`.
 * **Minus two again**, so the last frame is unreachable here too. The frame
 * record is at `frames + idx * 88`.
 *
 * ### The shadow is the mesh flattened, not a separate asset
 *
 *      glColor4f(0, 0, 0, 1)
 *      glTranslatef(0, (y - ShadowOffset) * -100 + ShadowHeightFromGround, 0)
 *      glScalef(1.0f, 0.0f, 1.0f)
 *      LIME_RenderMeshSingleIndexed(frame, NULL, ...)
 *
 * **`glScalef(1, 0, 1)` collapses Y to zero** -- the same geometry, squashed
 * onto the ground plane and painted black. There is no shadow mesh and no
 * shadow texture; a port that goes looking for one will not find it.
 *
 * The height is `(y - ShadowOffset) * -100 + ShadowHeightFromGround`. The
 * **-100** is a pool literal, not a scale anyone would guess, and it inverts
 * the sign: a fighter further from `ShadowOffset` puts its shadow further the
 * other way. `ShadowHeightFromGround` then lifts the whole thing off the floor
 * so it does not z-fight with it.
 *
 * The shadow pass reuses the vertices the body pass generated -- there is no
 * second skinning call -- so it is exactly the pose that was just drawn.
 *
 * ### The second skin, and the same per-character exception a third time
 *
 * The SKIN2 pass runs when `c[0x30]` points at something live and either the
 * frame's `+0x28` flag is set **or** `frame == 365 && character == 6`.
 *
 * That pair is the same exception `IsAFrameVisible` carries, and this is the
 * third function to hardcode it (`IsFrameVisible` has 12/295). It is not a
 * visibility quirk -- character 6's frame 365 genuinely needs the second skin,
 * and the flag in the data does not say so.
 *
 * SKIN2 draws with `c[0x20]` as its texture and passes 1 as the last argument
 * where the body pass passes 0.
 *
 * ### A debug line that shipped
 *
 *      LIME_printf(0x1b, "Player SKIN %s at fr %d is VISIBLE\n", name, frame)
 *
 * on every visible body, every frame. Level 0x1b presumably gates it at
 * runtime; the call is unconditional.
 *
 * The body colour is `(grey, grey, grey, 1)` from the caller -- one scalar for
 * all three channels, so a fighter can only be darkened, never tinted.
 */
/* Port, not in the binary: Shao Kahn's death as the arcade plays it
 * (GameCode.c PortKD). PortFlatGrey >= 0 draws the fighter flat in that grey,
 * untextured, with no shadow -- the strobe's silhouettes -- through the same
 * untextured path the shadow uses (LimePortFlatGrey, lime/RenderMesh.c).
 * PortSkipFighter leaves a fighter posed but undrawn. */
extern float PortFlatGrey;              /* GameCode.c; -1 off */
extern int   PortSkipFighter;           /* GameCode.c, per object */
extern float LimePortFlatGrey;          /* lime/RenderMesh.c */

static void port_bake_frame(ANIMATEDCHARACTER *c, long f);      /* below, port */

extern int port_scene_himself;          /* port: RenderScene.c */
int port_scene_is_himself(const void *scene, long frame);
void port_scene_of_hd(const void *scene, int hd);

void RenderAnimatedCharacter(char *name, ANIMATEDCHARACTER *c,
                             long frameA, long frameB, float t,
                             float y, float grey, limeVECTOR3 *pos,
                             void *tex, long visible)
{
    const long *a = (const long *)c;
    long count = a[0];
    long idxA = (frameA < 0) ? 0 : frameA;
    long idxB = (frameB < 0) ? 0 : frameB;
    void *frame;
    long vis = (visible != 0) ? 1 : 0;
    const long *f;

    if (idxA >= count - 2) idxA = count - 2;
    if (idxB >= count - 2) idxB = count - 2;

    frame = (char *)(uintptr_t)(unsigned long)a[1]
            + idxA * ANIMCHAR_FRAME_STRIDE;
    f = (const long *)frame;

    /* port: a fighter from another game where the scene has this one's whole
     * body in place of the skin (RenderScene.c): he is drawn himself, with
     * the first frame's record, its lists the same */
    port_scene_himself = 0;
    port_scene_of_hd(((void *P32 *)c)[0x10 / 4], port_hdrig_has(((void *P32 *)c)[0x30 / 4]));
    if (f[0x18 / 4] != 1 && vis && port_hdrig_has(((void *P32 *)c)[0x30 / 4])
        && port_scene_is_himself(((void *P32 *)c)[0x10 / 4], idxA)) {
        port_scene_himself = 1;
        port_hdrig_whip(((void *P32 *)c)[0x30 / 4], ((void *P32 *)c)[0x10 / 4], idxA);
        frame = (char *)(uintptr_t)(unsigned long)a[1];
        f = (const long *)frame;
    }

    if (PortSkipFighter)                /* port: PortKD, not drawn */
        vis = 0;
    if (PortFlatGrey >= 0.0f && vis) {  /* port: PortKD, a silhouette */
        glEnable(GL_DEPTH_TEST);
        glPushMatrix();
        if (f[0x18 / 4] == 1) {
            GenerateFrameVertsBySkinning(c, idxA, idxB, t, RenderVerts);
            LimePortFlatGrey = PortFlatGrey;
            LIME_RenderMeshSingleIndexed(frame, 0, grey, pos, 0);
        }
        glPopMatrix();
        glPushMatrix();
        if (*(void *P32 *)(uintptr_t)(unsigned long)a[0x30 / 4] != 0
            && (f[0x28 / 4] == 1 || (idxA == 365 && a[2] == 6))) {
            GenerateFrameVertsBySkinningSKIN2(c, idxA, idxB, t, RenderVerts);
            LimePortFlatGrey = PortFlatGrey;
            LIME_RenderMeshSingleIndexed(frame, 0, grey, pos, 1);
        }
        glPopMatrix();
        LimePortFlatGrey = 0.0f;
        return;
    }

    glColor4f(grey, grey, grey, 1.0f);
    glEnable(GL_DEPTH_TEST);

    /* ---- the body ---- */
    glPushMatrix();
    if (f[0x18 / 4] == 1 && vis && port_hdrig_unseen(((void *P32 *)c)[0x30 / 4])) {
        /* port: posed, not drawn: this tick's picture is not shown */
        GenerateMatrices(((char *P32 *)c)[0x3c / 4],
                         (BONESINFO *)((char *P32 *)c)[0x34 / 4],
                         idxA, idxB, t, a[0x40 / 4]);
        port_hdrig_pose(((void *P32 *)c)[0x30 / 4], idxA, MatrixPalette2, 150);
        glPopMatrix();
        return;
    }
    if (vis)
        port_bake_frame(c, port_scene_himself ? 0 : idxA);      /* port: a mod's model, its light */
    if (f[0x18 / 4] == 1 && vis) {
        GenerateFrameVertsBySkinning(c, idxA, idxB, t, RenderVerts);
        LIME_printf(0x1b, "Player SKIN %s at fr %d is VISIBLE\n",
                    name, (int)frameA);
        /* port: a modded skin's own textures, iced when frozen, not as a
         * baby (runtime/skin_mats.c) */
        port_hdhat_wears(((void *P32 *)c)[0x30 / 4], tex);          /* runtime/hd_hat.c */
        port_skin_mats_use(tex && tex != ((void *P32 *)c)[0x1c / 4]
                           ? ((void *P32 *)c)[0x30 / 4] : NULL,
                           tex && tex == ((void *P32 *)c)[0x18 / 4], tex);
        /* port: SMOOTH MODELS draws the skin smoothed, or nothing */
        if (!port_smooth_draw(((void *P32 *)c)[0x30 / 4], frame, 0, tex,
                              grey, pos))
            LIME_RenderMeshSingleIndexed(frame, tex, grey, pos, 0);
        port_skin_mats_use(NULL, 0, NULL);
    } else {
        /* 0x5c2f4: a body not drawn is still posed. A baked frame (Mileena's
         * nail fatality, 310..334) draws scene meshes instead, and what they
         * hold -- her BIG CUP on bone 24 -- rides this skeleton through the
         * attach matrices RenderLevelPlayers copies after the draw. */
        GenerateMatrices(((char *P32 *)c)[0x3c / 4],
                         (BONESINFO *)((char *P32 *)c)[0x34 / 4],
                         idxA, idxB, t, a[0x40 / 4]);
        LIME_printf(0x1b, "Player SKIN %s at fr %d is INVISIBLE\n",
                    name, (int)frameA);
    }
    glPopMatrix();

    /* ---- the second skin ---- */
    glPushMatrix();
    if (*(void *P32 *)(uintptr_t)(unsigned long)a[0x30 / 4] != 0 && vis) {
        if (f[0x28 / 4] == 1 || (idxA == 365 && a[2] == 6)) {
            GenerateFrameVertsBySkinningSKIN2(c, idxA, idxB, t, RenderVerts);
            port_skin_mats_use(*(void *P32 *)(uintptr_t)(unsigned long)
                                   a[0x30 / 4], 0, NULL); /* port: skin_mats.c */
            if (!port_smooth_draw(*(void *P32 *)(uintptr_t)(unsigned long)
                                      a[0x30 / 4], frame, 1,
                                  (void *)(uintptr_t)(unsigned long)a[0x20 / 4],
                                  grey, pos))      /* port: SMOOTH MODELS */
                LIME_RenderMeshSingleIndexed(frame,
                        (void *)(uintptr_t)(unsigned long)a[0x20 / 4],
                        grey, pos, 1);
            port_skin_mats_use(NULL, 0, NULL);
        }
    }
    glPopMatrix();

    /* ---- the shadow: the same mesh, flattened ---- */
    glPushMatrix();
    glColor4f(0.0f, 0.0f, 0.0f, 1.0f);
    glTranslatef(0.0f,
                 (y - ShadowOffset) * -100.0f + ShadowHeightFromGround,
                 0.0f);
    glScalef(1.0f, 0.0f, 1.0f);         /* Y collapsed to the ground plane */

    /* port: SMOOTH MODELS leaves the shadow alone -- flattened onto the
     * floor the smoothing does not show, and it would cost a second draw of
     * the subdivided body (Mary: lag). REAL-TIME SHADOWS, when drawn,
     * replace it (render/rgl.h). */
    if (f[0x18 / 4] == 1 && vis && !rgl_shadow_active())
        LIME_RenderMeshSingleIndexed(frame, 0, grey, pos, 0);

    glPopMatrix();
}


/* ### The animation history rings, and they tile PLAYER exactly
 *
 * This function establishes a block of PLAYER that nothing else had named.
 * Three parallel 64-entry rings, indexed by `cursor & 0x3f`, laid end to end:
 *
 *      +0x018  long  frame[64]          64 * 4   = 256 bytes -> +0x118
 *      +0x118  float pos[64][3]         64 * 12  = 768 bytes -> +0x418
 *      +0x418  long  flag[64]           64 * 4   = 256 bytes -> +0x518
 *      +0x518  long  cursor             the write position
 *      +0x51c  long  frameA             the two frames being blended
 *      +0x520  long  frameB
 *      +0x524  float t                  and the blend factor
 *
 * Every boundary lands exactly on the next field, so the layout is not
 * inferred -- the three sizes have to be 64 entries for +0x518 to be where the
 * cursor is. `-1` in a frame slot means "not yet written".
 */
#define ANIMHIST_ENTRIES  64

/* IsLiaProblem and IsOstrichProblem are defined above. */
void LerpVector3(const float *a, const float *b, float t, float *out);


/* -------------------------------------------------------- PlayerAutoSmoothAnims
 *
 * armv7 0x0005bb44, 656 bytes.  **Complete.**
 *
 * Interpolates the fighter's pose between recorded history frames, so the
 * animation plays back smoothly at a rate the source frames do not have.
 * Called every frame from `AnimateFECharacters`,
 * `UpdateIntroCharacterPlayers` and `RenderAnimatedCharacter`'s callers, each
 * of which borrows `_AnimSmoothWindowSize` around the call.
 *
 * Each call first records the present: current frame, current position and the
 * flag at +0x540 go into the three rings at `cursor & 0x3f`.
 *
 * ### It plays back DELAYED, by exactly the smoothing window
 *
 * The sample point is `cursor - AnimSmoothWindowSize`, not `cursor`. So the
 * pose drawn is the one from `window` frames ago -- 40 frames back in the front
 * end, 20 in the intro. That latency is not a side effect of smoothing; it is
 * how the function can see both sides of a frame change before deciding how to
 * blend across it.
 *
 * ### Finding the run
 *
 * From the sample point it walks **backwards up to 31 entries** and **forwards
 * up to 63** while the recorded frame id stays the same, which brackets the run
 * of identical frames the sample sits inside. The midpoint of that run is
 *
 *      mid = back + (runLength + 1) * 0.5f
 *
 * and which half the sample falls in decides the direction of the blend:
 *
 *      first half:   t = 0.5f + 0.5f * (sample - back) / ((run + 1) * 0.5f)
 *                    LerpVector3(posBefore, posNow, t, p->pos)
 *
 *      second half:  t = 0.5f * (sample - mid) / (forward - mid)
 *                    LerpVector3(posNow, posAfter, t, p->pos)
 *
 * So the pose eases from the previous frame's position into the current one
 * across the first half of a held frame, and out towards the next across the
 * second. The two `t` ranges meet at 0.5 in the middle -- the first arm ends at
 * 1.0 and the second begins at 0.0, which is why the source vectors differ
 * between the arms rather than the factor being continuous.
 *
 * ### Four ways to refuse to smooth
 *
 * The blend is skipped and both frames set to the same value -- a hard cut --
 * when any of:
 *
 *      the run is longer than the window will reach (`0x3f - window < back`,
 *          or the forward run is shorter than the window)
 *      the character is 16 and its frame is between 35 and 41
 *      `IsLiaProblem(p)` or `IsOstrichProblem(p)`
 *      any of the 64 frame slots still holds -1 -- the ring is not full yet
 *
 * The last one is what stops a freshly loaded character being interpolated
 * against garbage, and the -1 scan runs over **all 64** entries every call, not
 * just the ones in the window.
 *
 * **The Lia and Ostrich checks run even on the smoothing path**, after the
 * blend has already been written, and overwrite it with a hard cut. So those
 * two functions have the last word.
 *
 * The 35..41 range is written as one unsigned compare (`frame - 0x23 <= 6`),
 * the same folding that appears in `RunGameEvents`.
 */
void PlayerAutoSmoothAnims(PLAYER *p)
{
    long *w = (long *)p;
    long  cursor = w[0x518 / 4];
    long  window = AnimSmoothWindowSize;
    long *frame  = &w[0x018 / 4];               /* the three rings */
    float *pos   = (float *)&w[0x118 / 4];
    long *flag   = &w[0x418 / 4];
    long  sample = cursor - window;
    long  ring   = sample & 0x3f;
    long  held, back, fwd, k;
    long  anyEmpty = 0;
    int   hardCut;
    float posBefore[3], posNow[3], posAfter[3];
    long  frameBefore, frameAfter;
    float mid, t;

    frame[cursor & 0x3f] = w[0x14 / 4];
    pos[(cursor & 0x3f) * 3 + 0] = ((float *)&w[8 / 4])[0];
    pos[(cursor & 0x3f) * 3 + 1] = ((float *)&w[8 / 4])[1];
    pos[(cursor & 0x3f) * 3 + 2] = ((float *)&w[8 / 4])[2];
    flag[cursor & 0x3f] = w[0x540 / 4];

    for (k = 0; k < ANIMHIST_ENTRIES; k++)      /* all 64, every call */
        if (frame[k] == -1)
            anyEmpty = 1;

    held = frame[ring];

    back = 0;
    for (k = sample - 1; frame[k & 0x3f] == held && back < 0x1f; k--)
        back++;
    frameBefore = frame[k & 0x3f];
    posBefore[0] = pos[(k & 0x3f) * 3 + 0];
    posBefore[1] = pos[(k & 0x3f) * 3 + 1];
    posBefore[2] = pos[(k & 0x3f) * 3 + 2];

    fwd = 0;
    {
        long j;
        for (j = sample + 1; frame[j & 0x3f] == held && fwd < 0x3f; j++)
            fwd++;
        frameAfter = frame[j & 0x3f];
        posAfter[0] = pos[(j & 0x3f) * 3 + 0];
        posAfter[1] = pos[(j & 0x3f) * 3 + 1];
        posAfter[2] = pos[(j & 0x3f) * 3 + 2];

        posNow[0] = ((float *)&w[8 / 4])[0];
        posNow[1] = ((float *)&w[8 / 4])[1];
        posNow[2] = ((float *)&w[8 / 4])[2];

        hardCut = (0x3f - window >= back) ? (fwd >= window) : 1;

        if (w[0] == 0x10 && (unsigned long)(w[0x14 / 4] - 0x23) <= 6) {
            w[0x524 / 4] = 0;
            w[0x51c / 4] = w[0x14 / 4];
            w[0x520 / 4] = w[0x14 / 4];
            hardCut = 1;
        } else if (!hardCut) {
            mid = (float)back + ((float)(back + 1 + fwd) + 1.0f) * 0.5f;

            if (mid > (float)sample) {          /* the first half */
                t = 0.5f + 0.5f * ((float)sample - (float)back)
                                / (mid - (float)back);
                w[0x51c / 4] = frameBefore;
                w[0x520 / 4] = held;
                ((float *)w)[0x524 / 4] = t;
                LerpVector3(posBefore, posNow, t, (float *)&w[8 / 4]);
            } else {                            /* and the second */
                t = 0.5f * ((float)sample - mid) / ((float)j - mid);
                w[0x520 / 4] = frameAfter;
                w[0x51c / 4] = held;
                ((float *)w)[0x524 / 4] = t;
                LerpVector3(posNow, posAfter, t, (float *)&w[8 / 4]);
            }
            cursor = w[0x518 / 4];
        }
    }

    w[0x518 / 4] = cursor + 1;

    /* These two get the last word, even after a blend has been written. */
    if (IsLiaProblem(p) || IsOstrichProblem(p)) {
        w[0x51c / 4] = w[0x14 / 4];
        w[0x520 / 4] = w[0x14 / 4];
        w[0x524 / 4] = 0;
        return;
    }

    if (hardCut || anyEmpty) {
        w[0x51c / 4] = held;
        w[0x520 / 4] = held;
        w[0x524 / 4] = 0;
    }
}


/* ----------------------------------------------------- LoadAnimatedCharacter
 *
 * armv7 0x0005c348, 2,468 bytes.  **Complete.**
 *
 * The character loader: allocates the `ANIMATEDCHARACTER`, pulls in the skin,
 * the bones, the scene, the frame list and the lighting, builds one 88-byte
 * record per mesh, and loads up to six textures. Everything a fighter needs to
 * exist comes through here.
 *
 * ### The frame list decides what gets loaded at all
 *
 * `framelists/<NAME>.bin` is a flat `int16` array of **7,244 entries** -- the
 * same 7,244 that bounds `FrameID_GetBBox`. The name is built by uppercasing
 * the seventh argument and cutting it at the first `.`, in place, one byte at a
 * time.
 *
 * Walking it fills `FrameRemapTable` in **pairs**: the owner at `[k]` and the
 * frame at `[k + 1]`. An entry of -1 is skipped, and **bit 0x8000 marks a
 * finisher frame**:
 *
 *      WantDoingFatalFrames == 0   the entry is thrown away -- the table gets
 *                                  -1, WantFrames[id & 0x7fff] is cleared, and
 *                                  the frame is never loaded
 *      otherwise                   the bit is stripped and the frame is kept
 *
 * So the fatality animations are not in memory unless something asked for them
 * first. That is the mechanism a port has to keep if it wants the same memory
 * ceiling; drop it and every character costs its finishers up front.
 *
 * `WantFrames` is 0x1c4c = 7,244 bytes, one flag a frame, and the function
 * sets all of them before it starts.
 *
 * ### `.lighting` is per-mesh colour blocks
 *
 * `DrawSkinnedMesh2` is called twice on the **first mesh only**, with the
 * shared `RenderVerts` / `RenderUVs` / `RenderRGBs` scratch buffers, and both
 * calls are used for their *return value* rather than for drawing -- they
 * measure the two colour-buffer sizes. Those sizes are then reused for every
 * mesh, and the file is sliced by them:
 *
 *      memcpy(mesh->cols,  lighting + i * (size1 + size2),         size1)
 *      memcpy(mesh->cols2, lighting + i * (size1 + size2) + size1, size2)
 *
 * so `STATICLIGHTING/<name>.lighting` is an array of `size1 + size2` byte
 * blocks, one a mesh, in mesh order. The file is freed as soon as the copy is
 * done. See [meshset-format.md](../../OUTPUT/meshset-format.md), which
 * documented the container without knowing what indexed it.
 *
 * ### A mesh below 0.5 loses its colour buffers
 *
 * After the copy, a mesh whose meshbase scalar is under 0.5 -- and which is not
 * mesh 0 and not mesh 0x16d -- has both colour buffers freed and every related
 * field zeroed. It keeps its geometry and gives up its per-vertex colour. That
 * is a memory decision baked into the data, not the code: change the scalar in
 * the meshbase file and the mesh keeps or loses its colours.
 *
 * ### The texture matrix
 *
 * The sixth argument is the texture base name and the fifth-to-last decides the
 * detail level. `UseLOWAssets` picks the low column; a frame list literally
 * named `dummyframes.txt` picks the dummy column.
 *
 *      field     normal                  low                    dummy
 *      +0x14     %s_DIFFUSE_LITE.PNG     %s_DIFFUSE_LOW.PNG     DUMMY_DIFFUSE_LITE.PNG
 *                %s_DIFFUSE.PNG          %s_DIFFUSE2_LOW.PNG    DUMMY_DIFFUSE.PNG
 *      +0x18     %s_DIFFUSE_ICE.PNG      --                     DUMMY_DIFFUSE_ICE.PNG
 *      +0x24     %s_DIFFUSE2_LITE.PNG    %s_DIFFUSE2.PNG        DUMMY_DIFFUSE_LITE.PNG
 *                %s_DIFFUSE_LITE2.PNG
 *      +0x28     %sBABY2.PVR, and if that misses, %sBABILITY2.PVR
 *
 * The babality texture is the only one with a **fallback name**, and the two
 * spellings are what a port's asset extractor has to try in that order.
 *
 * ### Two characters get a texture nobody else does
 *
 *      who == 0x10    JADE_DIFFUSE_GREEN.PNG   ->  +0x1c
 *      who == 6       SINDEL_HAIR_DIFF.PVR     ->  +0x20
 *
 * 16 is JADE and 6 is SINDEL in [ROSTER.md](../../docs/ROSTER.md), and these
 * are the asset names agreeing with a table that was built from switch
 * statements and symbol gaps. Jade's green is her invisibility tint and
 * Sindel's is her hair, which is the only hair in the game with its own sheet.
 *
 * ### The struct
 *
 * `limeMalloc("animatedcharacter", 0x44)`, so an `ANIMATEDCHARACTER` is
 * **68 bytes**, and the per-mesh record is **0x58 = 88**.
 *
 * ### All three failure paths print and then crash
 *
 * The struct allocation, the meshbase file and the mesh-record allocation each
 * have a check, and each one calls `Error` and then **branches back into the
 * normal flow with the null pointer still in hand**:
 *
 *      "LAC: outofmem1"            -> then writes the skin through the null
 *      "LAC: Filenotfound"         -> then reads the header out of the null
 *      "LAC: meshbase out of ram"  -> then fills records through the null
 *
 * None of them returns. So the messages are what you would see a fraction of a
 * second before the crash, not instead of it. A port that turns them into a
 * clean failure is changing behaviour, and should say so.
 *
 * ### The three trailing longs
 *
 * `p` gates the lite texture set, `q` gates loading the scene at all, and `r`
 * gates the babality sheet and doubles as the last two arguments to
 * `limeLoadTexture`. `Load1Character` passes `(a, 1, b)` and
 * `Preload1Character` passes `(a, b, who == PLAYER1MODEL)`, which is as far as
 * the call sites pin them down -- not far enough to name them, so they keep the
 * prototype's letters.
 */

#define ANIMCHAR_BYTES     0x44
#define MESHREC_BYTES      0x58
#define FRAMELIST_ENTRIES  7244         /* 0x3898 bytes of int16 */
#define WANTFRAMES_BYTES   0x1c4c       /* one flag a frame */
#define FATAL_FRAME_BIT    0x8000
#define JADE               0x10
#define SINDEL             6

extern signed char  WantFrames[];   /* 0x00295d24, WANTFRAMES_BYTES of them */
extern long        *WantDoingFatalFrames;            /* pointer slot -> 0x0017135c */
extern long  UseLOWAssets;                   /* 0x0010df10 */

/* Tag first, then size -- 0x0005c3d8 loads the string into r0 and 0x44
 * into r1. This file had the two the other way round, which made every
 * allocation here ask for a string's worth of bytes. */
void *limeMalloc(const char *tag, long size);
void *limeLoadTexture(const char *path, long a, long b);
void *LIME_LoadSkin(const char *path);
void *LIME_LoadBones(const char *path);
void *LIME_LoadScene(const char *path, long a, const char *tex, long b);
void  LIME_LoadMeshSetTextures(void *meshset, const char *tex);
void *LIME_SceneMeshSet(void *scene);

/* One 88-byte frame record (`animatedcharacter_meshbase`), two halves: the
 * body and the second skin. LIME_RenderMeshSingleIndexed (0x5e358) reads
 * +0x00/+0x04/+0x1c/+0x20/+0x24 for half 0 and +0x08/+0x0c/+0x2c/+0x30/+0x34
 * for half 1; IsAFrameVisible (0x5b9dc) reads the two flags. This is NOT a
 * MESHINFO, though both are 88 bytes: MESHINFO's +0x18 is a vertex pointer,
 * this one's is a flag. */
typedef struct MESHREC {
    long   colsSize;                    /* 0x00  vertices, half 0 */
    long   field04;                     /* 0x04  faces, half 0 (skin +8) */
    long   cols2Size;                   /* 0x08  vertices, half 1 */
    long   field0c;                     /* 0x0c  faces, half 1 (skin2 +8) */
    uint8_t _pad10[8];                  /* 0x10 */
    long   hasCols;                     /* 0x18  half 0 drawn */
    void  *P32 indexes;                     /* 0x1c  animatedcharacter_indexes */
    void  *P32 uvs;                         /* 0x20  animatedcharacter_UV */
    void  *P32 cols;                        /* 0x24  animatedcharacter_cols */
    long   hasCols2;                    /* 0x28  half 1 drawn */
    void  *P32 indexes2;                    /* 0x2c */
    void  *P32 uvs2;                        /* 0x30 */
    void  *P32 cols2;                       /* 0x34  animatedcharacter_cols2 */
    uint8_t _pad38[MESHREC_BYTES - 0x38];
} MESHREC;

extern uint16_t RenderIndexes[];        /* 0x0036a820, slot 0x000f3244 */
int WantThisFrame(long frame);

/* Port, not in the binary: the select screen's (and p's) fighters load the
 * _LITE skins, 256 square. From IPAD up the fight's own skin is taken
 * instead, 1024 square and on the same layout -- _DIFFUSE2_LITE and
 * _DIFFUSE_LITE2 become _DIFFUSE2, _DIFFUSE_LITE becomes _DIFFUSE -- and
 * the _LITE one is still the fallback. */
extern int PortTextureQuality;          /* runtime/draw_gl.c */

static TEXTURE *port_load_lite(const char *path)
{
    static const char *const from[3] = { "_DIFFUSE2_LITE.", "_DIFFUSE_LITE2.",
                                         "_DIFFUSE_LITE." };
    static const char *const to[3]   = { "_DIFFUSE2.", "_DIFFUSE2.",
                                         "_DIFFUSE." };
    char big[200];
    const char *hit;
    TEXTURE *t;
    int i;

    if (PortTextureQuality > 0) {
        for (i = 0; i < 3; i++) {
            hit = strstr(path, from[i]);
            if (hit != NULL && strlen(path) < sizeof(big) - 8) {
                snprintf(big, sizeof(big), "%.*s%s%s", (int)(hit - path), path,
                         to[i], hit + strlen(from[i]));
                t = limeLoadTexture(big, 0, 0);
                if (t != NULL)
                    return t;
                break;
            }
        }
    }
    return limeLoadTexture((char *)path, 0, 0);
}

/* Port, not in the binary. The `.lighting` file is baked for the game's own
 * skin: `need` bytes, a colour per unwelded vertex per frame. A skin brought
 * in with REPLACE MODEL has its own vertex count, and slicing the file by it
 * read past its end -- colours from the heap, the fighter drawn black. When
 * the file does not fit, every frame gets the file's average light (a mid
 * grey without one), flat but the model's own. */
long limeFileSize(const char *name);    /* the platform's, as text.c */

static void *port_fit_lighting(void *lighting, const char *path, size_t need)
{
    size_t have = lighting ? (size_t)limeFileSize(path) : 0, k;
    unsigned long sum = 0;
    unsigned char *out;

    if (lighting && have >= need)
        return lighting;
    for (k = 0; k < have; k++)
        sum += ((const unsigned char *)lighting)[k];
    out = (unsigned char *)limeMalloc("port_lighting", need ? need : 1);
    if (out == NULL)
        return lighting;
    memset(out, have ? (int)(sum / have) : 0xb4, need);
    printf("LAC: %s is %lu bytes, the skin needs %lu: flat light\n", path,
           (unsigned long)have, (unsigned long)need);
    if (lighting)
        limeFree(lighting);
    return out;
}

/* Port, not in the binary. The `.lighting` bake, made here for a skin a mod
 * brings (REPLACE MODEL), so it is shaded as the game's own fighters are
 * instead of flat. The shipped bakes are exactly what DrawSkinnedMesh2's lit
 * path gives (flags 1): each animation frame posed, each vertex's skinned
 * normal through LightVert with the lights the binary ships -- light 1 from
 * (0, -300, -50), power 2, exponent 3.5, light 0 at power 0 -- times 255,
 * one byte an unwelded vertex. Checked against the game's own files: Sonya,
 * Scorpion and Liu Kang come out byte for byte (scratch script over the
 * launcher's skin reader). Frame i is the meshbase's frame i, skin 1's
 * bytes then skin 2's, as LoadAnimatedCharacter slices them. The light
 * globals are set for the bake and put back. Each frame is baked the first
 * time it is drawn (port_bake_frame): all of them at once, 500 of 25,000
 * vertices, held every change of fighter for 0.3 to 0.9 s. */
extern float g_lightDir0[3], g_lightDir1[3];   /* lime/lime_globals.c */
double plat_time(void);
#define BAKES 32
static struct { const void *meshes; long frames, size1, size2; unsigned char *done; } g_bake[BAKES];
extern float g_lightPower0, g_lightPower1, g_lightExp0, g_lightExp1;
/* the character's frames to be baked as they are drawn; what stands in the
 * file's place until then, or NULL */
static void *port_bake_lighting(ANIMATEDCHARACTER *c, long frames, long size1, long size2)
{
    static int next;
    const void *meshes = (const void *)(uintptr_t)(unsigned long)((const long *)c)[1];
    size_t all = (size_t)frames * (size_t)(size1 + size2);
    unsigned char *out, *done;
    int k;

    if (frames <= 0 || all == 0)
        return NULL;
    out = (unsigned char *)limeMalloc("port_lighting", all);
    done = (unsigned char *)calloc((size_t)frames, 1);
    if (out == NULL || done == NULL) {
        free(done);
        if (out)
            limeFree(out);
        return NULL;
    }
    memset(out, 128, all);
    k = next++ % BAKES;
    free(g_bake[k].done);
    g_bake[k].meshes = meshes;
    g_bake[k].frames = frames;
    g_bake[k].size1 = size1;
    g_bake[k].size2 = size2;
    g_bake[k].done = done;
    return out;
}

/* that memory is another character's now */
static void port_bake_forget(const void *meshes)
{
    int k;

    for (k = 0; k < BAKES; k++)
        if (g_bake[k].meshes == meshes) {
            free(g_bake[k].done);
            memset(&g_bake[k], 0, sizeof g_bake[k]);
        }
}

/* frame f is about to be drawn: its light, once. The bones and RenderVerts
 * are left as the bake had them: before the pose is made */
static void port_bake_frame(ANIMATEDCHARACTER *c, long f)
{
    char *P32 *w = (char *P32 *)c;
    const long *n = (const long *)c;
    const void *meshes = (const void *)(uintptr_t)(unsigned long)n[1];
    SKININFO *skin, *s2;
    MESHREC *m;
    float d0[3], d1[3], p0, p1, e0, e1;
    int k;

    for (k = 0; k < BAKES && g_bake[k].meshes != meshes; k++)
        ;
    if (k == BAKES || meshes == NULL || f < 0 || f >= g_bake[k].frames || g_bake[k].done[f])
        return;
    m = (MESHREC *)(uintptr_t)(unsigned long)n[1] + f;
    if (m->cols == NULL)
        return;
    g_bake[k].done[f] = 1;
    skin = (SKININFO *)w[0x30 / 4];
    s2 = *(SKININFO *P32 *)(void *)skin;    /* SKIN_NEXT */
    memcpy(d0, g_lightDir0, sizeof d0);
    memcpy(d1, g_lightDir1, sizeof d1);
    p0 = g_lightPower0; p1 = g_lightPower1;
    e0 = g_lightExp0;   e1 = g_lightExp1;
    g_lightDir0[0] = 68.0f; g_lightDir0[1] = 462.0f;  g_lightDir0[2] = 247.0f;
    g_lightDir1[0] = 0.0f;  g_lightDir1[1] = -300.0f; g_lightDir1[2] = -50.0f;
    g_lightPower0 = 0.0f;   g_lightExp0 = 0.8f;
    g_lightPower1 = 2.0f;   g_lightExp1 = 3.5f;
    GenerateMatrices(w[0x3c / 4], (BONESINFO *)w[0x34 / 4], f, f, 0.0f, n[0x40 / 4]);
    DrawSkinnedMesh2(skin, 0, 0, 1, RenderVerts, RenderUVs, RenderRGBs, 0, 1);
    memcpy(m->cols, RenderRGBs, (size_t)g_bake[k].size1);
    if (s2 != NULL && g_bake[k].size2 > 0 && m->cols2 != NULL) {
        DrawSkinnedMesh2(s2, 0, 0, 1, RenderVerts, RenderUVs, RenderRGBs, 0, 1);
        memcpy(m->cols2, RenderRGBs, (size_t)g_bake[k].size2);
    }
    memcpy(g_lightDir0, d0, sizeof d0);
    memcpy(g_lightDir1, d1, sizeof d1);
    g_lightPower0 = p0; g_lightPower1 = p1;
    g_lightExp0 = e0;   g_lightExp1 = e1;
}

/* Port, not in the binary: Noob Saibot's Disabler throw. Its three poses
 * (drawn back, the two-hand lunge, down on one knee with the front hand
 * raised and the back one straight out) are the MUGEN characters' action
 * 1200 / 54100, marked joint by joint on the HD character's sprites 100-4700,
 * 4701 and 4702 (Mortal Kombat Trilogy HD, the user's copy), as the user
 * asked. Noob's skeleton is fitted to them from his idle -- bone directions in
 * the game's view, the limbs near the picture plane, the feet (and on the
 * third the back knee) on the floor, the feet flat, the tabard (bones 45..47,
 * hung from the hip) given the idle's world rotation so it hangs and does not
 * swing out stiff with the hip -- with the spine held
 * stiff: bent much at one vertebra, the skin's weights swell the back into a
 * hump. The kneel is fitted from the lunge, not from the idle (from the idle
 * it fell into a twisted hip). Written at load into three frames of his
 * animation that his frame list never names (338..340); his SZICEPRO frames,
 * the throw Ermac's zap plays, are pointed at them (port_noob_frames). Root,
 * then the rotation (x, y, z, w) of every bone, by slot.
 *
 * Refitted (the user's review against the HD sprites): the body turned to
 * profile as the HD draws it -- the pelvis yawed until the hip line runs into
 * the screen, the spine yawed back until the shoulder line does -- then every
 * arm and leg segment set to the HD's angle in the picture plane; the thighs and
 * the root's height left free to put the front foot and (kneeling) the back
 * knee on the floor. The palms as in the HD: the raised one facing forward,
 * fingers up; the low one facing down, fingers forward. Each hand's turn about
 * its own length is moved into the forearm. Last, to spare the skin: each
 * collarbone turned (at most 25 degrees an axis) and each upper arm twisted
 * about its length, the hands and arms kept where they are, to whatever cuts
 * the spread between the bones that share the vertices of shoulder, back and
 * elbow -- from up to 34 units to 21..23. Then the kneel's legs: thighs,
 * shins and the root's height free, the front foot on the floor, the back
 * knee down on it and the back toe not through it, as near the HD's angles
 * as that allows; and on all three the spine (from bone 3, above the hips)
 * leaned to the HD's pelvis-to-neck angle, the arms and hands kept. The
 * kneel's back foot on its toes, pointing back and down to the floor.
 * Then the kneel again: the hips levelled (the pelvis rolled 24 degrees; the
 * front hip sat 10 units above the back one), which lets the legs take the
 * HD's angles -- front thigh level, back thigh -112, back shin -164 -- with
 * the front foot and the back knee on the floor, even with this model's thigh
 * longer than its shin (54.6 to 42; the HD's shin is the longer). The arms
 * keep their pose in the world. (A second collarbone relax, up to 35 degrees
 * an axis, cut the stretch 26 -> 21 but broke the back arm's shoulder in the
 * game -- Mary -- and was taken out.) */
#define NOOB_LUNGE_FRAME 338
static const float noob_lunge_root[3][3] = {
    { 1.807765f, 101.784501f, 3.925134f },
    { 1.807765f, 88.502410f, 3.925134f },
    { 1.807765f, 54.239798f, 3.925134f },
};
static const float noob_lunge_q[3][48][4] = {
    {
        { -0.521489f, -0.452954f, -0.451745f, 0.564631f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033897f, 0.015597f, -0.029506f, 0.998868f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928047f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { 0.008894f, -0.023532f, -0.466723f, 0.884046f },
        { -0.101352f, 0.106110f, 0.043961f, 0.988198f },
        { -0.289931f, -0.203863f, 0.378748f, 0.854944f },
        { 0.572260f, 0.399429f, 0.000422f, 0.716222f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { 0.030446f, 0.024132f, 0.149694f, 0.987969f },
        { -0.000000f, 0.000000f, 0.514528f, 0.857473f },
        { -0.014556f, -0.014955f, 0.223497f, 0.974481f },
        { 0.000000f, 0.000000f, 0.508732f, 0.860925f },
        { 0.015149f, -0.033798f, 0.165484f, 0.985517f },
        { 0.000000f, 0.000000f, 0.578352f, 0.815788f },
        { -0.022823f, -0.075058f, 0.209198f, 0.974721f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.180237f, -0.401721f, -0.460644f, 0.770676f },
        { 0.084238f, 0.137334f, -0.652628f, 0.740351f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.411648f, 0.895814f, 0.166870f, -0.014727f },
        { -0.028168f, 0.069946f, -0.225889f, 0.971230f },
        { 0.171506f, 0.078615f, -0.033077f, 0.981484f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.073201f, 0.995121f, 0.039426f, -0.053123f },
        { -0.013144f, -0.000648f, -0.016621f, 0.999775f },
        { 0.097104f, -0.031508f, 0.061639f, 0.992864f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.521489f, -0.452954f, -0.451745f, 0.564631f },
        { -0.123909f, -0.733646f, -0.010624f, 0.668055f },
        { -0.058458f, -0.039847f, 0.138914f, 0.987774f },
        { -0.261153f, 0.098231f, 0.013570f, 0.960190f },
        { -0.031920f, -0.005924f, -0.036163f, 0.998818f },
        { 0.048487f, -0.056196f, 0.009022f, 0.997201f },
        { 0.160512f, -0.007803f, 0.028063f, 0.986604f },
        { 0.033831f, 0.009765f, -0.025095f, 0.999065f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928047f },
        { 0.673432f, 0.025884f, 0.724952f, 0.142353f },
        { -0.038831f, -0.221709f, -0.490562f, 0.841835f },
        { 0.924317f, -0.038436f, 0.087933f, 0.369363f },
        { 0.000518f, 0.362954f, 0.379634f, 0.850965f },
        { 0.536305f, 0.220484f, -0.176861f, 0.795289f },
        { -0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { 0.025908f, 0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, 0.000000f, -0.072843f, 0.997343f },
        { -0.010300f, -0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171886f, 0.985117f },
        { 0.023237f, -0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { 0.003244f, -0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, -0.000000f, 0.003033f, 0.999995f },
        { -0.616465f, -0.122197f, 0.771896f, 0.096000f },
        { 0.428802f, -0.401568f, -0.598215f, 0.544988f },
        { 0.943809f, -0.105160f, -0.051149f, 0.309110f },
        { -0.001735f, -0.085123f, 0.098111f, 0.991527f },
        { -0.536305f, -0.220484f, -0.176861f, 0.795289f },
        { 0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { -0.025908f, -0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, -0.000000f, -0.072843f, 0.997343f },
        { 0.010300f, 0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171887f, 0.985117f },
        { -0.023237f, 0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { -0.003244f, 0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, 0.000000f, 0.003033f, 0.999995f },
        { 0.589087f, 0.802739f, 0.065608f, -0.065435f },
        { 0.003647f, 0.034783f, -0.385819f, 0.921911f },
        { 0.066713f, 0.075311f, -0.078190f, 0.991849f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.104880f, 0.964101f, 0.239021f, -0.048772f },
        { -0.019088f, 0.112811f, -0.297407f, 0.947871f },
        { 0.300271f, -0.059086f, 0.345049f, 0.887292f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.233829f, 0.760270f, 0.558506f, 0.235339f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.521489f, -0.452954f, -0.451745f, 0.564631f },
        { -0.090486f, -0.577451f, -0.116309f, 0.803016f },
        { 0.013480f, -0.158864f, -0.005472f, 0.987193f },
        { -0.292132f, 0.030879f, 0.095577f, 0.951089f },
        { -0.035028f, -0.053260f, -0.009192f, 0.997924f },
        { 0.047911f, -0.090233f, 0.028327f, 0.994364f },
        { 0.160428f, -0.023394f, 0.039989f, 0.985960f },
        { 0.033757f, 0.003621f, -0.017608f, 0.999268f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928047f },
        { 0.795326f, 0.133830f, 0.572125f, 0.149060f },
        { -0.199114f, -0.189139f, -0.359230f, 0.891927f },
        { 0.853052f, -0.140044f, 0.345683f, 0.364956f },
        { -0.003991f, 0.122425f, 0.134868f, 0.983263f },
        { 0.536305f, 0.220484f, -0.176861f, 0.795289f },
        { -0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { 0.025908f, 0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, 0.000000f, -0.072843f, 0.997343f },
        { -0.010300f, -0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171886f, 0.985117f },
        { 0.023237f, -0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { 0.003244f, -0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, -0.000000f, 0.003033f, 0.999995f },
        { -0.494019f, -0.136943f, 0.849881f, 0.122046f },
        { 0.398139f, -0.285289f, -0.665956f, 0.562671f },
        { 0.937118f, 0.020200f, 0.009116f, 0.348309f },
        { 0.003292f, -0.104881f, 0.117251f, 0.987543f },
        { -0.536305f, -0.220484f, -0.176861f, 0.795289f },
        { 0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { -0.025908f, -0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, -0.000000f, -0.072843f, 0.997343f },
        { 0.010300f, 0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171887f, 0.985117f },
        { -0.023237f, 0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { -0.003244f, 0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, 0.000000f, 0.003033f, 0.999995f },
        { 0.692231f, 0.704328f, 0.138934f, 0.073730f },
        { 0.166055f, 0.012995f, -0.696362f, 0.698095f },
        { -0.014370f, 0.066660f, -0.068684f, 0.995305f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { -0.211713f, 0.972945f, 0.089780f, 0.022264f },
        { 0.147901f, -0.026473f, -0.435578f, 0.887522f },
        { 0.179746f, -0.077164f, -0.729453f, 0.655466f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694920f },
        { 0.053107f, 0.721294f, 0.587335f, 0.363251f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
};

static void port_noob_lunge(const char *name, char *frames, int32_t fsz,
                            int32_t nframes)
{
    int k, j;

    if (strcmp(name, "NOOBSAIBOTFRAMES") != 0 || fsz != 16 + 48 * 20
        || nframes <= NOOB_LUNGE_FRAME + 2)
        return;
    for (k = 0; k < 3; k++) {
        char *fr = frames + (size_t)(NOOB_LUNGE_FRAME + k) * fsz;

        /* the header's first word: a frame is only built (the lighting
         * copied, LoadAnimatedCharacter) when it reads above 0.5; the
         * frames his list never names do not -- take frame 216's, his idle */
        memcpy(fr, frames + (size_t)216 * fsz, 4);
        memcpy(fr + 4, noob_lunge_root[k], sizeof noob_lunge_root[k]);
        for (j = 0; j < 48; j++)
            memcpy(fr + 16 + j * 20, noob_lunge_q[k][j],
                   sizeof noob_lunge_q[k][j]);
        /* the hands, as the HD sprites have them: in the guard (100-4700)
         * his closed fists, wrist and fingers as his idle has them (slots
         * 12..22 and 26..36, port_noob_stance -- the table's came from an
         * offline copy without them and drew them deformed); in the lunge and
         * the kneel (4701, 4702) open, fingers straight, palm out: the table
         * carries the fitted wrists and the fingers of his own frame 34, the
         * one of his frames with both hands most open, and the wrist bent back
         * (about its palm's normal, at most 70 degrees) until the fingers point
         * as near straight up as it goes; the back hand's forearm then turned
         * about its own length (and its wrist bent again) until its palm faces
         * the way the front one does -- it came out palm up -- and its wrist then
         * bent so the fingers point forward, a little up, as in 4701/4702, and
         * turned 180 degrees about the fingers (the user's correction, in two
         * steps of 90); then each wrist's twist about the forearm moved into
         * the forearm, the hand left where it is: a twist at the wrist wrung
         * the skin there (the user saw it); last, the back forearm turned a
         * further 315 degrees about its length: the open hand, back up,
         * fingers forward, the one the user picked from eight offline renders */
        if (k == 0) {
            memcpy(fr + 16 + 12 * 20,
                   frames + (size_t)216 * fsz + 16 + 12 * 20, 11 * 20);
            memcpy(fr + 16 + 26 * 20,
                   frames + (size_t)216 * fsz + 16 + 26 * 20, 11 * 20);
        }
    }
}

/* Port, not in the binary: Noob Saibot's Teleport Slam, posed after Mortal
 * Kombat Trilogy HD (the user's copy): its animation 54120 rising (sprites
 * 24-4500..4505: elbows out and hands up, arms straight out, arms down, hands
 * together at the chest, hands up by the head, arms straight up on his toes,
 * facing the camera) and 54122 catching (57-4501..4503: the lunge with the
 * near arm straight out, the crouch, the squat, in profile; 57-4500, the
 * guard, is his 338). The rising six are fitted from his SCVICTORY frame 281
 * (arms up, facing the camera): the back and head straightened on the first
 * five, each arm aimed at the sprite's upper-arm and forearm angles, the feet
 * set apart; the catching three from the Disabler's lunge (339), the back
 * leaned, legs and arms aimed the same way, the body lowered until the lower
 * ankle is at the stance's height, the fists his idle's. Written at load into
 * frames his list never names: 341..346 and 187, 267, 268 (315..317, also
 * unnamed, drew a glowing prop with them). The draw picks them
 * (GameCode.c, port_noob_tele_frame). Root, then the rotation (x, y, z, w) of
 * every bone, by slot. */
static const short noob_tele_frames[9] = { 341, 342, 343, 344, 345, 346, 187, 267, 268 };
static const float noob_tele_root[9][3] = {
    { -9.569759f, 112.400482f, 13.004596f },
    { -9.569759f, 112.400482f, 13.004596f },
    { -9.569759f, 112.400482f, 13.004596f },
    { -9.569759f, 112.400482f, 13.004596f },
    { -9.569759f, 112.400482f, 13.004596f },
    { -9.569759f, 112.400482f, 13.004596f },
    { 1.807765f, 101.679064f, 3.925134f },
    { 1.807765f, 87.326922f, 3.925134f },
    { 1.807765f, 64.979446f, 3.925134f },
};
static const float noob_tele_q[9][48][4] = {
    {
        { -0.515374f, -0.519225f, -0.486527f, 0.477583f },
        { -0.519590f, -0.478818f, -0.528042f, 0.471096f },
        { 0.063266f, -0.028366f, 0.113863f, 0.991074f },
        { -0.007793f, 0.025311f, -0.071828f, 0.997065f },
        { 0.006882f, -0.000010f, 0.000199f, 0.999976f },
        { -0.007176f, -0.000009f, -0.000346f, 0.999974f },
        { -0.026163f, 0.000031f, 0.000082f, 0.999658f },
        { 0.076106f, -0.000019f, -0.000248f, 0.997100f },
        { -0.057970f, -0.027546f, 0.189955f, 0.979693f },
        { -0.922825f, -0.306637f, -0.228218f, 0.047796f },
        { -0.214362f, 0.343369f, 0.250195f, 0.879516f },
        { -0.055712f, -0.424344f, -0.042337f, 0.902793f },
        { -0.901804f, 0.089623f, -0.135867f, 0.400322f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.920190f, -0.325772f, 0.216982f, 0.006488f },
        { 0.184130f, -0.344971f, 0.246424f, 0.886773f },
        { 0.055034f, 0.426271f, -0.012380f, 0.902835f },
        { 0.900045f, -0.086257f, -0.133207f, 0.405876f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { -0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.077977f, 0.991868f, 0.073095f, -0.069096f },
        { -0.005883f, -0.039316f, -0.006349f, 0.999189f },
        { -0.215051f, -0.030250f, -0.211607f, 0.952922f },
        { -0.100417f, 0.021571f, 0.891646f, 0.440930f },
        { 0.072723f, 0.995621f, -0.054767f, 0.021243f },
        { 0.003504f, 0.039657f, -0.003655f, 0.999201f },
        { 0.068902f, -0.036828f, -0.190002f, 0.978670f },
        { 0.017522f, 0.035309f, 0.861308f, 0.506551f },
        { 0.113663f, 0.686619f, 0.697233f, 0.171760f },
        { 0.015291f, 0.161607f, 0.023422f, 0.986459f },
        { 0.001070f, 0.089613f, 0.001817f, 0.995974f },
    },
    {
        { -0.515374f, -0.519225f, -0.486527f, 0.477583f },
        { -0.519590f, -0.478818f, -0.528042f, 0.471096f },
        { 0.063266f, -0.028366f, 0.113863f, 0.991074f },
        { -0.007793f, 0.025311f, -0.071828f, 0.997065f },
        { 0.006882f, -0.000010f, 0.000199f, 0.999976f },
        { -0.007176f, -0.000009f, -0.000346f, 0.999974f },
        { -0.026163f, 0.000031f, 0.000082f, 0.999658f },
        { 0.076106f, -0.000019f, -0.000248f, 0.997100f },
        { -0.057970f, -0.027546f, 0.189955f, 0.979693f },
        { -0.922825f, -0.306637f, -0.228218f, 0.047796f },
        { -0.140354f, 0.538731f, 0.132414f, 0.820083f },
        { -0.008261f, -0.062926f, 0.015674f, 0.997861f },
        { -0.901804f, 0.089623f, -0.135867f, 0.400322f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.920190f, -0.325772f, 0.216982f, 0.006488f },
        { 0.086917f, -0.541215f, 0.105158f, 0.829743f },
        { 0.007779f, 0.060255f, 0.023971f, 0.997865f },
        { 0.900045f, -0.086257f, -0.133207f, 0.405876f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { -0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.077977f, 0.991868f, 0.073095f, -0.069096f },
        { -0.005883f, -0.039316f, -0.006349f, 0.999189f },
        { -0.215051f, -0.030250f, -0.211607f, 0.952922f },
        { -0.100417f, 0.021571f, 0.891646f, 0.440930f },
        { 0.072723f, 0.995621f, -0.054767f, 0.021243f },
        { 0.003504f, 0.039657f, -0.003655f, 0.999201f },
        { 0.068902f, -0.036828f, -0.190002f, 0.978670f },
        { 0.017522f, 0.035309f, 0.861308f, 0.506551f },
        { 0.113663f, 0.686619f, 0.697233f, 0.171760f },
        { 0.015291f, 0.161607f, 0.023422f, 0.986459f },
        { 0.001070f, 0.089613f, 0.001817f, 0.995974f },
    },
    {
        { -0.515374f, -0.519225f, -0.486527f, 0.477583f },
        { -0.519590f, -0.478818f, -0.528042f, 0.471096f },
        { 0.063266f, -0.028366f, 0.113863f, 0.991074f },
        { -0.007793f, 0.025311f, -0.071828f, 0.997065f },
        { 0.006882f, -0.000010f, 0.000199f, 0.999976f },
        { -0.007176f, -0.000009f, -0.000346f, 0.999974f },
        { -0.026163f, 0.000031f, 0.000082f, 0.999658f },
        { 0.076106f, -0.000019f, -0.000248f, 0.997100f },
        { -0.057970f, -0.027546f, 0.189955f, 0.979693f },
        { -0.922825f, -0.306637f, -0.228218f, 0.047796f },
        { -0.037956f, 0.688506f, -0.538978f, 0.483757f },
        { -0.005015f, -0.038198f, -0.055976f, 0.997689f },
        { -0.901804f, 0.089623f, -0.135867f, 0.400322f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.920190f, -0.325772f, 0.216982f, 0.006488f },
        { 0.022066f, 0.616604f, 0.613393f, -0.493013f },
        { 0.006552f, 0.050753f, -0.044906f, 0.997680f },
        { 0.900045f, -0.086257f, -0.133207f, 0.405876f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { -0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.077977f, 0.991868f, 0.073095f, -0.069096f },
        { -0.005883f, -0.039316f, -0.006349f, 0.999189f },
        { -0.215051f, -0.030250f, -0.211607f, 0.952922f },
        { -0.100417f, 0.021571f, 0.891646f, 0.440930f },
        { 0.072723f, 0.995621f, -0.054767f, 0.021243f },
        { 0.003504f, 0.039657f, -0.003655f, 0.999201f },
        { 0.068902f, -0.036828f, -0.190002f, 0.978670f },
        { 0.017522f, 0.035309f, 0.861308f, 0.506551f },
        { 0.113663f, 0.686619f, 0.697233f, 0.171760f },
        { 0.015291f, 0.161607f, 0.023422f, 0.986459f },
        { 0.001070f, 0.089613f, 0.001817f, 0.995974f },
    },
    {
        { -0.515374f, -0.519225f, -0.486527f, 0.477583f },
        { -0.519590f, -0.478818f, -0.528042f, 0.471096f },
        { 0.063266f, -0.028366f, 0.113863f, 0.991074f },
        { -0.007793f, 0.025311f, -0.071828f, 0.997065f },
        { 0.006882f, -0.000010f, 0.000199f, 0.999976f },
        { -0.007176f, -0.000009f, -0.000346f, 0.999974f },
        { -0.026163f, 0.000031f, 0.000082f, 0.999658f },
        { 0.076106f, -0.000019f, -0.000248f, 0.997100f },
        { -0.057970f, -0.027546f, 0.189955f, 0.979693f },
        { -0.922825f, -0.306637f, -0.228218f, 0.047796f },
        { -0.111066f, 0.564699f, -0.614834f, 0.539221f },
        { 0.027678f, 0.210816f, -0.660801f, 0.719814f },
        { -0.901804f, 0.089623f, -0.135867f, 0.400322f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.920190f, -0.325772f, 0.216982f, 0.006488f },
        { 0.057165f, -0.502032f, -0.660031f, 0.555927f },
        { -0.001219f, -0.009442f, -0.694409f, 0.719518f },
        { 0.900045f, -0.086257f, -0.133207f, 0.405876f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { -0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.077977f, 0.991868f, 0.073095f, -0.069096f },
        { -0.005883f, -0.039316f, -0.006349f, 0.999189f },
        { -0.215051f, -0.030250f, -0.211607f, 0.952922f },
        { -0.100417f, 0.021571f, 0.891646f, 0.440930f },
        { 0.072723f, 0.995621f, -0.054767f, 0.021243f },
        { 0.003504f, 0.039657f, -0.003655f, 0.999201f },
        { 0.068902f, -0.036828f, -0.190002f, 0.978670f },
        { 0.017522f, 0.035309f, 0.861308f, 0.506551f },
        { 0.113663f, 0.686619f, 0.697233f, 0.171760f },
        { 0.015291f, 0.161607f, 0.023422f, 0.986459f },
        { 0.001070f, 0.089613f, 0.001817f, 0.995974f },
    },
    {
        { -0.515374f, -0.519225f, -0.486527f, 0.477583f },
        { -0.519590f, -0.478818f, -0.528042f, 0.471096f },
        { 0.063266f, -0.028366f, 0.113863f, 0.991074f },
        { -0.007793f, 0.025311f, -0.071828f, 0.997065f },
        { 0.006882f, -0.000010f, 0.000199f, 0.999976f },
        { -0.007176f, -0.000009f, -0.000346f, 0.999974f },
        { -0.026163f, 0.000031f, 0.000082f, 0.999658f },
        { 0.076106f, -0.000019f, -0.000248f, 0.997100f },
        { -0.057970f, -0.027546f, 0.189955f, 0.979693f },
        { -0.922825f, -0.306637f, -0.228218f, 0.047796f },
        { -0.296480f, 0.101125f, 0.301701f, 0.900472f },
        { -0.052932f, -0.403167f, -0.168954f, 0.897836f },
        { -0.901804f, 0.089623f, -0.135867f, 0.400322f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.920190f, -0.325772f, 0.216982f, 0.006488f },
        { 0.294521f, -0.093096f, 0.308511f, 0.899673f },
        { 0.052097f, 0.403521f, -0.168107f, 0.897885f },
        { 0.900045f, -0.086257f, -0.133207f, 0.405876f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { -0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.077977f, 0.991868f, 0.073095f, -0.069096f },
        { -0.005883f, -0.039316f, -0.006349f, 0.999189f },
        { -0.215051f, -0.030250f, -0.211607f, 0.952922f },
        { -0.100417f, 0.021571f, 0.891646f, 0.440930f },
        { 0.072723f, 0.995621f, -0.054767f, 0.021243f },
        { 0.003504f, 0.039657f, -0.003655f, 0.999201f },
        { 0.068902f, -0.036828f, -0.190002f, 0.978670f },
        { 0.017522f, 0.035309f, 0.861308f, 0.506551f },
        { 0.113663f, 0.686619f, 0.697233f, 0.171760f },
        { 0.015291f, 0.161607f, 0.023422f, 0.986459f },
        { 0.001070f, 0.089613f, 0.001817f, 0.995974f },
    },
    {
        { -0.515374f, -0.519225f, -0.486527f, 0.477583f },
        { -0.519590f, -0.478818f, -0.528042f, 0.471096f },
        { 0.063266f, -0.028366f, 0.113863f, 0.991074f },
        { -0.011128f, 0.001141f, -0.135996f, 0.990646f },
        { 0.006826f, 0.005146f, -0.130996f, 0.991346f },
        { -0.007116f, 0.010978f, -0.123856f, 0.992214f },
        { -0.024864f, 0.008779f, -0.311378f, 0.949920f },
        { 0.074480f, -0.023812f, -0.204084f, 0.975826f },
        { -0.057970f, -0.027546f, 0.189955f, 0.979693f },
        { -0.922825f, -0.306637f, -0.228218f, 0.047796f },
        { -0.359415f, 0.110710f, -0.290695f, 0.879807f },
        { -0.000000f, -0.000000f, -0.130172f, 0.991491f },
        { -0.901804f, 0.089623f, -0.135867f, 0.400322f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.920190f, -0.325772f, 0.216982f, 0.006488f },
        { 0.343820f, -0.070446f, -0.375679f, 0.857724f },
        { 0.000000f, 0.000000f, -0.128044f, 0.991769f },
        { 0.900045f, -0.086257f, -0.133207f, 0.405876f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, -0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, 0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { -0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.118253f, 0.990808f, 0.063435f, 0.017098f },
        { 0.000000f, -0.000000f, -0.147989f, 0.988989f },
        { -0.215051f, -0.030250f, -0.211607f, 0.952922f },
        { -0.100417f, 0.021571f, 0.891646f, 0.440930f },
        { -0.102988f, -0.992554f, 0.049303f, 0.042413f },
        { -0.000000f, -0.000000f, -0.088008f, 0.996120f },
        { 0.068902f, -0.036828f, -0.190002f, 0.978670f },
        { 0.017522f, 0.035309f, 0.861308f, 0.506551f },
        { 0.113663f, 0.686619f, 0.697233f, 0.171760f },
        { 0.015291f, 0.161607f, 0.023422f, 0.986459f },
        { 0.001070f, 0.089613f, 0.001817f, 0.995974f },
    },
    {
        { -0.521489f, -0.452954f, -0.451745f, 0.564631f },
        { -0.123909f, -0.733646f, -0.010624f, 0.668055f },
        { -0.065812f, 0.022235f, 0.099685f, 0.992591f },
        { -0.262532f, 0.000240f, -0.000284f, 0.964923f },
        { -0.031936f, 0.000023f, 0.000199f, 0.999490f },
        { 0.048604f, -0.000047f, -0.000347f, 0.998818f },
        { 0.160326f, 0.014196f, -0.026830f, 0.986597f },
        { 0.033831f, 0.009765f, -0.025095f, 0.999065f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928048f },
        { 0.673432f, 0.025884f, 0.724952f, 0.142353f },
        { 0.280869f, 0.116501f, -0.276070f, 0.911771f },
        { 0.671483f, -0.281793f, 0.652409f, 0.209916f },
        { 0.000518f, 0.362954f, 0.379634f, 0.850965f },
        { 0.536305f, 0.220484f, -0.176861f, 0.795289f },
        { -0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { 0.025908f, 0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, 0.000000f, -0.072843f, 0.997343f },
        { -0.010300f, -0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171886f, 0.985117f },
        { 0.023237f, -0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { 0.003244f, -0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, -0.000000f, 0.003033f, 0.999995f },
        { -0.616465f, -0.122197f, 0.771896f, 0.096000f },
        { 0.468243f, -0.373105f, -0.546838f, 0.585243f },
        { 0.910935f, -0.284537f, 0.015112f, 0.298343f },
        { -0.001735f, -0.085123f, 0.098111f, 0.991527f },
        { -0.536305f, -0.220484f, -0.176861f, 0.795289f },
        { 0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { -0.025908f, -0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, -0.000000f, -0.072843f, 0.997343f },
        { 0.010300f, 0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171887f, 0.985117f },
        { -0.023237f, 0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { -0.003244f, 0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, 0.000000f, 0.003033f, 0.999995f },
        { 0.374754f, 0.924273f, 0.066487f, -0.029290f },
        { -0.005804f, -0.000114f, -0.253990f, 0.967190f },
        { 0.066713f, 0.075311f, -0.078190f, 0.991849f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { -0.051271f, 0.968594f, 0.243256f, -0.004849f },
        { -0.020108f, 0.019746f, -0.052101f, 0.998244f },
        { 0.300271f, -0.059086f, 0.345049f, 0.887292f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.233829f, 0.760270f, 0.558506f, 0.235339f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.521489f, -0.452954f, -0.451745f, 0.564631f },
        { -0.123909f, -0.733646f, -0.010624f, 0.668055f },
        { -0.068020f, 0.008780f, 0.234131f, 0.969783f },
        { -0.262532f, 0.000240f, -0.000284f, 0.964923f },
        { -0.031936f, 0.000023f, 0.000199f, 0.999490f },
        { 0.048604f, -0.000047f, -0.000347f, 0.998818f },
        { 0.157263f, 0.080394f, -0.145803f, 0.973420f },
        { 0.033831f, 0.009765f, -0.025095f, 0.999065f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928048f },
        { 0.673432f, 0.025884f, 0.724952f, 0.142353f },
        { 0.243112f, 0.281963f, -0.173921f, 0.911671f },
        { 0.465920f, -0.482148f, 0.726997f, 0.148079f },
        { 0.000518f, 0.362954f, 0.379634f, 0.850965f },
        { 0.536305f, 0.220484f, -0.176861f, 0.795289f },
        { -0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { 0.025908f, 0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, 0.000000f, -0.072843f, 0.997343f },
        { -0.010300f, -0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171886f, 0.985117f },
        { 0.023237f, -0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { 0.003244f, -0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, -0.000000f, 0.003033f, 0.999995f },
        { -0.616465f, -0.122197f, 0.771896f, 0.096000f },
        { 0.404586f, -0.425481f, -0.382947f, 0.713181f },
        { 0.719107f, -0.652729f, 0.036900f, 0.235517f },
        { -0.001735f, -0.085123f, 0.098111f, 0.991527f },
        { -0.536305f, -0.220484f, -0.176861f, 0.795289f },
        { 0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { -0.025908f, -0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, -0.000000f, -0.072843f, 0.997343f },
        { 0.010300f, 0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171887f, 0.985117f },
        { -0.023237f, 0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { -0.003244f, 0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, 0.000000f, 0.003033f, 0.999995f },
        { 0.731952f, 0.676028f, 0.047399f, -0.070603f },
        { -0.018515f, -0.002292f, -0.552661f, 0.833198f },
        { 0.066713f, 0.075311f, -0.078190f, 0.991849f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.547807f, 0.818273f, 0.172656f, 0.022963f },
        { -0.030810f, 0.154781f, -0.525464f, 0.836051f },
        { 0.300271f, -0.059086f, 0.345049f, 0.887292f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.233829f, 0.760270f, 0.558506f, 0.235339f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.521489f, -0.452954f, -0.451745f, 0.564631f },
        { -0.123909f, -0.733646f, -0.010624f, 0.668055f },
        { -0.067310f, 0.014561f, 0.179760f, 0.981297f },
        { -0.262532f, 0.000240f, -0.000284f, 0.964923f },
        { -0.031936f, 0.000023f, 0.000199f, 0.999490f },
        { 0.048604f, -0.000047f, -0.000347f, 0.998818f },
        { 0.158887f, 0.053035f, -0.097801f, 0.981008f },
        { 0.033831f, 0.009765f, -0.025095f, 0.999065f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928048f },
        { 0.673432f, 0.025884f, 0.724952f, 0.142353f },
        { 0.062466f, -0.031899f, -0.234040f, 0.969694f },
        { 0.620418f, -0.465187f, 0.597030f, 0.205517f },
        { 0.000518f, 0.362954f, 0.379634f, 0.850965f },
        { 0.536305f, 0.220484f, -0.176861f, 0.795289f },
        { -0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { 0.025908f, 0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, 0.000000f, -0.072843f, 0.997343f },
        { -0.010300f, -0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171886f, 0.985117f },
        { 0.023237f, -0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { 0.003244f, -0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, -0.000000f, 0.003033f, 0.999995f },
        { -0.616465f, -0.122197f, 0.771896f, 0.096000f },
        { 0.536293f, -0.312955f, -0.571198f, 0.536825f },
        { 0.847926f, -0.450619f, 0.029052f, 0.277707f },
        { -0.001735f, -0.085123f, 0.098111f, 0.991527f },
        { -0.536305f, -0.220484f, -0.176861f, 0.795289f },
        { 0.000000f, 0.000000f, -0.038065f, 0.999275f },
        { -0.025908f, -0.028921f, -0.019563f, 0.999054f },
        { -0.000000f, -0.000000f, -0.072843f, 0.997343f },
        { 0.010300f, 0.018129f, -0.029554f, 0.999346f },
        { -0.000000f, -0.000000f, -0.171887f, 0.985117f },
        { -0.023237f, 0.028778f, -0.090997f, 0.995164f },
        { -0.000000f, -0.000000f, 0.001583f, 0.999999f },
        { -0.003244f, 0.078278f, -0.123945f, 0.989191f },
        { 0.000000f, 0.000000f, 0.003033f, 0.999995f },
        { 0.815716f, 0.572028f, 0.037154f, -0.077530f },
        { -0.023988f, 0.005337f, -0.762748f, 0.646229f },
        { 0.066713f, 0.075311f, -0.078190f, 0.991849f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.733742f, 0.667315f, 0.126146f, 0.020011f },
        { -0.036687f, 0.200120f, -0.724382f, 0.658694f },
        { 0.300271f, -0.059086f, 0.345049f, 0.887292f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.233829f, 0.760270f, 0.558506f, 0.235339f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
};

static void port_noob_tele_poses(const char *name, char *frames, int32_t fsz,
                                 int32_t nframes)
{
    int k, j;

    if (strcmp(name, "NOOBSAIBOTFRAMES") != 0 || fsz != 16 + 48 * 20
        || nframes <= 346)
        return;
    for (k = 0; k < 9; k++) {
        char *fr = frames + (size_t)noob_tele_frames[k] * fsz;

        memcpy(fr, frames + (size_t)216 * fsz, 4);     /* built: see above */
        memcpy(fr + 4, noob_tele_root[k], sizeof noob_tele_root[k]);
        for (j = 0; j < 48; j++)
            memcpy(fr + 16 + j * 20, noob_tele_q[k][j],
                   sizeof noob_tele_q[k][j]);
        if (k >= 6) {                   /* the catch: his idle's fists */
            memcpy(fr + 16 + 12 * 20,
                   frames + (size_t)216 * fsz + 16 + 12 * 20, 11 * 20);
            memcpy(fr + 16 + 26 * 20,
                   frames + (size_t)216 * fsz + 16 + 26 * 20, 11 * 20);
        }
    }
}

/* Port, not in the binary: FATALITY 2's gesture (MUGEN Finishers.st 3150,
 * the character's action 3120): his near arm raised from the guard forward
 * through 1100-1, -2, -3 to 1100-4, near straight up, then down again to
 * 1100-0, pointing ahead -- its angle over the horizontal 35, 50, 62, 78 and
 * 4 degrees, upper arm and forearm in line, the other arm hanging; fitted
 * offline from the guard (338's pose) as the Teleport Slam's are. Written at
 * load into five frames his list never names (93, 173, 203, 329, 333); the
 * draw picks them (port_noob_tele_frame, logic/port_noob.c). The fists are
 * his idle's (frame 216), as the guard's. */
/* Mary, 2026-12-11: refitted with the OTHER arm raised (bones 10-11-12; the
 * near one, 24-25-26, hangs) and the head pitched back looking up, 10 to 34
 * degrees with the arm, neck and head halves, about the shoulders' axis (no
 * turn); the raised hand open, its finger tips straight; standing on straight
 * legs set apart, not the guard's stance (the root raised to keep the feet on
 * the floor); and turned to face the camera, -45, -70, then -90 degrees about
 * the vertical, her "pose ideal" being the front view. After her Trilogy
 * reference. */
static const short noob_arm_frames[5] = { 93, 173, 203, 329, 333 };
static const float noob_arm_root[5][3] = {
    { 1.807765f, 105.692886f, 3.925134f },
    { 1.807765f, 105.692886f, 3.925134f },
    { 1.807765f, 105.692886f, 3.925134f },
    { 1.807765f, 105.692886f, 3.925134f },
    { 1.807765f, 105.692886f, 3.925134f },
};
static const float noob_arm_q[5][48][4] = {
    {
        { 0.308918f, 0.634550f, 0.616923f, -0.348313f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033748f, 0.025683f, -0.071888f, 0.996511f },
        { 0.371177f, -0.021643f, -0.023054f, 0.928024f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.228676f, -0.467789f, -0.402513f, 0.752904f },
        { -0.102027f, 0.000000f, 0.000001f, 0.994782f },
        { -0.474176f, -0.494297f, -0.035272f, 0.727725f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373066f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.168068f, 0.694897f, 0.669162f, -0.202715f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033583f, 0.033717f, -0.105699f, 0.993259f },
        { 0.370269f, -0.027882f, -0.057360f, 0.926732f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.277382f, -0.557972f, -0.389611f, 0.678181f },
        { -0.102027f, 0.000000f, 0.000001f, 0.994782f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727725f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033377f, 0.041710f, -0.139382f, 0.988797f },
        { 0.368911f, -0.034087f, -0.091597f, 0.924312f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.311948f, -0.621302f, -0.370637f, 0.615873f },
        { -0.102027f, 0.000001f, 0.000001f, 0.994782f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033130f, 0.049653f, -0.172894f, 0.983130f },
        { 0.367103f, -0.040250f, -0.125722f, 0.920766f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.337985f, -0.668506f, -0.348534f, 0.563374f },
        { -0.102027f, 0.000001f, 0.000002f, 0.994782f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033897f, 0.015597f, -0.029506f, 0.998868f },
        { 0.371675f, -0.013808f, 0.019864f, 0.928048f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.110244f, -0.245324f, -0.391385f, 0.880046f },
        { -0.102027f, -0.000000f, -0.000000f, 0.994782f },
        { -0.474176f, -0.494297f, -0.035271f, 0.727725f },
        { 0.538598f, 0.495453f, -0.009979f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386387f, 0.310289f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060512f, 0.373066f, 0.326182f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122113f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
};

static void port_noob_arm_poses(const char *name, char *frames, int32_t fsz,
                                int32_t nframes)
{
    int k, j;

    if (strcmp(name, "NOOBSAIBOTFRAMES") != 0 || fsz != 16 + 48 * 20
        || nframes <= 333)
        return;
    for (k = 0; k < 5; k++) {
        char *fr = frames + (size_t)noob_arm_frames[k] * fsz;

        memcpy(fr, frames + (size_t)216 * fsz, 4);
        memcpy(fr + 4, noob_arm_root[k], sizeof noob_arm_root[k]);
        for (j = 0; j < 48; j++)
            memcpy(fr + 16 + j * 20, noob_arm_q[k][j],
                   sizeof noob_arm_q[k][j]);
        /* the raised hand (12..22) keeps the fitted pose's open fingers --
         * the idle's fist on it bent them (Mary, 2026-12-11); the hanging
         * hand takes the idle's */
        memcpy(fr + 16 + 26 * 20,
               frames + (size_t)216 * fsz + 16 + 26 * 20, 11 * 20);
    }
}

/* Port, not in the binary: Rain's raised hand (logic/port_rain.c), posed in
 * Blender on Scorpion's skeleton, which he is drawn on, beside Mortal Kombat
 * Trilogy HD's own drawings of it (110-4700..4704): the arm up in five steps,
 * the head back as he looks at the sky. The orb is thrown with Noob's three
 * poses, the same drawings there and the same bones here. They go in frames
 * of Scorpion's model that no list names; each load has its own copy of the
 * frames, so a Scorpion in the same fight is not touched. Root, then the
 * rotation (x, y, z, w) of each of the 48 bones. */
static const short rain_pose_frames[8] = { 93, 173, 187, 203, 267, 340, 341, 342 };
static const float rain_ray_root[3] = { 1.807765f, 105.692886f, 3.925134f };
static const float rain_ray_q[5][48][4] = {
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.033130f, 0.049653f, -0.172894f, 0.983130f },
        { 0.367103f, -0.040250f, -0.125722f, 0.920766f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.651852f, -0.282421f, 0.047065f, 0.702220f },
        { -0.101819f, -0.034524f, -0.053747f, 0.992750f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.035239f, 0.075015f, -0.166787f, 0.982504f },
        { 0.361587f, -0.015160f, -0.130196f, 0.923079f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.627210f, -0.383373f, -0.013998f, 0.677817f },
        { -0.101819f, -0.030637f, -0.056054f, 0.992750f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.039383f, 0.125566f, -0.154233f, 0.979231f },
        { 0.349814f, 0.035036f, -0.138873f, 0.925806f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.550334f, -0.539646f, -0.132625f, 0.623158f },
        { -0.101819f, -0.024595f, -0.058955f, 0.992750f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.042421f, 0.163262f, -0.144539f, 0.975015f },
        { 0.340354f, 0.072628f, -0.145132f, 0.926186f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.482153f, -0.621516f, -0.211076f, 0.580253f },
        { -0.101819f, -0.021080f, -0.060301f, 0.992750f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { 0.049316f, 0.719541f, 0.688180f, -0.078968f },
        { -0.112635f, -0.728834f, -0.011027f, 0.675273f },
        { -0.062014f, -0.033183f, 0.133428f, 0.988560f },
        { -0.236720f, 0.105781f, -0.034363f, 0.965191f },
        { -0.031343f, 0.008173f, -0.040970f, 0.998635f },
        { 0.048173f, -0.046063f, 0.005346f, 0.997762f },
        { 0.160118f, -0.003221f, 0.024990f, 0.986776f },
        { 0.044080f, 0.184098f, -0.139056f, 0.972023f },
        { 0.334870f, 0.093467f, -0.148513f, 0.925781f },
        { 0.563688f, 0.110383f, 0.811354f, 0.108523f },
        { -0.412178f, -0.680269f, -0.279273f, 0.537914f },
        { -0.101819f, -0.018102f, -0.061261f, 0.992750f },
        { -0.474177f, -0.494297f, -0.035272f, 0.727724f },
        { 0.538599f, 0.495453f, -0.009978f, 0.681424f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.024209f, 0.386386f, 0.310290f, 0.868239f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.100192f, 0.357712f, 0.342952f, 0.862779f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.060511f, 0.373065f, 0.326183f, 0.866467f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.122112f, 0.348870f, 0.351943f, 0.859950f },
        { 0.000000f, 0.000000f, 0.000000f, 1.000000f },
        { -0.551389f, -0.224322f, 0.802911f, -0.031358f },
        { 0.084435f, -0.456007f, -0.313012f, 0.828826f },
        { 0.091197f, -0.016733f, -0.039118f, 0.994924f },
        { 0.594619f, -0.245142f, 0.174866f, 0.745490f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.018459f, -0.102656f, 0.151694f, 0.982909f },
        { 0.000000f, 0.000000f, 0.343513f, 0.939148f },
        { 0.014556f, 0.014955f, 0.223493f, 0.974482f },
        { -0.000000f, 0.000000f, 0.292918f, 0.956137f },
        { -0.009105f, 0.112586f, 0.321759f, 0.940060f },
        { -0.000000f, 0.000000f, 0.173433f, 0.984846f },
        { 0.019023f, 0.290775f, 0.455779f, 0.841043f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.210135f, 0.940413f, 0.232421f, -0.132088f },
        { -0.048797f, -0.072067f, -0.044046f, 0.995231f },
        { 0.212763f, 0.039121f, -0.015890f, 0.976191f },
        { -0.123071f, 0.014356f, 0.730234f, 0.671868f },
        { 0.199616f, 0.978541f, 0.024827f, 0.044668f },
        { -0.011710f, 0.082896f, -0.016187f, 0.996358f },
        { 0.040667f, 0.019518f, -0.022327f, 0.998733f },
        { 0.095354f, -0.040640f, 0.711577f, 0.694921f },
        { 0.223899f, 0.756774f, 0.566236f, 0.237780f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
};

/* Port, not in the binary: Rain's win pose, Trilogy HD's (24-4600..4604): a
 * forearm across him, the arms opened level and lifted as wings, the hands
 * hanging. Posed in Blender on Scorpion's first victory frames. They go in
 * the frames of Scorpion's spear, which Rain never throws, in Rain's own
 * copy of them (those of the jack-in-the-box show the box). */
static const short rain_win_frames[5] = { 202, 204, 205, 206, 207 };
static const float rain_win_root[5][3] = {
    { -7.136902f, 104.283096f, 3.869681f },
    { -7.136902f, 104.283096f, 3.869681f },
    { -9.629406f, 104.254166f, 3.973479f },
    { -9.381843f, 102.556183f, 9.400180f },
    { -9.381843f, 102.556183f, 9.400180f },
};
static const float rain_win_q[5][48][4] = {
    {
        { -0.501148f, -0.476263f, -0.500994f, 0.520604f },
        { -0.492793f, -0.507236f, -0.500806f, 0.499060f },
        { -0.025823f, -0.045681f, 0.114538f, 0.992032f },
        { 0.001945f, 0.022464f, 0.010036f, 0.999695f },
        { 0.035985f, -0.006407f, -0.098177f, 0.994498f },
        { 0.018621f, 0.012923f, -0.061691f, 0.997838f },
        { -0.050952f, -0.052960f, 0.188758f, 0.979270f },
        { 0.067024f, -0.037362f, -0.000195f, 0.997052f },
        { -0.023296f, 0.017612f, -0.069794f, 0.997134f },
        { 0.793626f, -0.177872f, 0.576145f, 0.081097f },
        { -0.138400f, 0.594913f, 0.028732f, 0.791264f },
        { -0.000855f, -0.002882f, -0.083480f, 0.996505f },
        { 0.872203f, -0.005410f, -0.027065f, -0.488365f },
        { 0.582454f, 0.299726f, -0.043679f, 0.754324f },
        { -0.000000f, -0.000000f, 0.177510f, 0.984119f },
        { 0.031607f, 0.021923f, 0.216321f, 0.975564f },
        { 0.000000f, -0.000000f, 0.363660f, 0.931532f },
        { -0.014043f, -0.015246f, 0.227402f, 0.973580f },
        { -0.000000f, 0.000000f, 0.269170f, 0.963093f },
        { 0.015923f, -0.033039f, 0.141969f, 0.989191f },
        { -0.000000f, 0.000000f, 0.430927f, 0.902387f },
        { -0.013826f, -0.075657f, 0.109534f, 0.991003f },
        { -0.000000f, -0.000000f, 0.337165f, 0.941446f },
        { -0.865447f, 0.188902f, 0.463692f, 0.017514f },
        { -0.232591f, 0.825822f, -0.336360f, -0.388307f },
        { -0.488124f, -0.487683f, -0.361123f, 0.627288f },
        { 0.877915f, -0.049917f, 0.318420f, 0.354094f },
        { -0.582465f, -0.299728f, -0.043636f, 0.754317f },
        { 0.000000f, 0.000000f, 0.177601f, 0.984103f },
        { -0.031605f, -0.021922f, 0.216355f, 0.975557f },
        { -0.000000f, 0.000000f, 0.363655f, 0.931534f },
        { 0.014033f, 0.015259f, 0.227338f, 0.973595f },
        { -0.000000f, 0.000000f, 0.269178f, 0.963090f },
        { -0.015924f, 0.033044f, 0.141900f, 0.989201f },
        { 0.000000f, 0.000000f, 0.430931f, 0.902385f },
        { 0.013811f, 0.075652f, 0.109461f, 0.991012f },
        { 0.000000f, -0.000000f, 0.337153f, 0.941450f },
        { -0.224389f, -0.962040f, -0.080248f, 0.133000f },
        { -0.000000f, 0.000000f, -0.345409f, 0.938452f },
        { -0.091474f, -0.061117f, 0.057972f, 0.992238f },
        { -0.073489f, -0.028986f, 0.813809f, 0.575738f },
        { -0.363193f, -0.930099f, 0.037800f, 0.039725f },
        { 0.000000f, -0.000000f, -0.376938f, 0.926238f },
        { 0.170144f, 0.032981f, -0.119816f, 0.977552f },
        { 0.018120f, 0.036291f, 0.859636f, 0.509295f },
        { 0.242290f, 0.702313f, 0.598324f, 0.300101f },
        { 0.009753f, 0.125825f, 0.000593f, 0.992004f },
        { -0.001743f, 0.109885f, -0.013561f, 0.993850f },
    },
    {
        { -0.501148f, -0.476263f, -0.500994f, 0.520604f },
        { -0.492793f, -0.507236f, -0.500806f, 0.499060f },
        { -0.025823f, -0.045681f, 0.114538f, 0.992032f },
        { 0.001945f, 0.022464f, 0.010036f, 0.999695f },
        { 0.035985f, -0.006407f, -0.098177f, 0.994498f },
        { 0.018621f, 0.012923f, -0.061691f, 0.997838f },
        { -0.050952f, -0.052960f, 0.188758f, 0.979270f },
        { 0.067024f, -0.037362f, -0.000195f, 0.997052f },
        { -0.023296f, 0.017612f, -0.069794f, 0.997134f },
        { 0.793626f, -0.177872f, 0.576145f, 0.081097f },
        { -0.238216f, 0.374290f, 0.000251f, 0.896192f },
        { 0.028008f, 0.094427f, -0.064066f, 0.993073f },
        { -0.802252f, 0.034644f, 0.309053f, 0.509587f },
        { 0.582454f, 0.299726f, -0.043679f, 0.754324f },
        { -0.000000f, -0.000000f, 0.177510f, 0.984119f },
        { 0.031607f, 0.021923f, 0.216321f, 0.975564f },
        { 0.000000f, -0.000000f, 0.363660f, 0.931532f },
        { -0.014043f, -0.015246f, 0.227402f, 0.973580f },
        { -0.000000f, 0.000000f, 0.269170f, 0.963093f },
        { 0.015923f, -0.033039f, 0.141969f, 0.989191f },
        { -0.000000f, 0.000000f, 0.430927f, 0.902387f },
        { -0.013826f, -0.075657f, 0.109534f, 0.991003f },
        { -0.000000f, -0.000000f, 0.337165f, 0.941446f },
        { -0.865447f, 0.188902f, 0.463692f, 0.017514f },
        { 0.324262f, -0.640233f, -0.066341f, 0.693220f },
        { -0.360637f, -0.360311f, -0.460067f, 0.726949f },
        { 0.882582f, 0.158641f, 0.300717f, 0.324733f },
        { -0.582465f, -0.299728f, -0.043636f, 0.754317f },
        { 0.000000f, 0.000000f, 0.177601f, 0.984103f },
        { -0.031605f, -0.021922f, 0.216355f, 0.975557f },
        { -0.000000f, 0.000000f, 0.363655f, 0.931534f },
        { 0.014033f, 0.015259f, 0.227338f, 0.973595f },
        { -0.000000f, 0.000000f, 0.269178f, 0.963090f },
        { -0.015924f, 0.033044f, 0.141900f, 0.989201f },
        { 0.000000f, 0.000000f, 0.430931f, 0.902385f },
        { 0.013811f, 0.075652f, 0.109461f, 0.991012f },
        { 0.000000f, -0.000000f, 0.337153f, 0.941450f },
        { -0.224389f, -0.962040f, -0.080248f, 0.133000f },
        { -0.000000f, 0.000000f, -0.345409f, 0.938452f },
        { -0.091474f, -0.061117f, 0.057972f, 0.992238f },
        { -0.073489f, -0.028986f, 0.813809f, 0.575738f },
        { -0.363193f, -0.930099f, 0.037800f, 0.039725f },
        { 0.000000f, -0.000000f, -0.376938f, 0.926238f },
        { 0.170144f, 0.032981f, -0.119816f, 0.977552f },
        { 0.018120f, 0.036291f, 0.859636f, 0.509295f },
        { 0.242290f, 0.702313f, 0.598324f, 0.300101f },
        { 0.009753f, 0.125825f, 0.000593f, 0.992004f },
        { -0.001743f, 0.109885f, -0.013561f, 0.993850f },
    },
    {
        { -0.471137f, -0.505893f, -0.529922f, 0.491207f },
        { -0.501809f, -0.498022f, -0.509970f, 0.489993f },
        { 0.037617f, -0.012458f, 0.118736f, 0.992135f },
        { -0.021400f, 0.027951f, 0.013009f, 0.999296f },
        { -0.009396f, -0.005930f, 0.005448f, 0.999923f },
        { -0.012811f, -0.005489f, 0.008011f, 0.999871f },
        { -0.047021f, -0.055974f, 0.195728f, 0.977930f },
        { 0.067943f, -0.038636f, 0.000755f, 0.996940f },
        { -0.008166f, 0.043338f, -0.260413f, 0.964490f },
        { 0.696903f, -0.232760f, 0.676120f, 0.054873f },
        { -0.261195f, -0.023831f, -0.057727f, 0.963264f },
        { -0.009974f, -0.027240f, -0.110179f, 0.993488f },
        { 0.611215f, -0.488211f, -0.434084f, -0.446807f },
        { 0.582522f, 0.300126f, -0.043762f, 0.754107f },
        { -0.000000f, 0.000000f, 0.174098f, 0.984728f },
        { 0.031802f, 0.022325f, 0.206859f, 0.977599f },
        { 0.000000f, -0.000000f, 0.352072f, 0.935973f },
        { -0.014493f, -0.015017f, 0.219275f, 0.975440f },
        { 0.000000f, 0.000000f, 0.254110f, 0.967175f },
        { 0.016269f, -0.033276f, 0.132513f, 0.990489f },
        { -0.000000f, 0.000000f, 0.421242f, 0.906948f },
        { -0.014331f, -0.077168f, 0.099365f, 0.991951f },
        { 0.000000f, -0.000000f, 0.326022f, 0.945362f },
        { -0.671837f, 0.195538f, 0.711727f, 0.062005f },
        { 0.189783f, -0.054508f, -0.198600f, 0.959984f },
        { 0.034023f, 0.043626f, -0.104777f, 0.992956f },
        { 0.676159f, -0.468932f, 0.460852f, 0.332457f },
        { -0.582522f, -0.300126f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174098f, 0.984728f },
        { -0.031802f, -0.022325f, 0.206859f, 0.977599f },
        { -0.000000f, -0.000000f, 0.352072f, 0.935973f },
        { 0.014493f, 0.015017f, 0.219275f, 0.975440f },
        { -0.000000f, 0.000000f, 0.254110f, 0.967175f },
        { -0.016269f, 0.033276f, 0.132513f, 0.990489f },
        { 0.000000f, -0.000000f, 0.421242f, 0.906948f },
        { 0.014331f, 0.077168f, 0.099365f, 0.991951f },
        { 0.000000f, 0.000000f, 0.326022f, 0.945362f },
        { 0.345230f, 0.936644f, 0.058020f, 0.012168f },
        { -0.000000f, -0.000000f, -0.433481f, 0.901163f },
        { -0.099923f, -0.001294f, -0.094360f, 0.990510f },
        { -0.099921f, 0.020887f, 0.890748f, 0.442885f },
        { -0.348236f, -0.934775f, 0.067676f, 0.018636f },
        { -0.000000f, -0.000000f, -0.400449f, 0.916319f },
        { 0.042328f, -0.041015f, -0.058322f, 0.996556f },
        { 0.018627f, 0.035590f, 0.861239f, 0.506611f },
        { 0.226546f, 0.709094f, 0.605083f, 0.282380f },
        { -0.025860f, 0.098960f, 0.025037f, 0.994440f },
        { -0.001213f, 0.141962f, -0.013410f, 0.989781f },
    },
    {
        { -0.475060f, -0.501362f, -0.526430f, 0.495808f },
        { -0.507885f, -0.491618f, -0.516146f, 0.483691f },
        { 0.068657f, -0.057652f, 0.143765f, 0.985543f },
        { -0.026435f, 0.016365f, -0.132683f, 0.990671f },
        { -0.003059f, 0.029200f, -0.129095f, 0.991197f },
        { -0.006408f, 0.021228f, -0.087568f, 0.995912f },
        { -0.065190f, -0.004907f, -0.057313f, 0.996213f },
        { 0.079872f, -0.033131f, -0.078983f, 0.993118f },
        { 0.017596f, 0.010322f, 0.317014f, 0.948201f },
        { -0.764228f, 0.010268f, -0.637056f, 0.100051f },
        { 0.023753f, -0.125446f, -0.116209f, 0.984985f },
        { -0.010013f, -0.032809f, -0.064448f, 0.997331f },
        { -0.615335f, 0.367519f, 0.634474f, 0.289372f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, 0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { 0.000000f, -0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { -0.727612f, -0.141362f, 0.667238f, 0.073421f },
        { -0.129162f, 0.176908f, -0.021824f, 0.975471f },
        { 0.010331f, 0.042383f, -0.058598f, 0.997328f },
        { 0.587135f, -0.515265f, 0.512429f, 0.356638f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, 0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, -0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.362927f, -0.931263f, -0.032045f, 0.002591f },
        { -0.000000f, 0.000000f, -0.466742f, 0.884393f },
        { -0.221096f, -0.068426f, -0.039680f, 0.972039f },
        { -0.100099f, 0.021137f, 0.891071f, 0.442183f },
        { -0.361088f, -0.925795f, 0.093341f, 0.061699f },
        { 0.000000f, -0.000000f, -0.445754f, 0.895156f },
        { 0.054578f, -0.036818f, 0.003137f, 0.997826f },
        { 0.018627f, 0.035592f, 0.861234f, 0.506619f },
        { 0.250230f, 0.656444f, 0.660961f, 0.263812f },
        { -0.028378f, 0.111333f, 0.001033f, 0.993377f },
        { 0.001018f, 0.114644f, 0.001787f, 0.993405f },
    },
    {
        { -0.475060f, -0.501362f, -0.526430f, 0.495808f },
        { -0.507885f, -0.491618f, -0.516146f, 0.483691f },
        { 0.068657f, -0.057652f, 0.143765f, 0.985543f },
        { -0.026435f, 0.016365f, -0.132683f, 0.990671f },
        { -0.003059f, 0.029200f, -0.129095f, 0.991197f },
        { -0.006408f, 0.021228f, -0.087568f, 0.995912f },
        { -0.065190f, -0.004907f, -0.057313f, 0.996213f },
        { 0.079872f, -0.033131f, -0.078983f, 0.993118f },
        { 0.017596f, 0.010322f, 0.317014f, 0.948201f },
        { -0.764228f, 0.010268f, -0.637056f, 0.100051f },
        { 0.028462f, -0.255395f, -0.157977f, 0.953418f },
        { -0.017661f, -0.057867f, -0.072493f, 0.995532f },
        { -0.543060f, 0.401757f, 0.687627f, 0.266169f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.031802f, 0.022324f, 0.206887f, 0.977593f },
        { 0.000000f, 0.000000f, 0.352107f, 0.935960f },
        { -0.014491f, -0.015017f, 0.219300f, 0.975434f },
        { 0.000000f, -0.000000f, 0.254156f, 0.967163f },
        { 0.016268f, -0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, 0.000000f, 0.421271f, 0.906935f },
        { -0.014329f, -0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { -0.727612f, -0.141362f, 0.667238f, 0.073421f },
        { -0.148082f, 0.307019f, -0.055927f, 0.938447f },
        { 0.016834f, 0.069059f, -0.061926f, 0.995546f },
        { -0.512874f, 0.579480f, -0.536656f, -0.336399f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.031802f, -0.022324f, 0.206887f, 0.977593f },
        { -0.000000f, 0.000000f, 0.352107f, 0.935960f },
        { 0.014491f, 0.015017f, 0.219300f, 0.975434f },
        { -0.000000f, -0.000000f, 0.254156f, 0.967163f },
        { -0.016268f, 0.033275f, 0.132542f, 0.990485f },
        { 0.000000f, -0.000000f, 0.421271f, 0.906935f },
        { 0.014329f, 0.077164f, 0.099396f, 0.991948f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { -0.362927f, -0.931263f, -0.032045f, 0.002591f },
        { -0.000000f, 0.000000f, -0.466742f, 0.884393f },
        { -0.221096f, -0.068426f, -0.039680f, 0.972039f },
        { -0.100099f, 0.021137f, 0.891071f, 0.442183f },
        { -0.361088f, -0.925795f, 0.093341f, 0.061699f },
        { 0.000000f, -0.000000f, -0.445754f, 0.895156f },
        { 0.054578f, -0.036818f, 0.003137f, 0.997826f },
        { 0.018627f, 0.035592f, 0.861234f, 0.506619f },
        { 0.250230f, 0.656444f, 0.660961f, 0.263812f },
        { -0.028378f, 0.111333f, 0.001033f, 0.993377f },
        { 0.001018f, 0.114644f, 0.001787f, 0.993405f },
    },
};

/* GameCode.c: his pose for a frame of Scorpion's victory (276..281), or the
 * frame as it is */
int port_rain_win_frame(int f)
{
    return f < 276 || f > 281 ? f : rain_win_frames[f == 281 ? 4 : f - 276];
}

static void port_rain_poses(EPLAYER who, char *frames, int32_t fsz,
                            int32_t nframes)
{
    const char *idle = frames + (size_t)216 * fsz;
    int k, j;

    if ((long)who != 26 || fsz != 16 + 48 * 20 || nframes <= 342)
        return;
    for (k = 0; k < 8; k++) {
        char *fr = frames + (size_t)rain_pose_frames[k] * fsz;

        memcpy(fr, idle, 4);
        memcpy(fr + 4, k < 5 ? rain_ray_root : noob_lunge_root[k - 5],
               sizeof rain_ray_root);
        for (j = 0; j < 48; j++)
            memcpy(fr + 16 + j * 20,
                   k < 5 ? rain_ray_q[k][j] : noob_lunge_q[k - 5][j],
                   4 * sizeof(float));
        /* hands that are not in use take the idle's fist, as Noob's do */
        if (k <= 5)
            memcpy(fr + 16 + 26 * 20, idle + 16 + 26 * 20, 11 * 20);
        if (k == 5)
            memcpy(fr + 16 + 12 * 20, idle + 16 + 12 * 20, 11 * 20);
    }
    for (k = 0; k < 5; k++) {
        char *fr = frames + (size_t)rain_win_frames[k] * fsz;

        memcpy(fr, idle, 4);
        memcpy(fr + 4, rain_win_root[k], sizeof rain_win_root[k]);
        for (j = 0; j < 48; j++)
            memcpy(fr + 16 + j * 20, rain_win_q[k][j], 4 * sizeof(float));
    }
}

/* Port, not in the binary: frames Noob Saibot is asked for and does not
 * have. His special moves are other ninjas' routines (logic/port_noob.c), and
 * their animations name frames his list lacks: the fireball is Ermac's, held
 * on SZICEPRO1..3 (Sub-Zero's push), and a frame a character lacks is not
 * drawn -- he vanished for the whole throw. Each one missing is given a frame
 * of his own that stands in for it, in his list (what the draw reads,
 * GameCode.c) and in the remap: Scorpion's spear throw, SCSPEAR. Only for
 * NOOBSAIBOTFRAMES, and only where his list has nothing of its own.
 * UMK3_LOG_NOOB=1 prints each one. */
static const char *port_frame_name(long fid)
{
    return AllFramesTable + fid * ALLFRAMES_STRIDE + 1;
}

static long port_frame_find(const char *nm, const short *list)
{
    long j;

    for (j = 0; j < 7244; j++)
        if (list[j] != -1 && strcmp(port_frame_name(j), nm) == 0)
            return list[j];
    return -1;
}

static void port_noob_frames(const char *name, EPLAYER who, const short *list)
{
    /* first: the frame asked for, by clip and count; to[]: his frame for
     * each, in order. SZICEPRO is the push Ermac's fireball holds (Sub-Zero's
     * ice throw), held on its third frame -- the spear's arm-out frame. */
    static const struct { const char *from; int n; const char *to[12]; } sub[] = {
        { "SZICEPRO", 3, { "#338", "#339", "#340" } },
        /* the same animation goes on to ICEBS1 and OBLOPUNCH1, which he has
         * not; the throw never reaches them, but its rise (played backwards,
         * port_noob.c) starts there: both hold the kneel */
        { "ICEBS", 1, { "#340" } },
        { "OBLOPUNCH", 1, { "#340" } },
        /* the Disabler's throw: "#n" is a frame of his animation by number,
         * the MUGEN poses port_noob_lunge writes there -- drawn back, the
         * lunge, the kneel held, then back up through the lunge */
        { "SKPRO", 12, { "#338", "#339", "#340", "#340", "#340", "#340",
                         "#340", "#340", "#340", "#339", "#338", "#338" } },
        /* the win pose: it starts on SCVICTORY2..4, which his list has not
         * (it has 5..7 = his 279..281), so he vanished for ~14 ticks as a
         * round was won (Mary, 2026-12-11). Trilogy HD's win of his is
         * 24-4500..4505, the same drawings his teleport rises with: its
         * first three poses (arms up, out, down) lead into his own three */
        { "SCVICTORY", 4, { "#341", "#341", "#342", "#343" } },
    };
    long i;
    size_t k;

    if (getenv("UMK3_LOG_NOOB"))
        printf("noob frames: list \"%s\"\n", name);
    if (strcmp(name, "NOOBSAIBOTFRAMES") != 0)
        return;
    for (i = 0; i < 7244; i++) {
        const char *f = port_frame_name(i);

        if (list[i] != -1)
            continue;
        for (k = 0; k < sizeof sub / sizeof sub[0]; k++) {
            size_t l = strlen(sub[k].from);
            int n;
            const char *to;
            long dst;

            if (strncmp(f, sub[k].from, l) != 0 || f[l] < '1' || f[l] > '9')
                continue;
            n = atoi(f + l);
            if (n < 1 || n > sub[k].n)
                continue;
            to = sub[k].to[n - 1];
            dst = (to[0] == '#') ? atol(to + 1) : port_frame_find(to, list);
            if (dst != -1) {
                /* the list is what the draw reads (GameCode.c, +0x2c of
                 * the animation record); the remap is kept in step */
                ((short *)list)[i] = (short)dst;
                if (getenv("UMK3_LOG_NOOB"))
                    printf("noob frames: %s -> %s (%ld)\n", f, to, dst);
                FrameRemapTable[i][0] = who;
                FrameRemapTable[i][1] = dst;
            }
        }
    }
}

/* Port, not in the binary: Noob Saibot's idle arms, fitted to the arcade
 * sprites (MUGEN reference, action 0, sprites 0-0..0-8 played 0,8,7,...,1;
 * the back arm as corrected by the user), each arm measured from its own
 * shoulder in the game's view, the depth kept from Reptile's guard; then the
 * arm that crosses the chest turned (one rotation for all nine frames, under
 * 0.35 rad) until no vertex of it sits inside the torso; then the whole body
 * (spine, neck, arms, legs) turned toward the HD reference the user supplied,
 * bone direction by bone direction in the game's view (so its different
 * proportions do not matter), the feet kept on the floor and the root
 * lowered into the wider crouch, the same correction on all nine frames;
 * then, frame by frame, the front hip and knee turned to bring the front
 * ankle back to its height and the foot given its old world rotation, so the
 * sole stays flat on the floor through the breathing. Then, as the user
 * still saw a tremor: the nine frames as the game built them (Reptile's guard,
 * his own fists, all of the above) taken whole, every rotation and the root
 * cut to its mean and first harmonic round the loop -- the breathing kept,
 * the frame-to-frame noise of fitting each sprite on its own (up to 4.4
 * units at the front hand) gone -- and both feet planted: hip and knee turned
 * until each ankle sits at its average place, the foot given its average
 * world rotation, so neither foot moves at all (the front one travelled 3.9).
 * Last, the shoulder pads: both collarbones (9, 23) sat some 14 degrees
 * higher against the spine (bone 5) than in any of his own animations, and
 * the pads, weighted to them, lifted a corner like a horn; each is put at
 * the median of his own frames, the upper arm turned back so the arm keeps
 * its world rotation.
 * One row a frame of SCSTANCE1..9: the root, then the rotation (x, y, z, w)
 * of every bone, by slot. */
static const float noob_idle_root[9][3] = {
    { 0.353459f, 90.757099f, 4.379523f },
    { -3.314801f, 90.458849f, 4.602806f },
    { -7.695634f, 90.290943f, 4.736911f },
    { -10.739200f, 90.331947f, 4.719089f },
    { -11.021381f, 90.562673f, 4.557680f },
    { -8.410141f, 90.875163f, 4.328209f },
    { -4.127308f, 91.123199f, 4.138047f },
    { -0.176868f, 91.190723f, 4.076174f },
    { 1.592725f, 91.046138f, 4.171540f },
};
static const float noob_idle_q[9][48][4] = {
    {
        { -0.496673f, -0.466879f, -0.474674f, 0.556799f },
        { -0.479476f, -0.533551f, -0.468575f, 0.515619f },
        { -0.096822f, 0.011114f, 0.115225f, 0.988547f },
        { 0.090083f, -0.008505f, -0.075359f, 0.993043f },
        { -0.053631f, -0.003859f, -0.044607f, 0.997557f },
        { 0.042540f, -0.057260f, -0.004067f, 0.997444f },
        { 0.152458f, -0.026269f, 0.040360f, 0.987136f },
        { 0.034007f, -0.007191f, -0.007171f, 0.999370f },
        { 0.393487f, -0.023472f, 0.018696f, 0.918840f },
        { 0.714765f, 0.122410f, 0.665295f, 0.177508f },
        { -0.241367f, 0.480266f, 0.342964f, 0.770365f },
        { 0.181965f, 0.143858f, -0.341568f, 0.910783f },
        { -0.693377f, -0.060790f, 0.114200f, 0.708866f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038755f, -0.004186f, 0.800993f, 0.597403f },
        { -0.000000f, 0.000000f, 0.762620f, 0.646846f },
        { -0.020916f, -0.001050f, 0.828210f, 0.560026f },
        { -0.000000f, -0.000000f, 0.717997f, 0.696047f },
        { -0.012015f, -0.035182f, 0.794507f, 0.606115f },
        { 0.000000f, -0.000000f, 0.753242f, 0.657743f },
        { -0.060176f, -0.050748f, 0.706763f, 0.703058f },
        { 0.000000f, -0.000000f, 0.688513f, 0.725224f },
        { 0.710122f, -0.095097f, -0.696273f, 0.043436f },
        { 0.007578f, -0.449715f, -0.534327f, 0.715677f },
        { -0.103452f, -0.077519f, -0.711582f, 0.690608f },
        { 0.753838f, -0.087402f, -0.060431f, 0.648411f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.037109f, 0.012051f, 0.907104f, 0.419093f },
        { -0.000000f, 0.000000f, 0.535355f, 0.844627f },
        { 0.020575f, -0.004022f, 0.939423f, 0.342118f },
        { 0.000000f, 0.000000f, 0.540642f, 0.841253f },
        { 0.020212f, 0.031248f, 0.918705f, 0.393188f },
        { -0.000000f, 0.000000f, 0.598272f, 0.801293f },
        { 0.076017f, 0.021081f, 0.936882f, 0.340631f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.266554f, 0.922039f, 0.174488f, -0.219878f },
        { -0.014481f, -0.028297f, -0.411846f, 0.910699f },
        { 0.114551f, -0.100064f, 0.205737f, 0.966715f },
        { -0.124872f, 0.013949f, 0.729873f, 0.671936f },
        { 0.288344f, 0.945343f, -0.007345f, 0.152085f },
        { 0.006633f, 0.012975f, -0.510757f, 0.859601f },
        { -0.086218f, 0.051492f, 0.337041f, 0.936119f },
        { 0.097323f, -0.041940f, 0.709591f, 0.696598f },
        { 0.195349f, 0.722802f, 0.615537f, 0.245987f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.480703f, -0.474926f, -0.489122f, 0.551479f },
        { -0.478915f, -0.534419f, -0.467726f, 0.516013f },
        { -0.089701f, 0.014996f, 0.109622f, 0.989804f },
        { 0.087383f, -0.008527f, -0.074610f, 0.993340f },
        { -0.053259f, -0.000222f, -0.048170f, 0.997418f },
        { 0.046152f, -0.041288f, 0.002613f, 0.998077f },
        { 0.152298f, -0.026310f, 0.040299f, 0.987162f },
        { 0.034059f, -0.007220f, -0.007174f, 0.999368f },
        { 0.383452f, -0.036284f, 0.037746f, 0.922076f },
        { 0.714817f, 0.122344f, 0.665293f, 0.177352f },
        { -0.179689f, 0.487734f, 0.304382f, 0.798235f },
        { 0.215604f, 0.163564f, -0.343772f, 0.899212f },
        { -0.710407f, -0.060151f, 0.113470f, 0.691975f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038718f, -0.004114f, 0.799577f, 0.599300f },
        { 0.000000f, 0.000000f, 0.761540f, 0.648118f },
        { -0.020888f, -0.001086f, 0.826819f, 0.562080f },
        { -0.000000f, -0.000000f, 0.716751f, 0.697329f },
        { -0.011936f, -0.035157f, 0.792940f, 0.608168f },
        { 0.000000f, -0.000000f, 0.752337f, 0.658778f },
        { -0.060025f, -0.050797f, 0.705171f, 0.704664f },
        { 0.000000f, -0.000000f, 0.687494f, 0.726190f },
        { 0.710104f, -0.094945f, -0.696317f, 0.043358f },
        { -0.015752f, -0.439183f, -0.559795f, 0.702496f },
        { -0.073597f, -0.071165f, -0.672207f, 0.733251f },
        { 0.756718f, -0.084448f, -0.061049f, 0.645383f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.036673f, 0.013137f, 0.918818f, 0.392755f },
        { -0.000000f, 0.000000f, 0.540717f, 0.841204f },
        { 0.020398f, -0.004678f, 0.949593f, 0.312787f },
        { 0.000000f, 0.000000f, 0.548816f, 0.835943f },
        { 0.021210f, 0.030496f, 0.930844f, 0.363525f },
        { -0.000000f, 0.000000f, 0.603392f, 0.797445f },
        { 0.076583f, 0.018244f, 0.948187f, 0.307803f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.247044f, 0.927722f, 0.166059f, -0.225222f },
        { -0.014121f, -0.026607f, -0.378665f, 0.925043f },
        { 0.091861f, -0.126573f, 0.186897f, 0.969851f },
        { -0.124805f, 0.013873f, 0.730015f, 0.671796f },
        { 0.305420f, 0.941480f, -0.015086f, 0.141798f },
        { 0.006408f, 0.011989f, -0.532949f, 0.846038f },
        { -0.100640f, 0.026243f, 0.350352f, 0.930826f },
        { 0.097222f, -0.041784f, 0.709881f, 0.696327f },
        { 0.196912f, 0.721955f, 0.613925f, 0.251203f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.468951f, -0.480654f, -0.499320f, 0.547482f },
        { -0.478625f, -0.534865f, -0.467288f, 0.516216f },
        { -0.081539f, 0.015076f, 0.106903f, 0.990806f },
        { 0.084138f, -0.006791f, -0.075493f, 0.993567f },
        { -0.051195f, 0.001953f, -0.051002f, 0.997384f },
        { 0.046826f, -0.012696f, 0.008447f, 0.998787f },
        { 0.152078f, -0.026366f, 0.040216f, 0.987198f },
        { 0.034130f, -0.007259f, -0.007178f, 0.999365f },
        { 0.372779f, -0.056526f, 0.062525f, 0.924084f },
        { 0.714888f, 0.122253f, 0.665292f, 0.177136f },
        { -0.125471f, 0.501732f, 0.270675f, 0.811947f },
        { 0.241309f, 0.176378f, -0.356400f, 0.885234f },
        { -0.739165f, -0.061657f, 0.107049f, 0.662098f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038707f, -0.003611f, 0.791302f, 0.610189f },
        { 0.000000f, 0.000000f, 0.755264f, 0.655420f },
        { -0.020836f, -0.001362f, 0.818682f, 0.573867f },
        { -0.000000f, -0.000000f, 0.709517f, 0.704689f },
        { -0.011429f, -0.035255f, 0.783782f, 0.619929f },
        { 0.000000f, 0.000000f, 0.747088f, 0.664725f },
        { -0.059310f, -0.051458f, 0.695911f, 0.713823f },
        { 0.000000f, -0.000000f, 0.681584f, 0.731740f },
        { 0.710080f, -0.094735f, -0.696377f, 0.043251f },
        { -0.050488f, -0.432536f, -0.577503f, 0.690546f },
        { -0.042439f, -0.056887f, -0.630628f, 0.772833f },
        { 0.758549f, -0.081939f, -0.063662f, 0.643301f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.036008f, 0.014657f, 0.934124f, 0.354826f },
        { -0.000000f, 0.000000f, 0.548297f, 0.836284f },
        { 0.020117f, -0.005600f, 0.962447f, 0.270664f },
        { 0.000000f, 0.000000f, 0.560336f, 0.828265f },
        { 0.022589f, 0.029382f, 0.946418f, 0.320811f },
        { -0.000000f, 0.000000f, 0.610622f, 0.791922f },
        { 0.077239f, 0.014196f, 0.962243f, 0.260615f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.223902f, 0.932283f, 0.157435f, -0.236497f },
        { -0.013824f, -0.024127f, -0.326581f, 0.944760f },
        { 0.071540f, -0.155088f, 0.153961f, 0.973204f },
        { -0.124712f, 0.013771f, 0.730209f, 0.671604f },
        { 0.317874f, 0.940017f, -0.025174f, 0.121206f },
        { 0.006555f, 0.011542f, -0.550372f, 0.834814f },
        { -0.106803f, -0.003294f, 0.361867f, 0.926085f },
        { 0.097083f, -0.041569f, 0.710277f, 0.695955f },
        { 0.205650f, 0.718539f, 0.611924f, 0.258764f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.467129f, -0.481602f, -0.500722f, 0.546926f },
        { -0.478743f, -0.534683f, -0.467467f, 0.516133f },
        { -0.076158f, 0.011318f, 0.108347f, 0.991127f },
        { 0.081865f, -0.004111f, -0.077593f, 0.993610f },
        { -0.048406f, 0.001647f, -0.051780f, 0.997483f },
        { 0.044226f, 0.015115f, 0.010695f, 0.998850f },
        { 0.151900f, -0.026410f, 0.040149f, 0.987227f },
        { 0.034186f, -0.007290f, -0.007181f, 0.999363f },
        { 0.366454f, -0.074685f, 0.081391f, 0.923855f },
        { 0.714944f, 0.122179f, 0.665291f, 0.176962f },
        { -0.099406f, 0.516237f, 0.264272f, 0.808565f },
        { 0.247310f, 0.176495f, -0.373876f, 0.876301f },
        { -0.765477f, -0.064545f, 0.097860f, 0.632695f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038717f, -0.002912f, 0.779817f, 0.624802f },
        { 0.000000f, 0.000000f, 0.746624f, 0.665247f },
        { -0.020779f, -0.001750f, 0.807356f, 0.589697f },
        { -0.000000f, -0.000000f, 0.699565f, 0.714569f },
        { -0.010726f, -0.035419f, 0.771058f, 0.635689f },
        { -0.000000f, 0.000000f, 0.739879f, 0.672740f },
        { -0.058350f, -0.052407f, 0.683136f, 0.726067f },
        { 0.000000f, -0.000000f, 0.673482f, 0.739204f },
        { 0.710061f, -0.094566f, -0.696425f, 0.043164f },
        { -0.080152f, -0.432885f, -0.578235f, 0.686899f },
        { -0.024872f, -0.041629f, -0.608069f, 0.792402f },
        { 0.758484f, -0.081051f, -0.067046f, 0.643146f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.035417f, 0.015893f, 0.945581f, 0.323062f },
        { -0.000000f, -0.000000f, 0.554539f, 0.832158f },
        { 0.019857f, -0.006353f, 0.971649f, 0.235506f },
        { 0.000000f, 0.000000f, 0.569791f, 0.821789f },
        { 0.023692f, 0.028423f, 0.957792f, 0.285070f },
        { -0.000000f, -0.000000f, 0.616571f, 0.787300f },
        { 0.077647f, 0.010839f, 0.972066f, 0.221228f },
        { -0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.207893f, 0.933718f, 0.152773f, -0.248215f },
        { -0.013725f, -0.021801f, -0.277548f, 0.960366f },
        { 0.062515f, -0.173029f, 0.120791f, 0.975481f },
        { -0.124637f, 0.013689f, 0.730364f, 0.671451f },
        { 0.321297f, 0.941093f, -0.032505f, 0.100278f },
        { 0.006977f, 0.011741f, -0.556013f, 0.831061f },
        { -0.102101f, -0.022501f, 0.366301f, 0.924604f },
        { 0.096971f, -0.041398f, 0.710594f, 0.695657f },
        { 0.217445f, 0.714053f, 0.610386f, 0.265096f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.476130f, -0.477374f, -0.492724f, 0.550125f },
        { -0.479213f, -0.533958f, -0.468177f, 0.515804f },
        { -0.076077f, 0.005480f, 0.113278f, 0.990631f },
        { 0.081628f, -0.001739f, -0.079929f, 0.993451f },
        { -0.046196f, -0.000997f, -0.050140f, 0.997673f },
        { 0.039596f, 0.029107f, 0.008310f, 0.998757f },
        { 0.151849f, -0.026422f, 0.040129f, 0.987235f },
        { 0.034202f, -0.007298f, -0.007181f, 0.999362f },
        { 0.367758f, -0.082322f, 0.085582f, 0.922309f },
        { 0.714959f, 0.122158f, 0.665292f, 0.176912f },
        { -0.110164f, 0.526963f, 0.293487f, 0.789961f },
        { 0.230955f, 0.163961f, -0.388230f, 0.876957f },
        { -0.777824f, -0.067526f, 0.090334f, 0.618279f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038742f, -0.002344f, 0.770484f, 0.636277f },
        { 0.000000f, 0.000000f, 0.739654f, 0.672987f },
        { -0.020742f, -0.002067f, 0.798123f, 0.602134f },
        { -0.000000f, 0.000000f, 0.691545f, 0.722334f },
        { -0.010157f, -0.035571f, 0.760705f, 0.648043f },
        { -0.000000f, 0.000000f, 0.734079f, 0.679064f },
        { -0.057594f, -0.053200f, 0.672816f, 0.735643f },
        { 0.000000f, -0.000000f, 0.666973f, 0.745082f },
        { 0.710056f, -0.094516f, -0.696438f, 0.043138f },
        { -0.089184f, -0.440121f, -0.563420f, 0.693468f },
        { -0.029065f, -0.032620f, -0.617022f, 0.785732f },
        { 0.756557f, -0.082199f, -0.069620f, 0.644994f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, 0.000000f, 0.174108f, 0.984727f },
        { -0.035222f, 0.016290f, 0.949066f, 0.312679f },
        { -0.000000f, -0.000000f, 0.556558f, 0.830809f },
        { 0.019771f, -0.006594f, 0.974358f, 0.224035f },
        { 0.000000f, 0.000000f, 0.572844f, 0.819665f },
        { 0.024043f, 0.028109f, 0.961192f, 0.273390f },
        { -0.000000f, -0.000000f, 0.618493f, 0.785790f },
        { 0.077763f, 0.009756f, 0.974904f, 0.208375f },
        { -0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.212725f, 0.930460f, 0.152465f, -0.256412f },
        { -0.013757f, -0.021806f, -0.267444f, 0.963228f },
        { 0.071708f, -0.172718f, 0.109072f, 0.976284f },
        { -0.124615f, 0.013666f, 0.730408f, 0.671408f },
        { 0.316653f, 0.943737f, -0.033524f, 0.089259f },
        { 0.007398f, 0.012467f, -0.550509f, 0.834703f },
        { -0.089793f, -0.022160f, 0.363218f, 0.927102f },
        { 0.096939f, -0.041349f, 0.710685f, 0.695572f },
        { 0.226784f, 0.710623f, 0.610053f, 0.267245f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.491553f, -0.469745f, -0.478853f, 0.555352f },
        { -0.479814f, -0.533027f, -0.469088f, 0.515381f },
        { -0.081331f, 0.000293f, 0.119386f, 0.989511f },
        { 0.083538f, -0.000787f, -0.081408f, 0.993173f },
        { -0.045600f, -0.004741f, -0.046848f, 0.997849f },
        { 0.035123f, 0.022769f, 0.002413f, 0.999121f },
        { 0.151947f, -0.026396f, 0.040167f, 0.987219f },
        { 0.034170f, -0.007281f, -0.007180f, 0.999364f },
        { 0.376217f, -0.075911f, 0.073183f, 0.920512f },
        { 0.714927f, 0.122198f, 0.665293f, 0.177008f },
        { -0.157717f, 0.528870f, 0.340921f, 0.761048f },
        { 0.199641f, 0.144457f, -0.392447f, 0.886150f },
        { -0.771463f, -0.069298f, 0.088089f, 0.626325f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038780f, -0.002174f, 0.767878f, 0.639417f },
        { -0.000000f, 0.000000f, 0.737717f, 0.675110f },
        { -0.020749f, -0.002165f, 0.795542f, 0.605539f },
        { -0.000000f, 0.000000f, 0.689316f, 0.724460f },
        { -0.009991f, -0.035650f, 0.757814f, 0.651419f },
        { -0.000000f, -0.000000f, 0.732468f, 0.680801f },
        { -0.057409f, -0.053478f, 0.669945f, 0.738253f },
        { 0.000000f, -0.000000f, 0.665168f, 0.746694f },
        { 0.710068f, -0.094610f, -0.696410f, 0.043186f },
        { -0.073115f, -0.450901f, -0.541495f, 0.705780f },
        { -0.053090f, -0.033965f, -0.652725f, 0.754969f },
        { 0.753662f, -0.084846f, -0.070178f, 0.647974f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { 0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.035537f, 0.015676f, 0.943640f, 0.328685f },
        { 0.000000f, -0.000000f, 0.553429f, 0.832896f },
        { 0.019913f, -0.006219f, 0.970124f, 0.241712f },
        { -0.000000f, -0.000000f, 0.568113f, 0.822950f },
        { 0.023502f, 0.028609f, 0.955891f, 0.291378f },
        { 0.000000f, -0.000000f, 0.615513f, 0.788126f },
        { 0.077612f, 0.011453f, 0.970459f, 0.228156f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.237466f, 0.923465f, 0.156193f, -0.257733f },
        { -0.013919f, -0.024613f, -0.305546f, 0.951757f },
        { 0.096036f, -0.153428f, 0.126713f, 0.975285f },
        { -0.124657f, 0.013713f, 0.730320f, 0.671495f },
        { 0.305643f, 0.947165f, -0.027953f, 0.093164f },
        { 0.007620f, 0.013465f, -0.536768f, 0.843588f },
        { -0.075746f, -0.002940f, 0.354674f, 0.931912f },
        { 0.097001f, -0.041445f, 0.710506f, 0.695740f },
        { 0.229332f, 0.709963f, 0.611174f, 0.264246f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.506050f, -0.462173f, -0.465493f, 0.560023f },
        { -0.480266f, -0.532326f, -0.469771f, 0.515062f },
        { -0.089459f, -0.001816f, 0.123808f, 0.988264f },
        { 0.086702f, -0.001699f, -0.081338f, 0.992907f },
        { -0.046896f, -0.007834f, -0.043445f, 0.997924f },
        { 0.032882f, -0.000957f, -0.004245f, 0.999450f },
        { 0.152149f, -0.026344f, 0.040243f, 0.987186f },
        { 0.034105f, -0.007245f, -0.007176f, 0.999366f },
        { 0.387612f, -0.058373f, 0.049906f, 0.918618f },
        { 0.714862f, 0.122282f, 0.665295f, 0.177206f },
        { -0.223722f, 0.518503f, 0.376252f, 0.734532f },
        { 0.167869f, 0.127006f, -0.384235f, 0.898918f },
        { -0.748816f, -0.068990f, 0.092116f, 0.652710f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038820f, -0.002481f, 0.773308f, 0.632836f },
        { -0.000000f, 0.000000f, 0.741761f, 0.670664f },
        { -0.020799f, -0.002000f, 0.800922f, 0.598404f },
        { 0.000000f, -0.000000f, 0.693968f, 0.720006f },
        { -0.010307f, -0.035626f, 0.763842f, 0.644337f },
        { -0.000000f, -0.000000f, 0.735830f, 0.677166f },
        { -0.057888f, -0.053118f, 0.675938f, 0.732759f },
        { 0.000000f, -0.000000f, 0.668938f, 0.743318f },
        { 0.710090f, -0.094803f, -0.696355f, 0.043285f },
        { -0.040854f, -0.460180f, -0.521386f, 0.717441f },
        { -0.085616f, -0.044958f, -0.696087f, 0.711416f },
        { 0.751147f, -0.087752f, -0.068458f, 0.650685f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.036181f, 0.014316f, 0.930819f, 0.363403f },
        { 0.000000f, -0.000000f, 0.546587f, 0.837402f },
        { 0.020194f, -0.005392f, 0.959723f, 0.280168f },
        { -0.000000f, 0.000000f, 0.557742f, 0.830015f },
        { 0.022286f, 0.029659f, 0.943093f, 0.330454f },
        { 0.000000f, -0.000000f, 0.608992f, 0.793176f },
        { 0.077148f, 0.015141f, 0.959294f, 0.271245f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.263658f, 0.917069f, 0.164314f, -0.249941f },
        { -0.014240f, -0.027543f, -0.359798f, 0.932515f },
        { 0.121424f, -0.123546f, 0.158649f, 0.972020f },
        { -0.124742f, 0.013808f, 0.730141f, 0.671672f },
        { 0.290732f, 0.950321f, -0.018529f, 0.109641f },
        { 0.007617f, 0.014330f, -0.517978f, 0.855240f },
        { -0.065632f, 0.025697f, 0.343161f, 0.936628f },
        { 0.097129f, -0.041642f, 0.710141f, 0.696083f },
        { 0.223901f, 0.712392f, 0.613234f, 0.257506f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.513001f, -0.458363f, -0.459058f, 0.562139f },
        { -0.480356f, -0.532185f, -0.469909f, 0.514998f },
        { -0.096660f, 0.000141f, 0.124480f, 0.987503f },
        { 0.089639f, -0.004048f, -0.079751f, 0.992768f },
        { -0.049477f, -0.008828f, -0.041523f, 0.997873f },
        { 0.033903f, -0.030974f, -0.008546f, 0.998908f },
        { 0.152360f, -0.026291f, 0.040323f, 0.987152f },
        { 0.034037f, -0.007208f, -0.007173f, 0.999369f },
        { 0.396351f, -0.037890f, 0.026633f, 0.916930f },
        { 0.714795f, 0.122370f, 0.665296f, 0.177413f },
        { -0.273284f, 0.500314f, 0.384526f, 0.726045f },
        { 0.150673f, 0.119886f, -0.367676f, 0.909802f },
        { -0.719328f, -0.066638f, 0.100405f, 0.684139f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038832f, -0.003122f, 0.784062f, 0.619459f },
        { -0.000000f, 0.000000f, 0.749811f, 0.661652f },
        { -0.020864f, -0.001647f, 0.811550f, 0.583908f },
        { 0.000000f, -0.000000f, 0.703235f, 0.710957f },
        { -0.010955f, -0.035500f, 0.775766f, 0.629925f },
        { -0.000000f, -0.000000f, 0.742536f, 0.669806f },
        { -0.058795f, -0.052275f, 0.687853f, 0.721574f },
        { 0.000000f, -0.000000f, 0.676466f, 0.736474f },
        { 0.710113f, -0.095005f, -0.696298f, 0.043388f },
        { -0.008319f, -0.463510f, -0.510650f, 0.724103f },
        { -0.111148f, -0.060370f, -0.726309f, 0.675630f },
        { 0.750194f, -0.089558f, -0.065266f, 0.651865f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.036814f, 0.012830f, 0.915589f, 0.400222f },
        { 0.000000f, 0.000000f, 0.539205f, 0.842175f },
        { 0.020459f, -0.004491f, 0.946815f, 0.321094f },
        { -0.000000f, 0.000000f, 0.546512f, 0.837451f },
        { 0.020933f, 0.030728f, 0.927515f, 0.371932f },
        { 0.000000f, -0.000000f, 0.601948f, 0.798535f },
        { 0.076465f, 0.019076f, 0.945112f, 0.317101f },
        { 0.000000f, -0.000000f, 0.326056f, 0.945350f },
        { 0.277733f, 0.914871f, 0.173331f, -0.236287f },
        { -0.014552f, -0.028977f, -0.401547f, 0.915264f },
        { 0.134671f, -0.097588f, 0.188443f, 0.967899f },
        { -0.124831f, 0.013906f, 0.729955f, 0.671855f },
        { 0.278333f, 0.951470f, -0.009706f, 0.130926f },
        { 0.007417f, 0.014591f, -0.501216f, 0.865167f },
        { -0.063613f, 0.050554f, 0.332860f, 0.939469f },
        { 0.097263f, -0.041848f, 0.709762f, 0.696439f },
        { 0.212996f, 0.716671f, 0.615181f, 0.250138f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
    {
        { -0.509342f, -0.460258f, -0.462720f, 0.560913f },
        { -0.480045f, -0.532669f, -0.469437f, 0.515218f },
        { -0.099568f, 0.005247f, 0.121092f, 0.987621f },
        { 0.090973f, -0.006736f, -0.077390f, 0.992819f },
        { -0.052137f, -0.007258f, -0.041982f, 0.997731f },
        { 0.037707f, -0.053194f, -0.008472f, 0.997836f },
        { 0.152482f, -0.026261f, 0.040369f, 0.987132f },
        { 0.033998f, -0.007186f, -0.007171f, 0.999370f },
        { 0.398540f, -0.024104f, 0.014310f, 0.916723f },
        { 0.714757f, 0.122420f, 0.665296f, 0.177533f },
        { -0.279788f, 0.484788f, 0.371182f, 0.740893f },
        { 0.156245f, 0.126547f, -0.350871f, 0.914583f },
        { -0.697001f, -0.063358f, 0.109064f, 0.705890f },
        { 0.582522f, 0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { 0.038804f, -0.003795f, 0.794948f, 0.605424f },
        { -0.000000f, 0.000000f, 0.758027f, 0.652224f },
        { -0.020908f, -0.001272f, 0.822273f, 0.568708f },
        { -0.000000f, -0.000000f, 0.712700f, 0.701469f },
        { -0.011629f, -0.035321f, 0.787821f, 0.614780f },
        { 0.000000f, -0.000000f, 0.749397f, 0.662121f },
        { -0.059696f, -0.051336f, 0.699989f, 0.709800f },
        { 0.000000f, -0.000000f, 0.684183f, 0.729311f },
        { 0.710126f, -0.095121f, -0.696266f, 0.043448f },
        { 0.010270f, -0.459322f, -0.514975f, 0.723684f },
        { -0.118094f, -0.073152f, -0.731957f, 0.667040f },
        { 0.751258f, -0.089420f, -0.062096f, 0.650968f },
        { -0.582522f, -0.300125f, -0.043762f, 0.754107f },
        { -0.000000f, -0.000000f, 0.174108f, 0.984727f },
        { -0.037162f, 0.011929f, 0.905748f, 0.422015f },
        { 0.000000f, 0.000000f, 0.534755f, 0.845007f },
        { 0.020597f, -0.003948f, 0.938230f, 0.345376f },
        { -0.000000f, 0.000000f, 0.539726f, 0.841841f },
        { 0.020101f, 0.031336f, 0.917289f, 0.396478f },
        { -0.000000f, -0.000000f, 0.597699f, 0.801721f },
        { 0.075961f, 0.021408f, 0.935546f, 0.344276f },
        { 0.000000f, 0.000000f, 0.326056f, 0.945350f },
        { 0.277719f, 0.917117f, 0.177618f, -0.224101f },
        { -0.014658f, -0.029094f, -0.419648f, 0.907102f },
        { 0.131231f, -0.088357f, 0.205898f, 0.965701f },
        { -0.124882f, 0.013962f, 0.729849f, 0.671960f },
        { 0.276798f, 0.949509f, -0.005370f, 0.147603f },
        { 0.007049f, 0.014040f, -0.497293f, 0.867441f },
        { -0.071373f, 0.060744f, 0.329820f, 0.939380f },
        { 0.097339f, -0.041965f, 0.709544f, 0.696643f },
        { 0.201708f, 0.720747f, 0.616060f, 0.245576f },
        { 0.007190f, 0.152774f, -0.022640f, 0.987976f },
        { -0.000923f, 0.161931f, -0.013302f, 0.986712f },
    },
};

/* Port, not in the binary: Noob Saibot crouched with his feet in the air
 * (Mary). His crouch frames are Scorpion's, root height and all, but on his
 * skeleton the bent legs end short of the floor: his lowest point stood up
 * to 12 units over the stance's in SCDUCK3, and a few frames sank instead.
 * Each crouch frame's root height is set so that his lowest point (his
 * skin's, posed offline from his own files) is where it is in SCSTANCE1.
 * Absolute heights, so loading the frames twice changes nothing. */
static void port_noob_duck_ground(const char *name, char *frames, int32_t fsz,
                                  const short *list)
{
    static const struct { const char *frame; float y; } duck[] = {
        { "SCDUCK1", 71.28f },
        { "SCDUCK2", 53.54f },
        { "SCDUCK3", 37.74f },
        { "SCDUCKBLOCK1", 37.64f },
        { "SCDUCKBLOCK2", 54.30f },
        { "SCDUCKBLOCK3", 47.58f },
        { "SCDUCKHIKICK1", 50.39f },
        { "SCDUCKHIKICK2", 77.93f },
        { "SCDUCKHIKICK3", 72.36f },
        { "SCDUCKHIKICK4", 73.95f },
        { "SCDUCKHIT1", 38.27f },
        { "SCDUCKHIT2", 41.73f },
        { "SCDUCKHIT3", 38.71f },
        { "SCDUCKLOKICK1", 35.86f },
        { "SCDUCKLOKICK2", 68.75f },
        { "SCDUCKLOKICK3", 60.45f },
        { "SCDUCKPUNCH1", 45.84f },
        { "SCDUCKPUNCH2", 42.61f },
        { "SCDUCKPUNCH3", 45.60f },
        { "SCDUCKTURN1", 32.95f },
        { "SCDUCKTURN2", 35.38f },
    };
    size_t k;

    if (strcmp(name, "NOOBSAIBOTFRAMES") != 0 || fsz != 16 + 48 * 20)
        return;
    for (k = 0; k < sizeof duck / sizeof duck[0]; k++) {
        long f = port_frame_find(duck[k].frame, list);

        if (f >= 0)
            memcpy(frames + (size_t)f * fsz + 8, &duck[k].y, sizeof(float));
    }
}

/* Port, not in the binary: Noob Saibot's idle. His SCSTANCE is Scorpion's --
 * the lead fist up by the head -- where the arcade's ninja stands hunched
 * with both hands low in front (the MUGEN reference, action 0). Reptile's
 * RPSTANCE is that guard, and his skeleton is Noob's bone for bone (48 bones,
 * the same parents; only the lengths differ), so each bone's rotation carries
 * over. When Noob's animation is loaded, his nine SCSTANCE frames take
 * RPSTANCE's rotations, read from the player's own REPTILE_STANDARD.skinanim,
 * then the fitted arms above; his hands (wrists and fingers: closed
 * fists), root position and frame tag stay his. Only his copy in memory changes:
 * no file is written, and Reptile is untouched. */
static void port_noob_stance(const char *name, char *frames, int32_t fsz,
                             const short *list)
{
    const int32_t *rb;
    const short *rl;
    long nid[16], rid[16];
    int nn = 0, rn = 0, k;
    long i;

    if (strcmp(name, "NOOBSAIBOTFRAMES") != 0 || fsz <= 16)
        return;
    rb = (const int32_t *)limeLoadFile("REPTILE_STANDARD.skinanim");
    rl = (const short *)limeLoadFile("framelists/REPTILEFRAMES.bin");
    if (rb != NULL && rl != NULL && rb[2] == fsz) {
        const char *rframes = (const char *)(rb + 3);

        for (i = 0; i < 7244; i++) {
            const char *f = port_frame_name(i);

            if (strncmp(f, "SCSTANCE", 8) == 0 && f[8] >= '1' && f[8] <= '9'
                && list[i] != -1 && nn < 16)
                nid[nn++] = list[i];
            if (strncmp(f, "RPSTANCE", 8) == 0 && f[8] >= '1' && f[8] <= '9'
                && rl[i] != -1 && rn < 16)
                rid[rn++] = rl[i];
        }
        for (k = 0; k < nn && rn > 0 && rb[1] > 0; k++) {
            long s = rid[k * rn / nn];

            char *fr = frames + (size_t)nid[k] * fsz;
            char fist[2][11][20];
            size_t j;

            /* his own hands -- wrist and fingers, closed fists -- kept across
             * the copy: Reptile's wrists bent his fists out of shape */
            memcpy(fist[0], fr + 16 + 12 * 20, sizeof fist[0]);
            memcpy(fist[1], fr + 16 + 26 * 20, sizeof fist[1]);
            if (s < rb[1])
                memcpy(fr + 16, rframes + (size_t)s * fsz + 16,
                       (size_t)fsz - 16);
            memcpy(fr + 16 + 12 * 20, fist[0], sizeof fist[0]);
            memcpy(fr + 16 + 26 * 20, fist[1], sizeof fist[1]);
            /* then the pose of his own (the table above), whole */
            if (k < 9 && fsz == 16 + 48 * 20) {
                memcpy(fr + 4, noob_idle_root[k], sizeof noob_idle_root[k]);
                for (j = 0; j < 48; j++)
                    memcpy(fr + 16 + j * 20, noob_idle_q[k][j],
                           sizeof noob_idle_q[k][j]);
            }
        }
        if (getenv("UMK3_LOG_NOOB"))
            printf("noob stance: %d frames from RPSTANCE (%d)\n", nn, rn);
    }
    if (rb) limeFree((void *)rb);
    if (rl) limeFree((void *)rl);
}

/* Port, not in the binary: the added skin (mods.c id, 0 the game's) the
 * next LoadAnimatedCharacter loads; set around a load and put back to 0. */
int PortSkinLoad;
/* Port: the colour (3..6) the next fight load recolours its sheets to,
 * palettes.c; 0 none */
int PortPalLoad;

/* Port, not in the binary: Noob Saibot's skin weights. Some vertices of
 * his torso and back (bones 3..6, at least 45 hundredths) carry a small share
 * (under 30 hundredths) of an upper arm (10, 24). With his arms down it does
 * not show; when the Disabler raises them forward, that share drags the back
 * and the shoulder out into a lump (up to 3.4 units off in the kneel). The share
 * is dropped, and the vertex's other weights are scaled back up to a total of
 * one. Each influence's A and B rows already carry its weight (the skinning
 * sums A x M + w x T), so they are scaled with it. */
struct port_skin_view {         /* SKININFO's layout, lime.h */
    struct port_skin_view *P32 next;
    int numMatrices, numVerts;
    uint8_t pad[8];
    float *P32 matricesA;           /* 12 floats a vertex */
    void *P32 vertExtra, *P32 uvs;
    int32_t *P32 indexes;
    float *P32 weights;
    float *P32 matricesB;
};

static void port_noob_skin_weights(struct port_skin_view *sk)
{
    int i, k, n = 0;

    for (; sk != NULL; sk = sk->next) {
        for (i = 0; i < sk->numMatrices; i++) {
            uint32_t idx = (uint32_t)sk->indexes[i];
            float *w = sk->weights + i * 4, body = 0.0f, drop = 0.0f;
            float *a = sk->matricesA + i * 12, *b = sk->matricesB + i * 12;

            for (k = 0; k < 4; k++) {
                unsigned bone = (idx >> (8 * k)) & 0xff;
                if (bone >= 3 && bone <= 6 && w[k] > body)
                    body = w[k];
            }
            if (body < 0.45f)
                continue;
            for (k = 0; k < 4; k++) {
                unsigned bone = (idx >> (8 * k)) & 0xff;
                if ((bone == 10 || bone == 24) && w[k] > 0.0f && w[k] < 0.3f)
                    drop += w[k];
            }
            if (drop <= 0.0f)
                continue;
            for (k = 0; k < 4; k++) {
                unsigned bone = (idx >> (8 * k)) & 0xff;
                float f = 1.0f / (1.0f - drop);
                int c;
                if ((bone == 10 || bone == 24) && w[k] < 0.3f)
                    f = 0.0f;
                w[k] *= f;
                for (c = 0; c < 3; c++) {
                    a[k * 3 + c] *= f;
                    b[k * 3 + c] *= f;
                }
            }
            n++;
        }
    }
    if (getenv("UMK3_LOG_NOOB"))
        printf("noob skin: %d vertices freed of a small arm weight\n", n);
}

/* ------------------------------------------------ HD MODELS or the game's own
 *
 * **Port, not in the binary.** A fighter loaded for a fight in his HD model
 * has the game's own beside it, all of it loaded, so F4 (PK_HDVIEW) goes from
 * one to the other between two frames: what is drawn of him changes hands
 * (model, bones, lit frames, sheets) and nothing is read. Who he is, where he
 * is and what he does are the fight's, which never sees any of these. */
typedef struct { ANIMATEDCHARACTER *c, *own; int turned; } HDTWIN;
static HDTWIN g_twin[16];

static void twin_turn(HDTWIN *t)
{
#define TURN(f) do { void *x_ = (void *)t->c->f; t->c->f = t->own->f; t->own->f = x_; } while (0)
    TURN(meshes);
    TURN(diffuse);
    TURN(diffuseIce);
    TURN(jadeGreen);
    TURN(sindelHair);
    TURN(diffuse2);
    TURN(babality);
    TURN(skin);
    TURN(bones);
    if (t->own->scene)                  /* what he holds, when the HD model has its own */
        TURN(scene);
#undef TURN
    t->turned ^= 1;
}

void port_hd_view_sync(void)
{
    int i;

    for (i = 0; i < 16; i++)
        if (g_twin[i].c && g_twin[i].turned == port_hd_seen)
            twin_turn(&g_twin[i]);
}

int port_hd_view_any(void)
{
    int i;

    for (i = 0; i < 16; i++)
        if (g_twin[i].c)
            return 1;
    return 0;
}

/* the game's own model of him, whose HD one is this; NULL: none with him */
const void *port_own_skin(const void *skin)
{
    int i;

    for (i = 0; i < 16; i++)
        if (g_twin[i].c && !g_twin[i].turned && (const void *)g_twin[i].c->skin == skin)
            return (const void *)g_twin[i].own->skin;
    return NULL;
}

/* the palette of one of his frames, as the game's own model takes it */
const void *port_own_pose(const void *skin, long frame)
{
    static char out[150 * 48];          /* the skin's 150 matrices */
    static char was[sizeof out];
    int i;

    for (i = 0; i < 16; i++)
        if (g_twin[i].c && !g_twin[i].turned && (const void *)g_twin[i].c->skin == skin) {
            char *P32 *w = (char *P32 *)g_twin[i].c;
            const long *n = (const long *)g_twin[i].c;
            if (frame < 0 || frame > n[0] - 2)
                return NULL;
            memcpy(was, MatrixPalette2, sizeof was);
            GenerateMatrices(w[0x3c / 4], (BONESINFO *)w[0x34 / 4], frame, frame, 0.0f, n[0x40 / 4]);
            memcpy(out, MatrixPalette2, sizeof out);
            memcpy(MatrixPalette2, was, sizeof was);
            return out;
        }
    return NULL;
}

static void twin_add(ANIMATEDCHARACTER *c, ANIMATEDCHARACTER *own)
{
    int i;

    for (i = 0; i < 16; i++)
        if (!g_twin[i].c) {
            g_twin[i].c = c;
            g_twin[i].own = own;
            g_twin[i].turned = 0;
            return;
        }
    FreeAnimatedCharacter(own);
}

/* he is going: his other look with him, each with what it came with */
static void twin_drop(ANIMATEDCHARACTER *c)
{
    int i;

    for (i = 0; i < 16; i++)
        if (g_twin[i].c == c) {
            ANIMATEDCHARACTER *own = g_twin[i].own;
            if (g_twin[i].turned)
                twin_turn(&g_twin[i]);
            memset(&g_twin[i], 0, sizeof g_twin[i]);
            FreeAnimatedCharacter(own);
            return;
        }
}

ANIMATEDCHARACTER *LoadAnimatedCharacter(char *scene, char *skinFile,
                                         char *bonesFile, char *lightingName,
                                         char *meshbaseFile, char *texBase,
                                         char *frameListName,
                                         EPLAYER who, FRONTEND_CHARACTER *fe,
                                         long p, long q, long r)
{
    char  lightingPath[0x80];           /* sp+0x38 */
    char  name[0x80];                   /* sp+0xb8 */
    char  framePath[0x80];              /* sp+0x138 */
    char  texPath[0x80];                /* sp+0x1b8 */
    ANIMATEDCHARACTER *c;
    const short *list;
    void  *lighting;
    long   i, meshCount, size1 = 0, size2 = 0;
    const char *texName;                /* port: texBase, or an added skin's */
    char  *gameSkin = skinFile;         /* port */
    int    ownScene = 0;                /* port: the HD model brought its scene */

    /* the frame-list name: uppercased in place and cut at the first '.' */
    memcpy(name, frameListName, strlen(frameListName));
    {
        char *p = name;
        while (*p != '.') {
            if ((unsigned char)(*p - 'a') <= 25)
                *p = (char)(*p - 0x20);
            p++;
        }
        *p = '\0';
    }

    for (i = 0; i < WANTFRAMES_BYTES; i++)
        WantFrames[i] = 1;

    /* Four 128-byte stack buffers, at sp+0x38, +0xb8, +0x138 and +0x1b8. The
     * original bounds none of them: the memcpy above copies strlen(frameListName)
     * bytes into a 128-byte buffer, and these two sprintf a 128-byte name into
     * another 128-byte buffer with a prefix. Nothing but the asset names being
     * short keeps either inside. Kept as the original has it -- the warning gcc
     * raises here is about the shipped code, not about this transcription. */
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wformat-overflow"
    sprintf(lightingPath, "STATICLIGHTING/%s.lighting", lightingName);
    sprintf(framePath, "framelists/%s.bin", name);
#pragma GCC diagnostic pop

    c = (ANIMATEDCHARACTER *)limeMalloc("animatedcharacter",
                                        sizeof(ANIMATEDCHARACTER));
    if (c == NULL)
        Error("LAC: outofmem1\n");      /* and then carries straight on */

    /* Port, not in the binary: a skin that adds (mods.c, mod.ini
     * type=skin), PortSkinLoad set by whoever loads this fighter. Its model
     * and its sheets are asked for under the game's names with the skin's
     * prefix ("@S1@SONYA_STANDARD.skin"): mods.c answers them from the
     * skin, the game's file where it has none. The bones, the frames, the
     * lighting file and the scene stay the game's names. The prefixed
     * names also keep the two apart in the texture cache and the bakes, so
     * the game's Sonya and the skin's can fight each other. */
    {
        static char vskin[2][160], vtex[2][96];
        static int flip;
        char pre[16];

        texName = texBase;
        if (PortSkinLoad > 0) {
            flip ^= 1;
            mods_skin_prefix(PortSkinLoad, pre, sizeof pre);
            snprintf(vskin[flip], sizeof vskin[flip], "%s%s", pre, skinFile);
            snprintf(vtex[flip], sizeof vtex[flip], "%s%s", pre, texBase);
            printf("LAC: %s in the skin \"%s\"\n", texBase,
                   mods_skin_title(PortSkinLoad));
            skinFile = vskin[flip];
            texName = vtex[flip];
        }
    }

    c->skin = LIME_LoadSkin(skinFile);
    xmas_hat_skin(c->skin, skinFile, PortSkinLoad);     /* port: whose head it is */
    /* port: the game's model only -- an added skin (its "@S<n>@" name
     * holds the same words) has its own weights, its joints sealed by
     * tools/mods/gold_skin.py, which this would undo */
    if (c->skin != NULL && strstr(skinFile, "NOOBSAIBOT_STANDARD") && PortSkinLoad <= 0)
        port_noob_skin_weights((struct port_skin_view *)c->skin);
    c->bones = LIME_LoadBones(bonesFile);
    /* port: a model with a skeleton of its own needs no lengths put in the
     * fighter's (hd_rig.c); else skin_mats.c */
    port_hdhat_loaded(c->skin, skinFile);
    port_hdspear_loaded(c->skin, skinFile);
    port_hdstatue_loaded(c->skin, skinFile);
    port_hdsmoke_loaded(c->skin, skinFile);
    if (!port_hdrig_loaded(c->skin, skinFile))
        port_skin_bones_loaded(c->bones, skinFile);
    c->frameList = limeLoadFile(framePath);

    /* ---- the frame list, and the finisher-frame gate ---- */
    list = (const short *)c->frameList;
    for (i = 0; i != FRAMELIST_ENTRIES; i++) {
        if (list[i] == -1)
            continue;

        if ((unsigned short)list[i] & FATAL_FRAME_BIT) {
            if (!*WantDoingFatalFrames) {
                /* not wanted: drop the frame entirely */
                ((short *)list)[i] = -1;
                WantFrames[(unsigned short)list[i] & 0x7fff] = 0;
                FrameRemapTable[i][0] = -1;
                continue;
            }
            ((short *)list)[i] = (short)((unsigned short)list[i]
                                         & ~FATAL_FRAME_BIT);
        }
        FrameRemapTable[i][0] = PORT_FRAME_OWNER(who);  /* port: Rain's */
        FrameRemapTable[i][1] = list[i];
    }
    port_noob_frames(name, who, list);  /* port: see above the function */

    /* ---- scene and mesh textures ---- */
    if ((q != 0 && fe == NULL) || (who == 9 && fe != NULL)) {
        /* port: an HD model that brings what the fighter holds (Kahn's
         * hammer: <NAME>_STANDARD.meshset in its folder) has the scene asked
         * for under the skin's name, so it goes with HD MODELS and the
         * game's own is back with the setting off */
        char hdscene[2][64], *sceneFile = scene;
        if (PortSkinLoad > 0 && mods_skin_is_hd(PortSkinLoad) && scene != NULL && strlen(scene) < 48
            && strlen(scene) > 6) {
            char pre[16];

            mods_skin_prefix(PortSkinLoad, pre, sizeof pre);
            snprintf(hdscene[0], sizeof hdscene[0], "%s%s", pre, scene);
            snprintf(hdscene[1], sizeof hdscene[1], "%s%.*s.meshset", pre, (int)(strlen(scene) - 6), scene);
            if (mods_skin_has(hdscene[1], 0)) {
                sceneFile = hdscene[0];
                ownScene = 1;
            }
        }
        c->scene = LIME_LoadScene(sceneFile, 1, texBase, 0);
        if (c->scene)
            /* `->meshset`, not word 32. lime.h states SCENEINFO, so the field
             * has a name and the compiler can find it; 0x80 is where it sits in
             * the IMAGE, and on the host the 64-byte name and the pointers
             * ahead of it do not add up to the same place. Spelled as an
             * offset it handed LIME_LoadMeshSetTextures the characters of
             * "KUNGLAO_" as an address. */
            LIME_LoadMeshSetTextures(LIME_SceneMeshSet(c->scene), texBase);
    } else {
        /* 0x5c9f8: `str r3, [r4, #0x10]` with r3 == 0. limeMalloc does not
         * clear, so without this the front end's fighters (no scene) handed
         * RenderPlayer's attach pass whatever the heap held. */
        c->scene = NULL;
    }

    /* ---- the meshbase file: a header then one block a mesh ---- */
    {
        const long *base = (const long *)limeLoadFile(meshbaseFile);
        const long *hdr;

        if (base == NULL)
            Error("LAC: Filenotfound\n");
        hdr = base + 1 + ((who == 6) ? 1 : 0);
        c->meshNames = (const long *)(uintptr_t)hdr[1];
        meshCount = hdr[0];
        c->meshTable = hdr + 2;
        c->meshCount = meshCount;
        port_noob_stance(name, (char *)(uintptr_t)(hdr + 2),
                         (int32_t)hdr[1], list);    /* port: see above */
        port_noob_duck_ground(name, (char *)(uintptr_t)(hdr + 2),
                              (int32_t)hdr[1], list);   /* port */
        port_noob_lunge(name, (char *)(uintptr_t)(hdr + 2),
                        (int32_t)hdr[1], (int32_t)hdr[0]);
        port_noob_tele_poses(name, (char *)(uintptr_t)(hdr + 2),
                             (int32_t)hdr[1], (int32_t)hdr[0]);
        port_noob_arm_poses(name, (char *)(uintptr_t)(hdr + 2),
                            (int32_t)hdr[1], (int32_t)hdr[0]);
        port_rain_poses(who, (char *)(uintptr_t)(hdr + 2),
                        (int32_t)hdr[1], (int32_t)hdr[0]);

        if (fe)
            ((long *)fe)[0x5f0 / 4] =
                CreateFramesWeWantFromFIDs(WantedFrames, who,
                                           (const long *)((char *)fe + 0x5f4));

        c->meshes = limeMalloc("animatedcharacter_meshbase",
                               meshCount * sizeof(MESHREC));
        port_bake_forget(c->meshes);    /* port */
        if (c->meshes == NULL)
            Error("LAC: meshbase out of ram\n");

        lighting = limeLoadFile(lightingPath);

        /* SKININFO is opaque here: +0x00 is the second skin, +0x08 the
         * face count (lime.h names it numVerts). */
#define SKIN_NEXT(s)  (*(SKININFO *P32 *)(void *)(s))
#define SKIN_FACES(s) (((const int *)(const void *)(s))[2])
        /* ---- one record a frame (armv7 0x5c530..0x5c78a) ----
         *
         * The loop runs to meshCount - 1, not meshCount, and not at all when
         * the count is 1 (0x5c530). Frame i's anim header is
         * meshTable + meshNames * i (the data and the stride GenerateMatrices
         * is given); its first float decides whether the frame is lit.
         *
         * A frame is built when it is wanted -- WantThisFrame(i) for a
         * front-end character, WantFrames[i] otherwise -- and, for the latter,
         * when it is frame 0 or its header float is above 0.5. Character 6's
         * frame 365 is always built. Frame 0 also measures the two vertex
         * counts with DrawSkinnedMesh2 and keeps the UVs and indexes it
         * produced; every later frame shares frame 0's.
         *
         * The version this replaces skipped every frame of a character with
         * no second skin, never kept the UVs and indexes, and so left the
         * flag at +0x18 zero on every frame: nothing was ever drawn. */
        if (meshCount != 1) {
            SKININFO *skin = (SKININFO *)c->skin;
            MESHREC  *m0   = &((MESHREC *)c->meshes)[0];
            long      six  = (who == 6);

            for (i = 0; i != meshCount - 1; i++) {
                MESHREC *m = &((MESHREC *)c->meshes)[i];
                SKININFO *s2;
                const float *mb =
                    (const float *)((const char *)c->meshTable
                                    + (long)(uintptr_t)c->meshNames * i);
                long first   = (i == 0);
                long special = six && i == 0x16d;
                long want;
                const char *src;

                m->field04 = SKIN_FACES(skin);
                s2 = SKIN_NEXT(skin);
                m->field0c = s2 ? SKIN_FACES(s2) : 0;

                if (special)
                    want = 1;
                else
                    want = first || mb[0] > 0.5f;

                if (fe != NULL && WantThisFrame(i)) {
                    m->cols  = NULL;
                    m->cols2 = NULL;
                } else {
                    if (fe != NULL || WantFrames[i] == 0)
                        want = 0;
                    m->cols  = NULL;
                    m->cols2 = NULL;
                    if (!(first || want)) {
                        m->hasCols  = 0;
                        m->uvs      = NULL;
                        m->indexes  = NULL;
                        m->cols     = NULL;
                        m->hasCols2 = 0;
                        m->uvs2     = NULL;
                        m->indexes2 = NULL;
                        m->cols2    = NULL;
                        goto dim;
                    }
                }

                /* flags = 1 and keepFloats = 1: `movs r3, #1` at 0x5c5f6 and
                 * 0x5c626 is stored as the fifth stack word AND left in r3. */
                if (first) {
                    s2 = SKIN_NEXT(skin);
                    size2 = s2 ? DrawSkinnedMesh2(s2, 0, 0, 1, RenderVerts,
                                                  RenderUVs, RenderRGBs, 0, 1)
                               : 0;
                    size1 = DrawSkinnedMesh2(skin, 0, 0, 1, RenderVerts,
                                             RenderUVs, RenderRGBs, 0, 1);
                    /* port: a mod's model gets its own bake, else the
                     * file (flat light when it does not fit) */
                    {
                        void *own = port_skin_custom(skin)
                            ? port_bake_lighting(c, meshCount - 1, size1, size2)
                            : NULL;
                        if (own != NULL) {
                            if (lighting)
                                limeFree(lighting);
                            lighting = own;
                        } else
                            lighting = port_fit_lighting(lighting, lightingPath,
                                                         (size_t)(meshCount - 1)
                                                         * (size_t)(size1 + size2));
                    }
                    /* port: the bake measured the second skin last, and that
                     * leaves its UVs and indexes (and 5000 zeros) where the
                     * first one's are copied from below */
                    if (s2 != NULL && port_skin_custom(skin))
                        DrawSkinnedMesh2(skin, 0, 0, 1, RenderVerts,
                                         RenderUVs, RenderRGBs, 0, 1);
                }

                m->cols = limeMalloc("animatedcharacter_cols", size1);
                src = (const char *)lighting + i * (size2 + size1);
                memcpy(m->cols, src, size1);

                if (first) {
                    m->uvs = limeMalloc("animatedcharacter_UV", size1 * 8);
                    memcpy(m->uvs, RenderUVs, size1 * 8);
                    m->indexes = limeMalloc("animatedcharacter_indexes",
                                            SKIN_FACES(skin) * 6);
                    memcpy(m->indexes, RenderIndexes, SKIN_FACES(skin) * 6);
                }

                s2 = SKIN_NEXT(skin);
                if (s2 == NULL) {
                    m->uvs2     = NULL;
                    m->indexes2 = NULL;
                    m->cols2    = NULL;
                } else {
                    if (first) {
                        /* measured again, so RenderUVs and RenderIndexes
                         * hold the second skin's (0x5c9de) */
                        size2 = DrawSkinnedMesh2(s2, 0, 0, 1, RenderVerts,
                                                 RenderUVs, RenderRGBs, 0, 1);
                        src = (const char *)lighting + i * (size2 + size1);
                    }
                    m->cols2 = limeMalloc("animatedcharacter_cols2", size2);
                    memcpy(m->cols2, src + size1, size2);
                    if (first) {
                        m->uvs2 = limeMalloc("animatedcharacter_UV", size2 * 8);
                        memcpy(m->uvs2, RenderUVs, size2 * 8);
                        m->indexes2 = limeMalloc("animatedcharacter_indexes",
                                                 SKIN_FACES(s2) * 6);
                        memcpy(m->indexes2, RenderIndexes, SKIN_FACES(s2) * 6);
                    }
                }

                m->hasCols   = 1;
                m->hasCols2  = 1;
                m->colsSize  = size1;
                m->cols2Size = size2;

                if (i == 0)
                    continue;

                m->indexes  = m0->indexes;
                m->uvs      = m0->uvs;
                m->indexes2 = m0->indexes2;
                m->uvs2     = m0->uvs2;

            dim:
                /* a dim frame gives up its colours (0x5c6f8) */
                if (mb[0] <= 0.5f && i != 0 && !special) {
                    m->hasCols = 0;
                    m->uvs     = NULL;
                    m->indexes = NULL;
                    if (m->cols)
                        limeFree(m->cols);
                    m->cols     = NULL;
                    m->hasCols2 = 0;
                    m->uvs2     = NULL;
                    m->indexes2 = NULL;
                    if (m->cols2)
                        limeFree(m->cols2);
                    m->cols2 = NULL;
                }
            }
        }
#undef SKIN_NEXT
#undef SKIN_FACES

        c->meshbase = base;   /* the meshbase file is kept */
        limeFree(lighting);                    /* the lighting file is not */
    }

    c->diffuse = NULL;
    c->diffuse2 = NULL;
    c->babality = NULL;

    /* ---- the textures ---- */
    if (fe != NULL || p != 0) {
        int dummy = (strcmp(frameListName, "dummyframes.txt") == 0);

        if (fe != NULL) {
            if (dummy)
                strcpy(texPath, "DUMMY_DIFFUSE_LITE.PNG");
            else
                sprintf(texPath, "%s_DIFFUSE2_LITE.PNG", texName);
            c->diffuse2 = port_load_lite(texPath);

            if (c->diffuse2 == NULL) {
                if (dummy)
                    strcpy(texPath, "DUMMY_DIFFUSE_LITE.PNG");
                else
                    sprintf(texPath, "%s_DIFFUSE_LITE2.PNG", texName);
                c->diffuse2 = port_load_lite(texPath);
            }
        }

        if (dummy)
            strcpy(texPath, "DUMMY_DIFFUSE_LITE.PNG");
        else
            sprintf(texPath, "%s_DIFFUSE_LITE.PNG", texName);
        c->diffuse = port_load_lite(texPath);
    } else {
        int dummy = (strcmp(frameListName, "dummyframes.txt") == 0);

        if (dummy) {
            strcpy(texPath, "DUMMY_DIFFUSE.PNG");
        } else if (r != 0) {
            if (UseLOWAssets)
                sprintf(texPath, "%s_DIFFUSE2_LOW.PNG", texName);
            else
                sprintf(texPath, "%s_DIFFUSE2.PNG", texName);
        } else {
            if (UseLOWAssets)
                sprintf(texPath, "%s_DIFFUSE_LOW.PNG", texName);
            else
                sprintf(texPath, "%s_DIFFUSE.PNG", texName);
        }
        /* (0, 0), not (r, r): every arm reaches limeLoadTexture with r1 =
         * r2 = 0 (0x5cab8 r5 is 0 there, 0x5cb46 r is 0 there, 0x5c7ec). */
        c->diffuse = limeLoadTexture(texPath, 0, 0);
        if (PortPalLoad >= 3 && PortPalLoad < 10 && PortSkinLoad > 0 && !mods_skin_is_hd(PortSkinLoad)) {
            /* port: an added outfit's own colour 3..6 (mods.c) */
            TEXTURE *own;
            sprintf(texPath, "%s_DIFFUSE%d.PNG", texName, (int)PortPalLoad);
            if ((own = limeLoadTexture(texPath, 0, 0)) != NULL)
                c->diffuse = own;
        } else if (PortPalLoad >= 3) {  /* port: colours 3..6 (palettes.c) */
            extern int cp_from_of(int n);
            TEXTURE *own;
            int from = PortPalLoad >= 10 ? cp_from_of(PortPalLoad) % 16 : 0;
            if (from >= 3) {            /* port: made from that colour's own sheet (a skin's, on one) */
                sprintf(texPath, "%s_DIFFUSE%d.PNG", texName, from);
                if ((own = limeLoadTexture(texPath, 0, 0)) != NULL)
                    c->diffuse = own;
            }
            c->diffuse = port_pal_texture(c->diffuse, PortPalLoad);
        }
    }

    /* The ice sheet, for BOTH paths: the fight path's arms all branch back
     * to 0x5c7f8 after the diffuse (0x5cac8, 0x5cb58, 0x5cbee). Read as
     * front-end only, a fighter in a fight had no +0x18, so a frozen one
     * (LightPlayers' +0x534 -> anim[0x18]) and Sub-Zero's ice clone drew
     * with no texture: plain white. */
    if (strcmp(frameListName, "dummyframes.txt") == 0)
        strcpy(texPath, "DUMMY_DIFFUSE_ICE.PNG");
    else
        sprintf(texPath, "%s_DIFFUSE_ICE.PNG", texName);
    c->diffuseIce = limeLoadTexture(texPath, 0, 0);

    /* the babality sheet is the only texture with a fallback spelling */
    if (r != 0) {
        if (strcmp(frameListName, "dummyframes.txt") == 0)
            strcpy(texPath, "DUMMY_DIFFUSE_ICE.PNG");
        else
            sprintf(texPath, "%sBABY2.PVR", texName);
        c->babality = limeLoadTexture(texPath, 0, 0);

        if (c->babality == NULL) {
            sprintf(texPath, "%sBABILITY2.PVR", texName);
            c->babality = limeLoadTexture(texPath, 0, 0);
        }
        if (PortPalLoad >= 3 && PortSkinLoad <= 0)   /* port: the baby too */
            c->babality = port_pal_texture(c->babality, PortPalLoad);
    } else {
        c->babality = NULL;
    }
    if (who == 26) {
        /* port: Rain's baby is classic Sub-Zero's model, and with no sheet
         * given the model wears its own, the blue one: always one of his, in
         * the colour he was picked in (tools/mods/rain_colors.py --baby) */
        int n = PortPalLoad >= 3 && PortPalLoad <= 6 ? PortPalLoad : r ? 2 : 1;

        if (n == 1)
            strcpy(texPath, "RAINBABY.PNG");
        else
            sprintf(texPath, "RAINBABY%d.PNG", n);
        c->babality = limeLoadTexture(texPath, 0, 0);
    }


    /* two characters, two textures nobody else has */
    c->jadeGreen = (who == JADE)
        ? limeLoadTexture("JADE_DIFFUSE_GREEN.PNG", 0, 0) : NULL;
    c->sindelHair = (who == SINDEL)
        ? limeLoadTexture("SINDEL_HAIR_DIFF.PVR", 0, 0) : NULL;
    if (c->sindelHair && PortPalLoad >= 3 && PortSkinLoad <= 0)
        /* port: her hair in the player's own colour (palettes.ini
         * [SINDEL_HAIR], her second part; colours 3..6 leave it) */
        c->sindelHair = port_pal_texture(c->sindelHair, PortPalLoad);

    if (fe == NULL && PortSkinLoad > 0 && mods_skin_is_hd(PortSkinLoad)) {     /* port: above */
        int look = PortSkinLoad;
        ANIMATEDCHARACTER *own;

        PortSkinLoad = 0;
        own = LoadAnimatedCharacter(scene, gameSkin, bonesFile, lightingName, meshbaseFile, texBase,
                                    frameListName, who, NULL, 0, ownScene,
                                    PortPalLoad >= 3 ? pal_base(texBase) == 2 : r);
        PortSkinLoad = look;
        if (own != NULL && own->diffuse == NULL) {
            /* a second colour the game has no sheet for (Shao Kahn's): one
             * painted over his own that the HD model brings
             * (tools/mods/kahn_palette2.py), else the one he comes with */
            char pre[16];
            mods_skin_prefix(look, pre, sizeof pre);
            snprintf(texPath, sizeof texPath, "%s%s_GAME_DIFFUSE2.PNG", pre, texBase);
            own->diffuse = limeLoadTexture(texPath, 0, 0);
            if (own->diffuse == NULL) {
                sprintf(texPath, UseLOWAssets ? "%s_DIFFUSE_LOW.PNG" : "%s_DIFFUSE.PNG", texBase);
                own->diffuse = limeLoadTexture(texPath, 0, 0);
            }
        }
        twin_add(c, own);
    }
    return c;
}


/* ---------------------------------------------------------------- TAG TEAM
 *
 * **Port, not in the binary** (logic/port_tag.h). The model side of a tag:
 *
 *   - PortTagLoad, at the fight's load (Task_GameInit step 49, where
 *     endurance preloads its queue): both partners into the preload cache,
 *     with the scene, as endurance's `PreloadGameCharacters(list, 1)`.
 *   - PortTagSetModel, on event (3, 0xa) (Blood.c): the side's PLAYER takes
 *     the incoming member's model the way LoadGameCharacterCheckCache gives
 *     one -- the id, the anim, 0x5e8 and 0x5ec -- from the side's own
 *     original, the cache, or the other side's original (the same fighter
 *     on both teams). The member going out keeps his alternate costume (the
 *     second colours) for when he comes back.
 *   - PortTagRoundStart, at every round's start: the two point fighters.
 */
#include "logic/port_tag.h"
#include "logic/port_simul.h"

extern long PLAYER2MODEL;               /* 0x0014e1b8 */
static TEXTURE *g_tag_alt[2][2];
long *PortTagAnimFor(int side, long c);
long PortTagAltOf(const long *a);

static ANIMATEDCHARACTER *g_tag_model[2];       /* each side's partner, in his own look */
int PortPartnerFightPal(int side);              /* FrontEnd.c */
int PortPartnerFightSkin(int side);

/* as Preload1Character, with the look picked for him, and a copy for each
 * side when both have the same partner */
static ANIMATEDCHARACTER *tag_load(int s, EPLAYER who)
{
    const PLAYERDEF *def = &PlayerDefs[who];
    int pal = DbgFightActive ? 1 : PortPartnerFightPal(s), alt;
    long slot = NumPreloadedCharacters;
    ANIMATEDCHARACTER *c;

    PortSkinLoad = DbgFightActive ? 0 : PortPartnerFightSkin(s);
    if (!PortSkinLoad)                  /* HD MODELS (mods.c) */
        PortSkinLoad = mods_skin_hd(def->texBase);
    if (PortSkinLoad && pal < CP_BASE && pal > mods_skin_colors(PortSkinLoad))
        pal = 1;
    PortPalLoad = pal >= 3 ? pal : 0;
    alt = pal >= 3 ? (PortSkinLoad ? 0 : pal_base(def->texBase) == 2) : pal == 2;
    c = LoadAnimatedCharacter(def->scene, def->skin, def->bones, def->lighting, def->skinAnim,
                              def->texBase, def->frameList, (EPLAYER)def->id, 0, 0, 1, alt);
    printf("tag team: side %d's partner %s, palette %d, skin %d\n", s, def->texBase, pal, PortSkinLoad);
    PortSkinLoad = 0;
    PortPalLoad = 0;
    *(long *)&PreloadedCharacters[slot][0] = who;
    *(long *)&PreloadedCharacters[slot][8] = (long)(uintptr_t)c;
    NumPreloadedCharacters++;
    return c;
}

void PortTagLoad(void)
{
    int s;

    for (s = 0; s < 2; s++)
        g_tag_model[s] = PortTagTeam[s][1] >= 0 ? tag_load(s, (EPLAYER)PortTagTeam[s][1]) : NULL;
    memset(g_tag_alt, 0, sizeof g_tag_alt);
    {
        extern int PortTagFought;       /* FrontEnd.c: the teams start again after */
        PortTagFought = 1;
    }
    simul_round_start();
    tag_match_start();
    printf("tag team: %ld+%ld vs %ld+%ld\n", (long)PortTagTeam[0][0],
           (long)PortTagTeam[0][1], (long)PortTagTeam[1][0], (long)PortTagTeam[1][1]);
}

/* The model of a side's member: 0 the point fighter's, loaded as the
 * fight's original, 1 the partner's. */
static ANIMATEDCHARACTER *tag_member_model(int side, int m)
{
    long c = PortTagTeam[side][m];
    ANIMATEDCHARACTER *a = m ? g_tag_model[side] : OrigLoadedPlayers[side];

    if (!a || a->id != c)
        a = HavePreloadedCharacter((EPLAYER)c);
    if (!a && OrigLoadedPlayers[side ^ 1] && OrigLoadedPlayers[side ^ 1]->id == c)
        a = OrigLoadedPlayers[side ^ 1];
    return a;
}

/* Which member is drawn is told by the MODEL the side's PLAYER holds. It was
 * told by its first word, but the renderer writes there the character the
 * object is right now -- the one coming in, already, or Shang Tsung's form --
 * so the swap could be taken for done and the model stayed the other one's. */
void PortTagSetModel(int side, long c)
{
    PLAYER *p;
    long *pw;
    ANIMATEDCHARACTER *a;
    int in, out;

    side &= 1;
    p = (PLAYER *)(Players + side * PLAYER_STRIDE);
    pw = (long *)p;
    in = c == PortTagTeam[side][0] ? 0 : 1;
    a = tag_member_model(side, in);
    if (!a) {
        printf("tag team: fighter %ld is not loaded\n", c);
        return;
    }
    if (side)
        PLAYER2MODEL = c;
    else
        PLAYER1MODEL = c;
    if (pw[1] == (long)(uintptr_t)a)
        return;

    out = pw[1] == (long)(uintptr_t)tag_member_model(side, 0) ? 0 : 1;
    if (out != in) {
        g_tag_alt[side][out] = p->altCostume;
        p->altCostume = g_tag_alt[side][in];
        g_tag_alt[side][in] = NULL;
    }

    pw[1]         = (long)(uintptr_t)a;
    pw[0x5e8 / 4] = 0;
    pw[0]         = c;
    pw[0x5ec / 4] = -1;
}

/* Every frame, before anything is lit or drawn: each side's model is the
 * member the fight's own state has in (port_tag.c), whatever became of the
 * event that announced him. */
void PortTagSync(void)
{
    int s;

    if (!PortTag || PortSimul)
        return;
    for (s = 0; s < 2; s++) {
        const long *pw = (const long *)(Players + s * PLAYER_STRIDE);
        long c = PortTagTeam[s][tag_active(s) & 1];

        if (pw[1] != 0 && c >= 0 && OrigLoadedPlayers[s])
            PortTagSetModel(s, c);
    }
}

/* A point fighter who is NOT the character of his side's model: Shang Tsung
 * in another's form. The binary draws player one so with player two's model
 * (RenderLevelPlayers' override, and LightPlayers for the sheet); with four
 * fighters it is whoever that form belongs to, on either side, also after
 * the one he copied has gone out. 0 when his own model is the right one. */
int PortTagForm(int side, long chr, long **anim, long *alt)
{
    const long *pw = (const long *)(Players + (side & 1) * PLAYER_STRIDE);
    const long *ow = (const long *)(Players + ((side & 1) ^ 1) * PLAYER_STRIDE);
    long *a;

    if (!PortTag || pw[1] == 0 || ((const ANIMATEDCHARACTER *)(uintptr_t)(unsigned long)pw[1])->id == chr)
        return 0;
    if (ow[1] != 0 && ((const ANIMATEDCHARACTER *)(uintptr_t)(unsigned long)ow[1])->id == chr) {
        *anim = (long *)(uintptr_t)(unsigned long)ow[1];
        *alt  = ow[0x530 / 4];
        return 1;
    }
    a = PortTagAnimFor(side, chr);
    if (!a)
        return 0;
    *anim = a;
    *alt  = PortTagAltOf(a);
    return 1;
}

/* the second colours a loaded model wears: on its side's PLAYER while it is
 * the one in, kept in g_tag_alt while it is not */
long PortTagAltOf(const long *a)
{
    int s, m;

    for (s = 0; s < 2; s++) {
        const long *pw = (const long *)(Players + s * PLAYER_STRIDE);

        if (pw[1] == (long)(uintptr_t)a)
            return pw[0x530 / 4];
        for (m = 0; m < 2; m++)
            if ((const long *)(m ? g_tag_model[s] : OrigLoadedPlayers[s]) == a)
                return (long)(uintptr_t)g_tag_alt[s][m];
    }
    return 0;
}

void PortTagRoundStart(void)
{
    simul_round_start();                /* SIMUL: the partners come again */
    tag_round_start();
    PortTagSetModel(0, PortTagTeam[0][0]);
    PortTagSetModel(1, PortTagTeam[1][0]);
}

/* Port: TAG TEAM, the model of character c wherever it is -- the preload
 * cache (the partners) or the fight's two originals (the point fighters,
 * which a tag leaves off their side's PLAYER): the renderer draws a clone
 * of either (GameCode.c RenderLevelPlayers). */
long *PortTagAnimFor(int side, long c)
{
    ANIMATEDCHARACTER *a = NULL;
    int s;

    side &= 1;                          /* his own side's first: its look */
    if (OrigLoadedPlayers[side] && OrigLoadedPlayers[side]->id == c)
        a = OrigLoadedPlayers[side];
    else if (c == PortTagTeam[side][1])
        a = g_tag_model[side];
    if (!a)
        a = HavePreloadedCharacter((EPLAYER)c);

    for (s = 0; !a && s < 2; s++)
        if (OrigLoadedPlayers[s] && OrigLoadedPlayers[s]->id == c)
            a = OrigLoadedPlayers[s];
    return (long *)a;
}
