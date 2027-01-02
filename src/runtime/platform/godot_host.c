/*
 * godot_host.c -- the GDExtension: the whole game as a library Godot loads.
 * Port, not in the binary.
 *
 * One class, UMK3Game (godot/main.gd uses it):
 *
 *   check(binary) -> int      0 the iOS binary of 1.2.59, 1 not readable,
 *                             2 another version, 3 still encrypted
 *   unzip(...), unzipped()  the .ipa's files into the game folder (below)
 *   start(dir, hwnd, instance, physical, device, queue, family, w, h) -> bool
 *   tick(w, h) -> bool        one frame; false once the game has ended
 *   image() / image_width() / image_height() / image_serial()
 *   menu(v) -> int            Godot's own main menu (godot/menu.gd): 0 the
 *                             game's, 1 Godot's, 2 Godot's and it is up (keys
 *                             and pads are not the game's). 1 back when the
 *                             game is at its main menu
 *   go(n)                     from there: 1 ARCADE from the start, 2 go on
 *   arcade() -> int           0, or the stage to go on from, and one
 *   picture(from, to) -> int  a texture of the game's, as raw RGBA in a file:
 *                             width | height << 16, or 0
 *   window_request() -> int   the window the game asks for, once: -1 none,
 *                             else mode | w << 4 | h << 20
 *
 * ## The two stacks
 *
 * main() never returns until the game ends, so it runs as a coroutine: tick
 * switches to its stack and plat_swap switches back. One thread, so the
 * graphics queue Godot also uses is never touched by two at once.
 *
 * The game keeps addresses in 32-bit words (savestate.h P32), addresses of
 * its locals among them. An exe of its own had its stack below 4 GB; in
 * Godot's process nothing says so. The coroutine's stack is therefore made
 * there, and the library is linked at a fixed low address (compile.js).
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* savestate.h sends these two here for every file; this one wants the real
 * ones */
#undef GetModuleFileNameA
#undef GetModuleHandleA
#include <windows.h>

#include "../../thirdparty/godot/gdextension_interface.h"
#include "godot_host.h"
#include "godot_tables.h"
#include "../lime/pvr.h"
#include "../lime/png.h"
int mods_find_texture(const char *stem, char *out, size_t n);       /* mods.c */
#include "platform.h"
#include "../settings_menu.h"

extern IMAGE_DOS_HEADER __ImageBase;
void *umk3_reserve_low(size_t size);    /* savestate.c */
int   umk3_main(int argc, char **argv); /* game_main.c's main */

godot_vk godot_gpu;
void    *godot_window;
int      godot_w = 960, godot_h = 640;

static uint64_t g_image;
static int g_iw, g_ih, g_serial;
static int64_t g_want = -1;
static char g_exe[MAX_PATH];            /* <game folder>\umk3-game64.exe */

/* ------------------------------------------ the exe the game believes in
 *
 * The game finds its folder, its state sections and its crash addresses
 * through "the exe". In Godot that is Godot's: the folder is the one start()
 * was given, and the module is this library. */
DWORD WINAPI umk3_module_file(HMODULE m, char *out, DWORD n)
{
    DWORD len;

    if (m)
        return GetModuleFileNameA(m, out, n);
    len = (DWORD)strlen(g_exe);
    if (!n)
        return 0;
    if (len >= n) {
        memcpy(out, g_exe, n - 1);
        out[n - 1] = 0;
        return n;
    }
    memcpy(out, g_exe, len + 1);
    return len;
}

HMODULE WINAPI umk3_module_handle(const char *name)
{
    return name ? GetModuleHandleA(name) : (HMODULE)&__ImageBase;
}

const char *godot_base(const char *rel, char *out, size_t n)
{
    static char dir[MAX_PATH + 16];

    if (!dir[0]) {                      /* beside the library, or beside its folder */
        char at[MAX_PATH], *cut;
        GetModuleFileNameA((HMODULE)&__ImageBase, at, sizeof at);
        at[sizeof at - 1] = 0;
        if ((cut = strrchr(at, '\\')) != NULL)
            *cut = 0;
        snprintf(dir, sizeof dir, "%s/base", at);
        if (GetFileAttributesA(dir) == INVALID_FILE_ATTRIBUTES)
            snprintf(dir, sizeof dir, "%s/../base", at);
    }
    snprintf(out, n, "%s/%s", dir, rel);
    return out;
}

/* ---------------------------------------------------------- the coroutine */

/* void co_swap(void **save, void *load): the callee-saved registers, the
 * floating-point modes and the thread's idea of its stack's limits (gs:8,
 * gs:0x10, gs:0x1478: exceptions and stack probes read them) */
