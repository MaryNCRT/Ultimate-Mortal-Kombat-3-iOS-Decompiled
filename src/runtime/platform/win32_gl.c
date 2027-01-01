/*
 * Win32 + WGL backend.
 *
 * Chosen for the vertical slice because it needs nothing installed and because
 * the engine is OpenGL ES 1.1 fixed function -- glMatrixMode, glVertexPointer,
 * glTexEnvf, glDrawElements -- which desktop GL 1.1 provides directly. The 18
 * calls RenderMesh.cpp makes map almost one to one.
 *
 * That is a deliberate shortcut for a slice, not the shipping plan. A release
 * renderer should target a core profile and emulate the fixed-function bits it
 * needs, because compatibility contexts are not guaranteed everywhere. See
 * docs/LIME-ENGINE.md for the full 77-entry-point surface.
 */
#include "platform.h"
#include "gl.h"
#include "ui_alert.h"
#include "../render/rgl.h"
#include "../neural_mod.h"
#ifdef UMK3_GODOT
#include "godot_host.h"
#endif
static int borderless_row(void);        /* below: borderless's extra row */

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static HWND      g_wnd;
static DEVMODEA  g_mode;         /* see plat_fullscreen_exclusive */
static char      g_mode_dev[32]; /* its monitor's device, "" the main one */
static HDC       g_dc;
static HGLRC     g_rc;
static bool      g_quit;
static LARGE_INTEGER g_freq, g_start;
static bool      g_mouse_down;
static int       g_mouse_btn;           /* bit 0 left, 1 right, 2 middle */
static bool      g_focused = true;
static int       g_mouse_x, g_mouse_y;
static int       g_wheel;               /* WHEEL_DELTA units not yet taken */
static unsigned char g_key[256];
/* A key pressed since the game last ticked: a tap shorter than one tick
 * (down and up in the same frame) still reaches the game once. */
static unsigned char g_tap[256];
/* Typed characters, UTF-16 as WM_CHAR gives them, for plat_text_take. */
static wchar_t g_text[64];
static int     g_text_n;

static LRESULT CALLBACK wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_CLOSE:
    case WM_DESTROY:
        g_quit = true;
        return 0;
    case WM_KEYDOWN:
        if (wp < 256) g_key[wp] = g_tap[wp] = 1;
        return 0;
    case WM_CHAR:                       /* typed text: plat_text_take */
        if (g_text_n < (int)(sizeof g_text / sizeof g_text[0]))
            g_text[g_text_n++] = (wchar_t)wp;
        return 0;
    case WM_KEYUP:
        if (wp < 256) g_key[wp] = 0;
        return 0;
    /* The pointer, which the front end reads as a finger. The position comes
     * from the message rather than from GetCursorPos so that it is already in
     * client coordinates, and the capture stops a drag that leaves the window
     * from silently leaving the button down. */
    case WM_LBUTTONDOWN:
        g_mouse_down = true;
        g_mouse_btn |= 1;
        SetCapture(h);
        g_mouse_x = (short)LOWORD(lp);
        g_mouse_y = (short)HIWORD(lp);
        return 0;
    case WM_LBUTTONUP:
        g_mouse_down = false;
        g_mouse_btn &= ~1;
        if (!g_mouse_btn)
            ReleaseCapture();
        return 0;
    /* the right and middle buttons: PHOTO MODE's camera (port) */
    case WM_RBUTTONDOWN:
    case WM_MBUTTONDOWN:
        g_mouse_btn |= msg == WM_RBUTTONDOWN ? 2 : 4;
        SetCapture(h);
        g_mouse_x = (short)LOWORD(lp);
        g_mouse_y = (short)HIWORD(lp);
        return 0;
    case WM_RBUTTONUP:
    case WM_MBUTTONUP:
        g_mouse_btn &= ~(msg == WM_RBUTTONUP ? 2 : 4);
        if (!g_mouse_btn)
            ReleaseCapture();
        return 0;
    case WM_MOUSEMOVE:
        g_mouse_x = (short)LOWORD(lp);
        g_mouse_y = (short)HIWORD(lp);
        return 0;
    case WM_MOUSEWHEEL:                 /* 120 to a notch */
        g_wheel += (short)HIWORD(wp);
        return 0;
    case WM_ACTIVATE:
        /* LOWORD: WA_INACTIVE (0), WA_ACTIVE or WA_CLICKACTIVE */
        g_focused = LOWORD(wp) != WA_INACTIVE;
        if (g_mode.dmSize) {            /* exclusive fullscreen: see g_mode */
            if (!g_focused) {
                ChangeDisplaySettingsExA(g_mode_dev[0] ? g_mode_dev : NULL, NULL, NULL, 0, NULL);
                ShowWindow(h, SW_MINIMIZE);
            } else {
                ChangeDisplaySettingsExA(g_mode_dev[0] ? g_mode_dev : NULL, &g_mode, NULL,
                                         CDS_FULLSCREEN, NULL);
                ShowWindow(h, SW_RESTORE);
                plat_fullscreen();
            }
        }
        if (!g_focused) {               /* no key stays held across a focus loss */
            memset(g_key, 0, sizeof g_key);
            g_mouse_down = false;
            g_mouse_btn = 0;
        }
        return 0;
    case WM_SIZE: {
        int w = LOWORD(lp), h2 = HIWORD(lp);
        if (w > 0 && h2 > 0) glViewport(0, 0, w, h2);
        return 0;
    }
    default:
        return DefWindowProcA(h, msg, wp, lp);
    }
}

/* ------------------------------------------------------------ monitors */

static int  g_monitor;                  /* monitor=: 0 the window's */

struct mon_find { int want, at; HMONITOR found; };

static BOOL CALLBACK mon_enum(HMONITOR m, HDC dc, LPRECT r, LPARAM lp)
{
    struct mon_find *f = (struct mon_find *)lp;

    (void)dc;
    (void)r;
    if (++f->at == f->want)
        f->found = m;
    return TRUE;
}

/* Monitor i (1..n), or NULL. */
static HMONITOR mon_nth(int i)
{
    struct mon_find f = { i, 0, NULL };

    EnumDisplayMonitors(NULL, NULL, mon_enum, (LPARAM)&f);
    return f.found;
}

int plat_monitor_count(void)
{
    struct mon_find f = { -1, 0, NULL };

    EnumDisplayMonitors(NULL, NULL, mon_enum, (LPARAM)&f);
    return f.at;
}

void plat_monitor_name(int i, char *out, int n)
{
    HMONITOR m = mon_nth(i);
    MONITORINFOEXA mi;

    if (n <= 0)
        return;
    mi.cbSize = sizeof mi;
    if (!m || !GetMonitorInfoA(m, (MONITORINFO *)&mi)) {
        snprintf(out, (size_t)n, "%d", i);
        return;
    }
    snprintf(out, (size_t)n, "%d: %ldx%ld%s", i,
             mi.rcMonitor.right - mi.rcMonitor.left,
             mi.rcMonitor.bottom - mi.rcMonitor.top,
             (mi.dwFlags & MONITORINFOF_PRIMARY) ? " *" : "");
}

/* OpenGL cannot pick a GPU: on a laptop with two these ask NVIDIA's and
 * AMD's drivers for the discrete one, as games do (gpu= picks for Vulkan
 * and Direct3D 12, rgl_d3d12.c, rgl_vk.c). */
__declspec(dllexport) unsigned long NvOptimusEnablement = 1;
__declspec(dllexport) int AmdPowerXpressRequestHighPerformance = 1;

void plat_monitor_list(void)
{
    int i, n = plat_monitor_count();
    char name[64];

    for (i = 1; i <= n; i++) {
        plat_monitor_name(i, name, sizeof name);
        printf("%d\t%s\n", i, name);
    }
}

void plat_monitor_select(int i) { g_monitor = i >= 0 ? i : 0; }
int  plat_monitor(void) { return g_monitor; }

/* Where the game goes: the chosen monitor, else the window's (the main
 * one before there is a window). */
static HMONITOR mon_target(void)
{
    HMONITOR m = g_monitor ? mon_nth(g_monitor) : NULL;
    POINT o = { 0, 0 };

    if (m)
        return m;
    return g_wnd ? MonitorFromWindow(g_wnd, MONITOR_DEFAULTTOPRIMARY)
                 : MonitorFromPoint(o, MONITOR_DEFAULTTOPRIMARY);
}

/* Windows 11 slows a process whose window is not in front (EcoQoS, the
 * "efficiency mode"): a fight left in the background, an online one waiting
 * for the other player, a test run -- frames of 300-500 ms with nothing in
 * them, measured 2026-11-05. A game asks not to be. Through GetProcAddress:
 * Windows 7 and 8 have no SetProcessInformation. */
/* UMK3_PROFILE=1 (diagnostic, port): a thread looks at where the game's
 * thread is every millisecond; plat_profile_dump prints a slow frame's ten
 * commonest places as exe offsets (llvm-symbolizer with the .pdb names
 * them), each with the nearest place of the exe on the stack after a <:
 * who called memcpy, who waits. Off unless asked: it stops the thread a moment each time. */
static void plat_profile_dump(int slow);
#define PROF_N 4096
#ifdef UMK3_GODOT
#define PROF_EXE "umk3-godot.dll"     /* the game's code, inside Godot */
#else
#define PROF_EXE NULL
#endif
static volatile LONG g_prof_n;
static DWORD64 g_prof_pc[PROF_N], g_prof_by[PROF_N];
static HANDLE g_prof_main;

