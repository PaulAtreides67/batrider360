/* batrider360 test 34 W3: the official website/art viewer (web.h). See WEB_FORMAT.md. Static state, no malloc,
 * no file I/O, no logging. Tables are read from the file's head bytes (web_load). */
#ifndef BR_WEB_H
#define BR_WEB_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

enum {
	WEB_W = 1280, WEB_H = 720,
	WEB_DOCS = 50, WEB_PAGES = 13, WEB_GALLERY = 13,
	WEB_HEAD_MAX = 64 * 1024,
	WEB_VIEW_TILES = 12, /* test 37 (user): 5 rows x 2 cols + slack */
};

/* press bits */
enum {
	WEB_PREV = 1 << 0,
	WEB_NEXT = 1 << 1,
	WEB_FOLLOW = 1 << 2,
	WEB_BACK = 1 << 3,
	WEB_LANG = 1 << 4,
	WEB_PGUP = 1 << 5,
	WEB_PGDN = 1 << 6,
};

typedef struct { int dx, dy; unsigned press; } WebInput;
typedef struct {
	int doc, x, y;
	struct { uint32_t off, len; int x, y; } tile[WEB_VIEW_TILES];
	int ntile;
	int sel;           /* 0 when none is visible */
	int sx, sy, sw, sh; /* selected link's screen rect */
	int art, zoom;     /* art = -1 on a page */
	int npre;          /* prefetch tile count (0 on gallery or when not loaded) */
	struct { uint32_t off, len; } pre[2]; /* page prefetch: row below last visible, then row above first visible */
} WebView;

int web_load(const uint8_t *head, uint32_t n, uint32_t file_size);
const char *web_why(void);
int web_ok(void);
void web_open(int lang);
int web_input(const WebInput *in); /* 0 when BACK with nothing left to go back to */
void web_view(WebView *v);
void web_set_view_h(int h); /* test 37 (user): visible window height in page px; >= WEB_H */
int web_view_h(void);

#ifdef __cplusplus
}
#endif
#endif
