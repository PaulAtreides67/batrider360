/* batrider360: GADGETS' panels on the 360's 720p canvas (viewer-upright, 0xAARRGGBB).
 * The art is Baffo's (tools/mkgadgets.py -> build/gen/gadgets_art.h): the static canvas per screen (wallpaper +
 * frames), the CHASE! frames as a layer, pre-scaled sprites, and every rectangle a live value goes in. Titles and
 * labels are written with the board's own 8x8 font, taken from br_text_glyphs() at run time (ROM data: not in the
 * .xex) and cached. A frame = one memcpy of the cached canvas + small blits; integer maths only, no divides in the
 * pixel loops (a frame runs on its own hardware thread, budget a few ms on Xenon).
 * test 37: seven layouts (gadgets.h). The three old layouts are made at gadgets_init as before; the four new ones
 * (4:3, co-op) are made on their first use in gadgets_draw (fix round 1: not all allocated up front). The 4:3 layouts
 * stretch a text 4/3 only when the stretched text fits its box (else the 8 px advance). The co-op layouts draw both
 * players' sets (_P1 rects from g->p[0], _P2 rects from g->p[1]); the co-op 16:9 rank bar stands and fills from the top. */
#include "gadgets.h"

#include <stdlib.h>
#include <string.h>

#include "zlib.h"
#include "gadgets_art.h"

enum { NPIX = GAD_YOKO_W * GAD_YOKO_H };   /* the same for every layout */
enum { GAD_OLD = GAD_YOKO_ORIG + 1 };      /* made at gadgets_init (as before); the others on their first use */

static uint8_t spr[GA_SPR_RAW];             /* RGBA */
static uint32_t base_old[GAD_OLD][NPIX];   /* the old layouts' static canvases, titles in once the font is there */
static uint32_t *base[GAD_LAYOUTS];        /* every layout's canvas: base_old for the old three, malloc'd on first use */
/* test 21: the wallpaper alone (a panel switched off shows it); malloc'd (a static array of this size went into the
 * .xex image, +11 MB). Layouts with identical wallpapers share one (ga_wall_of, from the generator). */
static uint32_t *wall[GAD_LAYOUTS];
static uint32_t *chase_layer[GAD_LAYOUTS]; /* the CHASE! frames' layer, its box's size */
static uint8_t made[GAD_LAYOUTS];          /* 0 = not made yet, 1 = ready, 2 = failed (logged once, drawn blank) */
static uint8_t titles_in[GAD_LAYOUTS];     /* the layout's titles are in its canvas (once the font is there) */
void (*gad_logf)(const char *fmt, ...); /* test 37 (user): renamed from logf (the C library's logf() clashes on the xsdk compiler); test 40 (user): used by gadgets.c bomb log */
static int inited, titled;
static unsigned frame_n;
static int g43;                             /* test 37: the text being drawn is a 4:3 one, stretched */

/* the baked decode tables for the backgrounds and CHASE! layers, in the layout ids' order (gadgets.h); the wallpapers
 * are ga_wall_z / ga_wall_n / ga_wall_of, generated (identical ones share an array) */
static const uint8_t *const bg_z[GAD_LAYOUTS] = { ga_bg0_z, ga_bg1_z, ga_bg2_z, ga_bg3_z, ga_bg4_z, ga_bg5_z, ga_bg6_z };
static const size_t bg_n[GAD_LAYOUTS] = { sizeof ga_bg0_z, sizeof ga_bg1_z, sizeof ga_bg2_z, sizeof ga_bg3_z,
	sizeof ga_bg4_z, sizeof ga_bg5_z, sizeof ga_bg6_z };
static const uint8_t *const chase_z[GAD_LAYOUTS] = { ga_chase0_z, ga_chase1_z, ga_chase2_z, ga_chase3_z, ga_chase4_z,
	ga_chase5_z, ga_chase6_z };
static const size_t chase_n[GAD_LAYOUTS] = { sizeof ga_chase0_z, sizeof ga_chase1_z, sizeof ga_chase2_z,
	sizeof ga_chase3_z, sizeof ga_chase4_z, sizeof ga_chase5_z, sizeof ga_chase6_z };
static const int16_t *const chase_tab[GAD_LAYOUTS] = { ga_chase0_box, ga_chase1_box, ga_chase2_box, ga_chase3_box,
	ga_chase4_box, ga_chase5_box, ga_chase6_box };

const int16_t gad_game_rect[GAD_LAYOUTS][4] = {
	{ GAD_YOKO_GX, GAD_YOKO_GY, GAD_YOKO_GW, GAD_YOKO_GH },   /* GAD_YOKO */
	{ GAD_TATE_GX, GAD_TATE_GY, GAD_TATE_GW, GAD_TATE_GH },   /* GAD_TATE */
	{ GAD_YOKO_GX, GAD_YOKO_GY, GAD_YOKO_GW, GAD_YOKO_GH },   /* GAD_YOKO_ORIG */
	{ 0, 0, 720, 720 },                                       /* GAD_43: the 4:3 game, 540 design px = 720 front px */
	{ 0, 0, 720, 720 },                                       /* GAD_43_ORIG */
	{ GAD_YOKO_GX, GAD_YOKO_GY, GAD_YOKO_GW, GAD_YOKO_GH },   /* GAD_COOP */
	{ 0, 0, 720, 720 },                                       /* GAD_COOP_43 */
};

int gadgets_layout(int tate, int wide, int orig, int coop)
{
	if (tate)
		return GAD_TATE;
	if (coop && orig)
		return wide ? GAD_COOP : GAD_COOP_43;
	return wide ? (orig ? GAD_YOKO_ORIG : GAD_YOKO) : (orig ? GAD_43_ORIG : GAD_43);
}

void gadgets_set_log(void (*fn)(const char *fmt, ...))
{
	gad_logf = fn;
}