static DWORD WINAPI prof_thread(LPVOID a)
{
    /* Sleep(1) is 15 ms and more behind another window */
    HANDLE t = CreateWaitableTimerExW(NULL, NULL, 2 /* HIGH_RESOLUTION */, TIMER_ALL_ACCESS);
    LARGE_INTEGER due;
    DWORD64 base = (DWORD64)(uintptr_t)GetModuleHandleA(PROF_EXE), text = base, end = base;
    IMAGE_NT_HEADERS *nt = (IMAGE_NT_HEADERS *)(uintptr_t)(base + ((IMAGE_DOS_HEADER *)(uintptr_t)base)->e_lfanew);
    text += nt->OptionalHeader.BaseOfCode;
    end = text + nt->OptionalHeader.SizeOfCode;
    (void)a;
    for (;;) {
        CONTEXT c;
        due.QuadPart = -10000;
        if (t && SetWaitableTimer(t, &due, 0, NULL, NULL, FALSE))
            WaitForSingleObject(t, INFINITE);
        else
            Sleep(1);
        if (SuspendThread(g_prof_main) == (DWORD)-1)
            continue;
        memset(&c, 0, sizeof c);
        c.ContextFlags = CONTEXT_CONTROL;
        if (GetThreadContext(g_prof_main, &c)) {
            LONG i = InterlockedIncrement(&g_prof_n) - 1;
            if (i < PROF_N) {
                DWORD64 st[256];
                SIZE_T got = 0;
                int k;
                g_prof_pc[i] = c.Rip;
                g_prof_by[i] = 0;
                ReadProcessMemory(GetCurrentProcess(), (void *)(uintptr_t)c.Rsp, st, sizeof st, &got);
                for (k = 0; k < (int)(got / 8) && !g_prof_by[i]; k++)
                    if (st[k] > text && st[k] < end)
                        g_prof_by[i] = st[k];
            }
        }
        ResumeThread(g_prof_main);
    }
    return 0;
}

static void prof_start(void)
{
    if (!getenv("UMK3_PROFILE"))
        return;
    DuplicateHandle(GetCurrentProcess(), GetCurrentThread(), GetCurrentProcess(),
                    &g_prof_main, 0, FALSE, DUPLICATE_SAME_ACCESS);
    CloseHandle(CreateThread(NULL, 0, prof_thread, NULL, 0, NULL));
    rgl_profile_dump = plat_profile_dump;
}

/* the samples since the last call: printed when `slow`, dropped anyway */
static void plat_profile_dump(int slow)
{
    static DWORD64 pc[PROF_N], by[PROF_N];
    static int cnt[PROF_N];
    LONG n = InterlockedExchange(&g_prof_n, 0), i;
    int m = 0, k, j;
    DWORD64 base = (DWORD64)(uintptr_t)GetModuleHandleA(PROF_EXE);

    if (!g_prof_main || !slow || n <= 0)
        return;
    if (n > PROF_N)
        n = PROF_N;
    for (i = 0; i < n; i++) {
        for (k = 0; k < m && (pc[k] != g_prof_pc[i] || by[k] != g_prof_by[i]); k++)
            ;
        if (k == m) {
            pc[m] = g_prof_pc[i];
            by[m] = g_prof_by[i];
            cnt[m++] = 0;
        }
        cnt[k]++;
    }
    printf("profile: %ld samples:", (long)n);
    for (j = 0; j < 60 && j < m; j++) {
        int b = 0;
        for (k = 1; k < m; k++)
            if (cnt[k] > cnt[b])
                b = k;
        if (cnt[b] <= 0)
            break;
        if (pc[b] >= base && pc[b] < base + 0x10000000)
            printf(" %d@exe+0x%llx", cnt[b], (unsigned long long)(pc[b] - base));
        else {                          /* another module: its name and offset */
            HMODULE mod = NULL;
            char nm[MAX_PATH], *sl;
            if (GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                                   (LPCSTR)(uintptr_t)pc[b], &mod) && GetModuleFileNameA(mod, nm, sizeof nm)) {
                sl = strrchr(nm, '\\');
                printf(" %d@%s+0x%llx", cnt[b], sl ? sl + 1 : nm, (unsigned long long)(pc[b] - (DWORD64)(uintptr_t)mod));
            } else
                printf(" %d@0x%llx", cnt[b], (unsigned long long)pc[b]);
        }
        if (by[b])
            printf("<0x%llx", (unsigned long long)(by[b] - base));
        cnt[b] = 0;
    }
    printf("\n");
}

#ifdef UMK3_GODOT
/* Inside Godot: its window, whose messages pass by here first */
static WNDPROC g_godot_proc;
static int     g_swapped;               /* a swap since the last poll */

static LRESULT CALLBACK godot_wndproc(HWND h, UINT msg, WPARAM wp, LPARAM lp)
{
    switch (msg) {
    case WM_KEYDOWN: case WM_KEYUP: case WM_CHAR:
    case WM_LBUTTONDOWN: case WM_LBUTTONUP: case WM_RBUTTONDOWN: case WM_RBUTTONUP:
    case WM_MBUTTONDOWN: case WM_MBUTTONUP: case WM_MOUSEMOVE: case WM_MOUSEWHEEL:
    case WM_ACTIVATE: case WM_CLOSE:
        wndproc(h, msg, wp, lp);
    }
    return CallWindowProcW(g_godot_proc, h, msg, wp, lp);
}

static bool godot_open(int width, int height)
{
    g_wnd = (HWND)godot_window;
    g_godot_proc = (WNDPROC)SetWindowLongPtrW(g_wnd, GWLP_WNDPROC, (LONG_PTR)godot_wndproc);
    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_start);
    if (!plat_open_borderless)
        godot_window_want(0, width, height);
    rgl_renderer = RGL_VULKAN;          /* on Godot's own device (rgl_vk.c) */
    return rgl_open(g_wnd, godot_w, godot_h) != 0;
}
#endif

static void no_power_throttling(void)
{
    struct { ULONG Version, ControlMask, StateMask; } st = { 1, 1, 0 };   /* EXECUTION_SPEED, off */
    BOOL (WINAPI *set)(HANDLE, int, void *, DWORD) =
        (BOOL (WINAPI *)(HANDLE, int, void *, DWORD))(void *)
        GetProcAddress(GetModuleHandleA("kernel32.dll"), "SetProcessInformation");

    if (set)
        set(GetCurrentProcess(), 4 /* ProcessPowerThrottling */, &st, sizeof st);
}

bool plat_open(const char *title, int width, int height)
{
    HINSTANCE inst = GetModuleHandleA(NULL);

    no_power_throttling();
    prof_start();
#ifdef UMK3_GODOT
    (void)inst; (void)title;
    prof_start();
    return godot_open(width, height);
#endif

    WNDCLASSA wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.style         = CS_OWNDC;
    wc.lpfnWndProc   = wndproc;
    wc.hInstance     = inst;
    wc.hCursor       = LoadCursorA(NULL, IDC_ARROW);
    wc.hIcon         = LoadIconA(inst, MAKEINTRESOURCEA(1));   /* umk3_game.rc */
    wc.lpszClassName = "LimeWindow";
    if (!RegisterClassA(&wc)) return false;

    RECT r = { 0, 0, width, height };
    AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);

    if (plat_open_borderless) {
        /* born borderless and covering the monitor: never shown as a
         * window first (see plat_fullscreen for the extra row) */
        RECT m;
        MONITORINFO mi;

        mi.cbSize = sizeof mi;
        GetMonitorInfoA(mon_target(), &mi);
        m = mi.rcMonitor;
        g_wnd = CreateWindowA("LimeWindow", title, WS_POPUP,
                              m.left, m.top, m.right - m.left,
                              m.bottom - m.top + borderless_row(), NULL, NULL, inst, NULL);
    } else {
        /* centred on the chosen monitor; Windows' own place without one */
        int x = CW_USEDEFAULT, y = CW_USEDEFAULT;
        MONITORINFO mi;

        mi.cbSize = sizeof mi;
        if (g_monitor && GetMonitorInfoA(mon_target(), &mi)) {
            x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - (r.right - r.left)) / 2;
            y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - (r.bottom - r.top)) / 2;
            if (x < mi.rcWork.left) x = mi.rcWork.left;
            if (y < mi.rcWork.top) y = mi.rcWork.top;
        }
        g_wnd = CreateWindowA("LimeWindow", title, WS_OVERLAPPEDWINDOW,
                              x, y, r.right - r.left, r.bottom - r.top,
                              NULL, NULL, inst, NULL);
    }
    if (!g_wnd) return false;

    g_dc = GetDC(g_wnd);

    /* Vulkan or Direct3D 12 (umk3.ini renderer=, render/rgl.h): the window
     * takes their swapchain and has no OpenGL context; one that cannot
     * start leaves rgl_renderer OpenGL and the context is made as always.
     * Port: the DLSS 5 mod's ReShade first, so it hooks the device made
     * next (neural_mod.c; nothing happens without such a mod) */
    neural_mod_load(rgl_dir, rgl_renderer == RGL_D3D12);
    if (rgl_renderer != RGL_OPENGL && rgl_open(g_wnd, width, height)) {
        ShowWindow(g_wnd, SW_SHOW);
        QueryPerformanceFrequency(&g_freq);
        QueryPerformanceCounter(&g_start);
        return true;
    }

    PIXELFORMATDESCRIPTOR pfd;
    ZeroMemory(&pfd, sizeof(pfd));
    pfd.nSize      = sizeof(pfd);
    pfd.nVersion   = 1;
    pfd.dwFlags    = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
    pfd.iPixelType = PFD_TYPE_RGBA;
    pfd.cColorBits = 32;
    pfd.cDepthBits = 24;

    int fmt = ChoosePixelFormat(g_dc, &pfd);
    if (!fmt || !SetPixelFormat(g_dc, fmt, &pfd)) return false;

    g_rc = wglCreateContext(g_dc);
    if (!g_rc || !wglMakeCurrent(g_dc, g_rc)) return false;

    ShowWindow(g_wnd, SW_SHOW);
    glViewport(0, 0, width, height);

    QueryPerformanceFrequency(&g_freq);
    QueryPerformanceCounter(&g_start);
    return true;
}