void co_swap(void **save, void *load);
__asm__(
    ".text\n"
    ".globl co_swap\n"
    "co_swap:\n"
    "  pushq %rbp\n  pushq %rbx\n  pushq %rdi\n  pushq %rsi\n"
    "  pushq %r12\n  pushq %r13\n  pushq %r14\n  pushq %r15\n"
    "  subq $168, %rsp\n"
    "  movaps %xmm6, 0(%rsp)\n    movaps %xmm7, 16(%rsp)\n"
    "  movaps %xmm8, 32(%rsp)\n   movaps %xmm9, 48(%rsp)\n"
    "  movaps %xmm10, 64(%rsp)\n  movaps %xmm11, 80(%rsp)\n"
    "  movaps %xmm12, 96(%rsp)\n  movaps %xmm13, 112(%rsp)\n"
    "  movaps %xmm14, 128(%rsp)\n movaps %xmm15, 144(%rsp)\n"
    "  stmxcsr 160(%rsp)\n  fnstcw 164(%rsp)\n"
    "  pushq %gs:0x8\n  pushq %gs:0x10\n  pushq %gs:0x1478\n"
    "  movq %rsp, (%rcx)\n"
    "  movq %rdx, %rsp\n"
    "  popq %gs:0x1478\n  popq %gs:0x10\n  popq %gs:0x8\n"
    "  ldmxcsr 160(%rsp)\n  fldcw 164(%rsp)\n"
    "  movaps 0(%rsp), %xmm6\n    movaps 16(%rsp), %xmm7\n"
    "  movaps 32(%rsp), %xmm8\n   movaps 48(%rsp), %xmm9\n"
    "  movaps 64(%rsp), %xmm10\n  movaps 80(%rsp), %xmm11\n"
    "  movaps 96(%rsp), %xmm12\n  movaps 112(%rsp), %xmm13\n"
    "  movaps 128(%rsp), %xmm14\n movaps 144(%rsp), %xmm15\n"
    "  addq $168, %rsp\n"
    "  popq %r15\n  popq %r14\n  popq %r13\n  popq %r12\n"
    "  popq %rsi\n  popq %rdi\n  popq %rbx\n  popq %rbp\n"
    "  ret\n"
    /* where the first switch lands, the stack 16-aligned: a call from here
     * enters co_entry as the ABI has it */
    ".globl co_first\n"
    "co_first:\n"
    "  subq $32, %rsp\n"
    "  call co_entry\n"
    "  int3\n");
void co_first(void);

#define CO_STACK (16u << 20)            /* what the exe's main thread has */

static void *g_co_game, *g_co_godot, *g_co_low;
static void stay_loaded(void);
static int   g_started, g_ended, g_inside;

void co_entry(void)
{
    char *argv[2] = { g_exe, NULL };
    int r = umk3_main(1, argv);

    printf("godot: the game ended (%d)\n", r);
    fflush(stdout);
    g_ended = 1;
    for (;;)
        co_swap(&g_co_game, g_co_godot);
}

static int co_make(void)
{
    uint8_t *low = (uint8_t *)umk3_reserve_low(CO_STACK);
    uint64_t *sp;

    if (!low || !VirtualAlloc(low, CO_STACK, MEM_COMMIT, PAGE_READWRITE))
        return 0;
    /* as co_swap leaves it: 3 limits, 168 bytes, 8 registers, the return */
    sp = (uint64_t *)(low + CO_STACK - 72);
    *sp = (uint64_t)(uintptr_t)co_first;
    sp -= 8;                            /* the registers, zero */
    sp -= 168 / 8;
    ((uint32_t *)sp)[40] = 0x1f80;      /* MXCSR and the x87 word an exe */
    ((uint16_t *)sp)[82] = 0x037f;      /* starts with */
    *--sp = (uint64_t)(uintptr_t)(low + CO_STACK);
    *--sp = (uint64_t)(uintptr_t)low;
    *--sp = (uint64_t)(uintptr_t)low;
    g_co_game = sp;
    g_co_low = low;
    return 1;
}

double godot_away_ms;                   /* in Godot's hands since the slow-frame line last asked */

void godot_yield(void)
{
    LARGE_INTEGER a, b, f;

    if (!g_inside)
        return;
    QueryPerformanceCounter(&a);
    co_swap(&g_co_game, g_co_godot);
    QueryPerformanceCounter(&b);
    QueryPerformanceFrequency(&f);
    godot_away_ms += 1000.0 * (double)(b.QuadPart - a.QuadPart) / (double)f.QuadPart;
}

static LARGE_INTEGER g_in;              /* when Godot last gave the game its turn */
#define TURN 0.010                      /* seconds of a load in one frame of Godot's */

int godot_breathe(void)
{
    LARGE_INTEGER now, f;
    int rgl_catching(void);
    char here;

    if (!g_inside || rgl_catching() || (void *)&here < g_co_low || (void *)&here >= (void *)((char *)g_co_low + CO_STACK))
        return 0;
    QueryPerformanceCounter(&now);
    QueryPerformanceFrequency(&f);
    if ((double)(now.QuadPart - g_in.QuadPart) / (double)f.QuadPart < TURN)
        return 0;
    godot_yield();
    return 1;
}

/* ------------------------------------------------- what the game tells us */

/* The first screen (godot/choice.gd): while it is up the game loads behind it
 * and waits before its logos (GameCode.c Task_LoadSplashScreen). */
int godot_hold;                         /* 1: the player has not chosen yet */
int godot_booted;                       /* 0 loading; 1 ready, at the logos; 2 past them */

static int g_made;

void godot_pictures_made(void) { g_made++; }

void godot_picture(uint64_t image, int w, int h)
{
    g_serial = g_made;                  /* with the first one of the pair drawn */
    g_image = image;
    g_iw = w;
    g_ih = h;
}

void godot_window_want(int mode, int w, int h)
{
    g_want = (mode & 15) | (int64_t)(w & 0xffff) << 4 | (int64_t)(h & 0xffff) << 20;
}

/* ------------------------------------------------- the player's own tables
 *
 * The library is compiled with its data tables empty (godot/tables.js); they
 * are read here from the iOS binary the first screen took out of the .ipa. */
