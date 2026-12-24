/* custom_palettes.c -- the player's own colours. Port, not in the binary.
 * See custom_palettes.h. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

#ifdef _WIN32
#include <direct.h>
#define cp_mkdir(p) _mkdir(p)
#else
#include <sys/stat.h>
#define cp_mkdir(p) mkdir(p, 0755)
#endif

#include "custom_palettes.h"

const char *lime_platform_asset_root(void);

int   cp_live_from;
float cp_live[CP_N] = { 0.0f, 1.0f, 1.0f, -1.0f, 1.0f, 1.0f, 0.0f, 0.0f, -1.0f, 1.0f, 1.0f, 0.0f,
                        -1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 1.0f, 1.0f, 0.0f, 0.0f };
float cp_ref[3]  = { 0.0f, 0.8f, 0.6f };
float cp_ref2[3] = { 0.0f, 0.8f, 0.6f };
float cp_ref3[3] = { 0.0f, 0.8f, 0.6f };
float cp_ref4[3] = { 0.0f, 0.8f, 0.6f };
int   cp_ref_known;
CP_STUDIO cp_studio;
char  cp_live_base[32];

int cp_is_live_sheet(const char *name)
{
    const char *n = name, *b = cp_live_base;
    size_t L = strlen(cp_live_base);

    if (!L || !name)
        return 0;
    if (strchr(n, '/'))
        n = strrchr(n, '/') + 1;
    while (n[0] == '@' && strchr(n + 1, '@'))  /* an added skin's mark ("@S2@"): its sheets are his */
        n = strchr(n + 1, '@') + 1;
    for (; *b; b++, n++)
        if (toupper((unsigned char)*n) != toupper((unsigned char)*b))
            return 0;
    /* KUNGLAO_DIFFUSE2: the name, then its sheet's -- not KUNGLAOX */
    return *n == '_' || (*n >= '0' && *n <= '9') || *n == 'B';
}

static CPAL g_pal[CP_MAX];
static int  g_n, g_read, g_next = 1;

static void dir_of(char *out, size_t n)
{
    const char *root = lime_platform_asset_root();
    snprintf(out, n, "%s/../aditional textures", root ? root : ".");
}

static void file_of(char *out, size_t n)
{
    char d[1100];
    if (getenv("UMK3_CP_FILE")) {       /* a test aid: another list, the player's left alone */
        snprintf(out, n, "%s", getenv("UMK3_CP_FILE"));
        return;
    }
    dir_of(d, sizeof d);
    snprintf(out, n, "%s/custom_palettes.ini", d);
}

void cp_photo_path(int uid, char *out, size_t n)
{
    char d[1100];
    dir_of(d, sizeof d);
    snprintf(out, n, "%s/custom_palettes/%d.png", d, uid);
}

int cp_photo_exists(int uid)
{
    char p[1200];
    FILE *f;

    cp_photo_path(uid, p, sizeof p);
    f = fopen(p, "rb");
    if (f)
        fclose(f);
    return f != NULL;
}

static char *trim(char *s)
{
    char *e;

    while (*s == ' ' || *s == '\t')
        s++;
    e = s + strlen(s);
    while (e > s && (e[-1] == ' ' || e[-1] == '\t' || e[-1] == '\r' || e[-1] == '\n'))
        *--e = 0;
    return s;
}

