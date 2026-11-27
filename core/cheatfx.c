/* batrider360 test 31: game-object cheats (B1-B6). Board access through board.h only. */
#include "cheatfx.h"

#include <stdio.h>
#include <string.h>

#include "board.h"

enum {
	BULLETS = 0x20B15A, BULLET_N = 96, BULLET_SIZE = 64,
	ITEMA = 0x207DDA, ITEM_N = 40, ITEM_SIZE = 0x38,
	P1 = 0x204062, P1_Y = 0x2040AC, P1_X = 0x2040AE, P1_HELD = 0x204160, P1_DEAD = 0x204177,
	MEDAL = 0x20E459,
	MAG_R_LO = 0x3000, MAG_VMAX = 0x300,
	/* test 37 (user): CHASE! chain timer (cs_timer 0x20100C, cs_pause 0x201016) */
	CS_TIMER = 0x20100C, CS_PAUSE = 0x201016,
};

static void (*clog)(const char *, ...) = 0;
void cheatfx_set_log(void (*fn)(const char *, ...)) { clog = fn; }
#define LOG(...) do { if (clog) clog(__VA_ARGS__); } while (0)

static int b_live[BULLET_N];
static uint32_t b_handler[BULLET_N];
static int16_t b_x[BULLET_N], b_y[BULLET_N];
static int16_t b_rx[BULLET_N], b_ry[BULLET_N]; /* B2 fractional remainders, in 1/25600 of a +2A/+2C unit (see do_bullets) */
static int b_toggle; /* delete every second new group, across frames */
static int b_inited;

static int i_live[ITEM_N];
static uint32_t i_handler[ITEM_N];
static int16_t i_y[ITEM_N];
static int16_t i_x[ITEM_N];
static int16_t i_ry[ITEM_N];
static int i_rel[ITEM_N]; /* this slot's item was released by the magnet this run (now its falling handler) */
static int i_fall[ITEM_N]; /* the falling handler installed by that release (-1 = none) */
static int ground_released;
static int ground_logged;
/* round 3b (test 32 part A): per-slot debug flag do_magnet sets when it pulled that item this frame */
static int m_pulled;
static int m_pulled_slot[ITEM_N];
/* test 33: magnet diagnostic log */
static int magnet_diag_count;
/* test 37 (user): CHAIN DECAY - CHASE! chain timer speed */
static int cd_last_timer;
static int cd_have;
static int cd_slow_toggle;
static int cd_last_mode;

static int bullet_live(int i)
{
	uint32_t b = BULLETS + (uint32_t)i * BULLET_SIZE;
	return (br_rd8(b) & 0xB8) == 0x88 && !(br_rd8(b + 1) & 1);
}

static int16_t rd16s(uint32_t a) { return (int16_t)br_rd16(a); }
/* unsigned positions: the 0xE000+ wrap zone is above/left of the screen, not below/right */
static int world(uint16_t v) { return v >= 0xE000 ? (int)v - 0x10000 : (int)v; }
static void wr16s(uint32_t a, int16_t v) { br_wr16(a, (uint16_t)v); }

static void b_clear(int i)
{
	b_live[i] = 0;
	b_handler[i] = 0;
	b_x[i] = b_y[i] = 0;
	b_rx[i] = b_ry[i] = 0;
}

static void i_clear(int i)
{
	i_live[i] = 0;
	i_handler[i] = 0;
	i_y[i] = 0;
	i_x[i] = 0;
	i_ry[i] = 0;
	i_rel[i] = 0;
	i_fall[i] = -1;
}

void cheatfx_reset(void)
{
	for (int i = 0; i < BULLET_N; i++) b_clear(i);
	for (int i = 0; i < ITEM_N; i++) i_clear(i);
	b_toggle = 0;
	b_inited = 0;
	if (ground_released > 0)
		LOG("cheats: %d GROUND ITEMS RELEASED", ground_released);
	ground_released = 0;
	ground_logged = 0;
	magnet_diag_count = 0;
	/* test 37 (user) */
	cd_last_timer = 0;
	cd_have = 0;
	cd_slow_toggle = 0;
	cd_last_mode = 0;
}