static uint32_t le(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
static uint32_t be(const uint8_t *p) { return (uint32_t)p[0] << 24 | p[1] << 16 | p[2] << 8 | p[3]; }

static uint8_t *g_ios;                  /* the file, and the part that is 1.2.59 */
static size_t   g_ios_n, g_ios_at;

/* its load commands: 1 when it is the build wanted; `crypt` its cryptid */
static int ios_part(size_t at, int *crypt)
{
    size_t o = at + 28;
    uint32_t i, n;
    int right = 0;

    *crypt = 0;
    if (at + 28 > g_ios_n || le(g_ios + at) != 0xfeedfaceu)
        return 0;
    n = le(g_ios + at + 16);
    for (i = 0; i < n && o + 24 <= g_ios_n; i++) {
        uint32_t cmd = le(g_ios + o), size = le(g_ios + o + 4);
        if (cmd == 0x1b) {              /* LC_UUID */
            char hex[33];
            int k;
            for (k = 0; k < 16; k++)
                sprintf(hex + k * 2, "%02x", g_ios[o + 8 + k]);
            right = strcmp(hex, umk3_ios_uuid) == 0;
        } else if (cmd == 0x21)         /* LC_ENCRYPTION_INFO */
            *crypt = (int)le(g_ios + o + 16);
        if (size < 8)
            break;
        o += size;
    }
    return right;
}

static int ios_open(const char *path)
{
    wchar_t w[MAX_PATH];
    FILE *f;
    long n;
    int crypt, i, k;

    free(g_ios);
    g_ios = NULL;
    MultiByteToWideChar(CP_UTF8, 0, path, -1, w, MAX_PATH);
    f = _wfopen(w, L"rb");
    if (!f)
        return 1;
    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    g_ios = n > 28 ? (uint8_t *)malloc((size_t)n) : NULL;
    if (!g_ios || fread(g_ios, 1, (size_t)n, f) != (size_t)n) {
        fclose(f);
        return 1;
    }
    fclose(f);
    g_ios_n = (size_t)n;
    k = be(g_ios) == 0xcafebabeu ? (int)be(g_ios + 4) : 0;      /* several CPUs' */
    for (i = 0; i < (k ? k : 1); i++) {
        if (k && 8 + (size_t)(i + 1) * 20 > g_ios_n)
            break;
        g_ios_at = k ? be(g_ios + 8 + i * 20 + 8) : 0;
        if (ios_part(g_ios_at, &crypt))
            return crypt ? 3 : 0;
    }
    return 2;
}

/* an address of the iOS image in the file, NULL when it is not `n` whole */
static const uint8_t *ios_bytes(uint32_t addr, uint32_t n)
{
    size_t o = g_ios_at + 28;
    uint32_t i, k, cmds = le(g_ios + g_ios_at + 16);

    for (i = 0; i < cmds && o + 56 <= g_ios_n; i++) {
        uint32_t size = le(g_ios + o + 4);
        if (le(g_ios + o) == 1)         /* LC_SEGMENT */
            for (k = 0; k < le(g_ios + o + 48); k++) {
                const uint8_t *s = g_ios + o + 56 + k * 68;
                uint32_t a = le(s + 32), z = le(s + 36);
                if (addr >= a && addr - a < z) {
                    size_t at = g_ios_at + le(s + 40) + (addr - a);
                    return at + n <= g_ios_n ? g_ios + at : NULL;
                }
            }
        if (size < 8)
            break;
        o += size;
    }
    return NULL;
}

static int ios_tables(const char *path)
{
    unsigned i;

    if (ios_open(path) != 0)
        return 0;
    for (i = 0; i < umk3_ios_ncopies; i++) {
        const godot_copy *c = &umk3_ios_copies[i];
        const uint8_t *p = ios_bytes(c->from, c->n);
        if (!p)
            return 0;
        memcpy(c->to, p, c->n);
    }
    free(g_ios);
    g_ios = NULL;
    return 1;
}

/* ----------------------------------------------------------- the methods */

typedef union { int64_t i; char *s; } arg;

static int64_t m_start(const arg *a)
{
    size_t n;

    if (g_started)
        return 0;                       /* once a process: its state is static */
    if ((uint64_t)(uintptr_t)&__ImageBase >> 32) {
        printf("godot: the library was not loaded below 4 GB\n");
        return 0;
    }
    snprintf(g_exe, sizeof g_exe - 20, "%s", a[0].s);
    for (n = 0; g_exe[n]; n++)
        if (g_exe[n] == '/')
            g_exe[n] = '\\';
    while (n && g_exe[n - 1] == '\\')
        g_exe[--n] = 0;
    {
        char bin[MAX_PATH + 16];
        snprintf(bin, sizeof bin, "%s\\UMK3.ios", a[0].s);
        if (!ios_tables(bin)) {
            printf("godot: no usable UMK3.ios in the game folder\n");
            return 0;
        }
    }
    strcat(g_exe, "\\umk3-game64.exe");
    godot_window       = (void *)(intptr_t)a[1].i;
    godot_gpu.instance = (uint64_t)a[2].i;
    godot_gpu.physical = (uint64_t)a[3].i;
    godot_gpu.device   = (uint64_t)a[4].i;
    godot_gpu.queue    = (uint64_t)a[5].i;
    godot_gpu.family   = (uint32_t)a[6].i;
    godot_w = (int)a[7].i;
    godot_h = (int)a[8].i;
    if (!godot_gpu.device || !godot_gpu.queue || !co_make())
        return 0;
    stay_loaded();
    g_started = 1;
    return 1;
}

static int64_t m_check(const arg *a) { return ios_open(a[0].s); }

/* unzip(ipa, app, to, first, step, keep): of the .ipa's files, app/res and
 * app/Info.plist into `to`, every step-th from `first`; keep leaves what is
 * there. Called on several threads. Godot's own ZIPReader looks each name up
 * from the start of the .ipa: a minute for its 5,000 files. Returns the files
 * handled, -1 the .ipa is damaged, -2 a file could not be written. */
uint8_t *umk3_unzip_file(const uint8_t *src, size_t n, size_t *out_len, size_t hint);
static volatile LONG g_unzipped;

static uint32_t le2(const uint8_t *p) { return p[0] | p[1] << 8; }

static int unzip_one(const uint8_t *z, size_t zn, const uint8_t *c, const char *to, int keep)
{
    wchar_t w[1024], *q;
    size_t n = le(c + 20), size = le(c + 24), at = le(c + 42), got = 0;
    const uint8_t *d;
    uint8_t *made = NULL;
    FILE *f;
    int ok;

    if (!MultiByteToWideChar(CP_UTF8, 0, to, -1, w, 1024))
        return -2;
    if (keep && GetFileAttributesW(w) != INVALID_FILE_ATTRIBUTES)
        return 0;
    if (at + 30 > zn || le(z + at) != 0x04034b50u)
        return -1;
    at += 30 + le2(z + at + 26) + le2(z + at + 28);
    if (at > zn || n > zn - at)
        return -1;
    d = z + at;
    if (le2(c + 10) == 8) {
        d = made = umk3_unzip_file(d, n, &got, size);
        if (!made && size)
            return -1;
    } else if (le2(c + 10) == 0)
        got = n;
    if (got != size) {
        free(made);
        return -1;
    }
    for (q = w; *q; q++)
        if (*q == L'/') {
            *q = 0;
            CreateDirectoryW(w, NULL);
            *q = L'/';
        }
    f = _wfopen(w, L"wb");
    ok = f && fwrite(d, 1, size, f) == size;
    if (f && fclose(f) != 0)
        ok = 0;
    free(made);
    return ok ? 0 : -2;
}

static int64_t m_unzipped(const arg *a) { (void)a; return g_unzipped; }

static int64_t m_unzip(const arg *a)
{
    const char *app = a[1].s, *to = a[2].s;
    int64_t first = a[3].i, step = a[4].i, count = 0, r = -1;
    size_t la = strlen(app), zn = 0, o;
    const uint8_t *z = NULL;
    wchar_t w[1024];
    HANDLE f, m = NULL;
    LARGE_INTEGER size;
    uint32_t i, n;

    if (first == 0)
        g_unzipped = 0;
    if (step < 1 || !MultiByteToWideChar(CP_UTF8, 0, a[0].s, -1, w, 1024))
        return -1;
    f = CreateFileW(w, GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, 0, NULL);
    if (f == INVALID_HANDLE_VALUE)
        return -1;
    if (GetFileSizeEx(f, &size) && size.QuadPart > 22) {
        zn = (size_t)size.QuadPart;
        m = CreateFileMappingW(f, NULL, PAGE_READONLY, 0, 0, NULL);
        z = m ? (const uint8_t *)MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0) : NULL;
    }
    if (!z)
        goto out;
    for (o = zn - 22; le(z + o) != 0x06054b50u; o--)    /* the end record */
        if (o == 0 || zn - o > 22 + 65535)
            goto out;
    n = le2(z + o + 10);
    o = le(z + o + 16);
    for (i = 0; i < n; i++) {
        const uint8_t *c = z + o;
        size_t ln, rel;
        char name[512], path[1024];

        if (o + 46 > zn || le(c) != 0x02014b50u)
            goto out;
        ln = le2(c + 28);
        if (o + 46 + ln > zn)
            goto out;
        o += 46 + ln + le2(c + 30) + le2(c + 32);
        if (ln >= sizeof name || ln <= la || memcmp(c + 46, app, la) != 0 || c[46 + ln - 1] == '/')
            continue;
        memcpy(name, c + 46, ln);
        name[ln] = 0;
        rel = la;
        if (strncmp(name + la, "res/", 4) == 0)
            rel = la + 4;
        else if (strcmp(name + la, "Info.plist") != 0)
            continue;
        if (strstr(name + rel, "..") || strpbrk(name + rel, ":\\"))
            continue;
        if (count++ % step != first)
            continue;
        if (snprintf(path, sizeof path, "%s/%s", to, name + rel) >= (int)sizeof path) {
            r = -2;
            goto out;
        }
        r = unzip_one(z, zn, c, path, a[5].i != 0);
        if (r < 0)
            goto out;
        InterlockedIncrement(&g_unzipped);
        r = -1;
    }
    r = count;
out:
    if (z)
        UnmapViewOfFile(z);
    if (m)
        CloseHandle(m);
    CloseHandle(f);
    return r;
}

