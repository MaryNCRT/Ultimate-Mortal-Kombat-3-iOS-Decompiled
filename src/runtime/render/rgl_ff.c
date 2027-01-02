/*
 * rgl_ff.c -- OpenGL's fixed function, for the Vulkan and Direct3D 12
 * backends. Port, not in the binary.
 *
 * What the game calls (rgl_front.c sends it here as ff_glX when OpenGL is
 * not the one drawing) is kept as OpenGL 1.1 keeps it: three matrix stacks,
 * the enables, blending, the alpha test, depth, culling, the colour mask,
 * the viewport and scissor, the current colour and texture coordinate, the
 * texture environment, the bound texture and its parameters, the client
 * arrays and glBegin/glEnd, the pixel store, glPushAttrib, and the
 * framebuffer objects game_main.c draws its 3D resolution and antialiasing
 * through (fetched with plat_gl_proc, which rgl_proc answers).
 *
 * Each draw is assembled here: its vertices fetched from the arrays (or the
 * glBegin list), transformed by projection x modelview into clip space and
 * by the texture matrix, its primitives made triangles or lines (quads,
 * strips and fans split as OpenGL splits them, so the winding stays), and
 * handed to the backend with the state it needs as a pipeline key
 * (rgl_pipe) and the fragment shader's few numbers (rgl_frag). The shaders
 * do the rest: the texture environment (MODULATE / REPLACE) and the alpha
 * test, which OpenGL ES 2 and everything after it left to them.
 *
 * Only what the tree uses is kept: one texture unit (the game's
 * glActiveTexture is a no-op), no lighting or fog (the game only turns them
 * off), RGBA textures (others are converted), and lines drawn one pixel wide.
 */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "rgl.h"

#if defined(_WIN32) && !defined(_WIN64)
#  define FBAPI __stdcall          /* what game_main.c and draw_gl.c call through */
#else
#  define FBAPI
#endif

typedef unsigned int  GLenum, GLbitfield, GLuint;
typedef int           GLint, GLsizei;
typedef unsigned char GLboolean, GLubyte;
typedef float         GLfloat, GLclampf;
typedef double        GLdouble;
typedef void          GLvoid;

/* the enums, as numbers (no GL header here) */
#define E_POINTS 0x0000
#define E_LINES 0x0001
#define E_LINE_LOOP 0x0002
#define E_LINE_STRIP 0x0003
#define E_TRIANGLES 0x0004
#define E_TRIANGLE_STRIP 0x0005
#define E_TRIANGLE_FAN 0x0006
#define E_QUADS 0x0007
#define E_QUAD_STRIP 0x0008
#define E_POLYGON 0x0009
#define E_BYTE 0x1400
#define E_UNSIGNED_BYTE 0x1401
#define E_SHORT 0x1402
#define E_UNSIGNED_SHORT 0x1403
#define E_INT 0x1404
#define E_UNSIGNED_INT 0x1405
#define E_FLOAT 0x1406
#define E_DOUBLE 0x140A
#define E_FIXED 0x140C
#define E_MODELVIEW 0x1700
#define E_PROJECTION 0x1701
#define E_TEXTURE 0x1702
#define E_FRONT 0x0404
#define E_BACK 0x0405
#define E_FRONT_AND_BACK 0x0408
#define E_CULL_FACE 0x0B44
#define E_CULL_FACE_MODE 0x0B45
#define E_DEPTH_TEST 0x0B71
#define E_DEPTH_WRITEMASK 0x0B72
#define E_ALPHA_TEST 0x0BC0
#define E_BLEND 0x0BE2
#define E_BLEND_DST 0x0BE0
#define E_BLEND_SRC 0x0BE1
#define E_SCISSOR_TEST 0x0C11
#define E_SCISSOR_BOX 0x0C10
#define E_TEXTURE_2D 0x0DE1
#define E_VIEWPORT 0x0BA2
#define E_MATRIX_MODE 0x0BA0
#define E_MODELVIEW_MATRIX 0x0BA6
#define E_PROJECTION_MATRIX 0x0BA7
#define E_TEXTURE_MATRIX 0x0BA8
#define E_CURRENT_COLOR 0x0B00
#define E_COLOR_CLEAR_VALUE 0x0C22
#define E_COLOR_WRITEMASK 0x0C23
#define E_TEXTURE_BINDING_2D 0x8069
#define E_MAX_TEXTURE_SIZE 0x0D33
#define E_MAX_SAMPLES 0x8D57
#define E_SAMPLES 0x80A9
#define E_VERTEX_ARRAY 0x8074
#define E_NORMAL_ARRAY 0x8075
#define E_COLOR_ARRAY 0x8076
#define E_TEXTURE_COORD_ARRAY 0x8078
#define E_PACK_ALIGNMENT 0x0D05
#define E_UNPACK_ALIGNMENT 0x0CF5
#define E_ALPHA 0x1906
#define E_RGB 0x1907
#define E_RGBA 0x1908
#define E_BGRA 0x80E1
#define E_LUMINANCE 0x1909
#define E_LUMINANCE_ALPHA 0x190A
#define E_UNSIGNED_SHORT_4_4_4_4 0x8033
#define E_UNSIGNED_SHORT_5_5_5_1 0x8034
#define E_UNSIGNED_SHORT_5_6_5 0x8363
#define E_TEXTURE_MAG_FILTER 0x2800
#define E_TEXTURE_MIN_FILTER 0x2801
#define E_TEXTURE_WRAP_S 0x2802
#define E_TEXTURE_WRAP_T 0x2803
#define E_NEAREST 0x2600
#define E_LINEAR 0x2601
#define E_NEAREST_MIPMAP_NEAREST 0x2700
#define E_LINEAR_MIPMAP_NEAREST 0x2701
#define E_NEAREST_MIPMAP_LINEAR 0x2702
#define E_LINEAR_MIPMAP_LINEAR 0x2703
#define E_REPEAT 0x2901
#define E_CLAMP 0x2900
#define E_CLAMP_TO_EDGE 0x812F
#define E_GENERATE_MIPMAP 0x8191
#define E_TEXTURE_MAX_ANISOTROPY 0x84FE
#define E_MAX_TEXTURE_MAX_ANISOTROPY 0x84FF
#define E_TEXTURE_ENV 0x2300
#define E_TEXTURE_ENV_MODE 0x2200
#define E_MODULATE 0x2100
#define E_REPLACE 0x1E01
#define E_DECAL 0x2101
#define E_ZERO 0
#define E_ONE 1
#define E_SRC_COLOR 0x0300
#define E_ONE_MINUS_SRC_COLOR 0x0301
#define E_SRC_ALPHA 0x0302
#define E_ONE_MINUS_SRC_ALPHA 0x0303
#define E_DST_ALPHA 0x0304
#define E_ONE_MINUS_DST_ALPHA 0x0305
#define E_DST_COLOR 0x0306
#define E_ONE_MINUS_DST_COLOR 0x0307
#define E_NEVER 0x0200
#define E_ALWAYS 0x0207
#define E_COLOR_BUFFER_BIT 0x4000
#define E_DEPTH_BUFFER_BIT 0x0100
#define E_VENDOR 0x1F00
#define E_RENDERER 0x1F01
#define E_VERSION 0x1F02
#define E_EXTENSIONS 0x1F03
#define E_FRAMEBUFFER 0x8D40
#define E_READ_FRAMEBUFFER 0x8CA8
#define E_DRAW_FRAMEBUFFER 0x8CA9
#define E_RENDERBUFFER 0x8D41
#define E_COLOR_ATTACHMENT0 0x8CE0
#define E_DEPTH_ATTACHMENT 0x8D00
#define E_DEPTH_STENCIL_ATTACHMENT 0x821A
#define E_FRAMEBUFFER_COMPLETE 0x8CD5
#define E_FRAMEBUFFER_UNSUPPORTED 0x8CDD

static const rgl_backend *B;

/* ------------------------------------------------------------- matrices */

typedef struct { float m[16]; } mat4;     /* column-major, as GL */

static const mat4 k_ident = { { 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1 } };

static mat4 mul(const mat4 *a, const mat4 *b)
{
    mat4 r;
    int i, j;

    for (i = 0; i < 4; i++)
        for (j = 0; j < 4; j++)
            r.m[j * 4 + i] = a->m[0 * 4 + i] * b->m[j * 4 + 0] + a->m[1 * 4 + i] * b->m[j * 4 + 1]
                           + a->m[2 * 4 + i] * b->m[j * 4 + 2] + a->m[3 * 4 + i] * b->m[j * 4 + 3];
    return r;
}

#define STACK 32
static struct { mat4 s[STACK]; int top; } g_mv, g_pr, g_tx;

/* ---------------------------------------------------------------- state */

typedef struct {
    unsigned char blend, depth_test, cull, alpha_test, texture, scissor;
    GLenum src, dst, alpha_func, cull_mode, matrix_mode, env, shade;
    float alpha_ref;
    unsigned char depth_mask, mask[4];
    float clear[4], color[4], tc[2], line;
    GLint viewport[4], box[4];
    GLuint bound;
} ff_state;

static ff_state S;
static ff_state g_attr[8];
static int g_nattr;
static int g_pack = 4, g_unpack = 4;
static int g_mvp_dirty = 1;
static mat4 g_mvp;

typedef struct { int on, size; GLenum type; int stride; const unsigned char *p; } carray;
static carray g_va, g_ca, g_ta, g_na;  /* g_na: DYNAMIC LIGHTS' normals */

/* textures by GL name */
typedef struct {
    int used, handle, w, h, levels;
    GLenum min, mag, ws, wt;
    int gen_mip;
    float aniso;
    float bump;                         /* ENHANCED LIGHTING: tex_bump's */
    float avg[3];                       /* DYNAMIC LIGHTS: its mean colour (linear),
                                         * an emissive draw's light */
    int subbed;                         /* changed by glTexSubImage2D: its
                                         * mip levels (if any) are stale */
} ff_tex;
static ff_tex *g_tex;
static int g_ntex, g_tex_next = 1;

/* framebuffer objects */
typedef struct { int used; GLenum fmt; int samples, w, h; } ff_rb;
typedef struct { int used; GLuint color, depth; int target, made; } ff_fb;
static ff_rb *g_rb;
static ff_fb *g_fb;
static int g_nrb, g_nfb, g_rb_next = 1, g_fb_next = 1;
static GLuint g_draw_fb, g_read_fb, g_bound_rb;

/* the vertices of a glBegin */
typedef struct { float x, y, z, w; float c[4]; float s, t; } ff_imm;
static ff_imm *g_imm;
static int g_nimm, g_cimm;
static GLenum g_begin = (GLenum)-1;

/* output scratch */
static rgl_vtx *g_out;
static int g_cout;

static void reset_state(void)
{
    memset(&S, 0, sizeof S);
    S.src = E_ONE;
    S.dst = E_ZERO;
    S.alpha_func = E_ALWAYS;
    S.cull_mode = E_BACK;
    S.matrix_mode = E_MODELVIEW;
    S.env = E_MODULATE;
    S.depth_mask = 1;
    S.mask[0] = S.mask[1] = S.mask[2] = S.mask[3] = 1;
    S.color[0] = S.color[1] = S.color[2] = S.color[3] = 1.0f;
    S.line = 1.0f;
    g_mv.top = g_pr.top = g_tx.top = 0;
    g_mv.s[0] = g_pr.s[0] = g_tx.s[0] = k_ident;
    g_mvp_dirty = 1;
}

void rgl_ff_start(const rgl_backend *b, int width, int height)
{
    B = b;
    reset_state();
    S.viewport[2] = S.box[2] = width;
    S.viewport[3] = S.box[3] = height;
    g_draw_fb = g_read_fb = 0;
}

static void scene_flush(void);
static void SH_end_frame(void);
static int hold_clear(const rgl_rect *sc, int color, const float rgba[4], int depth);
static void ao_note(const rgl_rect *vp, int fighter);
static void ao_block(rgl_light_block *b);
static void refl_block(rgl_light_block *b);
static void refl_forget(void);
static void refl_frame_end(void);
static void shadow_forget(void);

void rgl_ff_stop(void)
{
    scene_flush();
    B = NULL;
    shadow_forget();                    /* its target went with the backend */
    refl_forget();                      /* and the reflection's */
}

/* the end of a frame, before it is presented: what the scene held back
 * drawn, and the next frame's scene starts with no caster */
static int g_had_scene;                 /* UMK3_LOG_SHADOW: a lit scene this frame */
static unsigned g_frames_n;             /* frames presented, for the map's last place */
static void rt_commit(void);

/* a cut (umk3_dlss5_cuts), DLSS 5's history started again: into or out of
 * a fight, or the 3D scene back after frames without it -- at most one in
 * CUT_GAP frames. Not a camera turn: the round's intro sweeps the camera
 * past 20 degrees a frame for a second, and a reset each frame there
 * looked as if DLSS 5 went off (Mary, 2026-11-22) */
#ifdef _WIN32
extern __declspec(dllexport) volatile long umk3_dlss5_cuts;   /* defined below */
#else
extern volatile long umk3_dlss5_cuts;
#endif
static int g_cam_frame;                 /* tentative: defined with the layers below */
#define CUT_GAP 120

static void cuts_frame(void)
{
    static int was_fight = -1, was_cam = 0, gone = 0;
    static unsigned last_cut;
    int cut = 0;

    if (rgl_in_fight != was_fight)
        cut = 1;
    if (g_cam_frame && !was_cam && gone >= 10)  /* back after a real absence */
        cut = 1;
    gone = g_cam_frame ? 0 : gone + 1;
    if (cut && (last_cut == 0 || g_frames_n - last_cut >= CUT_GAP)) {
        umk3_dlss5_cuts++;
        if (rgl_layers)
            printf("dlss5: scene cut %ld at frame %u (%s)\n", umk3_dlss5_cuts, g_frames_n,
                   rgl_in_fight != was_fight ? "fight in or out" : "the scene back");
        last_cut = g_frames_n;
    }
    was_fight = rgl_in_fight;
    was_cam = g_cam_frame;
    g_cam_frame = 0;
}

void rgl_ff_frame(void)
{
    g_frames_n++;
    cuts_frame();
    if (getenv("UMK3_LOG_SHADOW")) {
        static int last = -1;
        if (g_had_scene != last)
            printf("shadow: %s\n", g_had_scene ? "a lit 3D scene" : "no lit 3D scene this frame");
        last = g_had_scene;
        g_had_scene = 0;
    }
    scene_flush();
    refl_frame_end();                   /* RTX REFLECTIONS: done with it for the frame */
    rt_commit();                        /* RTX: the next frame traces this one's */
    SH_end_frame();
}

/* ------------------------------------------------------------- matrices */

static mat4 *cur(void)
{
    if (S.matrix_mode == E_PROJECTION) return &g_pr.s[g_pr.top];
    if (S.matrix_mode == E_TEXTURE) return &g_tx.s[g_tx.top];
    return &g_mv.s[g_mv.top];
}

static void mult(const mat4 *m)
{
    mat4 *c = cur();
    *c = mul(c, m);
    g_mvp_dirty = 1;
}

void ff_glMatrixMode(GLenum m) { S.matrix_mode = m; }
void ff_glLoadIdentity(void) { *cur() = k_ident; g_mvp_dirty = 1; }
void ff_glLoadMatrixf(const GLfloat *m) { memcpy(cur()->m, m, sizeof(mat4)); g_mvp_dirty = 1; }
void ff_glMultMatrixf(const GLfloat *m) { mat4 t; memcpy(t.m, m, sizeof t); mult(&t); }

void ff_glPushMatrix(void)
{
    if (S.matrix_mode == E_PROJECTION) { if (g_pr.top < STACK - 1) { g_pr.s[g_pr.top + 1] = g_pr.s[g_pr.top]; g_pr.top++; } }
    else if (S.matrix_mode == E_TEXTURE) { if (g_tx.top < STACK - 1) { g_tx.s[g_tx.top + 1] = g_tx.s[g_tx.top]; g_tx.top++; } }
    else if (g_mv.top < STACK - 1) { g_mv.s[g_mv.top + 1] = g_mv.s[g_mv.top]; g_mv.top++; }
}

void ff_glPopMatrix(void)
{
    if (S.matrix_mode == E_PROJECTION) { if (g_pr.top > 0) g_pr.top--; }
    else if (S.matrix_mode == E_TEXTURE) { if (g_tx.top > 0) g_tx.top--; }
    else if (g_mv.top > 0) g_mv.top--;
    g_mvp_dirty = 1;
}

void ff_glTranslatef(GLfloat x, GLfloat y, GLfloat z)
{
    mat4 t = k_ident;
    t.m[12] = x; t.m[13] = y; t.m[14] = z;
    mult(&t);
}

void ff_glScalef(GLfloat x, GLfloat y, GLfloat z)
{
    mat4 t = k_ident;
    t.m[0] = x; t.m[5] = y; t.m[10] = z;
    mult(&t);
}

void ff_glRotatef(GLfloat a, GLfloat x, GLfloat y, GLfloat z)
{
    mat4 t = k_ident;
    float l = sqrtf(x * x + y * y + z * z), c, s, k;

    if (l <= 0.0f)
        return;
    x /= l; y /= l; z /= l;
    c = cosf(a * 3.14159265358979f / 180.0f);
    s = sinf(a * 3.14159265358979f / 180.0f);
    k = 1.0f - c;
    t.m[0] = x * x * k + c;     t.m[4] = x * y * k - z * s; t.m[8]  = x * z * k + y * s;
    t.m[1] = y * x * k + z * s; t.m[5] = y * y * k + c;     t.m[9]  = y * z * k - x * s;
    t.m[2] = x * z * k - y * s; t.m[6] = y * z * k + x * s; t.m[10] = z * z * k + c;
    mult(&t);
}

void ff_glOrtho(GLdouble l, GLdouble r, GLdouble b, GLdouble t, GLdouble n, GLdouble f)
{
    mat4 o = k_ident;
    o.m[0] = (float)(2.0 / (r - l));
    o.m[5] = (float)(2.0 / (t - b));
    o.m[10] = (float)(-2.0 / (f - n));
    o.m[12] = (float)(-(r + l) / (r - l));
    o.m[13] = (float)(-(t + b) / (t - b));
    o.m[14] = (float)(-(f + n) / (f - n));
    mult(&o);
}

/* --------------------------------------------------------------- simple */

static unsigned char *cap(GLenum c)
{
    switch (c) {
    case E_BLEND:        return &S.blend;
    case E_DEPTH_TEST:   return &S.depth_test;
    case E_CULL_FACE:    return &S.cull;
    case E_ALPHA_TEST:   return &S.alpha_test;
    case E_TEXTURE_2D:   return &S.texture;
    case E_SCISSOR_TEST: return &S.scissor;
    }
    return NULL;                        /* fog, lighting, ...: off anyway */
}

void ff_glEnable(GLenum c) { unsigned char *p = cap(c); if (p) *p = 1; }
void ff_glDisable(GLenum c) { unsigned char *p = cap(c); if (p) *p = 0; }

static carray *arr(GLenum a)
{
    return a == E_VERTEX_ARRAY ? &g_va : a == E_COLOR_ARRAY ? &g_ca
         : a == E_TEXTURE_COORD_ARRAY ? &g_ta : a == E_NORMAL_ARRAY ? &g_na : NULL;
}
void ff_glEnableClientState(GLenum a) { carray *p = arr(a); if (p) p->on = 1; }
void ff_glDisableClientState(GLenum a) { carray *p = arr(a); if (p) p->on = 0; }

static void set_array(carray *a, GLint n, GLenum t, GLsizei s, const GLvoid *p)
{
    a->size = n; a->type = t; a->stride = s; a->p = (const unsigned char *)p;
}
void ff_glVertexPointer(GLint n, GLenum t, GLsizei s, const GLvoid *p) { set_array(&g_va, n, t, s, p); }
void ff_glColorPointer(GLint n, GLenum t, GLsizei s, const GLvoid *p) { set_array(&g_ca, n, t, s, p); }
void ff_glTexCoordPointer(GLint n, GLenum t, GLsizei s, const GLvoid *p) { set_array(&g_ta, n, t, s, p); }
void ff_glNormalPointer(GLenum t, GLsizei s, const GLvoid *p) { set_array(&g_na, 3, t, s, p); }

void ff_glAlphaFunc(GLenum f, GLclampf r) { S.alpha_func = f; S.alpha_ref = r; }
void ff_glBlendFunc(GLenum s, GLenum d) { S.src = s; S.dst = d; }
void ff_glCullFace(GLenum m) { S.cull_mode = m; }
void ff_glDepthMask(GLboolean f) { S.depth_mask = f != 0; }
void ff_glColorMask(GLboolean r, GLboolean g, GLboolean b, GLboolean a)
{
    S.mask[0] = r != 0; S.mask[1] = g != 0; S.mask[2] = b != 0; S.mask[3] = a != 0;
}
void ff_glClearColor(GLclampf r, GLclampf g, GLclampf b, GLclampf a)
{
    S.clear[0] = r; S.clear[1] = g; S.clear[2] = b; S.clear[3] = a;
}
void ff_glColor4f(GLfloat r, GLfloat g, GLfloat b, GLfloat a)
{
    S.color[0] = r; S.color[1] = g; S.color[2] = b; S.color[3] = a;
}
void ff_glColor3f(GLfloat r, GLfloat g, GLfloat b) { ff_glColor4f(r, g, b, 1.0f); }
void ff_glTexCoord2f(GLfloat s, GLfloat t) { S.tc[0] = s; S.tc[1] = t; }
void ff_glShadeModel(GLenum m) { S.shade = m; }
void ff_glLineWidth(GLfloat w) { S.line = w; }
void ff_glHint(GLenum t, GLenum m) { (void)t; (void)m; }
void ff_glFogf(GLenum p, GLfloat v) { (void)p; (void)v; }
void ff_glFogfv(GLenum p, const GLfloat *v) { (void)p; (void)v; }
void ff_glFogi(GLenum p, GLint v) { (void)p; (void)v; }
void ff_glPolygonOffset(GLfloat f, GLfloat u) { (void)f; (void)u; }
GLenum ff_glGetError(void) { return 0; }
void ff_glViewport(GLint x, GLint y, GLsizei w, GLsizei h)
{
    S.viewport[0] = x; S.viewport[1] = y; S.viewport[2] = w; S.viewport[3] = h;
}
void ff_glScissor(GLint x, GLint y, GLsizei w, GLsizei h)
{
    S.box[0] = x; S.box[1] = y; S.box[2] = w; S.box[3] = h;
}
void ff_glPixelStorei(GLenum p, GLint v)
{
    if (p == E_PACK_ALIGNMENT) g_pack = v;
    else if (p == E_UNPACK_ALIGNMENT) g_unpack = v;
}
void ff_glTexEnvf(GLenum t, GLenum p, GLfloat v)
{
    if (t == E_TEXTURE_ENV && p == E_TEXTURE_ENV_MODE)
        S.env = (GLenum)v;
}
void ff_glTexEnvi(GLenum t, GLenum p, GLint v) { ff_glTexEnvf(t, p, (GLfloat)v); }

/* GL_ALL_ATTRIB_BITS or not, all of it: the debug menu is the one caller */
void ff_glPushAttrib(GLbitfield m)
{
    (void)m;
    if (g_nattr < 8)
        g_attr[g_nattr++] = S;
}
void ff_glPopAttrib(void)
{
    if (g_nattr > 0) {
        S = g_attr[--g_nattr];
        g_mvp_dirty = 1;
    }
}

void ff_glFinish(void)
{
    scene_flush();
    if (B && B->finish)
        B->finish();
}

/* ------------------------------------------------------------- textures */

static ff_tex *tex(GLuint name, int make)
{
    if (name == 0)
        return NULL;
    if ((int)name >= g_ntex) {
        int n;
        if (!make)
            return NULL;
        n = g_ntex ? g_ntex : 256;
        while (n <= (int)name)
            n *= 2;
        {
            ff_tex *more = (ff_tex *)realloc(g_tex, (size_t)n * sizeof *g_tex);
            if (!more)
                return NULL;
            g_tex = more;
        }
        memset(g_tex + g_ntex, 0, (size_t)(n - g_ntex) * sizeof *g_tex);
        g_ntex = n;
    }
    if (!g_tex[name].used) {
        if (!make)
            return NULL;
        memset(&g_tex[name], 0, sizeof g_tex[name]);
        g_tex[name].used = 1;
        g_tex[name].min = E_NEAREST_MIPMAP_LINEAR;   /* GL's defaults */
        g_tex[name].mag = E_LINEAR;
        g_tex[name].ws = g_tex[name].wt = E_REPEAT;
        g_tex[name].aniso = 1.0f;
    }
    return &g_tex[name];
}

void ff_glGenTextures(GLsizei n, GLuint *t)
{
    int i;
    for (i = 0; i < n; i++) {
        while (tex((GLuint)g_tex_next, 0))
            g_tex_next++;
        t[i] = (GLuint)g_tex_next;
        tex(t[i], 1);
        g_tex_next++;
    }
}

static void held_flush(const ff_tex *x);

void ff_glDeleteTextures(GLsizei n, const GLuint *t)
{
    int i;
    for (i = 0; i < n; i++) {
        ff_tex *x = tex(t[i], 0);
        if (!x)
            continue;
        if (x->handle && B) {
            scene_flush();              /* a held draw may use it */
            B->tex_free(x->handle);
        }
        x->used = 0;
        x->handle = 0;
        if (S.bound == t[i])
            S.bound = 0;
    }
}

void ff_glBindTexture(GLenum target, GLuint name)
{
    (void)target;
    S.bound = name;
    tex(name, 1);
}

void ff_glTexParameteri(GLenum t, GLenum p, GLint v)
{
    ff_tex *x = tex(S.bound, 1);
    (void)t;
    if (!x)
        return;
    switch (p) {
    case E_TEXTURE_MIN_FILTER: x->min = (GLenum)v; break;
    case E_TEXTURE_MAG_FILTER: x->mag = (GLenum)v; break;
    case E_TEXTURE_WRAP_S: x->ws = (GLenum)v; break;
    case E_TEXTURE_WRAP_T: x->wt = (GLenum)v; break;
    case E_GENERATE_MIPMAP: x->gen_mip = v != 0; break;
    case E_TEXTURE_MAX_ANISOTROPY: x->aniso = (float)v; break;
    }
}

void ff_glTexParameterf(GLenum t, GLenum p, GLfloat v)
{
    if (p == E_TEXTURE_MAX_ANISOTROPY) {
        ff_tex *x = tex(S.bound, 1);
        if (x)
            x->aniso = v;
        return;
    }
    ff_glTexParameteri(t, p, (GLint)v);
}

/* the pixels as RGBA bytes, whatever they came as */
static unsigned char *to_rgba(int w, int h, GLenum f, GLenum type, const void *p, int align)
{
    unsigned char *o = (unsigned char *)calloc((size_t)w * h, 4);
    const unsigned char *s = (const unsigned char *)p;
    int x, y, bpp, row;

    if (!o || !p)
        return o;
    if (type == E_UNSIGNED_BYTE)
        bpp = f == E_RGBA || f == E_BGRA ? 4 : f == E_RGB ? 3 : f == E_LUMINANCE_ALPHA ? 2 : 1;
    else
        bpp = 2;
    row = w * bpp;
    if (align > 1)
        row = (row + align - 1) / align * align;
#pragma omp parallel for private(x) if ((long long)w * h > 262144)
    for (y = 0; y < h; y++) {
        const unsigned char *r = s + (size_t)y * row;
        unsigned char *d = o + (size_t)y * w * 4;
        for (x = 0; x < w; x++, d += 4) {
            if (type == E_UNSIGNED_BYTE) {
                const unsigned char *q = r + x * bpp;
                switch (f) {
                case E_RGBA: d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = q[3]; break;
                case E_BGRA: d[0] = q[2]; d[1] = q[1]; d[2] = q[0]; d[3] = q[3]; break;
                case E_RGB: d[0] = q[0]; d[1] = q[1]; d[2] = q[2]; d[3] = 255; break;
                case E_LUMINANCE_ALPHA: d[0] = d[1] = d[2] = q[0]; d[3] = q[1]; break;
                case E_ALPHA: d[0] = d[1] = d[2] = 255; d[3] = q[0]; break;
                default: d[0] = d[1] = d[2] = q[0]; d[3] = 255; break;
                }
            } else {
                unsigned v = r[x * 2] | (r[x * 2 + 1] << 8);
                if (type == E_UNSIGNED_SHORT_5_6_5) {
                    d[0] = (unsigned char)((v >> 11) * 255 / 31); d[1] = (unsigned char)(((v >> 5) & 63) * 255 / 63);
                    d[2] = (unsigned char)((v & 31) * 255 / 31); d[3] = 255;
                } else if (type == E_UNSIGNED_SHORT_4_4_4_4) {
                    d[0] = (unsigned char)((v >> 12) * 17); d[1] = (unsigned char)(((v >> 8) & 15) * 17);
                    d[2] = (unsigned char)(((v >> 4) & 15) * 17); d[3] = (unsigned char)((v & 15) * 17);
                } else {
                    d[0] = (unsigned char)((v >> 11) * 255 / 31); d[1] = (unsigned char)(((v >> 6) & 31) * 255 / 31);
                    d[2] = (unsigned char)(((v >> 1) & 31) * 255 / 31); d[3] = (v & 1) ? 255 : 0;
                }
            }
        }
    }
    return o;
}