static int lw(int layout) { return layout == GAD_TATE ? GAD_TATE_W : GAD_YOKO_W; }
static int lh(int layout) { return layout == GAD_TATE ? GAD_TATE_H : GAD_YOKO_H; }
static int is43(int layout) { return layout == GAD_43 || layout == GAD_43_ORIG || layout == GAD_COOP_43; }
static int is_coop(int layout) { return layout == GAD_COOP || layout == GAD_COOP_43; }

static const int16_t *chase_box(int layout)
{
	return chase_tab[layout];
}

static int unpack(const uint8_t *z, size_t zn, uint8_t *dst, size_t n)
{
	z_stream s;
	memset(&s, 0, sizeof s);
	if (inflateInit(&s) != Z_OK)
		return -1;
	s.next_in = (Bytef *)z;
	s.avail_in = (uInt)zn;
	s.next_out = dst;
	s.avail_out = (uInt)n;
	const int r = inflate(&s, Z_FINISH);
	inflateEnd(&s);
	return r == Z_STREAM_END && s.total_out == n ? 0 : -1;
}

/* makes layout s's canvases: the background, its wallpaper (shared with an identical one) and the CHASE! layer.
 * 0 = ok; < 0 = the step that failed (-2 .. -7). Titles are not put here (put_titles, on the first draw with a font). */
static int layout_make(int s)
{
	static uint8_t rgb[NPIX * 3];
	static uint8_t rgba[GA_CHASE_PIX * 4];
	const int n = chase_box(s)[2] * chase_box(s)[3];
	if (s < GAD_OLD)
		base[s] = base_old[s];
	else if (!base[s] && !(base[s] = malloc((size_t)NPIX * sizeof *base[s])))
		return -6;
	if (!chase_layer[s] && !(chase_layer[s] = malloc((size_t)n * sizeof *chase_layer[s])))
		return -7;
	const int src = ga_wall_of[s];           /* the layout whose wallpaper this is (itself, or an identical one) */
	if (!wall[src]) {
		if (!(wall[src] = malloc((size_t)NPIX * sizeof *wall[src])))
			return -5;
		if (unpack(ga_wall_z[src], ga_wall_n[src], rgb, sizeof rgb))
			return -4;
		for (int i = 0; i < NPIX; i++)
			wall[src][i] = 0xFF000000u | (uint32_t)rgb[i * 3] << 16 | (uint32_t)rgb[i * 3 + 1] << 8 | rgb[i * 3 + 2];
	}
	wall[s] = wall[src];
	if (unpack(bg_z[s], bg_n[s], rgb, sizeof rgb))
		return -2;
	for (int i = 0; i < NPIX; i++)
		base[s][i] = 0xFF000000u | (uint32_t)rgb[i * 3] << 16 | (uint32_t)rgb[i * 3 + 1] << 8 | rgb[i * 3 + 2];
	if (unpack(chase_z[s], chase_n[s], rgba, (size_t)n * 4))
		return -3;
	for (int i = 0; i < n; i++)
		chase_layer[s][i] = (uint32_t)rgba[i * 4 + 3] << 24 | (uint32_t)rgba[i * 4] << 16 |
			(uint32_t)rgba[i * 4 + 1] << 8 | rgba[i * 4 + 2];
	return 0;
}

/* a layout is made on its first use (test 37 fix round 1): 1 = ready to draw; 0 = not (out of memory or bad art): drawn
 * blank, logged once */
static int layout_ready(int s)
{
	if (made[s] == 1)
		return 1;
	if (made[s] == 2)
		return 0;
	if (layout_make(s)) {
		made[s] = 2;
		if (gad_logf)
			gad_logf("gadgets: layout %d could not be made (memory or art); drawn blank", s); /* test 37 (user): no trailing \n, xsdk_log_write adds one */
		return 0;
	}
	made[s] = 1;
	return 1;
}

/* returns 0 = ok; < 0 = which step failed. Makes the three old layouts (as before); the four new ones on their first use */
int gadgets_init(void)
{
	if (inited)
		return 0;
	if (unpack(ga_spr_z, sizeof ga_spr_z, spr, sizeof spr))
		return -1;
	for (int s = 0; s < GAD_OLD; s++) {
		const int r = layout_make(s);
		if (r)
			return r;
		made[s] = 1;
	}
	inited = 1;
	return 0;
}

/* ---- pixels ---- */

typedef struct {
	uint32_t *px;
	int w, h;
} Canvas;

static uint32_t blend(uint32_t d, uint32_t s, unsigned a)
{
	const uint32_t rb = (((s & 0xFF00FF) * a + (d & 0xFF00FF) * (256 - a)) >> 8) & 0xFF00FF;
	const uint32_t g = (((s & 0xFF00) * a + (d & 0xFF00) * (256 - a)) >> 8) & 0xFF00;
	return 0xFF000000u | rb | g;
}

static void fill(Canvas c, int x, int y, int w, int h, uint32_t col)
{
	if (x < 0) w += x, x = 0;
	if (y < 0) h += y, y = 0;
	if (x + w > c.w) w = c.w - x;
	if (y + h > c.h) h = c.h - y;
	for (int j = 0; j < h; j++)
		for (int i = 0; i < w; i++)
			c.px[(y + j) * c.w + x + i] = col;
}

static void frame_rect(Canvas c, int x, int y, int w, int h, uint32_t col)
{
	fill(c, x, y, w, 2, col);
	fill(c, x, y + h - 2, w, 2, col);
	fill(c, x, y, 2, h, col);
	fill(c, x + w - 2, y, 2, h, col);
}

/* test 21: a switched-off panel's box goes back to the wallpaper */
static void unpaint(uint32_t *canvas, int screen, int panel)
{
	const int16_t *r = ga_panel[screen][panel];
	if (r[2] <= 0 || r[3] <= 0)
		return;
	const int w = lw(screen), h = lh(screen);
	const int x0 = r[0] < 0 ? 0 : r[0], y0 = r[1] < 0 ? 0 : r[1];
	const int x1 = r[0] + r[2] > w ? w : r[0] + r[2], y1 = r[1] + r[3] > h ? h : r[1] + r[3];
	for (int y = y0; y < y1; y++)
		memcpy(canvas + y * w + x0, wall[screen] + y * w + x0, (size_t)(x1 - x0) * 4);
}