/* The game's threads (loading, sound, pads) end with the process, as in the
 * exe; Godot unloads the library before that, and they ran on into nothing:
 * a crash after closing, now and then. */
static void stay_loaded(void)
{
    HMODULE h;

    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN | GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS,
                       (LPCWSTR)(uintptr_t)stay_loaded, &h);
}

static int64_t m_tick(const arg *a)
{
    if (!g_started || g_ended)
        return 0;
    if (a[0].i > 0 && a[1].i > 0) {
        godot_w = (int)a[0].i;
        godot_h = (int)a[1].i;
    }
    g_inside = 1;
    QueryPerformanceCounter(&g_in);
    co_swap(&g_co_godot, g_co_game);
    g_inside = 0;
    return !g_ended;
}

static int64_t m_hold(const arg *a)   { godot_hold = a[0].i != 0; return 0; }
static int64_t m_close(const arg *a)  { (void)a; PostMessageW((HWND)godot_window, WM_CLOSE, 0, 0); return 0; }   /* as by its X */
extern int port_choose_version;        /* gamecode_stubs.c: MORE GAMES picked */
static int64_t m_choose(const arg *a)
{
    int w = port_choose_version;

    (void)a;
    port_choose_version = 0;
    return w;
}

/* Godot's own main menu (FrontEnd.c, FE_Task_Main_Menu) */
int godot_menu, godot_menu_go;
int godot_menu_here(void);
int godot_menu_arcade(void);
static int64_t m_menu(const arg *a)
{
    godot_menu = (int)a[0].i;
    return godot_booted == 2 ? godot_menu_here() : 0;
}
static int64_t m_go(const arg *a)     { godot_menu_go = (int)a[0].i; return 0; }
static int64_t m_arcade(const arg *a) { (void)a; return godot_booted ? godot_menu_arcade() : 0; }

