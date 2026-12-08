/*
 * The bottom screen while a video plays (see playui.h).
 *
 * The video player owns the GPU and most of the linear memory, so this screen is drawn by the
 * CPU into a 320x240 RGB565 buffer and copied into the bottom framebuffer (stored rotated:
 * pixel (x, y) at fb[x * 240 + 239 - y]). Shapes are anti-aliased (coverage from the distance
 * to the edge, triangles 4x4 supersampled), text uses baked Inter glyphs (playui_font.h).
 * Only redrawn when something on it changes (about once a second while playing).
 *
 * Layout (dark theme of the graphical interface, iris accent):
 *   header      show title, episode, quality chip
 *   progress    time, state, bar with what is loaded; touch / drag to jump
 *   transport   stop, -10 s, play/pause, +10 s, next episode
 *   tiles       subtitles on/off, subtitle size -/+, volume -/+, top screen 400/800 px
 *   footer      screen off, go to a minute
 */
#ifdef PLAYUI_HOST
#include <stdint.h>
typedef uint8_t u8;
typedef uint16_t u16;
typedef uint32_t u32;
typedef int8_t s8;
typedef uint64_t u64;
#define KEY_TOUCH (1u << 20)
u64 playui_host_ms;
static u64 now_ms(void) { return playui_host_ms; }
#else
#include <3ds.h>
static u64 now_ms(void) { return osGetTime(); }
#endif
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "playui.h"
#include "playui_font.h"

#define W 320
#define H 240

/* colours (0xRRGGBB), the same as gui.c */
#define C_BG     0x0b0b10
#define C_PANEL  0x17171f
#define C_PANEL2 0x24242f
#define C_LINE   0x2e2e3c
#define C_TEXT   0xf2f2f7
#define C_SUB    0xadadbd
#define C_DIM    0x70707f
#define C_ACC    0x8b7cf8
#define C_ACCD   0x4a3fa6
#define C_GOLD   0xffc552
#define C_BUF    0x4a4a5e

static u16 px[H][W];

/* ------------------------------------------------------------ pixels */
static inline u16 pack(u32 c)
{
    return (u16)(((c >> 8) & 0xF800) | ((c >> 5) & 0x07E0) | ((c >> 3) & 0x1F));
}

/* a = 0..255 */
static inline void blend(int x, int y, u32 c, int a)
{
    if ((unsigned)x >= W || (unsigned)y >= H || a <= 0) return;
    u16 *p = &px[y][x];
    if (a >= 255) { *p = pack(c); return; }
    int d = *p;
    int dr = (d >> 11) & 31, dg = (d >> 5) & 63, db = d & 31;
    dr = (dr << 3) | (dr >> 2);
    dg = (dg << 2) | (dg >> 4);
    db = (db << 3) | (db >> 2);
    int a2 = a + (a >> 7);   /* 0..256 */
    int r = dr + ((((int)(c >> 16) & 255) - dr) * a2 >> 8);
    int g = dg + ((((int)(c >> 8) & 255) - dg) * a2 >> 8);
    int b = db + ((((int)c & 255) - db) * a2 >> 8);
    *p = (u16)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

static void rect(int x, int y, int w, int h, u32 c, int a)
{
    int x0 = x < 0 ? 0 : x, y0 = y < 0 ? 0 : y;
    int x1 = x + w > W ? W : x + w, y1 = y + h > H ? H : y + h;
    if (a >= 255) {
        u16 v = pack(c);
        for (int j = y0; j < y1; j++)
            for (int i = x0; i < x1; i++) px[j][i] = v;
        return;
    }
    for (int j = y0; j < y1; j++)
        for (int i = x0; i < x1; i++) blend(i, j, c, a);
}

static inline int cov(float v)   /* signed distance inside the edge (px) -> alpha 0..255 */
{
    if (v <= -0.5f) return 0;
    if (v >= 0.5f) return 255;
    return (int)((v + 0.5f) * 255.0f);
}

/* rounded rectangle, anti-aliased corners */
static void rrect(int x, int y, int w, int h, int r, u32 c, int a)
{
    if (w <= 0 || h <= 0) return;
    if (r * 2 > w) r = w / 2;
    if (r * 2 > h) r = h / 2;
    for (int j = y; j < y + h; j++) {
        if ((unsigned)j >= H) continue;
        float py = j + 0.5f;
        for (int i = x; i < x + w; i++) {
            float pxf = i + 0.5f, cx, cy;
            int corner = 1;
            if (i < x + r) cx = x + r; else if (i >= x + w - r) cx = x + w - r; else corner = 0;
            if (corner) {
                if (j < y + r) cy = y + r; else if (j >= y + h - r) cy = y + h - r; else corner = 0;
            }
            if (!corner) { blend(i, j, c, a); continue; }
            float dx = pxf - cx, dy = py - cy;
            int k = cov(r - sqrtf(dx * dx + dy * dy));
            if (k) blend(i, j, c, k * a / 255);
        }
    }
}

/* rounded outline: an outer shape in c with the inner one filled with `fill` */
static void rrect_border(int x, int y, int w, int h, int r, u32 c, u32 fill)
{
    rrect(x, y, w, h, r, c, 255);
    rrect(x + 1, y + 1, w - 2, h - 2, r > 1 ? r - 1 : 0, fill, 255);
}

static void circle(float cx, float cy, float r, u32 c, int a)
{
    int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1);
    int y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
    for (int j = y0; j <= y1; j++)
        for (int i = x0; i <= x1; i++) {
            float dx = i + 0.5f - cx, dy = j + 0.5f - cy;
            int k = cov(r - sqrtf(dx * dx + dy * dy));
            if (k) blend(i, j, c, k * a / 255);
        }
}

