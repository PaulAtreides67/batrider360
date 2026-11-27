/* batrider360 test 34 W3: the official website/art viewer (web.c). See WEB_FORMAT.md / web.h. */
#include "web.h"

enum {
	HDR = 32, DOC = 32, LINK = 16, TILE = 8,
	STACK = 16, SCROLL = 600, STEP = 120,
	TILE_MAX = 1024, TILE_BYTES = 1024 * 1024,
	COLS_MAX = 3, ROWS_MAX = 24, NLINK_MAX = 64,
};

typedef struct { int doc, y, sel; } Hist;

static uint8_t g_head[WEB_HEAD_MAX];
static uint32_t g_n, g_file, g_ndocs, g_nlinks, g_ntiles;
static int g_ok;
static const char *g_why;

static int g_doc, g_x, g_y, g_lang, g_sel, g_art, g_zoom;
static int g_vh = WEB_H; /* test 37 (user): visible window height in page px */
static Hist g_hist[STACK];
static int g_hn;

static uint32_t rd16(const uint8_t *p) { return (uint32_t)p[0] << 8 | p[1]; }
static uint32_t rd32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static const uint8_t *docp(int i) { return g_head + HDR + (uint32_t)i * DOC; }
static const uint8_t *linkp(int i)
{
	return g_head + HDR + g_ndocs * DOC + (uint32_t)i * LINK;
}
static const uint8_t *tilep(int i)
{
	return g_head + HDR + g_ndocs * DOC + g_nlinks * LINK + (uint32_t)i * TILE;
}

static int doc_cols(int d) { return (int)rd16(docp(d)); }
static int doc_rows(int d) { return (int)rd16(docp(d) + 2); }
static uint32_t doc_w(int d) { return rd32(docp(d) + 4); }
static uint32_t doc_h(int d) { return rd32(docp(d) + 8); }
static uint32_t doc_tile0(int d) { return rd32(docp(d) + 12); }
static uint32_t doc_link0(int d) { return rd32(docp(d) + 16); }
static uint32_t doc_nlink(int d) { return rd32(docp(d) + 20); }

static int is_page(int d) { return d >= 0 && d < WEB_PAGES * 2; }
static int page_doc(int page, int lang) { return page * 2 + (lang ? 1 : 0); }
static int doc_page(int d) { return d / 2; }

static void fail(const char *why)
{
	g_ok = 0;
	g_why = why;
}

int web_ok(void) { return g_ok; }
const char *web_why(void) { return g_why ? g_why : "OK"; }