/* ENHANCED LIGHTING's relief, the strength a texture's slopes are drawn
 * with. The shader makes a normal map of every texture as it draws (as
 * NormalmapGenerator does offline: the texture's brightness taken as a
 * height, its Sobel slopes the normal's tilt, plus the slopes two mip
 * levels down for the large shapes) -- the game's own and a pack's alike.
 * Here, once a texture is loaded: how steep its slopes are on average, so
 * each is given a strength that brings it to the same depth (a flat iPhone
 * texture as a busy HD one). A texture with next to no slopes (a flat
 * colour, a gradient) is given none: it would show noise. The luminance and
 * the slopes are the shader's: Rec. 601 weights, a Sobel over 8. */
#define BUMP_DEPTH 0.22f                /* the mean slope every texture is brought to */
#define BUMP_FLAT 0.002f                /* under this mean, none */
#define BUMP_MAX 24.0f
#define BUMP_STAGE 1.5f                 /* the stage's (Mary: 2 was too much) */
#define BUMP_FIGHTER 0.15f              /* a fighter's: a minimum, softer still (Mary) */

static float tex_bump(const unsigned char *px, int w, int h)
{
    int step = (w > h ? w : h) / 128, x, y, n = 0;
    double sum = 0.0;

    if (w < 8 || h < 8)
        return 0.0f;
    if (step < 1)
        step = 1;
#define LUM(xx, yy) (0.299f * px[((yy) * w + (xx)) * 4] + 0.587f * px[((yy) * w + (xx)) * 4 + 1]                    + 0.114f * px[((yy) * w + (xx)) * 4 + 2])
    for (y = 1; y < h - 1; y += step)
        for (x = 1; x < w - 1; x += step) {
            float gx = (LUM(x + 1, y - 1) + 2.0f * LUM(x + 1, y) + LUM(x + 1, y + 1))
                     - (LUM(x - 1, y - 1) + 2.0f * LUM(x - 1, y) + LUM(x - 1, y + 1));
            float gy = (LUM(x - 1, y + 1) + 2.0f * LUM(x, y + 1) + LUM(x + 1, y + 1))
                     - (LUM(x - 1, y - 1) + 2.0f * LUM(x, y - 1) + LUM(x + 1, y - 1));
            if (px[(y * w + x) * 4 + 3] < 128)
                continue;               /* cut out: its edge is not relief */
            sum += sqrt((double)gx * gx + (double)gy * gy) * (0.125 / 255.0);
            n++;
        }
#undef LUM
    if (n < 16 || sum / n < BUMP_FLAT)
        return 0.0f;
    sum = BUMP_DEPTH / (sum / n);
    return (float)(sum > BUMP_MAX ? BUMP_MAX : sum);
}

/* DYNAMIC LIGHTS: a texture's mean colour, linear, weighted by its alpha
 * (a glow's black or see-through edge is not its colour) */
static void tex_avg(const unsigned char *px, int w, int h, float out[3])
{
    int step = (w > h ? w : h) / 64, x, y, k;
    double a[3] = { 0, 0, 0 }, n = 0;

    if (step < 1)
        step = 1;
    for (y = 0; y < h; y += step)
        for (x = 0; x < w; x += step) {
            const unsigned char *q = px + ((size_t)y * w + x) * 4;
            double wt = q[3] / 255.0;
            for (k = 0; k < 3; k++)
                a[k] += pow(q[k] / 255.0, 2.2) * wt;
            n += wt;
        }
    for (k = 0; k < 3; k++)
        out[k] = n > 0 ? (float)(a[k] / n) : 0.0f;
}

int rgl_want_mips;                      /* rgl.h */
int rgl_strands;                        /* rgl.h */

static int wants_mips(const ff_tex *x)
{
    return x->gen_mip || (x->min != E_NEAREST && x->min != E_LINEAR);
}

#define MAX_LEVELS 16

void ff_glTexImage2D(GLenum t, GLint level, GLint internal, GLsizei w, GLsizei h,
                     GLint border, GLenum f, GLenum type, const GLvoid *p)
{
    ff_tex *x = tex(S.bound, 1);
    unsigned char *lv[MAX_LEVELS];
    /* RGBA bytes already: read where they are, no copy (2026-12-25: half a
     * second of the menus' load was that copy) */
    const int as_is = p && f == E_RGBA && type == E_UNSIGNED_BYTE;
    int n = 1, i;

    (void)t; (void)internal; (void)border;
    if (!x || !B || level != 0 || w <= 0 || h <= 0)
        return;
    double tp0 = rgl_now_ms(), tp1, tp2, tp3;
    lv[0] = as_is ? (unsigned char *)(uintptr_t)p : to_rgba(w, h, f, type, p, g_unpack);
    if (!lv[0])
        return;
    /* ENHANCED LIGHTING makes the levels of every texture, asked for or
     * not: the 3D scene samples them (submit), so a far wall's fine
     * pattern does not break into moire (Mary) */
    if (wants_mips(x) || rgl_shadows || rgl_want_mips) {
        /* each level a 2x2 box of the one above; odd sizes keep the edge */
        int cw = w, ch = h;
        while ((cw > 1 || ch > 1) && n < MAX_LEVELS) {
            int nw = cw > 1 ? cw / 2 : 1, nh = ch > 1 ? ch / 2 : 1, xx, yy, k;
            const unsigned char *s = lv[n - 1];
            unsigned char *d = (unsigned char *)malloc((size_t)nw * nh * 4);
            if (!d)
                break;
            if (!(cw & 1) && !(ch & 1)) {
                /* 0.5.2: even sizes (nearly all), with no edge clamps -- a
                 * 4096x4096 HD sheet's levels took 59 ms through the
                 * general loop below */
#pragma omp parallel for private(xx) if ((long long)nw * nh > 65536)
                for (yy = 0; yy < nh; yy++) {
                    const unsigned char *r0 = s + (size_t)(yy * 2) * cw * 4;
                    const unsigned char *r1 = r0 + (size_t)cw * 4;
                    unsigned char *o = d + (size_t)yy * nw * 4;
                    for (xx = 0; xx < nw * 4; xx += 4) {
                        const unsigned char *a = r0 + xx * 2, *c = r1 + xx * 2;
                        o[xx]     = (unsigned char)((a[0] + a[4] + c[0] + c[4] + 2) >> 2);
                        o[xx + 1] = (unsigned char)((a[1] + a[5] + c[1] + c[5] + 2) >> 2);
                        o[xx + 2] = (unsigned char)((a[2] + a[6] + c[2] + c[6] + 2) >> 2);
                        o[xx + 3] = (unsigned char)((a[3] + a[7] + c[3] + c[7] + 2) >> 2);
                    }
                }
                lv[n++] = d;
                cw = nw;
                ch = nh;
                continue;
            }
            for (yy = 0; yy < nh; yy++)
                for (xx = 0; xx < nw; xx++) {
                    int x0 = xx * 2 < cw ? xx * 2 : cw - 1, x1 = xx * 2 + 1 < cw ? xx * 2 + 1 : cw - 1;
                    int y0 = yy * 2 < ch ? yy * 2 : ch - 1, y1 = yy * 2 + 1 < ch ? yy * 2 + 1 : ch - 1;
                    for (k = 0; k < 4; k++)
                        d[(yy * nw + xx) * 4 + k] = (unsigned char)((
                            s[(y0 * cw + x0) * 4 + k] + s[(y0 * cw + x1) * 4 + k]
                          + s[(y1 * cw + x0) * 4 + k] + s[(y1 * cw + x1) * 4 + k] + 2) / 4);
                }
            lv[n++] = d;
            cw = nw;
            ch = nh;
        }
    }
    tp1 = rgl_now_ms();
    held_flush(x);                      /* held draws see the texture as it was */
    if (!x->handle)
        x->handle = B->tex_new();
    B->tex_image(x->handle, w, h, n, (const unsigned char *const *)lv);
    tp2 = rgl_now_ms();
    x->w = w;
    x->h = h;
    x->levels = n;
    x->bump = tex_bump(lv[0], w, h);
    tex_avg(lv[0], w, h, x->avg);
    tp3 = rgl_now_ms();
    if (getenv("UMK3_LOG_LOADS") && tp3 - tp0 > 5.0)
        printf("upload %dx%d: levels %.0f ms, backend %.0f ms, bump %.0f ms\n",
               w, h, tp1 - tp0, tp2 - tp1, tp3 - tp2);
    x->subbed = 0;
    for (i = as_is; i < n; i++)
        free(lv[i]);
}

/* a picture compressed already, all its levels one after another (godot/bc7.gd) */
int rgl_tex_bc7(int w, int h, int n, const unsigned char *px, float bump, const float avg[3])
{
    ff_tex *x = tex(S.bound, 1);
    const unsigned char *lv[MAX_LEVELS];
    int i, lw = w, lh = h;

    if (!x || !B || n < 1 || n > MAX_LEVELS)
        return 0;
    for (i = 0; i < n; i++) {
        lv[i] = px;
        px += (size_t)((lw + 3) / 4) * ((lh + 3) / 4) * 16;
        lw = lw > 1 ? lw / 2 : 1;
        lh = lh > 1 ? lh / 2 : 1;
    }
    held_flush(x);
    if (!x->handle)
        x->handle = B->tex_new();
    B->tex_image(x->handle, w, h, -n, lv);
    x->w = w;
    x->h = h;
    x->levels = n;
    x->bump = bump;
    for (i = 0; i < 3; i++)
        x->avg[i] = avg[i];
    x->subbed = 0;
    return 1;
}

void ff_glTexSubImage2D(GLenum t, GLint level, GLint x0, GLint y0, GLsizei w, GLsizei h,
                        GLenum f, GLenum type, const GLvoid *p)
{
    ff_tex *x = tex(S.bound, 0);
    unsigned char *px;

    (void)t;
    if (!x || !x->handle || !B || level != 0 || w <= 0 || h <= 0)
        return;
    px = to_rgba(w, h, f, type, p, g_unpack);
    x->subbed = 1;
    held_flush(x);
    if (px)
        B->tex_sub(x->handle, x0, y0, w, h, px);
    free(px);
}

/* glGenerateMipmap: the levels were made with the upload already */
static void FBAPI ff_glGenerateMipmap(GLenum t) { (void)t; }

/* ------------------------------------------------------ framebuffers */

static int cur_target(GLuint fb)
{
    return fb && (int)fb < g_nfb && g_fb[fb].used ? g_fb[fb].target : 0;
}

static void grow(void **a, int *n, int need, size_t sz)
{
    if (need < *n)
        return;
    {
        int m = *n ? *n : 16;
        while (m <= need)
            m *= 2;
        *a = realloc(*a, (size_t)m * sz);
        memset((char *)*a + (size_t)*n * sz, 0, (size_t)(m - *n) * sz);
        *n = m;
    }
}

static void FBAPI ff_glGenFramebuffers(GLsizei n, GLuint *o)
{
    int i;
    for (i = 0; i < n; i++) {
        grow((void **)&g_fb, &g_nfb, g_fb_next, sizeof *g_fb);
        memset(&g_fb[g_fb_next], 0, sizeof *g_fb);
        g_fb[g_fb_next].used = 1;
        o[i] = (GLuint)g_fb_next++;
    }
}

static void FBAPI ff_glGenRenderbuffers(GLsizei n, GLuint *o)
{
    int i;
    for (i = 0; i < n; i++) {
        grow((void **)&g_rb, &g_nrb, g_rb_next, sizeof *g_rb);
        memset(&g_rb[g_rb_next], 0, sizeof *g_rb);
        g_rb[g_rb_next].used = 1;
        o[i] = (GLuint)g_rb_next++;
    }
}

static void FBAPI ff_glDeleteFramebuffers(GLsizei n, const GLuint *o)
{
    int i;
    scene_flush();
    for (i = 0; i < n; i++)
        if (o[i] && (int)o[i] < g_nfb && g_fb[o[i]].used) {
            if (g_fb[o[i]].target && B)
                B->target_free(g_fb[o[i]].target);
            g_fb[o[i]].used = 0;
            if (g_draw_fb == o[i]) { g_draw_fb = 0; if (B) B->target_use(0); }
            if (g_read_fb == o[i]) g_read_fb = 0;
        }
}

static void FBAPI ff_glDeleteRenderbuffers(GLsizei n, const GLuint *o)
{
    int i;
    for (i = 0; i < n; i++)
        if (o[i] && (int)o[i] < g_nrb)
            g_rb[o[i]].used = 0;
}

/* the backend's target for a framebuffer, made once it has its colour */
static int make_target(GLuint fb)
{
    ff_fb *f;
    ff_rb *c, *d;

    if (!fb || (int)fb >= g_nfb || !g_fb[fb].used)
        return 0;
    f = &g_fb[fb];
    if (f->made)
        return f->target;
    c = f->color && (int)f->color < g_nrb ? &g_rb[f->color] : NULL;
    d = f->depth && (int)f->depth < g_nrb ? &g_rb[f->depth] : NULL;
    if (!c || c->w <= 0 || c->h <= 0 || !B)
        return 0;
    f->target = B->target_new(c->w, c->h, c->samples, d != NULL);
    f->made = 1;
    return f->target;
}

static void FBAPI ff_glBindFramebuffer(GLenum t, GLuint fb)
{
    if (t == E_FRAMEBUFFER || t == E_DRAW_FRAMEBUFFER) {
        if (fb != g_draw_fb)
            scene_flush();              /* held draws go where they were made */
        g_draw_fb = fb;
        if (B)
            B->target_use(fb ? make_target(fb) : 0);
    }
    if (t == E_FRAMEBUFFER || t == E_READ_FRAMEBUFFER)
        g_read_fb = fb;
}

static void FBAPI ff_glBindRenderbuffer(GLenum t, GLuint rb) { (void)t; g_bound_rb = rb; }

static void FBAPI ff_glRenderbufferStorageMultisample(GLenum t, GLsizei samples, GLenum fmt,
                                                      GLsizei w, GLsizei h)
{
    (void)t;
    if (!g_bound_rb || (int)g_bound_rb >= g_nrb)
        return;
    g_rb[g_bound_rb].fmt = fmt;
    g_rb[g_bound_rb].samples = samples;
    g_rb[g_bound_rb].w = w;
    g_rb[g_bound_rb].h = h;
}

static void FBAPI ff_glRenderbufferStorage(GLenum t, GLenum fmt, GLsizei w, GLsizei h)
{
    ff_glRenderbufferStorageMultisample(t, 0, fmt, w, h);
}

static void FBAPI ff_glFramebufferRenderbuffer(GLenum t, GLenum att, GLenum rt, GLuint rb)
{
    GLuint fb = t == E_READ_FRAMEBUFFER ? g_read_fb : g_draw_fb;
    (void)rt;
    if (!fb || (int)fb >= g_nfb)
        return;
    if (att == E_COLOR_ATTACHMENT0)
        g_fb[fb].color = rb;
    else if (att == E_DEPTH_ATTACHMENT || att == E_DEPTH_STENCIL_ATTACHMENT)
        g_fb[fb].depth = rb;
    if (g_fb[fb].made && g_fb[fb].target && B) {
        scene_flush();
        B->target_free(g_fb[fb].target);
    }
    g_fb[fb].made = 0;
    g_fb[fb].target = 0;
}

static GLenum FBAPI ff_glCheckFramebufferStatus(GLenum t)
{
    GLuint fb = t == E_READ_FRAMEBUFFER ? g_read_fb : g_draw_fb;
    int tg;

    if (!fb)
        return E_FRAMEBUFFER_COMPLETE;
    tg = make_target(fb);
    if (!tg)
        return E_FRAMEBUFFER_UNSUPPORTED;
    if (fb == g_draw_fb && B)
        B->target_use(tg);
    return E_FRAMEBUFFER_COMPLETE;
}

static void FBAPI ff_glBlitFramebuffer(GLint sx0, GLint sy0, GLint sx1, GLint sy1,
                                       GLint dx0, GLint dy0, GLint dx1, GLint dy1,
                                       GLbitfield mask, GLenum filter)
{
    rgl_rect a, b;

    if (!B || !(mask & E_COLOR_BUFFER_BIT))
        return;
    a.x = sx0; a.y = sy0; a.w = sx1 - sx0; a.h = sy1 - sy0;
    b.x = dx0; b.y = dy0; b.w = dx1 - dx0; b.h = dy1 - dy0;
    scene_flush();
    B->blit(cur_target(g_read_fb), &a, cur_target(g_draw_fb), &b, filter == E_LINEAR);
}

void *rgl_ff_proc(const char *name)
{
    static const struct { const char *n; void *p; } k[] = {
        { "glGenFramebuffers", (void *)ff_glGenFramebuffers },
        { "glGenRenderbuffers", (void *)ff_glGenRenderbuffers },
        { "glDeleteFramebuffers", (void *)ff_glDeleteFramebuffers },
        { "glDeleteRenderbuffers", (void *)ff_glDeleteRenderbuffers },
        { "glBindFramebuffer", (void *)ff_glBindFramebuffer },
        { "glBindRenderbuffer", (void *)ff_glBindRenderbuffer },
        { "glRenderbufferStorage", (void *)ff_glRenderbufferStorage },
        { "glRenderbufferStorageMultisample", (void *)ff_glRenderbufferStorageMultisample },
        { "glFramebufferRenderbuffer", (void *)ff_glFramebufferRenderbuffer },
        { "glCheckFramebufferStatus", (void *)ff_glCheckFramebufferStatus },
        { "glBlitFramebuffer", (void *)ff_glBlitFramebuffer },
        { "glGenerateMipmap", (void *)ff_glGenerateMipmap },
    };
    size_t i;

    for (i = 0; i < sizeof k / sizeof k[0]; i++)
        if (strcmp(k[i].n, name) == 0)
            return k[i].p;
    return NULL;
}

/* ---------------------------------------------------------------- reads */

/* only rgl_post.c's OpenGL path copies from the window; the backends have
 * nothing to copy from, so a call is left as it is (no error) */
void ff_glCopyTexSubImage2D(GLenum t, GLint level, GLint xo, GLint yo,
                            GLint x, GLint y, GLsizei w, GLsizei h)
{
    (void)t; (void)level; (void)xo; (void)yo;
    (void)x; (void)y; (void)w; (void)h;
}

static void target_size(int target, int *w, int *h)
{
    *w = *h = 0;
    if (B)
        B->target_size(target, w, h);
}

void ff_glReadPixels(GLint x, GLint y, GLsizei w, GLsizei h, GLenum f, GLenum type, GLvoid *p)
{
    unsigned char *px, *o = (unsigned char *)p;
    rgl_rect r;
    int row, bpp, i, j;

    if (!B || !p || w <= 0 || h <= 0 || type != E_UNSIGNED_BYTE)
        return;
    px = (unsigned char *)malloc((size_t)w * h * 4);
    if (!px)
        return;
    r.x = x; r.y = y; r.w = w; r.h = h;
    scene_flush();
    B->read(cur_target(g_read_fb), &r, px);
    bpp = f == E_RGB ? 3 : 4;
    row = w * bpp;
    if (g_pack > 1)
        row = (row + g_pack - 1) / g_pack * g_pack;
    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++) {
            const unsigned char *s = px + ((size_t)j * w + i) * 4;
            unsigned char *d = o + (size_t)j * row + i * bpp;
            if (f == E_BGRA) { d[0] = s[2]; d[1] = s[1]; d[2] = s[0]; d[3] = s[3]; }
            else { d[0] = s[0]; d[1] = s[1]; d[2] = s[2]; if (bpp == 4) d[3] = s[3]; }
        }
    free(px);
}

static int cap_query(GLenum p, GLint *v)
{
    unsigned char *c = cap(p);
    carray *a = arr(p);

    if (c) { *v = *c; return 1; }
    if (a) { *v = a->on; return 1; }
    return 0;
}

static void mat_out(const mat4 *m, GLfloat *v) { memcpy(v, m->m, sizeof(mat4)); }

void ff_glGetFloatv(GLenum p, GLfloat *v)
{
    int i;
    switch (p) {
    case E_MODELVIEW_MATRIX: mat_out(&g_mv.s[g_mv.top], v); return;
    case E_PROJECTION_MATRIX: mat_out(&g_pr.s[g_pr.top], v); return;
    case E_TEXTURE_MATRIX: mat_out(&g_tx.s[g_tx.top], v); return;
    case E_CURRENT_COLOR: for (i = 0; i < 4; i++) v[i] = S.color[i]; return;
    case E_COLOR_CLEAR_VALUE: for (i = 0; i < 4; i++) v[i] = S.clear[i]; return;
    case E_MAX_TEXTURE_MAX_ANISOTROPY: v[0] = 16.0f; return;
    }
    {
        GLint t[4] = { 0, 0, 0, 0 };
        extern void ff_glGetIntegerv(GLenum, GLint *);
        ff_glGetIntegerv(p, t);
        v[0] = (GLfloat)t[0];
    }
}

void ff_glGetIntegerv(GLenum p, GLint *v)
{
    int i;

    if (cap_query(p, v))
        return;
    switch (p) {
    case E_VIEWPORT: for (i = 0; i < 4; i++) v[i] = S.viewport[i]; return;
    case E_SCISSOR_BOX: for (i = 0; i < 4; i++) v[i] = S.box[i]; return;
    case E_BLEND_SRC: v[0] = (GLint)S.src; return;
    case E_BLEND_DST: v[0] = (GLint)S.dst; return;
    case E_TEXTURE_BINDING_2D: v[0] = (GLint)S.bound; return;
    case E_MATRIX_MODE: v[0] = (GLint)S.matrix_mode; return;
    case E_CULL_FACE_MODE: v[0] = (GLint)S.cull_mode; return;
    case E_DEPTH_WRITEMASK: v[0] = S.depth_mask; return;
    case E_COLOR_WRITEMASK: for (i = 0; i < 4; i++) v[i] = S.mask[i]; return;
    case E_MAX_TEXTURE_SIZE: v[0] = B ? B->max_texture : 4096; return;
    case E_MAX_SAMPLES: v[0] = B ? B->max_samples : 1; return;
    case E_SAMPLES: v[0] = 0; return;
    case E_PACK_ALIGNMENT: v[0] = g_pack; return;
    case E_UNPACK_ALIGNMENT: v[0] = g_unpack; return;
    }
    v[0] = 0;
}

const GLubyte *ff_glGetString(GLenum n)
{
    static char renderer[256], version[64];

    switch (n) {
    case E_VENDOR: return (const GLubyte *)"UMK3 PC port";
    case E_RENDERER:
        snprintf(renderer, sizeof renderer, "%s (%s)", B && B->device ? B->device() : "?",
                 B ? B->name : "?");
        return (const GLubyte *)renderer;
    case E_VERSION:
        snprintf(version, sizeof version, "1.1 fixed function on %s", B ? B->name : "?");
        return (const GLubyte *)version;
    case E_EXTENSIONS: return (const GLubyte *)"GL_EXT_texture_filter_anisotropic";
    }
    return (const GLubyte *)"";
}

/* --------------------------------------------------------------- clears */

static int draw_rect(rgl_rect *r)
{
    if (!S.scissor)
        return 0;
    r->x = S.box[0]; r->y = S.box[1]; r->w = S.box[2]; r->h = S.box[3];
    return 1;
}

void ff_glClear(GLbitfield m)
{
    rgl_rect r;
    int sc;

    if (!B)
        return;
    sc = draw_rect(&r);
    if (hold_clear(sc ? &r : NULL, (m & E_COLOR_BUFFER_BIT) && (S.mask[0] | S.mask[1] | S.mask[2] | S.mask[3]),
                   S.clear, (m & E_DEPTH_BUFFER_BIT) && S.depth_mask))
        return;
    scene_flush();
    {
        /* DLSS 5's layers: a cleared picture is no layer (alpha 0) until
         * the scene draws over it */
        float c[4];
        memcpy(c, S.clear, sizeof c);
        if (rgl_layers)
            c[3] = 1.0f;
        B->clear(sc ? &r : NULL, (m & E_COLOR_BUFFER_BIT) && (S.mask[0] | S.mask[1] | S.mask[2] | S.mask[3]),
                 c, (m & E_DEPTH_BUFFER_BIT) && S.depth_mask, 1.0f);
    }
}

/* ---------------------------------------------------------------- draws */

static void need_out(int n)
{
    if (n <= g_cout)
        return;
    g_cout = n < 1024 ? 1024 : n * 2;
    g_out = (rgl_vtx *)realloc(g_out, (size_t)g_cout * sizeof *g_out);
}

static float comp(const unsigned char *p, GLenum t, int i)
{
    switch (t) {
    case E_FLOAT: return ((const float *)p)[i];
    case E_SHORT: return (float)((const short *)p)[i];
    case E_UNSIGNED_SHORT: return (float)((const unsigned short *)p)[i];
    case E_BYTE: return (float)((const signed char *)p)[i];
    case E_UNSIGNED_BYTE: return (float)p[i];
    case E_INT: return (float)((const int *)p)[i];
    case E_FIXED: return (float)((const int *)p)[i] / 65536.0f;
    case E_DOUBLE: return (float)((const double *)p)[i];
    }
    return 0.0f;
}

static int tsize(GLenum t)
{
    switch (t) {
    case E_BYTE: case E_UNSIGNED_BYTE: return 1;
    case E_SHORT: case E_UNSIGNED_SHORT: return 2;
    case E_DOUBLE: return 8;
    }
    return 4;
}

static const unsigned char *elem(const carray *a, int i)
{
    int st = a->stride ? a->stride : a->size * tsize(a->type);
    return a->p + (size_t)i * st;
}

static unsigned char ub(float f)
{
    if (f <= 0.0f) return 0;
    if (f >= 1.0f) return 255;
    return (unsigned char)(f * 255.0f + 0.5f);
}

static void update_mvp(void)
{
    if (!g_mvp_dirty)
        return;
    g_mvp = mul(&g_pr.s[g_pr.top], &g_mv.s[g_mv.top]);
    g_mvp_dirty = 0;
}

/* ------------------------------------------------------ REAL-TIME SHADOWS
 *
 * umk3.ini rt_shadows=1 (rgl.h). A shadow map, as CopperCube's: the scene
 * seen from a light, keeping the depth nearest it, and each point drawn
 * darkened when the map has something nearer the light than it is.
 *
 *   the light     a direction, from above and in front of the stage, a
 *                 little from the left (world Z is up, the camera looks
 *                 along +Y): an orthographic view, fitted around the
 *                 fighters with room about them (SHADOW_ROOM), its size
 *                 in steps and its centre on the map's texels, so the
 *                 shadows do not crawl as the fighters move
 *   the casters   the fighters (rgl_shadow_caster, RenderPlayer), each
 *                 with an id of its own, and the stage: every opaque
 *                 triangle of the scene that writes depth, the ones the
 *                 light saw the last time. Their triangles are kept in
 *                 world space as they are drawn, and drawn from the light
 *                 into the map, a SHADOW_SIZE target whose colour holds
 *                 the depth in RGB and the caster's id in A
 *   receivers     every 3D draw of the scene (the camera set by
 *                 LIMEDS_SetCameraOrientation, depth tested, a
 *                 perspective projection; not the HUD): each vertex also
 *                 carries where it is in the map's light, and the shader
 *                 compares (render/shaders: nine texels for a soft edge,
 *                 each against the receiver's own plane so a surface does
 *                 not shadow itself, and faded out at the map's edge)
 *
 * As a shadow map is drawn (LearnOpenGL's "Shadow Mapping"): the light's
 * depth first, then the scene with it, the same frame. The scene's draws
 * are held back (hold_draw) while its camera is on, with their vertices in
 * world space; when something else needs the backend (the HUD's draws, a
 * blit, a texture changing, the frame's end: scene_flush) the map is drawn
 * from the casters held, and then the draws, each vertex put in the map's
 * light. A fighter is not shadowed by its own texels (SMOOTH MODELS casts
 * the base mesh and draws the smoothed one; they differ); by the other
 * fighter's and the stage's it is. World space is the eye space of the
 * scene's camera taken back through the view matrix, captured when the
 * camera is set (rgl_shadow_camera). */
int rgl_shadows;
double rgl_shadow_ms;
double rgl_present_work_ms;             /* rgl.h */
int rgl_shadow_tris;

#define SHADOW_SIZE 4096                /* 64 MB: the fighters' texels as fine as at 2048 */
#define SHADOW_ROOM 3.2f                /* the map's half width, the fighters' radius times */
#define SHADOW_MIN 10.0f                /* and at least this: the stage they stand in */

static struct {
    int scene, caster, ids;             /* the scene's camera; the fighter drawing
                                         * (its id, 0 none), and the ids given */
    int valid, target;                  /* the map holds the held casters; its target */
    int lit;                            /* light is one drawn with, to cull the stage by */
    mat4 inv_view;                      /* world from eye */
    mat4 light;                         /* light clip from world, the map's */
    float sun[3];                       /* towards the map's light, world (CONTACT SHADOWS) */
    float *w;                           /* the casters' triangles, world xyz and id */
    int nw, cw;
} SH;
static int g_sh_on;                     /* this draw: 1 receives, 2 casts too */