/* ring of thickness t; with gap > 0 the part above the centre within |dx| < gap is left out
 * (the power symbol) */
static void ring(float cx, float cy, float r, float t, u32 c, int a, float gap)
{
    int x0 = (int)floorf(cx - r - 1), x1 = (int)ceilf(cx + r + 1);
    int y0 = (int)floorf(cy - r - 1), y1 = (int)ceilf(cy + r + 1);
    for (int j = y0; j <= y1; j++)
        for (int i = x0; i <= x1; i++) {
            float dx = i + 0.5f - cx, dy = j + 0.5f - cy, d = sqrtf(dx * dx + dy * dy);
            int k = cov(r - d) * cov(d - (r - t)) / 255;
            if (gap > 0 && dy < 0) k = k * cov(fabsf(dx) - gap) / 255;
            if (k) blend(i, j, c, k * a / 255);
        }
}

static float edge(float ax, float ay, float bx, float by, float px_, float py_)
{
    return (bx - ax) * (py_ - ay) - (by - ay) * (px_ - ax);
}

/* filled triangle, 4x4 samples per pixel */
static void tri(float x1, float y1, float x2, float y2, float x3, float y3, u32 c, int a)
{
    if (edge(x1, y1, x2, y2, x3, y3) < 0) { float t = x2; x2 = x3; x3 = t; t = y2; y2 = y3; y3 = t; }
    int xa = (int)floorf(fminf(x1, fminf(x2, x3))), xb = (int)ceilf(fmaxf(x1, fmaxf(x2, x3)));
    int ya = (int)floorf(fminf(y1, fminf(y2, y3))), yb = (int)ceilf(fmaxf(y1, fmaxf(y2, y3)));
    for (int j = ya; j < yb; j++)
        for (int i = xa; i < xb; i++) {
            int n = 0;
            for (int sy = 0; sy < 4; sy++)
                for (int sx = 0; sx < 4; sx++) {
                    float qx = i + (sx + 0.5f) / 4, qy = j + (sy + 0.5f) / 4;
                    if (edge(x1, y1, x2, y2, qx, qy) >= 0 && edge(x2, y2, x3, y3, qx, qy) >= 0 &&
                        edge(x3, y3, x1, y1, qx, qy) >= 0) n++;
                }
            if (n) blend(i, j, c, n * a / 16);
        }
}

