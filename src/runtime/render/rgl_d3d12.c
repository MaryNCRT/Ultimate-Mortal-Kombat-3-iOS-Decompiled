/*
 * rgl_d3d12.c -- the Direct3D 12 backend. Port, not in the binary.
 *
 * Draws what rgl_ff.c assembles (see rgl.h), on Windows 10 and later:
 * d3d12.dll and dxgi.dll are loaded at run time, and a machine where they
 * cannot make a device falls back to OpenGL. The same model as rgl_vk.c:
 *
 *   - One frame in flight, waited for after it is presented (OpenGL drew
 *     with glFinish after every swap).
 *   - One command list in the game's order; a texture changed after a draw
 *     that used it this frame, or pixels read back, first runs what is
 *     recorded and waits.
 *   - Targets (the window's back buffer and each framebuffer object) are a
 *     colour texture and a depth buffer; clears are ClearRenderTargetView /
 *     ClearDepthStencilView inside the scissor.
 *   - Pipeline state objects are made when a state is first drawn with and
 *     kept, keyed by rgl_pipe and the target's format, samples and depth.
 *   - Clip space: Direct3D's y runs up as OpenGL's, so only z moves (the
 *     vertex shader), and counter-clockwise triangles are the front faces.
 *   - glBlitFramebuffer: a resolve when the source is multisampled, else a
 *     textured quad drawn with the source as its texture (Direct3D 12 has
 *     no scaled copy).
 *
 * C, through the COM wrappers in mingw-w64's headers (COBJMACROS, with
 * WIDL_C_INLINE_WRAPPERS for the calls that return a structure).
 */
#ifdef _WIN32

#define COBJMACROS
#define WIDL_C_INLINE_WRAPPERS
#define INITGUID
#include <windows.h>
#include <initguid.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "rgl.h"
#include "rgl_shaders_d3d12.h"
#include "../platform/platform.h"

#define NBUF 2
#define SRV_RING 16384
#define RTV_MAX 64

typedef struct {
    ID3D12Resource *res;
    D3D12_RESOURCE_STATES state;
} dx_res;

typedef struct {
    int used, w, h, levels;
    dx_res r;
    unsigned serial;
} dx_tex;

typedef struct {
    int used, w, h, samples, depth;
    dx_res color, dep;
    int rtv, dsv;                       /* slots in the heaps */
} dx_target;

typedef struct { rgl_pipe key; DXGI_FORMAT fmt; int samples, depth; ID3D12PipelineState *p; } dx_pso;
typedef struct { unsigned key; int slot; } dx_samp;

static HMODULE g_d3d, g_dxgi;
static ID3D12Device *g_dev;
static ID3D12CommandQueue *g_queue;
static IDXGISwapChain3 *g_swap;
static IDXGIFactory4 *g_factory;
static ID3D12CommandAllocator *g_alloc;
static ID3D12GraphicsCommandList *g_list;
static ID3D12Fence *g_fence;
static HANDLE g_event;
/* LOW LATENCY (rgl_low_latency, docs/research/INPUT-LATENCY.md): the swap
 * chain is made waitable, so a present can wait until the display has taken
 * the frame before the next one reads the keys. Without it DXGI queues up to
 * three presents and each one is a refresh of input lag the GPU fence does
 * not see. */
#define SWAP_FLAGS DXGI_SWAP_CHAIN_FLAG_FRAME_LATENCY_WAITABLE_OBJECT
static HANDLE g_latency;
static int g_latency_set = -1;          /* the frame latency asked for */
static UINT64 g_fval;
static ID3D12RootSignature *g_root;
static ID3D12DescriptorHeap *g_rtv_heap, *g_dsv_heap, *g_srv_heap, *g_samp_heap;
static UINT g_rtv_inc, g_dsv_inc, g_srv_inc, g_samp_inc;
static int g_rtv_used[RTV_MAX], g_dsv_used[RTV_MAX];
static int g_srv_next;
static char g_adapter[128];

static HWND g_hwnd;
static int g_bw, g_bh;                  /* the back buffers' size */
static dx_res g_back[NBUF];
static int g_back_rtv[NBUF];
static dx_res g_wdepth;
static int g_wdsv;
static UINT g_bi;                       /* this frame's back buffer */
static int g_list_on, g_serial = 1;
static int g_cur;                       /* the current target */
static int g_bound_target = -1;

static ID3D12Resource *g_vbuf;
static ID3D12Resource *g_retired[16];   /* outgrown this frame, still read */
static int g_nretired;
static unsigned char *g_vmap;
static UINT64 g_vsize, g_voff;
static int g_ldirty = 1;                /* DYNAMIC LIGHTS: the block is due again (dx_lights) */

static dx_tex *g_tex;
static int g_ntex;
static dx_target *g_tg;
static int g_ntg;
static dx_pso *g_psos;
static int g_npsos, g_cpsos;
static dx_samp g_samps[64];
static int g_nsamps;
static int g_white;
static int g_shadow;                    /* the target sampled as the shadow map (t1) */
static int g_shadow2;                   /* and the point lights' (t2) */
static int g_screen;                    /* AMBIENT OCCLUSION's screen map (t3) */
static int g_reflect;                   /* RTX REFLECTIONS' mirrored scene (t5) */

/* RTX (rgl.h rgl_rt): the scene's triangles in acceleration structures,
 * two sets, one traced by the draws while the other is built */
typedef struct {
    ID3D12Resource *up, *as, *scratch;  /* vertices and instances; the results; the builds' room */
    UINT64 up_size, as_size, scratch_size;
    unsigned char *up_map;
} rt_set;
static int g_rt;                        /* this run traces (decided as the device opens) */
static int g_tess_wire;                 /* UMK3_TESS_WIRE=1: the patches drawn as wireframe */
static ID3D12Device5 *g_dev5;
static ID3D12GraphicsCommandList4 *g_list4;
static rt_set g_rts[2];
static int g_rt_cur = -1;               /* the set built last, which the draws trace */
static D3D12_GPU_VIRTUAL_ADDRESS g_tlas;
static ID3D12Resource *g_rt_old[8];     /* outgrown, released after the next wait */
static int g_nrt_old;

#define DEPTH_FMT DXGI_FORMAT_D24_UNORM_S8_UINT
#define COLOR_FMT DXGI_FORMAT_R8G8B8A8_UNORM

static int ok(HRESULT h, const char *what)
{
    if (SUCCEEDED(h))
        return 1;
    fprintf(stderr, "d3d12: %s failed (0x%08lx)\n", what, (unsigned long)h);
    return 0;
}

/* ----------------------------------------------------------- descriptors */

static D3D12_CPU_DESCRIPTOR_HANDLE cpu(ID3D12DescriptorHeap *h, UINT inc, int i)
{
    D3D12_CPU_DESCRIPTOR_HANDLE c = ID3D12DescriptorHeap_GetCPUDescriptorHandleForHeapStart(h);
    c.ptr += (SIZE_T)i * inc;
    return c;
}

static D3D12_GPU_DESCRIPTOR_HANDLE gpu(ID3D12DescriptorHeap *h, UINT inc, int i)
{
    D3D12_GPU_DESCRIPTOR_HANDLE g = ID3D12DescriptorHeap_GetGPUDescriptorHandleForHeapStart(h);
    g.ptr += (UINT64)i * inc;
    return g;
}

static int slot(int *used)
{
    int i;
    for (i = 0; i < RTV_MAX; i++)
        if (!used[i]) {
            used[i] = 1;
            return i;
        }
    return -1;
}

static ID3D12DescriptorHeap *heap(D3D12_DESCRIPTOR_HEAP_TYPE t, UINT n, int visible)
{
    D3D12_DESCRIPTOR_HEAP_DESC d;
    ID3D12DescriptorHeap *h = NULL;
    memset(&d, 0, sizeof d);
    d.Type = t;
    d.NumDescriptors = n;
    d.Flags = visible ? D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE : D3D12_DESCRIPTOR_HEAP_FLAG_NONE;
    ok(ID3D12Device_CreateDescriptorHeap(g_dev, &d, &IID_ID3D12DescriptorHeap, (void **)&h), "heap");
    return h;
}

/* ------------------------------------------------------------- resources */

static void to_state(dx_res *r, D3D12_RESOURCE_STATES s)
{
    D3D12_RESOURCE_BARRIER b;
    if (!r->res || r->state == s)
        return;
    memset(&b, 0, sizeof b);
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    b.Transition.pResource = r->res;
    b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    b.Transition.StateBefore = r->state;
    b.Transition.StateAfter = s;
    ID3D12GraphicsCommandList_ResourceBarrier(g_list, 1, &b);
    r->state = s;
}

static int g_ulist_on;                  /* uploads recorded, not yet run (upload) */
static ID3D12CommandAllocator *g_ualloc;
static ID3D12GraphicsCommandList *g_ulist;
static ID3D12Resource **g_ubufs;
static int g_nubufs, g_cubufs;
static UINT64 g_ubytes;
static void upload_submit(void);
static void settle(void);

static void release(dx_res *r)
{
    if (r->res)
        settle();                       /* the presented frame may read it */
    if (r->res && g_ulist_on)           /* a recorded upload may write it */
        upload_submit();
    if (r->res)
        ID3D12Resource_Release(r->res);
    r->res = NULL;
}

static ID3D12Resource *buffer(UINT64 size, D3D12_HEAP_TYPE type)
{
    D3D12_HEAP_PROPERTIES hp;
    D3D12_RESOURCE_DESC d;
    ID3D12Resource *r = NULL;

    memset(&hp, 0, sizeof hp);
    hp.Type = type;
    memset(&d, 0, sizeof d);
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Width = size;
    d.Height = d.DepthOrArraySize = d.MipLevels = 1;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    ok(ID3D12Device_CreateCommittedResource(g_dev, &hp, D3D12_HEAP_FLAG_NONE, &d,
        type == D3D12_HEAP_TYPE_READBACK ? D3D12_RESOURCE_STATE_COPY_DEST : D3D12_RESOURCE_STATE_GENERIC_READ,
        NULL, &IID_ID3D12Resource, (void **)&r), "buffer");
    return r;
}

static int texture2d(dx_res *r, int w, int h, int levels, DXGI_FORMAT fmt, int samples,
                     D3D12_RESOURCE_FLAGS flags, const D3D12_CLEAR_VALUE *cv)
{
    D3D12_HEAP_PROPERTIES hp;
    D3D12_RESOURCE_DESC d;

    memset(&hp, 0, sizeof hp);
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    memset(&d, 0, sizeof d);
    d.Dimension = D3D12_RESOURCE_DIMENSION_TEXTURE2D;
    d.Width = (UINT64)w;
    d.Height = (UINT)h;
    d.DepthOrArraySize = 1;
    d.MipLevels = (UINT16)levels;
    d.Format = fmt;
    d.SampleDesc.Count = samples > 1 ? (UINT)samples : 1;
    d.Flags = flags;
    r->state = cv && fmt == DEPTH_FMT ? D3D12_RESOURCE_STATE_DEPTH_WRITE
             : cv ? D3D12_RESOURCE_STATE_RENDER_TARGET : D3D12_RESOURCE_STATE_COPY_DEST;
    return ok(ID3D12Device_CreateCommittedResource(g_dev, &hp, D3D12_HEAP_FLAG_NONE, &d, r->state, cv,
              &IID_ID3D12Resource, (void **)&r->res), "texture");
}

/* ------------------------------------------------------------- the frame */

static void list_begin(void)
{
    ID3D12DescriptorHeap *hs[2];
    if (g_list_on)
        return;
    settle();                           /* the allocator: the GPU done with it */
    ID3D12CommandAllocator_Reset(g_alloc);
    ID3D12GraphicsCommandList_Reset(g_list, g_alloc, NULL);
    hs[0] = g_srv_heap;
    hs[1] = g_samp_heap;
    ID3D12GraphicsCommandList_SetDescriptorHeaps(g_list, 2, hs);
    ID3D12GraphicsCommandList_SetGraphicsRootSignature(g_list, g_root);
    g_list_on = 1;
    g_bound_target = -1;
}

/* 0.6: the frame presented runs on the GPU while the CPU makes the next
 * one (the game's ticks, the scene's held draws) -- before, each present
 * waited for the GPU, and the CPU's ~6 ms and the GPU's ~11 ms (DLSS 5,
 * antialiasing, RTX) added up past a refresh: a frame shown twice, several
 * times a second (Mary, 2026-11-22). The wait is put off until something
 * reuses what the frame used (settle): the next list, an upload, a
 * release, a read. UMK3_D3D12_SERIAL=1: the old way. */
static UINT64 g_inflight;               /* the presented frame's fence, 0 none */
/* port diagnostic (UMK3_LOG_WAITS): the GPU waits a frame, where and how long */
static double g_dw_ms[4];               /* wait_gpu, settle, flush's run */
static int g_dw_n[4];
static const char *g_dw_last;           /* who called the last flush */
static void settle(void);

static void wait_gpu(void)
{
    double t0 = rgl_now_ms();
    settle();
    g_fval++;
    ID3D12CommandQueue_Signal(g_queue, g_fence, g_fval);
    if (ID3D12Fence_GetCompletedValue(g_fence) < g_fval) {
        ID3D12Fence_SetEventOnCompletion(g_fence, g_fval, g_event);
        WaitForSingleObject(g_event, INFINITE);
    }
    g_dw_ms[0] += rgl_now_ms() - t0;
    g_dw_n[0]++;
}