/* a scene's draw or clear held back until the map is drawn */
typedef struct {
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;
    rgl_rect vp, sc;
    int tex, has_sc, first, n;
    int ifirst, ni;                     /* an indexed draw's: n vertices, ni indices */
    int clear, color, depth;            /* a clear: what it clears */
    float rgba[4];
} held;
static held *g_held;
static int g_nheld, g_cheld;

/* RTX REFLECTIONS: the scene's camera as its first lit draw had it, and the
 * floor the fighters stand on */
static struct {
    int have;                           /* this frame's camera taken */
    mat4 proj;
    rgl_rect vp;                        /* the 3D viewport, GL's lower left */
    int scene_h;                        /* its target's height */
    int target, w, h;                   /* the mirrored scene */
    int floor_ok;
    float floor_z, cand;
    unsigned seen;                      /* the frame it was last seen in */
    int on;                             /* drawn this frame: the floor reads it */
    unsigned done;                      /* the frame it was drawn in, +1 */
} RF;
static rgl_light_block g_lb_last;       /* lights_build's, for the mirror pass */

static void refl_frame_end(void)
{
    if (RF.on && B) {
        B->reflect_map(0);
        RF.on = 0;
    }
}

static double g_refl_ms[4];             /* port diagnostic (UMK3_LOG_REFL): the floor, the pass, draws, vertices */
static int g_nheld_last;

static void refl_forget(void)
{
    RF.target = 0;
    RF.on = 0;
}
static rgl_vtx *g_hv;                   /* their vertices, s in world space */
static int g_nhv, g_chv;
static unsigned *g_hi;                  /* the indexed ones' indices */
static int g_nhi, g_chi;
static const unsigned *g_sub_idx;       /* submit()'s draw is indexed: these, */
static int g_sub_ni;                    /* this many, into its n vertices */
static int g_sh_proxy;                  /* rgl_shadow_proxy: 1 casts only, 2 never casts */
static mat4 g_shm;                      /* this draw: rgl_vtx.s from the vertex */
static rgl_vtx *g_shv;                  /* the map's vertices */
static int g_cshv;

/* the inverse of a 4x4, 0 when it has none (Cramer's rule, as MESA's
 * gluInvertMatrix) */
static int invert(const mat4 *a, mat4 *out)
{
    const float *m = a->m;
    float v[16], d;
    int i;

    v[0] = m[5] * m[10] * m[15] - m[5] * m[11] * m[14] - m[9] * m[6] * m[15]
         + m[9] * m[7] * m[14] + m[13] * m[6] * m[11] - m[13] * m[7] * m[10];
    v[4] = -m[4] * m[10] * m[15] + m[4] * m[11] * m[14] + m[8] * m[6] * m[15]
         - m[8] * m[7] * m[14] - m[12] * m[6] * m[11] + m[12] * m[7] * m[10];
    v[8] = m[4] * m[9] * m[15] - m[4] * m[11] * m[13] - m[8] * m[5] * m[15]
         + m[8] * m[7] * m[13] + m[12] * m[5] * m[11] - m[12] * m[7] * m[9];
    v[12] = -m[4] * m[9] * m[14] + m[4] * m[10] * m[13] + m[8] * m[5] * m[14]
          - m[8] * m[6] * m[13] - m[12] * m[5] * m[10] + m[12] * m[6] * m[9];
    v[1] = -m[1] * m[10] * m[15] + m[1] * m[11] * m[14] + m[9] * m[2] * m[15]
         - m[9] * m[3] * m[14] - m[13] * m[2] * m[11] + m[13] * m[3] * m[10];
    v[5] = m[0] * m[10] * m[15] - m[0] * m[11] * m[14] - m[8] * m[2] * m[15]
         + m[8] * m[3] * m[14] + m[12] * m[2] * m[11] - m[12] * m[3] * m[10];
    v[9] = -m[0] * m[9] * m[15] + m[0] * m[11] * m[13] + m[8] * m[1] * m[15]
         - m[8] * m[3] * m[13] - m[12] * m[1] * m[11] + m[12] * m[3] * m[9];
    v[13] = m[0] * m[9] * m[14] - m[0] * m[10] * m[13] - m[8] * m[1] * m[14]
          + m[8] * m[2] * m[13] + m[12] * m[1] * m[10] - m[12] * m[2] * m[9];
    v[2] = m[1] * m[6] * m[15] - m[1] * m[7] * m[14] - m[5] * m[2] * m[15]
         + m[5] * m[3] * m[14] + m[13] * m[2] * m[7] - m[13] * m[3] * m[6];
    v[6] = -m[0] * m[6] * m[15] + m[0] * m[7] * m[14] + m[4] * m[2] * m[15]
         - m[4] * m[3] * m[14] - m[12] * m[2] * m[7] + m[12] * m[3] * m[6];
    v[10] = m[0] * m[5] * m[15] - m[0] * m[7] * m[13] - m[4] * m[1] * m[15]
          + m[4] * m[3] * m[13] + m[12] * m[1] * m[7] - m[12] * m[3] * m[5];
    v[14] = -m[0] * m[5] * m[14] + m[0] * m[6] * m[13] + m[4] * m[1] * m[14]
          - m[4] * m[2] * m[13] - m[12] * m[1] * m[6] + m[12] * m[2] * m[5];
    v[3] = -m[1] * m[6] * m[11] + m[1] * m[7] * m[10] + m[5] * m[2] * m[11]
         - m[5] * m[3] * m[10] - m[9] * m[2] * m[7] + m[9] * m[3] * m[6];
    v[7] = m[0] * m[6] * m[11] - m[0] * m[7] * m[10] - m[4] * m[2] * m[11]
         + m[4] * m[3] * m[10] + m[8] * m[2] * m[7] - m[8] * m[3] * m[6];
    v[11] = -m[0] * m[5] * m[11] + m[0] * m[7] * m[9] + m[4] * m[1] * m[11]
          - m[4] * m[3] * m[9] - m[8] * m[1] * m[7] + m[8] * m[3] * m[5];
    v[15] = m[0] * m[5] * m[10] - m[0] * m[6] * m[9] - m[4] * m[1] * m[10]
          + m[4] * m[2] * m[9] + m[8] * m[1] * m[6] - m[8] * m[2] * m[5];
    d = m[0] * v[0] + m[1] * v[4] + m[2] * v[8] + m[3] * v[12];
    if (d == 0.0f)
        return 0;
    for (i = 0; i < 16; i++)
        out->m[i] = v[i] / d;
    return 1;
}

int rgl_layers;                         /* rgl.h */
int rgl_rt_tier;                        /* rgl.h: the DXR tier (rgl_d3d12.c) */
int rgl_rt;                             /* rgl.h: umk3.ini rt= */
int rgl_rt_live;                        /* rgl.h */
int rgl_tess;                           /* rgl.h: umk3.ini tess= */

int rgl_rt_on(void)
{
    return rgl_rt_live && rgl_shadows && B && B->rt_scene;
}

/* RTX: this frame's casting triangles, a group per caster (0 the stage, a
 * fighter from 1), committed to the backend at the frame's end */
#define RT_GEOS 16
#define RT_MAX_TRIS 600000
static float *g_rt_xyz[RT_GEOS];
static int g_rt_n[RT_GEOS], g_rt_cap[RT_GEOS], g_rt_total;

static void rt_add_tri(int g, const rgl_vtx *a, const rgl_vtx *b, const rgl_vtx *c)
{
    float *o;
    if (g_rt_total >= RT_MAX_TRIS)
        return;
    if (g_rt_n[g] >= g_rt_cap[g]) {
        int cap = g_rt_cap[g] ? g_rt_cap[g] * 2 : 4096;
        float *n = (float *)realloc(g_rt_xyz[g], (size_t)cap * 9 * sizeof(float));
        if (!n)
            return;
        g_rt_xyz[g] = n;
        g_rt_cap[g] = cap;
    }
    o = g_rt_xyz[g] + (size_t)g_rt_n[g] * 9;
    memcpy(o, a->p, 3 * sizeof(float));
    memcpy(o + 3, b->p, 3 * sizeof(float));
    memcpy(o + 6, c->p, 3 * sizeof(float));
    g_rt_n[g]++;
    g_rt_total++;
}

static void rt_add(const rgl_vtx *v, int n, const unsigned *idx, int ni, int id)
{
    int g = id < 0 ? 0 : id >= RT_GEOS ? RT_GEOS - 1 : id, i;
    if (idx) {
        for (i = 0; i + 2 < ni; i += 3)
            rt_add_tri(g, &v[idx[i]], &v[idx[i + 1]], &v[idx[i + 2]]);
    } else {
        for (i = 0; i + 2 < n; i += 3)
            rt_add_tri(g, &v[i], &v[i + 1], &v[i + 2]);
    }
}

static void rt_commit(void)
{
    int g;
    if (rgl_rt_on() && g_rt_total)
        B->rt_scene((const float *const *)g_rt_xyz, g_rt_n, RT_GEOS);
    for (g = 0; g < RT_GEOS; g++)
        g_rt_n[g] = 0;
    g_rt_total = 0;
}
/* DLSS 5: the scene's cuts, counted for our AIO build (tools/neural/
 * patch_aio.py), which reads this from the exe by name and resets the neural
 * pass's and DLAA's history when it changes -- else a new round, a load or a
 * camera jump carried the last picture's light for a second or two (Mary) */
#ifdef _WIN32
__declspec(dllexport) volatile long umk3_dlss5_cuts;
#else
volatile long umk3_dlss5_cuts;
#endif
static int g_cam_frame;                 /* the 3D scene's camera was on this frame */
int rgl_in_fight = 1;                   /* rgl.h: a fight is on (game_main.c sets it) */
static int g_scene_cam;                 /* the 3D scene's camera is on (rgl_layers) */

/* ILUMINACION MKX's (below, by lights_build) */
static struct {
    float l[RGL_MAX_LIGHTS][16];
    int n, on, sent;                    /* on: the sheet's handle, for the draws now */
    float boost, mat[9];
    unsigned room;
    int lit;                            /* the stage was last drawn in it */
    int tones, stage;                   /* its table of tones is there; the stage is being drawn */
    mat4 inv, last;                     /* the world from the eye, ENHANCED LIGHTING or not */
} MK;

/* THE FIGHTER GIVEN AWAY: between rgl_catch(1) and rgl_catch(0) what is drawn
 * is kept in place of drawn -- its corners in the world, its triangles, its
 * pictures and its material -- for Godot to draw in a scene of its own
 * (godot/fighter.gd: the character select's, on the Rooftop). */
#define CATCH_DRAWS 60
#define CATCH_HEAD 16
#define CATCH_DRAW 20
static struct {
    int on, nv, ni, nd, cv, ci, covered;
    mat4 inv;
    float *v;                           /* 12 a corner: p u, n v, colour */
    unsigned *i;
    union { int i; float f; } d[CATCH_DRAWS][CATCH_DRAW];
} g_caught[2];                              /* VERSUS shows two */
static int g_caught_at;
#define CA g_caught[g_caught_at]

int rgl_catching(void) { return CA.on; }

/* on: 1 the first fighter, 2 the second */
void rgl_catch(int on)
{
    if (on) {
        g_caught_at = on - 1;
        CA.nv = CA.ni = CA.nd = 0;
        if (!invert(&g_mv.s[g_mv.top], &CA.inv))
            CA.inv = k_ident;
    }
    CA.on = on;
}

void rgl_shadow_camera(int on)
{
    mat4 inv;

    if (on && MK.n && !invert(&g_mv.s[g_mv.top], &MK.inv))
        MK.inv = k_ident;

    g_scene_cam = on;
    if (on)
        g_cam_frame = 1;

    if (on && B && rgl_shadows && B->shadow_map && invert(&g_mv.s[g_mv.top], &inv)) {
        /* another camera (the character select draws each fighter with
         * its own): what the last one held is a scene of its own, with a
         * map of its own -- its world is not this one's */
        if (SH.scene && g_nheld && memcmp(&inv, &SH.inv_view, sizeof inv) != 0) {
            scene_flush();
            SH.lit = 0;
        }
        SH.inv_view = inv;
        SH.scene = 1;
        g_had_scene = 1;
    } else
        SH.scene = 0;
}

void rgl_shadow_caster(int on)
{
    SH.caster = !on ? 0 : SH.ids < 254 ? ++SH.ids : 254;
}

/* a mesh that stands in for another: drawn into the map only (1), the one
 * it stands for drawn but not cast (2), back to normal (0) -- SMOOTH MODELS
 * casts the base mesh, ~2,500 triangles, not the ~60,000 it draws */
void rgl_shadow_proxy(int mode)
{
    g_sh_proxy = mode;
}

int rgl_shadow_active(void)
{
    return B && rgl_shadows && B->shadow_map && SH.scene;
}

/* what this draw does with shadows: casts (a fighter's triangles, or the
 * stage's opaque ones) and receives, receives, or neither; its vertices
 * carry their world position */
static void shadow_prep(int tris)
{
    mat4 w;

    g_sh_on = 0;
    if (CA.on) {
        g_shm = mul(&CA.inv, &g_mv.s[g_mv.top]);
        return;
    }
    if ((MK.on || MK.stage) && !SH.scene) {           /* where he is, all the same */
        if (!g_scene_cam)
            MK.inv = k_ident;
        g_shm = mul(&MK.inv, &g_mv.s[g_mv.top]);
    }
    if (!SH.scene || !S.depth_test || g_pr.s[g_pr.top].m[11] == 0.0f)
        return;
    w = mul(&SH.inv_view, &g_mv.s[g_mv.top]);
    g_shm = w;                          /* into the light when the draw is let go */
    /* the stage casts what is solid: not blended, and not cut out by its
     * alpha (a fence's or a chain's texels: LearnOpenGL's "Blending"), which
     * the map, drawn untextured, would cast as a whole quad */
    g_sh_on = tris && g_sh_proxy != 2
              && (SH.caster || (!S.blend && S.depth_mask && !(S.alpha_test && S.texture))) ? 2 : 1;
}

/* a caster's triangles kept. The stage's are kept only where the light
 * drawn with last saw them (its map's square with a margin, the fighters
 * move; between its near and far), all of them before there is one */
static void shadow_cast(const rgl_vtx *v, int n, int id)
{
    const float *m = SH.light.m;
    int i, k;

    if (SH.nw + n * 4 > SH.cw) {
        int c = (SH.nw + n * 4) * 2;
        float *p = (float *)realloc(SH.w, (size_t)c * sizeof *p);
        if (!p)
            return;
        SH.w = p;
        SH.cw = c;
    }
    if (id || !SH.lit) {                /* every triangle kept: copied, every core */
        int nt = n / 3, t;
        float *dst = SH.w + SH.nw;
#pragma omp parallel for if (nt > 4096)
        for (t = 0; t < nt; t++) {
            int q;
            for (q = 0; q < 3; q++) {
                const rgl_vtx *o = &v[t * 3 + q];
                float *d = dst + (t * 3 + q) * 4;
                d[0] = o->s[0]; d[1] = o->s[1]; d[2] = o->s[2]; d[3] = (float)id;
            }
        }
        SH.nw += nt * 12;
        return;
    }
    for (i = 0; i + 2 < n; i += 3) {
        float w[3][3];
        unsigned out = 0x3f;

        for (k = 0; k < 3; k++) {
            const rgl_vtx *o = &v[i + k];
            const float x = o->s[0], y = o->s[1], z = o->s[2];
            float lx, ly, lz;
            unsigned side = 0;

            w[k][0] = x; w[k][1] = y; w[k][2] = z;
            if (id || !SH.lit)
                continue;
            lx = m[0] * x + m[4] * y + m[8] * z + m[12];
            ly = m[1] * x + m[5] * y + m[9] * z + m[13];
            lz = m[2] * x + m[6] * y + m[10] * z + m[14];
            side |= lx < -1.3f ? 1u : 0u;
            side |= lx > 1.3f ? 2u : 0u;
            side |= ly < -1.3f ? 4u : 0u;
            side |= ly > 1.3f ? 8u : 0u;
            side |= lz < -1.0f ? 16u : 0u;
            side |= lz > 1.0f ? 32u : 0u;
            out &= side;
        }
        if (!id && SH.lit && out)
            continue;
        for (k = 0; k < 3; k++) {
            SH.w[SH.nw++] = w[k][0];
            SH.w[SH.nw++] = w[k][1];
            SH.w[SH.nw++] = w[k][2];
            SH.w[SH.nw++] = (float)id;
        }
    }
}

/* shadow_cast for an indexed draw (a fighter's: every triangle kept, the
 * stage's cull is for id 0), each index's corner, every core */
static void shadow_cast_idx(const rgl_vtx *v, const unsigned *idx, int ni, int id)
{
    int nt = ni / 3, t;
    float *dst;

    if (!id && SH.lit) {                /* not used so; expanded, as before */
        int i;
        rgl_vtx tri[3];
        for (i = 0; i + 2 < ni; i += 3) {
            tri[0] = v[idx[i]]; tri[1] = v[idx[i + 1]]; tri[2] = v[idx[i + 2]];
            shadow_cast(tri, 3, id);
        }
        return;
    }
    if (SH.nw + nt * 12 > SH.cw) {
        int c = (SH.nw + nt * 12) * 2;
        float *p = (float *)realloc(SH.w, (size_t)c * sizeof *p);
        if (!p)
            return;
        SH.w = p;
        SH.cw = c;
    }
    dst = SH.w + SH.nw;
#pragma omp parallel for if (nt > 4096)
    for (t = 0; t < nt; t++) {
        int q;
        for (q = 0; q < 3; q++) {
            const rgl_vtx *o = &v[idx[t * 3 + q]];
            float *d = dst + (t * 3 + q) * 4;
            d[0] = o->s[0]; d[1] = o->s[1]; d[2] = o->s[2]; d[3] = (float)id;
        }
    }
    SH.nw += nt * 12;
}

static void shadow_drop(void)
{
    if (SH.target && B) {
        B->shadow_map(0);
        B->target_free(SH.target);
    }
    SH.target = 0;
    SH.valid = SH.lit = 0;
}

/* ------------------------------------------------------- DYNAMIC LIGHTS
 *
 * ENHANCED LIGHTING's lights (rgl.h rgl_light_block, the shaders' dynamic):
 * added over the game's own light, per pixel, on the stage and the
 * fighters alike. Their first source is what the game draws as light: every
 * additive draw of the scene (a fireball, a glow, sparks, a teleport) is an
 * emissive surface, and each becomes a point light of its own colour where
 * it is -- the texture's mean colour (tex_avg) times the draw's vertex
 * colour -- so a projectile lights the floor and the fighters as it goes
 * (Mary: emissive materials should light with their colour). Draws close
 * together are merged, up to RGL_MAX_LIGHTS. Spot and directional lights
 * use the same block; they come from a stage's or a fighter's lighting file
 * (research/DYNAMIC-LIGHTING.md, phase 4). */
#define EMIT_MAX 128
#define EMIT_RADIUS 6.0f                /* a light reaches its draw's size times this */
#define EMIT_RMIN 2.5f                  /* and at least this far (a fighter is ~3 tall) */
#define EMIT_RMAX 12.0f
#define EMIT_POWER 2.5f

static struct { float p[3], ext, col[3], w, top, tall, half, own; } g_emit[EMIT_MAX];
static int g_nemit;
static long g_lights_log;
static int g_spot[RGL_MAX_LIGHTS];      /* lights_build: this light is a lamp's spot */

/* an additive draw of the scene, n vertices with their world places */
/* a small one -- an eye that glows (skin_mats.c) -- says how far it reaches,
 * world units, and how much of the usual light it is; 0 and 1 the rest */
float rgl_emit_reach, rgl_emit_power = 1.0f;

static void emit_note(const ff_tex *t, const rgl_vtx *v, int n)
{
    float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
    float vc[4] = { 0, 0, 0, 0 }, e;
    int i, k;

    if (n < 3 || g_nemit >= EMIT_MAX || !(rgl_emit_power > 0.0f))
        return;
    for (i = 0; i < n; i++) {
        for (k = 0; k < 3; k++) {
            if (v[i].p[k] < lo[k]) lo[k] = v[i].p[k];
            if (v[i].p[k] > hi[k]) hi[k] = v[i].p[k];
        }
        for (k = 0; k < 4; k++)
            vc[k] += v[i].rgba[k] / 255.0f;
    }
    for (k = 0; k < 4; k++)
        vc[k] /= (float)n;
    if (vc[3] < 0.05f)
        return;                         /* faded out */
    e = 0.0f;
    for (k = 0; k < 3; k++) {
        g_emit[g_nemit].p[k] = (lo[k] + hi[k]) * 0.5f;
        if (hi[k] - lo[k] > e)
            e = hi[k] - lo[k];
        g_emit[g_nemit].col[k] = (t ? t->avg[k] : 1.0f) * powf(vc[k], 2.2f) * rgl_emit_power;
    }
    g_emit[g_nemit].own = rgl_emit_reach;
    g_emit[g_nemit].ext = e * 0.5f;
    g_emit[g_nemit].w = vc[3];
    {
        /* RTX: a glow taller than wide -- a street lamp's light shaft -- is
         * a spot at its top pointing down, as the lamp it hangs from (Mary:
         * "tipo faro"), not a point at its middle lighting sideways */
        float hx = hi[0] - lo[0], hy = hi[1] - lo[1], hz = hi[2] - lo[2];
        float hw = (hx > hy ? hx : hy) * 0.5f;
        g_emit[g_nemit].top = hi[2];
        g_emit[g_nemit].half = hw;
        g_emit[g_nemit].tall = !(rgl_emit_reach > 0.0f) && hz > 1.5f * 2.0f * hw ? hz : 0.0f;
    }
    g_nemit++;
}

/* DYNAMIC LIGHTS' shadows (research/DYNAMIC-LIGHTING.md, phase 5): the
 * strongest point lights (PS_LIGHTS) cast the fighters' shadows, all round,
 * as a cube map would -- six views of 90 degrees (a little over, so the
 * faces overlap and a filter does not run off one) from the light, each
 * into its own tile of one target: three tiles across, two rows a light.
 * Only the fighters cast (their triangles held for the key light's map,
 * an id each), on the stage and on the other fighter; a fighter skips his
 * own (as the key light's map does). The texel is the shadow map's: the
 * depth packed in RGB and the caster in A, so the same shader writes it.
 * The shaders (point_shadow) read it with the same faces, tiles, field of
 * view and near plane: change them together. */
#define PS_LIGHTS 2
#define PS_TILE 512
#define PS_NEAR 0.05f
#define PS_FOV 1.05f                    /* tan of half a face's view */
#define PS_CHUNKS 16                    /* runs of triangles, a core each */