/* Godot's own character select (runtime/godot_select.h) */
int  godot_select_get(int k);
void godot_select_set(int k, int v);
int  godot_select_roster(const char *path);
static int64_t m_sel(const arg *a)     { return godot_select_get((int)a[0].i); }
static int64_t m_set_sel(const arg *a) { godot_select_set((int)a[0].i, (int)a[1].i); return 0; }
int  godot_tower_list(const char *path);     /* runtime/godot_tower.h */
static int64_t m_tower(const arg *a)   { return godot_tower_list(a[0].s); }
int  godot_pause_list(const char *path);     /* runtime/godot_pause.h */
static int64_t m_pause(const arg *a)   { return godot_pause_list(a[0].s); }
int  godot_train_list(const char *path);     /* runtime/godot_trainer.h */
static int64_t m_trainer(const arg *a) { return godot_train_list(a[0].s); }
int  godot_photo_list(const char *path);     /* runtime/godot_photo.h */
static int64_t m_photo(const arg *a)   { return godot_photo_list(a[0].s); }
int  vs_rules_list(const char *path);        /* debug_menu.c */
static int64_t m_rules(const arg *a)   { return vs_rules_list(a[0].s); }
void godot_settings_path(const char *path); /* runtime/godot_settings.h */
void godot_settings_take(void);
static int64_t m_settings(const arg *a) { godot_settings_path(a[0].s); return 1; }
static int64_t m_roster(const arg *a)  { return godot_select_roster(a[0].s); }
int  godot_select_tales(const char *path);
static int64_t m_tales(const arg *a)   { return godot_select_tales(a[0].s); }
int  stage_menu_list(const char *path);     /* debug_menu.c */
static int64_t m_stages(const arg *a)  { return stage_menu_list(a[0].s); }

/* one that is no .pvr: a mod's, as the game takes it, else the copy's .PNG */
static int plain_picture(const char *path, LimeImage *out)
{
    char file[1200], stem[128];
    const char *name = path, *p;
    uint8_t *px = NULL;
    int w = 0, h = 0;

    for (p = path; *p; p++)
        if (*p == '/' || *p == '\\')
            name = p + 1;
    p = strrchr(name, '.');
    if (!p)
        return 0;
    snprintf(stem, sizeof stem, "%.*s", (int)(p - name), name);
    if (!mods_find_texture(stem, file, sizeof file) || !lime_png_load(file, &px, &w, &h)) {
        snprintf(file, sizeof file, "%.*s.PNG", (int)(p - path), path);
        if (!lime_png_load(file, &px, &w, &h))
            return 0;
    }
    memset(out, 0, sizeof *out);
    out->rgba = px;
    out->width = w;
    out->height = h;
    return 1;
}

/* A picture of the player's copy, for Godot's own screens (godot/rooftop.gd, tower.gd) */
static int64_t m_picture(const arg *a)
{
    LimeImage im;
    FILE *f;
    size_t n;
    int ok;

    if (!lime_pvr_load(a[0].s, &im) && !plain_picture(a[0].s, &im))
        return 0;
    n = (size_t)im.width * im.height * 4;
    f = fopen(a[1].s, "wb");
    ok = f && fwrite(im.rgba, 1, n, f) == n;
    if (f && fclose(f))
        ok = 0;
    n = (size_t)im.width | (size_t)im.height << 16;
    lime_image_free(&im);
    return ok ? (int64_t)n : 0;
}

/* The first screen's options (godot/choice.gd): 0 the language (0 English,
 * 1 Spanish), 1 the music's volume and 2 the effects', 0..100, 3 the window
 * (0 a window, 1 the whole screen). The game takes
 * them on its own turn (game_main.c, godot_options_take), and keeps them. */
extern int port_music_pct, port_sfx_pct;                        /* lime_menu.c */
const char *port_language(void);                                /* game_main.c */
void port_language_set(const char *code);
void port_volume_apply(void);
void set_menu_save(void);
int  plat_pad_glyph_style(int player, int style);
int  port_hd_look(void);                                        /* mods.c */
void port_hd_look_set(int on);
/* 0 language, 1 music, 2 effects, 3 whole screen, 4 the pad's buttons (0 auto,
 * 1 xbox, 2 ps5, 3 nintendo, 4 ps4, 5 dreamcast), 5 the look, F4's: 1 HD, 0
 * the game's own (-1, no HD models; not kept) */
#define OPTIONS 7
static int g_option[OPTIONS] = { -1, -1, -1, -1, -1, -1, -1 };
/* 6, the resolution: 0 the screen's own, else one of these: what the fights are
 * drawn at, and the window's size when it is one */