static void load(void)
{
    char path[1200], line[256];
    FILE *f;
    CPAL *p = NULL;

    if (g_read)
        return;
    g_read = 1;
    file_of(path, sizeof path);
    f = fopen(path, "r");
    if (!f)
        return;
    while (fgets(line, sizeof line, f)) {
        char *s = trim(line), *eq;

        if (!*s || *s == ';' || *s == '#')
            continue;
        if (*s == '[') {
            int uid = 0;
            p = NULL;
            if (sscanf(s, "[palette %d]", &uid) == 1 && uid > 0 && g_n < CP_MAX) {
                p = &g_pal[g_n++];
                memset(p, 0, sizeof *p);
                p->uid = uid;
                p->ch = -1;
                p->sat = 1.0f;
                p->light = 1.0f;
                p->hue2 = -1.0f;
                p->sat2 = 1.0f;
                p->light2 = 1.0f;
                p->hue3 = -1.0f;
                p->sat3 = 1.0f;
                p->light3 = 1.0f;
                p->hue4 = -1.0f;
                p->sat4 = 1.0f;
                p->light4 = 1.0f;
                p->sath = 1.0f;
                p->lighth = 1.0f;
                if (uid >= g_next)
                    g_next = uid + 1;
            }
            continue;
        }
        if (!p || (eq = strchr(s, '=')) == NULL)
            continue;
        *eq = 0;
        {
            char *k = trim(s), *v = trim(eq + 1);
            if (_stricmp(k, "name") == 0)
                snprintf(p->name, sizeof p->name, "%s", v);
            else if (_stricmp(k, "fighter") == 0)
                p->ch = atoi(v);
            else if (_stricmp(k, "hue") == 0)
                p->hue = (float)atof(v);
            else if (_stricmp(k, "hue2") == 0)
                p->hue2 = (float)atof(v);
            else if (_stricmp(k, "strength") == 0)
                p->str1 = (float)atof(v);
            else if (_stricmp(k, "strength2") == 0)
                p->str2 = (float)atof(v);
            else if (_stricmp(k, "from") == 0)
                p->from = atoi(v);
            else if (_stricmp(k, "satx2") == 0)
                p->sat2 = (float)atof(v);
            else if (_stricmp(k, "lightx2") == 0)
                p->light2 = (float)atof(v);
            else if (_stricmp(k, "satx") == 0)
                p->sat = (float)atof(v);
            else if (_stricmp(k, "lightx") == 0)
                p->light = (float)atof(v);
            else if (_stricmp(k, "hue3") == 0)
                p->hue3 = (float)atof(v);
            else if (_stricmp(k, "satx3") == 0)
                p->sat3 = (float)atof(v);
            else if (_stricmp(k, "lightx3") == 0)
                p->light3 = (float)atof(v);
            else if (_stricmp(k, "strength3") == 0)
                p->str3 = (float)atof(v);
            else if (_stricmp(k, "hue4") == 0)
                p->hue4 = (float)atof(v);
            else if (_stricmp(k, "satx4") == 0)
                p->sat4 = (float)atof(v);
            else if (_stricmp(k, "lightx4") == 0)
                p->light4 = (float)atof(v);
            else if (_stricmp(k, "strength4") == 0)
                p->str4 = (float)atof(v);
            else if (_stricmp(k, "hat") == 0)
                p->hat = atoi(v);
            else if (_stricmp(k, "hueh") == 0)
                p->hueh = (float)atof(v);
            else if (_stricmp(k, "satxh") == 0)
                p->sath = (float)atof(v);
            else if (_stricmp(k, "lightxh") == 0)
                p->lighth = (float)atof(v);
            else if (_stricmp(k, "strengthh") == 0)
                p->strh = (float)atof(v);
        }
    }
    fclose(f);
    {
        /* a section with no fighter is no palette */
        int i, j = 0;
        for (i = 0; i < g_n; i++)
            if (g_pal[i].ch >= 0)
                g_pal[j++] = g_pal[i];
        g_n = j;
    }
    printf("custom palettes: %d read\n", g_n);
}

static void save(void)
{
    char path[1200];
    FILE *f;
    int i;

    file_of(path, sizeof path);
    f = fopen(path, "w");
    if (!f) {
        printf("custom palettes: could not write %s\n", path);
        return;
    }
    fprintf(f, "; EXTRAS > PALETAS PERSONALIZADAS -- the game writes this file\n");
    for (i = 0; i < g_n; i++) {
        const CPAL *p = &g_pal[i];
        fprintf(f, "\n[palette %d]\nname = %s\nfighter = %d\nhue = %.1f\nsatx = %.3f\nlightx = %.3f\nhue2 = %.1f\nsatx2 = %.3f\nlightx2 = %.3f\nstrength = %.3f\nstrength2 = %.3f\nhue3 = %.1f\nsatx3 = %.3f\nlightx3 = %.3f\nstrength3 = %.3f\nhue4 = %.1f\nsatx4 = %.3f\nlightx4 = %.3f\nstrength4 = %.3f\nhat = %d\nhueh = %.1f\nsatxh = %.3f\nlightxh = %.3f\nstrengthh = %.3f\nfrom = %d\n",
                p->uid, p->name, p->ch, p->hue, p->sat, p->light, p->hue2, p->sat2, p->light2, p->str1, p->str2,
                p->hue3, p->sat3, p->light3, p->str3, p->hue4, p->sat4, p->light4, p->str4, p->hat, p->hueh, p->sath, p->lighth, p->strh, p->from);
    }
    fclose(f);
}

int cp_count(void)
{
    load();
    return g_n;
}

const CPAL *cp_at(int i)
{
    load();
    return i >= 0 && i < g_n ? &g_pal[i] : NULL;
}

static CPAL g_net[4];                   /* the others', online: cp_net_set's slots */
static int  g_net_seq;

int cp_net_set(int slot, const CPAL *p)
{
    CPAL *g = &g_net[slot & 3];
    float a[CP_N], b[CP_N];

    /* he sends it again and again: the same one stays, its sheets with it */
    cp_get(g, a);
    cp_get(p, b);
    if (g->uid >= CP_NET_UID && g->ch == p->ch && g->from == p->from % 16
        && memcmp(a, b, sizeof a) == 0)
        return g->uid;
    *g = *p;
    g->uid = CP_NET_UID + (g_net_seq++ % 225) * 4 + (slot & 3);
    g->name[sizeof g->name - 1] = 0;
    g->from %= 16;                      /* his skin: told by its own packet */
    printf("custom palettes: the other side's \"%s\" (%d)\n", g->name, g->uid);
    return g->uid;
}