int plat_open_borderless;

/* Borderless fullscreen is one row taller than the monitor. A window that
 * covers it exactly is promoted by the driver to exclusive fullscreen, and
 * then every Alt+Tab switches modes and the screen flickers; one row more
 * keeps it an ordinary window the desktop composes. Exclusive fullscreen
 * (g_mode set) wants the exact size. */
/* Port: not with DLSS 5 (neural_mod.c) on Direct3D 12 -- its add-on takes
 * a picture taller than the monitor for more than the screen can show and
 * never starts; Direct3D 12's flip model composes an exact-size borderless
 * window without the exclusive mode the row was for. */
static int borderless_row(void)
{
    return neural_dlss5 && rgl_renderer == RGL_D3D12 ? 0 : 1;
}

void plat_fullscreen(void)
{
#ifdef UMK3_GODOT
    godot_window_want(1, 0, 0);
    return;
#endif
    MONITORINFO mi;

    mi.cbSize = sizeof mi;
    if (!GetMonitorInfoA(mon_target(), &mi))
        return;
    SetWindowLongA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
    SetWindowPos(g_wnd, HWND_TOP, mi.rcMonitor.left, mi.rcMonitor.top,
                 mi.rcMonitor.right - mi.rcMonitor.left,
                 mi.rcMonitor.bottom - mi.rcMonitor.top + (g_mode.dmSize ? 0 : borderless_row()),
                 SWP_FRAMECHANGED | SWP_SHOWWINDOW);
}

/* The mode exclusive fullscreen asked for; dmSize 0 while not in it. Given
 * back to Windows when the game loses focus (and the window minimised), and
 * taken again when it comes back. CDS_FULLSCREEN makes the change temporary:
 * Windows restores the desktop's mode if the game exits any way at all. */
void plat_fullscreen_exclusive(void)
{
#ifdef UMK3_GODOT
    godot_window_want(2, 0, 0);
    return;
#endif
    RECT r;
    MONITORINFOEXA mi;

    mi.cbSize = sizeof mi;
    g_mode_dev[0] = 0;
    if (GetMonitorInfoA(mon_target(), (MONITORINFO *)&mi))
        snprintf(g_mode_dev, sizeof g_mode_dev, "%s", mi.szDevice);
    GetClientRect(g_wnd, &r);
    ZeroMemory(&g_mode, sizeof g_mode);
    g_mode.dmSize       = sizeof g_mode;
    g_mode.dmPelsWidth  = (DWORD)(r.right - r.left);
    g_mode.dmPelsHeight = (DWORD)(r.bottom - r.top);
    g_mode.dmFields     = DM_PELSWIDTH | DM_PELSHEIGHT;
    if (ChangeDisplaySettingsExA(g_mode_dev[0] ? g_mode_dev : NULL, &g_mode, NULL,
                                 CDS_FULLSCREEN, NULL) != DISP_CHANGE_SUCCESSFUL) {
        g_mode.dmSize = 0;
        plat_fullscreen();          /* no such mode: borderless instead */
        return;
    }
    plat_fullscreen();              /* now the monitor is the window's size */
}

void plat_display(int mode, int w, int h)
{
#ifdef UMK3_GODOT
    godot_window_want(mode, w, h);
    return;
#endif
    if (g_mode.dmSize) {                /* out of exclusive fullscreen */
        ChangeDisplaySettingsExA(g_mode_dev[0] ? g_mode_dev : NULL, NULL, NULL, 0, NULL);
        g_mode.dmSize = 0;
    }
    if (mode == 1) {
        plat_fullscreen();
        return;
    }
    if (mode == 2) {
        MONITORINFO mi;
        int x = 0, y = 0;

        mi.cbSize = sizeof mi;
        if (GetMonitorInfoA(mon_target(), &mi)) {
            x = mi.rcMonitor.left;
            y = mi.rcMonitor.top;
        }
        SetWindowLongA(g_wnd, GWL_STYLE, WS_POPUP | WS_VISIBLE);
        SetWindowPos(g_wnd, HWND_TOP, x, y, w, h,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
        plat_fullscreen_exclusive();
        return;
    }
    {
        RECT r = { 0, 0, w, h };
        MONITORINFO mi;
        int ww, wh, x, y;

        AdjustWindowRect(&r, WS_OVERLAPPEDWINDOW, FALSE);
        ww = r.right - r.left;
        wh = r.bottom - r.top;
        mi.cbSize = sizeof mi;
        GetMonitorInfoA(mon_target(), &mi);
        x = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - ww) / 2;
        y = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - wh) / 2;
        if (x < mi.rcWork.left) x = mi.rcWork.left;
        if (y < mi.rcWork.top) y = mi.rcWork.top;
        SetWindowLongA(g_wnd, GWL_STYLE, WS_OVERLAPPEDWINDOW | WS_VISIBLE);
        SetWindowPos(g_wnd, HWND_NOTOPMOST, x, y, ww, wh,
                     SWP_FRAMECHANGED | SWP_SHOWWINDOW);
    }
}

void plat_quit(void)
{
    g_quit = true;
}

int plat_text_take(char *out, int n)
{
    wchar_t w[2];
    int k = 1, len;

    if (g_text_n == 0 || n < 5)
        return 0;
    w[0] = g_text[0];
    if (w[0] >= 0xd800 && w[0] < 0xdc00 && g_text_n > 1) {
        w[1] = g_text[1];               /* a surrogate pair */
        k = 2;
    }
    g_text_n -= k;
    memmove(g_text, g_text + k, (size_t)g_text_n * sizeof g_text[0]);
    len = WideCharToMultiByte(CP_UTF8, 0, w, k, out, n - 1, NULL, NULL);
    if (len < 0)
        len = 0;
    out[len] = 0;
    return len;
}

void plat_text_clear(void)
{
    g_text_n = 0;
}

int plat_clipboard_text(char *out, int n)
{
    HANDLE h;
    const wchar_t *w;
    int len = 0;

    if (n <= 0)
        return 0;
    out[0] = 0;
    if (!OpenClipboard(NULL))
        return 0;
    h = GetClipboardData(CF_UNICODETEXT);
    if (h && (w = (const wchar_t *)GlobalLock(h)) != NULL) {
        len = WideCharToMultiByte(CP_UTF8, 0, w, -1, out, n, NULL, NULL);
        len = len > 0 ? len - 1 : 0;
        out[len] = 0;
        GlobalUnlock(h);
    }
    CloseClipboard();
    return len;
}

int plat_clipboard_set(const char *utf8)
{
    int n = MultiByteToWideChar(CP_UTF8, 0, utf8, -1, NULL, 0);
    HGLOBAL h;
    wchar_t *w;

    if (n <= 0 || !OpenClipboard(NULL))
        return 0;
    EmptyClipboard();
    h = GlobalAlloc(GMEM_MOVEABLE, (SIZE_T)n * sizeof(wchar_t));
    if (h && (w = (wchar_t *)GlobalLock(h)) != NULL) {
        MultiByteToWideChar(CP_UTF8, 0, utf8, -1, w, n);
        GlobalUnlock(h);
        if (!SetClipboardData(CF_UNICODETEXT, h))
            GlobalFree(h);
    }
    CloseClipboard();
    return 1;
}

void *plat_gl_proc(const char *name)
{
    PROC p;

    if (rgl_renderer != RGL_OPENGL)
        return rgl_proc(name);
    p = wglGetProcAddress(name);

    /* some drivers answer 1, 2, 3 or -1 for "no" */
    if ((uintptr_t)p <= 3 || (intptr_t)p == -1)
        return NULL;
    return (void *)p;
}

void (*plat_ask_hook)(int begin);