/* B1: group new live bullets by handler and position within 16px. */
typedef struct { uint32_t h; int16_t x, y; int del; } BGroup;

static int b1_group(BGroup *g, int ng, uint32_t h, int16_t x, int16_t y)
{
	for (int i = 0; i < ng; i++) {
		int dx = (int16_t)(x - g[i].x);
		int dy = (int16_t)(y - g[i].y);
		if (dx < 0) dx = -dx;
		if (dy < 0) dy = -dy;
		if (g[i].h == h && dx <= 16 && dy <= 16)
			return i;
	}
	if (ng < BULLET_N) {
		g[ng].h = h;
		g[ng].x = x;
		g[ng].y = y;
		g[ng].del = 0;
		return ng;
	}
	return -1;
}

static void do_bullets(int fewer, int pct)
{
	BGroup g[BULLET_N];
	int ng = 0;
	int newslot[BULLET_N];
	int nnew = 0;
	/* snapshot previous state */
	int was_live[BULLET_N];
	uint32_t old_h[BULLET_N];
	int16_t old_x[BULLET_N], old_y[BULLET_N];
	for (int i = 0; i < BULLET_N; i++) {
		was_live[i] = b_live[i];
		old_h[i] = b_handler[i];
		old_x[i] = b_x[i];
		old_y[i] = b_y[i];
	}

	/* identify new bullets and build groups */
	for (int i = 0; i < BULLET_N; i++) {
		uint32_t b = BULLETS + (uint32_t)i * BULLET_SIZE;
		int live = bullet_live(i);
		uint32_t h = live ? ((uint32_t)br_rd16(b + 2) << 16 | br_rd16(b + 4)) : 0;
		int16_t x = live ? rd16s(b + 0x2A) : 0;
		int16_t y = live ? rd16s(b + 0x2C) : 0;
		b_live[i] = live;
		b_handler[i] = h;
		b_x[i] = x;
		b_y[i] = y;
		if (!live) { b_rx[i] = b_ry[i] = 0; continue; }
		if (fewer && (!was_live[i] || old_h[i] != h)) {
			newslot[nnew++] = i;
			int gi = b1_group(g, ng, h, x, y);
			if (gi == ng) ng++;
		}
	}
	if (fewer) {
		for (int gi = 0; gi < ng; gi++) {
			g[gi].del = b_toggle;
			b_toggle ^= 1;
		}
		for (int j = 0; j < nnew; j++) {
			int i = newslot[j];
			uint32_t b = BULLETS + (uint32_t)i * BULLET_SIZE;
			if (!bullet_live(i)) continue;
			uint32_t h = (uint32_t)br_rd16(b + 2) << 16 | br_rd16(b + 4);
			int16_t x = rd16s(b + 0x2A);
			int16_t y = rd16s(b + 0x2C);
			for (int gi = 0; gi < ng; gi++) {
				int dx = (int16_t)(x - g[gi].x);
				int dy = (int16_t)(y - g[gi].y);
				if (dx < 0) dx = -dx;
				if (dy < 0) dy = -dy;
				if (g[gi].h == h && dx <= 16 && dy <= 16) {
					if (g[gi].del) {
						br_wr16(b, 0);
						b_live[i] = 0;
					}
					break;
				}
			}
		}
	}

	/* B2: speed scaling on surviving live bullets */
	if (pct != 100) {
		for (int i = 0; i < BULLET_N; i++) {
			uint32_t b = BULLETS + (uint32_t)i * BULLET_SIZE;
			if (!b_live[i] || !bullet_live(i)) { b_rx[i] = b_ry[i] = 0; continue; }
			uint32_t h = b_handler[i];
			int16_t x = rd16s(b + 0x2A);
			int16_t y = rd16s(b + 0x2C);
			if (was_live[i] && old_h[i] == h) {
				int dx = (int16_t)(x - old_x[i]);
				int dy = (int16_t)(y - old_y[i]);
				/* the |dx|,|dy| sanity limit: about 24 px per frame, in the +2A/+2C unit (1/128 px: 24 px = 3072) */
				if (dx >= -3072 && dx <= 3072 && dy >= -3072 && dy <= 3072) {
					int scale = pct - 100;
					int sx = dx * scale * 256 + b_rx[i];
					int sy = dy * scale * 256 + b_ry[i];
					int ax = sx / (100 * 256);
					int ay = sy / (100 * 256);
					b_rx[i] = (int16_t)(sx - ax * 100 * 256);
					b_ry[i] = (int16_t)(sy - ay * 100 * 256);
					if (ax || ay) {
						x = (int16_t)(x + ax);
						y = (int16_t)(y + ay);
						wr16s(b + 0x2A, x);
						wr16s(b + 0x2C, y);
					}
					b_x[i] = x;
					b_y[i] = y;
					continue;
				}
			}
			b_rx[i] = b_ry[i] = 0;
			b_x[i] = x;
			b_y[i] = y;
		}
	}
}