/* sprite k at (x, y); mul = 0xRRGGBB multiplied in (0xFFFFFF = as is), as MAME's element colours */
static void blit(Canvas c, int k, int x, int y, uint32_t mul)
{
	const int w = ga_spr[k].w, h = ga_spr[k].h;
	const uint8_t *p = spr + ga_spr[k].off;
	const unsigned mr = (mul >> 16 & 255) + 1, mg = (mul >> 8 & 255) + 1, mb = (mul & 255) + 1;
	for (int j = 0; j < h; j++) {
		const int yy = y + j;
		if (yy < 0 || yy >= c.h)
			continue;
		for (int i = 0; i < w; i++) {
			const int xx = x + i;
			const uint8_t *q = p + (j * w + i) * 4;
			if (xx < 0 || xx >= c.w || !q[3])
				continue;
			const uint32_t s = (uint32_t)(q[0] * mr >> 8) << 16 | (uint32_t)(q[1] * mg >> 8) << 8 | (q[2] * mb >> 8);
			uint32_t *d = &c.px[yy * c.w + xx];
			*d = q[3] == 255 ? 0xFF000000u | s : blend(*d, s, q[3] + 1u);
		}
	}
}

static void blit_centred(Canvas c, int k, const int16_t *r, uint32_t mul)
{
	blit(c, k, r[0] + (r[2] - ga_spr[k].w) / 2, r[1] + (r[3] - ga_spr[k].h) / 2, mul);
}

/* ---- the board's font ---- */

enum { T_WHITE, T_RED, T_YELLOW, T_AMBER, T_BLUE, T_GREEN, T_CYAN, T_GREY, NTINT };
static const uint8_t tints[NTINT][2][3] = {   /* bright end, dim end of the font's shades 2..8 (gadget_mock.py) */
	{ { 255, 255, 255 }, { 150, 150, 160 } }, { { 255, 120, 120 }, { 200, 0, 0 } },
	{ { 255, 255, 170 }, { 230, 190, 0 } }, { { 255, 210, 120 }, { 230, 120, 0 } },
	{ { 170, 220, 255 }, { 40, 110, 255 } }, { { 180, 255, 180 }, { 0, 170, 0 } },
	{ { 170, 255, 255 }, { 0, 170, 200 } }, { { 110, 110, 110 }, { 60, 60, 60 } },   /* test 21: grey, the dim value */
};
static uint32_t shade[NTINT][16];           /* by the glyph's pixel value; 0 = clear */
static uint8_t font[128][64];               /* upright glyphs */

static int font_take(const uint8_t *glyphs)
{
	if (!glyphs)
		return 0;
	unsigned sum = 0;
	for (int i = 0x41 * 64; i < 0x5B * 64; i++)
		sum += glyphs[i];
	if (!sum)                                  /* not DMA'd yet */
		return 0;
	for (int ch = 0; ch < 128; ch++)
		for (int y = 0; y < 8; y++)
			for (int x = 0; x < 8; x++)   /* upright (x, y) = board (7 - y, x): a quarter turn back */
				font[ch][y * 8 + x] = glyphs[ch * 64 + x * 8 + (7 - y)];
	for (int t = 0; t < NTINT; t++)
		for (int v = 1; v < 16; v++) {
			if (v >= 9) {
				shade[t][v] = 0xFF1E1E1E;
				continue;
			}
			const int k = v < 2 ? 0 : v - 2;  /* 0..6 */
			uint32_t c = 0xFF000000u;
			for (int ch = 0; ch < 3; ch++) {
				const int a = tints[t][0][ch], b = tints[t][1][ch];
				c |= (uint32_t)(a + (b - a) * k / 6) << (16 - 8 * ch);
			}
			shade[t][v] = c;
		}
	return 1;
}

/* a glyph's advance in front-buffer px: 8 * scale, or on the 4:3 layouts the 8 columns stretched 4/3 (test 37: 11 px
 * at scale 1, = (32 * scale + 1) / 3; tools/mkgadgets.py Screen.adv() centres its titles the same way) */
static int tadv(int scale)
{
	return g43 ? (32 * scale + 1) / 3 : 8 * scale;
}

static int tw(const char *s, int scale)
{
	return tadv(scale) * (int)strlen(s);
}

static void text(Canvas c, int x, int y, int scale, int tint, const char *s)
{
	if (!titled)
		return;
	const int adv = tadv(scale);
	for (; *s; s++, x += adv) {
		const uint8_t *g = font[*s & 127];
		for (int j = 0; j < 8 * scale; j++) {
			const int yy = y + j;
			if (yy < 0 || yy >= c.h)
				continue;
			const uint8_t *row = g + (j / scale) * 8;
			for (int i = 0; i < adv; i++) {
				const int xx = x + i;
				int col = g43 ? (i * 8 + adv / 2) / adv : i / scale;   /* 4:3: the 8 columns over adv px */
				if (col > 7)
					col = 7;
				const int v = row[col];
				if (v && xx >= 0 && xx < c.w)
					c.px[yy * c.w + xx] = shade[tint][v & 15];
			}
		}
	}
}

/* the largest scale (<= max) at which s fits the rectangle with a margin */
static int fit(const int16_t *r, const char *s, int max)
{
	int sc = max;
	while (sc > 1 && (tw(s, sc) > r[2] - 4 || 8 * sc > r[3] - 2))
		sc--;
	return sc;
}

/* test 37 fix round 1 (user): a 4:3 text is stretched only when the stretched width fits its box (less the 4 px margin
 * fit() keeps); otherwise it is drawn unstretched. Same rule as mkgadgets.py Screen.flat_for for the static titles. */