/* ------------------------------------------------------------ text */
static u32 utf8_next(const char **ps)
{
    const unsigned char *s = (const unsigned char *)*ps;
    u32 c = *s++;
    if (c >= 0xC0 && c < 0xE0 && (s[0] & 0xC0) == 0x80) { c = (c & 31) << 6 | (s[0] & 63); s += 1; }
    else if (c >= 0xE0 && c < 0xF0 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80) {
        c = (c & 15) << 12 | (s[0] & 63) << 6 | (s[1] & 63); s += 2;
    } else if (c >= 0xF0 && (s[0] & 0xC0) == 0x80 && (s[1] & 0xC0) == 0x80 && (s[2] & 0xC0) == 0x80) {
        c = (c & 7) << 18 | (s[0] & 63) << 12 | (s[1] & 63) << 6 | (s[2] & 63); s += 3;
    } else if (c >= 0x80) c = '?';
    *ps = (const char *)s;
    return c;
}

static const pf_glyph *glyph(const pf_font *f, u32 cp)
{
    int lo = 0, hi = f->n - 1;
    while (lo <= hi) {
        int m = (lo + hi) / 2;
        if (f->g[m].cp == cp) return &f->g[m];
        if (f->g[m].cp < cp) lo = m + 1; else hi = m - 1;
    }
    return cp == '?' ? &f->g[0] : glyph(f, '?');
}

static int text_w(const pf_font *f, const char *s)
{
    int w = 0;
    while (*s) {
        u32 cp = utf8_next(&s);
        if (cp == '\n') break;
        w += glyph(f, cp)->adv;
    }
    return w;
}

/* y: top of the line; returns the x after the text */
static int text(const pf_font *f, int x, int y, u32 c, int a, const char *s)
{
    while (*s) {
        u32 cp = utf8_next(&s);
        if (cp == '\n') break;
        const pf_glyph *g = glyph(f, cp);
        const u8 *bits = f->bits + g->off;
        for (int j = 0; j < g->h; j++)
            for (int i = 0; i < g->w; i++) {
                int v = bits[j * g->w + i];
                if (v) blend(x + g->x + i, y + g->y + j, c, v * a / 255);
            }
        x += g->adv;
    }
    return x;
}

static void text_c(const pf_font *f, int cx, int y, u32 c, int a, const char *s)
{
    text(f, cx - text_w(f, s) / 2, y, c, a, s);
}

static void text_r(const pf_font *f, int right, int y, u32 c, int a, const char *s)
{
    text(f, right - text_w(f, s), y, c, a, s);
}

/* one line cut to maxw with an ellipsis */
static void text_fit(const pf_font *f, int x, int y, u32 c, const char *s, int maxw)
{
    if (text_w(f, s) <= maxw) { text(f, x, y, c, 255, s); return; }
    static const char ell[] = "\xe2\x80\xa6";
    int ew = text_w(f, ell), w = 0;
    char buf[256];
    size_t n = 0;
    const char *p = s;
    while (*p && n + 5 < sizeof buf) {
        const char *q = p;
        u32 cp = utf8_next(&q);
        int gw = glyph(f, cp)->adv;
        if (w + gw + ew > maxw) break;
        memcpy(buf + n, p, (size_t)(q - p));
        n += (size_t)(q - p);
        w += gw;
        p = q;
    }
    while (n && buf[n - 1] == ' ') n--;
    memcpy(buf + n, ell, sizeof ell);
    text(f, x, y, c, 255, buf);
}

static void fmt_time(char *out, size_t cap, double t)
{
    if (t < 0) t = 0;
    int s = (int)t;
    if (s >= 3600) snprintf(out, cap, "%d:%02d:%02d", s / 3600, s / 60 % 60, s % 60);
    else snprintf(out, cap, "%d:%02d", s / 60, s % 60);
}

/* ------------------------------------------------------------ state */
static char g_show[200], g_ep[200];
static pu_state g_st;
static pu_settings g_set;
static int g_have, g_full = 1;
static int g_pressed = PU_NONE, g_touching, g_drag, g_tx, g_ty;
static double g_drag_pos;
static u64 g_last_input_draw;

typedef struct { int id, x, y, w, h; } hit_t;
static hit_t g_hits[16];
static int g_nhits;

typedef struct {
    int pos, dur, buf_px, seek, paused, buffering, height;
    pu_settings s;
    int pressed, drag, drag_px;
} pu_sig;
static pu_sig g_sig;

#define BX 16
#define BW (W - 32)
#define BY 70
#define BH 6