static int is_falling_item(uint32_t h)
{
	return h == 0x38188 || h == 0x381D0 || h == 0x38218 || h == 0x38260 ||
	       h == 0x382A8 || h == 0x382F0 || h == 0x38338;
}

static int is_item_kind(uint32_t h)
{
	if (h == 0x3810C) return 1; /* detached ground item (38704 path); live in ITEMA, o1E==0 in logs */
	/* round 3b: 0x39C90 is a live moving item handler seen in ITEMA (o1E==0, vy/vx active);
	 * it is outside the 0x38188..0x3836E kind table so the magnet skipped it. */
	if (h == 0x39C90) return 1;
	/* base test 31 kind table: 4 handlers per kind at +0,+0x12,+0x24,+0x36, kind stride 0x48 */
	if (h < 0x38188 || h > 0x3836E) return 0;
	uint32_t off = h - 0x38188;
	uint32_t kind = off / 0x48;
	uint32_t within = off % 0x48;
	if (kind > 6) return 0;
	return within == 0x00 || within == 0x12 || within == 0x24 || within == 0x36;
}

/* round 3c: enemy-death scatter item (handler 39C90: rises/falls with its own velocity, dies when it leaves the screen) */
static int is_scatter_item(uint32_t h)
{
	return h == 0x39C90;
}

static int is_ground_item(uint32_t h)
{
	/* 3rd handler of each kind: 381AC,381F4,3823C,38284,382CC,38314,3835C */
	return h == 0x381AC || h == 0x381F4 || h == 0x3823C || h == 0x38284 ||
	       h == 0x382CC || h == 0x38314 || h == 0x3835C;
}

static uint32_t falling_for(uint32_t h)
{
	if (h < 0x38188 || h > 0x3836E) return 0;
	uint32_t kind = (h - 0x38188) / 0x48;
	static const uint32_t fall[7] = { 0x38188,0x381D0,0x38218,0x38260,0x382A8,0x382F0,0x38338 };
	return kind < 7 ? fall[kind] : 0;
}

static void do_fall_speed(int pct)
{
	for (int i = 0; i < ITEM_N; i++) {
		uint32_t b = ITEMA + (uint32_t)i * ITEM_SIZE;
		int live = (br_rd8(b) & 0x80) != 0;
		uint32_t h = live ? ((uint32_t)br_rd16(b + 2) << 16 | br_rd16(b + 4)) : 0;
		int16_t y = live ? rd16s(b + 0x26) : 0;
		int16_t x = live ? rd16s(b + 0x28) : 0;
		if (live && i_live[i] && i_handler[i] == h && is_falling_item(h)) {
			int dy = (int16_t)(y - i_y[i]);
			if (dy >= -4096 && dy <= 4096) {
				int scale = pct - 100;
				int sy = dy * scale * 256 + i_ry[i];
				int ay = sy / (100 * 256);
				i_ry[i] = (int16_t)(sy - ay * 100 * 256);
				if (ay) {
					y = (int16_t)(y + ay);
					wr16s(b + 0x26, y);
				}
			} else {
				i_ry[i] = 0;
			}
		} else {
			i_ry[i] = 0;
		}
		i_live[i] = live;
		i_handler[i] = h;
		i_y[i] = y;
		i_x[i] = x;
	}
}

static int p1_flies(void)
{
	if (!(br_rd8(P1) & 0x80)) return 0;
	if (br_rd8(P1_DEAD) == 0xFF) return 0;
	return 1;
}