bool plat_poll(void)
{
#ifdef UMK3_GODOT
    /* Godot reads the messages. A loop that polls without a swap (the wait
     * for the next tick) gives Godot its frame here. */
    if (!g_swapped)
        godot_yield();
    g_swapped = 0;
    return !g_quit;
#endif
    MSG msg;
    while (PeekMessageA(&msg, NULL, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    return !g_quit;
}

/* After a crash, before the message box: the desktop's own display mode
 * back (exclusive fullscreen changed it) and the game window out of the
 * way, so the box is not hidden behind a frozen fullscreen frame. */
void plat_crash_restore(void)
{
    if (g_mode.dmSize)
        ChangeDisplaySettingsExA(g_mode_dev[0] ? g_mode_dev : NULL, NULL, NULL, 0, NULL);
    if (g_wnd)
        ShowWindow(g_wnd, SW_HIDE);
}

/* glFinish after the swap: without it the driver may queue two or three
 * frames ahead, and every one of them is input lag. Waiting here keeps the
 * frame the player sees one tick behind the keys at most. */
bool plat_swap(void)
{
    bool ok;

    if (rgl_renderer != RGL_OPENGL) {
        rgl_present();                  /* waits for the frame, as glFinish */
#ifdef UMK3_GODOT
        g_swapped = 1;
        godot_yield();
#endif
        return true;
    }
    {   /* VSYNC (rgl_vsync), when it changes: the driver's own until then */
        static int set = -1;
        if (set != rgl_vsync) {
            typedef BOOL (WINAPI *swap_fn)(int);
            swap_fn f = (swap_fn)plat_gl_proc("wglSwapIntervalEXT");
            set = rgl_vsync;
            if (f)
                f(rgl_vsync ? 1 : 0);
        }
    }
    ok = SwapBuffers(g_dc) != FALSE;

    glFinish();
    return ok;
}

void plat_size(int *width, int *height)
{
#ifdef UMK3_GODOT
    if (width)  *width  = godot_w;
    if (height) *height = godot_h;
    return;
#endif
    RECT r;
    GetClientRect(g_wnd, &r);
    if (width)  *width  = r.right - r.left;
    if (height) *height = r.bottom - r.top;
}

bool plat_focused(void)
{
    return g_focused;
}

double plat_time(void)
{
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return (double)(now.QuadPart - g_start.QuadPart) / (double)g_freq.QuadPart;
}

void plat_close(void)
{
    rgl_close();
#ifdef UMK3_GODOT
    SetWindowLongPtrW(g_wnd, GWLP_WNDPROC, (LONG_PTR)g_godot_proc);
    g_wnd = NULL;                       /* Godot's to close */
    return;
#endif
    if (g_rc) { wglMakeCurrent(NULL, NULL); wglDeleteContext(g_rc); g_rc = NULL; }
    if (g_dc) { ReleaseDC(g_wnd, g_dc); g_dc = NULL; }
    if (g_wnd) { DestroyWindow(g_wnd); g_wnd = NULL; }
}

/* Where the pointer is, and whether it is pressed. The front end has no mouse:
 * it reads a touch position, with -1 for "nothing is down", so the caller maps
 * one onto the other. */
int plat_mouse(int *x, int *y)
{
    if (x) *x = g_mouse_x;
    if (y) *y = g_mouse_y;
    return g_mouse_down ? 1 : 0;
}

int plat_mouse_buttons(void)
{
    return g_mouse_btn;
}

int plat_mouse_wheel(void)
{
    int n = g_wheel / 120;

    g_wheel -= n * 120;                 /* a touchpad's part notch waits */
    return n;
}


/* ------------------------------------------------------------------- input
 *
 * The keyboard map. Player one is the left hand plus the number row, player
 * two is the numeric keypad -- so two people can share one keyboard, which is
 * the only way to test a fight without two pads.
 *
 * These are the DEFAULTS and they are here, in the backend, rather than in the
 * engine, because the engine has no idea what a key is. It takes ten bits.
 */
static int g_vk[PK_COUNT] = {
    'W', 'S', 'A', 'D',                 /* P1 directions */
    'U', 'I', 'O', 'J', 'K', 'L',       /* P1  HP LP BL HK LK RUN */
    VK_UP, VK_DOWN, VK_LEFT, VK_RIGHT,  /* P2 directions */
    VK_NUMPAD7, VK_NUMPAD8, VK_NUMPAD9, /* P2  HP LP BL */
    VK_NUMPAD4, VK_NUMPAD5, VK_NUMPAD6, /* P2  HK LK RUN */
    VK_F5,                              /* reset the scene */
    VK_F1, VK_RETURN, VK_RIGHT, VK_LEFT, /* the debug selector */
    VK_F3,                              /* leave the scene */
    VK_F2,                              /* enter the test mode */
    VK_F9, VK_F10, VK_F11, VK_F12,      /* fight debug: KO p2/p1, win/lose */
    'P', 'M',                           /* the pause menu, the moves list */
    VK_F6, VK_F7, VK_F8,                /* debug: screen back/next, main menu */
    'H', VK_NUMPAD0,                    /* the special button, P1 / P2 */
    'U', 'O', 'J', 'L',                 /* five buttons: P B K R */
    'Q', 'E',                           /* debug menu: page back / on */
    VK_NUMPAD7, VK_NUMPAD9,             /* P2 five buttons: P B */
    VK_NUMPAD4, VK_NUMPAD6,             /* P2 five buttons: K R */
    VK_ESCAPE,                          /* the settings menu */
    VK_DIVIDE, VK_MULTIPLY, VK_NUMPAD1, /* P2: pause, moves list, accept */
    'R',                                /* the versus rules */
    'T', 'C',                           /* the select screen: OUTFIT, COLOR */
    /* PHOTO MODE (port, photo_mode.c) */
    [PK_PHOTO] = VK_F3,
    [PK_HDVIEW] = VK_F4,
    [PK_PH_NAV_UP] = VK_UP, [PK_PH_NAV_DOWN] = VK_DOWN,
    [PK_PH_NAV_LEFT] = VK_LEFT, [PK_PH_NAV_RIGHT] = VK_RIGHT,
    [PK_PH_RISE] = 'E', [PK_PH_SINK] = 'Q',
    [PK_PH_ROLL_L] = 'Z', [PK_PH_ROLL_R] = 'C',
    [PK_PH_RESET] = 'R', [PK_PH_HIDE] = 'H',
    [PK_PH_SHOT] = VK_SPACE, [PK_PH_TAB] = VK_TAB, [PK_PH_PLAY] = 'F',
    /* TAG TEAM: change fighter, assist; player two's on the keypad */
    [PK_TAG] = 'Y', [PK_ASSIST] = 'G',
    [PK_P2_TAG] = VK_NUMPAD3, [PK_P2_ASSIST] = VK_NUMPAD2,
};

void plat_key_label(int code, char *out, int n)
{
    int vk = (code >= 0 && code < PK_COUNT) ? g_vk[code] : 0;
    LONG lp = (LONG)(MapVirtualKeyA((UINT)vk, MAPVK_VK_TO_VSC) << 16);
    char *p;

    switch (vk) {                       /* the extended keys need bit 24 */
    case VK_UP: case VK_DOWN: case VK_LEFT: case VK_RIGHT:
    case VK_INSERT: case VK_DELETE: case VK_HOME: case VK_END:
    case VK_PRIOR: case VK_NEXT:
        lp |= 1 << 24;
    }
    if (n <= 0)
        return;
    if (!vk || !GetKeyNameTextA(lp, out, n))
        snprintf(out, (size_t)n, "#%d", vk);
    out[n - 1] = 0;
    for (p = out; *p; p++)
        if (*p >= 'a' && *p <= 'z')
            *p = (char)(*p - 32);
}

/* The Vintage keyboard pictures' names (aditional textures/glyphs/kb). */
static const char *key_glyph_file(int vk, char *tmp)
{
    if ((vk >= 'A' && vk <= 'Z') || (vk >= '0' && vk <= '9')) {
        tmp[0] = (char)vk;
        tmp[1] = 0;
        return tmp;
    }
    if (vk >= VK_NUMPAD0 && vk <= VK_NUMPAD9) {
        tmp[0] = (char)('0' + vk - VK_NUMPAD0);
        tmp[1] = 0;
        return tmp;
    }
    if (vk >= VK_F1 && vk <= VK_F12) {
        snprintf(tmp, 8, "F%d", vk - VK_F1 + 1);
        return tmp;
    }
    switch (vk) {
    case VK_UP: return "Up";
    case VK_DOWN: return "Down";
    case VK_LEFT: return "Left";
    case VK_RIGHT: return "Right";
    case VK_RETURN: return "Enter";
    case VK_ESCAPE: return "Esc";
    case VK_SPACE: return "Space";
    case VK_TAB: return "Tab";
    case VK_BACK: return "BackSpace";
    case VK_SHIFT: case VK_LSHIFT: case VK_RSHIFT: return "Shift";
    case VK_CONTROL: case VK_LCONTROL: case VK_RCONTROL: return "Crtl";
    case VK_MENU: case VK_LMENU: case VK_RMENU: return "Alt";
    case VK_CAPITAL: return "CapsLock";
    case VK_DELETE: case VK_DECIMAL: return "Del";
    case VK_INSERT: return "Ins";
    case VK_HOME: return "Home";
    case VK_END: return "End";
    case VK_PRIOR: return "PageUp";
    case VK_NEXT: return "PageDown";
    case VK_OEM_MINUS: case VK_SUBTRACT: return "Minus";
    case VK_OEM_PLUS: case VK_ADD: return "Plus";
    case VK_MULTIPLY: return "Asterisk";
    case VK_OEM_1: return "Semicolon";
    case VK_OEM_2: case VK_DIVIDE: return "Slash";
    case VK_OEM_3: return "Tilde";
    case VK_OEM_4: return "Brackets_L";
    case VK_OEM_6: return "Brackets_R";
    case VK_OEM_7: return "Quotation";
    case VK_SNAPSHOT: return "PrtScrn";
    case VK_NUMLOCK: return "NumLock";
    }
    return NULL;
}

void plat_key_glyph(int code, char *out, int n)
{
    int vk = (code >= 0 && code < PK_COUNT) ? g_vk[code] : 0;
    char tmp[8], name[64];
    const char *f = key_glyph_file(vk, tmp);

    if (n <= 0)
        return;
    if (f) {
        snprintf(name, sizeof name, "kb/T_%s_Key_Vintage", f);
        if (ui_glyph_have(name)) {
            /* the keypad's digits are told from the row's by a NUM */
            snprintf(out, (size_t)n, "%s\001%s\001",
                     vk >= VK_NUMPAD0 && vk <= VK_DIVIDE ? "NUM " : "", name);
            return;
        }
    }
    plat_key_label(code, out, n);
}

void plat_bind_key(int code, int key)
{
    if (code >= 0 && code < PK_COUNT && key > 0 && key < 256)
        g_vk[code] = key;
}

int plat_key_bound(int code)
{
    return code >= 0 && code < PK_COUNT ? g_vk[code] : 0;
}

int plat_key_backspace(void)
{
    return g_key[VK_BACK] ? 1 : 0;
}

int plat_key_any(void)
{
    int vk;

    for (vk = 8; vk < 256; vk++)        /* not the mouse buttons */
        if (g_key[vk])
            return vk;
    return 0;
}

int plat_key(int code)
{
    if (code < 0 || code >= PK_COUNT)
        return 0;
#ifdef UMK3_GODOT
    if (godot_menu > 1)                 /* Godot's main menu is up: the keys are its */
        return 0;
#endif
    return (g_key[g_vk[code]] || g_tap[g_vk[code]]) ? 1 : 0;
}

/* The refresh of the monitor the window is on now. GetDeviceCaps(VREFRESH)
 * on the window's DC gave the main monitor's: moved to a 60 Hz one from a
 * 180 Hz main, each frame stayed up three refreshes, 20 frames a second
 * (Mary). Asked again only when the window changes monitor. */
int plat_refresh_hz(void)
{
#ifdef UMK3_GODOT
    return 0;                           /* Godot paces the frames */
#endif
    static HMONITOR last;
    static int last_hz;
    HMONITOR mon = g_wnd ? MonitorFromWindow(g_wnd, MONITOR_DEFAULTTONEAREST) : NULL;
    int hz = 0;

    if (mon && mon == last)
        return last_hz;
    if (mon) {
        MONITORINFOEXA mi;
        DEVMODEA dm;
        memset(&mi, 0, sizeof mi);
        mi.cbSize = sizeof mi;
        memset(&dm, 0, sizeof dm);
        dm.dmSize = sizeof dm;
        if (GetMonitorInfoA(mon, (MONITORINFO *)&mi)
            && EnumDisplaySettingsA(mi.szDevice, ENUM_CURRENT_SETTINGS, &dm))
            hz = (int)dm.dmDisplayFrequency;
    }
    if (hz <= 1)
        hz = g_dc ? GetDeviceCaps(g_dc, VREFRESH) : 0;
    hz = hz > 1 ? hz : 0;               /* 0 and 1 mean the default */
    last = mon;
    last_hz = hz;
    return hz;
}

void plat_input_used(void)
{
    memset(g_tap, 0, sizeof g_tap);
}

/* Sleep until plat_time() reaches t: a high-resolution waitable timer for
 * all but the last millisecond, then a spin, so the wake-up is on time to
 * a few microseconds. */
#ifndef CREATE_WAITABLE_TIMER_HIGH_RESOLUTION
#define CREATE_WAITABLE_TIMER_HIGH_RESOLUTION 0x00000002
#endif
void plat_wait_until(double t)
{
    static HANDLE timer;
    static int tried;
    double left = t - plat_time();

    if (!tried) {
        tried = 1;
        timer = CreateWaitableTimerExW(NULL, NULL,
                                       CREATE_WAITABLE_TIMER_HIGH_RESOLUTION,
                                       TIMER_ALL_ACCESS);
    }
    if (left > 0.0015 && timer) {
        LARGE_INTEGER due;
        due.QuadPart = -(LONGLONG)((left - 0.001) * 1e7);  /* 100 ns units */
        if (SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE))
            WaitForSingleObject(timer, 100);
    }
    while (plat_time() < t)
        YieldProcessor();
}

/* The gamepad: XInput (loaded at run time) and the WinMM joystick API.
 *
 * XInput covers the Xbox pads and anything a driver shows as one (Steam,
 * DS4Windows). WinMM covers the rest -- PlayStation 4 and 5 pads, the Switch
 * Pro controller, generic USB pads -- each read through the layout its
 * vendor uses (pad_map). Both end up in one PLAT_PAD, the face buttons named
 * by position.
 *
 * Not DirectInput: on some machines its EnumDevices takes 40 seconds (one
 * slow HID device is enough), and finding the pad must never hold the game
 * up. WinMM reads a known pad in microseconds; looking for one -- trying the
 * 16 joystick ids -- runs on a thread of its own, again every two seconds
 * while none is found, so a pad plugged in later is picked up. A missing
 * driver reads as no pad, never as a crash. Port only. */
#include <mmsystem.h>
#include "pad_db.h"

#define XI_A       0x1000
#define XI_B       0x2000
#define XI_X       0x4000
#define XI_Y       0x8000
#define XI_LB      0x0100
#define XI_RB      0x0200
#define XI_BACK    0x0020
#define XI_START   0x0010
#define XI_LTHUMB  0x0040
#define XI_RTHUMB  0x0080
#define XI_DUP     0x0001
#define XI_DDOWN   0x0002
#define XI_DLEFT   0x0004
#define XI_DRIGHT  0x0008

typedef struct { unsigned long packet; unsigned short buttons;
                 unsigned char lt, rt; short lx, ly, rx, ry; } XI_STATE;
typedef unsigned long (__stdcall *XIGET)(unsigned long, XI_STATE *);

static XIGET          g_xiget;
static int            g_pad_tried;
static HANDLE         g_pad_thread;

/* One per player: pad= for player one, p2pad= for player two (port). A
 * pad one player holds -- a WinMM id or an XInput slot -- is never the
 * other's, so "auto" on both gives each its own pad. */
typedef struct {
    char          want[32];
    volatile LONG jid;                  /* the WinMM pad in use, or -1 */
    unsigned      vidpid;               /* its vendor | product << 16 */
    char          name[64];
    volatile LONG xi;                   /* the XInput slot last read, or -1 */
    LONG          capid;                /* the WinMM pad `rng` is for, or -1 */
    UINT          rng[6][2];            /* X Y Z R U V: each axis' min, max */
    unsigned char live[6];              /* axis seen at its middle since opened */
    unsigned char pov_live;             /* the hat seen centred since opened */
    DWORD         last_raw[7];          /* UMK3_LOG_PAD: X Y Z R U V POV */
    unsigned      map_vp;               /* the pad `map` was looked up for */
    int           has_map;              /* gamecontrollerdb.txt has its line */
    PDB_MAP       map;
    unsigned char low[6];               /* axis seen in its lower quarter */
} PAD_SLOT;

static PAD_SLOT g_slot[2] = {
    { "auto", -1, 0, "", -1, -1, { { 0 } }, { 0 }, 0, { 0 }, 0, 0, { { { 0 } } }, { 0 } },
    { "auto", -1, 0, "", -1, -1, { { 0 } }, { 0 }, 0, { 0 }, 0, 0, { { { 0 } } }, { 0 } },
};

/* The pad's line in gamecontrollerdb.txt (pad_db.h), looked up once a pad:
 * the files are read the first time, from the game's folder. */
static void pad_lookup(PAD_SLOT *ps)
{
    if (ps->map_vp == ps->vidpid)
        return;
    ps->map_vp = ps->vidpid;
    if (!pdb_text) {
        char dir[MAX_PATH + 2];
        DWORD n = GetModuleFileNameA(NULL, dir, MAX_PATH);
        char *slash = n > 0 && n < MAX_PATH ? strrchr(dir, '\\') : NULL;
        if (slash)
            slash[1] = 0;
        else
            dir[0] = 0;
        pdb_load(dir);
    }
    memset(ps->low, 0, sizeof ps->low);
    ps->has_map = pdb_find("Windows", ps->vidpid & 0xffff, ps->vidpid >> 16, &ps->map);
    if (ps->has_map)
        printf("pad: %04x:%04x laid out as \"%s\" (gamecontrollerdb.txt)\n",
               ps->vidpid & 0xffff, ps->vidpid >> 16, ps->map.name);
    else
        printf("pad: %04x:%04x not in gamecontrollerdb.txt, the vendor's layout\n",
               ps->vidpid & 0xffff, ps->vidpid >> 16);
}

/* An axis to 0..65535 by the range the pad gives for it (JOYCAPS): WinMM
 * returns each pad's own numbers. An axis with no range is the middle. */
static DWORD axis_norm(const PAD_SLOT *ps, int a, DWORD v)
{
    UINT lo = ps->rng[a][0], hi = ps->rng[a][1];

    if (hi <= lo)
        return 32767;
    if (v <= lo)
        return 0;
    if (v >= hi)
        return 65535;
    return (DWORD)(((unsigned long long)(v - lo) * 65535u) / (hi - lo));
}

/* the axes' ranges of WinMM pad `id`, once a pad */
static void pad_ranges(PAD_SLOT *ps, LONG id)
{
    JOYCAPSA c;

    if (ps->capid == id)
        return;
    memset(ps->rng, 0, sizeof ps->rng);
    memset(ps->live, 0, sizeof ps->live);
    ps->pov_live = 0;
    memset(ps->last_raw, 0xff, sizeof ps->last_raw);
    if (joyGetDevCapsA((UINT)id, &c, sizeof c) == JOYERR_NOERROR) {
        /* issue #222: what the pad says it is, in the log, once -- with
         * its resting values (pad_winmm), the layout a report needs */
        printf("pad: WinMM %u \"%s\" %04x:%04x, %u axes, %u buttons, pov %s; "
               "X %u..%u Y %u..%u Z %u..%u R %u..%u U %u..%u V %u..%u\n",
               (unsigned)id, ps->name, (unsigned)c.wMid, (unsigned)c.wPid,
               (unsigned)c.wNumAxes, (unsigned)c.wNumButtons,
               (c.wCaps & JOYCAPS_HASPOV) ? "yes" : "no",
               (unsigned)c.wXmin, (unsigned)c.wXmax, (unsigned)c.wYmin,
               (unsigned)c.wYmax, (unsigned)c.wZmin, (unsigned)c.wZmax,
               (unsigned)c.wRmin, (unsigned)c.wRmax, (unsigned)c.wUmin,
               (unsigned)c.wUmax, (unsigned)c.wVmin, (unsigned)c.wVmax);
        ps->rng[0][0] = c.wXmin; ps->rng[0][1] = c.wXmax;
        ps->rng[1][0] = c.wYmin; ps->rng[1][1] = c.wYmax;
        if (c.wCaps & JOYCAPS_HASZ) { ps->rng[2][0] = c.wZmin; ps->rng[2][1] = c.wZmax; }
        if (c.wCaps & JOYCAPS_HASR) { ps->rng[3][0] = c.wRmin; ps->rng[3][1] = c.wRmax; }
        if (c.wCaps & JOYCAPS_HASU) { ps->rng[4][0] = c.wUmin; ps->rng[4][1] = c.wUmax; }
        if (c.wCaps & JOYCAPS_HASV) { ps->rng[5][0] = c.wVmin; ps->rng[5][1] = c.wVmax; }
        if (c.wNumAxes < 2)             /* no stick: the pad's cross alone */
            ps->rng[0][1] = ps->rng[1][1] = 0;
    }
    ps->capid = id;
}

static unsigned want_vidpid(const PAD_SLOT *ps)
{
    unsigned v, p;

    if (sscanf(ps->want, "%x:%x", &v, &p) == 2)
        return (v & 0xffff) | (p & 0xffff) << 16;
    return 0;
}

/* The name Windows gives a pad (Game Controllers in the control panel):
 * OEMName under the joystick OEM key for its VID/PID; the driver's generic
 * name when there is none. */
static void pad_name(unsigned vp, const char *fallback, char *out, int n)
{
    char key[160];
    DWORD size = (DWORD)n, type;
    HKEY h;
    int i;

    snprintf(key, sizeof key, "System\\CurrentControlSet\\Control\\"
             "MediaProperties\\PrivateProperties\\Joystick\\OEM\\"
             "VID_%04X&PID_%04X", vp & 0xffff, vp >> 16);
    for (i = 0; i < 2; i++) {
        if (RegOpenKeyExA(i ? HKEY_LOCAL_MACHINE : HKEY_CURRENT_USER, key, 0,
                          KEY_READ, &h) == ERROR_SUCCESS) {
            size = (DWORD)n;
            if (RegQueryValueExA(h, "OEMName", NULL, &type, (BYTE *)out,
                                 &size) == ERROR_SUCCESS && type == REG_SZ
                && size > 1) {
                out[n - 1] = 0;
                RegCloseKey(h);
                return;
            }
            RegCloseKey(h);
        }
    }
    snprintf(out, (size_t)n, "%s", fallback);
}

/* Joystick id `id`: attached? Its vendor | product << 16 and name. */
/* Steam Input: a pad Steam drives is shown to the game as Steam's own
 * virtual pad (an Xbox one, read here through XInput), and the real one
 * stays visible to WinMM -- the same DualSense taken twice, by both players.
 * Steam names the real ones in SDL_GAMECONTROLLER_IGNORE_DEVICES
 * ("0x054c/0x0ce6,..."), which SDL itself obeys (the Linux build); WinMM
 * obeys it here. */
static int steam_ignores(unsigned vp)
{
    const char *e = getenv("SDL_GAMECONTROLLER_IGNORE_DEVICES");
    unsigned v, p;

    while (e && *e) {
        if (sscanf(e, "%x/%x", &v, &p) == 2 && v == (vp & 0xffff) && p == vp >> 16)
            return 1;
        e = strchr(e, ',');
        if (e)
            e++;
    }
    return 0;
}

static int joy_probe(UINT id, unsigned *vp, char *name, int n)
{
    JOYINFOEX j;
    JOYCAPSA c;

    memset(&j, 0, sizeof j);
    j.dwSize = sizeof j;
    j.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx(id, &j) != JOYERR_NOERROR)
        return 0;
    if (joyGetDevCapsA(id, &c, sizeof c) != JOYERR_NOERROR)
        return 0;
    *vp = (unsigned)c.wMid | (unsigned)c.wPid << 16;
    if (steam_ignores(*vp))
        return 0;                       /* Steam's: its virtual pad is the one */
    if (name)
        pad_name(*vp, c.szPname, name, n);
    return 1;
}