static void text_in(Canvas c, const int16_t *r, int align, int scale, int tint, const char *s)
{
	const int keep = g43;
	if (g43 && tw(s, scale) > r[2] - 4)
		g43 = 0;
	const int w = tw(s, scale);
	const int x = align < 0 ? r[0] + 2 : align > 0 ? r[0] + r[2] - 2 - w : r[0] + (r[2] - w) / 2;
	text(c, x, r[1] + (r[3] - 8 * scale) / 2, scale, tint, s);
	g43 = keep;
}

static char *num(char *b, uint32_t v)
{
	char t[12];
	int n = 0;
	do
		t[n++] = (char)('0' + v % 10);
	while ((v /= 10) && n < 11);
	for (int i = 0; i < n; i++)
		b[i] = t[n - 1 - i];
	b[n] = 0;
	return b;
}

/* ---- the static canvases' titles (one layout's, once its canvas is made and the font is there) ---- */

static void put_titles(int layer)
{
	for (unsigned i = 0; i < sizeof ga_text / sizeof ga_text[0]; i++) {
		const GaText *t = &ga_text[i];
		if (t->screen != layer)
			continue;
		g43 = is43(layer) && !t->flat;      /* the generator's flat flag: this title does not fit stretched */
		if (t->layer == 0) {
			const Canvas c = { base[layer], lw(layer), lh(layer) };
			text(c, t->x, t->y, t->scale, t->tint, t->s);
		} else {
			const int16_t *b = chase_box(layer);
			const Canvas c = { chase_layer[layer], b[2], b[3] };
			text(c, t->x - b[0], t->y - b[1], t->scale, t->tint, t->s);
		}
	}
	g43 = 0;
}

/* ---- per layout sprite bases (the generator's names carry Y / T / O / Q / C / K ...: the tag of the layout, and for the
 * co-op layouts the player's tag (A = _P1, B = _P2). Entry [layout][0] is the layout's shared set and P1's; [1] is P2's.
 * Single layouts use [0] only. The shared fields are the same in both entries. ---- */
typedef struct {
	int dig_rank, dig_boss, dig_type, port_main, port_small, item, medal, stick, button, check, minus, wtick;
} Sprites;
static const Sprites SP[GAD_LAYOUTS][2] = {
	{ { GS_DYR_0, GS_DYB_0, GS_DYT_0, GS_PTYM_0, GS_PTYS_0, GS_ITY_0, GS_MDY_0, GS_STY_0, GS_BTY, GS_CKY_1, GS_CKY_2,
	    GS_WKY }, { 0 } },
	{ { GS_DTR_0, GS_DTB_0, GS_DTT_0, GS_PTTM_0, GS_PTTS_0, GS_ITT_0, GS_MDT_0, GS_STT_0, GS_BTT, -1, -1, GS_WKT },
	  { 0 } },
	{ { GS_DOR_0, GS_DYB_0, GS_DYT_0, GS_PTYM_0, GS_PTYS_0, GS_ITO_0, GS_MDO_0, GS_STY_0, GS_BTY, GS_CKO_1, GS_CKO_2,
	    GS_WKY }, { 0 } },
	{ { GS_DQR_0, GS_DQB_0, GS_DQT_0, GS_PTQM_0, GS_PTQS_0, GS_ITQ_0, GS_MDQ_0, GS_STQ_0, GS_BTQ, GS_CKQ_1, GS_CKQ_2,
	    GS_WKQ }, { 0 } },
	{ { GS_DQR_0, GS_DQB_0, GS_DQT_0, GS_PTQM_0, GS_PTQS_0, GS_ITQ_0, GS_MDQ_0, GS_STQ_0, GS_BTQ, GS_CKQ_1, GS_CKQ_2,
	    GS_WKQ }, { 0 } },
	{ { GS_DWR_0, GS_DCB_0, GS_DCAT_0, GS_PTCAM_0, GS_PTCAS_0, GS_ITW_0, GS_MDCA_0, GS_STCA_0, GS_BTCA, GS_CKC_1,
	    GS_CKC_2, GS_WKC },
	  { GS_DWR_0, GS_DCB_0, GS_DCBT_0, GS_PTCBM_0, GS_PTCBS_0, GS_ITW_0, GS_MDCB_0, GS_STCB_0, GS_BTCB, GS_CKC_1,
	    GS_CKC_2, GS_WKC } },
	{ { GS_DKR_0, GS_DKB_0, GS_DKAT_0, GS_PTKAM_0, GS_PTKAS_0, GS_ITK_0, GS_MDKA_0, GS_STKA_0, GS_BTKA, -1, -1,
	    GS_WKK },
	  { GS_DKR_0, GS_DKB_0, GS_DKBT_0, GS_PTKBM_0, GS_PTKBS_0, GS_ITK_0, GS_MDKB_0, GS_STKB_0, GS_BTKB, -1, -1,
	    GS_WKK } },
};
static int stick_sprite(int base_k, int dir)
{
	static const int8_t order[16] = { 0, 1, 2, -1, 3, 5, 6, -1, 4, 8, 7, -1, -1, -1, -1, -1 };  /* 0,1,2,4,8,5,6,10,9 */
	return order[dir & 15] < 0 ? -1 : base_k + order[dir & 15];
}

/* the rect of a shared panel's item (the layout's own names); SETID / SR pick the set's name in a co-op layout: the
 * _P1 name for set 0 and the _P2 name for set 1, the unsuffixed name in a single layout. The per-player names are made
 * in one loop each, so SETID(X) + i is the i-th of them (IN_A..IN_S, CNT_0.., WEAPON_5..6). */
#define RECT(n) (ga_rect[screen][GA_##n])
#define HAS(n) (ga_rect[screen][GA_##n][2] > 0)
#define SETID(n) (coop ? (set ? GA_##n##_P2 : GA_##n##_P1) : GA_##n)
#define SR(n) (ga_rect[screen][SETID(n)])
#define SHAS(n) (SR(n)[2] > 0)
#define ON(p) (mask & (p))