static int g_ps_target;
static float *g_psw;                    /* the fighters' triangles, world xyz and id */
static int g_cpsw;
static rgl_vtx *g_psv;
static int g_cpsv;
static const float k_face_f[6][3] = { { 1, 0, 0 }, { -1, 0, 0 }, { 0, 1, 0 },
                                      { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };
static const float k_face_u[6][3] = { { 0, 0, 1 }, { 0, 0, 1 }, { 0, 0, 1 },
                                      { 0, 0, 1 }, { 0, 1, 0 }, { 0, 1, 0 } };

/* The casters in runs of CAST_RUN vertices, each with the box its fighters'
 * triangles fill (n 0: only the stage's): what the light's box is made of,
 * and which runs a cube face can see at all. Every core. */
#define CAST_RUN 3072
typedef struct { float lo[3], hi[3]; int n; } cast_run;
static cast_run *g_runs;
static int g_cruns, g_nruns;

static void cast_runs(void)
{
    const int n = SH.nw / 4, nr = (n + CAST_RUN - 1) / CAST_RUN;
    int r;

    g_nruns = 0;
    if (nr > g_cruns) {
        cast_run *a = (cast_run *)realloc(g_runs, (size_t)nr * 2 * sizeof *a);
        if (!a)
            return;
        g_runs = a;
        g_cruns = nr * 2;
    }
    g_nruns = nr;
#pragma omp parallel for if (nr > 4)
    for (r = 0; r < nr; r++) {
        float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
        const float *w = SH.w + (size_t)r * CAST_RUN * 4;
        int i, k, m = 0, left = n - r * CAST_RUN;
        if (left > CAST_RUN)
            left = CAST_RUN;
        for (i = 0; i < left; i++, w += 4) {
            if (w[3] == 0.0f)
                continue;
            m++;
            for (k = 0; k < 3; k++) {
                if (w[k] < lo[k]) lo[k] = w[k];
                if (w[k] > hi[k]) hi[k] = w[k];
            }
        }
        memcpy(g_runs[r].lo, lo, sizeof lo);
        memcpy(g_runs[r].hi, hi, sizeof hi);
        g_runs[r].n = m;
    }
}

/* a run wholly outside the face of a cube at `at` that looks along F */
static int run_outside(const cast_run *c, const float at[3], const float *R, const float *U,
                       const float *F, float fr)
{
    float pl[6][4];
    int i, k;

    for (k = 0; k < 3; k++) {           /* inside where the product is over 0 */
        pl[0][k] = F[k];
        pl[1][k] = -F[k];
        pl[2][k] = F[k] * PS_FOV + R[k];
        pl[3][k] = F[k] * PS_FOV - R[k];
        pl[4][k] = F[k] * PS_FOV + U[k];
        pl[5][k] = F[k] * PS_FOV - U[k];
    }
    for (i = 0; i < 6; i++) {
        float d = i == 1 ? fr : 0.0f;
        for (k = 0; k < 3; k++)
            d += pl[i][k] * ((pl[i][k] > 0.0f ? c->hi[k] : c->lo[k]) - at[k]);
        if (d < 0.0f)
            return 1;
    }
    return 0;
}

static void point_shadows(rgl_light_block *b)
{
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    int pick[PS_LIGHTS], np = 0, i, j, k, nv = 0, n = SH.nw / 4;
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;

    if (!B || !B->shadow_map2)
        return;
    B->shadow_map2(0);
    /* the strongest point lights, their power times their reach */
    for (j = 0; j < PS_LIGHTS; j++) {
        int best = -1;
        float bv = 0.0f;
        for (i = 0; i < b->count; i++) {
            float v = b->l[i].col[3] * b->l[i].pos[3] * (b->l[i].cone[3] > 0.0f ? 1000.0f : 1.0f);
            int taken = 0;
            for (k = 0; k < np; k++)
                taken |= pick[k] == i;
            if (!taken && (int)(b->l[i].dir[3] + 0.5f) == RGL_LIGHT_POINT && v > bv) {
                bv = v;
                best = i;
            }
        }
        if (best < 0)
            break;
        pick[np++] = best;
    }
    if (!np)
        return;
    if (B->draw_casters) {              /* the GPU places them: only which runs */
        for (i = 0; i < g_nruns; i++)
            nv += g_runs[i].n;
        if (!nv)
            return;
    } else {
    /* the fighters' triangles among the casters held */
    if (n > g_cpsw) {
        float *a = (float *)realloc(g_psw, (size_t)n * 2 * 4 * sizeof *a);
        if (!a)
            return;
        g_psw = a;
        g_cpsw = n * 2;
    }
    for (i = 0; i + 2 < n; i += 3)
        if (SH.w[i * 4 + 3] != 0.0f) {
            memcpy(g_psw + nv * 4, SH.w + i * 4, 12 * sizeof(float));
            nv += 3;
        }
    if (!nv)
        return;
    if (nv > g_cpsv) {
        rgl_vtx *a = (rgl_vtx *)realloc(g_psv, (size_t)nv * 2 * sizeof *a);
        if (!a)
            return;
        g_psv = a;
        g_cpsv = nv * 2;
    }
    }
    if (!g_ps_target) {
        g_ps_target = B->target_new(3 * PS_TILE, 2 * PS_LIGHTS * PS_TILE, 1, 1);
        if (!g_ps_target)
            return;
        printf("dynamic lights: point shadows on, %dx%d\n", 3 * PS_TILE, 2 * PS_LIGHTS * PS_TILE);
    }
    B->target_use(g_ps_target);
    B->clear(NULL, 1, white, 1, 1.0f);
    memset(&p, 0, sizeof p);
    p.topo = RGL_TRIS;
    p.depth_test = p.depth_write = 1;
    p.cull = RGL_CULL_NONE;
    p.mask = 15;
    memset(&f, 0, sizeof f);
    f.tex_mode = RGL_TEX_NONE;
    f.shadow = RGL_SHADOW_DEPTH;
    memset(&sm, 0, sizeof sm);
    sm.aniso = 1;
    for (j = 0; j < np; j++) {
        rgl_light *l = &b->l[pick[j]];
        const float fr = l->pos[3] > PS_NEAR * 2.0f ? l->pos[3] : PS_NEAR * 2.0f;
        const float A = -(fr + PS_NEAR) / (fr - PS_NEAR), Bc = -2.0f * fr * PS_NEAR / (fr - PS_NEAR);
        int fc;
        for (fc = 0; fc < 6; fc++) {
            const float *F = k_face_f[fc], *U = k_face_u[fc];
            float R[3];
            rgl_rect vp;
            /* R = U x -F: the face's right, so (R, U, -F) is a camera */
            R[0] = -(U[1] * F[2] - U[2] * F[1]);
            R[1] = -(U[2] * F[0] - U[0] * F[2]);
            R[2] = -(U[0] * F[1] - U[1] * F[0]);
            vp.x = (fc % 3) * PS_TILE;
            vp.y = (j * 2 + fc / 3) * PS_TILE;
            vp.w = vp.h = PS_TILE;
            if (B->draw_casters) {
                float m[16];
                const float *at = l->pos;
                for (k = 0; k < 3; k++) {
                    m[k * 4 + 0] = R[k] / PS_FOV;
                    m[k * 4 + 1] = U[k] / PS_FOV;
                    m[k * 4 + 2] = -A * F[k];
                    m[k * 4 + 3] = F[k];
                }
                m[12] = -(R[0] * at[0] + R[1] * at[1] + R[2] * at[2]) / PS_FOV;
                m[13] = -(U[0] * at[0] + U[1] * at[1] + U[2] * at[2]) / PS_FOV;
                m[15] = -(F[0] * at[0] + F[1] * at[1] + F[2] * at[2]);
                m[14] = -A * m[15] + Bc;
                for (i = 0; i < g_nruns; i = k + 1) {
                    for (k = i; k < g_nruns; k++)
                        if (!g_runs[k].n || run_outside(&g_runs[k], at, R, U, F, fr))
                            break;
                    if (k > i) {
                        const int from = i * CAST_RUN, to = k * CAST_RUN < n ? k * CAST_RUN : n;
                        B->draw_casters(&p, &f, &vp, &vp, m, 1, from, to - from);
                    }
                }
                continue;
            }
            /* only the triangles this face sees: a fighter falls in one or
             * two of the six, and sending all of him six times a light
             * cost the frame its 60 (Mary: stutters with SMOOTH ANIMATIONS) */
            /* every core, a run of triangles each (into its own part of
             * g_psv, drawn as its own draw: depth only, so the order is
             * nobody's); a triangle wholly past the far plane goes too,
             * as the GPU would clip it */
            {
                int nt = nv / 3, c;
                static int cn[PS_CHUNKS];
#pragma omp parallel for if (nt > 4096)
                for (c = 0; c < PS_CHUNKS; c++) {
                  int i, k, t2, nout = 0;
                  int lo = (int)((long long)nt * c / PS_CHUNKS) * 3;
                  int hi = (int)((long long)nt * (c + 1) / PS_CHUNKS) * 3;
                  rgl_vtx *base = g_psv + lo;
                  for (i = lo; i < hi; i += 3) {
                    rgl_vtx *o = &base[nout];
                    int out_l = 0, out_r = 0, out_b = 0, out_t = 0, out_n = 0, out_f = 0;
                    for (t2 = 0; t2 < 3; t2++) {
                        const float *w = g_psw + (i + t2) * 4;
                        float d[3], x, y, z;
                        for (k = 0; k < 3; k++)
                            d[k] = w[k] - l->pos[k];
                        x = d[0] * R[0] + d[1] * R[1] + d[2] * R[2];
                        y = d[0] * U[0] + d[1] * U[1] + d[2] * U[2];
                        z = d[0] * F[0] + d[1] * F[1] + d[2] * F[2];
                        out_n += z < PS_NEAR;
                        out_f += z > fr;
                        out_l += x < -z * PS_FOV;
                        out_r += x > z * PS_FOV;
                        out_b += y < -z * PS_FOV;
                        out_t += y > z * PS_FOV;
                        memset(&o[t2], 0, sizeof *o);
                        o[t2].x = x / PS_FOV;
                        o[t2].y = y / PS_FOV;
                        o[t2].z = A * -z + Bc;
                        o[t2].w = z;
                        o[t2].rgba[0] = o[t2].rgba[1] = o[t2].rgba[2] = o[t2].rgba[3] = 255;
                        o[t2].s[0] = w[3];  /* the caster's id, into the texel's A */
                    }
                    if (out_n == 3 || out_l == 3 || out_r == 3 || out_b == 3 || out_t == 3
                        || out_f == 3)
                        continue;       /* wholly outside this face: dropped */
                    nout += 3;
                  }
                  cn[c] = nout;
                }
                for (c = 0; c < PS_CHUNKS; c++)
                    if (cn[c])
                        B->draw(&p, &f, 0, &sm, &vp, &vp,
                                g_psv + (int)((long long)nt * c / PS_CHUNKS) * 3, cn[c]);
            }
        }
        l->cone[2] = (float)(j + 1);    /* its tiles, for the shaders */
    }
    B->shadow_map2(g_ps_target);
    B->target_use(cur_target(g_draw_fb));
}

/* ------------------------------------------- a stage's lighting file
 *
 * DYNAMIC LIGHTS, phase 4 (research/DYNAMIC-LIGHTING.md): lighting/<the
 * stage's scene>.ini in the game's folder (CAVE_LEVEL_SCENE.ini for KAHN'S
 * KAVE), read when the stage loads. Every key optional:
 *
 *   sky_strength=0.45      the measured sky's tint, times this
 *   sky_color=255,40,20    the sky's colour, in place of the measured one
 *   fighter_lift=0.15      the fighters' own light, in place of the guess
 *   glow_power=1.0         the glows' lights (emissive draws), times this
 *   relief=1.6             the stage's relief and specular, times this
 *   bloom=0.15             GRAPHICS QUALITY's BLOOM, times this: a stage
 *                          bright all over has no dark for a glow to spread
 *                          into, and burns out (Mary, JADE'S DESERT)
 *   emissive=Object015     meshes that are light themselves (lava, neon,
 *                          a lit window), by name, commas between: drawn
 *                          at their own brightness -- no shadow, no
 *                          occlusion, no tint -- and each a light of its
 *                          texture's colour where it is, as the glows are.
 *                          The game's own fullbright meshes are so already
 *   lit=statue_GEO         meshes the game draws fullbright (their light
 *                          baked in) that take the lights all the same, by
 *                          name, commas between: a back wall the lamps in
 *                          front of it should light (Mary, The Pit: lit by
 *                          nothing, it looked a flat picture)
 *   no_relief=Plane006     meshes drawn without relief and specular, by
 *                          name, commas between (a sky whose texture's
 *                          own lines showed: Mary, The Rooftop)
 *
 *   [light]                a light of the stage's own, up to CFG_LIGHTS
 *   type=point             point | spot | directional
 *   mesh=EVENT_TORCH_1     at the centre of that mesh of the stage, as it
 *                          is drawn (it follows it); pos is then an offset
 *   pos=0,0,0              else a place in the world (the log lists the
 *                          stage's meshes and where they are as it loads)
 *   color=255,120,40       intensity=2.0   radius=8
 *   dir=0,0,-1             where a spot or a directional light points
 *   cone=20,35             a spot's inner and outer angle, degrees
 *   shadows=1              a point light that casts the fighters' shadows
 *                          before the glows do (two at most in all)
 *
 * Its lights go first in the block, then the glows'. The stage's meshes
 * are named by RenderMesh.c as each is drawn (rgl_mesh_name). */
#define CFG_LIGHTS 8
#define MESH_SEEN 64

typedef struct {
    int type, shadows, mkx;             /* mkx: only with ILUMINACION MKX */
    char mesh[64];
    float pos[3], col[3], power, radius, dir[3], cone[2];
} cfg_light;

static struct {
    int loaded;
    char scene[64];
    float sky_strength, sky_col[3], fighter_lift, glow_power, relief, bloom;
    int has_sky_col, has_lift;
    float mkx_lamps, mkx_soft, mkx_tone[4], mkx_bloom, mkx_fog[6], mkx_sky, mkx_moon[4], mkx_ground[4], mkx_night[4], mkx_haze[4], mkx_vig[4], mkx_shadow, mkx_form[4], mkx_spot[8], mkx_hall[5], mkx_dim, mkx_clear, mkx_stones, mkx_body, mkx_rim[4], mkx_torch[4], mkx_from[3];    /* ILUMINACION MKX: its own look */
    char no_relief[256];                /* ",name,name," */
    char emissive[256];                 /* the same, the self-lit ones */
    char lit[256];                      /* and the fullbright ones lit all the same */
    cfg_light l[CFG_LIGHTS];
    int n;
} g_cfg;

static const char *g_mesh_now;          /* the stage mesh being drawn */
static int g_mesh_fb;                   /* and it is fullbright (the game's own self-lit) */

void rgl_mesh_fullbright(int on)
{
    g_mesh_fb = on;
}
static struct { char name[64]; float p[3]; int logged; } g_seen[MESH_SEEN];
static int g_nseen;

void rgl_mesh_name(const char *name)
{
    g_mesh_now = name;
}

/* a stage mesh drawn: where its centre is, for the lights anchored to it */
static void mesh_note(const char *name, const rgl_vtx *v, int n)
{
    float c[3] = { 0, 0, 0 };
    int i, k;

    if (!name || !name[0] || n < 1)
        return;
    for (i = 0; i < g_nseen; i++)
        if (strcmp(g_seen[i].name, name) == 0)
            break;
    if (i == g_nseen) {
        if (g_nseen >= MESH_SEEN)
            return;
        snprintf(g_seen[i].name, sizeof g_seen[i].name, "%s", name);
        g_seen[i].logged = 0;
        g_nseen++;
    }
    for (k = 0; k < n; k++) {
        c[0] += v[k].p[0]; c[1] += v[k].p[1]; c[2] += v[k].p[2];
    }
    for (k = 0; k < 3; k++)
        g_seen[i].p[k] = c[k] / (float)n;
    if (!g_seen[i].logged) {            /* for whoever writes the file */
        g_seen[i].logged = 1;
        printf("lighting: %s mesh %s at %.2f,%.2f,%.2f\n", g_cfg.scene, name,
               g_seen[i].p[0], g_seen[i].p[1], g_seen[i].p[2]);
    }
}

static int cfg_floats(const char *s, float *out, int n)
{
    int i;
    for (i = 0; i < n && s && *s; i++) {
        char *e;
        out[i] = strtof(s, &e);
        if (e == s)
            break;
        s = e;
        while (*s == ',' || *s == ' ' || *s == '\t')
            s++;
    }
    return i;
}

static void cfg_load(const char *scene)
{
    char path[1200], line[256];
    FILE *f;
    cfg_light *l = NULL;

    memset(&g_cfg, 0, sizeof g_cfg);
    g_cfg.sky_strength = 1.0f;
    g_cfg.glow_power = 1.0f;
    g_cfg.relief = 1.0f;
    g_cfg.bloom = 1.0f;
    g_cfg.mkx_lamps = 0.1f;
    g_cfg.mkx_bloom = 0.4f;
    g_cfg.mkx_sky = 1.0f;
    snprintf(g_cfg.scene, sizeof g_cfg.scene, "%s", scene);
    {
        char *dot = strrchr(g_cfg.scene, '.');
        if (dot)
            *dot = 0;
    }
    g_nseen = 0;
    snprintf(path, sizeof path, "%slighting/%s.ini", rgl_dir, g_cfg.scene);
    f = fopen(path, "r");
    if (!f) {
        printf("lighting: no lighting/%s.ini, the stage as measured\n", g_cfg.scene);
        return;
    }
    while (fgets(line, sizeof line, f)) {
        char *p = line, *eq, *k, *v, *c;
        while (*p == ' ' || *p == '\t')
            p++;
        if ((c = strchr(p, ';')) != NULL)
            *c = 0;
        if ((c = strchr(p, '#')) != NULL)
            *c = 0;
        for (c = p + strlen(p); c > p && (c[-1] == '\n' || c[-1] == '\r' || c[-1] == ' ' || c[-1] == '\t'); c--)
            c[-1] = 0;
        if (!*p)
            continue;
        if (strncmp(p, "[light]", 7) == 0) {
            if (g_cfg.n >= CFG_LIGHTS) {
                l = NULL;
                continue;
            }
            l = &g_cfg.l[g_cfg.n++];
            memset(l, 0, sizeof *l);
            l->col[0] = l->col[1] = l->col[2] = 1.0f;
            l->power = 1.0f;
            l->radius = 6.0f;
            l->dir[2] = -1.0f;
            l->cone[0] = 20.0f;
            l->cone[1] = 35.0f;
            continue;
        }
        if (!(eq = strchr(p, '=')))
            continue;
        *eq = 0;
        k = p;
        v = eq + 1;
        for (c = eq; c > k && (c[-1] == ' ' || c[-1] == '\t'); c--)
            c[-1] = 0;
        while (*v == ' ' || *v == '\t')
            v++;
        if (!l) {
            if (!strcmp(k, "sky_strength")) g_cfg.sky_strength = strtof(v, NULL);
            else if (!strcmp(k, "glow_power")) g_cfg.glow_power = strtof(v, NULL);
            else if (!strcmp(k, "relief")) g_cfg.relief = strtof(v, NULL);
            else if (!strcmp(k, "mkx_tone")) cfg_floats(v, g_cfg.mkx_tone, 4);
            else if (!strcmp(k, "mkx_sky")) g_cfg.mkx_sky = strtof(v, NULL);
            else if (!strcmp(k, "mkx_moon")) cfg_floats(v, g_cfg.mkx_moon, 4);
            else if (!strcmp(k, "mkx_ground")) cfg_floats(v, g_cfg.mkx_ground, 4);
            else if (!strcmp(k, "mkx_night")) cfg_floats(v, g_cfg.mkx_night, 4);
            else if (!strcmp(k, "mkx_spot")) cfg_floats(v, g_cfg.mkx_spot, 8);
            else if (!strcmp(k, "mkx_haze")) cfg_floats(v, g_cfg.mkx_haze, 4);
            else if (!strcmp(k, "mkx_vig")) cfg_floats(v, g_cfg.mkx_vig, 4);
            else if (!strcmp(k, "mkx_shadow")) g_cfg.mkx_shadow = strtof(v, NULL);
            else if (!strcmp(k, "mkx_dim")) g_cfg.mkx_dim = strtof(v, NULL);
            else if (!strcmp(k, "mkx_clear")) g_cfg.mkx_clear = strtof(v, NULL);
            else if (!strcmp(k, "mkx_stones")) g_cfg.mkx_stones = strtof(v, NULL);
            else if (!strcmp(k, "mkx_body")) g_cfg.mkx_body = strtof(v, NULL);
            else if (!strcmp(k, "mkx_rim")) cfg_floats(v, g_cfg.mkx_rim, 4);
            else if (!strcmp(k, "mkx_torch")) cfg_floats(v, g_cfg.mkx_torch, 4);
            else if (!strcmp(k, "mkx_from")) cfg_floats(v, g_cfg.mkx_from, 3);
            else if (!strcmp(k, "mkx_hall")) cfg_floats(v, g_cfg.mkx_hall, 5);
            else if (!strcmp(k, "mkx_form")) cfg_floats(v, g_cfg.mkx_form, 4);
            else if (!strcmp(k, "mkx_fog")) cfg_floats(v, g_cfg.mkx_fog, 6);
            else if (!strcmp(k, "mkx_bloom")) g_cfg.mkx_bloom = strtof(v, NULL);
            else if (!strcmp(k, "mkx_lamps")) g_cfg.mkx_lamps = strtof(v, NULL);
            else if (!strcmp(k, "mkx_soft")) g_cfg.mkx_soft = strtof(v, NULL);
            else if (!strcmp(k, "bloom")) g_cfg.bloom = strtof(v, NULL);
            else if (!strcmp(k, "fighter_lift")) { g_cfg.fighter_lift = strtof(v, NULL); g_cfg.has_lift = 1; }
            else if (!strcmp(k, "no_relief") || !strcmp(k, "emissive") || !strcmp(k, "lit")) {
                char *dst = !strcmp(k, "emissive") ? g_cfg.emissive : !strcmp(k, "lit") ? g_cfg.lit
                          : g_cfg.no_relief, *q;
                snprintf(dst, sizeof g_cfg.no_relief, ",%s,", v);
                for (q = dst; *q; q++)  /* "a, b" as "a,b" */
                    if (*q == ' ' || *q == '\t')
                        memmove(q, q + 1, strlen(q)), q--;
            }
            else if (!strcmp(k, "sky_color") && cfg_floats(v, g_cfg.sky_col, 3) == 3) {
                int i;
                for (i = 0; i < 3; i++)
                    g_cfg.sky_col[i] = powf(g_cfg.sky_col[i] / 255.0f, 2.2f);
                g_cfg.has_sky_col = 1;
            }
            continue;
        }
        if (!strcmp(k, "type"))
            l->type = !strcmp(v, "spot") ? RGL_LIGHT_SPOT : !strcmp(v, "directional") ? RGL_LIGHT_DIR : RGL_LIGHT_POINT;
        else if (!strcmp(k, "mesh")) snprintf(l->mesh, sizeof l->mesh, "%s", v);
        else if (!strcmp(k, "pos")) cfg_floats(v, l->pos, 3);
        else if (!strcmp(k, "color") && cfg_floats(v, l->col, 3) == 3) {
            int i;
            for (i = 0; i < 3; i++)
                l->col[i] = powf(l->col[i] / 255.0f, 2.2f);
        }
        else if (!strcmp(k, "intensity")) l->power = strtof(v, NULL);
        else if (!strcmp(k, "radius")) l->radius = strtof(v, NULL);
        else if (!strcmp(k, "dir")) cfg_floats(v, l->dir, 3);
        else if (!strcmp(k, "cone")) cfg_floats(v, l->cone, 2);
        else if (!strcmp(k, "mkx")) l->mkx = atoi(v) != 0;
        else if (!strcmp(k, "shadows")) l->shadows = atoi(v) != 0;
    }
    fclose(f);
    g_cfg.loaded = 1;
    printf("lighting: lighting/%s.ini, %d lights, sky x%.2f%s, glows x%.2f\n", g_cfg.scene, g_cfg.n,
           g_cfg.sky_strength, g_cfg.has_sky_col ? " (its own colour)" : "", g_cfg.glow_power);
}

/* the BLOOM the stage being fought on takes, of the player's (gfx_preset.c);
 * the file is read with any renderer, ENHANCED LIGHTING on or off */
int rgl_mkx_lit(void)
{
    return MK.lit;
}

int rgl_mkx_ground(float q[4])
{
    memcpy(q, g_cfg.mkx_ground, sizeof g_cfg.mkx_ground);
    return MK.lit && q[3] > 0.0f;
}

int rgl_mkx_torch(float q[4])
{
    memcpy(q, g_cfg.mkx_torch, sizeof g_cfg.mkx_torch);
    return MK.lit && q[3] > 0.0f;
}

int rgl_mkx_hall(float q[5])
{
    memcpy(q, g_cfg.mkx_hall, sizeof g_cfg.mkx_hall);
    return MK.lit && q[2] > 0.0f;
}

float rgl_stage_bloom(void)
{
    return (g_cfg.loaded && g_cfg.bloom >= 0.0f ? g_cfg.bloom : 1.0f) * (MK.lit ? g_cfg.mkx_bloom : 1.0f);
}

/* a mesh the stage's file names self-lit (emissive) */
static int cfg_emissive(const char *mesh)
{
    char key[70];
    if (!mesh || !g_cfg.emissive[0])
        return 0;
    snprintf(key, sizeof key, ",%s,", mesh);
    return strstr(g_cfg.emissive, key) != NULL;
}

/* a fullbright mesh the stage's file lights all the same (lit) */
static int cfg_lit(const char *mesh)
{
    char key[70];
    if (!mesh || !g_cfg.lit[0])
        return 0;
    snprintf(key, sizeof key, ",%s,", mesh);
    return strstr(g_cfg.lit, key) != NULL;
}

/* a mesh the stage's file draws without relief (no_relief) */
static int cfg_no_relief(const char *mesh)
{
    char key[70];
    if (!mesh || !g_cfg.no_relief[0])
        return 0;
    snprintf(key, sizeof key, ",%s,", mesh);
    return strstr(g_cfg.no_relief, key) != NULL;
}

static const mat4 *mkx_view(void);
static void mkx_axes(float away[3], float right[3], float up[3]);
extern float rgl_mkx_floor;

/* the file's lights into the block, first */
static void cfg_lights(rgl_light_block *b)
{
    int i, j, k;

    for (i = 0; i < g_cfg.n && b->count < RGL_MAX_LIGHTS; i++) {
        const cfg_light *c = &g_cfg.l[i];
        rgl_light *l;
        float p[3], m;
        if (c->mkx && !MK.lit)
            continue;
        memcpy(p, c->pos, sizeof p);
        if (c->mesh[0]) {
            for (j = 0; j < g_nseen; j++)
                if (strcmp(g_seen[j].name, c->mesh) == 0)
                    break;
            if (j == g_nseen)
                continue;               /* not drawn yet */
            for (k = 0; k < 3; k++)
                p[k] += g_seen[j].p[k];
        }
        l = &b->l[b->count++];
        memset(l, 0, sizeof *l);
        m = c->col[0] > c->col[1] ? c->col[0] : c->col[1];
        if (c->col[2] > m) m = c->col[2];
        if (m < 1e-4f) m = 1.0f;
        for (k = 0; k < 3; k++) {
            l->pos[k] = p[k];
            l->col[k] = c->col[k] / m;
            l->dir[k] = c->dir[k];
        }
        l->pos[3] = c->radius;
        l->col[3] = c->power * m;
        l->dir[3] = (float)c->type;
        if (MK.lit && c->type == RGL_LIGHT_DIR && g_cfg.mkx_moon[3] > 0.0f) {
            for (k = 0; k < 3; k++)     /* ILUMINACION MKX: the moon's or the sun's own */
                l->col[k] = powf(g_cfg.mkx_moon[k] / 255.0f, 2.2f);
            l->col[3] = g_cfg.mkx_moon[3];
        }
        l->cone[0] = cosf(c->cone[0] * 0.0174533f);
        l->cone[1] = cosf(c->cone[1] * 0.0174533f);
        l->cone[3] = c->mkx || (MK.lit && g_cfg.mkx_body > 0.0f) ? -1.0f : c->shadows ? 1.0f : 0.0f;  /* point_shadows: these first */
    }
    if (MK.lit && g_cfg.mkx_spot[3] > 0.0f && b->count < RGL_MAX_LIGHTS) {
        /* ILUMINACION MKX: a soft light over the fight, wherever it moves
         * (mkx_spot: r, g, b, power, how far ahead, how high, cone in, out) */
        const float *q = g_cfg.mkx_spot;
        rgl_light *l;
        float a[4], ri[4], up[4], n;
        mkx_axes(a, ri, up);
        n = sqrtf(a[0] * a[0] + a[1] * a[1]);
        if (n < 1e-3f) n = 1.0f;
        l = &b->l[b->count++];
        memset(l, 0, sizeof *l);
        for (k = 0; k < 3; k++) {
            l->pos[k] = k < 2 ? mkx_view()->m[12 + k] + a[k] / n * q[4] : rgl_mkx_floor + q[5];
            l->col[k] = powf(q[k] / 255.0f, 2.2f);
            l->dir[k] = k < 2 ? a[k] / n * (q[4] > 7.5f ? -0.45f : 0.45f) : -0.893f;
        }
        l->pos[3] = q[5] * 3.0f;
        l->cone[3] = g_cfg.mkx_body > 0.0f ? -1.0f : 0.0f;
        l->col[3] = q[3];
        l->dir[3] = (float)RGL_LIGHT_SPOT;
        l->cone[0] = cosf(q[6] * 0.0174533f);
        l->cone[1] = cosf(q[7] * 0.0174533f);
    }
}

/* DYNAMIC LIGHTS: each stage's light from its own sky (Mary: The Rooftop's
 * red sky should make its light reddish, the whole stage -- that stage's,
 * not every one's). It is a tint over everything the lights reach, the
 * hue at white's brightness mixed in by a strength, not light added (that
 * hardly showed on grey stone).
 * The stage's textured draws are noted with how far they are from the
 * camera; the far ones (SKY_FAR of the farthest and beyond: the sky, the
 * skyline, the backdrop) give the sky's colour, their textures' mean
 * colours times their vertex colours, weighted by their size. A saturated
 * sky lights the scene from above in its hue (the shaders' hemisphere: sky
 * on what faces up, a darker share on what faces down); a grey one adds
 * nothing. Eased over frames, so it settles as a stage loads. */
#define SKY_MAX 512
#define SKY_FAR 0.6f
#define SKY_POWER 0.80f                 /* how far a saturated sky tints what faces up (Mary: stronger, twice) */
#define SKY_GROUND 0.85f                /* what faces down, of that: nearly all (Mary: on the floor and the fighters too) */

static struct { float d, col[3], w; } g_sky[SKY_MAX];
static int g_nsky;
static float g_sky_now[3] = { -1.0f, 0.0f, 0.0f };
/* the sky's tint and the stage's brightness are measured over a stage's
 * first SKY_SETTLE frames, a plain mean, then kept until the stage changes:
 * followed frame by frame, they drifted for a second when the intro's
 * camera, which sees other parts of the stage, cut to the fight's -- a
 * sudden change of light as every fight began (Mary) */
#define SKY_SETTLE 60
static int g_sky_n, g_lum_n;
static int g_sky_stage;                 /* a stage is loaded: it is fought on */
static float g_stage_lum = -1.0f;       /* the stage's mean brightness, eased */

/* A dark stage gives its fighters a slight light of their own, so they
 * stay readable (Mary: 0.1 or 0.2 on the dark stages): FIGHTER_LIFT from half
 * DARK_LUM down, nothing from DARK_LUM up */
#define FIGHTER_LIFT 0.15f
#define DARK_LUM 0.08f
static float g_sky_scale = 1.0f;        /* that stage's strength, of SKY_POWER */

static void cfg_load(const char *scene);

/* the stage's _LEVEL_SCENE meshset loaded (1) or freed (0): RenderMesh.c's
 * lime_port_meshset_event. Off it, no sky tint -- the select screen's
 * fighters came back red from a fight (Mary) -- and a new stage starts its
 * own measure from nothing */
char rgl_stage_now[64];                  /* rgl.h */

void rgl_sky_stage(const char *name, int loaded)
{
    size_t i;

    if (!name || !strstr(name, "_LEVEL_SCENE"))
        return;
    g_sky_now[0] = -1.0f;
    g_stage_lum = -1.0f;
    g_sky_n = g_lum_n = 0;
    g_sky_stage = loaded;
    snprintf(rgl_stage_now, sizeof rgl_stage_now, "%s", loaded ? name : "");
    g_sky_scale = 1.0f;
    (void)i;
    if (loaded) {                       /* its lighting file, if it has one */
        cfg_load(name);
        g_sky_scale = g_cfg.sky_strength;
    } else {
        g_cfg.n = 0;
        g_cfg.loaded = 0;
    }
    printf("dynamic lights: the sky %s for %s (strength x%.2f)\n",
           loaded ? "measured" : "off", name, g_sky_scale);
}

static void sky_note(const ff_tex *t, const rgl_vtx *v, int n)
{
    float c[3] = { 0, 0, 0 }, vc[3] = { 0, 0, 0 }, e[3];
    int i, k;

    if (n < 3 || g_nsky >= SKY_MAX || !t)
        return;
    for (i = 0; i < n; i++)
        for (k = 0; k < 3; k++) {
            c[k] += v[i].p[k];
            vc[k] += v[i].rgba[k] / 255.0f;
        }
    for (k = 0; k < 3; k++) {
        c[k] /= (float)n;
        e[k] = c[k] - SH.inv_view.m[12 + k];
        g_sky[g_nsky].col[k] = t->avg[k] * powf(vc[k] / (float)n, 2.2f);
    }
    g_sky[g_nsky].d = sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
    g_sky[g_nsky].w = (float)n;
    g_nsky++;
}

/* the sky's light into the block: b->sky and b->ground */
static void sky_build(rgl_light_block *b)
{
    float far = 0.0f, acc[3] = { 0, 0, 0 }, w = 0.0f, mx, mn, sat, s, la = 0.0f, lw = 0.0f;
    int i, k;

    for (i = 0; i < g_nsky; i++) {
        const float *c = g_sky[i].col;
        if (g_sky[i].d > far)
            far = g_sky[i].d;
        la += (0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2]) * g_sky[i].w;
        lw += g_sky[i].w;
    }
    if (g_sky_stage && lw > 0.0f) {     /* how dark the stage is, all of it */
        la /= lw;
        if (g_lum_n < SKY_SETTLE) {     /* a mean over the first frames, then kept */
            g_lum_n++;
            g_stage_lum = g_stage_lum < 0.0f ? la : g_stage_lum + (la - g_stage_lum) / (float)g_lum_n;
        }
    }
    if (g_sky_stage && g_stage_lum >= 0.0f) {
        float d = (DARK_LUM - g_stage_lum) / (DARK_LUM * 0.5f);   /* all of it at half DARK_LUM */
        b->eye[3] = FIGHTER_LIFT * (d < 0.0f ? 0.0f : d > 1.0f ? 1.0f : d);
    }
    if (g_sky_stage && g_cfg.has_lift)  /* the stage's file says */
        b->eye[3] = g_cfg.fighter_lift;
    for (i = 0; i < g_nsky; i++)
        if (g_sky[i].d >= far * SKY_FAR) {
            /* the dominant hue, not the mean: a draw weighs its size times
             * its saturation squared, so the red sky outweighs the grey
             * skyline in front of it (Mary: The Rooftop came out brown) */
            const float *c = g_sky[i].col;
            float hi = c[0] > c[1] ? c[0] : c[1], lo = c[0] < c[1] ? c[0] : c[1], st, wt;
            if (c[2] > hi) hi = c[2];
            if (c[2] < lo) lo = c[2];
            st = hi > 1e-4f ? (hi - lo) / hi : 0.0f;
            wt = g_sky[i].w * st * st;
            for (k = 0; k < 3; k++)
                acc[k] += c[k] * wt;
            w += wt;
        }
    g_nsky = 0;
    if (!g_sky_stage)                   /* no stage: no sky (menus, select) */
        return;
    if (w > 0.0f) {
        for (k = 0; k < 3; k++)
            acc[k] /= w;
        if (g_sky_now[0] < 0.0f) {      /* the first: as it is */
            memcpy(g_sky_now, acc, sizeof acc);
            g_sky_n = 1;
        } else if (g_sky_n < SKY_SETTLE) {  /* a mean over the first frames, then kept */
            g_sky_n++;
            for (k = 0; k < 3; k++)
                g_sky_now[k] += (acc[k] - g_sky_now[k]) / (float)g_sky_n;
        }
    }
    if (g_cfg.has_sky_col)              /* the stage's file says */
        memcpy(g_sky_now, g_cfg.sky_col, sizeof g_sky_now);
    if (g_sky_now[0] < 0.0f)
        return;
    mx = g_sky_now[0] > g_sky_now[1] ? g_sky_now[0] : g_sky_now[1];
    if (g_sky_now[2] > mx) mx = g_sky_now[2];
    mn = g_sky_now[0] < g_sky_now[1] ? g_sky_now[0] : g_sky_now[1];
    if (g_sky_now[2] < mn) mn = g_sky_now[2];
    if (mx < 1e-4f)
        return;
    sat = (mx - mn) / mx;
    s = (sat - 0.15f) / 0.45f;          /* a grey sky nothing, a strong hue all */
    s = s < 0.0f ? 0.0f : s > 1.0f ? 1.0f : s;
    {   /* the hue at the brightness of white, so tinting by it keeps a
         * surface's brightness; the strength in w */
        float lum = 0.2126f * g_sky_now[0] + 0.7152f * g_sky_now[1] + 0.0722f * g_sky_now[2];
        for (k = 0; k < 3; k++) {
            float h = lum > 1e-5f ? g_sky_now[k] / lum : 1.0f;
            b->sky[k] = b->ground[k] = h > 4.0f ? 4.0f : h;
        }
        b->sky[3] = SKY_POWER * s * g_sky_scale * (MK.lit ? g_cfg.mkx_sky : 1.0f);
        b->ground[3] = SKY_GROUND * b->sky[3];
    }
}