/* The search, off the game's thread: player one first, so with "auto" on
 * both player one gets the first pad found. */
static DWORD WINAPI pad_search(LPVOID arg)
{
    (void)arg;
    for (;;) {
        int s;

        for (s = 0; s < 2; s++) {
            PAD_SLOT *ps = &g_slot[s];
            unsigned want = want_vidpid(ps), vp;
            char name[64];
            UINT id;

            if (ps->jid >= 0 || strcmp(ps->want, "off") == 0
                || strcmp(ps->want, "keyboard") == 0
                || strncmp(ps->want, "xinput", 6) == 0
                || (!want && ps->xi >= 0))      /* auto, on an XInput pad */
                continue;
            for (id = 0; id < 16 && ps->jid < 0; id++) {
                if ((LONG)id == g_slot[1 - s].jid)
                    continue;
                if (!joy_probe(id, &vp, name, sizeof name))
                    continue;
                if (want ? vp != want
                         : (vp & 0xffff) == 0x045e)  /* Xbox: XInput */
                    continue;
                ps->vidpid = vp;
                snprintf(ps->name, sizeof ps->name, "%s", name);
                InterlockedExchange(&ps->jid, (LONG)id);
            }
        }
        Sleep(2000);
    }
    return 0;
}

static void pad_select(PAD_SLOT *ps, const char *which)
{
    snprintf(ps->want, sizeof ps->want, "%s",
             which && *which ? which : "auto");
    InterlockedExchange(&ps->jid, -1);          /* look again */
    InterlockedExchange(&ps->xi, -1);
}