/* Baffo's digit rows: v's digits right to left into n places; places past v's length are left empty */
static void digits(Canvas c, int screen, int base_k, int first, int n, uint32_t v, int none)
{
	(void)screen;
	for (int i = n - 1, k = 0; i >= 0; i--, k++) {
		const int16_t *r = ga_rect[screen][first + i];
		if (r[2] <= 0)
			continue;
		if (none)
			blit_centred(c, base_k + 16, r, 0xFFFFFF);
		else if (k == 0 || v)
			blit_centred(c, base_k + (int)(v % 10), r, 0xFFFFFF);
		v /= 10;
	}
}

/* test 21 (user: the secret extends): "1UP n/3 B n/3"; a counter at 3 is amber. The counters: the 1UP drops (0x20E460,
 * at a death with two lives or fewer) and the large bombs (0x20E45E); the game gives the secret extend at 3.
 * test 22: the row's label "Sp.Extend" is on the row's top line (mkgadgets.py); the value is right-aligned on the
 * bottom line, because label + value (160 px) is wider than the STATUS row in every layout (147 px 16:9, 117 TATE).
 * test 37 fix round 1: the pair is stretched only if both fit the row together (else unstretched). */
static void sp_extend(Canvas c, const int16_t *r, int up, int bomb)
{
	char a[8] = "1UP0/3", k[6] = "B0/3";
	a[3] = (char)('0' + (up < 0 ? 0 : up > 9 ? 9 : up));
	k[1] = (char)('0' + (bomb < 0 ? 0 : bomb > 9 ? 9 : bomb));
	const int keep = g43;
	if (g43 && tw(a, 1) + tadv(1) + tw(k, 1) > r[2] - 4)
		g43 = 0;
	const int y = r[1] + r[3] - 9;
	const int kx = r[0] + r[2] - 2 - tw(k, 1);
	text(c, kx, y, 1, bomb >= 3 ? T_AMBER : T_WHITE, k);
	text(c, kx - tadv(1) - tw(a, 1), y, 1, up >= 3 ? T_AMBER : T_WHITE, a);
	g43 = keep;
}

const uint8_t *gadgets_menu_piece(int i, int *w, int *h)
{
	if (!inited || i < 0 || i >= GAD_MK_N)
		return NULL;
	const int k = GS_MK_TL + i;
	*w = ga_spr[k].w;
	*h = ga_spr[k].h;
	return spr + ga_spr[k].off;
}

void gadgets_blank(uint32_t *canvas, int screen)
{
	(void)screen;
	for (int i = 0; i < NPIX; i++)
		canvas[i] = 0xFF000000u;
}