static void add_hit(int id, int x, int y, int w, int h)
{
    if (g_nhits < (int)(sizeof g_hits / sizeof *g_hits)) g_hits[g_nhits++] = (hit_t){ id, x, y, w, h };
}

static int hit(int x, int y)
{
    for (int i = 0; i < g_nhits; i++)
        if (x >= g_hits[i].x && x < g_hits[i].x + g_hits[i].w && y >= g_hits[i].y && y < g_hits[i].y + g_hits[i].h)
            return g_hits[i].id;
    return PU_NONE;
}

static double pos_at(int x)
{
    double f = (double)(x - BX) / BW;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    double t = f * g_st.dur;
    return t > g_st.dur - 1 ? (g_st.dur > 1 ? g_st.dur - 1 : 0) : t;
}

static int bar_px(double t)
{
    if (g_st.dur <= 0) return 0;
    double f = t / g_st.dur;
    if (f < 0) f = 0;
    if (f > 1) f = 1;
    return (int)(f * BW + 0.5);
}

/* ------------------------------------------------------------ pieces */
static void round_button(int id, int cx, int cy, int r, u32 bg, u32 bg_pressed)
{
    circle(cx, cy, r, g_pressed == id ? bg_pressed : bg, 255);
    add_hit(id, cx - r - 4, cy - r - 4, 2 * r + 8, 2 * r + 8);
}

static void icon_play(float cx, float cy, float s, u32 c, int a)
{
    tri(cx - s * 0.42f + s * 0.12f, cy - s * 0.5f, cx - s * 0.42f + s * 0.12f, cy + s * 0.5f,
        cx + s * 0.5f + s * 0.12f, cy, c, a);
}

static void icon_rewind(float cx, float cy, int dir, u32 c, int a)   /* two triangles, dir -1 back / +1 forward */
{
    for (int k = 0; k < 2; k++) {
        float tip = cx + dir * (k ? 1.0f : 8.5f) - dir * 1.0f;
        float base = tip - dir * 7.5f;
        tri(base, cy - 5, base, cy + 5, tip, cy, c, a);
    }
}

static void icon_minus(int cx, int cy, u32 c) { rrect(cx - 5, cy - 1, 10, 2, 1, c, 255); }
static void icon_plus(int cx, int cy, u32 c) { rrect(cx - 5, cy - 1, 10, 2, 1, c, 255); rrect(cx - 1, cy - 5, 2, 10, 1, c, 255); }

static void tile(int x, int y, int w, int h, int pressed)
{
    rrect_border(x, y, w, h, 9, pressed ? 0x3d3d55 : C_LINE, pressed ? C_PANEL2 : C_PANEL);
}

/* tile with a value between - and + buttons */
static void stepper(int x, int y, int w, int h, const char *label, const char *value, int id_minus, int id_plus, int dim)
{
    tile(x, y, w, h, 0);
    int cy = y + h / 2;
    u32 fg = dim ? C_DIM : C_TEXT;
    circle(x + 18, cy, 11, g_pressed == id_minus ? C_ACCD : C_PANEL2, 255);
    circle(x + w - 18, cy, 11, g_pressed == id_plus ? C_ACCD : C_PANEL2, 255);
    icon_minus(x + 18, cy, fg);
    icon_plus(x + w - 18, cy, fg);
    text_c(&pf_small, x + w / 2, y + 3, C_SUB, 255, label);
    text_c(&pf_value, x + w / 2, y + 14, fg, 255, value);
    add_hit(id_minus, x, y, w / 2 - 14, h);
    add_hit(id_plus, x + w / 2 + 14, y, w - (w / 2 + 14), h);
}