void plat_pad_select(const char *which)  { pad_select(&g_slot[0], which); }
void plat_pad2_select(const char *which) { pad_select(&g_slot[1], which); }

static void pad_load(void)
{
    static const char *xi[] = { "xinput1_4.dll", "xinput1_3.dll",
                                "xinput9_1_0.dll", "xinput1_2.dll" };
    int i;

    g_pad_tried = 1;
    for (i = 0; i < 4 && !g_xiget; i++) {
        HMODULE m = LoadLibraryA(xi[i]);
        if (m)
            g_xiget = (XIGET)(void *)GetProcAddress(m, "XInputGetState");
    }
}

/* Which WinMM button is which, by vendor. Index = PB_*, value = the button
 * number (bit of dwButtons), -1 none. The triggers are buttons on all
 * three. */
static const signed char g_map_sony[PB_COUNT] =      /* PS4 / PS5 */
    { 1, 2, 0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
static const signed char g_map_nintendo[PB_COUNT] =  /* Switch Pro */
    { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
static const signed char g_map_generic[PB_COUNT] =   /* most USB pads */
    { 1, 2, 0, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12 };
/* 8BitDo (vendor 0x2dc8) in D-input mode: B A Y X at 1 0 4 3, buttons 2 and
 * 5 unused, then L1 R1 L2 R2 SELECT START HOME L3 R3 from 6 (the layout
 * 8BitDo's pads report there; not tried on one here) */
static const signed char g_map_8bitdo[PB_COUNT] =
    { 1, 0, 4, 3, 6, 7, 8, 9, 10, 11, 13, 14, 12 };

static int pad_winmm(PAD_SLOT *ps, PLAT_PAD *out)
{
    JOYINFOEX j;
    const signed char *map;
    LONG id = ps->jid;
    DWORD pov;
    int i;

    if (!g_pad_thread)
        g_pad_thread = CreateThread(NULL, 0, pad_search, NULL, 0, NULL);
    if (id < 0)
        return 0;
    memset(&j, 0, sizeof j);
    j.dwSize = sizeof j;
    j.dwFlags = JOY_RETURNALL;
    if (joyGetPosEx((UINT)id, &j) != JOYERR_NOERROR) {
        InterlockedCompareExchange(&ps->jid, -1, id);  /* unplugged */
        return 0;
    }
    switch (ps->vidpid & 0xffff) {
    case 0x054c: map = g_map_sony; break;
    case 0x057e: map = g_map_nintendo; break;
    case 0x2dc8: map = g_map_8bitdo; break;
    default:     map = g_map_generic; break;
    }
    pad_ranges(ps, id);
    {
        /* Issue #222 (8BitDo Ultimate 2: walking back and jumping by
         * itself, in the menus too, untouched): an axis or the hat that
         * rests away from its middle -- a trigger, an axis the driver
         * maps differently, one that never centres -- read as a
         * direction held for good. An axis counts only once it has been
         * seen near its middle since the pad was opened, the hat once it
         * has been seen centred: a real stick or cross starts there, so
         * nothing changes for a pad that works; one resting at an end is
         * left out instead of walking the fighter. */
        DWORD raw[7];
        int a;

        raw[0] = j.dwXpos; raw[1] = j.dwYpos; raw[2] = j.dwZpos;
        raw[3] = j.dwRpos; raw[4] = j.dwUpos; raw[5] = j.dwVpos;
        raw[6] = j.dwPOV;
        for (a = 0; a < 6; a++) {
            DWORD n = axis_norm(ps, a, raw[a]);
            if (!ps->live[a] && n > 22767 && n < 42767) {
                ps->live[a] = 1;
                printf("pad: axis %c centred (%lu), counted\n", "XYZRUV"[a],
                       (unsigned long)raw[a]);
            }
        }
        if (!ps->pov_live && raw[6] > 35900) {
            ps->pov_live = 1;
            printf("pad: hat centred, counted\n");
        }
        if (ps->last_raw[0] == 0xffffffffu)     /* the first read: at rest */
            printf("pad: at rest X %lu Y %lu Z %lu R %lu U %lu V %lu "
                   "pov %lu buttons %08lx\n",
                   (unsigned long)raw[0], (unsigned long)raw[1],
                   (unsigned long)raw[2], (unsigned long)raw[3],
                   (unsigned long)raw[4], (unsigned long)raw[5],
                   (unsigned long)raw[6], (unsigned long)j.dwButtons);
        if (getenv("UMK3_LOG_PAD") && memcmp(raw, ps->last_raw, sizeof raw))
            printf("pad raw: X %lu Y %lu Z %lu R %lu U %lu V %lu pov %lu "
                   "buttons %08lx\n", (unsigned long)raw[0],
                   (unsigned long)raw[1], (unsigned long)raw[2],
                   (unsigned long)raw[3], (unsigned long)raw[4],
                   (unsigned long)raw[5], (unsigned long)raw[6],
                   (unsigned long)j.dwButtons);
        memcpy(ps->last_raw, raw, sizeof raw);
    }
    pad_lookup(ps);
    if (ps->has_map) {
        /* the layout from gamecontrollerdb.txt: SDL's DirectInput axes
         * a0..a5 are X Y Z Rx Ry Rz, which WinMM gives as X Y Z U V R */
        static const int ax[6] = { 0, 1, 2, 4, 5, 3 };
        DWORD n6[6];
        int a;

        n6[0] = axis_norm(ps, 0, j.dwXpos); n6[1] = axis_norm(ps, 1, j.dwYpos);
        n6[2] = axis_norm(ps, 2, j.dwZpos); n6[3] = axis_norm(ps, 3, j.dwRpos);
        n6[4] = axis_norm(ps, 4, j.dwUpos); n6[5] = axis_norm(ps, 5, j.dwVpos);
        for (a = 0; a < 6; a++)
            if (n6[a] < 16384)
                ps->low[a] = 1;
        for (i = 0; i < PB_COUNT + 4; i++) {
            const PDB_SRC *src = i < PB_COUNT ? &ps->map.b[i]
                               : i == PB_COUNT ? &ps->map.up : i == PB_COUNT + 1 ? &ps->map.down
                               : i == PB_COUNT + 2 ? &ps->map.left : &ps->map.right;
            int on = 0;

            if (src->kind == PDB_BUTTON && src->idx >= 0 && src->idx < 32)
                on = (j.dwButtons >> src->idx) & 1;
            else if (src->kind == PDB_HAT && src->idx == 0 && j.dwPOV <= 35900 && ps->pov_live) {
                DWORD p = j.dwPOV;
                unsigned h = (p >= 31500 || p <= 4500 ? 1u : 0u) | (p >= 4500 && p <= 13500 ? 2u : 0u)
                           | (p >= 13500 && p <= 22500 ? 4u : 0u) | (p >= 22500 && p <= 31500 ? 8u : 0u);
                on = (h & src->hat) != 0;
            } else if (src->kind == PDB_AXIS && src->idx >= 0 && src->idx < 6) {
                int w = ax[src->idx];
                /* a Sony pad (DualShock 4, DualSense) through WinMM gives
                 * its triggers as U = R2 and V = L2, the other way round
                 * from Rx / Ry: L2 was read as R2 and R2 as L2 (Mary, a
                 * DualSense, 054c:0ce6) */
                if ((ps->vidpid & 0xffff) == 0x054c && (w == 4 || w == 5))
                    w = 9 - w;
                DWORD v = src->inv ? 65535 - n6[w] : n6[w];
                /* a trigger: pressed past three quarters, once it has been
                 * seen let go (low), so one resting at its end is not held */
                on = src->half > 0 ? v > 45535 && ps->live[w]
                   : src->half < 0 ? v < 20000 && ps->live[w]
                   : v > 49151 && (ps->low[w] || ps->live[w]);
            }
            if (!on)
                continue;
            if (i < PB_COUNT)
                out->buttons |= 1u << i;
            else if (i == PB_COUNT)     out->up = 1;
            else if (i == PB_COUNT + 1) out->down = 1;
            else if (i == PB_COUNT + 2) out->left = 1;
            else                        out->right = 1;
        }
    } else {
        for (i = 0; i < PB_COUNT; i++)
            if (map[i] >= 0 && (j.dwButtons & (1u << map[i])))
                out->buttons |= 1u << i;
    }
    pov = j.dwPOV;                              /* hundredths of a degree */
    if (pov <= 35900 && ps->pov_live) {
        if (pov >= 31500 || pov <= 4500)  out->up = 1;
        if (pov >= 4500 && pov <= 13500)  out->right = 1;
        if (pov >= 13500 && pov <= 22500) out->down = 1;
        if (pov >= 22500 && pov <= 31500) out->left = 1;
    }
    /* the stick, brought to 0..65535 (axis_norm): a direction past a
     * third of the way out */
    {
        DWORD x = axis_norm(ps, 0, j.dwXpos), y = axis_norm(ps, 1, j.dwYpos);

        /* as they are, too (port: PHOTO MODE); up is positive */
        if (ps->live[0]) out->ax[0] = ((float)x - 32767.5f) / 32767.5f;
        if (ps->live[1]) out->ax[1] = (32767.5f - (float)y) / 32767.5f;
        if (ps->live[3]) out->ax[3] = (32767.5f - (float)axis_norm(ps, 3, j.dwRpos)) / 32767.5f;
        if (ps->live[1] && y < 20000) out->up = 1;
        if (ps->live[1] && y > 45535) out->down = 1;
        if (ps->live[0] && x < 20000) out->left = 1;
        if (ps->live[0] && x > 45535) out->right = 1;
    }
    if (ps->has_map && ps->map.rx.kind == PDB_AXIS && ps->map.rx.idx >= 0 && ps->map.rx.idx < 6) {
        static const int ax[6] = { 0, 1, 2, 4, 5, 3 };
        int w = ax[ps->map.rx.idx];
        DWORD r = axis_norm(ps, w, w == 0 ? j.dwXpos : w == 1 ? j.dwYpos : w == 2 ? j.dwZpos
                                       : w == 3 ? j.dwRpos : w == 4 ? j.dwUpos : j.dwVpos);
        out->rx = !ps->live[w] ? 0 : r < 12000 ? -1 : r > 53535 ? 1 : 0;
        if (ps->live[w]) out->ax[2] = ((float)r - 32767.5f) / 32767.5f;
    } else {   /* the right stick across: Z on a Sony or 8BitDo pad, U elsewhere */
        int z = (ps->vidpid & 0xffff) == 0x054c || (ps->vidpid & 0xffff) == 0x2dc8;
        DWORD r = z ? axis_norm(ps, 2, j.dwZpos) : axis_norm(ps, 4, j.dwUpos);
        out->rx = !ps->live[z ? 2 : 4] ? 0 : r < 12000 ? -1 : r > 53535 ? 1 : 0;
        if (ps->live[z ? 2 : 4]) out->ax[2] = ((float)r - 32767.5f) / 32767.5f;
    }
    snprintf(out->name, sizeof out->name, "%s", ps->name);
    out->kind = (ps->vidpid & 0xffff) == 0x054c                 /* Sony */
                ? plat_pad_sony_kind(ps->vidpid >> 16)
              : (ps->vidpid & 0xffff) == 0x057e ? 3 : 0;    /* Nintendo */
    return out->connected = 1;
}

/* The first XInput slot attached that the other player is not using. */
static int pad_xinput(PAD_SLOT *ps, PLAT_PAD *out)
{
    XI_STATE s;
    LONG other = g_slot[ps == g_slot ? 1 : 0].xi;
    unsigned long i;
    int one = strncmp(ps->want, "xinput", 6) == 0 && ps->want[6] ? ps->want[6] - '0' : -1;    /* "xinput2": that one (VERSUS) */

    if (!g_xiget)
        return 0;
    for (i = 0; i < 4; i++) {
        memset(&s, 0, sizeof s);
        if ((one < 0 ? (LONG)i != other : (int)i == one) && g_xiget(i, &s) == 0)
            break;
    }
    if (i == 4) {
        InterlockedExchange(&ps->xi, -1);
        return 0;
    }
    InterlockedExchange(&ps->xi, (LONG)i);
    if (s.buttons & XI_A)      out->buttons |= 1u << PB_SOUTH;
    if (s.buttons & XI_B)      out->buttons |= 1u << PB_EAST;
    if (s.buttons & XI_X)      out->buttons |= 1u << PB_WEST;
    if (s.buttons & XI_Y)      out->buttons |= 1u << PB_NORTH;
    if (s.buttons & XI_LB)     out->buttons |= 1u << PB_L1;
    if (s.buttons & XI_RB)     out->buttons |= 1u << PB_R1;
    if (s.lt > 64)             out->buttons |= 1u << PB_L2;
    if (s.rt > 64)             out->buttons |= 1u << PB_R2;
    if (s.buttons & XI_BACK)   out->buttons |= 1u << PB_SELECT;
    if (s.buttons & XI_START)  out->buttons |= 1u << PB_START;
    if (s.buttons & XI_LTHUMB) out->buttons |= 1u << PB_L3;
    if (s.buttons & XI_RTHUMB) out->buttons |= 1u << PB_R3;
    /* The stick counts as a direction past a third of its range, so the pad
     * feels like the arcade's switch rather than like an analogue axis. */
    out->up    = (s.buttons & XI_DUP)    || s.ly >  10000;
    out->down  = (s.buttons & XI_DDOWN)  || s.ly < -10000;
    out->left  = (s.buttons & XI_DLEFT)  || s.lx < -10000;
    out->right = (s.buttons & XI_DRIGHT) || s.lx >  10000;
    out->rx = s.rx < -20000 ? -1 : s.rx > 20000 ? 1 : 0;
    out->ax[0] = s.lx / 32767.0f;       /* the sticks as they are (port: PHOTO MODE) */
    out->ax[1] = s.ly / 32767.0f;
    out->ax[2] = s.rx / 32767.0f;
    out->ax[3] = s.ry / 32767.0f;
    snprintf(out->name, sizeof out->name, "XInput pad %lu", i + 1);
    out->kind = 1;
    return out->connected = 1;
}

static int pad_read(PAD_SLOT *ps, PLAT_PAD *out)
{
    memset(out, 0, sizeof *out);
    if (!g_pad_tried)
        pad_load();
    if (strcmp(ps->want, "off") == 0 || strcmp(ps->want, "keyboard") == 0)
        return 0;
    if (strncmp(ps->want, "xinput", 6) == 0)
        return pad_xinput(ps, out);
    if (want_vidpid(ps))
        return pad_winmm(ps, out);
    if (pad_xinput(ps, out)) {                  /* auto: XInput first */
        LONG id = ps->jid;
        if (id >= 0)                            /* let the other have it */
            InterlockedCompareExchange(&ps->jid, -1, id);
        return 1;
    }
    return pad_winmm(ps, out);
}

/* With Godot's main menu up the pads are its too: still connected, nothing held */
static int pad_mine(int r, PLAT_PAD *out)
{
#ifdef UMK3_GODOT
    if (godot_menu > 1) {
        out->up = out->down = out->left = out->right = 0;
        out->buttons = 0;
    }
#else
    (void)out;
#endif
    return r;
}

int plat_pad_read(PLAT_PAD *out)  { return pad_mine(pad_read(&g_slot[0], out), out); }
int plat_pad2_read(PLAT_PAD *out) { return pad_mine(pad_read(&g_slot[1], out), out); }
#ifdef UMK3_GODOT
int plat_pad_raw(int player, PLAT_PAD *out) { return pad_read(&g_slot[player & 1], out); }  /* the options wait for a button (godot_settings.h) */
#endif

/* --list-pads: every WinMM pad by the name Windows gives it (an Xbox pad
 * listed as "xinput", since that is how the game reads it), then any XInput
 * slot not already named that way. */
void plat_pad_list(void)
{
    XI_STATE s;
    unsigned vp;
    char name[64];
    int xbox = 0;
    UINT id;
    unsigned long i;

    if (!g_pad_tried)
        pad_load();
    for (id = 0; id < 16; id++) {
        if (!joy_probe(id, &vp, name, sizeof name))
            continue;
        if ((vp & 0xffff) == 0x045e) {
            xbox++;
            printf("xinput\t%s\n", name);
        } else {
            printf("%04x:%04x\t%s\n", vp & 0xffff, vp >> 16, name);
        }
    }
    for (i = 0; g_xiget && i < 4; i++)
        if (g_xiget(i, &s) == 0 && xbox-- <= 0)
            printf("xinput\tXInput pad %lu\n", i + 1);
    fflush(stdout);
}

/* The old ten-bit read (runtime/fight_scene.c): the same pad, the layout a
 * six-button fighter gets on a four-button pad. */
int plat_pad(int which)
{
    PLAT_PAD p;
    int bits = 0;

    if (which != 0 || !plat_pad_read(&p))
        return -1;
    if (p.up)    bits |= 1 << 0;
    if (p.down)  bits |= 1 << 1;
    if (p.left)  bits |= 1 << 2;
    if (p.right) bits |= 1 << 3;
    if (p.buttons & (1u << PB_WEST))  bits |= 1 << 4;      /* HP  */
    if (p.buttons & (1u << PB_SOUTH)) bits |= 1 << 5;      /* LP  */
    if (p.buttons & (1u << PB_R1))    bits |= 1 << 6;      /* BL  */
    if (p.buttons & (1u << PB_NORTH)) bits |= 1 << 7;      /* HK  */
    if (p.buttons & (1u << PB_EAST))  bits |= 1 << 8;      /* LK  */
    if (p.buttons & (1u << PB_L1))    bits |= 1 << 9;      /* RUN */
    return bits;
}


/* ------------------------------------------------------------------ alerts
 *
 * The alerts and the menus' boxes are drawn by ui_alert.c, the same on every
 * backend; this one gives them GDI's Arial (the game's accented UTF-16 shows
 * as it is) and the raw keys. */

static HFONT ui_font_make(int px, int bold)
{
    return CreateFontW(-px, 0, 0, 0, bold ? FW_BOLD : FW_NORMAL, 0, 0, 0,
                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                       ANTIALIASED_QUALITY, DEFAULT_PITCH, L"Arial");
}

int ui_font_ok(void) { return 1; }

int ui_font_height(int px, int bold)
{
    HDC dc = CreateCompatibleDC(g_dc);
    HFONT f = ui_font_make(px, bold), of = (HFONT)SelectObject(dc, f);
    TEXTMETRICW tm;

    GetTextMetricsW(dc, &tm);
    SelectObject(dc, of);
    DeleteObject(f);
    DeleteDC(dc);
    return tm.tmHeight;
}

int ui_font_width(const unsigned short *s, int n, int px, int bold)
{
    HDC dc = CreateCompatibleDC(g_dc);
    HFONT f = ui_font_make(px, bold), of = (HFONT)SelectObject(dc, f);
    SIZE sz;

    sz.cx = 0;
    if (n > 0)
        GetTextExtentPoint32W(dc, (const wchar_t *)s, n, &sz);
    SelectObject(dc, of);
    DeleteObject(f);
    DeleteDC(dc);
    return sz.cx;
}

unsigned char *ui_font_line(const unsigned short *s, int n, int px, int bold,
                            int *w, int *h)
{
    HDC dc = CreateCompatibleDC(g_dc);
    HFONT f = ui_font_make(px, bold), of = (HFONT)SelectObject(dc, f);
    BITMAPINFO bi;
    void *bits = NULL;
    HBITMAP bm, ob;
    unsigned char *mask;
    TEXTMETRICW tm;
    SIZE sz;
    int i;

    GetTextMetricsW(dc, &tm);
    sz.cx = 0;
    if (n > 0)
        GetTextExtentPoint32W(dc, (const wchar_t *)s, n, &sz);
    *w = sz.cx > 0 ? sz.cx : 1;
    *h = tm.tmHeight > 0 ? tm.tmHeight : 1;
    memset(&bi, 0, sizeof bi);
    bi.bmiHeader.biSize = sizeof bi.bmiHeader;
    bi.bmiHeader.biWidth = *w;
    bi.bmiHeader.biHeight = -*h;            /* top-down */
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;
    bm = CreateDIBSection(dc, &bi, DIB_RGB_COLORS, &bits, NULL, 0);
    ob = (HBITMAP)SelectObject(dc, bm);
    memset(bits, 0, (size_t)*w * *h * 4);
    SetBkMode(dc, TRANSPARENT);
    SetTextColor(dc, RGB(255, 255, 255));
    if (n > 0)
        TextOutW(dc, 0, 0, (const wchar_t *)s, n);
    GdiFlush();
    mask = (unsigned char *)malloc((size_t)*w * *h);
    for (i = 0; mask && i < *w * *h; i++)
        mask[i] = ((unsigned char *)bits)[i * 4 + 1];
    SelectObject(dc, ob);
    SelectObject(dc, of);
    DeleteObject(bm);
    DeleteObject(f);
    DeleteDC(dc);
    return mask;
}

int ui_key(int k)
{
    switch (k) {
    case UI_K_OK:     return g_key[VK_RETURN] || g_key[VK_SPACE];
    case UI_K_CANCEL: return g_key[VK_ESCAPE];
    case UI_K_LEFT:   return g_key[VK_LEFT];
    case UI_K_RIGHT:  return g_key[VK_RIGHT];
    }
    return 0;
}

int  ui_focused(void)      { return g_focused; }
void ui_sleep_ms(int ms)   { Sleep((DWORD)ms); }

int ui_ask_native(const unsigned short *msg, const unsigned short *ok,
                  const unsigned short *cancel)
{
    (void)ok;
    return MessageBoxW(g_wnd, (const wchar_t *)msg, L"Ultimate Mortal Kombat 3",
                       cancel ? MB_OKCANCEL : MB_OK) == IDCANCEL;
}

void plat_language(char *out, int n)
{
    if (n <= 0)
        return;
    out[0] = 0;
    GetLocaleInfoA(MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT),
                   LOCALE_SISO639LANGNAME, out, n);
}