static const int k_sizes[][2] = { { 0, 0 }, { 1280, 720 }, { 1600, 900 }, { 1920, 1080 }, { 2560, 1440 }, { 3840, 2160 } };
#define NSIZES (int)(sizeof k_sizes / sizeof k_sizes[0])
static int64_t m_option(const arg *a)
{
    const char *l = port_language();
    int k = (int)a[0].i;

    if (k < 0 || k >= OPTIONS)
        return -1;
    if (g_option[k] >= 0)
        return g_option[k];
    if (k == 3) {
        struct port_gfx g;
        port_gfx_get(&g);
        return g.mode != 0;
    }
    if (k == 6) {
        struct port_gfx g;
        int i;
        port_gfx_get(&g);
        for (i = 0; i < NSIZES; i++)
            if (k_sizes[i][1] == g.rh)
                return i;
        return 0;
    }
    if (k == 4)
        return plat_pad_glyph_style(0, -1);
    if (k == 5)
        return godot_booted ? port_hd_look() : -1;
    return k == 1 ? port_music_pct : k == 2 ? port_sfx_pct
         : !l[0] ? -1 : (l[0] | 32) == 'e' && (l[1] | 32) == 's';
}
static int64_t m_set_option(const arg *a)
{
    if (a[0].i >= 0 && a[0].i < OPTIONS)
        g_option[a[0].i] = (int)a[1].i;
    return 0;
}
void godot_options_take(void)
{
    int k, any = 0;

    if (!godot_booted)                  /* its texts are still being read */
        return;
    godot_settings_take();
    for (k = 0; k < OPTIONS; k++) {
        if (g_option[k] < 0)
            continue;
        if (k == 0)
            port_language_set(g_option[0] ? "ES" : "EN");
        else if (k == 1)
            port_music_pct = g_option[1];
        else if (k == 2)
            port_sfx_pct = g_option[2];
        else if (k == 4)
            plat_pad_glyph_style(0, g_option[4]);
        else if (k == 5) {
            port_hd_look_set(g_option[5]);
            g_option[5] = -1;
            continue;
        } else if (k == 6) {
            struct port_gfx g;
            int i = g_option[6] < NSIZES ? g_option[6] : 0;
            port_gfx_get(&g);
            g.rw = k_sizes[i][0];
            g.rh = k_sizes[i][1];
            if (i) {
                g.w = g.rw;
                g.h = g.rh;
            }
            port_gfx_set(&g, i && g.mode == 0);
        } else {
            struct port_gfx g;
            port_gfx_get(&g);
            g.mode = g_option[3] ? 1 : 0;
            port_gfx_set(&g, 1);
        }
        g_option[k] = -1;
        any = 1;
    }
    if (any) {
        port_volume_apply();
        set_menu_save();
    }
}
static int64_t m_booted(const arg *a) { (void)a; return godot_booted; }
long port_tick_now(void);              /* game_main.c: UMK3_KEYS' clock */
static int64_t m_ticks(const arg *a) { (void)a; return port_tick_now(); }

static int64_t m_image(const arg *a)  { (void)a; return (int64_t)g_image; }
static int64_t m_iw(const arg *a)     { (void)a; return g_iw; }
static int64_t m_ih(const arg *a)     { (void)a; return g_ih; }
static int64_t m_serial(const arg *a) { (void)a; return g_serial; }
static int64_t m_want(const arg *a)
{
    int64_t w = g_want;

    (void)a;
    g_want = -1;
    return w;
}

/* What gives back bytes leaves them here (run, on_call). him: the fighter of the
 * character select as it was drawn (rgl_caught); lend: a texture of his, as
 * its image, width, height and levels, eight bytes each */
static const void *g_bytes;
static long long g_nbytes;

const void *rgl_caught(int k, long long *bytes);
unsigned long long rgl_vk_lend(int i, int *w, int *h, int *levels, int *born);

static int64_t m_him(const arg *a)
{
    g_nbytes = 0;
    g_bytes = rgl_caught((int)a[0].i, &g_nbytes);
    return 0;
}

static int64_t m_lend(const arg *a)
{
    static int64_t out[4];
    int w = 0, h = 0, l = 0, born;

    out[0] = (int64_t)rgl_vk_lend((int)a[0].i, &w, &h, &l, &born);
    out[1] = w;
    out[2] = h;
    out[3] = l;
    g_bytes = out;
    g_nbytes = sizeof out;
    return 0;
}

#define MAXARG 9
static const struct method {
    const char *name;
    int64_t (*fn)(const arg *);
    int nargs, str, ret_bool;           /* str: how many first ones are Strings; ret_bool 2: bytes */
} k_methods[] = {
    { "check", m_check, 1, 1, 0 },
    { "unzip", m_unzip, 6, 3, 0 },
    { "unzipped", m_unzipped, 0, 0, 0 },
    { "start", m_start, 9, 1, 1 },
    { "tick", m_tick, 2, 0, 1 },
    { "image", m_image, 0, 0, 0 },
    { "image_width", m_iw, 0, 0, 0 },
    { "image_height", m_ih, 0, 0, 0 },
    { "image_serial", m_serial, 0, 0, 0 },
    { "window_request", m_want, 0, 0, 0 },
    { "hold", m_hold, 1, 0, 0 },
    { "booted", m_booted, 0, 0, 0 },
    { "ticks", m_ticks, 0, 0, 0 },
    { "close", m_close, 0, 0, 0 },
    { "choose", m_choose, 0, 0, 0 },
    { "menu", m_menu, 1, 0, 0 },
    { "go", m_go, 1, 0, 0 },
    { "arcade", m_arcade, 0, 0, 0 },
    { "sel", m_sel, 1, 0, 0 },
    { "set_sel", m_set_sel, 2, 0, 0 },
    { "roster", m_roster, 1, 1, 0 },
    { "tales", m_tales, 1, 1, 0 },
    { "stages", m_stages, 1, 1, 0 },
    { "tower", m_tower, 1, 1, 0 },
    { "pause", m_pause, 1, 1, 0 },
    { "trainer", m_trainer, 1, 1, 0 },
    { "photo", m_photo, 1, 1, 0 },
    { "rules", m_rules, 1, 1, 0 },
    { "settings", m_settings, 1, 1, 0 },
    { "him", m_him, 1, 0, 2 },
    { "lend", m_lend, 1, 0, 2 },
    { "picture", m_picture, 2, 2, 0 },
    { "option", m_option, 1, 0, 0 },
    { "set_option", m_set_option, 2, 0, 0 },
};
#define NMETHODS (int)(sizeof k_methods / sizeof k_methods[0])