/* ---------------------------------------------------- ILUMINACION MKX
 *
 * rgl.h, shaders/mkx.hlsli, runtime/mkx_light.c: the draws between rgl_mkx(a
 * sheet, a material) and rgl_mkx(0, ...) are a fighter from Mortal Kombat X,
 * lit by the rig rgl_mkx_rig gave. The rig stands about the fight as it is on
 * the screen: its middle goes with the camera along the fight, its floor and
 * its depth are the fighter's own. Its numbers travel at the end of the light
 * block, whichever of the passes sends it; with ENHANCED LIGHTING off nothing
 * else does, and it is sent as the first such draw of a camera comes. */
#define MKX_UNIT 100.0f                 /* centimetres in a unit: a fighter is 1.9 of them */

int rgl_mkx_ok(void)
{
    return B && B->lights && B->draw_indexed;
}

float rgl_mkx_floor;

void rgl_mkx_stage(int on)
{
    MK.stage = on > 0 && MK.n && rgl_mkx_ok();
    if (on)                             /* -1: it is drawn, as ever */
        MK.lit = MK.stage;
}

void rgl_mkx_rig(const float *lights, int n, float boost, unsigned room, int tones)
{
    if (n > RGL_MAX_LIGHTS)
        n = RGL_MAX_LIGHTS;
    memcpy(MK.l, lights, (size_t)n * sizeof MK.l[0]);
    MK.n = n;
    MK.boost = boost;
    MK.room = room;
    MK.tones = tones;
    MK.sent = 0;
}

void rgl_mkx(unsigned sheet, const float mat[9])
{
    ff_tex *t = sheet ? tex(sheet, 0) : NULL;

    MK.on = t && t->handle && MK.n && rgl_mkx_ok() ? t->handle : 0;
    if (MK.on)
        memcpy(MK.mat, mat, sizeof MK.mat);
}

static const mat4 *mkx_view(void)       /* the world from the eye */
{
    return SH.scene ? &SH.inv_view : &MK.inv;
}

static void mkx_axes(float away[3], float right[3], float up[3])
{
    const float *m = mkx_view()->m;
    float d, l;
    int k;

    if (g_sky_stage) {                  /* a stage: the fight runs along x, z is up */
        memset(away, 0, 3 * sizeof *away);
        memset(right, 0, 3 * sizeof *right);
        memset(up, 0, 3 * sizeof *up);
        right[0] = away[1] = up[2] = 1.0f;
        return;
    }
    for (k = 0; k < 3; k++)             /* a menu's fighter: the camera's own */
        up[k] = m[4 + k];
    d = m[0] * up[0] + m[1] * up[1] + m[2] * up[2];
    for (k = 0; k < 3; k++)
        right[k] = m[k] - up[k] * d;
    l = sqrtf(right[0] * right[0] + right[1] * right[1] + right[2] * right[2]);
    for (k = 0; k < 3; k++)
        right[k] /= l > 1e-6f ? l : 1.0f;
    away[0] = up[1] * right[2] - up[2] * right[1];
    away[1] = up[2] * right[0] - up[0] * right[2];
    away[2] = up[0] * right[1] - up[1] * right[0];
}

/* a light block to the backend, the rig with it */
/* ILUMINACION MKX: which way the one light shines that casts a stage's shadows
 * there (hdlight.js marks it), where the lighting file asks for it (mkx_shadow) */
static int mkx_caster(float dir[3])
{
    float a[4], r[4], u[4];
    int i, k;

    if (!MK.lit || g_cfg.mkx_shadow <= 0.0f)
        return 0;
    for (i = 0; i < MK.n; i++) {
        const float *q = (const float *)&MK.l[i];
        if (q[14] == 0.0f)
            continue;
        mkx_axes(a, r, u);
        if (g_cfg.mkx_from[2] != 0.0f) {    /* the stage's own: indoors, not through a wall */
            for (k = 0; k < 3; k++)
                dir[k] = a[k] * g_cfg.mkx_from[0] + r[k] * g_cfg.mkx_from[1] + u[k] * g_cfg.mkx_from[2];
            return 1;
        }
        for (k = 0; k < 3; k++)
            dir[k] = a[k] * q[8] + r[k] * q[9] + u[k] * q[10];
        return 1;
    }
    return 0;
}

static void lights_send(rgl_light_block *b)
{
    if (MK.n) {
        int k;
        mkx_axes(b->mkaway, b->mkright, b->mkup);
        for (k = 0; k < 3; k++)
            b->mkeye[k] = mkx_view()->m[12 + k];
        b->mkeye[3] = (float)MK.tones;
        if (g_sky_stage) {              /* as bright as white is */
            const float *q = g_cfg.mkx_tone;
            float c[3], y;
            for (k = 0; k < 3; k++)
                c[k] = powf(q[k] / 255.0f, 2.2f);
            y = 0.2126f * c[0] + 0.7152f * c[1] + 0.0722f * c[2];
            for (k = 0; k < 3; k++)
                b->mktone[k] = y > 1e-4f ? c[k] / y : 1.0f;
            b->mktone[3] = y > 1e-4f ? q[3] : 0.0f;
        }
        if (MK.lit && g_cfg.mkx_fog[3] <= 0.0f && (strstr(rgl_stage_now, "ROOFTOP") || strstr(rgl_stage_now, "STREET") || strstr(rgl_stage_now, "CAVE_LEVEL") || strstr(rgl_stage_now, "SCISLAC"))) {
            b->mkvig[1] = strstr(rgl_stage_now, "CAVE_LEVEL") ? -2.0f : strstr(rgl_stage_now, "SCISLAC") ? -3.0f : -1.0f;  /* THE ROOFTOP, THE STREET: the menu's light (mkx_roof); KAHN'S KAVE; SCISLAC */
            b->mkfog2[2] = rgl_mkx_floor;
            b->mkfog2[3] = (float)fmod(rgl_now_ms() / 1000.0, 3600.0);
        }
        if (MK.lit && g_cfg.mkx_fog[3] > 0.0f) {
            for (k = 0; k < 3; k++)
                b->mkfog[k] = powf(g_cfg.mkx_fog[k] / 255.0f, 2.2f);
            b->mkfog[3] = g_cfg.mkx_fog[3];
            memcpy(b->mknight, g_cfg.mkx_night, sizeof g_cfg.mkx_night);
            b->mkmore[0] = g_cfg.mkx_dim;
            b->mkmore[1] = g_cfg.mkx_clear;
            b->mkmore[2] = g_cfg.mkx_stones;
            b->mkmore[3] = g_cfg.mkx_body;
            for (k = 0; k < 4; k++)
                b->mkrim[k] = k < 3 ? powf(g_cfg.mkx_rim[k] / 255.0f, 2.2f) : g_cfg.mkx_rim[k];
            memcpy(b->mkvig, g_cfg.mkx_vig, sizeof g_cfg.mkx_vig);
            for (k = 0; k < 4; k++)
                b->mkform[k] = k < 3 ? powf(g_cfg.mkx_form[k] / 255.0f, 2.2f) : g_cfg.mkx_form[k];
            if (mkx_caster(b->mkcast)) {
                for (k = 0; k < 3; k++)
                    b->mkcast[k] = -b->mkcast[k];
                b->mkcast[3] = g_cfg.mkx_shadow;
            }
            for (k = 0; k < 4; k++)
                b->mkhaze[k] = g_cfg.mkx_haze[k] / (k < 3 ? 255.0f : 1.0f);
            for (k = 0; k < g_nseen; k++)       /* the stage's moon, if it has one */
                if (strcmp(g_seen[k].name, "Alpha_Moon") == 0) {
                    memcpy(b->mkmoon, g_seen[k].p, 3 * sizeof(float));
                    b->mkmoon[3] = 1.0f;
                }
            b->mkfog2[0] = g_cfg.mkx_fog[4];
            b->mkfog2[1] = 1.0f / (g_cfg.mkx_fog[5] > 0.05f ? g_cfg.mkx_fog[5] : 1.0f);
            b->mkfog2[2] = rgl_mkx_floor;
            b->mkfog2[3] = (float)fmod(rgl_now_ms() / 1000.0, 3600.0);
        }
        b->mkaway[3] = MKX_UNIT;
        b->mkright[3] = (float)MK.n;
        b->mkup[3] = MK.boost;
        memcpy(b->mk, MK.l, (size_t)MK.n * sizeof MK.l[0]);
    }
    B->lights(b, (int)sizeof *b);
}

/* with ENHANCED LIGHTING off nothing else sends it: once a camera */
static void mkx_send(void)
{
    if (!SH.scene && (!MK.sent || memcmp(&MK.last, &MK.inv, sizeof MK.inv) != 0)) {
        static rgl_light_block b;
        memset(&b, 0, sizeof b);
        lights_send(&b);
        MK.last = MK.inv;
        MK.sent = 1;
    }
}

/* the arena's middle, where that game's lights stand about: the fight starts
 * there on every stage (GameCode.c TrackCam) */
#define MKX_MID_X 3.04f
#define MKX_MID_Y -0.44f

/* the sky's own mesh, or its moon: some skies are drawn as light added */
static int mesh_sky(void)
{
    return g_mesh_now && (strstr(g_mesh_now, "Moon") || strstr(g_mesh_now, "SKY") || strstr(g_mesh_now, "sky"));
}

/* THE ROOFTOP is lit by the file that lights it under the main menu
 * (godot/rooftop.gdshaderinc): what each of its pieces is there; 0 for the
 * rest, lit as on any stage. rooftop.gd's kinds are the same list, and
 * street.gd's THE STREET's, which is behind the options */
static unsigned g_roof_sky;             /* Mortal Kombat X's red sky (mkx_fx.c) */
void rgl_roof_sky(unsigned gl) { g_roof_sky = gl; }
static float roof_kind(void)
{
    static const struct { const char *mesh; float kind; } k[] = {
        { "Plane006", 6 }, { "Rectangle001", 7 }, { "ATST_buildingsFrontLayer", 8 },
        { "ATST_buildings2ndLayer", 9 }, { "ATST_buildings3rdLayer", 10 }, { "Plane002", 11 },
        { "ALPHA_cloud1", 12 }, { "Circle001", 13 }, { "Gargoyle_New", 14 }, { "Box004", 15 }, { "Box45", 16 },
    };
    static const struct { const char *mesh; float kind; } s[] = {
        { "Plane005", 20 }, { "ALPHA_background", 22 }, { "ALPHA_background001", 21 }, { "ALPHA_background002", 21 },
        { "ALPHA_2", 23 }, { "ALPHA_3", 24 }, { "road", 25 }, { "backroad001", 26 }, { "Object027", 27 }, { "Plane030", 28 },
    };
    static const struct { const char *mesh; float kind; } c[] = {       /* KAHN'S KAVE */
        { "Plane007", 40 }, { "Object03", 40 }, { "Plane01", 41 }, { "Plane006", 42 }, { "Plane008", 42 }, { "Plane009", 42 },
        { "Dias", 43 }, { "teeth", 43 }, { "teeth01", 43 }, { "SITTING_KHAN", 44 }, { "ATST_Object02", 45 }, { "Plane002", 46 },
        { "Object015", 47 }, { "Plane001", 48 },
    };
    int i;

    if (!g_roof_sky || !g_mesh_now)
        return 0.0f;
    if ((MK.stage || MK.lit) && !MK.on && strstr(rgl_stage_now, "CAVE_LEVEL")) {
        for (i = 0; i < (int)(sizeof c / sizeof c[0]); i++)
            if (strcmp(g_mesh_now, c[i].mesh) == 0)
                return MK.stage || c[i].kind == 48.0f ? c[i].kind : 0.0f;
        return strncmp(g_mesh_now, "newfire", 7) == 0 ? 49.0f : 0.0f;
    }
    if (strstr(rgl_stage_now, "SCISLAC"))                               /* what turns behind them stays the game's */
        return !MK.stage ? 0.0f : strcmp(g_mesh_now, "sci_floor") == 0 ? 60.0f : strcmp(g_mesh_now, "scislac_rock") == 0 ? 61.0f : 0.0f;
    if (MK.stage && strstr(rgl_stage_now, "STREET")) {
        for (i = 0; i < (int)(sizeof s / sizeof s[0]); i++)
            if (strcmp(g_mesh_now, s[i].mesh) == 0)
                return s[i].kind;
        if (strncmp(g_mesh_now, "ADDITIVE_Plane", 14) == 0)
            return 30.0f;
        i = strncmp(g_mesh_now, "Plane0", 6) == 0 ? atoi(g_mesh_now + 6) : 0;
        return i >= 7 && i <= 29 ? 29.0f : 0.0f;        /* the papers */
    }
    if (!strstr(rgl_stage_now, "ROOFTOP"))
        return 0.0f;
    for (i = 0; i < (int)(sizeof k / sizeof k[0]); i++)
        if (strcmp(g_mesh_now, k[i].mesh) == 0)
            return k[i].kind;
    return 0.0f;
}

/* a draw of the stage: its light, or only that game's tones for what is light
 * itself and what is far */
static void mkx_stage_draw(rgl_frag *f, const ff_tex *t, int plain)
{
    ff_tex *r = tex(MK.room, 0);

    if (!r || !r->handle)
        return;
    f->mkx = f->mkx_room = r->handle;
    memset(f->mk, 0, sizeof f->mk);
    /* 5: the sky itself, not what stands before it */
    f->mk[8] = !plain ? 3.0f : mesh_sky() ? 5.0f : 4.0f;
    f->mk[9] = MKX_MID_X;
    f->mk[10] = MKX_MID_Y;
    f->mk[11] = rgl_mkx_floor;
    f->mk[3] = g_cfg.mkx_lamps;
    if (plain)
        f->mk[4] = g_mesh_fb || !t || t->levels < 2 ? 0.0f : g_cfg.mkx_soft;
    else if (f->bump <= 0.0f && !g_sh_on && t && t->bump > 0.0f && !cfg_no_relief(g_mesh_now))
        f->bump = t->bump * BUMP_STAGE;
    if (roof_kind() > 0.0f) {
        ff_tex *sky = tex(g_roof_sky, 0);
        if (sky && sky->handle) {
            f->mk[8] = roof_kind();
            f->mkx = sky->handle;
        }
    }
    mkx_send();
}

static void mkx_draw(rgl_frag *f, rgl_samp *sm, const ff_tex *t)
{
    ff_tex *r = tex(MK.room, 0);
    float away[3], right[3], up[3], d = 0.0f;
    int k;

    f->mkx = MK.on;
    f->mkx_room = r ? r->handle : 0;
    memcpy(f->mk, MK.mat, sizeof MK.mat);
    mkx_axes(away, right, up);
    for (k = 0; k < 3; k++)             /* his own place, the camera's along the fight */
        d += (mkx_view()->m[12 + k] - g_shm.m[12 + k]) * right[k];
    for (k = 0; k < 3; k++)
        f->mk[9 + k] = g_shm.m[12 + k] + right[k] * d;
    if (g_sky_stage)
        f->mk[11] = rgl_mkx_floor;      /* the floor, though he jumps */
    f->bump = 0.0f;
    f->lit = 0;
    if (t && t->levels > 1 && !t->subbed) {
        sm->min_linear = sm->mag_linear = 1;
        sm->mip = 2;
        sm->aniso = 16;
    }
    mkx_send();
    if (getenv("UMK3_LOG_MKX")) {
        static int n;
        if (n++ % 400 == 0)
            printf("mkx: away %.2f %.2f %.2f right %.2f %.2f %.2f up %.2f %.2f %.2f eye %.2f %.2f %.2f him %.2f %.2f %.2f scale %.5f stage %d held %d\n",
                   away[0], away[1], away[2], right[0], right[1], right[2], up[0], up[1], up[2],
                   mkx_view()->m[12], mkx_view()->m[13], mkx_view()->m[14], g_shm.m[12], g_shm.m[13], g_shm.m[14],
                   sqrtf(g_shm.m[0] * g_shm.m[0] + g_shm.m[1] * g_shm.m[1] + g_shm.m[2] * g_shm.m[2]), g_sky_stage, SH.scene);
    }
}

/* the lights for the held draws: the emissive draws merged into point
 * lights, and the camera, into a block for the backend */
static void lights_build(void)
{
    rgl_light_block b;
    int i, k, j, nfile = 0;

    if (!B || !B->lights)
        return;
    memset(&b, 0, sizeof b);
    for (k = 0; k < 3; k++)
        b.eye[k] = SH.inv_view.m[12 + k];
    if (g_sky_stage)
        cfg_lights(&b);
    nfile = b.count;                    /* the glows merge among themselves only */
    ao_block(&b);                       /* AMBIENT OCCLUSION's numbers */
    refl_block(&b);                     /* RTX REFLECTIONS' */
    for (i = 0; i < g_nemit; i++) {
        float r = g_emit[i].ext * EMIT_RADIUS, mx = 0.0f;
        rgl_light *l = NULL;
        if (r < EMIT_RMIN) r = EMIT_RMIN;
        if (r > EMIT_RMAX) r = EMIT_RMAX;
        if (g_emit[i].own > 0.0f) r = g_emit[i].own;
        for (j = nfile; j < b.count && !(g_emit[i].tall > 0.0f && rgl_rt_on()); j++) { /* close to one already: merged (a lamp's spot never) */
            float d = 0.0f;
            for (k = 0; k < 3; k++)
                d += (b.l[j].pos[k] - g_emit[i].p[k]) * (b.l[j].pos[k] - g_emit[i].p[k]);
            if (d < (r * 0.5f) * (r * 0.5f)) {
                l = &b.l[j];
                break;
            }
        }
        if (l) {
            float w0 = l->dir[0], w1 = g_emit[i].w, s = w0 + w1;
            for (k = 0; k < 3; k++) {
                l->pos[k] = (l->pos[k] * w0 + g_emit[i].p[k] * w1) / s;
                l->col[k] += g_emit[i].col[k] * w1;
            }
            if (r > l->pos[3]) l->pos[3] = r;
            l->dir[0] = s;
            continue;
        }
        if (b.count >= RGL_MAX_LIGHTS)
            continue;
        l = &b.l[b.count++];
        for (k = 0; k < 3; k++) {
            l->pos[k] = g_emit[i].p[k];
            l->col[k] = g_emit[i].col[k] * g_emit[i].w;
        }
        l->pos[3] = r;
        l->dir[0] = g_emit[i].w;        /* its weight while merging */
        if (g_emit[i].tall > 0.0f && rgl_rt_on() && b.count - 1 < RGL_MAX_LIGHTS) {
            /* the lamp's spot: at the shaft's top, reaching its foot and a
             * little past, its cone the shaft's width (cone[2]: marked for
             * the pass below, which makes the emissive lights points) */
            float h = g_emit[i].tall, c = h / sqrtf(h * h + g_emit[i].half * g_emit[i].half * 1.6f);
            l->pos[2] = g_emit[i].top - 0.05f;
            l->pos[3] = h * 1.35f;
            l->cone[0] = c + (1.0f - c) * 0.5f;     /* inner */
            l->cone[1] = c;                         /* outer */
            g_spot[b.count - 1] = 1;
        }
        (void)mx;
    }
    for (j = 0; j < b.count; j++) {     /* the colour made a hue, its brightness the power */
        int spot = g_spot[j];
        g_spot[j] = 0;
        rgl_light *l = &b.l[j];
        if (l->cone[3] != 0.0f || l->dir[3] != 0.0f || l->col[3] != 0.0f)
            continue;                   /* the file's: already made */
        float m = l->col[0] > l->col[1] ? l->col[0] : l->col[1];
        if (l->col[2] > m) m = l->col[2];
        if (m < 1e-4f) { l->col[3] = 0.0f; continue; }
        for (k = 0; k < 3; k++)
            l->col[k] /= m;
        l->col[3] = EMIT_POWER * (m > 1.0f ? 1.0f : sqrtf(m)) * (g_sky_stage ? g_cfg.glow_power : 1.0f);
        l->dir[0] = l->dir[1] = l->dir[2] = 0.0f;
        l->dir[3] = (float)RGL_LIGHT_POINT;
        if (spot) {                     /* a lamp: down, a beam */
            l->dir[2] = -1.0f;
            l->dir[3] = (float)RGL_LIGHT_SPOT;
            l->col[3] *= 1.6f;          /* its light in a cone, not all round */
        }
    }
    sky_build(&b);
    if (b.count && (g_lights_log++ % 600) == 0)
        printf("dynamic lights: %d from %d emissive draws, the first at (%.1f %.1f %.1f) r %.1f "
               "colour %.2f %.2f %.2f x%.2f; the eye at (%.1f %.1f %.1f)\n", b.count, g_nemit,
               b.l[0].pos[0], b.l[0].pos[1], b.l[0].pos[2], b.l[0].pos[3], b.l[0].col[0], b.l[0].col[1],
               b.l[0].col[2], b.l[0].col[3], b.eye[0], b.eye[1], b.eye[2]);
    {
        static long sky_log;
        if ((sky_log++ % 600) == 0)
            printf("dynamic lights: the sky %.2f %.2f %.2f, its tint %.2f %.2f %.2f x%.2f; "
                   "the stage's brightness %.3f, the fighters' lift %.2f\n",
                   g_sky_now[0], g_sky_now[1], g_sky_now[2], b.sky[0], b.sky[1], b.sky[2], b.sky[3],
                   g_stage_lum, b.eye[3]);
    }
    g_nemit = 0;
    point_shadows(&b);
    g_lb_last = b;                      /* RTX REFLECTIONS: the mirror pass changes it */
    lights_send(&b);
}

static void shadow_forget(void)
{
    SH.target = 0;
    SH.valid = SH.lit = SH.scene = SH.caster = SH.ids = 0;
    SH.nw = 0;
    g_nheld = g_nhv = g_nhi = 0;
}

static void SH_end_frame(void)
{
    SH.scene = SH.caster = SH.ids = 0;
    SH.nw = 0;
    if (!rgl_shadows && SH.target)
        shadow_drop();                  /* turned off: the map's memory back */
}

/* the held casters into the map, from a light fitted around the fighters,
 * for the held draws to sample: SH.valid when it was drawn */
static int g_sh_why;                    /* UMK3_LOG_SHADOW: why no map */
static void shadow_build(void)
{
    float dir[3] = { 0.2316f, 0.4169f, -0.8789f };   /* (0.25, 0.45, -0.95) */
    float lo[3] = { 1e30f, 1e30f, 1e30f }, hi[3] = { -1e30f, -1e30f, -1e30f };
    float c[3], r = 0.0f, eye[3], side[3], up[3], l;
    mat4 view = k_ident, ortho = k_ident;
    rgl_vtx *v;
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;
    rgl_rect vp;
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 1.0f };
    int i, k, f_n = 0, n = SH.nw / 4;
    float texel, cs, cu;

    mkx_caster(dir);
    SH.caster = SH.ids = 0;
    SH.valid = 0;
    if (!B || !B->shadow_map)
        return;
    if (!rgl_shadows) {
        shadow_drop();
        SH.nw = 0;
        return;
    }
    SH.nw = 0;
    g_sh_why = 1;                       /* no caster at all */
    if (n < 3) {
        SH.valid = 0;
        return;
    }
    for (i = 0; i < g_nruns; i++) {     /* not the stage: the map follows the fighters */
        if (!g_runs[i].n)
            continue;
        f_n += g_runs[i].n;
        for (k = 0; k < 3; k++) {
            if (g_runs[i].lo[k] < lo[k]) lo[k] = g_runs[i].lo[k];
            if (g_runs[i].hi[k] > hi[k]) hi[k] = g_runs[i].hi[k];
        }
    }
    for (k = 0; k < 3; k++)
        c[k] = (lo[k] + hi[k]) * 0.5f;
    for (k = 0; k < 3; k++)
        r += (hi[k] - c[k]) * (hi[k] - c[k]);
    r = sqrtf(r) * SHADOW_ROOM;
    if (r < SHADOW_MIN)
        r = SHADOW_MIN;                 /* the stage about them too */
    /* No fighter among the casters: some finishers draw the fighters by
     * another way (Scorpion's fire, a skeleton, a scene), and the whole of
     * ENHANCED LIGHTING went off with the map until the fight came back
     * (Mary). Within 10 s of the last map, the map stays where it was. */
    {
        static float last_c[3], last_r;
        static unsigned last_at;
        if (f_n >= 3 && r > 0.0f && r <= 1e6f) {
            memcpy(last_c, c, sizeof last_c);
            last_r = r;
            last_at = g_frames_n;
        } else if (f_n < 3 && last_r > 0.0f && g_frames_n - last_at < 600) {
            memcpy(c, last_c, sizeof last_c);
            r = last_r;
            f_n = 3;
        }
    }
    if (f_n < 3 || !(r > 0.0f) || r > 1e6f) {
        g_sh_why = f_n < 3 ? 2 : 3;     /* no fighter caster; a wild size */
        SH.valid = 0;
        return;
    }
    g_sh_why = 0;
    /* steady: the size in eighths of its power of two, so it changes only
     * now and then, and the centre on a texel (below), so the texels do not
     * slide over the stage as the fighters move */
    {
        const float q = exp2f(ceilf(log2f(r)) - 3.0f);
        r = ceilf(r / q) * q;
    }

    /* the light's view: from 3r back along its direction, looking at the
     * casters' centre (gluLookAt, with +Y as up -- never the direction) */
    side[0] = dir[1] * 0.0f - dir[2] * 1.0f;    /* dir x (0, 1, 0) */
    side[1] = dir[2] * 0.0f - dir[0] * 0.0f;
    side[2] = dir[0] * 1.0f - dir[1] * 0.0f;
    l = sqrtf(side[0] * side[0] + side[1] * side[1] + side[2] * side[2]);
    for (k = 0; k < 3; k++)
        side[k] /= l;
    up[0] = side[1] * dir[2] - side[2] * dir[1];
    up[1] = side[2] * dir[0] - side[0] * dir[2];
    up[2] = side[0] * dir[1] - side[1] * dir[0];
    texel = 2.0f * r / SHADOW_SIZE;
    cs = side[0] * c[0] + side[1] * c[1] + side[2] * c[2];
    cu = up[0] * c[0] + up[1] * c[1] + up[2] * c[2];
    cs = floorf(cs / texel + 0.5f) * texel - cs;
    cu = floorf(cu / texel + 0.5f) * texel - cu;
    for (k = 0; k < 3; k++) {
        c[k] += side[k] * cs + up[k] * cu;
        eye[k] = c[k] - dir[k] * 3.0f * r;
    }
    for (k = 0; k < 3; k++) {
        view.m[k * 4 + 0] = side[k];
        view.m[k * 4 + 1] = up[k];
        view.m[k * 4 + 2] = -dir[k];
    }
    view.m[12] = -(side[0] * eye[0] + side[1] * eye[1] + side[2] * eye[2]);
    view.m[13] = -(up[0] * eye[0] + up[1] * eye[1] + up[2] * eye[2]);
    view.m[14] = dir[0] * eye[0] + dir[1] * eye[1] + dir[2] * eye[2];
    /* glOrtho(-r, r, -r, r, 0, 6r): the room about the fighters, and the
     * stage from as far above them as below */
    ortho.m[0] = 1.0f / r;
    ortho.m[5] = 1.0f / r;
    ortho.m[10] = -2.0f / (6.0f * r);
    ortho.m[14] = -1.0f;
    SH.light = mul(&ortho, &view);
    for (k = 0; k < 3; k++)
        SH.sun[k] = -dir[k];

    if (!SH.target) {
        SH.target = B->target_new(SHADOW_SIZE, SHADOW_SIZE, 1, 1);
        if (!SH.target) {
            printf("real-time shadows: no %dx%d target, off\n", SHADOW_SIZE, SHADOW_SIZE);
            rgl_shadows = 0;
            return;
        }
        printf("real-time shadows: on, a %dx%d shadow map\n", SHADOW_SIZE, SHADOW_SIZE);
    }
    /* a buffer of its own: the draw that let the scene go is in g_out */
    if (B->draw_casters)
        goto map;
    if (n > g_cshv) {
        rgl_vtx *a = (rgl_vtx *)realloc(g_shv, (size_t)n * 2 * sizeof *a);
        if (!a)
            return;
        g_shv = a;
        g_cshv = n * 2;
    }
    v = g_shv;
    memset(v, 0, (size_t)n * sizeof *v);