static void do_magnet(int range_full)
{
	if (!p1_flies()) return;
	int py = world(br_rd16(P1_Y)), px = world(br_rd16(P1_X));
	if (py < 0 || py >= 0xA000 || px < 0 || px >= 0xA000) return;
	for (int i = 0; i < ITEM_N; i++) {
		uint32_t b = ITEMA + (uint32_t)i * ITEM_SIZE;
		if (!(br_rd8(b) & 0x80)) { i_rel[i] = 0; continue; }
		uint32_t h = (uint32_t)br_rd16(b + 2) << 16 | br_rd16(b + 4);
		/* round 3c: the base game sets +1E = 4 on enemy-death scatter items (spawner 39C30, called from 5441E); the
		 * +1E != 0 skip below dropped them, so they flew off the top/bottom of the screen with the magnet on */
		if (br_rd16(b + 0x1E) != 0 && !is_scatter_item(h)) continue;
		if (!is_item_kind(h)) continue;
		int iy = world(br_rd16(b + 0x26)), ix = world(br_rd16(b + 0x28));
		int dy = py - iy;
		int dx = px - ix;
		int ady = dy < 0 ? -dy : dy;
		int adx = dx < 0 ? -dx : dx;
		int inrange = range_full || (ady <= MAG_R_LO && adx <= MAG_R_LO);
		int released = 0;
		if (is_ground_item(h)) {
			/* a ground-attached item (385BC) is released by the magnet once it is in range: it turns into its falling
			 * handler, and from then on it is pulled from anywhere (CHASE!'s lying medals) */
			uint32_t fall = falling_for(h);
			if (!inrange || !fall) continue;
			br_wr16(b + 2, (uint16_t)(fall >> 16));
			br_wr16(b + 4, (uint16_t)fall);
			br_wr16(b + 0x2A, 0);
			br_wr16(b + 0x2C, 0);
			ground_released++;
			if (!ground_logged) {
				LOG("cheats: GROUND ITEMS RELEASED (first)");
				ground_logged = 1;
			}
			i_fall[i] = (int)fall;
			i_rel[i] = 1;
			h = fall;
			released = 1;
		} else if (i_rel[i]) {
			if ((int)h == i_fall[i])
				released = 1; /* the released item is still the one flying (its handler is the falling one) */
			else
				i_rel[i] = 0; /* the slot's item changed: not the released one any more */
		}
		if (!released && !inrange)
			continue;
		m_pulled = 1; /* the magnet pulled this item this frame (a release is a pull) */
		m_pulled_slot[i] = 1;
		if (dy > MAG_VMAX) dy = MAG_VMAX;
		else if (dy < -MAG_VMAX) dy = -MAG_VMAX;
		if (dx > MAG_VMAX) dx = MAG_VMAX;
		else if (dx < -MAG_VMAX) dx = -MAG_VMAX;
		wr16s(b + 0x26, (int16_t)(iy + dy));
		wr16s(b + 0x28, (int16_t)(ix + dx));
		br_wr16(b + 0x2A, 0);
		br_wr16(b + 0x2C, 0);
	}
}

int cheatfx_magnet_pulled(void)
{
	return m_pulled;
}

int cheatfx_magnet_pulled_slot(int i)
{
	return (i >= 0 && i < ITEM_N) ? m_pulled_slot[i] : 0;
}