/* -------------------------------------------------------- Godot's side */

static GDExtensionClassLibraryPtr g_lib;
static GDExtensionInterfaceStringNameNewWithLatin1Chars gd_name;
static GDExtensionInterfaceStringNewWithLatin1Chars gd_string;
static GDExtensionInterfaceStringToUtf8Chars gd_utf8;
static GDExtensionInterfaceClassdbConstructObject2 gd_construct;
static GDExtensionInterfaceObjectSetInstance gd_set_instance;
static GDExtensionInterfaceClassdbRegisterExtensionClass4 gd_register;
static GDExtensionInterfaceClassdbRegisterExtensionClassMethod gd_method;
static GDExtensionInterfaceClassdbUnregisterExtensionClass gd_unregister;
static GDExtensionPtrDestructor gd_free_string;
static GDExtensionTypeFromVariantConstructorFunc gd_to_int, gd_to_string;
static GDExtensionVariantFromTypeConstructorFunc gd_from_int, gd_from_bool;
static GDExtensionPtrConstructor gd_new_bytes;
static GDExtensionPtrDestructor gd_free_bytes;
static GDExtensionInterfaceVariantGetPtrBuiltinMethod gd_find;
static GDExtensionPtrBuiltInMethod gd_resize;
static GDExtensionInterfacePackedByteArrayOperatorIndex gd_byte;
static GDExtensionVariantFromTypeConstructorFunc gd_from_bytes;
static void *n_class, *n_parent, *n_empty, *s_empty;
static int g_instance;

static int64_t run(const struct method *m, const GDExtensionConstTypePtr *p)
{
    arg a[MAXARG];
    char text[MAXARG][1024];
    int i;

    for (i = 0; i < m->nargs; i++)
        if (i < m->str) {
            GDExtensionInt n = gd_utf8(p[i], text[i], sizeof text[i] - 1);
            text[i][n < 0 ? 0 : n > 1023 ? 1023 : n] = 0;
            a[i].s = text[i];
        } else
            a[i].i = *(const int64_t *)p[i];
    return m->fn(a);
}

static void bytes_to(GDExtensionTypePtr array)
{
    int64_t n = g_bytes ? g_nbytes : 0, r;
    GDExtensionConstTypePtr q[1];

    q[0] = &n;
    gd_resize(array, q, &r, 1);
    if (n > 0)
        memcpy(gd_byte(array, 0), g_bytes, (size_t)n);
}

static void on_ptrcall(void *ud, GDExtensionClassInstancePtr self,
                       const GDExtensionConstTypePtr *p, GDExtensionTypePtr ret)
{
    const struct method *m = (const struct method *)ud;
    int64_t r = run(m, p);

    (void)self;
    if (m->ret_bool == 2)
        bytes_to(ret);
    else if (m->ret_bool)
        *(GDExtensionBool *)ret = r != 0;
    else
        *(int64_t *)ret = r;
}

static void on_call(void *ud, GDExtensionClassInstancePtr self,
                    const GDExtensionConstVariantPtr *p, GDExtensionInt n,
                    GDExtensionVariantPtr ret, GDExtensionCallError *err)
{
    const struct method *m = (const struct method *)ud;
    int64_t v[MAXARG], r;
    GDExtensionConstTypePtr q[MAXARG];
    int i;

    (void)self;
    if (n != m->nargs) {
        err->error = n < m->nargs ? GDEXTENSION_CALL_ERROR_TOO_FEW_ARGUMENTS
                                  : GDEXTENSION_CALL_ERROR_TOO_MANY_ARGUMENTS;
        err->expected = m->nargs;
        return;
    }
    for (i = 0; i < m->nargs; i++) {
        (i < m->str ? gd_to_string : gd_to_int)(&v[i], (GDExtensionVariantPtr)p[i]);
        q[i] = &v[i];
    }
    r = run(m, q);
    for (i = 0; i < m->str; i++)
        gd_free_string(&v[i]);
    if (m->ret_bool == 2) {
        void *array[2] = { 0, 0 };      /* a PackedByteArray is sixteen bytes */
        gd_new_bytes(array, NULL);
        bytes_to(array);
        gd_from_bytes(ret, array);
        gd_free_bytes(array);
    } else if (m->ret_bool) {
        GDExtensionBool b = r != 0;
        gd_from_bool(ret, &b);
    } else
        gd_from_int(ret, &r);
    err->error = GDEXTENSION_CALL_OK;
}

static GDExtensionObjectPtr on_create(void *ud, GDExtensionBool post)
{
    GDExtensionObjectPtr o = gd_construct(&n_parent);

    (void)ud; (void)post;
    gd_set_instance(o, &n_class, &g_instance);
    return o;
}

static void on_free(void *ud, GDExtensionClassInstancePtr self)
{
    (void)ud; (void)self;
}

static void info(GDExtensionPropertyInfo *p, GDExtensionVariantType t)
{
    memset(p, 0, sizeof *p);
    p->type = t;
    p->name = &n_empty;
    p->class_name = &n_empty;
    p->hint_string = &s_empty;
    p->usage = 6;                       /* PROPERTY_USAGE_DEFAULT */
}