#pragma omp parallel for if (n > 8192)
    for (i = 0; i < n; i++) {
        const float x = SH.w[i * 4], y = SH.w[i * 4 + 1], z = SH.w[i * 4 + 2];
        const float *m = SH.light.m;
        v[i].x = m[0] * x + m[4] * y + m[8] * z + m[12];
        v[i].y = m[1] * x + m[5] * y + m[9] * z + m[13];
        v[i].z = m[2] * x + m[6] * y + m[10] * z + m[14];
        v[i].w = m[3] * x + m[7] * y + m[11] * z + m[15];
        v[i].rgba[0] = v[i].rgba[1] = v[i].rgba[2] = v[i].rgba[3] = 255;
        v[i].s[0] = SH.w[i * 4 + 3];   /* the caster's id, into the texel's A */
    }
map:
    B->target_use(SH.target);
    B->clear(NULL, 1, white, 1, 1.0f);
    memset(&p, 0, sizeof p);
    p.topo = RGL_TRIS;
    p.depth_test = p.depth_write = 1;
    p.cull = RGL_CULL_NONE;
    p.mask = 15;
    memset(&f, 0, sizeof f);
    f.tex_mode = RGL_TEX_NONE;
    f.shadow = RGL_SHADOW_DEPTH;
    memset(&sm, 0, sizeof sm);
    sm.aniso = 1;
    vp.x = vp.y = 0;
    vp.w = vp.h = SHADOW_SIZE;
    if (B->draw_casters)
        B->draw_casters(&p, &f, &vp, NULL, SH.light.m, 0, 0, n);
    else
        B->draw(&p, &f, 0, &sm, &vp, NULL, g_shv, n);
    B->shadow_map(SH.target);
    B->target_use(cur_target(g_draw_fb));
    SH.valid = SH.lit = 1;
}

/* the scene's draws held back while its camera is on (1), or not (0) */
static int hold_draw(const rgl_pipe *p, const rgl_frag *f, int tex, const rgl_samp *sm,
                     const rgl_rect *vp, const rgl_rect *sc, const rgl_vtx *v, int n)
{
    held *h;

    if (!SH.scene)
        return 0;
    if (g_nheld >= g_cheld) {
        int c = g_cheld ? g_cheld * 2 : 256;
        held *a = (held *)realloc(g_held, (size_t)c * sizeof *a);
        if (!a)
            return 0;
        g_held = a;
        g_cheld = c;
    }
    if (g_nhv + n > g_chv) {
        int c = (g_nhv + n) * 2;
        rgl_vtx *a = (rgl_vtx *)realloc(g_hv, (size_t)c * sizeof *a);
        if (!a)
            return 0;
        g_hv = a;
        g_chv = c;
    }
    h = &g_held[g_nheld++];
    memset(h, 0, sizeof *h);
    h->p = *p;
    h->f = *f;
    h->sm = *sm;
    h->vp = *vp;
    if (sc) {
        h->sc = *sc;
        h->has_sc = 1;
    }
    if (g_sub_idx) {
        if (g_nhi + g_sub_ni > g_chi) {
            int c = (g_nhi + g_sub_ni) * 2;
            unsigned *a = (unsigned *)realloc(g_hi, (size_t)c * sizeof *a);
            if (!a) {
                g_nheld--;
                return 0;
            }
            g_hi = a;
            g_chi = c;
        }
        h->ifirst = g_nhi;
        h->ni = g_sub_ni;
        memcpy(g_hi + g_nhi, g_sub_idx, (size_t)g_sub_ni * sizeof *g_hi);
        g_nhi += g_sub_ni;
    }
    h->tex = tex;
    h->first = g_nhv;
    h->n = n;
    memcpy(g_hv + g_nhv, v, (size_t)n * sizeof *v);
    g_nhv += n;
    if ((f->shadow & 15) == RGL_SHADOW_RECEIVE && p->depth_test)
        ao_note(vp, (f->shadow >> 4) != 0);     /* AMBIENT OCCLUSION: the 3D camera */
    if ((f->shadow & 15) == RGL_SHADOW_RECEIVE && p->depth_test && !RF.have) {
        int tw, th;                     /* RTX REFLECTIONS: the same */
        RF.have = 1;
        RF.proj = g_pr.s[g_pr.top];
        RF.vp = *vp;
        target_size(cur_target(g_draw_fb), &tw, &th);
        RF.scene_h = th;
    }
    return 1;
}

static int hold_clear(const rgl_rect *sc, int color, const float rgba[4], int depth)
{
    held *h;

    if (!SH.scene || !g_nheld)
        return 0;                       /* nothing held to keep the order of */
    if (g_nheld >= g_cheld) {
        int c = g_cheld * 2;
        held *a = (held *)realloc(g_held, (size_t)c * sizeof *a);
        if (!a)
            return 0;
        g_held = a;
        g_cheld = c;
    }
    h = &g_held[g_nheld++];
    memset(h, 0, sizeof *h);
    h->clear = 1;
    h->color = color;
    h->depth = depth;
    memcpy(h->rgba, rgba, sizeof h->rgba);
    if (sc) {
        h->sc = *sc;
        h->has_sc = 1;
    }
    return 1;
}

/* ---------------------------------------------------- AMBIENT OCCLUSION
 *
 * umk3.ini ao=0..3 (research/AMBIENT-OCCLUSION.md): the creases, corners
 * and feet darkened as an ambient light would not reach them, from the
 * scene's own depth, in screen space. Each flush, before the held draws go:
 *
 *   1  the depth pass   the held opaque 3D draws again, into AO.depth (the
 *                       3D viewport at ao_scale), each texel the distance
 *                       from the camera packed as the shadow map's
 *   2  the occlusion    a full-screen draw into AO.raw, the technique
 *                       chosen (Crytek SSAO, HBAO, Alchemy AO; the shaders'
 *                       ao_pass), with the distance again beside it
 *   3  the blur         another, a 5x5 blur that keeps to its own depth,
 *                       into AO.depth (its depth no longer needed)
 *   4  the scene        drawn as before, with that as the screen map: a
 *                       lit draw darkens its own colour by it -- never the
 *                       dynamic lights' -- a fighter by FIGHTER_AO of it,
 *                       and never below ao_floor
 *
 * The projection's scale and the viewport are taken from the first held
 * 3D draw. Off (ao=0, or without ENHANCED LIGHTING): no pass at all. */
int   rgl_ao = 2, rgl_ao_samples = 16, rgl_ao_blur = 1;
float rgl_ao_radius = 0.6f, rgl_ao_intensity = 1.5f, rgl_ao_bias = 0.03f;   /* radius: world units */
int   rgl_contact_shadows;             /* CONTACT SHADOWS (rgl.h), 0 off */
float rgl_ao_floor = 0.40f, rgl_ao_scale = 0.5f;   /* Mary: a drop in fps, and hardly seen */
int   rgl_ao_debug;                     /* the debug views (rgl.h) */

#define AO_FAR 3000.0f                  /* the distance packed, as a fraction of this */
#define FIGHTER_AO 1.0f                 /* a fighter's share: all of it, as the stage (Mary) */

static struct {
    int target_d, target_r, w, h;       /* AO.depth, AO.raw, their size */
    int have;                           /* this flush: the projection and viewport */
    float p00, p11;
    mat4 proj;                          /* the scene's projection */
    rgl_rect vp;                        /* the 3D viewport, GL's lower left */
    rgl_vtx *fv;                        /* the fighters' base meshes, in its clip space */
    int cfv;
    int scene_target, scene_h;
    int valid;                          /* the passes ran: the scene reads it */
    int fighter_own;                    /* a fighter drawn with another camera */
} AO;

/* the first held 3D draw: its projection and viewport */
/* PHOTO MODE's effects (rgl_ff_post, below): the picture copied, and the
 * scene's distance kept from the depth pass (post_keep_depth) */
int rgl_post_want_depth;
static struct { int color, w, h, depth, dw, dh; long depth_frame; } POST;

static void ao_note(const rgl_rect *vp, int fighter)
{
    int tw, th;
    if (AO.have && fighter && !AO.fighter_own
        && (memcmp(&g_pr.s[g_pr.top], &AO.proj, sizeof AO.proj) != 0
            || vp->x != AO.vp.x || vp->y != AO.vp.y
            || vp->w != AO.vp.w || vp->h != AO.vp.h))
        /* a fighter with a projection or viewport of his own (the intros'
         * close-ups): his base mesh, put in the depth with the first
         * draw's camera, would miss where he is drawn, and the stage's
         * occlusion behind him would darken him (Mary). His own held
         * draws go into the depth instead (ao_passes). */
    {
        static int told;
        AO.fighter_own = 1;
        if (!told) {                    /* port diagnostic, once a run */
            told = 1;
            printf("ambient occlusion: a fighter with his own camera (viewport %d %d %d %d, "
                   "the scene's %d %d %d %d): his own draws in the depth\n",
                   vp->x, vp->y, vp->w, vp->h, AO.vp.x, AO.vp.y, AO.vp.w, AO.vp.h);
        }
    }
    /* the depth pass runs for the depth of field too (rgl_post_want_depth) */
    if (AO.have || (!rgl_ao && !rgl_post_want_depth) || !rgl_shadows)
        return;
    AO.have = 1;
    AO.p00 = g_pr.s[g_pr.top].m[0];
    AO.p11 = g_pr.s[g_pr.top].m[5];
    AO.proj = g_pr.s[g_pr.top];
    AO.vp = *vp;
    AO.scene_target = cur_target(g_draw_fb);
    target_size(AO.scene_target, &tw, &th);
    AO.scene_h = th;
}

/* the block's AMBIENT OCCLUSION part (lights_build) */
static void ao_block(rgl_light_block *b)
{
    b->aoproj[0] = AO.p00;
    b->aoproj[1] = AO.p11;
    b->aoproj[2] = AO_FAR;
    /* the radius in the camera's units: the occlusion works in them (the
     * depth pass's distance), and the game's view matrix scales the world
     * about 5 times -- given in world units it came out a fifth of what it
     * meant, the occlusion hardly showing (Mary's debug views: only an arm
     * against the torso) */
    {
        const float *iv = SH.inv_view.m;
        float wpe = sqrtf(iv[0] * iv[0] + iv[1] * iv[1] + iv[2] * iv[2]);  /* world per eye unit */
        b->aoproj[3] = rgl_ao_radius / (wpe > 1e-6f ? wpe : 1.0f);
    }
    b->aoparm[0] = rgl_ao_intensity;
    b->aoparm[1] = rgl_ao_bias;
    b->aoparm[2] = rgl_ao_floor;
    b->aoparm[3] = (float)rgl_ao;
    b->aovp[0] = (float)AO.vp.x;
    b->aovp[1] = (float)(AO.scene_h - (AO.vp.y + AO.vp.h));
    b->aovp[2] = (float)AO.vp.w;
    b->aovp[3] = (float)AO.vp.h;
    b->aoparm2[0] = (float)rgl_ao_samples;
    b->aoparm2[1] = FIGHTER_AO;
    b->aoparm2[2] = (float)rgl_ao_blur;
    b->aoparm2[3] = AO.have && rgl_ao && rgl_shadows && B && B->screen_map ? 1.0f : 0.0f;
    b->aodbg[0] = (float)rgl_ao_debug;
    /* CONTACT SHADOWS: the way to the shadow map's light in the camera's
     * space as the shaders' view_at has it (x right, y up, z ahead), so the
     * scene can march towards it through the occlusion's distances; 0 off */
    b->aodbg[1] = b->aodbg[2] = b->aodbg[3] = 0.0f;
    {
        /* RTX: the sun, toward it in the world, in the light block's spare
         * words (the shader reads asfloat(lb_count.yzw)); 0 without RTX */
        float sun[3] = { 0.0f, 0.0f, 0.0f };
        if (rgl_rt_on())
            memcpy(sun, SH.sun, sizeof sun);
        memcpy(b->pad, sun, sizeof sun);
    }
    if (rgl_contact_shadows && SH.valid && b->aoparm2[3] > 0.5f) {
        mat4 view;
        if (invert(&SH.inv_view, &view)) {
            float e[3], l;
            int i;
            for (i = 0; i < 3; i++)
                e[i] = view.m[0 * 4 + i] * SH.sun[0] + view.m[1 * 4 + i] * SH.sun[1]
                     + view.m[2 * 4 + i] * SH.sun[2];
            e[2] = -e[2];               /* GL's eye looks down -z */
            l = sqrtf(e[0] * e[0] + e[1] * e[1] + e[2] * e[2]);
            if (l > 1e-6f) {
                b->aodbg[1] = e[0] / l;
                b->aodbg[2] = e[1] / l;
                b->aodbg[3] = e[2] / l;
            }
        }
    }
}