void gadgets_draw(uint32_t *canvas, int screen, int chase, const GadgetState *g, const uint8_t *glyphs, unsigned mask)
{
	if (screen < 0 || screen >= GAD_LAYOUTS)
		screen = GAD_YOKO;
	if (!inited && gadgets_init()) {
		gadgets_blank(canvas, screen);
		return;
	}
	if (!titled && font_take(glyphs))
		titled = 1;
	if (!layout_ready(screen)) {       /* a new layout's first use: made here (test 37 fix round 1) */
		gadgets_blank(canvas, screen);
		return;
	}
	if (titled && !titles_in[screen]) {
		put_titles(screen);
		titles_in[screen] = 1;
	}
	frame_n++;
	g43 = is43(screen);
	const int coop = is_coop(screen);
	const int nset = coop ? 2 : 1;     /* co-op: P1's set and P2's set; single: one set (the current player's pictures) */
	const Canvas c = { canvas, lw(screen), lh(screen) };
	memcpy(canvas, base[screen], (size_t)NPIX * sizeof canvas[0]);
	/* test 21: the panels not in mask show the wallpaper (their frames are in the static canvas) */
	if ((mask & GAD_P_ALL) != GAD_P_ALL)
		for (int k = 0; k < GAD_P_N; k++)
			if (!(mask & (1u << k)))
				unpaint(canvas, screen, k);
	chase = chase && ON(GAD_P_CHASE);
	const Sprites *sh = &SP[screen][0];      /* the shared sprites (the rank digits, Boss Info, Item Drops, ...) */
	const int live = g->in_credit;     /* test 21: outside a credit (attract, demo) the pictures stay off */
	int set = 0;                       /* the set in SR() / SETID(): 0 = P1 (or the single layout), 1 = P2 */
	char b[48];

	/* CHASE!'s frames (a CHASE! credit's panels; in ORIGINAL their place shows the wallpaper) */
	if (chase && HAS(CH_BAR)) {
		const int16_t *bx = chase_box(screen);
		const uint32_t *l = chase_layer[screen];
		for (int j = 0; j < bx[3]; j++) {
			uint32_t *d = canvas + (bx[1] + j) * c.w + bx[0];
			for (int i = 0; i < bx[2]; i++) {
				const uint32_t s = l[j * bx[2] + i];
				const unsigned a = s >> 24;
				if (a == 255)
					d[i] = s;
				else if (a)
					d[i] = blend(d[i], s, a + 1);
			}
		}
	}

	/* rank bar (red) and rank start (dark red over it), the % digits; 100% (rank 0) reads 100.00. test 37: a standing
	 * bar (co-op 16:9) fills from the top, and 100.00 is stacked down the digits' column */
	if (ON(GAD_P_RANK_BAR)) {
		const int16_t *r = RECT(RANK_BAR);
		const int vert = r[3] > r[2];
		if (vert) {
			fill(c, r[0], r[1], r[2], (int)((int64_t)r[3] * g->rank_bar_q16 >> 16), 0xFFFF0000);
			fill(c, r[0], r[1], r[2], (int)((int64_t)r[3] * g->rank_start_bar_q16 >> 16), 0xFF800000);
		} else {
			fill(c, r[0], r[1], (int)((int64_t)r[2] * g->rank_bar_q16 >> 16), r[3], 0xFFFF0000);
			fill(c, r[0], r[1], (int)((int64_t)r[2] * g->rank_start_bar_q16 >> 16), r[3], 0xFF800000);
		}
		if (g->rank_ppm >= 1000000) {
			const int16_t *a = RECT(RANK_D0), *z = RECT(RANK_D5);
			if (vert) {
				const int hbox = z[1] + z[3] - a[1];          /* the digits' column: top of D0 to bottom of D5 */
				const int y0 = a[1] + (hbox - 8 * 6) / 2;
				static const char stacked[] = "100.00";
				for (int i = 0; i < 6; i++) {
					const char one[2] = { stacked[i], 0 };
					text(c, a[0] + (a[2] - 8) / 2, y0 + 8 * i, 1, T_WHITE, one);
				}
			} else {
				const int wbox = z[0] + z[2] - a[0];          /* the six digits' box */
				const int sc2 = wbox >= 96 ? 2 : 1;           /* test 21: 100.00 at scale 2 when it fits */
				const int keep = g43;
				if (g43 && tw("100.00", sc2) > wbox - 4)      /* fix round 1: unstretched when the stretch would not fit */
					g43 = 0;
				const int x = a[0] + (wbox - tw("100.00", sc2)) / 2, y = a[1] + (a[3] - 8 * sc2) / 2;
				text(c, x, y, sc2, T_WHITE, "100.00");
				g43 = keep;
			}
		} else
			digits(c, screen, sh->dig_rank, GA_RANK_D0, 6, (uint32_t)g->rank_ppm % 1000000, !g->in_credit);
	}

	/* the next six drops (shared) */
	if (ON(GAD_P_ITEM_DROPS) && live)
		for (int i = 0; i < GAD_NEXT_DROPS; i++)
			blit_centred(c, sh->item + g->next_items[i], ga_rect[screen][GA_NEXT_0 + i], 0xFFFFFF);

	/* Item Count F2..F7: the count at the slot's bottom right, red at the cap. test 37 fix round 1 (user): Medal Lv. and
	 * Item Count are the game's own global counters (0x20E45x), so co-op shows the same values in both sets */
	if (ON(GAD_P_ITEM_COUNT))
		for (set = 0; set < nset; set++)
			for (int i = 0; i < 6; i++) {
				const int16_t *r = ga_rect[screen][SETID(CNT_0) + i];
				if (r[2] <= 0)
					continue;
				const int sc = r[3] >= 30 ? 2 : 1;
				num(b, (uint32_t)g->drops[i + 1]);
				const int keep = g43;
				if (g43 && tw(b, sc) > r[2] - 4)   /* fix round 1: unstretched when the count does not fit its slot */
					g43 = 0;
				text(c, r[0] + r[2] - 2 - tw(b, sc), r[1] + r[3] - 2 - 8 * sc, sc,
					g->drop_at_cap[i + 1] ? T_RED : T_WHITE, b);
				g43 = keep;
			}

	/* the medal gadget: F1 count, the next medal's picture and value (in both sets for co-op) */
	if (ON(GAD_P_MEDAL))
		for (set = 0; set < nset; set++) {
			const Sprites *ss = &SP[screen][set];
			if (!SHAS(MEDAL_CNT))
				continue;
			const int16_t *r = SR(MEDAL_CNT);
			num(b, (uint32_t)g->drops[GAD_MEDAL]);
			text_in(c, r, 0, fit(r, b, 3), T_WHITE, b);
			if (live)
				blit_centred(c, ss->medal + g->medal_step, SR(MEDAL_PIC), 0xFFFFFF);
			r = SR(MEDAL_VAL);
			num(b, (uint32_t)g->medal_value);
			text_in(c, r, 0, fit(r, b, 3), g->medal_step == 18 ? T_AMBER : T_YELLOW, b);
		}

	/* boss: HP and timer, three digits each, the minus when none (shared) */
	if (ON(GAD_P_BOSS_INFO)) {
		digits(c, screen, sh->dig_boss, GA_BOSS_HP0, 3, (uint32_t)(g->boss_hp < 0 ? 0 : g->boss_hp), g->boss_hp < 0);
		digits(c, screen, sh->dig_boss, GA_BOSS_T0, 3, (uint32_t)(g->boss_secs < 0 ? 0 : g->boss_secs),
			g->boss_secs < 0);
	}

	/* secret bosses (shared) */
	if (ON(GAD_P_SECRET_BOSSES) && sh->check >= 0 && HAS(COND_0))
		for (int i = 0; i < GAD_CONDS; i++) {
			const int16_t *r = ga_rect[screen][GA_COND_0 + i];
			/* test 21: ADVANCE SPECIAL's every secret boss met; the last three (ENVY, BLUNT, SOBUT: HIGH WAY's by the
			 * stage order, not a course's) keep the game's own state */
			const int st = g->all_secrets && i < GAD_CONDS - 3 ? GAD_COND_MET : g->cond[i];
			if (st == GAD_COND_MET)
				blit(c, sh->check, r[0], r[1] + r[3] - ga_spr[sh->check].h, 0xFFFFFF);
			else if (st == GAD_COND_NA)
				blit_centred(c, sh->minus, r, 0xFFFFFF);
		}

	/* shot charge (each player's in co-op; P1's in a single layout, as Baffo's): red, flashing yellow when full */
	if (ON(GAD_P_CHARGE))
		for (set = 0; set < nset; set++) {
			if (!SHAS(CHARGE_V))
				continue;
			const int raw = coop ? g->p[set].shot_charge : g->p[0].shot_charge;
			const int v = raw > 0x48 ? 0x48 : raw;
			uint32_t col = 0xFFFF0000;
			if (raw == 0x48) {
				int a = (int)(frame_n % 20) * 255 / 10 - 255;
				col = 0xFFFF0000 | (uint32_t)(a < 0 ? -a : a) << 8;
			}
			const int16_t *r = SR(CHARGE_V);
			const int h = r[3] * v / 0x48;
			fill(c, r[0], r[1] + r[3] - h, r[2], h, col);
		}

	/* current player: P2's pictures over P1's, as Baffo's two overlaid sets (P2's are empty unless P2 plays). Co-op:
	 * each player's own pictures in their set */
	if (ON(GAD_P_PLAYER))
		for (set = 0; set < nset; set++) {
			if (!SHAS(PL_MAIN))
				continue;
			const Sprites *ss = &SP[screen][set];
			const GadgetPlayer *p = coop ? &g->p[set] : (g->p[1].active ? &g->p[1] : &g->p[0]);
			if (!p->active)
				continue;
			if (p->pilot >= 0 && p->pilot < 18)
				blit_centred(c, ss->port_main + p->pilot, SR(PL_MAIN), 0xFFFFFF);
			if (p->next >= 0 && p->next < 18)
				blit_centred(c, ss->port_small + p->next, SR(PL_NEXT), 0xFFFFFF);
			if (p->third >= 0 && p->third < 18)
				blit_centred(c, ss->port_small + p->third, SR(PL_THIRD), 0xFFFFFF);
			blit_centred(c, ss->dig_type + 10 + p->type, SR(PL_TYPE), 0xFFFFFF);
		}

	/* input (the controller): the player whose input changed last; co-op: each player's own input */
	if (ON(GAD_P_CONTROLLER))
		for (set = 0; set < nset; set++) {
			if (!SHAS(IN_STICK))
				continue;
			const Sprites *ss = &SP[screen][set];
			const int in = coop ? g->p[set].in : g->p[g->current].in;
			const int k = stick_sprite(ss->stick, in & 15);
			if (k >= 0)
				blit_centred(c, k, SR(IN_STICK), 0xFFFFFF);
			static const uint8_t bit[4] = { 0x10, 0x20, 0x40, 0x80 };
			for (int i = 0; i < 4; i++)
				if (in & bit[i])
					blit_centred(c, ss->button, ga_rect[screen][SETID(IN_A) + i], 0xFFFFFF);
		}

	/* STATUS (test 21): the course (0x20E6A6: 0 TRAINING, 2 NORMAL, 4 ADVANCE, 6 SPECIAL; the front end's PRACTICE runs
	 * stage-edit numbers (idx + 4) * 2 = 8 and up), bullets, the next extend, the secret extends, the invincibility
	 * (test 39: the bottom row). Co-op: both sets show the game's values, their own Extend and Invincible */
	if (ON(GAD_P_STATUS))
		for (set = 0; set < nset; set++) {
			if (!SHAS(STATUS_0))
				continue;
			static const char *const course[4] = { "TRAINING", "NORMAL", "ADVANCE", "SPECIAL" };
			const char *cs = !live ? "-" : g->course >= 8 ? "PRACTICE" : course[(g->course >> 1) & 3];
			text_in(c, SR(STATUS_0), 1, 1, live && g->course >= 8 ? T_CYAN : T_WHITE, cs);
			text_in(c, SR(STATUS_1), 1, 1, T_WHITE, num(b, (uint32_t)g->bullets));
			/* Extend: CHASE!'s own next extend in a CHASE! credit, else the player's (player +0xF8); 0xFFFFFFFF = none
			 * left */
			{
				const uint32_t ex = coop ? g->p[set].extend : (g->chase ? g->next_extend : g->p[0].extend);
				if (!live)
					strcpy(b, "-");
				else if (ex == 0xFFFFFFFF)
					strcpy(b, "NONE");
				else
					num(b, ex);
				text_in(c, SR(STATUS_2), 1, 1, T_WHITE, b);
			}
			{
				const int16_t *r = SR(STATUS_3);
				if (live)
					sp_extend(c, r, (int)g->drops[GAD_1UP], (int)g->drops[GAD_BIG_BOMB]);
				else
					text(c, r[0] + r[2] - 2 - tadv(1), r[1] + r[3] - 9, 1, T_WHITE, "-");     /* test 22: the value's line */
			}
			{
				/* test 39 (user): Invincible, the bottom row: the frames left while invincible (amber); else the last
				 * invincibility length (grey); "-" when not live or never. Co-op: each set its own player */
				const GadgetPlayer *ip = coop ? &g->p[set] : (g->p[g->current].active ? &g->p[g->current] : &g->p[0]);
				const int16_t *r = SR(STATUS_4);
				if (!live || !ip->active || (ip->inv_last < 0 && ip->inv_left <= 0))
					text_in(c, r, 1, 1, T_WHITE, "-");
				else if (ip->inv_left > 0)
					text_in(c, r, 1, 1, T_AMBER, strcat(num(b, (uint32_t)ip->inv_left), "F"));
				else
					text_in(c, r, 1, 1, T_GREY, strcat(num(b, (uint32_t)ip->inv_last), "F"));
			}
		}

	/* WEAPON: the current player (P1 when they are not playing); co-op: each player's own */
	if (ON(GAD_P_WEAPON))
		for (set = 0; set < nset; set++) {
			if (!SHAS(WEAPON_0))
				continue;
			const Sprites *ss = &SP[screen][set];
			const GadgetPlayer *p = coop ? &g->p[set] : (g->p[g->current].active ? &g->p[g->current] : &g->p[0]);
			strcpy(b, "LV ");
			num(b + 3, (uint32_t)p->shot_lv);
			text_in(c, SR(WEAPON_0), 1, 1, p->shot_lv >= 4 ? T_YELLOW : T_WHITE, p->active ? b : "-");
			text_in(c, SR(WEAPON_1), 1, 1, T_WHITE, p->active ? num(b, (uint32_t)p->options) : "-");
			/* the options' formation: only the Battle Garegga guests have one ("-" for the others); short forms
			 * where the row is narrow (TATE). test 21: V is STANDARD (STD) */
			static const char *const form[2][6] = { { "STANDARD", "BACK", "FRONT", "CIRCLE", "CONTROL", "SPECIAL" },
				{ "STD", "BACK", "FRONT", "CIRC", "CTRL", "SP" } };
			const int wide = SR(WEAPON_2)[2] >= 130;
			text_in(c, SR(WEAPON_2), 1, 1, p->formation == 5 ? T_AMBER : T_WHITE,
				p->active && p->formation >= 0 ? form[!wide][p->formation] : "-");
			text_in(c, SR(WEAPON_3), 1, 1, T_WHITE, p->active ? num(b, (uint32_t)p->bombs) : "-");
			/* test 34 (user): bomb left counts down */
			{
				const int16_t *row = SR(WEAPON_4), *gb = SR(WBOMB);
				fill(c, gb[0], gb[1], gb[2], gb[3], 0xFF101010);
				if (!p->active) {
					strcpy(b, "-");
					text_in(c, row, 1, 1, T_WHITE, b);
				} else if (p->bomb_on) {
					num(b, (uint32_t)p->bomb_left);
					strcat(b, "F");
					text_in(c, row, 1, 1, T_AMBER, b);
					if (p->bomb_last > 0)
						fill(c, gb[0], gb[1], gb[2] * p->bomb_left / p->bomb_last, gb[3], 0xFFE0A000);
				} else {
					if (p->bomb_last > 0)
						strcat(num(b, (uint32_t)p->bomb_last), "F");
					else
						strcpy(b, "-");
					text_in(c, row, 1, 1, T_GREY, b);
				}
				frame_rect(c, gb[0] - 2, gb[1] - 2, gb[2] + 4, gb[3] + 4, 0xFF949494);
			}
			for (int i = 0; i < 2; i++) {
				const int16_t *r = ga_rect[screen][SETID(WEAPON_5) + i];
				const int s = r[3] - 6, x = r[0] + r[2] - s - 2, y = r[1] + 3;
				frame_rect(c, x, y, s, s, 0xFF949494);
				if (i ? p->sp_option : p->sp_power) /* test 34 (user): shown player's tick */
					blit(c, ss->wtick, x + (s - ga_spr[ss->wtick].w) / 2, y + s - ga_spr[ss->wtick].h, 0xFFFFFF);
			}
		}

	/* STAGES (shared): name, then the score made in it (the stage being played yellow, the rest to come green), TOTAL */
	if (ON(GAD_P_STAGES) && HAS(STG_0)) {
		const int pl = g->current;
		for (int i = 0; i < GAD_STAGES + 1; i++) {
			const int16_t *r = ga_rect[screen][GA_STG_0 + i];
			const int16_t top[4] = { r[0], r[1], r[2], (int16_t)(r[3] / 2) };
			const int16_t bot[4] = { r[0], (int16_t)(r[1] + r[3] / 2), r[2], (int16_t)(r[3] - r[3] / 2) };
			if (i == GAD_STAGES) {
				text_in(c, top, -1, 1, T_AMBER, "TOTAL");
				text_in(c, bot, 1, 1, g->invalid ? T_RED : T_AMBER, num(b, g->stage_total[pl]));   /* test 13 */
				continue;
			}
			const int cur = i == g->stage_cur, done = g->stage_played[i];
			const char *nm = gad_scene_name(g->stage_row_scene[i]);
			text_in(c, top, -1, 1, cur ? T_YELLOW : done ? T_WHITE : T_GREEN,
				!live ? "-" : *nm ? nm : "?");
			text_in(c, bot, 1, 1, g->stage_red[i] ? T_RED : cur ? T_YELLOW : T_WHITE, done ? num(b, g->stage_score[pl][i]) :
				"-");
		}
	}

	/* MUSIC (test 6): the sound ROM's title of the tune playing (white) and its composer (green); YOKO one line
	 * "BGM title ... composer", TATE the two on their own lines */
	if (ON(GAD_P_MUSIC) && HAS(MUSIC_0) && g->music >= 0) {
		const int16_t *r = RECT(MUSIC_0);
		if (HAS(MUSIC_1)) {
			text_in(c, r, -1, 1, T_WHITE, g->music_title);
			text_in(c, RECT(MUSIC_1), 1, 1, T_GREEN, g->music_by);
		} else {
			/* test 37 fix round 1 (user): on one line, label + title + composer must fit together; else the whole line is
			 * unstretched. The title starts after the label. */
			const int keep = g43;
			if (g43 && tw("BGM", 1) + 8 + tw(g->music_title, 1) + tw(g->music_by, 1) + 4 > r[2])
				g43 = 0;
			const int off = tw("BGM", 1) + 8;
			text_in(c, r, -1, 1, T_AMBER, "BGM");
			const int16_t t[4] = { (int16_t)(r[0] + off), r[1], (int16_t)(r[2] - off), r[3] };
			text_in(c, t, -1, 1, T_WHITE, g->music_title);
			text_in(c, r, 1, 1, T_GREEN, g->music_by);
			g43 = keep;
		}
	}

	/* CHASE! (test 21): the chain bar, the chain count, the x3 multiplier, the forward arrow, C and the lives */
	if (chase && HAS(CH_BAR)) {
		const int16_t *r = RECT(CH_BAR);
		static const uint32_t bar[3] = { 0xFF286EFF, 0xFFE01010, 0xFFF0F0F0 };
		fill(c, r[0], r[1], (int)((int64_t)r[2] * g->timer_q16 >> 16), r[3], bar[g->timer_state]);
		r = RECT(CH_CHAIN);
		num(b, g->chain);
		text_in(c, r, 0, fit(r, b, 3), T_WHITE, b);
		r = RECT(CH_MULT);
		b[0] = 'x', b[1] = (char)('0' + g->mult), b[2] = 0;
		text_in(c, r, 0, fit(r, b, 4), g->mult == 8 ? T_AMBER : T_WHITE, b);
		r = RECT(CH_C);
		if (g->break_ready)
			text_in(c, r, 0, fit(r, "C", 3), T_AMBER, "C");
		r = RECT(CH_FWD);
		text_in(c, r, 0, fit(r, "^", 3), g->forward ? T_AMBER : T_BLUE, g->forward ? "^" : "v");
		r = RECT(CH_LIVES);
		num(b, (uint32_t)(g->lives > 9 ? 9 : g->lives));
		text_in(c, r, 0, fit(r, b, 5), g->lives == 1 ? T_RED : T_WHITE, b);
	}
	g43 = 0;
}