/* ------------------------------------------------------------ the screen */
static void draw(void)
{
    char t[64];
    g_nhits = 0;
    rect(0, 0, W, H, C_BG, 255);

    /* header */
    int chip_w = 0;
    if (g_st.height > 0) {
        snprintf(t, sizeof t, "%dp", g_st.height);
        chip_w = text_w(&pf_small, t) + 14;
        rrect(W - 12 - chip_w, 9, chip_w, 16, 8, C_ACCD, 255);
        text_c(&pf_small, W - 12 - chip_w / 2, 11, C_TEXT, 255, t);
    }
    text_fit(&pf_title, 12, 8, C_TEXT, g_show[0] ? g_show : "ani3ds", W - 24 - (chip_w ? chip_w + 8 : 0));
    text_fit(&pf_body, 12, 28, C_SUB, g_ep, W - 24);
    rect(12, 47, W - 24, 1, C_LINE, 255);

    /* progress */
    double cur = g_drag ? g_drag_pos : g_st.pos;
    fmt_time(t, sizeof t, cur);
    text(&pf_time, BX, 53, g_drag ? C_GOLD : C_TEXT, 255, t);
    if (g_st.dur > 0) fmt_time(t, sizeof t, g_st.dur); else snprintf(t, sizeof t, "--:--");
    text_r(&pf_time, BX + BW, 53, C_DIM, 255, t);
    const char *state;
    u32 sc = C_SUB;
    char st[80];
    if (g_drag || g_st.seek_to >= 0) {
        fmt_time(t, sizeof t, g_drag ? g_drag_pos : g_st.seek_to);
        snprintf(st, sizeof st, "Aller \xc3\xa0 %s", t);
        state = st; sc = C_GOLD;
    } else if (g_st.buffering) { state = "Chargement\xe2\x80\xa6"; sc = C_GOLD; }
    else if (g_st.paused) state = "En pause";
    else { state = "Lecture"; sc = C_ACC; }
    text_c(&pf_small, W / 2, 55, sc, 255, state);

    rrect(BX, BY, BW, BH, 3, C_PANEL2, 255);
    if (g_st.dur > 0) {
        int bp = bar_px(g_st.pos + (g_st.buffered > 0 ? g_st.buffered : 0));
        int pp = bar_px(cur);
        if (bp > 0) rrect(BX, BY, bp, BH, 3, C_BUF, 255);
        if (pp > 0) rrect(BX, BY, pp > 3 ? pp : 3, BH, 3, C_ACC, 255);
        float kx = BX + pp, ky = BY + BH / 2.0f;
        if (g_drag) circle(kx, ky, 13, C_ACC, 70);
        circle(kx, ky, g_drag ? 8 : 7, C_TEXT, 255);
        circle(kx, ky, 3, C_ACC, 255);
        add_hit(PU_SEEK, BX - 10, BY - 14, BW + 20, BH + 26);
    }

    /* transport */
    const int cy = 110;
    u32 nf = g_set.has_next ? C_TEXT : C_DIM;
    round_button(PU_STOP, 38, cy, 17, C_PANEL2, C_LINE);
    rrect(38 - 6, cy - 6, 12, 12, 2, C_TEXT, 255);

    round_button(PU_BACK, 99, cy, 20, C_PANEL2, C_LINE);
    icon_rewind(99, cy - 4, -1, C_TEXT, 255);
    text_c(&pf_small, 99, cy + 3, C_SUB, 255, "10");

    circle(160, cy, 31, C_ACC, 40);
    round_button(PU_PAUSE, 160, cy, 25, C_ACC, C_ACCD);
    if (g_st.paused) icon_play(160, cy, 18, C_TEXT, 255);
    else { rrect(160 - 8, cy - 9, 5, 18, 2, C_TEXT, 255); rrect(160 + 3, cy - 9, 5, 18, 2, C_TEXT, 255); }

    round_button(PU_FWD, 221, cy, 20, C_PANEL2, C_LINE);
    icon_rewind(221, cy - 4, 1, C_TEXT, 255);
    text_c(&pf_small, 221, cy + 3, C_SUB, 255, "10");

    if (g_set.has_next) round_button(PU_NEXT, 282, cy, 17, C_PANEL2, C_LINE);
    else circle(282, cy, 17, C_PANEL, 255);
    tri(282 - 6, cy - 6, 282 - 6, cy + 6, 282 + 3, cy, nf, 255);
    rrect(282 + 3, cy - 6, 3, 12, 1, nf, 255);

    /* tiles */
    const int tw = 148, th = 31, x0 = 8, x1 = W - 8 - tw, y0 = 146, y1 = 181;

    /* subtitles on/off */
    tile(x0, y0, tw, th, g_pressed == PU_SUBS);
    {
        int ix = x0 + 10, iy = y0 + 9;
        u32 ic = g_set.has_subs && g_set.subs_on ? C_ACC : C_SUB;
        rrect_border(ix, iy, 20, 14, 3, ic, g_pressed == PU_SUBS ? C_PANEL2 : C_PANEL);
        rrect(ix + 4, iy + 5, 7, 2, 1, ic, 255);
        rrect(ix + 12, iy + 5, 4, 2, 1, ic, 255);
        rrect(ix + 4, iy + 9, 4, 2, 1, ic, 255);
        rrect(ix + 9, iy + 9, 7, 2, 1, ic, 255);
        text(&pf_small, x0 + 38, y0 + 3, C_SUB, 255, "Sous-titres");
        const char *v = !g_set.has_subs ? "Incrust\xc3\xa9s" : g_set.subs_on ? "Affich\xc3\xa9s" : "Masqu\xc3\xa9s";
        text(&pf_value, x0 + 38, y0 + 14, g_set.has_subs ? C_TEXT : C_DIM, 255, v);
        int sx = x0 + tw - 38, sy = y0 + 9;   /* switch */
        int on = g_set.has_subs && g_set.subs_on;
        rrect(sx, sy, 28, 14, 7, on ? C_ACC : C_LINE, g_set.has_subs ? 255 : 120);
        circle(on ? sx + 21 : sx + 7, sy + 7, 5, C_TEXT, g_set.has_subs ? 255 : 120);
        if (g_set.has_subs) add_hit(PU_SUBS, x0, y0, tw, th);
    }

    snprintf(t, sizeof t, "%d\xe2\x80\xaf%%", g_set.subsize);
    stepper(x1, y0, tw, th, "Taille du texte", t, PU_SUB_MINUS, PU_SUB_PLUS, !g_set.has_subs || !g_set.subs_on);

    snprintf(t, sizeof t, "%d\xe2\x80\xaf%%", g_set.volume);
    stepper(x0, y1, tw, th, "Volume", t, PU_VOL_MINUS, PU_VOL_PLUS, 0);

    /* top screen width */
    tile(x1, y1, tw, th, g_pressed == PU_WIDE);
    {
        int ix = x1 + 10, iy = y1 + 8;
        rrect_border(ix, iy, 20, 13, 2, C_SUB, g_pressed == PU_WIDE ? C_PANEL2 : C_PANEL);
        rect(ix + 8, iy + 13, 4, 2, C_SUB, 255);
        rrect(ix + 5, iy + 15, 10, 2, 1, C_SUB, 255);
        text(&pf_small, x1 + 38, y1 + 3, C_SUB, 255, "\xc3\x89" "cran du haut");
        text(&pf_value, x1 + 38, y1 + 14, C_TEXT, 255, g_set.wide ? "800 px" : "400 px");
        int ax = x1 + tw - 22, ay = y1 + th / 2;   /* swap arrows */
        rect(ax - 6, ay - 4, 9, 2, C_DIM, 255);
        tri(ax + 3, ay - 7, ax + 3, ay + 2, ax + 8, ay - 3, C_DIM, 255);
        rect(ax - 3, ay + 3, 9, 2, C_DIM, 255);
        tri(ax - 3, ay - 1, ax - 3, ay + 8, ax - 8, ay + 4, C_DIM, 255);
        add_hit(PU_WIDE, x1, y1, tw, th);
    }

    /* footer */
    const int fy = 217, fh = 20;
    rrect_border(x0, fy, tw, fh, 11, C_LINE, g_pressed == PU_SCREEN ? C_PANEL2 : C_PANEL);
    {
        const char *l = "\xc3\x89teindre l\xe2\x80\x99\xc3\xa9" "cran";
        int w = 16 + text_w(&pf_body, l), x = x0 + (tw - w) / 2;
        ring(x + 5.5f, fy + 10.5f, 5.5f, 1.6f, C_SUB, 255, 2.2f);
        rrect(x + 5, fy + 3, 2, 7, 1, C_SUB, 255);
        text(&pf_body, x + 16, fy + 3, C_SUB, 255, l);
        add_hit(PU_SCREEN, x0, fy, tw, fh);
    }
    rrect_border(x1, fy, tw, fh, 11, C_LINE, g_pressed == PU_GOTO ? C_PANEL2 : C_PANEL);
    {
        const char *l = "Aller \xc3\xa0 une minute";
        int w = 16 + text_w(&pf_body, l), x = x1 + (tw - w) / 2;
        ring(x + 5.5f, fy + 10.5f, 5.5f, 1.4f, C_SUB, 255, 0);
        rect(x + 5, fy + 7, 1, 4, C_SUB, 255);
        rect(x + 5, fy + 10, 3, 1, C_SUB, 255);
        text(&pf_body, x + 16, fy + 3, C_SUB, 255, l);
        add_hit(PU_GOTO, x1, fy, tw, fh);
    }
}