/* a full-screen draw into the current target, the fragment mode given */
static void ao_quad(int mode, int w, int h)
{
    static const float q[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    rgl_vtx v[6];
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;
    rgl_rect vp;
    int i;

    memset(v, 0, sizeof v);
    for (i = 0; i < 6; i++) {
        v[i].x = q[i][0];
        v[i].y = q[i][1];
        v[i].z = 0.0f;
        v[i].w = 1.0f;
        v[i].rgba[0] = v[i].rgba[1] = v[i].rgba[2] = v[i].rgba[3] = 255;
    }
    memset(&p, 0, sizeof p);
    p.topo = RGL_TRIS;
    p.cull = RGL_CULL_NONE;
    p.mask = 15;
    memset(&f, 0, sizeof f);
    f.tex_mode = RGL_TEX_NONE;
    f.shadow = mode;
    memset(&sm, 0, sizeof sm);
    sm.aniso = 1;
    vp.x = vp.y = 0;
    vp.w = w;
    vp.h = h;
    B->draw(&p, &f, 0, &sm, &vp, NULL, v, 6);
}

/* 1-3, before the held draws go; 4 is theirs (the screen map left set) */
#define AO_CHUNKS 16
static int ao_cn[AO_CHUNKS];  /* each run's vertices (ao_passes) */

static void ao_passes(void)
{
    static const float white[4] = { 1.0f, 1.0f, 1.0f, 0.0f };  /* far; A 0: not a fighter */
    unsigned char cast[256];            /* the casters' ids SH.w holds */
    int i, w, h;

    AO.valid = 0;
    if (!AO.have || (!rgl_ao && !rgl_post_want_depth) || !rgl_shadows || !B->screen_map)
        return;
    /* a fighter's held draw is left out of the depth only when his base
     * mesh is in SH.w to stand for it: one drawn without being cast (as a
     * caster id with no triangles kept) goes in from his own draws, or he
     * would be missing and the stage's occlusion would darken him */
    memset(cast, 0, sizeof cast);
    for (i = 0; i < SH.nw / 4; i++) {
        int id = (int)SH.w[i * 4 + 3];
        if (id > 0 && id < 256)
            cast[id] = 1;
    }
    w = (int)(AO.vp.w * rgl_ao_scale + 0.5f);
    h = (int)(AO.vp.h * rgl_ao_scale + 0.5f);
    if (w < 16 || h < 16)
        return;
    if (w != AO.w || h != AO.h || !AO.target_d) {
        if (AO.target_d) B->target_free(AO.target_d);
        if (AO.target_r) B->target_free(AO.target_r);
        AO.target_d = B->target_new(w, h, 1, 1);
        AO.target_r = B->target_new(w, h, 1, 1);
        AO.w = w;
        AO.h = h;
        if (!AO.target_d || !AO.target_r) {
            printf("ambient occlusion: no %dx%d targets, off\n", w, h);
            rgl_ao = 0;
            return;
        }
        printf("ambient occlusion: on, %dx%d, technique %d\n", w, h, rgl_ao);
    }
    B->screen_map(0);
    /* 1 the depth pass: the held opaque 3D draws, their texture for the
     * alpha test, the distance packed */
    B->target_use(AO.target_d);
    B->clear(NULL, 1, white, 1, 1.0f);
    for (i = 0; i < g_nheld; i++) {
        held *hd = &g_held[i];
        rgl_frag f;
        rgl_pipe p;
        rgl_rect vp;
        if (hd->clear && hd->depth) {
            /* a depth clear between the draws (the intros clear it before
             * the fighters, so they stand in front of the stage whatever
             * is nearer): kept here too, or a fighter behind a piece of the
             * stage is missing from the depth and that piece's occlusion
             * darkens him (Mary). The distances stay; a draw after it
             * writes its own, and the fighters are a layer of their own
             * (the shaders' off_layer): the stage's never on them. */
            static int told;
            if (!told && i > 0) {       /* port diagnostic, once a run */
                told = 1;
                printf("ambient occlusion: a depth clear between the scene's draws, kept\n");
            }
            B->clear(NULL, 0, white, 1, 1.0f);
            continue;
        }
        /* a blended fighter (the intros draw them so: Motaro's on the
         * balcony) is not in the depth; his layer reads none and he gets
         * no occlusion -- before the layers he got the wall's behind him */
        if (hd->clear || (hd->f.shadow & 15) != RGL_SHADOW_RECEIVE || hd->p.blend || !hd->p.depth_write)
            continue;
        if ((hd->f.shadow >> 4) != 0 && cast[(hd->f.shadow >> 4) & 255] && !AO.fighter_own)
            continue;                   /* a fighter: his base mesh, below */
        f = hd->f;
        f.shadow = RGL_AO_DEPTH | (hd->f.shadow & ~15);    /* a fighter's id: his layer (A) */
        f.bump = 0.0f;
        f.lit = 0;
        p = hd->p;
        p.mask = 15;
        /* its own viewport, placed in the depth as it is on the screen
         * (AO.vp is the first draw's; the intros' fighters have their own) */
        vp.x = AO.vp.w ? (int)((float)(hd->vp.x - AO.vp.x) * w / AO.vp.w + 0.5f) : 0;
        vp.y = AO.vp.h ? (int)((float)(hd->vp.y - AO.vp.y) * h / AO.vp.h + 0.5f) : 0;
        vp.w = AO.vp.w ? (int)((float)hd->vp.w * w / AO.vp.w + 0.5f) : w;
        vp.h = AO.vp.h ? (int)((float)hd->vp.h * h / AO.vp.h + 0.5f) : h;
        if (hd->ni)
            B->draw_indexed(&p, &f, hd->tex, &hd->sm, &vp, NULL, g_hv + hd->first, hd->n,
                            g_hi + hd->ifirst, hd->ni);
        else
            B->draw(&p, &f, hd->tex, &hd->sm, &vp, NULL, g_hv + hd->first, hd->n);
    }
    /* the fighters into the depth from the triangles held for the key
     * light's map (their base meshes, an id each), not their held draws: the
     * smoothed meshes are ten times the triangles, and sending them all
     * again cost ~3 ms a frame (Mary: a drop in fps) */
    {
        mat4 view, vp_m;
        int nv = 0, n = SH.nw / 4;
        if (n && !AO.fighter_own && invert(&SH.inv_view, &view)) {
            vp_m = mul(&AO.proj, &view);
            if (n > AO.cfv) {
                rgl_vtx *a = (rgl_vtx *)realloc(AO.fv, (size_t)n * 2 * sizeof *a);
                if (a) {
                    AO.fv = a;
                    AO.cfv = n * 2;
                }
            }
            /* every core, a run of triangles each into its own part of
             * AO.fv, each run its own draw (depth only: order is nobody's) */
            if (AO.fv && n <= AO.cfv) {
              int nt = n / 3, c;
#pragma omp parallel for if (nt > 4096)
              for (c = 0; c < AO_CHUNKS; c++) {
                int lo = (int)((long long)nt * c / AO_CHUNKS) * 3;
                int hi = (int)((long long)nt * (c + 1) / AO_CHUNKS) * 3;
                int ii, cnt = 0;
                rgl_vtx *base = AO.fv + lo;
                for (ii = lo; ii < hi; ii += 3) {
                    int k2;
                    if (SH.w[ii * 4 + 3] == 0.0f)
                        continue;       /* the stage's: drawn above */
                    for (k2 = 0; k2 < 3; k2++) {
                        const float *wp = SH.w + (ii + k2) * 4, *m = vp_m.m;
                        rgl_vtx *o = &base[cnt++];
                        memset(o, 0, sizeof *o);
                        o->x = m[0] * wp[0] + m[4] * wp[1] + m[8] * wp[2] + m[12];
                        o->y = m[1] * wp[0] + m[5] * wp[1] + m[9] * wp[2] + m[13];
                        o->z = m[2] * wp[0] + m[6] * wp[1] + m[10] * wp[2] + m[14];
                        o->w = m[3] * wp[0] + m[7] * wp[1] + m[11] * wp[2] + m[15];
                        o->rgba[0] = o->rgba[1] = o->rgba[2] = o->rgba[3] = 255;
                    }
                }
                ao_cn[c] = cnt;
              }
              for (c = 0; c < AO_CHUNKS; c++)
                  nv += ao_cn[c];
            }
        }
        if (nv) {
            rgl_frag f;
            rgl_pipe p;
            rgl_samp sm;
            rgl_rect vp;
            memset(&f, 0, sizeof f);
            f.tex_mode = RGL_TEX_NONE;
            f.shadow = RGL_AO_DEPTH | 1 << 4;   /* the fighters' layer (A) */
            memset(&p, 0, sizeof p);
            p.topo = RGL_TRIS;
            p.depth_test = p.depth_write = 1;
            p.cull = RGL_CULL_NONE;
            p.mask = 15;
            memset(&sm, 0, sizeof sm);
            sm.aniso = 1;
            vp.x = vp.y = 0;
            vp.w = w;
            vp.h = h;
            {
                int c, nt = n / 3;
                for (c = 0; c < AO_CHUNKS; c++)
                    if (ao_cn[c])
                        B->draw(&p, &f, 0, &sm, &vp, NULL,
                                AO.fv + (int)((long long)nt * c / AO_CHUNKS) * 3, ao_cn[c]);
            }
        }
    }
    /* PHOTO MODE's depth of field: the distance kept, copied as it is (the
     * pack is colour); without AMBIENT OCCLUSION that is all the passes do */
    if (rgl_post_want_depth) {
        rgl_rect a;
        if (POST.depth && (POST.dw != w || POST.dh != h)) {
            B->target_free(POST.depth);
            POST.depth = 0;
        }
        if (!POST.depth) {
            POST.depth = B->target_new(w, h, 1, 0);
            POST.dw = w;
            POST.dh = h;
        }
        a.x = a.y = 0;
        a.w = w;
        a.h = h;
        if (POST.depth) {
            B->blit(AO.target_d, &a, POST.depth, &a, 0);
            POST.depth_frame = g_frames_n;
        }
    }
    if (!rgl_ao) {
        B->target_use(cur_target(g_draw_fb));
        return;
    }
    if (rgl_ao_debug == 3 || rgl_ao_debug == 4) {   /* the depth itself, to look at */
        B->screen_map(AO.target_d);
        B->target_use(cur_target(g_draw_fb));
        AO.valid = 1;
        return;
    }
    /* 2 the occlusion, from the depth */
    B->target_use(AO.target_r);
    B->screen_map(AO.target_d);
    ao_quad(RGL_AO_PASS, w, h);
    if (rgl_ao_debug == 2) {            /* the occlusion before the blur */
        B->screen_map(AO.target_r);
        B->target_use(cur_target(g_draw_fb));
        AO.valid = 1;
        return;
    }
    /* 3 the blur, back into AO.depth */
    B->target_use(AO.target_d);
    B->screen_map(AO.target_r);
    ao_quad(RGL_AO_BLUR, w, h);
    /* 4: the scene reads the blurred occlusion */
    B->screen_map(AO.target_d);
    B->target_use(cur_target(g_draw_fb));
    AO.valid = 1;
}

/* PHOTO MODE's effects (render/rgl.h): the scene drawn out, the game's area
 * copied into a target of its own, and one full-screen draw of the shaders'
 * post_fx over it, the settings in the light block's first two lights and
 * the scene's distance as the shadow map when the depth pass kept it this
 * frame. The shadow map and the screen map are put back after. */
/* DLSS 5's interface mask made whole (rgl.h rgl_ff_layer_fix): the window
 * copied, then one full-screen draw writing its alpha alone -- 1 wherever
 * the interface touched the 3x3 about a pixel (shader mode RGL_LAYER_FIX) */
static struct { int color, w, h; } LF;

void rgl_ff_layer_fix(void)
{
    static const float q[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    rgl_light_block b;
    rgl_vtx v[6];
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;
    rgl_rect vp, to;
    int tw, th, i;

    if (!B || !B->screen_map || !B->lights || !rgl_layers)
        return;
    scene_flush();
    target_size(0, &tw, &th);
    if (tw <= 0 || th <= 0)
        return;
    if (!LF.color || LF.w != tw || LF.h != th) {
        if (LF.color)
            B->target_free(LF.color);
        LF.color = B->target_new(tw, th, 1, 0);
        LF.w = tw;
        LF.h = th;
        if (!LF.color)
            return;
    }
    vp.x = vp.y = 0;
    vp.w = tw;
    vp.h = th;
    to = vp;
    B->blit(0, &vp, LF.color, &to, 0);
    B->target_use(0);
    memset(&b, 0, sizeof b);
    b.aovp[2] = (float)tw;
    b.aovp[3] = (float)th;
    lights_send(&b);
    B->screen_map(LF.color);
    memset(v, 0, sizeof v);
    for (i = 0; i < 6; i++) {
        v[i].x = q[i][0];
        v[i].y = q[i][1];
        v[i].w = 1.0f;
        v[i].rgba[0] = v[i].rgba[1] = v[i].rgba[2] = v[i].rgba[3] = 255;
    }
    memset(&p, 0, sizeof p);
    p.topo = RGL_TRIS;
    p.cull = RGL_CULL_NONE;
    p.mask = 8;                         /* the alpha alone */
    memset(&f, 0, sizeof f);
    f.tex_mode = RGL_TEX_NONE;
    f.shadow = RGL_LAYER_FIX;
    memset(&sm, 0, sizeof sm);
    sm.aniso = 1;
    B->draw(&p, &f, 0, &sm, &vp, NULL, v, 6);
    B->screen_map(0);
}

int rgl_ff_post(const float *prm)
{
    static const float q[6][2] = { { -1, -1 }, { 1, -1 }, { 1, 1 }, { -1, -1 }, { 1, 1 }, { -1, 1 } };
    rgl_light_block b;
    rgl_vtx v[6];
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;
    rgl_rect vp, to;
    int t, tw, th, i, have;

    if (!B || !B->screen_map || !B->shadow_map || !B->lights || !prm)
        return 0;
    scene_flush();
    t = cur_target(g_draw_fb);
    target_size(t, &tw, &th);
    vp.x = S.viewport[0]; vp.y = S.viewport[1]; vp.w = S.viewport[2]; vp.h = S.viewport[3];
    if (vp.w <= 0 || vp.h <= 0)
        return 0;
    if (!POST.color || POST.w != vp.w || POST.h != vp.h) {
        if (POST.color)
            B->target_free(POST.color);
        POST.color = B->target_new(vp.w, vp.h, 1, 0);
        POST.w = vp.w;
        POST.h = vp.h;
        if (!POST.color)
            return 0;
    }
    to.x = to.y = 0;
    to.w = vp.w;
    to.h = vp.h;
    B->blit(t, &vp, POST.color, &to, 0);
    B->target_use(t);

    memset(&b, 0, sizeof b);
    memcpy(&b.l[0], prm, RGL_POST_PARAMS * sizeof(float));   /* l[0] and l[1] */
    b.aovp[0] = (float)vp.x;
    b.aovp[1] = (float)(th - (vp.y + vp.h));
    b.aovp[2] = (float)vp.w;
    b.aovp[3] = (float)vp.h;
    b.aoproj[2] = AO_FAR;
    have = POST.depth && POST.depth_frame == g_frames_n;
    b.aoparm2[3] = have ? 1.0f : 0.0f;
    lights_send(&b);
    B->screen_map(POST.color);
    B->shadow_map(have ? POST.depth : 0);

    memset(v, 0, sizeof v);
    for (i = 0; i < 6; i++) {
        v[i].x = q[i][0];
        v[i].y = q[i][1];
        v[i].w = 1.0f;
        v[i].rgba[0] = v[i].rgba[1] = v[i].rgba[2] = v[i].rgba[3] = 255;
    }
    memset(&p, 0, sizeof p);
    p.topo = RGL_TRIS;
    p.cull = RGL_CULL_NONE;
    p.mask = 7;                         /* the colour; the alpha as it was */
    memset(&f, 0, sizeof f);
    f.tex_mode = RGL_TEX_NONE;
    f.shadow = RGL_POST;
    memset(&sm, 0, sizeof sm);
    sm.aniso = 1;
    B->draw(&p, &f, 0, &sm, &vp, NULL, v, 6);

    B->screen_map(0);
    B->shadow_map(SH.valid ? SH.target : 0);
    return have;
}

/* the map from the casters held, then the held draws with it */
/* RTX REFLECTIONS (with RTX, Direct3D 12): a wet floor. The floor is where
 * the fighters' feet are, the lowest seen this fight; each frame the
 * scene's held draws -- what is above that floor and was drawn lit, so with
 * its place in the world -- are drawn again mirrored under it, at half size,
 * into a target the floor reads (shaders: rt_wet). A vertex mirrored is
 * the camera's view of it moved down twice its height: clip + (2f - 2z) *
 * the view-projection's z column. */
static int refl_want(void)
{
    return rgl_rt_on() && B->reflect_map && rgl_in_fight && !getenv("UMK3_NO_REFL");
}

/* the floor is found whenever RTX is on: the wet floor's materials need it
 * (shaders: rt_material), the mirrored scene only when reflections are */
#define TESS_SCALE 0.06f               /* RTX DISPLACEMENT: world units from black to white */

static int floor_want(void)
{
    return rgl_rt_on() && rgl_in_fight;
}

static void refl_block(rgl_light_block *b)
{
    memset(b->refl, 0, sizeof b->refl);
    memset(b->tess, 0, sizeof b->tess);
    if (rgl_tess && rgl_rt_on() && RF.have) {
        /* RTX DISPLACEMENT: the domain shader moves a vertex in the world
         * and its clip position with it (clip = projection x view x world) */
        mat4 view, m;
        if (invert(&SH.inv_view, &view)) {
            m = mul(&RF.proj, &view);
            memcpy(b->vp, m.m, sizeof b->vp);
            b->tess[0] = 1.0f;
            b->tess[1] = TESS_SCALE;
            b->tess[2] = 0.5f;          /* the mid level: no move */
            b->tess[3] = 1.0f;          /* the mip it is read at */
        }
    }
    if (!floor_want() || !RF.floor_ok)
        return;
    b->refl[0] = RF.floor_z;
    b->refl[2] = 1.0f;                  /* the floor known */
    if (!refl_want() || !RF.have || !RF.target)
        return;
    b->refl[1] = 1.0f;
    b->refl[3] = getenv("UMK3_REFL_VIEW") ? 1.0f : 0.0f;
    b->rvp[0] = (float)RF.vp.x;
    b->rvp[1] = (float)(RF.scene_h - (RF.vp.y + RF.vp.h));
    b->rvp[2] = (float)RF.vp.w;
    b->rvp[3] = (float)RF.vp.h;
}

/* the floor: the lowest of the fighters' lit vertices this frame, kept as
 * the lowest this fight (a jump lifts them, never the floor) */
static void refl_floor(void)
{
    int i, k, any = 0;
    float lo = 1e30f;
    if (g_frames_n - RF.seen > 30)
        RF.floor_ok = 0;                /* a scene of its own: found again */
    RF.seen = g_frames_n;
    for (i = 0; i < g_nheld; i++) {
        const held *h = &g_held[i];
        const rgl_vtx *v = g_hv + h->first;
        if (h->clear || (h->f.shadow & 15) != RGL_SHADOW_RECEIVE || (h->f.shadow >> 4) == 0)
            continue;
        for (k = 0; k < h->n; k++)
            if (v[k].p[2] < lo)
                lo = v[k].p[2];
        any = 1;
    }
    if (!any)
        return;
    {
        /* the floor itself: the commonest height of the stage's upward
         * faces within 0.4 of the fighters' lowest point (their feet sink
         * into it a little: their lowest point mirrored the floor just
         * under itself, which hid every reflection) */
        static int bins[80];
        int b, best = -1;
        memset(bins, 0, sizeof bins);
        for (i = 0; i < g_nheld; i++) {
            const held *h = &g_held[i];
            const rgl_vtx *v = g_hv + h->first;
            if (h->clear || (h->f.shadow & 15) != RGL_SHADOW_RECEIVE || (h->f.shadow >> 4) != 0)
                continue;
            for (k = 0; k < h->n; k++)
                if (v[k].n[2] > 0.9f && v[k].p[2] > lo - 0.4f && v[k].p[2] < lo + 0.4f)
                    bins[(int)((v[k].p[2] - (lo - 0.4f)) * 100.0f) % 80]++;
        }
        /* the upward face nearest the feet (a little above their lowest
         * point: they sink in), not the commonest -- the street's road is
         * a few big quads, its kerbs many small ones, and the kerb was
         * taken for the floor (Mary's street: no reflection on the road) */
        {
            int want = (int)((0.4f + 0.02f) * 100.0f);
            for (b = 0; b < 80; b++)
                if (bins[b] > 0 && (best < 0 || abs(b - want) < abs(best - want)))
                    best = b;
        }
        if (best >= 0)
            lo = lo - 0.4f + (best + 0.5f) * 0.01f;
    }
    if (!RF.floor_ok || fabsf(lo - RF.floor_z) > 0.02f)
        RF.floor_z = lo;
    RF.floor_ok = 1;
}

static void refl_pass(void)
{
    static rgl_vtx *mv;
    static int cmv;
    mat4 view, m;
    float C[4], z0, black[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
    rgl_rect r;
    int i, k, w, h, flat, nocull;
    rgl_light_block b;

    /* once a frame: the scene is let go many times a frame with the HD
     * stage (~25), and a pass each time was 0.5 s a frame (Mary: 2 fps) */
    if (RF.done == g_frames_n + 1)
        return;
    RF.on = 0;
    if (getenv("UMK3_LOG_REFL")) {
        static int n;
        if (n++ % 300 == 0)
            printf("reflections: want %d camera %d floor %d (z %.3f) target %d %dx%d, viewport %d %d %d %d\n", refl_want(), RF.have,
                   RF.floor_ok, RF.floor_z, RF.target, RF.w, RF.h, RF.vp.x, RF.vp.y, RF.vp.w, RF.vp.h);
    }
    if (!refl_want() || !RF.have || !RF.floor_ok || !invert(&SH.inv_view, &view))
        return;
    m = mul(&RF.proj, &view);
    for (k = 0; k < 4; k++)
        C[k] = m.m[2 * 4 + k];          /* world z's column */
    w = RF.vp.w / 4;                    /* a quarter: it is blurred */
    h = RF.vp.h / 4;
    if (w < 16 || h < 16)
        return;
    if (!RF.target || RF.w != w || RF.h != h) {
        B->reflect_map(0);
        if (RF.target)
            B->target_free(RF.target);
        RF.target = B->target_new(w, h, 1, 1);
        RF.w = w;
        RF.h = h;
        if (!RF.target)
            return;
    }
    z0 = RF.floor_z;
    if (getenv("UMK3_LOG_REFL")) {     /* port diagnostic: the camera's matrix against a held vertex */
        static int n;
        for (i = 0; i < g_nheld && n % 300 == 0; i++)
            if (!g_held[i].clear && (g_held[i].f.shadow & 15) == RGL_SHADOW_RECEIVE) {
                const rgl_vtx *q = g_hv + g_held[i].first;
                float c[4];
                for (k = 0; k < 4; k++)
                    c[k] = m.m[k] * q->p[0] + m.m[4 + k] * q->p[1] + m.m[8 + k] * q->p[2] + m.m[12 + k];
                printf("reflections: held clip %.3f %.3f %.3f %.3f, from the world %.3f %.3f %.3f %.3f (p %.2f %.2f %.2f)\n",
                       q->x, q->y, q->z, q->w, c[0], c[1], c[2], c[3], q->p[0], q->p[1], q->p[2]);
                {
                    int j, b = 0, hh;
                    for (hh = 0; hh < g_nheld; hh++)    /* the highest lit vertex of all */
                        if (!g_held[hh].clear && (g_held[hh].f.shadow & 15) == RGL_SHADOW_RECEIVE
                            && g_held[hh].n > 0 && (g_hv + g_held[hh].first)->p[2] > q[b].p[2]) {
                            q = g_hv + g_held[hh].first;
                            b = 0;
                            for (j = 1; j < g_held[hh].n; j++)
                                if (q[j].p[2] > q[b].p[2])
                                    b = j;
                        }
                    float d = 2.0f * (z0 - q[b].p[2]);
                    printf("reflections: highest p %.2f %.2f %.2f clip %.2f %.2f %.2f %.2f -> mirrored %.2f %.2f %.2f %.2f; C %.3f %.3f %.3f %.3f; eye %.2f %.2f %.2f\n",
                           q[b].p[0], q[b].p[1], q[b].p[2], q[b].x, q[b].y, q[b].z, q[b].w,
                           q[b].x + d * C[0], q[b].y + d * C[1], q[b].z + d * C[2], q[b].w + d * C[3],
                           C[0], C[1], C[2], C[3], SH.inv_view.m[12], SH.inv_view.m[13], SH.inv_view.m[14]);
                }
                break;
            }
        n++;
    }
    flat = getenv("UMK3_REFL_FLAT") != NULL;   /* read once: per vertex it cost 25 ms a frame */
    nocull = getenv("UMK3_REFL_NOCULL") != NULL;
    B->reflect_map(0);                  /* not read while drawn into */
    B->target_use(RF.target);
    B->clear(NULL, 1, black, 1, 1.0f);
    b = g_lb_last;                      /* the floor reads no reflection here */
    b.refl[1] = 0.0f;
    memset(b.pad, 0, sizeof b.pad);    /* nor traces: the shadow map and HBAO, at a quarter of the cost */
    lights_send(&b);
    r.x = r.y = 0;
    r.w = w;
    r.h = h;
    for (i = 0; i < g_nheld; i++) {
        held *hd = &g_held[i];
        const rgl_vtx *v = g_hv + hd->first;
        rgl_pipe p;
        rgl_frag f;
        float hi = -1e30f;
        if (hd->clear || (hd->f.shadow & 15) != RGL_SHADOW_RECEIVE || !hd->p.depth_test)
            continue;
        for (k = 0; k < hd->n; k++)
            if (v[k].p[2] > hi)
                hi = v[k].p[2];
        if (hi <= z0 + 0.05f)           /* the floor itself, and under it */
            continue;
        if (hd->n > cmv) {
            rgl_vtx *a = (rgl_vtx *)realloc(mv, (size_t)hd->n * 2 * sizeof *a);
            if (!a)
                break;
            mv = a;
            cmv = hd->n * 2;
        }
        for (k = 0; k < hd->n; k++) {
            float d = flat ? 0.0f : 2.0f * (z0 - v[k].p[2]);
            mv[k] = v[k];
            mv[k].x += d * C[0];
            mv[k].y += d * C[1];
            mv[k].z += d * C[2];
            mv[k].w += d * C[3];
        }
        p = hd->p;
        f = hd->f;
        p.cull = nocull ? RGL_CULL_NONE : p.cull == RGL_CULL_FRONT ? RGL_CULL_BACK : p.cull == RGL_CULL_BACK ? RGL_CULL_FRONT : p.cull;
        p.mask &= 15;                   /* no DLSS 5 layers here */
        f.layer = 0.0f;
        f.shadow = RGL_SHADOW_NONE;     /* unlit: blurred in the floor anyway, a tenth of the cost */
        f.lit = 0;
        f.bump = 0.0f;
        {
            /* triangle by triangle: only what stands above the floor -- the
             * stage draws its floor and walls together, and the floor
             * mirrored onto itself hid every reflection under it */
            static unsigned *ix;
            static int cix;
            int nt = hd->ni ? hd->ni / 3 : hd->n / 3, t, nk = 0;
            const unsigned *src = hd->ni ? g_hi + hd->ifirst : NULL;
            if (p.topo != RGL_TRIS)
                continue;
            if (nt * 3 > cix) {
                unsigned *a = (unsigned *)realloc(ix, (size_t)nt * 3 * sizeof *a);
                if (!a)
                    continue;
                ix = a;
                cix = nt * 3;
            }
            for (t = 0; t < nt; t++) {
                unsigned a0 = src ? src[t * 3] : (unsigned)(t * 3);
                unsigned a1 = src ? src[t * 3 + 1] : (unsigned)(t * 3 + 1);
                unsigned a2 = src ? src[t * 3 + 2] : (unsigned)(t * 3 + 2);
                float top = v[a0].p[2];
                if (v[a1].p[2] > top) top = v[a1].p[2];
                if (v[a2].p[2] > top) top = v[a2].p[2];
                if (top <= z0 + 0.05f)
                    continue;
                /* what the floor can show: not far above it, nor behind the
                 * camera once mirrored (a triangle across the eye's plane
                 * covered the target many times over: 0.5 s a frame with
                 * the HD stage) */
                if (v[a0].p[2] > z0 + 4.0f && v[a1].p[2] > z0 + 4.0f && v[a2].p[2] > z0 + 4.0f)
                    continue;
                if (mv[a0].w <= 0.05f || mv[a1].w <= 0.05f || mv[a2].w <= 0.05f)
                    continue;
                ix[nk++] = a0;
                ix[nk++] = a1;
                ix[nk++] = a2;
            }
            if (nk) {
                B->draw_indexed(&p, &f, hd->tex, &hd->sm, &r, NULL, mv, hd->n, ix, nk);
                g_refl_ms[2] += 1.0;
                g_refl_ms[3] += hd->n;
            }
        }
    }
    if (getenv("UMK3_REFL_DUMP") && B->read) {   /* port diagnostic: the mirrored scene, once */
        static int n;
        if (++n == atoi(getenv("UMK3_REFL_DUMP"))) {
            unsigned char *px = (unsigned char *)malloc((size_t)w * h * 4);
            FILE *fo = px ? fopen("umk3-refl.ppm", "wb") : NULL;
            if (fo) {
                B->read(RF.target, &r, px);
                fprintf(fo, "P6 %d %d 255\n", w, h);
                for (k = 0; k < w * h; k++)
                    fwrite(px + k * 4, 1, 3, fo);
                fclose(fo);
            }
            free(px);
        }
    }
    B->target_use(cur_target(g_draw_fb));
    lights_send(&g_lb_last);
    B->reflect_map(RF.target);
    RF.on = 1;
    RF.done = g_frames_n + 1;
}

static void scene_flush(void)
{
    int i, k;
    double t0;

    if (!B || !g_nheld) {
        SH.nw = 0;
        SH.caster = SH.ids = 0;
        return;
    }
    t0 = rgl_now_ms();
    rgl_shadow_tris = SH.nw / 12;
    g_nruns = 0;
    if (rgl_shadows && B->shadow_map) {
        cast_runs();
        if (B->casters)
            B->casters(SH.w, SH.nw / 4);
    }
    if (floor_want()) {
        double tf = rgl_now_ms();
        refl_floor();                   /* RTX REFLECTIONS: before the lights' block */
        g_refl_ms[0] += rgl_now_ms() - tf;
    }
    if (rgl_shadows)
        lights_build();
    else
        g_nemit = 0;
    if (rgl_shadows)
        shadow_build();
    else {
        shadow_drop();
        SH.nw = 0;
    }
    if (getenv("UMK3_LOG_SHADOW")) {    /* when the map comes and goes, why */
        static int last = -1;
        if (g_sh_why != last)
            printf("shadow: %s (held %d, scene %d)\n",
                   g_sh_why == 0 ? "map" : g_sh_why == 1 ? "none: no caster"
                   : g_sh_why == 2 ? "none: no fighter" : "none: size", g_nheld, SH.scene);
        last = g_sh_why;
    }
    /* each receiver put in the map's light; before the occlusion's passes,
     * which do not read it, so the scene's vertices are sent once for them
     * and for the draws below */
    for (i = 0; i < g_nheld && SH.valid; i++) {
        held *h = &g_held[i];
        rgl_vtx *v = g_hv + h->first;
        const float *m = SH.light.m;
        if (h->clear || (h->f.shadow & 15) != RGL_SHADOW_RECEIVE)
            continue;
#pragma omp parallel for if (h->n > 8192)
        for (k = 0; k < h->n; k++) {
            const float x = v[k].s[0], y = v[k].s[1], z = v[k].s[2], w = v[k].s[3];
            v[k].s[0] = m[0] * x + m[4] * y + m[8] * z + m[12] * w;
            v[k].s[1] = m[1] * x + m[5] * y + m[9] * z + m[13] * w;
            v[k].s[2] = m[2] * x + m[6] * y + m[10] * z + m[14] * w;
            v[k].s[3] = m[3] * x + m[7] * y + m[11] * z + m[15] * w;
        }
    }
    if (B->geometry)
        B->geometry(g_hv, g_nhv, g_hi, g_nhi);
    ao_passes();                        /* AMBIENT OCCLUSION: before the draws (and
                                         * while the casters' triangles are held) */
    SH.nw = 0;
    for (i = 0; i < g_nheld; i++) {
        held *h = &g_held[i];
        if (!h->clear && (h->f.shadow & 15) == RGL_SHADOW_RECEIVE && !SH.valid)
            h->f.shadow = RGL_SHADOW_NONE;
    }
    {
        double tr = rgl_now_ms();
        refl_pass();                    /* RTX REFLECTIONS: the mirrored scene first */
        g_refl_ms[1] += rgl_now_ms() - tr;
    }
    for (i = 0; i < g_nheld; i++) {
        held *h = &g_held[i];
        rgl_vtx *v = g_hv + h->first;

        if (h->clear) {
            B->clear(h->has_sc ? &h->sc : NULL, h->color, h->rgba, h->depth, 1.0f);
            continue;
        }
        if (h->ni)
            B->draw_indexed(&h->p, &h->f, h->tex, &h->sm, &h->vp, h->has_sc ? &h->sc : NULL,
                            v, h->n, g_hi + h->ifirst, h->ni);
        else
            B->draw(&h->p, &h->f, h->tex, &h->sm, &h->vp, h->has_sc ? &h->sc : NULL, v, h->n);
    }
    if (B->geometry)
        B->geometry(NULL, 0, NULL, 0);
    if (B->casters)
        B->casters(NULL, 0);
    g_nheld_last = g_nheld;
    g_nheld = g_nhv = g_nhi = 0;
    RF.have = 0;
    if (AO.valid)                       /* AMBIENT OCCLUSION: done with it */
        B->screen_map(0);
    AO.valid = AO.have = AO.fighter_own = 0;
    rgl_shadow_ms += rgl_now_ms() - t0;
    if (getenv("UMK3_LOG_REFL")) {
        static int fr;
        if (++fr % 120 == 0) {
            printf("reflections: per frame %.1f ms the floor, %.1f ms the pass, %.0f draws, %.0f vertices; held %d draws\n",
                   g_refl_ms[0] / 120, g_refl_ms[1] / 120, g_refl_ms[2] / 120, g_refl_ms[3] / 120, g_nheld_last);
            memset(g_refl_ms, 0, sizeof g_refl_ms);
        }
    }
}

/* a picture about to change: the held draws go first only when one of them
 * is drawn with it. Let go for any other (the liquid of THE BALCONY's well,
 * a new picture of it most frames), the stage went before its fighters were
 * in the shadow map, and their shadows came and went (Mary) */
static void held_flush(const ff_tex *x)
{
    int i;

    if (!x->handle)
        return;
    for (i = 0; i < g_nheld; i++)
        if (g_held[i].tex == x->handle) {
            scene_flush();
            return;
        }
}

/* one vertex out: position transformed, colour and texture coordinate */
static void put(rgl_vtx *o, const float p[4], const float c[4], float s, float t,
                const float *nrm)
{
    const float *m = g_mvp.m;
    const float *x = g_tx.s[g_tx.top].m;

    o->x = m[0] * p[0] + m[4] * p[1] + m[8] * p[2] + m[12] * p[3];
    o->y = m[1] * p[0] + m[5] * p[1] + m[9] * p[2] + m[13] * p[3];
    o->z = m[2] * p[0] + m[6] * p[1] + m[10] * p[2] + m[14] * p[3];
    o->w = m[3] * p[0] + m[7] * p[1] + m[11] * p[2] + m[15] * p[3];
    o->rgba[0] = ub(c[0]); o->rgba[1] = ub(c[1]); o->rgba[2] = ub(c[2]); o->rgba[3] = ub(c[3]);
    o->u = x[0] * s + x[4] * t + x[12];
    o->v = x[1] * s + x[5] * t + x[13];
    if (g_sh_on || MK.on || MK.stage || CA.on) {
        const float *h = g_shm.m;
        o->s[0] = h[0] * p[0] + h[4] * p[1] + h[8] * p[2] + h[12] * p[3];
        o->s[1] = h[1] * p[0] + h[5] * p[1] + h[9] * p[2] + h[13] * p[3];
        o->s[2] = h[2] * p[0] + h[6] * p[1] + h[10] * p[2] + h[14] * p[3];
        o->s[3] = h[3] * p[0] + h[7] * p[1] + h[11] * p[2] + h[15] * p[3];
        /* DYNAMIC LIGHTS: where it is in the world, and its normal turned
         * with it (the game scales its meshes evenly: no inverse
         * transpose), made unit */
        o->p[0] = o->s[0]; o->p[1] = o->s[1]; o->p[2] = o->s[2];
        if (nrm) {
            float a = h[0] * nrm[0] + h[4] * nrm[1] + h[8] * nrm[2];
            float b = h[1] * nrm[0] + h[5] * nrm[1] + h[9] * nrm[2];
            float d = h[2] * nrm[0] + h[6] * nrm[1] + h[10] * nrm[2];
            float l = a * a + b * b + d * d;
            l = l > 1e-20f ? 1.0f / sqrtf(l) : 0.0f;
            o->n[0] = a * l; o->n[1] = b * l; o->n[2] = d * l;
        } else
            o->n[0] = o->n[1] = o->n[2] = 0.0f;
    } else {
        o->s[0] = o->s[1] = o->s[2] = o->s[3] = 0.0f;
        memset(o->n, 0, sizeof o->n);
        memset(o->p, 0, sizeof o->p);
    }
}

static void from_arrays(rgl_vtx *o, int i)
{
    float p[4] = { 0, 0, 0, 1 }, c[4], s = S.tc[0], t = S.tc[1];
    int k;

    if (g_va.on && g_va.p) {
        const unsigned char *e = elem(&g_va, i);
        for (k = 0; k < g_va.size && k < 4; k++)
            p[k] = comp(e, g_va.type, k);
    }
    if (g_ca.on && g_ca.p) {
        const unsigned char *e = elem(&g_ca, i);
        float sc = g_ca.type == E_UNSIGNED_BYTE ? 1.0f / 255.0f : 1.0f;
        c[3] = 1.0f;
        for (k = 0; k < g_ca.size && k < 4; k++)
            c[k] = comp(e, g_ca.type, k) * sc;
    } else
        memcpy(c, S.color, sizeof c);
    if (g_ta.on && g_ta.p) {
        const unsigned char *e = elem(&g_ta, i);
        s = comp(e, g_ta.type, 0);
        t = g_ta.size > 1 ? comp(e, g_ta.type, 1) : 0.0f;
    }
    if (g_na.on && g_na.p) {
        const unsigned char *e = elem(&g_na, i);
        float n[3];
        for (k = 0; k < 3; k++)
            n[k] = comp(e, g_na.type, k);
        put(o, p, c, s, t, n);
        return;
    }
    put(o, p, c, s, t, NULL);
}

static unsigned char bf(GLenum f)
{
    switch (f) {
    case E_ZERO: return RGL_BF_ZERO;
    case E_ONE: return RGL_BF_ONE;
    case E_SRC_ALPHA: return RGL_BF_SRC_ALPHA;
    case E_ONE_MINUS_SRC_ALPHA: return RGL_BF_ONE_MINUS_SRC_ALPHA;
    case E_DST_ALPHA: return RGL_BF_DST_ALPHA;
    case E_ONE_MINUS_DST_ALPHA: return RGL_BF_ONE_MINUS_DST_ALPHA;
    case E_SRC_COLOR: return RGL_BF_SRC_COLOR;
    case E_ONE_MINUS_SRC_COLOR: return RGL_BF_ONE_MINUS_SRC_COLOR;
    case E_DST_COLOR: return RGL_BF_DST_COLOR;
    case E_ONE_MINUS_DST_COLOR: return RGL_BF_ONE_MINUS_DST_COLOR;
    }
    return RGL_BF_ONE;
}

#ifdef UMK3_GODOT
unsigned long long rgl_vk_lend(int i, int *w, int *h, int *levels, int *born);
static void catch_draw(const rgl_pipe *p, const rgl_frag *f, const rgl_samp *sm, int handle, const rgl_vtx *v, int n)
{
    int ni = g_sub_idx ? g_sub_ni : n, i, turn = p->cull == RGL_CULL_BACK, w, h, l, born = 0, glows;
    float *o;

    if (CA.nd >= CATCH_DRAWS)
        return;
    /* what glows (skin_mats.c glow_draw). An eye is two draws, one that covers
     * what is there and one that adds its light, by the same measure: here one
     * alone, laid over it. Without the second the first left Sindel's and
     * Ermac's eyes a dark round no model of theirs has. */
    if (p->blend && p->src == RGL_BF_ZERO) {
        CA.covered = 1;
        return;
    }
    glows = p->blend && p->dst == RGL_BF_ONE ? CA.covered ? 32 : 32 | 64 : 0;
    CA.covered = 0;
    if (CA.nv + n > CA.cv) {
        float *q = (float *)realloc(CA.v, (size_t)(CA.nv + n) * 2 * 12 * sizeof *q);
        if (!q)
            return;
        CA.v = q;
        CA.cv = (CA.nv + n) * 2;
    }
    if (CA.ni + ni > CA.ci) {
        unsigned *q = (unsigned *)realloc(CA.i, (size_t)(CA.ni + ni) * 2 * sizeof *q);
        if (!q)
            return;
        CA.i = q;
        CA.ci = (CA.ni + ni) * 2;
    }
    o = CA.v + CA.nv * 12;
    for (i = 0; i < n; i++, o += 12) {
        int k;
        memcpy(o, v[i].p, 3 * sizeof *o);
        o[3] = v[i].u;
        memcpy(o + 4, v[i].n, 3 * sizeof *o);
        o[7] = v[i].v;
        for (k = 0; k < 4; k++)
            o[8 + k] = v[i].rgba[k] / 255.0f;
    }
    for (i = 0; i < ni; i++) {          /* Godot's front winds the other way */
        int at = turn && i % 3 ? i + (i % 3 == 1 ? 1 : -1) : i;
        CA.i[CA.ni + i] = (unsigned)CA.nv + (g_sub_idx ? g_sub_idx[at] : (unsigned)at);
    }
    memset(CA.d[CA.nd], 0, sizeof CA.d[0]);
    CA.d[CA.nd][0].i = CA.ni;
    CA.d[CA.nd][1].i = ni;
    CA.d[CA.nd][2].i = f->tex_mode == RGL_TEX_NONE ? 0 : handle;
    CA.d[CA.nd][3].i = f->mkx;
    if (rgl_vk_lend(CA.d[CA.nd][2].i, &w, &h, &l, &born))
        CA.d[CA.nd][4].i = born;
    if (rgl_vk_lend(f->mkx, &w, &h, &l, &born))
        CA.d[CA.nd][5].i = born;
    CA.d[CA.nd][6].i = p->blend | (p->cull != RGL_CULL_NONE) << 1 | (sm->wrap_s_clamp || sm->wrap_t_clamp) << 2
                     | (f->tex_mode == RGL_TEX_REPLACE) << 3 | (f->alpha_func != 0) << 4 | glows;
    CA.d[CA.nd][7].f = f->alpha_ref;
    for (i = 0; i < 9; i++)
        CA.d[CA.nd][8 + i].f = f->mk[i];
    CA.nd++;
    CA.nv += n;
    CA.ni += ni;
}

/* What was kept, to Godot (+4 the second fighter's): 0 the head, the lights and the draws, 1 the corners
 * (whole rows of 512, three texels each), 2 the triangles */
const void *rgl_caught(int k, long long *bytes)
{
    static union { int i; float f; } head[CATCH_HEAD + RGL_MAX_LIGHTS * 16 + CATCH_DRAWS * CATCH_DRAW];
    unsigned hash = 2166136261u;
    ff_tex *room = MK.n ? tex(MK.room, 0) : NULL;
    int i, w, h, l, born = 0;

    g_caught_at = k >> 2 & 1;
    k &= 3;
    if (k == 2) {
        *bytes = (long long)CA.ni * 4;
        return CA.i;
    }
    if (k == 1) {
        int rows = (CA.nv + 511) / 512;
        if (rows * 512 > CA.cv) {
            float *q = (float *)realloc(CA.v, (size_t)rows * 512 * 12 * sizeof *q);
            if (!q)
                return NULL;
            CA.v = q;
            CA.cv = rows * 512;
        }
        *bytes = (long long)rows * 512 * 48;
        return CA.v;
    }
    memset(head, 0, sizeof head);
    for (i = 0; i < CA.ni; i++)
        hash = (hash ^ CA.i[i]) * 16777619u;
    for (i = 0; i < CA.nd; i++)
        hash = (hash ^ (unsigned)CA.d[i][0].i) * 16777619u;
    head[0].i = CA.nv;
    head[1].i = CA.ni;
    head[2].i = CA.nd;
    head[3].i = (int)(hash & 0x7fffffff);
    if (room && rgl_vk_lend(room->handle, &w, &h, &l, &born)) {
        head[4].i = room->handle;
        head[5].i = born;
    }
    head[6].i = MK.n;
    head[7].f = MK.boost;
    head[8].i = MK.tones;
    head[9].i = MK.lit || g_sky_stage;
    memcpy(&head[CATCH_HEAD], MK.l, (size_t)MK.n * sizeof MK.l[0]);
    memcpy(&head[CATCH_HEAD + RGL_MAX_LIGHTS * 16], CA.d, (size_t)CA.nd * sizeof CA.d[0]);
    *bytes = (long long)(CATCH_HEAD + RGL_MAX_LIGHTS * 16 + CA.nd * CATCH_DRAW) * 4;
    return head;
}
#endif

/* the assembled primitives to the backend */
/* The Waterfront's water (meshes water000..031): a row of quads, each the
 * same atlas cell from u 0.01 to 0.24 -- inset from the cell's edges so
 * the neighbour does not bleed in. Quad after quad, the picture's 0.24
 * column met the next one's 0.01: not neighbours, a jump at every join, a
 * line running into the distance (Mary: the water's seam). Every other
 * quad mirrored across its cell: at each join both sides read the same
 * column. Waves have no left or right to give it away. */
static void water_mirror(rgl_vtx *v, int n)
{
    int q, i;
    for (q = 0; q + 5 < n; q += 6) {
        float x0 = 1e30f, x1 = -1e30f, u0 = 1e30f, u1 = -1e30f, w;
        long idx;
        for (i = 0; i < 6; i++) {
            const rgl_vtx *a = &v[q + i];
            if (a->p[0] < x0) x0 = a->p[0];
            if (a->p[0] > x1) x1 = a->p[0];
            if (a->u < u0) u0 = a->u;
            if (a->u > u1) u1 = a->u;
        }
        w = x1 - x0;
        if (w < 1e-3f)
            continue;
        idx = (long)floorf((x0 + 4096.0f) / w + 0.5f);
        if (idx & 1)
            for (i = 0; i < 6; i++)
                v[q + i].u = u0 + u1 - v[q + i].u;
    }
}

/* an atlas cell: every texture coordinate inside the texture and spanning
 * less than half of it -- one picture of several in the texture (the
 * Waterfront's water, 0.01..0.24 a quad, a cell of four). Mip levels blend
 * a cell's edge with its neighbour's, so forced on such a draw they drew
 * a line at every quad's edge (Mary: the water's seam) */
static int atlas_cell(const rgl_vtx *v, int n)
{
    float u0 = 1e30f, u1 = -1e30f, v0 = 1e30f, v1 = -1e30f;
    int i;
    for (i = 0; i < n; i++) {
        if (v[i].u < u0) u0 = v[i].u;
        if (v[i].u > u1) u1 = v[i].u;
        if (v[i].v < v0) v0 = v[i].v;
        if (v[i].v > v1) v1 = v[i].v;
    }
    return u0 >= -0.001f && u1 <= 1.001f && v0 >= -0.001f && v1 <= 1.001f
           && (u1 - u0 < 0.5f || v1 - v0 < 0.5f);
}

#define SKY_DIST 70.0f                  /* submit: the far backdrop, world units from the eye */
static void submit(int topo, rgl_vtx *v, int n)
{
    int backdrop = 0;
    if (getenv("UMK3_LOG_WATER") && g_mesh_now && strncmp(g_mesh_now, "water", 5) == 0 && n > 0) {
        static unsigned last_frame;     /* port diagnostic: each water mesh's uv range, two frames */
        static int frames;
        float u0 = 1e30f, u1 = -1e30f, w0 = 1e30f, w1 = -1e30f, x0 = 1e30f, x1 = -1e30f;
        int i;
        for (i = 0; i < n; i++) {
            if (v[i].u < u0) u0 = v[i].u;
            if (v[i].u > u1) u1 = v[i].u;
            if (v[i].v < w0) w0 = v[i].v;
            if (v[i].v > w1) w1 = v[i].v;
            if (v[i].p[0] < x0) x0 = v[i].p[0];
            if (v[i].p[0] > x1) x1 = v[i].p[0];
        }
        if (g_frames_n != last_frame) {
            last_frame = g_frames_n;
            frames++;
        }
        if (frames > 300 && frames < 303)
            printf("water: frame %u %s n %d x %.2f..%.2f u %.3f..%.3f v %.3f..%.3f tex %d\n", g_frames_n, g_mesh_now,
                   n, x0, x1, u0, u1, w0, w1, S.texture);
    }
    rgl_pipe p;
    rgl_frag f;
    rgl_samp sm;
    rgl_rect vp, sc;
    ff_tex *t = S.texture ? tex(S.bound, 0) : NULL;
    int handle = t && t->handle ? t->handle : 0;

    if (!B || n <= 0)
        return;
    if (S.cull && S.cull_mode == E_FRONT_AND_BACK && topo == RGL_TRIS)
        return;
    memset(&p, 0, sizeof p);
    p.topo = (unsigned char)topo;
    p.blend = S.blend;
    p.src = bf(S.src);
    p.dst = bf(S.dst);
    p.depth_test = S.depth_test;
    p.depth_write = S.depth_test && S.depth_mask;
    p.cull = !S.cull || topo != RGL_TRIS ? RGL_CULL_NONE
           : S.cull_mode == E_FRONT ? RGL_CULL_FRONT : RGL_CULL_BACK;
    p.mask = (unsigned char)(S.mask[0] | S.mask[1] << 1 | S.mask[2] << 2 | S.mask[3] << 3);

    memset(&f, 0, sizeof f);
    f.tex_mode = !handle ? RGL_TEX_NONE : S.env == E_REPLACE ? RGL_TEX_REPLACE : RGL_TEX_MODULATE;
    f.alpha_func = S.alpha_test ? (int)S.alpha_func : 0;
    f.alpha_ref = S.alpha_ref;
    if (rgl_layers) {
        /* DLSS 5's layers (rgl.h): the 3D scene's camera is the stage, or a
         * fighter while one is drawn; anything else (the HUD, menus, 2D) 0 */
        /* outside a fight (the menus, the select screen's turning
         * fighters, the Esc menu) nothing is the scene: menus are never
         * touched (Mary) */
        float v = !g_scene_cam || !rgl_in_fight ? 1.0f : 0.0f;
        f.layer = (p.blend ? 1.0f : 3.0f) + v;
        p.mask |= 0x10;                 /* the backend's layered blend */
    }
    if (g_sh_on == 2 && topo == RGL_TRIS
        && !(MK.stage && !SH.caster && roof_kind() == 27.0f)) {  /* THE STREET's bank would black the whole street out (Mary) */
        if (rgl_rt_on())                /* RTX: the same casters, traced */
            rt_add(v, n, g_sub_idx, g_sub_ni, SH.caster);
        if (g_sub_idx)
            shadow_cast_idx(v, g_sub_idx, g_sub_ni, SH.caster);
        else
            shadow_cast(v, n, SH.caster);
    }
    if (g_sh_proxy == 1)
        return;                         /* a stand-in, cast and not drawn */
    /* a receiver's own caster id above the mode: its texels are skipped */
    f.shadow = g_sh_on ? RGL_SHADOW_RECEIVE | SH.caster << 4 : RGL_SHADOW_NONE;
    /* ENHANCED LIGHTING's relief (tex_bump): on what is lit by the map's
     * light -- all of the stage, its blended parts too (Mary), but not what
     * adds light (the glow, the sparks) or a fighter's see-through draws --
     * the stage strong, a fighter's skin at a touch of it: his textures
     * have their light painted in, and more makes them dirty */
    if (g_sh_on && t && handle && topo == RGL_TRIS
        && !(p.blend && p.dst == RGL_BF_ONE) && (p.depth_write || !SH.caster))
        f.bump = (t->bump > 0.0f ? t->bump : 1e-4f)   /* flat: the specular still */
               * (SH.caster ? BUMP_FIGHTER : BUMP_STAGE);
    if (f.bump > 0.0f && !SH.caster && g_sky_stage && cfg_no_relief(g_mesh_now))
        f.bump = 0.0f;                  /* the stage's file: this one flat */
    else if (f.bump > 0.0f && !SH.caster && g_sky_stage)
        f.bump *= g_cfg.relief;         /* the stage's file: more or less relief */
    if (g_sh_on && topo == RGL_TRIS && n >= 6 && !g_sub_idx && g_mesh_now
        && strncmp(g_mesh_now, "water", 5) == 0)
        water_mirror(v, n);             /* the Waterfront's seams */
    /* the far backdrop -- the sky, a skyline -- as the game drew it: its
     * texture alone, no relief, no lights, no shadow, none of RTX (Mary:
     * relief on the sky looked wrong). Past SKY_DIST from the eye, the
     * fight's arena being within about 30 */
    if (g_sh_on && !SH.caster && topo == RGL_TRIS && n > 0) {
        float c[3] = { 0.0f, 0.0f, 0.0f }, d2;
        (void)0;
        int i, k;
        for (i = 0; i < n; i++)
            for (k = 0; k < 3; k++)
                c[k] += v[i].p[k];
        d2 = 0.0f;
        for (k = 0; k < 3; k++) {
            float e = c[k] / (float)n - SH.inv_view.m[12 + k];
            d2 += e * e;
        }
        if (d2 > SKY_DIST * SKY_DIST && !(g_sky_stage && cfg_lit(g_mesh_now))) {   /* lit=: lit though far */
            f.bump = 0.0f;
            backdrop = 1;               /* unlit after the lights' notes, below */
        }
    }
    /* DYNAMIC LIGHTS: what is lit by them, what gives them */
    if (g_sh_on && rgl_shadows && topo == RGL_TRIS) {
        if (p.blend && p.dst == RGL_BF_ONE)
            emit_note(t, v, n);
        else {
            f.lit = SH.caster ? 2 : 1;
            if (!SH.caster && handle)
                sky_note(t, v, n);      /* the stage's: is it the sky? */
            if (!SH.caster && g_mesh_now)
                mesh_note(g_mesh_now, v, n);    /* for the lights anchored to it */
        }
        /* an emissive material (Mary): the game's fullbright meshes and
         * the stage file's emissive ones are light themselves -- not
         * shadowed, occluded or tinted, and a light of their colour */
        if (!SH.caster && g_sky_stage && ((g_mesh_fb && !cfg_lit(g_mesh_now)) || cfg_emissive(g_mesh_now))
            && !(p.blend && p.dst == RGL_BF_ONE) && g_mesh_fb != 2) {
            emit_note(t, v, n);
            f.lit = 0;
            f.bump = 0.0f;
            f.shadow = RGL_SHADOW_NONE;
        }
        if (g_mesh_fb == 2) {           /* its light is in its picture, and it gives none */
            f.lit = 0;
            f.bump = 0.0f;
            f.shadow = RGL_SHADOW_NONE;
        }
    }
    if (backdrop) {                     /* the far backdrop: its texture alone */
        f.lit = 0;
        f.shadow = RGL_SHADOW_NONE;
    }

    memset(&sm, 0, sizeof sm);
    if (t) {
        sm.mag_linear = t->mag != E_NEAREST;
        sm.min_linear = t->min == E_LINEAR || t->min == E_LINEAR_MIPMAP_NEAREST
                     || t->min == E_LINEAR_MIPMAP_LINEAR;
        sm.mip = t->levels <= 1 || t->min == E_NEAREST || t->min == E_LINEAR ? 0
               : t->min == E_NEAREST_MIPMAP_NEAREST || t->min == E_LINEAR_MIPMAP_NEAREST ? 1 : 2;
        sm.wrap_s_clamp = t->ws != E_REPEAT;
        sm.wrap_t_clamp = t->wt != E_REPEAT;
        sm.aniso = (unsigned char)(t->aniso < 1.0f ? 1 : t->aniso > 16.0f ? 16 : t->aniso);
        /* ENHANCED LIGHTING: the 3D scene's textures sampled through their
         * mip levels, trilinear and anisotropic, though the game asked for
         * none -- the iPhone's screen was too small to show the moire a far
         * wall makes at PC resolutions (Mary). Not a texture changed in
         * place: its levels are the old picture */
        if (rgl_shadows && g_sh_on && t->levels > 1 && !t->subbed && !atlas_cell(v, n)) {
            sm.min_linear = 1;
            sm.mip = 2;
            if (sm.aniso < 16)
                sm.aniso = 16;
        }
    }
    if (MK.on) {                        /* ILUMINACION MKX */
        mkx_draw(&f, &sm, t);
        if (rgl_strands && sm.mip)
            sm.sharp = 4;                 /* one level: at three it is grain */
    } else if ((MK.stage || (MK.lit && (roof_kind() == 12.0f || roof_kind() == 48.0f)))   /* the smoke is a scene of its own, drawn after the stage's */
             && !SH.caster && topo == RGL_TRIS && n > 0 && (!(p.blend && p.dst == RGL_BF_ONE) || mesh_sky() || roof_kind() > 0.0f)
             && g_pr.s[g_pr.top].m[11] != 0.0f) {
        float c[3] = { 0, 0, 0 }, d2 = 0.0f;
        int i, k, plain;
        for (i = 0; i < n; i++)
            for (k = 0; k < 3; k++)
                c[k] += v[i].p[k];
        for (k = 0; k < 3; k++)
            d2 += (c[k] / (float)n - mkx_view()->m[12 + k]) * (c[k] / (float)n - mkx_view()->m[12 + k]);
        plain = (d2 > SKY_DIST * SKY_DIST || g_mesh_fb || cfg_emissive(g_mesh_now)) && !cfg_lit(g_mesh_now);
        mkx_stage_draw(&f, t, plain);
        if (f.mkx && p.blend && (roof_kind() == 7.0f || roof_kind() == 12.0f)) {   /* over the sky by its alpha, not added to it */
            p.blend = 1;
            p.src = RGL_BF_SRC_ALPHA;
            p.dst = RGL_BF_ONE_MINUS_SRC_ALPHA;
        }
    }
    if (MK.on && getenv("UMK3_LOG_MKX")) {
        static int c; int i, k; float lo[3], hi[3];
        if (c++ % 400 < 4) {
            for (k = 0; k < 3; k++) { lo[k] = 1e9f; hi[k] = -1e9f; for (i = 0; i < n; i++) { if (v[i].p[k] < lo[k]) lo[k] = v[i].p[k]; if (v[i].p[k] > hi[k]) hi[k] = v[i].p[k]; } }
            printf("mkx: verts %.2f..%.2f %.2f..%.2f %.2f..%.2f n %.2f %.2f %.2f\n", lo[0], hi[0], lo[1], hi[1], lo[2], hi[2], v[0].n[0], v[0].n[1], v[0].n[2]);
        }
    }
#ifdef UMK3_GODOT
    if (CA.on) {
        if (topo == RGL_TRIS)
            catch_draw(&p, &f, &sm, handle, v, n);
        return;
    }
#endif
    /* RTX DISPLACEMENT: the stage's solid lit draws as patches (rgl.h) --
     * not the fighters, the far backdrop, what is blended, or the lines */
    if (rgl_tess && rgl_rt_on() && topo == RGL_TRIS && f.lit == 1 && !SH.caster && !backdrop
        && !p.blend && p.depth_test && (f.shadow & 15) == RGL_SHADOW_RECEIVE)
        p.mask |= 0x20;
    vp.x = S.viewport[0]; vp.y = S.viewport[1]; vp.w = S.viewport[2]; vp.h = S.viewport[3];
    if (hold_draw(&p, &f, handle, &sm, &vp, draw_rect(&sc) ? &sc : NULL, v, n))
        return;
    scene_flush();
    if (g_sub_idx)
        B->draw_indexed(&p, &f, handle, &sm, &vp, draw_rect(&sc) ? &sc : NULL, v, n,
                        g_sub_idx, g_sub_ni);
    else
        B->draw(&p, &f, handle, &sm, &vp, draw_rect(&sc) ? &sc : NULL, v, n);
}

/* DYNAMIC LIGHTS: a mesh past this many triangles is given no smooth
 * normals here; the shaders take each face's from the screen derivatives,
 * which on so dense a mesh (SMOOTH MODELS' level 2: Sindel 60,000) looks the
 * same. Summing them every frame, one thread, cost the frame its 60
 * (Mary: Sindel's SMOOTH ANIMATIONS stuttered, 18 ms frames) */
#define SMOOTH_NORMALS_MAX 20000

/* `get(i)` for vertex i of the call, primitives made of them */
static void assemble(GLenum mode, int count, void (*get)(rgl_vtx *, int, const void *), const void *ctx)
{
    rgl_vtx *src;
    int i, n = 0, topo = RGL_TRIS;

    if (count <= 0)
        return;
    update_mvp();
    shadow_prep(mode == E_TRIANGLES || mode == E_TRIANGLE_STRIP || mode == E_TRIANGLE_FAN);
    need_out(count * 3 + 16);
    src = (rgl_vtx *)malloc((size_t)count * sizeof *src);
    if (!src)
        return;
    for (i = 0; i < count; i++)
        get(&src[i], i, ctx);

    switch (mode) {
    case E_TRIANGLES:
        for (i = 0; i + 2 < count; i += 3) {
            g_out[n++] = src[i]; g_out[n++] = src[i + 1]; g_out[n++] = src[i + 2];
        }
        break;
    case E_TRIANGLE_STRIP:              /* odd ones swapped: GL's own winding */
        for (i = 0; i + 2 < count; i++) {
            if (i & 1) { g_out[n++] = src[i + 1]; g_out[n++] = src[i]; g_out[n++] = src[i + 2]; }
            else { g_out[n++] = src[i]; g_out[n++] = src[i + 1]; g_out[n++] = src[i + 2]; }
        }
        break;
    case E_TRIANGLE_FAN: case E_POLYGON:
        for (i = 1; i + 1 < count; i++) {
            g_out[n++] = src[0]; g_out[n++] = src[i]; g_out[n++] = src[i + 1];
        }
        break;
    case E_QUADS:
        for (i = 0; i + 3 < count; i += 4) {
            g_out[n++] = src[i]; g_out[n++] = src[i + 1]; g_out[n++] = src[i + 2];
            g_out[n++] = src[i]; g_out[n++] = src[i + 2]; g_out[n++] = src[i + 3];
        }
        break;
    case E_QUAD_STRIP:
        for (i = 0; i + 3 < count; i += 2) {
            g_out[n++] = src[i]; g_out[n++] = src[i + 1]; g_out[n++] = src[i + 3];
            g_out[n++] = src[i]; g_out[n++] = src[i + 3]; g_out[n++] = src[i + 2];
        }
        break;
    case E_LINES:
        topo = RGL_LINES;
        for (i = 0; i + 1 < count; i += 2) { g_out[n++] = src[i]; g_out[n++] = src[i + 1]; }
        break;
    case E_LINE_STRIP: case E_LINE_LOOP:
        topo = RGL_LINES;
        for (i = 0; i + 1 < count; i++) { g_out[n++] = src[i]; g_out[n++] = src[i + 1]; }
        if (mode == E_LINE_LOOP && count > 2) { g_out[n++] = src[count - 1]; g_out[n++] = src[0]; }
        break;
    default:                            /* points: nothing in the tree */
        break;
    }
    free(src);
    submit(topo, g_out, n);
}

static void get_array(rgl_vtx *o, int i, const void *ctx)
{
    from_arrays(o, *(const int *)ctx + i);
}

void ff_glDrawArrays(GLenum m, GLint first, GLsizei n)
{
    assemble(m, n, get_array, &first);
}

typedef struct { GLenum type; const void *idx; } elems;

static void get_elem(rgl_vtx *o, int i, const void *ctx)
{
    const elems *e = (const elems *)ctx;
    int k = e->type == E_UNSIGNED_BYTE ? ((const unsigned char *)e->idx)[i]
          : e->type == E_UNSIGNED_INT ? (int)((const unsigned int *)e->idx)[i]
          : ((const unsigned short *)e->idx)[i];
    from_arrays(o, k);
}

static int elem_index(GLenum t, const void *idx, int i)
{
    return t == E_UNSIGNED_BYTE ? ((const unsigned char *)idx)[i]
         : t == E_UNSIGNED_INT ? (int)((const unsigned int *)idx)[i]
         : ((const unsigned short *)idx)[i];
}

/* Indexed triangles: each vertex the indices reach is transformed once and
 * then gathered by index, instead of once per index -- a subdivided fighter
 * (SMOOTH MODELS) is ~180,000 indices over ~32,000 vertices. The same
 * vertices come out, so the picture is the same.
 *
 * Only the vertices these indices name are transformed, not 0..max: a
 * REPLACE MODEL skin is drawn a material at a time (skin_mats.c), each part
 * a run of indices into the whole model's vertices, and transforming all of
 * them for every part cost the model's vertex count times its parts, each
 * frame (Mary: custom models dropped frames). A stamp a vertex says which
 * are done this draw. */
/* UMK3_NO_INDEXED=1: the fighters expanded as before (a test's comparison) */
static int no_indexed(void)
{
    static int v = -1;
    if (v < 0)
        v = getenv("UMK3_NO_INDEXED") != NULL;
    return v;
}

static int tris_indexed(int count, GLenum t, const void *idx)
{
    static rgl_vtx *cache;
    static unsigned *stamp;
    static int *used;
    static int ccap, ucap;
    static unsigned gen;
    int i, max = 0, n = 0, nu = 0;

    for (i = 0; i < count; i++) {
        int k = elem_index(t, idx, i);
        if (k > max)
            max = k;
    }
    if (max + 1 > ccap) {
        int cap = (max + 1) * 2;
        rgl_vtx *c = (rgl_vtx *)realloc(cache, (size_t)cap * sizeof *cache);
        unsigned *st;
        if (!c)
            return 0;
        cache = c;
        st = (unsigned *)realloc(stamp, (size_t)cap * sizeof *stamp);
        if (!st)
            return 0;
        memset(st + ccap, 0, (size_t)(cap - ccap) * sizeof *st);
        stamp = st;
        ccap = cap;
    }
    if (count > ucap) {
        int *u = (int *)realloc(used, (size_t)count * 2 * sizeof *used);
        if (!u)
            return 0;
        used = u;
        ucap = count * 2;
    }
    if (++gen == 0) {                   /* wrapped: every stamp is stale */
        memset(stamp, 0, (size_t)ccap * sizeof *stamp);
        gen = 1;
    }
    for (i = 0; i < count; i++) {
        int k = elem_index(t, idx, i);
        if (stamp[k] != gen) {
            stamp[k] = gen;
            used[nu++] = k;
        }
    }
    update_mvp();
    shadow_prep(1);
    /* every core on a big mesh (thirdparty/blender/omp_lite.c): each vertex
     * and each index is its own work */
#pragma omp parallel for if (nu > 4096)
    for (i = 0; i < nu; i++)
        from_arrays(&cache[used[i]], used[i]);
    /* DYNAMIC LIGHTS: a mesh that sent no normals (the fighters: their
     * light is baked per frame, the smoothed ones) is given smooth ones
     * here, each vertex the sum of its triangles' (area weighted, in the
     * world). The game's front faces wind counter-clockwise; a mirrored
     * fighter (yaw 0 and a mirror) winds the other way, which the matrix's
     * determinant tells */
    if (((g_sh_on && rgl_shadows) || CA.on) && !(g_na.on && g_na.p) && count <= SMOOTH_NORMALS_MAX * 3) {
        const float *h = g_shm.m;
        float det = h[0] * (h[5] * h[10] - h[6] * h[9]) - h[4] * (h[1] * h[10] - h[2] * h[9])
                  + h[8] * (h[1] * h[6] - h[2] * h[5]);
        float sg = det < 0.0f ? -1.0f : 1.0f;
        for (i = 0; i < nu; i++)
            memset(cache[used[i]].n, 0, sizeof cache[0].n);
        for (i = 0; i + 2 < count; i += 3) {
            rgl_vtx *a = &cache[elem_index(t, idx, i)], *b = &cache[elem_index(t, idx, i + 1)];
            rgl_vtx *c = &cache[elem_index(t, idx, i + 2)];
            float u[3], w[3], fn[3];
            int k;
            for (k = 0; k < 3; k++) {
                u[k] = b->p[k] - a->p[k];
                w[k] = c->p[k] - a->p[k];
            }
            fn[0] = (u[1] * w[2] - u[2] * w[1]) * sg;
            fn[1] = (u[2] * w[0] - u[0] * w[2]) * sg;
            fn[2] = (u[0] * w[1] - u[1] * w[0]) * sg;
            for (k = 0; k < 3; k++) {
                a->n[k] += fn[k];
                b->n[k] += fn[k];
                c->n[k] += fn[k];
            }
        }
        for (i = 0; i < nu; i++) {
            float *q = cache[used[i]].n;
            float l = q[0] * q[0] + q[1] * q[1] + q[2] * q[2];
            l = l > 1e-30f ? 1.0f / sqrtf(l) : 0.0f;
            q[0] *= l; q[1] *= l; q[2] *= l;
        }
    }
    n = count / 3 * 3;
    /* a fighter's mesh (cast, not a glow), the scene held: its vertices
     * once and the indices, to the backend as they are (draw_indexed). The
     * same triangles from the same vertices: the same picture, a fifth of
     * the copying (a smoothed body is ~180,000 indices over ~32,000
     * vertices). The stage and the glows keep the expanded path: their
     * lights and notes read each corner */
    if (B && B->draw_indexed && !no_indexed() && n >= 3 && ((g_sh_on && SH.caster && SH.scene) || (MK.on && !SH.scene) || CA.on)
        && !(S.blend && bf(S.dst) == RGL_BF_ONE)
        && !(S.cull && S.cull_mode == E_FRONT_AND_BACK)) {
        static unsigned *local, *oidx;
        static int lcap, icap;
        if (ccap > lcap) {
            unsigned *a = (unsigned *)realloc(local, (size_t)ccap * sizeof *a);
            if (!a)
                goto expand;
            local = a;
            lcap = ccap;
        }
        if (n > icap) {
            unsigned *a = (unsigned *)realloc(oidx, (size_t)n * 2 * sizeof *a);
            if (!a)
                goto expand;
            oidx = a;
            icap = n * 2;
        }
        need_out(nu + 16);
#pragma omp parallel for if (nu > 8192)
        for (i = 0; i < nu; i++) {
            g_out[i] = cache[used[i]];
            local[used[i]] = (unsigned)i;
        }
#pragma omp parallel for if (n > 12288)
        for (i = 0; i < n; i++)
            oidx[i] = local[elem_index(t, idx, i)];
        g_sub_idx = oidx;
        g_sub_ni = n;
        submit(RGL_TRIS, g_out, nu);
        g_sub_idx = NULL;
        g_sub_ni = 0;
        return 1;
    }
expand:
    need_out(count + 16);
#pragma omp parallel for if (n > 12288)
    for (i = 0; i < n; i++)
        g_out[i] = cache[elem_index(t, idx, i)];
    submit(RGL_TRIS, g_out, n);
    return 1;
}

void ff_glDrawElements(GLenum m, GLsizei n, GLenum t, const GLvoid *i)
{
    elems e;
    e.type = t;
    e.idx = i;
    if (!i)
        return;
    if (m == E_TRIANGLES && n >= 3 && tris_indexed(n, t, i))
        return;
    assemble(m, n, get_elem, &e);
}

/* glBegin / glVertex2f / glEnd */
void ff_glBegin(GLenum m)
{
    g_begin = m;
    g_nimm = 0;
}

void ff_glVertex2f(GLfloat x, GLfloat y)
{
    ff_imm *v;

    if (g_nimm >= g_cimm) {
        g_cimm = g_cimm ? g_cimm * 2 : 256;
        g_imm = (ff_imm *)realloc(g_imm, (size_t)g_cimm * sizeof *g_imm);
    }
    v = &g_imm[g_nimm++];
    v->x = x; v->y = y; v->z = 0.0f; v->w = 1.0f;
    memcpy(v->c, S.color, sizeof v->c);
    v->s = S.tc[0];
    v->t = S.tc[1];
}

static void get_imm(rgl_vtx *o, int i, const void *ctx)
{
    const ff_imm *v = &g_imm[i];
    (void)ctx;
    put(o, &v->x, v->c, v->s, v->t, NULL);
}

void ff_glEnd(void)
{
    GLenum m = g_begin;
    g_begin = (GLenum)-1;
    if (m != (GLenum)-1)
        assemble(m, g_nimm, get_imm, NULL);
    g_nimm = 0;
}