static int clamp(int v, int lo, int hi)
{
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

static int maxy(int d)
{
	int m = (int)doc_h(d) - g_vh; /* test 37 (user): visible window height */
	return m > 0 ? m : 0;
}

static int maxx(int d)
{
	int m = (int)doc_w(d) - WEB_W;
	return m > 0 ? m : 0;
}

static int link_vis(int d, int li, int y)
{
	const uint8_t *p = linkp((int)doc_link0(d) + li);
	int ly = (int)rd16(p + 2);
	int lh = (int)rd16(p + 6);
	int sy = ly - y;
	return sy < g_vh && sy + lh > 0;
}

static int first_vis(int d, int y)
{
	uint32_t n = doc_nlink(d), i;
	for (i = 0; i < n; i++)
		if (link_vis(d, (int)i, y))
			return (int)i;
	return -1;
}

static int nearest_vis(int d, int y, int sel)
{
	uint32_t n = doc_nlink(d);
	int i, best = -1, bestd = 0, old_cy = 0;
	if (n == 0)
		return -1;
	if (sel < 0 || (uint32_t)sel >= n)
		return first_vis(d, y);
	if (link_vis(d, sel, y))
		return sel;
	{
		const uint8_t *op = linkp((int)doc_link0(d) + sel);
		int oly = (int)rd16(op + 2);
		int olh = (int)rd16(op + 6);
		old_cy = oly + olh / 2;
	}
	for (i = 0; i < (int)n; i++) {
		if (link_vis(d, i, y)) {
			const uint8_t *p = linkp((int)doc_link0(d) + i);
			int ly = (int)rd16(p + 2);
			int lh = (int)rd16(p + 6);
			int cy = ly + lh / 2;
			int ad = cy > old_cy ? cy - old_cy : old_cy - cy;
			if (best < 0 || ad < bestd) { best = i; bestd = ad; }
		}
	}
	return best;
}

static void fix_sel(void)
{
	if (!is_page(g_doc)) { g_sel = -1; return; }
	g_sel = nearest_vis(g_doc, g_y, g_sel);
	if (g_sel >= 0 && !link_vis(g_doc, g_sel, g_y))
		g_sel = -1;
}

int web_view_h(void) { return g_vh; }

void web_set_view_h(int h)
{
	if (h < WEB_H) h = WEB_H;
	if (h == g_vh) return;
	g_vh = h;
	if (g_ok) {
		g_y = clamp(g_y, 0, maxy(g_doc));
		fix_sel();
	}
}

static int scale_y(int y, int from_h, int to_h)
{
	int fm = from_h - g_vh;
	int tm = to_h - g_vh;
	long long v;
	if (fm <= 0 || tm <= 0)
		return 0;
	v = (long long)y * tm + fm / 2;
	return (int)(v / fm);
}

static void set_page(int doc, int y, int sel)
{
	g_doc = doc;
	g_x = 0;
	g_y = clamp(y, 0, maxy(doc));
	g_sel = sel;
	fix_sel();
	g_art = -1;
	g_zoom = 0;
}

static void open_gallery(int art, int zoom)
{
	int old_cx, old_cy, ow, oh, nw, nh, new_cx, new_cy;
	old_cx = g_x + WEB_W / 2;
	old_cy = g_y + g_vh / 2;
	ow = (int)doc_w(g_doc);
	oh = (int)doc_h(g_doc);
	g_art = ((art % 8) + 8) % 8;
	g_zoom = zoom;
	if (g_zoom < 0) g_zoom = 0;
	if (g_zoom > 2) g_zoom = 2;
	g_doc = 26 + g_art * 3 + g_zoom;
	nw = (int)doc_w(g_doc);
	nh = (int)doc_h(g_doc);
	if (ow <= 0) ow = nw;
	if (oh <= 0) oh = nh;
	new_cx = (int)((long long)old_cx * nw / ow);
	new_cy = (int)((long long)old_cy * nh / oh);
	g_x = clamp(new_cx - WEB_W / 2, 0, nw - WEB_W > 0 ? nw - WEB_W : 0);
	g_y = clamp(new_cy - g_vh / 2, 0, nh - g_vh > 0 ? nh - g_vh : 0);
	g_sel = -1;
}

static void push_hist(void)
{
	if (g_hn < STACK) {
		g_hist[g_hn].doc = g_doc;
		g_hist[g_hn].y = g_y;
		g_hist[g_hn].sel = g_sel;
		g_hn++;
	} else {
		int i;
		for (i = 1; i < STACK; i++)
			g_hist[i - 1] = g_hist[i];
		g_hist[STACK - 1].doc = g_doc;
		g_hist[STACK - 1].y = g_y;
		g_hist[STACK - 1].sel = g_sel;
	}
}

int web_load(const uint8_t *head, uint32_t n, uint32_t file_size)
{
	uint32_t ndocs, nlinks, ntiles, need, i;
	g_ok = 0;
	g_why = "BAD";
	g_n = 0;
	g_file = file_size;
	if (!head || n < HDR || n > WEB_HEAD_MAX) { fail("TRUNCATED"); return 0; }
	if (head[0] != 'B' || head[1] != 'R' || head[2] != 'W' || head[3] != 'B') { fail("BAD MAGIC"); return 0; }
	if (rd32(head + 4) != 1) { fail("BAD VERSION"); return 0; }
	ndocs = rd32(head + 8);
	nlinks = rd32(head + 12);
	ntiles = rd32(head + 16);
	if (ndocs != WEB_DOCS) { fail("BAD DOCS"); return 0; }
	if (rd32(head + 20) || rd32(head + 24) || rd32(head + 28)) { fail("BAD HEADER"); return 0; }
	if (ntiles > TILE_MAX) { fail("TOO MANY TILES"); return 0; }
	need = HDR;
	if (ndocs > (WEB_HEAD_MAX - need) / DOC) { fail("TRUNCATED"); return 0; }
	need += ndocs * DOC;
	if (nlinks > (WEB_HEAD_MAX - need) / LINK) { fail("TRUNCATED"); return 0; }
	need += nlinks * LINK;
	if (ntiles > (WEB_HEAD_MAX - need) / TILE) { fail("TRUNCATED"); return 0; }
	need += ntiles * TILE;
	if (need > n) { fail("TRUNCATED"); return 0; }
	for (i = 0; i < n; i++) g_head[i] = head[i];
	g_n = n; g_ndocs = ndocs; g_nlinks = nlinks; g_ntiles = ntiles;

	for (i = 0; i < ntiles; i++) {
		const uint8_t *p = tilep((int)i);
		uint32_t off = rd32(p);
		uint32_t len = rd32(p + 4);
		if (len == 0 || len > TILE_BYTES) { fail("BAD TILE"); return 0; }
		if (off > file_size || len > file_size - off) { fail("BAD TILE RANGE"); return 0; }
	}
	for (i = 0; i < ndocs; i++) {
		const uint8_t *p = docp((int)i);
		uint32_t cols = rd16(p), rows = rd16(p + 2);
		uint32_t w = rd32(p + 4), h = rd32(p + 8);
		uint32_t tile0 = rd32(p + 12), link0 = rd32(p + 16), nlink = rd32(p + 20);
		uint32_t tcount;
		if (cols == 0 || rows == 0) { fail("BAD DOC"); return 0; }
		if (rows > ROWS_MAX) { fail("TOO MANY ROWS"); return 0; }
		if (cols > COLS_MAX) { fail("BAD DOC"); return 0; }
		if (w < (uint32_t)WEB_W || h < (uint32_t)WEB_H) { fail("BAD DOC"); return 0; }
		if (is_page((int)i) && cols != 1) { fail("BAD DOC"); return 0; }
		if (rd32(p + 24) || rd32(p + 28)) { fail("BAD DOC"); return 0; }
		if (w > cols * (uint32_t)WEB_W || h > rows * (uint32_t)WEB_H) { fail("BAD DOC"); return 0; }
		tcount = cols * rows;
		if (tile0 > ntiles || tcount > ntiles - tile0) { fail("BAD TILE RANGE"); return 0; }
		if (nlink > NLINK_MAX) { fail("TOO MANY LINKS"); return 0; }
		if (link0 > nlinks || nlink > nlinks - link0) { fail("BAD LINK RANGE"); return 0; }
	}
	for (i = 0; i < nlinks; i++) {
		const uint8_t *p = linkp((int)i);
		uint32_t x = rd16(p), y = rd16(p + 2), w = rd16(p + 4), h = rd16(p + 6);
		uint32_t target = rd16(p + 8);
		(void)rd16(p + 10); /* target_y: valid range 0-65535 */
		if (rd32(p + 12)) { fail("BAD LINK"); return 0; }
		if (!(target <= 12 || target == WEB_GALLERY)) { fail("BAD TARGET"); return 0; }
		if (x > 65535u - w || y > 65535u - h) { fail("BAD LINK"); return 0; }
	}

	g_ok = 1; g_why = "OK";
	g_doc = 0; g_x = 0; g_y = 0; g_lang = 0; g_sel = -1; g_art = 0; g_zoom = 0; g_hn = 0;
	return 1;
}

void web_open(int lang)
{
	if (!g_ok) return;
	g_lang = lang ? 1 : 0;
	g_hn = 0; g_x = 0; g_y = 0;
	g_doc = page_doc(0, g_lang);
	g_art = -1; g_zoom = 0;
	g_sel = first_vis(g_doc, g_y);
}

static void page_scroll(int dy)
{
	g_y = clamp(g_y + dy, 0, maxy(g_doc));
	fix_sel();
}

static int link_full(int d, int li, int y)
{
	const uint8_t *p = linkp((int)doc_link0(d) + li);
	int ly = (int)rd16(p + 2);
	int lh = (int)rd16(p + 6);
	int mt = 16, mb = 16;
	if (lh > g_vh) { mt = 0; mb = 0; }
	if (ly - mt < 0) mt = ly < 0 ? 0 : ly;
	if (ly + lh + mb > (int)doc_h(d)) mb = (int)doc_h(d) - (ly + lh);
	if (mt < 0) mt = 0;
	if (mb < 0) mb = 0;
	return ly >= y + mt && ly + lh <= y + g_vh - mb;
}

static int link_tall_over(int d, int li, int y)
{
	const uint8_t *p = linkp((int)doc_link0(d) + li);
	int ly = (int)rd16(p + 2);
	int lh = (int)rd16(p + 6);
	return lh > g_vh && ly < y + g_vh && ly + lh > y;
}

static void show_link(int li)
{
	const uint8_t *p = linkp((int)doc_link0(g_doc) + li);
	int ly = (int)rd16(p + 2);
	int lh = (int)rd16(p + 6);
	int mt = 16, mb = 16;
	int want, dir;
	if (lh > g_vh) { mt = 0; mb = 0; }
	if (ly - mt < 0) mt = ly < 0 ? 0 : ly;
	if (ly + lh + mb > (int)doc_h(g_doc)) mb = (int)doc_h(g_doc) - (ly + lh);
	if (mt < 0) mt = 0;
	if (mb < 0) mb = 0;
	if (ly >= g_y + mt && ly + lh <= g_y + g_vh - mb)
		return;
	if (ly < g_y + mt) {
		dir = -1;
		want = (g_y + mt) - ly;
	} else {
		dir = 1;
		want = (ly + lh + mb) - (g_y + g_vh);
	}
	if (want > SCROLL) {
		int cap = 1;
		if (lh <= g_vh) {
			if (dir < 0 && want <= SCROLL + lh + mt)
				cap = 0;
			if (dir > 0 && want <= SCROLL + lh + mb)
				cap = 0;
		}
		if (cap)
			want = SCROLL;
	}
	if (dir < 0)
		g_y = clamp(g_y - want, 0, maxy(g_doc));
	else
		g_y = clamp(g_y + want, 0, maxy(g_doc));
}

static void page_next(void)
{
	uint32_t n = doc_nlink(g_doc);
	int base = g_sel;
	int li;
	if (base < 0) {
		int i;
		base = -1;
		for (i = 0; i < (int)n; i++) {
			const uint8_t *p = linkp((int)doc_link0(g_doc) + i);
			int ly = (int)rd16(p + 2);
			if (ly + (int)rd16(p + 6) > g_y) { base = i - 1; break; }
		}
		if (base == -1 && n > 0) {
			const uint8_t *p = linkp((int)doc_link0(g_doc) + (int)n - 1);
			if ((int)rd16(p + 2) + (int)rd16(p + 6) <= g_y) base = (int)n - 1;
			else base = -1;
		}
	}
	li = base + 1;
	if (li < (int)n) {
		show_link(li);
		if (link_full(g_doc, li, g_y) || link_tall_over(g_doc, li, g_y))
			g_sel = li;
		fix_sel();
		return;
	}
	g_y = clamp(g_y + STEP, 0, maxy(g_doc));
	fix_sel();
}

static void page_prev(void)
{
	uint32_t n = doc_nlink(g_doc);
	int base = g_sel;
	int li;
	if (base < 0) {
		int i;
		base = 0;
		for (i = (int)n - 1; i >= 0; i--) {
			const uint8_t *p = linkp((int)doc_link0(g_doc) + i);
			int ly = (int)rd16(p + 2);
			if (ly < g_y + g_vh) { base = i + 1; break; }
		}
	}
	li = base - 1;
	if (li >= 0) {
		show_link(li);
		if (link_full(g_doc, li, g_y) || link_tall_over(g_doc, li, g_y))
			g_sel = li;
		fix_sel();
		return;
	}
	g_y = clamp(g_y - STEP, 0, maxy(g_doc));
	fix_sel();
}

int web_input(const WebInput *in)
{
	unsigned p;
	if (!g_ok || !in)
		return 1;
	p = in->press;
	if (is_page(g_doc)) {
		if (p & WEB_BACK) {
			if (g_hn <= 0)
				return 0;
			g_hn--;
			{
				Hist h = g_hist[g_hn];
				int doc = page_doc(doc_page(h.doc), g_lang);
				int y = h.y;
				if (doc_h(doc) != doc_h(h.doc))
					y = scale_y(h.y, (int)doc_h(h.doc), (int)doc_h(doc));
				set_page(doc, y, h.sel);
			}
			return 1;
		}
		if (p & WEB_LANG) {
			int other = page_doc(doc_page(g_doc), g_lang ? 0 : 1);
			int y = g_y;
			if (doc_h(other) != doc_h(g_doc))
				y = scale_y(g_y, (int)doc_h(g_doc), (int)doc_h(other));
			g_lang = g_lang ? 0 : 1;
			g_doc = other;
			g_x = 0;
			g_y = clamp(y, 0, maxy(g_doc));
			/* selection kept by index when visible */
			if (!(g_sel >= 0 && (uint32_t)g_sel < doc_nlink(g_doc) && link_vis(g_doc, g_sel, g_y)))
				fix_sel();
			g_art = -1; g_zoom = 0;
			return 1;
		}
		if (p & WEB_FOLLOW) {
			uint32_t n = doc_nlink(g_doc);
			if (g_sel >= 0 && (uint32_t)g_sel < n) {
				const uint8_t *lp = linkp((int)doc_link0(g_doc) + g_sel);
				int target = (int)rd16(lp + 8);
				int target_y = (int)rd16(lp + 10);
				push_hist();
				if (target == WEB_GALLERY) {
					g_art = 0; g_zoom = 0; g_doc = 26;
					g_x = 0; g_y = 0; g_sel = -1;
				} else {
					int doc = page_doc(target, g_lang);
					set_page(doc, target_y, -1);
					g_sel = first_vis(g_doc, g_y);
				}
			}
			return 1;
		}
		if (p & WEB_NEXT) { page_next(); return 1; }
		if (p & WEB_PREV) { page_prev(); return 1; }
		if (p & WEB_PGDN) { page_scroll(SCROLL); return 1; }
		if (p & WEB_PGUP) { page_scroll(-SCROLL); return 1; }
		if (in->dy) page_scroll(in->dy);
		return 1;
	}
	/* gallery */
	if (p & WEB_BACK) {
		if (g_hn <= 0)
			return 0;
		g_hn--;
		{
			Hist h = g_hist[g_hn];
			int doc = page_doc(doc_page(h.doc), g_lang);
			int y = h.y;
			if (doc_h(doc) != doc_h(h.doc))
				y = scale_y(h.y, (int)doc_h(h.doc), (int)doc_h(doc));
			set_page(doc, y, h.sel);
		}
		return 1;
	}
	if (p & WEB_LANG)
		return 1;
	if (p & (WEB_PREV | WEB_PGUP)) {
		g_art = ((g_art - 1) % 8 + 8) % 8;
		g_zoom = 0; g_doc = 26 + g_art * 3 + g_zoom;
		g_x = 0; g_y = 0;
		return 1;
	}
	if (p & (WEB_NEXT | WEB_PGDN)) {
		g_art = ((g_art + 1) % 8 + 8) % 8;
		g_zoom = 0; g_doc = 26 + g_art * 3 + g_zoom;
		g_x = 0; g_y = 0;
		return 1;
	}
	if (p & WEB_FOLLOW) {
		open_gallery(g_art, (g_zoom + 1) % 3);
		return 1;
	}
	if (in->dx || in->dy) {
		g_x = clamp(g_x + in->dx, 0, maxx(g_doc));
		g_y = clamp(g_y + in->dy, 0, maxy(g_doc));
	}
	return 1;
}

void web_view(WebView *v)
{
	int cols, rows, t0, r, c, i;
	int first_row, last_row;
	if (!v) return;
	v->doc = g_doc;
	v->x = g_x;
	v->y = g_y;
	v->ntile = 0;
	v->sel = 0;
	v->sx = v->sy = v->sw = v->sh = 0;
	v->art = is_page(g_doc) ? -1 : g_art;
	v->zoom = is_page(g_doc) ? 0 : g_zoom;
	v->npre = 0;
	v->pre[0].off = v->pre[0].len = 0;
	v->pre[1].off = v->pre[1].len = 0;
	if (!g_ok) return;
	cols = doc_cols(g_doc);
	rows = doc_rows(g_doc);
	t0 = (int)doc_tile0(g_doc);
	first_row = -1;
	last_row = -1;
	for (r = 0; r < rows && v->ntile < WEB_VIEW_TILES; r++) {
		int ty = r * WEB_H; /* tile size */
		if (ty >= g_y + g_vh) break;
		if (ty + WEB_H <= g_y) continue; /* tile size */
		if (first_row < 0) first_row = r;
		last_row = r;
		for (c = 0; c < cols && v->ntile < WEB_VIEW_TILES; c++) {
			int tx = c * WEB_W;
			if (tx >= g_x + WEB_W) continue;
			if (tx + WEB_W <= g_x) continue;
			i = t0 + r * cols + c;
			v->tile[v->ntile].off = rd32(tilep(i));
			v->tile[v->ntile].len = rd32(tilep(i) + 4);
			v->tile[v->ntile].x = tx - g_x;
			v->tile[v->ntile].y = ty - g_y;
			v->ntile++;
		}
	}
	if (is_page(g_doc) && g_sel >= 0 && (uint32_t)g_sel < doc_nlink(g_doc) && link_vis(g_doc, g_sel, g_y)) {
		const uint8_t *lp = linkp((int)doc_link0(g_doc) + g_sel);
		v->sel = 1;
		v->sx = (int)rd16(lp) - g_x;
		v->sy = (int)rd16(lp + 2) - g_y;
		v->sw = (int)rd16(lp + 4);
		v->sh = (int)rd16(lp + 6);
	}
	if (is_page(g_doc) && first_row >= 0) {
		if (last_row + 1 < rows) {
			i = t0 + (last_row + 1);
			v->pre[v->npre].off = rd32(tilep(i));
			v->pre[v->npre].len = rd32(tilep(i) + 4);
			v->npre++;
		}
		if (first_row - 1 >= 0) {
			i = t0 + (first_row - 1);
			v->pre[v->npre].off = rd32(tilep(i));
			v->pre[v->npre].len = rd32(tilep(i) + 4);
			v->npre++;
		}
	}
}