const CPAL *cp_find(int uid)
{
    int i;

    if (uid >= CP_NET_UID)
        return g_net[uid & 3].uid == uid ? &g_net[uid & 3] : NULL;
    load();
    for (i = 0; i < g_n; i++)
        if (g_pal[i].uid == uid)
            return &g_pal[i];
    return NULL;
}

int cp_of(int ch, int *uid, int max)
{
    int i, n = 0;

    load();
    for (i = g_n - 1; i >= 0 && n < max; i--)
        if (g_pal[i].ch == ch)
            uid[n++] = g_pal[i].uid;
    return n;
}

static void name_clean(char *out, size_t n, const char *s)
{
    size_t i = 0;

    for (; s && *s && i + 1 < n; s++)
        if ((unsigned char)*s >= 32 && *s != '[' && *s != ']' && *s != '=' && *s != ';' && *s != '#')
            out[i++] = (char)toupper((unsigned char)*s);
    out[i] = 0;
    while (i > 0 && out[i - 1] == ' ')
        out[--i] = 0;
}

void cp_put(CPAL *p, const float c[CP_N])
{
    p->hue = c[0];
    p->sat = c[1];
    p->light = c[2];
    p->hue2 = c[3];
    p->sat2 = c[4];
    p->light2 = c[5];
    p->str1 = c[6];
    p->str2 = c[7];
    p->hue3 = c[8];
    p->sat3 = c[9];
    p->light3 = c[10];
    p->str3 = c[11];
    p->hue4 = c[12];
    p->sat4 = c[13];
    p->light4 = c[14];
    p->str4 = c[15];
    p->hueh = c[16];
    p->sath = c[17];
    p->lighth = c[18];
    p->strh = c[19];
    p->hat = (int)c[CP_HAT];
}

void cp_get(const CPAL *p, float out[CP_N])
{
    out[0] = p->hue;
    out[1] = p->sat;
    out[2] = p->light;
    out[3] = p->hue2;
    out[4] = p->sat2;
    out[5] = p->light2;
    out[6] = p->str1;
    out[7] = p->str2;
    out[8] = p->hue3;
    out[9] = p->sat3;
    out[10] = p->light3;
    out[11] = p->str3;
    out[12] = p->hue4;
    out[13] = p->sat4;
    out[14] = p->light4;
    out[15] = p->str4;
    out[16] = p->hueh;
    out[17] = p->sath;
    out[18] = p->lighth;
    out[19] = p->strh;
    out[CP_HAT] = (float)p->hat;
}

int cp_add(int ch, const char *name, const float c[CP_N])
{
    CPAL *p;

    load();
    if (g_n >= CP_MAX)
        return 0;
    p = &g_pal[g_n++];
    memset(p, 0, sizeof *p);
    p->uid = g_next++;
    p->ch = ch;
    name_clean(p->name, sizeof p->name, name);
    if (!p->name[0])
        snprintf(p->name, sizeof p->name, "PALETTE %d", p->uid);
    cp_put(p, c);
    p->from = cp_live_from;
    save();
    printf("custom palettes: %d \"%s\" made for fighter %d\n", p->uid, p->name, ch);
    return p->uid;
}

void cp_set(int uid, const float c[CP_N])
{
    CPAL *p = (CPAL *)cp_find(uid);

    if (!p)
        return;
    cp_put(p, c);
    p->from = cp_live_from;
    save();
}

void cp_rename(int uid, const char *name)
{
    CPAL *p = (CPAL *)cp_find(uid);
    char n[32];

    if (!p)
        return;
    name_clean(n, sizeof n, name);
    if (!n[0])
        return;
    memcpy(p->name, n, sizeof n);
    save();
}

void cp_remove(int uid)
{
    int i;

    load();
    for (i = 0; i < g_n; i++)
        if (g_pal[i].uid == uid) {
            char a[1200], b[1220];
            memmove(&g_pal[i], &g_pal[i + 1], (size_t)(g_n - i - 1) * sizeof g_pal[0]);
            g_n--;
            save();
            cp_photo_path(uid, a, sizeof a);
            snprintf(b, sizeof b, "%s.deleted", a);   /* uids are never reused */
            rename(a, b);
            printf("custom palettes: %d deleted\n", uid);
            return;
        }
}

int cp_from_of(int n)
{
    const CPAL *p;

    if (n == CP_LIVE)
        return cp_live_from;
    if (n < CP_BASE || (p = cp_find(n - CP_BASE)) == NULL)
        return 0;
    return p->from;
}

int cp_colour(int n, float out[CP_N])
{
    const CPAL *p;

    if (n == CP_LIVE) {
        memcpy(out, cp_live, sizeof cp_live);
        return 1;
    }
    if (n < CP_BASE || (p = cp_find(n - CP_BASE)) == NULL)
        return 0;
    cp_get(p, out);
    return 1;
}

/* the photographs' folder, made when one is taken (photo_mode.c) */
void cp_photo_dir_make(void)
{
    char d[1100], e[1200];

    dir_of(d, sizeof d);
    snprintf(e, sizeof e, "%s/custom_palettes", d);
    cp_mkdir(e);
}