/* the presented frame done: waited for, and what it used free again */
static void settle(void)
{
    if (!g_inflight)
        return;
    if (ID3D12Fence_GetCompletedValue(g_fence) < g_inflight) {
        double t0 = rgl_now_ms();
        ID3D12Fence_SetEventOnCompletion(g_fence, g_inflight, g_event);
        WaitForSingleObject(g_event, INFINITE);
        g_dw_ms[1] += rgl_now_ms() - t0;
        g_dw_n[1]++;
    }
    g_inflight = 0;
    while (g_nretired > 0)
        ID3D12Resource_Release(g_retired[--g_nretired]);
    while (g_nrt_old > 0)
        ID3D12Resource_Release(g_rt_old[--g_nrt_old]);
    g_srv_next = 0;
    g_voff = 0;
    g_ldirty = 1;
    g_serial++;
}

/* what is recorded, run and waited for */
static void flush(void)
{
    ID3D12CommandList *l;
    upload_submit();                    /* the textures this list draws with */
    if (!g_list_on)
        return;
    ID3D12GraphicsCommandList_Close(g_list);
    l = (ID3D12CommandList *)g_list;
    ID3D12CommandQueue_ExecuteCommandLists(g_queue, 1, &l);
    g_list_on = 0;
    wait_gpu();
    while (g_nretired > 0)              /* the buffers the frame outgrew */
        ID3D12Resource_Release(g_retired[--g_nretired]);
    while (g_nrt_old > 0)
        ID3D12Resource_Release(g_rt_old[--g_nrt_old]);
    g_srv_next = 0;
    g_voff = 0;
    g_ldirty = 1;                       /* the lights' copy is gone with it */
    g_serial++;
}

static void free_window(void)
{
    int i;
    for (i = 0; i < NBUF; i++) {
        release(&g_back[i]);
        if (g_back_rtv[i] >= 0)
            g_rtv_used[g_back_rtv[i]] = 0;
        g_back_rtv[i] = -1;
    }
    release(&g_wdepth);
}

static int make_window(void)
{
    D3D12_CLEAR_VALUE cv;
    D3D12_DEPTH_STENCIL_VIEW_DESC dv;
    int i;

    for (i = 0; i < NBUF; i++) {
        if (!ok(IDXGISwapChain3_GetBuffer(g_swap, (UINT)i, &IID_ID3D12Resource, (void **)&g_back[i].res), "GetBuffer"))
            return 0;
        g_back[i].state = D3D12_RESOURCE_STATE_PRESENT;
        g_back_rtv[i] = slot(g_rtv_used);
        ID3D12Device_CreateRenderTargetView(g_dev, g_back[i].res, NULL, cpu(g_rtv_heap, g_rtv_inc, g_back_rtv[i]));
    }
    memset(&cv, 0, sizeof cv);
    cv.Format = DEPTH_FMT;
    cv.DepthStencil.Depth = 1.0f;
    if (!texture2d(&g_wdepth, g_bw, g_bh, 1, DEPTH_FMT, 1, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, &cv))
        return 0;
    memset(&dv, 0, sizeof dv);
    dv.Format = DEPTH_FMT;
    dv.ViewDimension = D3D12_DSV_DIMENSION_TEXTURE2D;
    if (g_wdsv < 0)
        g_wdsv = slot(g_dsv_used);
    ID3D12Device_CreateDepthStencilView(g_dev, g_wdepth.res, &dv, cpu(g_dsv_heap, g_dsv_inc, g_wdsv));
    return 1;
}

/* The window's buffers follow its size. ResizeBuffers starts the swap chain
 * again at its first buffer, so the index is read again (it was not, and a
 * resize drew into one buffer and presented another); a resize that fails
 * keeps the buffers it had, at their old size, instead of going on with
 * none (Mary: resizing and moving the window a few times closed the game). */
static void check_size(void)
{
    int w = 0, h = 0;
    plat_size(&w, &h);
    if (w <= 0 || h <= 0 || (w == g_bw && h == g_bh))
        return;
    flush();
    wait_gpu();
    free_window();
    if (ok(IDXGISwapChain3_ResizeBuffers(g_swap, NBUF, (UINT)w, (UINT)h, COLOR_FMT, SWAP_FLAGS), "ResizeBuffers")) {
        g_bw = w;
        g_bh = h;
    }
    if (!make_window()) {
        free_window();
        fprintf(stderr, "d3d12: the window's buffers could not be made again at %dx%d\n", g_bw, g_bh);
        g_bw = g_bh = 0;                /* tried again next frame */
    }
    g_bi = IDXGISwapChain3_GetCurrentBackBufferIndex(g_swap);
    g_bound_target = -1;
}

static void frame_begin(void)
{
    if (g_list_on)
        return;
    list_begin();
}

/* -------------------------------------------------------------- binding */

static void tsize(int t, int *w, int *h)
{
    if (t > 0 && t < g_ntg && g_tg[t].used) { *w = g_tg[t].w; *h = g_tg[t].h; }
    else { *w = g_bw; *h = g_bh; }
}

static dx_res *tcolor(int t) { return t > 0 ? &g_tg[t].color : &g_back[g_bi]; }

/* the window has no buffers: a resize that could not make them again */
static int no_window(int t) { return t <= 0 && !g_back[g_bi].res; }

static void bind_target(void)
{
    D3D12_CPU_DESCRIPTOR_HANDLE rtv, dsv;
    int t = g_cur, has_d;

    frame_begin();
    to_state(tcolor(t), D3D12_RESOURCE_STATE_RENDER_TARGET);
    if (t > 0 && g_tg[t].depth)
        to_state(&g_tg[t].dep, D3D12_RESOURCE_STATE_DEPTH_WRITE);
    if (g_bound_target == t)
        return;
    rtv = cpu(g_rtv_heap, g_rtv_inc, t > 0 ? g_tg[t].rtv : g_back_rtv[g_bi]);
    has_d = t > 0 ? g_tg[t].depth : 1;
    dsv = cpu(g_dsv_heap, g_dsv_inc, t > 0 ? g_tg[t].dsv : g_wdsv);
    ID3D12GraphicsCommandList_OMSetRenderTargets(g_list, 1, &rtv, FALSE, has_d ? &dsv : NULL);
    g_bound_target = t;
}

static D3D12_RECT gl_rect(const rgl_rect *r, int tw, int th)
{
    D3D12_RECT o;
    o.left = r->x;
    o.top = th - (r->y + r->h);
    o.right = r->x + r->w;
    o.bottom = th - r->y;
    if (o.left < 0) o.left = 0;
    if (o.top < 0) o.top = 0;
    if (o.right > tw) o.right = tw;
    if (o.bottom > th) o.bottom = th;
    return o;
}

/* ------------------------------------------------------------ open/close */