/* ------------------------------------------------------------ output */
static void present(void)
{
#ifndef PLAYUI_HOST
    u16 fw, fh;
    u16 *fb = (u16 *)gfxGetFramebuffer(GFX_BOTTOM, GFX_LEFT, &fw, &fh);
    if (!fb) return;
    for (int x = 0; x < W; x++) {
        u16 *col = fb + x * H + (H - 1);
        for (int y = 0; y < H; y++) col[-y] = px[y][x];
    }
    GSPGPU_FlushDataCache(fb, W * H * 2);
#endif
}

static void signature(pu_sig *s)
{
    memset(s, 0, sizeof *s);
    s->pos = (int)g_st.pos;
    s->dur = (int)g_st.dur;
    s->buf_px = bar_px(g_st.pos + (g_st.buffered > 0 ? g_st.buffered : 0));
    s->seek = g_st.seek_to >= 0 ? (int)g_st.seek_to : -1;
    s->paused = g_st.paused;
    s->buffering = g_st.buffering;
    s->height = g_st.height;
    s->s = g_set;
    s->pressed = g_pressed;
    s->drag = g_drag;
    s->drag_px = g_drag ? bar_px(g_drag_pos) : -1;
}

static void redraw_if_changed(void)
{
    if (!g_have) return;
    pu_sig s;
    signature(&s);
    if (!g_full && !memcmp(&s, &g_sig, sizeof s)) return;
    g_sig = s;
    g_full = 0;
    draw();
    present();
}