void cheatfx_after_frame(const CheatFx *c, int chase)
{
	if (!c) return;

	/* test 37 (user): CHAIN DECAY - CHASE! chain timer speed (SLOW=half, FAST=double) */
	if (!chase || c->chain_decay <= 0 || c->chain_decay > 2) {
		cd_have = 0;
		cd_slow_toggle = 0;
		cd_last_mode = 0;
	} else {
		if (c->chain_decay != cd_last_mode) {
			cd_have = 0;
			cd_slow_toggle = 0;
			cd_last_mode = c->chain_decay;
		}
		{
			int now = (int)br_rd16(CS_TIMER);
			if (cd_have && now == cd_last_timer - 1) {
				if (c->chain_decay == 1) { /* SLOW: every second countdown frame, undo it */
					cd_slow_toggle ^= 1;
					if (cd_slow_toggle) {
						now = now + 1;
						br_wr16(CS_TIMER, (uint16_t)now);
					}
				} else { /* FAST: extra -1, but let the game's own subq reach 0 */
					if (now > 1) {
						now = now - 1;
						br_wr16(CS_TIMER, (uint16_t)now);
					}
				}
			}
			cd_last_timer = now;
			cd_have = 1;
		}
	}
	
	/* test 33: magnet diagnostic - detect items that were live last frame and are dead now */
	if (c->magnet && magnet_diag_count < 300) {
		int p1y = world(br_rd16(P1_Y));
		int p1x = world(br_rd16(P1_X));
		/* read m_pulled_slot before do_magnet clears it */
		int pulled_copy[ITEM_N];
		for (int i = 0; i < ITEM_N; i++) pulled_copy[i] = m_pulled_slot[i];
		
		for (int i = 0; i < ITEM_N; i++) {
			if (i_live[i]) {
				uint32_t b = ITEMA + (uint32_t)i * ITEM_SIZE;
				int live_now = (br_rd8(b) & 0x80) != 0;
				if (!live_now) {
					int iy = world((uint16_t)i_y[i]);
					int ix = world((uint16_t)i_x[i]);
					int dy = p1y - iy;
					int dx = p1x - ix;
					if (dy < -0x800 || dy > 0x800 || dx < -0x800 || dx > 0x800) {
						if (magnet_diag_count < 300) {
							LOG("magnet-diag: item gone slot %d h %06X y %d x %d p1y %d p1x %d pulled %d range %d",
								i, i_handler[i], iy, ix, p1y, p1x, pulled_copy[i], c->range);
							magnet_diag_count++;
						}
					}
				}
			}
		}
	}
	
	if (c->fewer || c->bullet_pct != 100) {
		do_bullets(c->fewer, c->bullet_pct);
	} else {
		for (int i = 0; i < BULLET_N; i++) {
			uint32_t b = BULLETS + (uint32_t)i * BULLET_SIZE;
			int live = bullet_live(i);
			b_live[i] = live;
			b_handler[i] = live ? ((uint32_t)br_rd16(b + 2) << 16 | br_rd16(b + 4)) : 0;
			b_x[i] = live ? rd16s(b + 0x2A) : 0;
			b_y[i] = live ? rd16s(b + 0x2C) : 0;
			b_rx[i] = b_ry[i] = 0;
		}
	}

	if (c->fall_pct != 100)
		do_fall_speed(c->fall_pct);
	else {
		for (int i = 0; i < ITEM_N; i++) {
			uint32_t b = ITEMA + (uint32_t)i * ITEM_SIZE;
			int live = (br_rd8(b) & 0x80) != 0;
			i_live[i] = live;
			i_handler[i] = live ? ((uint32_t)br_rd16(b + 2) << 16 | br_rd16(b + 4)) : 0;
			i_y[i] = live ? rd16s(b + 0x26) : 0;
			i_x[i] = live ? rd16s(b + 0x28) : 0;
			i_ry[i] = 0;
		}
	}

	if (c->magnet) {
		m_pulled = 0;
		for (int i = 0; i < ITEM_N; i++) m_pulled_slot[i] = 0;
		do_magnet(c->range);
	}
}

int cheatfx_medal_miss(int penalty)
{
	if (penalty != 3 && penalty != 5)
		return 0;
	uint8_t rung = br_rd8(MEDAL);
	uint8_t step = (rung & 1) ? 0x24 : rung;
	int nv = (int)step - 2 * penalty;
	if (nv < 0) nv = 0;
	br_wr8(MEDAL, (uint8_t)nv);
	LOG("cheats: MEDAL LOST: RUNG %02X -> %02X", rung, (unsigned)nv & 0xFF);
	return 1;
}

uint16_t cheatfx_scale_hw(uint16_t hw, int pct)
{
	if (pct == 100 || pct <= 0) return hw;
	int v = (int)(int16_t)hw * pct / 100;
	if (v == 0) v = (int16_t)hw < 0 ? -1 : 1;
	return (uint16_t)(int16_t)v;
}