static int make_root(void)
{
    D3D12_DESCRIPTOR_RANGE rs, rsm, rr, rk;
    D3D12_ROOT_PARAMETER p[7];
    D3D12_STATIC_SAMPLER_DESC sp[2];
    D3D12_ROOT_SIGNATURE_DESC d;
    ID3DBlob *blob = NULL, *err = NULL;
    PFN_D3D12_SERIALIZE_ROOT_SIGNATURE ser =
        (PFN_D3D12_SERIALIZE_ROOT_SIGNATURE)(void *)GetProcAddress(g_d3d, "D3D12SerializeRootSignature");

    if (!ser)
        return 0;
    memset(&rs, 0, sizeof rs);
    rs.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SRV;
    rs.NumDescriptors = 4;              /* t0 the texture, t1 the shadow map, t2 the point lights', t3 the screen map */
    rsm = rs;
    rsm.NumDescriptors = 1;
    rsm.RangeType = D3D12_DESCRIPTOR_RANGE_TYPE_SAMPLER;
    memset(p, 0, sizeof p);
    p[0].ParameterType = D3D12_ROOT_PARAMETER_TYPE_32BIT_CONSTANTS;
    p[0].Constants.Num32BitValues = sizeof(rgl_frag) / 4;
    p[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    p[1].ParameterType = D3D12_ROOT_PARAMETER_TYPE_DESCRIPTOR_TABLE;
    p[1].DescriptorTable.NumDescriptorRanges = 1;
    p[1].DescriptorTable.pDescriptorRanges = &rs;
    p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    p[2] = p[1];
    p[2].DescriptorTable.pDescriptorRanges = &rsm;
    p[3].ParameterType = D3D12_ROOT_PARAMETER_TYPE_CBV;   /* b1 DYNAMIC LIGHTS */
    p[3].Descriptor.ShaderRegister = 1;
    p[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    p[4].ParameterType = D3D12_ROOT_PARAMETER_TYPE_SRV;   /* t4 RTX: the scene to trace */
    p[4].Descriptor.ShaderRegister = 4;
    p[4].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    rr = rs;                            /* t5 RTX REFLECTIONS: the mirrored scene */
    rr.NumDescriptors = 1;
    rr.BaseShaderRegister = 5;
    p[5] = p[1];
    p[5].DescriptorTable.pDescriptorRanges = &rr;
    rk = rs;                            /* t6 t7 ILUMINACION MKX: a part's sheet, the room */
    rk.NumDescriptors = 2;
    rk.BaseShaderRegister = 6;
    p[6] = p[1];
    p[6].DescriptorTable.pDescriptorRanges = &rk;
    if (g_rt) {                         /* RTX DISPLACEMENT: the domain shader reads the
                                         * texture, its sampler and the light block */
        p[1].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        p[2].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
        p[3].ShaderVisibility = D3D12_SHADER_VISIBILITY_ALL;
    }
    /* s1: the shadow map's, texel by texel, clamped */
    memset(sp, 0, sizeof sp);
    sp[0].Filter = D3D12_FILTER_MIN_MAG_MIP_POINT;
    sp[0].AddressU = sp[0].AddressV = sp[0].AddressW = D3D12_TEXTURE_ADDRESS_MODE_CLAMP;
    sp[0].ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    sp[0].MaxLOD = D3D12_FLOAT32_MAX;
    sp[0].ShaderRegister = 1;
    sp[0].ShaderVisibility = D3D12_SHADER_VISIBILITY_PIXEL;
    sp[1] = sp[0];                      /* s2 RTX REFLECTIONS, ILUMINACION MKX: linear, clamped */
    sp[1].Filter = D3D12_FILTER_MIN_MAG_MIP_LINEAR;
    sp[1].ShaderRegister = 2;
    memset(&d, 0, sizeof d);
    if (!g_rt)
        p[4] = p[6];
    d.NumParameters = g_rt ? 7 : 5;
    d.pParameters = p;
    d.NumStaticSamplers = 2;
    d.pStaticSamplers = sp;
    d.Flags = D3D12_ROOT_SIGNATURE_FLAG_ALLOW_INPUT_ASSEMBLER_INPUT_LAYOUT;
    if (!ok(ser(&d, D3D_ROOT_SIGNATURE_VERSION_1, &blob, &err), "SerializeRootSignature"))
        return 0;
    ok(ID3D12Device_CreateRootSignature(g_dev, 0, ID3D10Blob_GetBufferPointer(blob), ID3D10Blob_GetBufferSize(blob),
                                        &IID_ID3D12RootSignature, (void **)&g_root), "CreateRootSignature");
    ID3D10Blob_Release(blob);
    return g_root != NULL;
}

static int dx_tex_new(void);
static void preload(void);
static void lib_close(void);
static void dx_tex_image(int t, int w, int h, int levels, const unsigned char *const *rgba);

static int dx_open(void *window, int width, int height)
{
    PFN_D3D12_CREATE_DEVICE create;
    HRESULT (WINAPI *mkfactory)(UINT, REFIID, void **);
    IDXGIAdapter1 *ad = NULL;
    D3D12_COMMAND_QUEUE_DESC qd;
    DXGI_SWAP_CHAIN_DESC1 sd;
    IDXGISwapChain1 *sc1 = NULL;
    UINT i;

    g_hwnd = (HWND)window;
    g_d3d = LoadLibraryA("d3d12.dll");
    g_dxgi = LoadLibraryA("dxgi.dll");
    if (!g_d3d || !g_dxgi) {
        printf("d3d12: no d3d12.dll / dxgi.dll\n");
        return 0;
    }
    create = (PFN_D3D12_CREATE_DEVICE)(void *)GetProcAddress(g_d3d, "D3D12CreateDevice");
    mkfactory = (HRESULT (WINAPI *)(UINT, REFIID, void **))(void *)GetProcAddress(g_dxgi, "CreateDXGIFactory2");
    if (!create || !mkfactory || !ok(mkfactory(0, &IID_IDXGIFactory4, (void **)&g_factory), "CreateDXGIFactory2"))
        return 0;
    /* The adapter: the one gpu= names, else the most powerful -- the most
     * video memory of its own, so a laptop's discrete card before the
     * integrated one the system lists first (Mary: play on the 5070).
     * Then the others in that order if it makes no device. */
    {
        IDXGIAdapter1 *all[16];
        SIZE_T mem[16];
        int named[16], n = 0, k, best;

        for (i = 0; n < 16 && IDXGIFactory4_EnumAdapters1(g_factory, i, &ad) != DXGI_ERROR_NOT_FOUND; i++) {
            DXGI_ADAPTER_DESC1 d;
            char nm[128];
            IDXGIAdapter1_GetDesc1(ad, &d);
            if (d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE) {
                IDXGIAdapter1_Release(ad);
                continue;
            }
            WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, nm, sizeof nm, NULL, NULL);
            all[n] = ad;
            mem[n] = d.DedicatedVideoMemory;
            named[n] = rgl_gpu_match(nm);
            n++;
        }
        while (!g_dev) {
            best = -1;
            for (k = 0; k < n; k++)
                if (all[k] && (best < 0 || named[k] > named[best]
                               || (named[k] == named[best] && mem[k] > mem[best])))
                    best = k;
            if (best < 0)
                break;
            if (SUCCEEDED(create((IUnknown *)all[best], D3D_FEATURE_LEVEL_11_0, &IID_ID3D12Device, (void **)&g_dev))) {
                DXGI_ADAPTER_DESC1 d;
                IDXGIAdapter1_GetDesc1(all[best], &d);
                WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, g_adapter, sizeof g_adapter, NULL, NULL);
                if (rgl_gpu[0] && _stricmp(rgl_gpu, "auto") != 0 && !named[best])
                    printf("d3d12: no adapter is \"%s\", the most powerful instead\n", rgl_gpu);
            }
            IDXGIAdapter1_Release(all[best]);
            all[best] = NULL;
        }
        for (k = 0; k < n; k++)
            if (all[k])
                IDXGIAdapter1_Release(all[k]);
    }
    if (!g_dev) {
        printf("d3d12: no adapter makes a Direct3D 12 device\n");
        return 0;
    }
    memset(&qd, 0, sizeof qd);
    qd.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
    if (!ok(ID3D12Device_CreateCommandQueue(g_dev, &qd, &IID_ID3D12CommandQueue, (void **)&g_queue), "queue"))
        return 0;

    g_bw = width > 0 ? width : 1;
    g_bh = height > 0 ? height : 1;
    {
        int w = 0, h = 0;
        plat_size(&w, &h);
        if (w > 0 && h > 0) { g_bw = w; g_bh = h; }
    }
    memset(&sd, 0, sizeof sd);
    sd.Width = (UINT)g_bw;
    sd.Height = (UINT)g_bh;
    sd.Format = COLOR_FMT;
    sd.SampleDesc.Count = 1;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.BufferCount = NBUF;
    sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    sd.Flags = SWAP_FLAGS;
    if (!ok(IDXGIFactory4_CreateSwapChainForHwnd(g_factory, (IUnknown *)g_queue, g_hwnd, &sd, NULL, NULL, &sc1),
            "CreateSwapChainForHwnd"))
        return 0;
    IDXGISwapChain1_QueryInterface(sc1, &IID_IDXGISwapChain3, (void **)&g_swap);
    IDXGISwapChain1_Release(sc1);
    g_latency = IDXGISwapChain3_GetFrameLatencyWaitableObject(g_swap);
    g_latency_set = -1;
    IDXGIFactory4_MakeWindowAssociation(g_factory, g_hwnd, DXGI_MWA_NO_ALT_ENTER);

    g_rtv_heap = heap(D3D12_DESCRIPTOR_HEAP_TYPE_RTV, RTV_MAX, 0);
    g_dsv_heap = heap(D3D12_DESCRIPTOR_HEAP_TYPE_DSV, RTV_MAX, 0);
    g_srv_heap = heap(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, SRV_RING, 1);
    g_samp_heap = heap(D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER, 64, 1);
    g_rtv_inc = ID3D12Device_GetDescriptorHandleIncrementSize(g_dev, D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    g_dsv_inc = ID3D12Device_GetDescriptorHandleIncrementSize(g_dev, D3D12_DESCRIPTOR_HEAP_TYPE_DSV);
    g_srv_inc = ID3D12Device_GetDescriptorHandleIncrementSize(g_dev, D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    g_samp_inc = ID3D12Device_GetDescriptorHandleIncrementSize(g_dev, D3D12_DESCRIPTOR_HEAP_TYPE_SAMPLER);
    if (!g_rtv_heap || !g_dsv_heap || !g_srv_heap || !g_samp_heap)
        return 0;
    for (i = 0; i < NBUF; i++)
        g_back_rtv[i] = -1;
    g_wdsv = -1;
    if (!make_window())
        return 0;

    if (!ok(ID3D12Device_CreateCommandAllocator(g_dev, D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                &IID_ID3D12CommandAllocator, (void **)&g_alloc), "allocator")
        || !ok(ID3D12Device_CreateCommandList(g_dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_alloc, NULL,
                                              &IID_ID3D12GraphicsCommandList, (void **)&g_list), "list")
        || !ok(ID3D12Device_CreateFence(g_dev, 0, D3D12_FENCE_FLAG_NONE, &IID_ID3D12Fence, (void **)&g_fence), "fence"))
        return 0;
    ID3D12GraphicsCommandList_Close(g_list);
    g_event = CreateEventA(NULL, FALSE, FALSE, NULL);
    {
        /* RTX (graphics phase 3, docs/research/GRAPHICS-OVERHAUL.md 4.4):
         * inline ray queries need DXR 1.1 -- NVIDIA RTX 20 and later, AMD
         * RDNA 2 and later, Intel Arc. Decided here, for the run: the root
         * signature and every pipeline's shaders depend on it */
        D3D12_FEATURE_DATA_D3D12_OPTIONS5 o5;
        memset(&o5, 0, sizeof o5);
        rgl_rt_tier = 0;
        if (SUCCEEDED(ID3D12Device_CheckFeatureSupport(g_dev, D3D12_FEATURE_D3D12_OPTIONS5, &o5, sizeof o5)))
            rgl_rt_tier = (int)o5.RaytracingTier;
        g_rt = 0;
        if (rgl_rt && rgl_rt_tier >= D3D12_RAYTRACING_TIER_1_1
            && SUCCEEDED(ID3D12Device_QueryInterface(g_dev, &IID_ID3D12Device5, (void **)&g_dev5))
            && SUCCEEDED(ID3D12GraphicsCommandList_QueryInterface(g_list, &IID_ID3D12GraphicsCommandList4,
                                                                 (void **)&g_list4)))
            g_rt = 1;
        rgl_rt_live = g_rt;
    }
    if (!make_root())
        return 0;
    g_vsize = 4u << 20;
    g_vbuf = buffer(g_vsize, D3D12_HEAP_TYPE_UPLOAD);
    if (!g_vbuf || FAILED(ID3D12Resource_Map(g_vbuf, 0, NULL, (void **)&g_vmap)))
        return 0;
    g_bi = IDXGISwapChain3_GetCurrentBackBufferIndex(g_swap);

    rgl_d3d12.max_texture = 16384;
    {
        D3D12_FEATURE_DATA_MULTISAMPLE_QUALITY_LEVELS q;
        int s;
        rgl_d3d12.max_samples = 1;
        for (s = 2; s <= 16; s *= 2) {
            memset(&q, 0, sizeof q);
            q.Format = COLOR_FMT;
            q.SampleCount = (UINT)s;
            if (SUCCEEDED(ID3D12Device_CheckFeatureSupport(g_dev, D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &q, sizeof q))
                && q.NumQualityLevels > 0) {
                q.Format = DEPTH_FMT;
                if (SUCCEEDED(ID3D12Device_CheckFeatureSupport(g_dev, D3D12_FEATURE_MULTISAMPLE_QUALITY_LEVELS, &q, sizeof q))
                    && q.NumQualityLevels > 0)
                    rgl_d3d12.max_samples = s;
            }
        }
    }
    {
        static const unsigned char white[4] = { 255, 255, 255, 255 };
        const unsigned char *lv[1];
        lv[0] = white;
        g_white = dx_tex_new();
        dx_tex_image(g_white, 1, 1, 1, lv);
    }
    preload();
    printf("d3d12: %s, window %dx%d\n", g_adapter, g_bw, g_bh);
    printf("d3d12: ray tracing %s (tier 0x%x)%s\n",
           rgl_rt_tier >= D3D12_RAYTRACING_TIER_1_1 ? "DXR 1.1, inline ray queries available"
           : rgl_rt_tier >= D3D12_RAYTRACING_TIER_1_0 ? "DXR 1.0 only (no inline ray queries)" : "not supported",
           rgl_rt_tier, g_rt ? ", RTX SHADOWS on" : rgl_rt ? ", RTX asked for but not available" : "");
    return 1;
}

/* 0.5.5: the textures' staging, one mapped buffer kept and reused, not a
 * committed resource made and released for each texture -- up to 90 MB
 * each for an HD sheet with its levels, made, zeroed by the system and
 * released: 2.1 of the 3.6 s boot to the menus (measured 2026-11-20). A
 * texture that does not fit in it takes the old way. */
#define RING_BYTES ((UINT64)256 << 20)
static ID3D12Resource *g_ring;
static unsigned char  *g_ring_map;
static UINT64          g_ring_off;

static void dx_close(void)
{
    int i;
    g_shadow = g_shadow2 = g_screen = g_reflect = 0;
    if (!g_dev)
        return;
    settle();
    flush();
    wait_gpu();
    lib_close();
    for (i = 0; i < g_npsos; i++)
        ID3D12PipelineState_Release(g_psos[i].p);
    for (i = 0; i < g_ntex; i++)
        if (g_tex[i].used)
            release(&g_tex[i].r);
    for (i = 0; i < g_ntg; i++)
        if (g_tg[i].used) {
            release(&g_tg[i].color);
            release(&g_tg[i].dep);
        }
    free_window();
    upload_submit();
    if (g_ring) {
        ID3D12Resource_Unmap(g_ring, 0, NULL);
        ID3D12Resource_Release(g_ring);
    }
    g_ring = NULL;
    g_ring_map = NULL;
    g_ring_off = 0;
    if (g_ulist) ID3D12GraphicsCommandList_Release(g_ulist);
    if (g_ualloc) ID3D12CommandAllocator_Release(g_ualloc);
    g_ulist = NULL;
    g_ualloc = NULL;
    free(g_ubufs);
    g_ubufs = NULL;
    g_cubufs = 0;
    while (g_nretired > 0)
        ID3D12Resource_Release(g_retired[--g_nretired]);
    if (g_vbuf) ID3D12Resource_Release(g_vbuf);
    for (i = 0; i < 2; i++) {
        if (g_rts[i].up) ID3D12Resource_Release(g_rts[i].up);
        if (g_rts[i].as) ID3D12Resource_Release(g_rts[i].as);
        if (g_rts[i].scratch) ID3D12Resource_Release(g_rts[i].scratch);
    }
    memset(g_rts, 0, sizeof g_rts);
    while (g_nrt_old > 0)
        ID3D12Resource_Release(g_rt_old[--g_nrt_old]);
    if (g_list4) ID3D12GraphicsCommandList4_Release(g_list4);
    if (g_dev5) ID3D12Device5_Release(g_dev5);
    g_list4 = NULL;
    g_dev5 = NULL;
    g_rt = rgl_rt_live = 0;
    g_rt_cur = -1;
    g_tlas = 0;
    if (g_root) ID3D12RootSignature_Release(g_root);
    if (g_list) ID3D12GraphicsCommandList_Release(g_list);
    if (g_alloc) ID3D12CommandAllocator_Release(g_alloc);
    if (g_fence) ID3D12Fence_Release(g_fence);
    if (g_rtv_heap) ID3D12DescriptorHeap_Release(g_rtv_heap);
    if (g_dsv_heap) ID3D12DescriptorHeap_Release(g_dsv_heap);
    if (g_srv_heap) ID3D12DescriptorHeap_Release(g_srv_heap);
    if (g_samp_heap) ID3D12DescriptorHeap_Release(g_samp_heap);
    if (g_swap) IDXGISwapChain3_Release(g_swap);
    if (g_queue) ID3D12CommandQueue_Release(g_queue);
    if (g_factory) IDXGIFactory4_Release(g_factory);
    ID3D12Device_Release(g_dev);
    g_dev = NULL;
    if (g_event) CloseHandle(g_event);
    if (g_latency) CloseHandle(g_latency);
    g_latency = NULL;
}

static const char *dx_device(void) { return g_adapter; }

/* ------------------------------------------------------------- textures */

static int dx_tex_new(void)
{
    int i;
    for (i = 1; i < g_ntex; i++)
        if (!g_tex[i].used)
            break;
    if (i >= g_ntex) {
        int n = g_ntex ? g_ntex * 2 : 256;
        g_tex = (dx_tex *)realloc(g_tex, (size_t)n * sizeof *g_tex);
        memset(g_tex + g_ntex, 0, (size_t)(n - g_ntex) * sizeof *g_tex);
        if (!g_ntex)
            i = 1;
        g_ntex = n;
    }
    memset(&g_tex[i], 0, sizeof g_tex[i]);
    g_tex[i].used = 1;
    return i;
}

/* Rows into a texture's levels through an upload buffer, recorded in a list
 * of their own that runs before the next draws (flush, the same queue, so in
 * order) -- or sooner, when the buffers pass 64 MB or a resource is
 * released. Each upload used to make its own allocator and list, run them
 * and wait for the GPU: one wait per texture, hundreds in a load. */
/* diagnostic (the startup freeze, dx_present): the uploads since the last
 * present, their bytes, the time run and waited for, and released */
static double g_diag_up_ms, g_diag_rel_ms;
static UINT64 g_diag_up_bytes;
static int g_diag_up_n, g_diag_up_lists;


static void upload_submit(void)
{
    ID3D12CommandList *one;
    int i;
    double t0, t1;
    if (!g_ulist_on)
        return;
    t0 = rgl_now_ms();
    g_ulist_on = 0;
    ID3D12GraphicsCommandList_Close(g_ulist);
    one = (ID3D12CommandList *)g_ulist;
    ID3D12CommandQueue_ExecuteCommandLists(g_queue, 1, &one);
    wait_gpu();
    t1 = rgl_now_ms();
    g_diag_up_ms += t1 - t0;
    g_diag_up_bytes += g_ubytes;
    g_diag_up_n += g_nubufs;
    g_diag_up_lists++;
    for (i = 0; i < g_nubufs; i++)
        ID3D12Resource_Release(g_ubufs[i]);
    g_diag_rel_ms += rgl_now_ms() - t1;
    g_nubufs = 0;
    g_ubytes = 0;
    g_ring_off = 0;                     /* the GPU is done with it (wait_gpu) */
}

static int upload_begin(UINT64 bytes)
{
    settle();
    if (g_ulist_on && g_ubytes + bytes > ((UINT64)64 << 20))
        upload_submit();
    if (!g_ualloc) {
        if (!ok(ID3D12Device_CreateCommandAllocator(g_dev, D3D12_COMMAND_LIST_TYPE_DIRECT,
                                                    &IID_ID3D12CommandAllocator, (void **)&g_ualloc), "upload allocator"))
            return 0;
        if (!ok(ID3D12Device_CreateCommandList(g_dev, 0, D3D12_COMMAND_LIST_TYPE_DIRECT, g_ualloc, NULL,
                                               &IID_ID3D12GraphicsCommandList, (void **)&g_ulist), "upload list")) {
            ID3D12CommandAllocator_Release(g_ualloc);
            g_ualloc = NULL;
            return 0;
        }
        ID3D12GraphicsCommandList_Close(g_ulist);
    }
    if (!g_ulist_on) {
        ID3D12CommandAllocator_Reset(g_ualloc);
        ID3D12GraphicsCommandList_Reset(g_ulist, g_ualloc, NULL);
        g_ulist_on = 1;
    }
    return 1;
}

static void upload(dx_res *r, int x, int y, int w, int h, int levels, const unsigned char *const *rgba)
{
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp[16];
    ID3D12Resource *ub;
    ID3D12GraphicsCommandList *keep = g_list;
    unsigned char *map;
    UINT64 total = 0;
    int l, lw = w, lh = h;

    if (levels > 16)
        levels = 16;
    for (l = 0; l < levels; l++) {
        UINT pitch = ((UINT)lw * 4 + D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1) & ~(D3D12_TEXTURE_DATA_PITCH_ALIGNMENT - 1);
        total = (total + D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1) & ~(UINT64)(D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1);
        fp[l].Offset = total;
        fp[l].Footprint.Format = COLOR_FMT;
        fp[l].Footprint.Width = (UINT)lw;
        fp[l].Footprint.Height = (UINT)lh;
        fp[l].Footprint.Depth = 1;
        fp[l].Footprint.RowPitch = pitch;
        total += (UINT64)pitch * lh;
        lw = lw > 1 ? lw / 2 : 1;
        lh = lh > 1 ? lh / 2 : 1;
    }
    if (total <= RING_BYTES && !g_ring) {
        g_ring = buffer(RING_BYTES, D3D12_HEAP_TYPE_UPLOAD);
        if (g_ring && FAILED(ID3D12Resource_Map(g_ring, 0, NULL, (void **)&g_ring_map))) {
            ID3D12Resource_Release(g_ring);
            g_ring = NULL;
        }
    }
    if (total <= RING_BYTES && g_ring) {
        UINT64 at = (g_ring_off + D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1)
                  & ~(UINT64)(D3D12_TEXTURE_DATA_PLACEMENT_ALIGNMENT - 1);
        if (at + total > RING_BYTES) {
            upload_submit();            /* full: the copies so far run, then from the start */
            at = 0;
        }
        if (!upload_begin(0))
            return;
        ub = g_ring;
        map = g_ring_map;
        for (l = 0; l < levels; l++)
            fp[l].Offset += at;
        g_ring_off = at + total;
    } else {
        if (!upload_begin(total))
            return;
        ub = buffer(total, D3D12_HEAP_TYPE_UPLOAD);
        if (!ub || FAILED(ID3D12Resource_Map(ub, 0, NULL, (void **)&map))) {
            if (ub) ID3D12Resource_Release(ub);
            return;
        }
    }
    for (l = 0; l < levels; l++) {
        int row;
        for (row = 0; row < (int)fp[l].Footprint.Height; row++)
            memcpy(map + fp[l].Offset + (UINT64)row * fp[l].Footprint.RowPitch,
                   rgba[l] + (size_t)row * fp[l].Footprint.Width * 4, (size_t)fp[l].Footprint.Width * 4);
    }
    if (ub == g_ring)
        goto copies;
    ID3D12Resource_Unmap(ub, 0, NULL);
    if (g_nubufs == g_cubufs) {
        int n = g_cubufs ? g_cubufs * 2 : 256;
        ID3D12Resource **nb = (ID3D12Resource **)realloc(g_ubufs, (size_t)n * sizeof *nb);
        if (!nb) {
            ID3D12Resource_Release(ub);
            return;
        }
        g_ubufs = nb;
        g_cubufs = n;
    }
    g_ubufs[g_nubufs++] = ub;
copies:
    g_ubytes += total;
    g_list = g_ulist;
    to_state(r, D3D12_RESOURCE_STATE_COPY_DEST);
    for (l = 0; l < levels; l++) {
        D3D12_TEXTURE_COPY_LOCATION dst, src;
        memset(&dst, 0, sizeof dst);
        memset(&src, 0, sizeof src);
        dst.pResource = r->res;
        dst.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
        dst.SubresourceIndex = (UINT)l;
        src.pResource = ub;
        src.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
        src.PlacedFootprint = fp[l];
        ID3D12GraphicsCommandList_CopyTextureRegion(g_ulist, &dst, l ? 0 : (UINT)x, l ? 0 : (UINT)y, 0, &src, NULL);
    }
    to_state(r, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
    g_list = keep;
}

static void before_write(dx_tex *t)
{
    if (t->serial == (unsigned)g_serial && g_list_on)
        flush();
}

static void dx_tex_image(int i, int w, int h, int levels, const unsigned char *const *rgba)
{
    dx_tex *t;
    if (i <= 0 || i >= g_ntex || !g_tex[i].used)
        return;
    t = &g_tex[i];
    before_write(t);
    if (t->r.res && (t->w != w || t->h != h || t->levels != levels))
        release(&t->r);
    if (!t->r.res && !texture2d(&t->r, w, h, levels, COLOR_FMT, 1, D3D12_RESOURCE_FLAG_NONE, NULL))
        return;
    t->w = w;
    t->h = h;
    t->levels = levels;
    upload(&t->r, 0, 0, w, h, levels, rgba);
}

static void dx_tex_sub(int i, int x, int y, int w, int h, const void *rgba)
{
    const unsigned char *lv[1];
    if (i <= 0 || i >= g_ntex || !g_tex[i].used || !g_tex[i].r.res)
        return;
    before_write(&g_tex[i]);
    lv[0] = (const unsigned char *)rgba;
    upload(&g_tex[i].r, x, y, w, h, 1, lv);
}

static void dx_tex_free(int i)
{
    if (i <= 0 || i >= g_ntex || !g_tex[i].used)
        return;
    before_write(&g_tex[i]);
    release(&g_tex[i].r);
    g_tex[i].used = 0;
}

/* -------------------------------------------------------------- targets */

static int dx_target_new(int w, int h, int samples, int depth)
{
    D3D12_CLEAR_VALUE cv;
    D3D12_RENDER_TARGET_VIEW_DESC rv;
    D3D12_DEPTH_STENCIL_VIEW_DESC dv;
    dx_target *g;
    int i, s = 1;

    while (s * 2 <= samples && s * 2 <= rgl_d3d12.max_samples)
        s *= 2;
    for (i = 1; i < g_ntg; i++)
        if (!g_tg[i].used)
            break;
    if (i >= g_ntg) {
        int n = g_ntg ? g_ntg * 2 : 8;
        g_tg = (dx_target *)realloc(g_tg, (size_t)n * sizeof *g_tg);
        memset(g_tg + g_ntg, 0, (size_t)(n - g_ntg) * sizeof *g_tg);
        if (!g_ntg)
            i = 1;
        g_ntg = n;
    }
    g = &g_tg[i];
    memset(g, 0, sizeof *g);
    g->w = w;
    g->h = h;
    g->samples = s;
    g->depth = depth;
    memset(&cv, 0, sizeof cv);
    cv.Format = COLOR_FMT;
    if (!texture2d(&g->color, w, h, 1, COLOR_FMT, s, D3D12_RESOURCE_FLAG_ALLOW_RENDER_TARGET, &cv))
        return 0;
    g->rtv = slot(g_rtv_used);
    memset(&rv, 0, sizeof rv);
    rv.Format = COLOR_FMT;
    rv.ViewDimension = s > 1 ? D3D12_RTV_DIMENSION_TEXTURE2DMS : D3D12_RTV_DIMENSION_TEXTURE2D;
    ID3D12Device_CreateRenderTargetView(g_dev, g->color.res, &rv, cpu(g_rtv_heap, g_rtv_inc, g->rtv));
    g->dsv = -1;
    if (depth) {
        cv.Format = DEPTH_FMT;
        cv.DepthStencil.Depth = 1.0f;
        if (!texture2d(&g->dep, w, h, 1, DEPTH_FMT, s, D3D12_RESOURCE_FLAG_ALLOW_DEPTH_STENCIL, &cv))
            return 0;
        g->dsv = slot(g_dsv_used);
        memset(&dv, 0, sizeof dv);
        dv.Format = DEPTH_FMT;
        dv.ViewDimension = s > 1 ? D3D12_DSV_DIMENSION_TEXTURE2DMS : D3D12_DSV_DIMENSION_TEXTURE2D;
        ID3D12Device_CreateDepthStencilView(g_dev, g->dep.res, &dv, cpu(g_dsv_heap, g_dsv_inc, g->dsv));
    }
    g->used = 1;
    return i;
}

static void dx_target_free(int i)
{
    if (i <= 0 || i >= g_ntg || !g_tg[i].used)
        return;
    flush();
    if (g_cur == i)
        g_cur = 0;
    if (g_shadow == i)
        g_shadow = 0;
    if (g_shadow2 == i)
        g_shadow2 = 0;
    if (g_screen == i)
        g_screen = 0;
    if (g_reflect == i)
        g_reflect = 0;
    release(&g_tg[i].color);
    release(&g_tg[i].dep);
    if (g_tg[i].rtv >= 0) g_rtv_used[g_tg[i].rtv] = 0;
    if (g_tg[i].dsv >= 0) g_dsv_used[g_tg[i].dsv] = 0;
    g_tg[i].used = 0;
    g_bound_target = -1;
}

static void dx_target_use(int t)
{
    if (t < 0 || (t > 0 && (t >= g_ntg || !g_tg[t].used)))
        t = 0;
    g_cur = t;
}

static void dx_target_size(int t, int *w, int *h)
{
    if (t == 0) {
        int pw = 0, ph = 0;
        plat_size(&pw, &ph);
        if (pw > 0 && ph > 0 && !g_list_on) { *w = pw; *h = ph; return; }
    }
    tsize(t, w, h);
}

/* ---------------------------------------------------------------- draws */

static void dx_clear(const rgl_rect *sc, int color, const float rgba[4], int depth, float z)
{
    D3D12_RECT r;
    int w, h, t = g_cur;

    if (!color && !depth)
        return;
    if (!g_list_on)
        check_size();
    if (no_window(t))
        return;
    bind_target();
    tsize(t, &w, &h);
    if (sc)
        r = gl_rect(sc, w, h);
    else {
        r.left = r.top = 0;
        r.right = w;
        r.bottom = h;
    }
    if (r.right <= r.left || r.bottom <= r.top)
        return;
    if (color)
        ID3D12GraphicsCommandList_ClearRenderTargetView(g_list,
            cpu(g_rtv_heap, g_rtv_inc, t > 0 ? g_tg[t].rtv : g_back_rtv[g_bi]), rgba, 1, &r);
    if (depth && (t == 0 || g_tg[t].depth))
        ID3D12GraphicsCommandList_ClearDepthStencilView(g_list,
            cpu(g_dsv_heap, g_dsv_inc, t > 0 ? g_tg[t].dsv : g_wdsv), D3D12_CLEAR_FLAG_DEPTH, z, 0, 1, &r);
}

static D3D12_BLEND dx_bf(int f)
{
    static const D3D12_BLEND k[] = {
        D3D12_BLEND_ZERO, D3D12_BLEND_ONE, D3D12_BLEND_SRC_ALPHA, D3D12_BLEND_INV_SRC_ALPHA,
        D3D12_BLEND_DEST_ALPHA, D3D12_BLEND_INV_DEST_ALPHA, D3D12_BLEND_SRC_COLOR,
        D3D12_BLEND_INV_SRC_COLOR, D3D12_BLEND_DEST_COLOR, D3D12_BLEND_INV_DEST_COLOR };
    return f >= 0 && f < 10 ? k[f] : D3D12_BLEND_ONE;
}

/* the colour factors' alpha twins: Direct3D wants alpha factors for the
 * alpha channel */
static D3D12_BLEND dx_bfa(int f)
{
    D3D12_BLEND b = dx_bf(f);
    if (b == D3D12_BLEND_SRC_COLOR) return D3D12_BLEND_SRC_ALPHA;
    if (b == D3D12_BLEND_INV_SRC_COLOR) return D3D12_BLEND_INV_SRC_ALPHA;
    if (b == D3D12_BLEND_DEST_COLOR) return D3D12_BLEND_DEST_ALPHA;
    if (b == D3D12_BLEND_INV_DEST_COLOR) return D3D12_BLEND_INV_DEST_ALPHA;
    return b;
}

/* The pipelines the driver built, kept in the game's folder between runs
 * (Microsoft's DirectX-Graphics-Samples, D3D12PipelineStateCache: a pipeline
 * library). A state seen before is loaded, not compiled again. The library
 * refuses a file from another driver or GPU, and then starts empty. Names
 * carry the shaders' hash: new shaders, new names. */
#define LIB_FILE "umk3-pipelines-d3d12.bin"
#define PIPES_FILE "umk3-pipelines-d3d12.txt"
static ID3D12PipelineLibrary *g_lib;
static void *g_lib_blob;                /* the library reads from it while it lives */
static int g_lib_dirty, g_preloading;
static int g_psos_new;                  /* made since the last present (diagnostic) */
static unsigned g_shader_hash;
#include "rgl_pipes_d3d12.h"

static void lib_open(void)
{
    ID3D12Device1 *d1 = NULL;
    char path[1100];
    long n = 0;
    FILE *f;
    size_t i;

    g_shader_hash = 2166136261u;        /* FNV-1a */
    for (i = 0; i < sizeof k_dx_vs; i++)
        g_shader_hash = (g_shader_hash ^ k_dx_vs[i]) * 16777619u;
    for (i = 0; i < sizeof k_dx_ps; i++)
        g_shader_hash = (g_shader_hash ^ k_dx_ps[i]) * 16777619u;
    if (g_rt) {                         /* RTX: other shaders, another root signature */
        for (i = 0; i < sizeof k_dx_vs_rt; i++)
            g_shader_hash = (g_shader_hash ^ k_dx_vs_rt[i]) * 16777619u;
        for (i = 0; i < sizeof k_dx_ps_rt; i++)
            g_shader_hash = (g_shader_hash ^ k_dx_ps_rt[i]) * 16777619u;
        for (i = 0; i < sizeof k_dx_hs_rt; i++)
            g_shader_hash = (g_shader_hash ^ k_dx_hs_rt[i]) * 16777619u;
        for (i = 0; i < sizeof k_dx_ds_rt; i++)
            g_shader_hash = (g_shader_hash ^ k_dx_ds_rt[i]) * 16777619u;
        g_tess_wire = getenv("UMK3_TESS_WIRE") != NULL;
        g_shader_hash = (g_shader_hash ^ (unsigned)g_tess_wire) * 16777619u;
    }
    if (FAILED(ID3D12Device_QueryInterface(g_dev, &IID_ID3D12Device1, (void **)&d1)))
        return;
    rgl_path(path, sizeof path, LIB_FILE);
    f = fopen(path, "rb");
    if (f) {
        if (fseek(f, 0, SEEK_END) == 0 && (n = ftell(f)) > 0 && fseek(f, 0, SEEK_SET) == 0
            && (g_lib_blob = malloc((size_t)n)) != NULL && fread(g_lib_blob, 1, (size_t)n, f) != (size_t)n) {
            free(g_lib_blob);
            g_lib_blob = NULL;
        }
        fclose(f);
    }
    if (!g_lib_blob || FAILED(ID3D12Device1_CreatePipelineLibrary(d1, g_lib_blob, (SIZE_T)n,
                                  &IID_ID3D12PipelineLibrary, (void **)&g_lib))) {
        free(g_lib_blob);
        g_lib_blob = NULL;
        g_lib = NULL;
        if (FAILED(ID3D12Device1_CreatePipelineLibrary(d1, NULL, 0, &IID_ID3D12PipelineLibrary,
                                                       (void **)&g_lib)))
            g_lib = NULL;
    }
    ID3D12Device1_Release(d1);
}

static void lib_close(void)
{
    if (g_lib && g_lib_dirty) {
        SIZE_T n = ID3D12PipelineLibrary_GetSerializedSize(g_lib);
        void *data = n ? malloc(n) : NULL;
        if (data && SUCCEEDED(ID3D12PipelineLibrary_Serialize(g_lib, data, n))) {
            char path[1100];
            FILE *f;
            rgl_path(path, sizeof path, LIB_FILE);
            f = fopen(path, "wb");
            if (f) {
                fwrite(data, 1, n, f);
                fclose(f);
            }
        }
        free(data);
    }
    if (g_lib)
        ID3D12PipelineLibrary_Release(g_lib);
    g_lib = NULL;
    g_lib_dirty = 0;
    free(g_lib_blob);
    g_lib_blob = NULL;
}

/* the shaders' hash, the key, samples and depth, as a name */
static void pso_name(WCHAR *o, const rgl_pipe *k, int samples, int depth)
{
    static const char hex[] = "0123456789abcdef";
    const unsigned char *b = (const unsigned char *)k;
    int i, n = 0;

    for (i = 0; i < 8; i++)
        o[n++] = (WCHAR)hex[(g_shader_hash >> (28 - 4 * i)) & 15];
    for (i = 0; i < (int)sizeof *k; i++) {
        o[n++] = (WCHAR)hex[b[i] >> 4];
        o[n++] = (WCHAR)hex[b[i] & 15];
    }
    o[n++] = (WCHAR)hex[samples & 15];
    o[n++] = (WCHAR)(depth ? '1' : '0');
    o[n] = 0;
}

static ID3D12PipelineState *get_pso(const rgl_pipe *k, int samples, int depth)
{
    WCHAR name[64];
    D3D12_GRAPHICS_PIPELINE_STATE_DESC d;
    D3D12_INPUT_ELEMENT_DESC il[6];
    ID3D12PipelineState *p = NULL;
    int i;

    for (i = 0; i < g_npsos; i++)
        if (g_psos[i].samples == samples && g_psos[i].depth == depth
            && memcmp(&g_psos[i].key, k, sizeof *k) == 0)
            return g_psos[i].p;
    memset(il, 0, sizeof il);
    il[0].SemanticName = "POSITION"; il[0].Format = DXGI_FORMAT_R32G32B32A32_FLOAT; il[0].AlignedByteOffset = 0;
    il[1].SemanticName = "COLOR"; il[1].Format = DXGI_FORMAT_R8G8B8A8_UNORM; il[1].AlignedByteOffset = 16;
    il[2].SemanticName = "TEXCOORD"; il[2].Format = DXGI_FORMAT_R32G32_FLOAT; il[2].AlignedByteOffset = 20;
    il[3].SemanticName = "TEXCOORD"; il[3].SemanticIndex = 1; il[3].Format = DXGI_FORMAT_R32G32B32A32_FLOAT;
    il[3].AlignedByteOffset = 28;
    il[4].SemanticName = "TEXCOORD"; il[4].SemanticIndex = 2; il[4].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    il[4].AlignedByteOffset = (UINT)offsetof(rgl_vtx, n);
    il[5].SemanticName = "TEXCOORD"; il[5].SemanticIndex = 3; il[5].Format = DXGI_FORMAT_R32G32B32_FLOAT;
    il[5].AlignedByteOffset = (UINT)offsetof(rgl_vtx, p);
    for (i = 0; i < 6; i++)
        il[i].InputSlotClass = D3D12_INPUT_CLASSIFICATION_PER_VERTEX_DATA;
    memset(&d, 0, sizeof d);
    d.pRootSignature = g_root;
    if (g_rt && (k->mask & 0x20)) {     /* RTX DISPLACEMENT: the patches' stages */
        d.HS.pShaderBytecode = k_dx_hs_rt;
        d.HS.BytecodeLength = sizeof k_dx_hs_rt;
        d.DS.pShaderBytecode = k_dx_ds_rt;
        d.DS.BytecodeLength = sizeof k_dx_ds_rt;
    }
    d.VS.pShaderBytecode = g_rt ? k_dx_vs_rt : k_dx_vs;
    d.VS.BytecodeLength = g_rt ? sizeof k_dx_vs_rt : sizeof k_dx_vs;
    d.PS.pShaderBytecode = g_rt ? k_dx_ps_rt : k_dx_ps;
    d.PS.BytecodeLength = g_rt ? sizeof k_dx_ps_rt : sizeof k_dx_ps;
    d.BlendState.RenderTarget[0].BlendEnable = k->blend;
    d.BlendState.RenderTarget[0].SrcBlend = dx_bf(k->src);
    d.BlendState.RenderTarget[0].DestBlend = dx_bf(k->dst);
    d.BlendState.RenderTarget[0].BlendOp = D3D12_BLEND_OP_ADD;
    d.BlendState.RenderTarget[0].SrcBlendAlpha = dx_bfa(k->src);
    d.BlendState.RenderTarget[0].DestBlendAlpha = dx_bfa(k->dst);
    d.BlendState.RenderTarget[0].BlendOpAlpha = D3D12_BLEND_OP_ADD;
    d.BlendState.RenderTarget[0].LogicOp = D3D12_LOGIC_OP_NOOP;
    d.BlendState.RenderTarget[0].RenderTargetWriteMask = k->mask & 15;
    if (k->mask & 0x10) {
        /* DLSS 5's layers (rgl.h rgl_layers): the colour as the game blends
         * it; the alpha the layer's code (the blend factor, set per draw in
         * put) by the draw's coverage over what was there */
        d.BlendState.RenderTarget[0].BlendEnable = TRUE;
        if (!k->blend) {
            d.BlendState.RenderTarget[0].SrcBlend = D3D12_BLEND_ONE;
            d.BlendState.RenderTarget[0].DestBlend = D3D12_BLEND_ZERO;
        }
        d.BlendState.RenderTarget[0].SrcBlendAlpha = D3D12_BLEND_BLEND_FACTOR;
        d.BlendState.RenderTarget[0].DestBlendAlpha = D3D12_BLEND_INV_SRC_ALPHA;
        d.BlendState.RenderTarget[0].RenderTargetWriteMask = (UINT8)((k->mask & 7) | 8);
    }
    d.SampleMask = 0xffffffffu;
    d.RasterizerState.FillMode = g_rt && (k->mask & 0x20) && g_tess_wire ? D3D12_FILL_MODE_WIREFRAME
                                                                       : D3D12_FILL_MODE_SOLID;
    d.RasterizerState.CullMode = k->cull == RGL_CULL_FRONT ? D3D12_CULL_MODE_FRONT
                               : k->cull == RGL_CULL_BACK ? D3D12_CULL_MODE_BACK : D3D12_CULL_MODE_NONE;
    d.RasterizerState.FrontCounterClockwise = TRUE;
    d.RasterizerState.DepthClipEnable = TRUE;
    d.RasterizerState.MultisampleEnable = samples > 1;
    d.DepthStencilState.DepthEnable = k->depth_test && depth;
    d.DepthStencilState.DepthWriteMask = k->depth_write && depth ? D3D12_DEPTH_WRITE_MASK_ALL : D3D12_DEPTH_WRITE_MASK_ZERO;
    d.DepthStencilState.DepthFunc = D3D12_COMPARISON_FUNC_LESS;
    d.InputLayout.pInputElementDescs = il;
    d.InputLayout.NumElements = 6;
    d.PrimitiveTopologyType = k->topo == RGL_LINES ? D3D12_PRIMITIVE_TOPOLOGY_TYPE_LINE
                            : g_rt && (k->mask & 0x20) ? D3D12_PRIMITIVE_TOPOLOGY_TYPE_PATCH
                            : D3D12_PRIMITIVE_TOPOLOGY_TYPE_TRIANGLE;
    d.NumRenderTargets = 1;
    d.RTVFormats[0] = COLOR_FMT;
    d.DSVFormat = depth ? DEPTH_FMT : DXGI_FORMAT_UNKNOWN;
    d.SampleDesc.Count = (UINT)samples;
    pso_name(name, k, samples, depth);
    {
        double t0 = rgl_now_ms();
        int hit = 1;
        if (!g_lib || FAILED(ID3D12PipelineLibrary_LoadGraphicsPipeline(g_lib, name, &d,
                                                                        &IID_ID3D12PipelineState, (void **)&p))) {
            hit = 0;
            p = NULL;
            if (!ok(ID3D12Device_CreateGraphicsPipelineState(g_dev, &d, &IID_ID3D12PipelineState, (void **)&p), "PSO"))
                return NULL;
            if (g_lib && SUCCEEDED(ID3D12PipelineLibrary_StorePipeline(g_lib, name, p)))
                g_lib_dirty = 1;
        }
        g_psos_new++;
        if (!hit)                       /* diagnostic: the slow presents */
            printf("d3d12: pipeline %s%s in %.1f ms (%s)\n", hit ? "loaded" : "made",
                   g_preloading ? " ahead" : " in play", rgl_now_ms() - t0, hit ? "the library" : "compiled");
    }
    if (g_npsos >= g_cpsos) {
        g_cpsos = g_cpsos ? g_cpsos * 2 : 64;
        g_psos = (dx_pso *)realloc(g_psos, (size_t)g_cpsos * sizeof *g_psos);
    }
    g_psos[g_npsos].key = *k;
    g_psos[g_npsos].samples = samples;
    g_psos[g_npsos].depth = depth;
    g_psos[g_npsos].p = p;
    g_npsos++;
    if (!g_preloading)
        rgl_pipes_note(PIPES_FILE, k, sizeof *k, samples, depth, 0);
    return p;
}

static void preload_one(const void *key, int samples, int depth, int unused)
{
    (void)unused;
    get_pso((const rgl_pipe *)key, samples, depth);
}

static void preload(void)
{
    double t0 = rgl_now_ms();
    int n0 = g_npsos;

    lib_open();
    g_preloading = 1;
    rgl_pipes_each(PIPES_FILE, k_seed_pipes, sizeof(rgl_pipe), preload_one);
    g_preloading = 0;
    printf("d3d12: %d pipelines ready in %.0f ms\n", g_npsos - n0, rgl_now_ms() - t0);
}

static int get_sampler(const rgl_samp *s)
{
    unsigned key = (unsigned)s->mag_linear | (unsigned)s->min_linear << 1 | (unsigned)s->mip << 2
                 | (unsigned)s->wrap_s_clamp << 4 | (unsigned)s->wrap_t_clamp << 5 | (unsigned)s->aniso << 8;
    D3D12_SAMPLER_DESC d;
    int i;

    for (i = 0; i < g_nsamps; i++)
        if (g_samps[i].key == key)
            return g_samps[i].slot;
    if (g_nsamps >= 64)
        return 0;
    memset(&d, 0, sizeof d);
    if (s->aniso > 1)
        d.Filter = D3D12_FILTER_ANISOTROPIC;
    else
        d.Filter = (D3D12_FILTER)((s->min_linear ? 0x10 : 0) | (s->mag_linear ? 0x4 : 0) | (s->mip == 2 ? 0x1 : 0));
    d.AddressU = s->wrap_s_clamp ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    d.AddressV = s->wrap_t_clamp ? D3D12_TEXTURE_ADDRESS_MODE_CLAMP : D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    d.AddressW = D3D12_TEXTURE_ADDRESS_MODE_WRAP;
    d.MaxAnisotropy = s->aniso > 1 ? s->aniso : 1;
    d.ComparisonFunc = D3D12_COMPARISON_FUNC_NEVER;
    d.MaxLOD = s->mip ? 16.0f : 0.0f;
    ID3D12Device_CreateSampler(g_dev, &d, cpu(g_samp_heap, g_samp_inc, g_nsamps));
    g_samps[g_nsamps].key = key;
    g_samps[g_nsamps].slot = g_nsamps;
    return g_nsamps++;
}

/* triangles or lines into the current target: the common path of draws and
 * of the scaled blit */
/* DYNAMIC LIGHTS: the block the draws read (b1, a root CBV). It is copied
 * into the vertex upload buffer, 256 bytes aligned, before the first draw
 * after it changes or after a flush (which starts the buffer again) */
#define LBYTES ((sizeof(rgl_light_block) + 255) & ~(size_t)255)
static rgl_light_block g_lblock;
static D3D12_GPU_VIRTUAL_ADDRESS g_laddr;

static void dx_lights(const void *block, int bytes)
{
    if (bytes > (int)sizeof g_lblock)
        return;
    memset(&g_lblock, 0, sizeof g_lblock);
    memcpy(&g_lblock, block, (size_t)bytes);
    g_ldirty = 1;
}

/* dx_draw_indexed's indices for the put() it makes, NULL otherwise */
static const unsigned *g_put_idx;
static int g_put_ni;

static void dx_rt_scene(const float *const *xyz, const int *ntris, int ngeo);

static void put(const rgl_pipe *k, const rgl_frag *f, ID3D12Resource *srv_res, int srv_ms,
                const rgl_samp *s, const D3D12_VIEWPORT *vp, const D3D12_RECT *sc,
                const rgl_vtx *v, int n)
{
    const unsigned *idx = g_put_idx;
    const int ni = g_put_ni;
    const UINT64 ibytes = idx ? ((UINT64)ni * 4 + 255) & ~(UINT64)255 : 0;
    settle();                           /* the vertex ring: the GPU done with it */
    if (g_rt && !g_tlas)                /* RTX: an empty scene before the first one */
        dx_rt_scene(NULL, NULL, 0);
    /* room for the lights' block too, whether or not it is written: a
     * flush below makes it due again; and for the indices after the
     * vertices */
    UINT64 bytes = (UINT64)n * sizeof *v + 256 + ibytes + LBYTES;
    const UINT64 vbytes = (UINT64)n * sizeof *v;
    ID3D12PipelineState *p;
    D3D12_SHADER_RESOURCE_VIEW_DESC sd;
    D3D12_VERTEX_BUFFER_VIEW vb;
    ID3D12Resource *shadow_res, *shadow2_res, *screen_res;
    int t = g_cur, samples, depth, ss;

    if (g_voff + bytes > g_vsize) {
        /* the frame outgrew the buffer: a bigger one, as big as the frame
         * needs, so the frames after fit (REAL-TIME SHADOWS and SMOOTH
         * MODELS draw a frame's fighters twice and thicker). The draws
         * already recorded keep reading the old one, released at the next
         * flush, so the GPU is not waited for partway through the frame.
         * There was a 256 MB ceiling: past it every frame waited for the
         * GPU and made a new 256 MB buffer three or four times (Scorpion's
         * fatality, ~900 ms frames). */
        UINT64 want = g_voff + bytes;
        ID3D12Resource *nb;
        unsigned char *nmap = NULL;
        UINT64 size = g_vsize;
        while (size < want)
            size *= 2;
        nb = buffer(size, D3D12_HEAP_TYPE_UPLOAD);
        if (nb && SUCCEEDED(ID3D12Resource_Map(nb, 0, NULL, (void **)&nmap))
            && g_nretired < (int)(sizeof g_retired / sizeof *g_retired)) {
            g_retired[g_nretired++] = g_vbuf;
            g_vbuf = nb;
            g_vmap = nmap;
            g_vsize = size;
            g_voff = 0;
        } else {                        /* no memory for it: wait and reuse */
            if (nb)
                ID3D12Resource_Release(nb);
            flush();
            if (bytes > g_vsize)
                return;
        }
    }
    if (g_srv_next + 7 > SRV_RING && g_list_on)
        flush();
    bind_target();
    /* t1: the shadow map for a draw that receives, white (nothing nearer
     * the light) for the rest */
    shadow_res = g_tex[g_white].r.res;
    /* PHOTO MODE's effects read it too: the scene's distance (rgl_ff_post) */
    if (((f->shadow & 15) == RGL_SHADOW_RECEIVE || (f->shadow & 15) == RGL_POST)
        && g_shadow > 0 && g_shadow < g_ntg && g_tg[g_shadow].used
        && g_shadow != t) {
        to_state(&g_tg[g_shadow].color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        shadow_res = g_tg[g_shadow].color.res;
    }
    shadow2_res = g_tex[g_white].r.res;
    if ((f->shadow & 15) == RGL_SHADOW_RECEIVE && g_shadow2 > 0 && g_shadow2 < g_ntg && g_tg[g_shadow2].used
        && g_shadow2 != t) {
        to_state(&g_tg[g_shadow2].color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        shadow2_res = g_tg[g_shadow2].color.res;
    }
    screen_res = g_tex[g_white].r.res;
    if (g_screen > 0 && g_screen < g_ntg && g_tg[g_screen].used && g_screen != t) {
        to_state(&g_tg[g_screen].color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        screen_res = g_tg[g_screen].color.res;
    }
    samples = t > 0 ? g_tg[t].samples : 1;
    depth = t > 0 ? g_tg[t].depth : 1;
    p = get_pso(k, samples, depth);
    if (!p)
        return;
    memset(&sd, 0, sizeof sd);
    sd.Format = COLOR_FMT;
    sd.ViewDimension = srv_ms ? D3D12_SRV_DIMENSION_TEXTURE2DMS : D3D12_SRV_DIMENSION_TEXTURE2D;
    sd.Shader4ComponentMapping = D3D12_DEFAULT_SHADER_4_COMPONENT_MAPPING;
    sd.Texture2D.MipLevels = (UINT)-1;
    ID3D12Device_CreateShaderResourceView(g_dev, srv_res, &sd, cpu(g_srv_heap, g_srv_inc, g_srv_next));
    sd.ViewDimension = D3D12_SRV_DIMENSION_TEXTURE2D;
    ID3D12Device_CreateShaderResourceView(g_dev, shadow_res, &sd, cpu(g_srv_heap, g_srv_inc, g_srv_next + 1));
    ID3D12Device_CreateShaderResourceView(g_dev, shadow2_res, &sd, cpu(g_srv_heap, g_srv_inc, g_srv_next + 2));
    ID3D12Device_CreateShaderResourceView(g_dev, screen_res, &sd, cpu(g_srv_heap, g_srv_inc, g_srv_next + 3));
    if (g_rt) {                         /* t5 RTX REFLECTIONS */
        ID3D12Resource *rres = g_tex[g_white].r.res;
        if (g_reflect > 0 && g_reflect < g_ntg && g_tg[g_reflect].used && g_reflect != t) {
            to_state(&g_tg[g_reflect].color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
            rres = g_tg[g_reflect].color.res;
        }
        ID3D12Device_CreateShaderResourceView(g_dev, rres, &sd, cpu(g_srv_heap, g_srv_inc, g_srv_next + 4));
    }
    for (int i = 0; i < 2; i++) {       /* t6 t7 ILUMINACION MKX */
        const int x = !f->mkx ? 0 : i ? f->mkx_room : f->mkx;
        const int have = x > 0 && x < g_ntex && g_tex[x].used && g_tex[x].r.res;
        if (have)
            g_tex[x].serial = (unsigned)g_serial;
        ID3D12Device_CreateShaderResourceView(g_dev, g_tex[have ? x : g_white].r.res, &sd,
                                              cpu(g_srv_heap, g_srv_inc, g_srv_next + (g_rt ? 5 : 4) + (UINT)i));
    }
    ss = get_sampler(s);
    if (g_ldirty) {
        memcpy(g_vmap + g_voff, &g_lblock, sizeof g_lblock);
        g_laddr = ID3D12Resource_GetGPUVirtualAddress(g_vbuf) + g_voff;
        g_voff += LBYTES;
        g_ldirty = 0;
    }
    bytes = vbytes;
    memcpy(g_vmap + g_voff, v, (size_t)bytes);
    vb.BufferLocation = ID3D12Resource_GetGPUVirtualAddress(g_vbuf) + g_voff;
    vb.SizeInBytes = (UINT)bytes;
    vb.StrideInBytes = sizeof *v;
    g_voff += (bytes + 255) & ~(UINT64)255;
    if (idx) {
        D3D12_INDEX_BUFFER_VIEW ib;
        memcpy(g_vmap + g_voff, idx, (size_t)ni * 4);
        ib.BufferLocation = ID3D12Resource_GetGPUVirtualAddress(g_vbuf) + g_voff;
        ib.SizeInBytes = (UINT)ni * 4;
        ib.Format = DXGI_FORMAT_R32_UINT;
        ID3D12GraphicsCommandList_IASetIndexBuffer(g_list, &ib);
        g_voff += ibytes;
    }

    ID3D12GraphicsCommandList_SetPipelineState(g_list, p);
    ID3D12GraphicsCommandList_RSSetViewports(g_list, 1, vp);
    ID3D12GraphicsCommandList_RSSetScissorRects(g_list, 1, sc);
    ID3D12GraphicsCommandList_SetGraphicsRoot32BitConstants(g_list, 0, sizeof *f / 4, f, 0);
    if (f->layer > 0.0f) {              /* DLSS 5's layers: the code this draw leaves in alpha */
        float v = f->layer >= 3.0f ? f->layer - 3.0f : f->layer - 1.0f, bf[4];
        bf[0] = bf[1] = bf[2] = bf[3] = v;
        ID3D12GraphicsCommandList_OMSetBlendFactor(g_list, bf);
    }
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(g_list, 1, gpu(g_srv_heap, g_srv_inc, g_srv_next));
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(g_list, 2, gpu(g_samp_heap, g_samp_inc, ss));
    ID3D12GraphicsCommandList_SetGraphicsRootConstantBufferView(g_list, 3, g_laddr);
    if (g_rt) {
        ID3D12GraphicsCommandList_SetGraphicsRootShaderResourceView(g_list, 4, g_tlas);
        ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(g_list, 5, gpu(g_srv_heap, g_srv_inc, g_srv_next + 4));
    }
    ID3D12GraphicsCommandList_SetGraphicsRootDescriptorTable(g_list, g_rt ? 6 : 4, gpu(g_srv_heap, g_srv_inc, g_srv_next + (g_rt ? 5 : 4)));
    ID3D12GraphicsCommandList_IASetPrimitiveTopology(g_list, k->topo == RGL_LINES ? D3D_PRIMITIVE_TOPOLOGY_LINELIST
                                                   : g_rt && (k->mask & 0x20) ? D3D_PRIMITIVE_TOPOLOGY_3_CONTROL_POINT_PATCHLIST
                                                                                  : D3D_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ID3D12GraphicsCommandList_IASetVertexBuffers(g_list, 0, 1, &vb);
    if (idx)
        ID3D12GraphicsCommandList_DrawIndexedInstanced(g_list, (UINT)ni, 1, 0, 0, 0);
    else
        ID3D12GraphicsCommandList_DrawInstanced(g_list, (UINT)n, 1, 0, 0);
    g_srv_next += g_rt ? 7 : 6;
}

static void dx_draw(const rgl_pipe *k, const rgl_frag *f, int tex, const rgl_samp *s,
                    const rgl_rect *viewport, const rgl_rect *scissor, const rgl_vtx *v, int n)
{
    D3D12_VIEWPORT vp;
    D3D12_RECT sc;
    rgl_samp plain;
    int w, h;

    if (n <= 0)
        return;
    if (!g_list_on)
        check_size();
    if (no_window(g_cur))
        return;
    if (tex <= 0 || tex >= g_ntex || !g_tex[tex].used || !g_tex[tex].r.res) {
        tex = g_white;
        memset(&plain, 0, sizeof plain);
        s = &plain;
    }
    g_tex[tex].serial = (unsigned)g_serial;
    tsize(g_cur, &w, &h);
    vp.TopLeftX = (float)viewport->x;
    vp.TopLeftY = (float)(h - (viewport->y + viewport->h));
    vp.Width = (float)viewport->w;
    vp.Height = (float)viewport->h;
    vp.MinDepth = 0.0f;
    vp.MaxDepth = 1.0f;
    if (scissor)
        sc = gl_rect(scissor, w, h);
    else {
        sc.left = sc.top = 0;
        sc.right = w;
        sc.bottom = h;
    }
    if (sc.right <= sc.left || sc.bottom <= sc.top || vp.Width <= 0 || vp.Height <= 0)
        return;
    put(k, f, g_tex[tex].r.res, 0, s, &vp, &sc, v, n);
}

static void dx_draw_indexed(const rgl_pipe *k, const rgl_frag *f, int tex, const rgl_samp *s,
                            const rgl_rect *viewport, const rgl_rect *scissor,
                            const rgl_vtx *v, int nv, const unsigned *idx, int ni)
{
    if (ni <= 0 || nv <= 0)
        return;
    g_put_idx = idx;
    g_put_ni = ni;
    dx_draw(k, f, tex, s, viewport, scissor, v, nv);
    g_put_idx = NULL;
    g_put_ni = 0;
}

/* --------------------------------------------------- blits and reads */

static void dx_blit(int src, const rgl_rect *a, int dst, const rgl_rect *b, int linear)
{
    int sw, sh, dw, dh, keep = g_cur;

    if (src > 0 && (src >= g_ntg || !g_tg[src].used)) return;
    if (dst > 0 && (dst >= g_ntg || !g_tg[dst].used)) return;
    if (!g_list_on)
        check_size();
    if (no_window(src) || no_window(dst))
        return;
    frame_begin();
    tsize(src, &sw, &sh);
    tsize(dst, &dw, &dh);
    if (src > 0 && g_tg[src].samples > 1) {
        /* a multisampled source: resolved (the game resolves it whole, to a
         * buffer of the same size) */
        to_state(tcolor(src), D3D12_RESOURCE_STATE_RESOLVE_SOURCE);
        to_state(tcolor(dst), D3D12_RESOURCE_STATE_RESOLVE_DEST);
        ID3D12GraphicsCommandList_ResolveSubresource(g_list, tcolor(dst)->res, 0, tcolor(src)->res, 0, COLOR_FMT);
        g_bound_target = -1;
        return;
    }
    {
        /* a quad over the destination rectangle, sampling the source's */
        rgl_pipe k;
        rgl_frag f;
        rgl_samp s;
        rgl_vtx q[6];
        D3D12_VIEWPORT vp;
        D3D12_RECT sc;
        float u0 = (float)a->x / sw, u1 = (float)(a->x + a->w) / sw;
        float v0 = 1.0f - (float)a->y / sh, v1 = 1.0f - (float)(a->y + a->h) / sh;
        int x0 = b->x < b->x + b->w ? b->x : b->x + b->w, y0 = b->y < b->y + b->h ? b->y : b->y + b->h;
        int i;

        if (b->w < 0) { float t = u0; u0 = u1; u1 = t; }
        if (b->h < 0) { float t = v0; v0 = v1; v1 = t; }
        memset(&k, 0, sizeof k);
        k.topo = RGL_TRIS;
        k.mask = 15;
        memset(&f, 0, sizeof f);
        f.tex_mode = RGL_TEX_REPLACE;
        memset(&s, 0, sizeof s);
        s.mag_linear = s.min_linear = (unsigned char)linear;
        s.wrap_s_clamp = s.wrap_t_clamp = 1;
        s.aniso = 1;
        memset(q, 0, sizeof q);
        {
            /* (x, y) in clip space, (u, v) in the source */
            const float c[6][4] = { { -1, -1, u0, v0 }, { 1, -1, u1, v0 }, { 1, 1, u1, v1 },
                                    { -1, -1, u0, v0 }, { 1, 1, u1, v1 }, { -1, 1, u0, v1 } };
            for (i = 0; i < 6; i++) {
                q[i].x = c[i][0]; q[i].y = c[i][1]; q[i].z = 0.0f; q[i].w = 1.0f;
                q[i].u = c[i][2]; q[i].v = c[i][3];
                q[i].rgba[0] = q[i].rgba[1] = q[i].rgba[2] = q[i].rgba[3] = 255;
            }
        }
        to_state(tcolor(src), D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
        g_cur = dst;
        vp.TopLeftX = (float)x0;
        vp.TopLeftY = (float)(dh - (y0 + abs(b->h)));
        vp.Width = (float)abs(b->w);
        vp.Height = (float)abs(b->h);
        vp.MinDepth = 0.0f;
        vp.MaxDepth = 1.0f;
        sc.left = (LONG)vp.TopLeftX;
        sc.top = (LONG)vp.TopLeftY;
        sc.right = sc.left + (LONG)vp.Width;
        sc.bottom = sc.top + (LONG)vp.Height;
        put(&k, &f, tcolor(src)->res, 0, &s, &vp, &sc, q, 6);
        g_cur = keep;
    }
}

static void dx_read(int t, const rgl_rect *r, unsigned char *out)
{
    settle();
    D3D12_PLACED_SUBRESOURCE_FOOTPRINT fp;
    D3D12_TEXTURE_COPY_LOCATION dst, src;
    D3D12_BOX box;
    D3D12_RECT rr;
    ID3D12Resource *rb;
    unsigned char *map;
    int tw, th, j, w, h;

    if (t > 0 && (t >= g_ntg || !g_tg[t].used))
        t = 0;
    if (!g_list_on)
        check_size();
    if (no_window(t)) {
        memset(out, 0, (size_t)r->w * r->h * 4);
        return;
    }
    frame_begin();
    tsize(t, &tw, &th);
    rr = gl_rect(r, tw, th);
    memset(out, 0, (size_t)r->w * r->h * 4);
    w = rr.right - rr.left;
    h = rr.bottom - rr.top;
    if (w <= 0 || h <= 0)
        return;
    memset(&fp, 0, sizeof fp);
    fp.Footprint.Format = COLOR_FMT;
    fp.Footprint.Width = (UINT)w;
    fp.Footprint.Height = (UINT)h;
    fp.Footprint.Depth = 1;
    fp.Footprint.RowPitch = ((UINT)w * 4 + 255) & ~255u;
    rb = buffer((UINT64)fp.Footprint.RowPitch * h, D3D12_HEAP_TYPE_READBACK);
    if (!rb)
        return;
    to_state(tcolor(t), D3D12_RESOURCE_STATE_COPY_SOURCE);
    g_bound_target = -1;
    memset(&dst, 0, sizeof dst);
    dst.pResource = rb;
    dst.Type = D3D12_TEXTURE_COPY_TYPE_PLACED_FOOTPRINT;
    dst.PlacedFootprint = fp;
    memset(&src, 0, sizeof src);
    src.pResource = tcolor(t)->res;
    src.Type = D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX;
    box.left = (UINT)rr.left; box.top = (UINT)rr.top; box.front = 0;
    box.right = (UINT)rr.right; box.bottom = (UINT)rr.bottom; box.back = 1;
    ID3D12GraphicsCommandList_CopyTextureRegion(g_list, &dst, 0, 0, 0, &src, &box);
    flush();
    if (SUCCEEDED(ID3D12Resource_Map(rb, 0, NULL, (void **)&map))) {
        for (j = 0; j < h; j++) {
            int gy = th - 1 - (rr.top + j) - r->y;
            if (gy < 0 || gy >= r->h)
                continue;
            memcpy(out + ((size_t)gy * r->w + (rr.left - r->x)) * 4, map + (size_t)j * fp.Footprint.RowPitch, (size_t)w * 4);
        }
        ID3D12Resource_Unmap(rb, 0, NULL);
    }
    ID3D12Resource_Release(rb);
}

static void dx_present(void)
{
    /* port diagnostic (Mary: a freeze of seconds as the game starts, in
     * "presenting"): which part of a present takes the time, printed when
     * one takes over 300 ms. Stays until the freeze is understood */
    double t0 = rgl_now_ms(), t1, t2, t3;
    if (!g_list_on)
        check_size();
    frame_begin();
    to_state(&g_back[g_bi], D3D12_RESOURCE_STATE_PRESENT);
    t1 = rgl_now_ms();
    if (getenv("UMK3_D3D12_SERIAL"))
        flush();
    else {                              /* run, not waited for (settle) */
        ID3D12CommandList *l;
        upload_submit();
        if (g_list_on) {
            ID3D12GraphicsCommandList_Close(g_list);
            l = (ID3D12CommandList *)g_list;
            ID3D12CommandQueue_ExecuteCommandLists(g_queue, 1, &l);
            g_list_on = 0;
        }
    }
    t2 = rgl_now_ms();
    IDXGISwapChain3_Present(g_swap, !rgl_vsync ? 0 : rgl_swap_interval < 1 ? 1
                                    : rgl_swap_interval > 4 ? 4 : (UINT)rgl_swap_interval, 0);
    t3 = rgl_now_ms();
    if (getenv("UMK3_D3D12_SERIAL"))
        wait_gpu();
    else {
        g_fval++;
        ID3D12CommandQueue_Signal(g_queue, g_fence, g_fval);
        g_inflight = g_fval;
    }
    rgl_present_work_ms = rgl_now_ms() - t0;   /* the pacing's share (rgl.h) */
    /* LOW LATENCY: one frame in DXGI's queue, and with vsync the present
     * waits here until the display has taken it -- as glFinish after the
     * swap does on OpenGL -- so the pacing in game_main.c measures from the
     * refresh and the next frame's keys are read as late as they can be.
     * Off: three frames may queue, as before. */
    if (g_latency) {
        int want = rgl_low_latency ? 1 : 3;
        if (want != g_latency_set) {
            IDXGISwapChain3_SetMaximumFrameLatency(g_swap, (UINT)want);
            g_latency_set = want;
        }
        if (rgl_low_latency && rgl_vsync)
            WaitForSingleObjectEx(g_latency, 100, FALSE);
    }
    if (rgl_now_ms() - t0 > 300.0)
        printf("d3d12 slow present: %.0f ms -- begin %.0f, the frame's commands run %.0f "
               "(%d pipelines made since the last), Present %.0f, the GPU after %.0f; "
               "since the last present: %d texture uploads in %d lists, %.1f MB, %.0f ms run and "
               "waited for, %.0f ms releasing\n",
               rgl_now_ms() - t0, t1 - t0, t2 - t1, g_psos_new, t3 - t2, rgl_now_ms() - t3,
               g_diag_up_n, g_diag_up_lists, g_diag_up_bytes / 1048576.0, g_diag_up_ms, g_diag_rel_ms);
    if (getenv("UMK3_LOG_WAITS")) {
        static int fr;
        if (++fr % 30 == 0) {
            printf("d3d12 waits a frame: wait_gpu %.1f (%.1f ms), settle %.1f (%.1f ms), pipelines made %d\n",
                   g_dw_n[0] / 30.0, g_dw_ms[0] / 30, g_dw_n[1] / 30.0, g_dw_ms[1] / 30, g_psos_new);
            memset(g_dw_ms, 0, sizeof g_dw_ms);
            memset(g_dw_n, 0, sizeof g_dw_n);
        }
    }
    g_psos_new = 0;
    g_diag_up_ms = g_diag_rel_ms = 0.0;
    g_diag_up_bytes = 0;
    g_diag_up_n = g_diag_up_lists = 0;
    g_bi = IDXGISwapChain3_GetCurrentBackBufferIndex(g_swap);
    g_bound_target = -1;
}

static void dx_finish(void) { }

static void dx_reflect_map(int t)
{
    g_reflect = t > 0 && t < g_ntg && g_tg[t].used ? t : 0;
}

static void dx_screen_map(int t)
{
    g_screen = t > 0 && t < g_ntg && g_tg[t].used ? t : 0;
}

static void dx_shadow_map2(int t)
{
    g_shadow2 = t > 0 && t < g_ntg && g_tg[t].used ? t : 0;
    if (g_shadow2 && g_list_on)
        to_state(&g_tg[g_shadow2].color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

static void dx_shadow_map(int t)
{
    g_shadow = t > 0 && t < g_ntg && g_tg[t].used ? t : 0;
    if (g_shadow && g_list_on)
        to_state(&g_tg[g_shadow].color, D3D12_RESOURCE_STATE_PIXEL_SHADER_RESOURCE);
}

/* ------------------------------------------------------------- RTX */

/* a buffer for the acceleration structures: in video memory, written by the
 * builds (D3D12's "Acceleration structure memory" rules) */
static ID3D12Resource *rt_buffer(UINT64 size, D3D12_RESOURCE_STATES state)
{
    D3D12_HEAP_PROPERTIES hp;
    D3D12_RESOURCE_DESC d;
    ID3D12Resource *r = NULL;

    memset(&hp, 0, sizeof hp);
    hp.Type = D3D12_HEAP_TYPE_DEFAULT;
    memset(&d, 0, sizeof d);
    d.Dimension = D3D12_RESOURCE_DIMENSION_BUFFER;
    d.Width = size;
    d.Height = d.DepthOrArraySize = d.MipLevels = 1;
    d.SampleDesc.Count = 1;
    d.Layout = D3D12_TEXTURE_LAYOUT_ROW_MAJOR;
    d.Flags = D3D12_RESOURCE_FLAG_ALLOW_UNORDERED_ACCESS;
    if (!ok(ID3D12Device_CreateCommittedResource(g_dev, &hp, D3D12_HEAP_FLAG_NONE, &d, state, NULL,
                                                 &IID_ID3D12Resource, (void **)&r), "RTX buffer"))
        return NULL;
    return r;
}

static void rt_retire(ID3D12Resource *r)
{
    if (!r)
        return;
    if (g_nrt_old < 8)
        g_rt_old[g_nrt_old++] = r;
    else {                              /* no room: wait for the GPU first */
        flush();
        ID3D12Resource_Release(r);
    }
}

/* grown to at least `need`, half as much again; 0 when it cannot be */
static int rt_room(ID3D12Resource **r, UINT64 *have, UINT64 need, int kind)
{
    UINT64 size;
    if (*r && *have >= need)
        return 1;
    size = need + need / 2;
    size = (size + 65535) & ~(UINT64)65535;
    rt_retire(*r);
    *r = NULL;
    *have = 0;
    *r = kind == 0 ? buffer(size, D3D12_HEAP_TYPE_UPLOAD)
       : rt_buffer(size, kind == 1 ? D3D12_RESOURCE_STATE_RAYTRACING_ACCELERATION_STRUCTURE
                                   : D3D12_RESOURCE_STATE_UNORDERED_ACCESS);
    if (!*r)
        return 0;
    *have = size;
    return 1;
}

#define RT_ALIGN(x) (((x) + 255) & ~(UINT64)255)

/* this frame's casters (rgl.h rt_scene): a bottom-level structure for each
 * group, an instance of it in the top level with the group as its id (the
 * shader skips the receiver's own), built at the end of the frame's list;
 * the next frame's draws trace it */
static void dx_rt_scene(const float *const *xyz, const int *ntris, int ngeo)
{
    D3D12_RAYTRACING_GEOMETRY_DESC geo[16];
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_DESC bd[17];
    D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS tin;
    D3D12_RAYTRACING_ACCELERATION_STRUCTURE_PREBUILD_INFO pi;
    D3D12_RAYTRACING_INSTANCE_DESC *inst;
    D3D12_RESOURCE_BARRIER b;
    UINT64 voff[16], aoff[17], soff[17], up = 0, as = 0, sc = 0;
    D3D12_GPU_VIRTUAL_ADDRESS upa, asa, sca;
    int g, nb = 0, gi[16], s, i;
    rt_set *S;

    if (!g_rt || !g_list4)
        return;
    settle();
    if (ngeo > 16)
        ngeo = 16;
    s = g_rt_cur < 0 ? 0 : g_rt_cur ^ 1;
    S = &g_rts[s];

    /* the upload: the instances first (16-byte aligned), then the vertices */
    up = 16 * sizeof(D3D12_RAYTRACING_INSTANCE_DESC);
    for (g = 0; g < ngeo; g++)
        if (ntris[g] > 0) {
            voff[g] = up;
            up += ((UINT64)ntris[g] * 36 + 15) & ~(UINT64)15;
        }
    if (!S->up || S->up_size < up) {
        if (S->up)
            ID3D12Resource_Unmap(S->up, 0, NULL);
        S->up_map = NULL;
        if (!rt_room(&S->up, &S->up_size, up, 0)
            || FAILED(ID3D12Resource_Map(S->up, 0, NULL, (void **)&S->up_map))) {
            g_rt = rgl_rt_live = 0;     /* out of memory: the shadow map again */
            printf("d3d12: RTX off, no memory for the scene (%llu bytes)\n", (unsigned long long)up);
            return;
        }
    }
    upa = ID3D12Resource_GetGPUVirtualAddress(S->up);

    /* the bottom levels' sizes */
    for (g = 0; g < ngeo; g++) {
        D3D12_BUILD_RAYTRACING_ACCELERATION_STRUCTURE_INPUTS *in;
        if (ntris[g] <= 0)
            continue;
        memcpy(S->up_map + voff[g], xyz[g], (size_t)ntris[g] * 36);
        memset(&geo[nb], 0, sizeof geo[nb]);
        geo[nb].Type = D3D12_RAYTRACING_GEOMETRY_TYPE_TRIANGLES;
        /* the stage opaque; a fighter not, so the shader sees its hits and
         * can pass over the receiver's own body */
        geo[nb].Flags = g == 0 ? D3D12_RAYTRACING_GEOMETRY_FLAG_OPAQUE : D3D12_RAYTRACING_GEOMETRY_FLAG_NONE;
        geo[nb].Triangles.VertexFormat = DXGI_FORMAT_R32G32B32_FLOAT;
        geo[nb].Triangles.VertexCount = (UINT)ntris[g] * 3;
        geo[nb].Triangles.VertexBuffer.StartAddress = upa + voff[g];
        geo[nb].Triangles.VertexBuffer.StrideInBytes = 12;
        memset(&bd[nb], 0, sizeof bd[nb]);
        in = &bd[nb].Inputs;
        in->Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_BOTTOM_LEVEL;
        in->Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;
        in->NumDescs = 1;
        in->DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
        in->pGeometryDescs = &geo[nb];
        memset(&pi, 0, sizeof pi);
        ID3D12Device5_GetRaytracingAccelerationStructurePrebuildInfo(g_dev5, in, &pi);
        aoff[nb] = as;
        soff[nb] = sc;
        as += RT_ALIGN(pi.ResultDataMaxSizeInBytes);
        sc += RT_ALIGN(pi.ScratchDataSizeInBytes);
        gi[nb] = g;
        nb++;
    }
    /* the top level's */
    memset(&tin, 0, sizeof tin);
    tin.Type = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_TYPE_TOP_LEVEL;
    tin.Flags = D3D12_RAYTRACING_ACCELERATION_STRUCTURE_BUILD_FLAG_PREFER_FAST_BUILD;
    tin.NumDescs = (UINT)nb;
    tin.DescsLayout = D3D12_ELEMENTS_LAYOUT_ARRAY;
    tin.InstanceDescs = upa;
    memset(&pi, 0, sizeof pi);
    ID3D12Device5_GetRaytracingAccelerationStructurePrebuildInfo(g_dev5, &tin, &pi);
    aoff[nb] = as;
    soff[nb] = sc;
    as += RT_ALIGN(pi.ResultDataMaxSizeInBytes);
    sc += RT_ALIGN(pi.ScratchDataSizeInBytes);
    if (!rt_room(&S->as, &S->as_size, as, 1) || !rt_room(&S->scratch, &S->scratch_size, sc, 2)) {
        g_rt = rgl_rt_live = 0;
        printf("d3d12: RTX off, no memory for the scene (%llu + %llu bytes)\n",
               (unsigned long long)as, (unsigned long long)sc);
        return;
    }
    asa = ID3D12Resource_GetGPUVirtualAddress(S->as);
    sca = ID3D12Resource_GetGPUVirtualAddress(S->scratch);

    /* the instances: in the world as they are, the group their id */
    inst = (D3D12_RAYTRACING_INSTANCE_DESC *)S->up_map;
    for (i = 0; i < nb; i++) {
        memset(&inst[i], 0, sizeof inst[i]);
        inst[i].Transform[0][0] = inst[i].Transform[1][1] = inst[i].Transform[2][2] = 1.0f;
        inst[i].InstanceID = (UINT)gi[i];
        inst[i].InstanceMask = 0xFF;
        inst[i].Flags = D3D12_RAYTRACING_INSTANCE_FLAG_TRIANGLE_CULL_DISABLE;
        inst[i].AccelerationStructure = asa + aoff[i];
    }

    list_begin();
    for (i = 0; i < nb; i++) {
        bd[i].DestAccelerationStructureData = asa + aoff[i];
        bd[i].ScratchAccelerationStructureData = sca + soff[i];
        ID3D12GraphicsCommandList4_BuildRaytracingAccelerationStructure(g_list4, &bd[i], 0, NULL);
    }
    memset(&b, 0, sizeof b);
    b.Type = D3D12_RESOURCE_BARRIER_TYPE_UAV;
    b.UAV.pResource = S->as;            /* the bottom levels done before the top reads them */
    ID3D12GraphicsCommandList_ResourceBarrier(g_list, 1, &b);
    memset(&bd[nb], 0, sizeof bd[nb]);
    bd[nb].Inputs = tin;
    bd[nb].DestAccelerationStructureData = asa + aoff[nb];
    bd[nb].ScratchAccelerationStructureData = sca + soff[nb];
    ID3D12GraphicsCommandList4_BuildRaytracingAccelerationStructure(g_list4, &bd[nb], 0, NULL);
    ID3D12GraphicsCommandList_ResourceBarrier(g_list, 1, &b);   /* and the top before the draws */
    g_tlas = asa + aoff[nb];
    g_rt_cur = s;
    if (getenv("UMK3_LOG_RT")) {
        static int shown;
        if (shown++ % 300 == 0) {
            printf("rtx: %d groups:", nb);
            for (i = 0; i < nb; i++)
                printf(" [%d] %d tris (%.2f %.2f %.2f)", gi[i], ntris[gi[i]], xyz[gi[i]][0], xyz[gi[i]][1], xyz[gi[i]][2]);
            printf(", %llu KB\n", (unsigned long long)(as >> 10));
        }
    }
}

rgl_backend rgl_d3d12 = {
    "Direct3D 12", dx_open, dx_close, dx_device, 16384, 1,
    dx_tex_new, dx_tex_image, dx_tex_sub, dx_tex_free,
    dx_target_new, dx_target_free, dx_target_use, dx_target_size,
    dx_clear, dx_draw, dx_blit, dx_read, dx_present, dx_finish, dx_shadow_map,
    dx_lights, dx_shadow_map2, dx_screen_map, dx_draw_indexed, dx_rt_scene,
    dx_reflect_map,
};

#endif

/* --list-gpus (the launcher's GRAPHICS > GPU): every hardware adapter, its
 * "gpu<TAB>name" a line, the most video memory first */
int rgl_gpu_names(char (*out)[128], int max)
{
    HMODULE dx = LoadLibraryA("dxgi.dll");
    HRESULT (WINAPI *mk)(UINT, REFIID, void **) =
        dx ? (HRESULT (WINAPI *)(UINT, REFIID, void **))(void *)GetProcAddress(dx, "CreateDXGIFactory2") : NULL;
    IDXGIFactory4 *f = NULL;
    IDXGIAdapter1 *ad;
    UINT i;
    int n = 0, k;

    if (!mk || FAILED(mk(0, &IID_IDXGIFactory4, (void **)&f)))
        return 0;
    for (i = 0; n < max && IDXGIFactory4_EnumAdapters1(f, i, &ad) != DXGI_ERROR_NOT_FOUND; i++) {
        DXGI_ADAPTER_DESC1 d;
        IDXGIAdapter1_GetDesc1(ad, &d);
        if (!(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, out[n], 128, NULL, NULL);
            for (k = 0; k < n && strcmp(out[k], out[n]) != 0; k++)
                ;
            if (k == n)
                n++;
        }
        IDXGIAdapter1_Release(ad);
    }
    IDXGIFactory4_Release(f);
    return n;
}

void rgl_gpu_list(void)
{
    HMODULE dx = LoadLibraryA("dxgi.dll");
    HRESULT (WINAPI *mk)(UINT, REFIID, void **) =
        dx ? (HRESULT (WINAPI *)(UINT, REFIID, void **))(void *)GetProcAddress(dx, "CreateDXGIFactory2") : NULL;
    IDXGIFactory4 *f = NULL;
    IDXGIAdapter1 *ad;
    char nm[16][128];
    SIZE_T mem[16];
    UINT i;
    int n = 0, k, j;

    if (!mk || FAILED(mk(0, &IID_IDXGIFactory4, (void **)&f)))
        return;
    for (i = 0; n < 16 && IDXGIFactory4_EnumAdapters1(f, i, &ad) != DXGI_ERROR_NOT_FOUND; i++) {
        DXGI_ADAPTER_DESC1 d;
        IDXGIAdapter1_GetDesc1(ad, &d);
        if (!(d.Flags & DXGI_ADAPTER_FLAG_SOFTWARE)) {
            WideCharToMultiByte(CP_UTF8, 0, d.Description, -1, nm[n], sizeof nm[0], NULL, NULL);
            mem[n] = d.DedicatedVideoMemory;
            for (k = 0; k < n && strcmp(nm[k], nm[n]) != 0; k++)
                ;
            if (k == n)                 /* one name once */
                n++;
        }
        IDXGIAdapter1_Release(ad);
    }
    IDXGIFactory4_Release(f);
    for (k = 0; k < n; k++) {
        int b = -1;
        for (j = 0; j < n; j++)
            if (nm[j][0] && (b < 0 || mem[j] > mem[b]))
                b = j;
        printf("gpu\t%s\n", nm[b]);
        nm[b][0] = 0;
    }
    fflush(stdout);
}