void playui_open(const char *show, const char *episode)
{
    snprintf(g_show, sizeof g_show, "%s", show ? show : "");
    snprintf(g_ep, sizeof g_ep, "%s", episode ? episode : "");
    memset(&g_st, 0, sizeof g_st);
    g_st.seek_to = -1;
    g_st.buffering = 1;
    g_have = 0;
    g_full = 1;
    g_pressed = PU_NONE;
    g_touching = g_drag = 0;
    g_nhits = 0;
}

void playui_update(const pu_state *st, const pu_settings *s)
{
    g_st = *st;
    g_set = *s;
    g_have = 1;
    redraw_if_changed();
}

void playui_invalidate(void) { g_full = 1; }

int playui_input(unsigned kdown, unsigned kheld, int tx, int ty, double *seek_to)
{
    int act = PU_NONE;
    if (kdown & KEY_TOUCH) {
        g_touching = 1;
        g_tx = tx; g_ty = ty;
        int id = hit(tx, ty);
        if (id == PU_SEEK && g_st.dur > 0) { g_drag = 1; g_drag_pos = pos_at(tx); }
        else g_pressed = id;
    } else if (g_touching && (kheld & KEY_TOUCH)) {
        g_tx = tx; g_ty = ty;
        if (g_drag) g_drag_pos = pos_at(tx);
    } else if (g_touching) {   /* lifted: act on what the finger was on when it left */
        g_touching = 0;
        if (g_drag) { g_drag = 0; if (seek_to) *seek_to = g_drag_pos; act = PU_SEEK; }
        else if (g_pressed != PU_NONE && hit(g_tx, g_ty) == g_pressed) act = g_pressed;
        g_pressed = PU_NONE;
    }
    /* touch feedback right away, but at most ~20 redraws a second while dragging */
    u64 now = now_ms();
    if (act != PU_NONE || (kdown & KEY_TOUCH) || now - g_last_input_draw >= 50) {
        g_last_input_draw = now;
        redraw_if_changed();
    }
    return act;
}

#ifdef PLAYUI_HOST
const unsigned short *playui_pixels(void) { return &px[0][0]; }
#endif