static void on_init(void *ud, GDExtensionInitializationLevel level)
{
    GDExtensionClassCreationInfo4 ci;
    int i, k;

    (void)ud;
    if (level != GDEXTENSION_INITIALIZATION_SCENE)
        return;
    gd_name(&n_class, "UMK3Game", 0);
    gd_name(&n_parent, "RefCounted", 0);
    gd_name(&n_empty, "", 0);
    gd_string(&s_empty, "");
    {
        void *name;
        gd_name(&name, "resize", 0);
        gd_resize = gd_find(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, &name, 848867239);
    }
    memset(&ci, 0, sizeof ci);
    ci.is_exposed = 1;
    ci.create_instance_func = on_create;
    ci.free_instance_func = on_free;
    gd_register(g_lib, &n_class, &n_parent, &ci);
    for (i = 0; i < NMETHODS; i++) {
        const struct method *m = &k_methods[i];
        GDExtensionClassMethodInfo mi;
        GDExtensionPropertyInfo ret, args[MAXARG];
        GDExtensionClassMethodArgumentMetadata meta[MAXARG];
        void *name;

        gd_name(&name, m->name, 0);
        info(&ret, m->ret_bool == 2 ? GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY : m->ret_bool ? GDEXTENSION_VARIANT_TYPE_BOOL : GDEXTENSION_VARIANT_TYPE_INT);
        for (k = 0; k < m->nargs; k++) {
            info(&args[k], k < m->str ? GDEXTENSION_VARIANT_TYPE_STRING : GDEXTENSION_VARIANT_TYPE_INT);
            meta[k] = GDEXTENSION_METHOD_ARGUMENT_METADATA_NONE;
        }
        memset(&mi, 0, sizeof mi);
        mi.name = &name;
        mi.method_userdata = (void *)m;
        mi.call_func = on_call;
        mi.ptrcall_func = on_ptrcall;
        mi.method_flags = GDEXTENSION_METHOD_FLAGS_DEFAULT;
        mi.has_return_value = 1;
        mi.return_value_info = &ret;
        mi.argument_count = (uint32_t)m->nargs;
        mi.arguments_info = args;
        mi.arguments_metadata = meta;
        gd_method(g_lib, &n_class, &mi);
    }
}

static void on_deinit(void *ud, GDExtensionInitializationLevel level)
{
    (void)ud;
    if (level == GDEXTENSION_INITIALIZATION_SCENE)
        gd_unregister(g_lib, &n_class);
}

__declspec(dllexport) GDExtensionBool umk3_godot_init(
    GDExtensionInterfaceGetProcAddress get, GDExtensionClassLibraryPtr lib,
    GDExtensionInitialization *out)
{
#define GET(v, t, n) if (!((v) = (t)(void *)get(n))) return 0
    GDExtensionInterfaceVariantGetPtrDestructor dtor;
    GDExtensionInterfaceGetVariantToTypeConstructor to;
    GDExtensionInterfaceGetVariantFromTypeConstructor from;
    GDExtensionInterfaceVariantGetPtrConstructor make;

    g_lib = lib;
    GET(gd_name, GDExtensionInterfaceStringNameNewWithLatin1Chars, "string_name_new_with_latin1_chars");
    GET(gd_string, GDExtensionInterfaceStringNewWithLatin1Chars, "string_new_with_latin1_chars");
    GET(gd_utf8, GDExtensionInterfaceStringToUtf8Chars, "string_to_utf8_chars");
    GET(gd_construct, GDExtensionInterfaceClassdbConstructObject2, "classdb_construct_object2");
    GET(gd_set_instance, GDExtensionInterfaceObjectSetInstance, "object_set_instance");
    GET(gd_register, GDExtensionInterfaceClassdbRegisterExtensionClass4, "classdb_register_extension_class4");
    GET(gd_method, GDExtensionInterfaceClassdbRegisterExtensionClassMethod, "classdb_register_extension_class_method");
    GET(gd_unregister, GDExtensionInterfaceClassdbUnregisterExtensionClass, "classdb_unregister_extension_class");
    GET(dtor, GDExtensionInterfaceVariantGetPtrDestructor, "variant_get_ptr_destructor");
    GET(to, GDExtensionInterfaceGetVariantToTypeConstructor, "get_variant_to_type_constructor");
    GET(from, GDExtensionInterfaceGetVariantFromTypeConstructor, "get_variant_from_type_constructor");
    GET(make, GDExtensionInterfaceVariantGetPtrConstructor, "variant_get_ptr_constructor");
    GET(gd_find, GDExtensionInterfaceVariantGetPtrBuiltinMethod, "variant_get_ptr_builtin_method");
    GET(gd_byte, GDExtensionInterfacePackedByteArrayOperatorIndex, "packed_byte_array_operator_index");
#undef GET
    gd_new_bytes  = make(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY, 0);
    gd_free_bytes = dtor(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    gd_from_bytes = from(GDEXTENSION_VARIANT_TYPE_PACKED_BYTE_ARRAY);
    gd_free_string = dtor(GDEXTENSION_VARIANT_TYPE_STRING);
    gd_to_int      = to(GDEXTENSION_VARIANT_TYPE_INT);
    gd_to_string   = to(GDEXTENSION_VARIANT_TYPE_STRING);
    gd_from_int    = from(GDEXTENSION_VARIANT_TYPE_INT);
    gd_from_bool   = from(GDEXTENSION_VARIANT_TYPE_BOOL);
    memset(out, 0, sizeof *out);
    out->minimum_initialization_level = GDEXTENSION_INITIALIZATION_SCENE;
    out->initialize = on_init;
    out->deinitialize = on_deinit;
    return 1;
}
