/* batrider360 test 32 B1: BATTLE HISTORY (history.c). See history.h for the record and the gates.
 * Addresses: work/t32/RESEARCH_B.md (rounds 1-5). Board access through board.h only. The boss table is gadgets.c's
 * BOSSES (copied verbatim; gadgets.c is not edited). */
#include "history.h"

#include <stdio.h>
#include <string.h>

#include "board.h"

enum {
	P1 = 0x204062, P2 = 0x2041D4, P_SIZE = 0x172,         /* player structs, side * P_SIZE */
	PL_TEAM = 0x1A, PL_SCORE = 0xF4, PL_BOMBS = 0x112,
	CS_BANK = 0x201026,                                    /* CHASE! banked lives */
	MEDAL = 0x20E459, MEDAL_TOP = 0x24,                   /* the next medal's rung; 0x24 = 18 * 2 = 10000 */
	IN_PLAY = 0x20E6A0,                                    /* test 36 (user): 0xFF while a stage is in play */
	TEAMSZ = 0x20F9FD,                                    /* team size - 1 (fe.c TEAM_LAST, gadgets.c count_lives) */
	ITEMA = 0x207DDA, ITEM_N = 40, ITEM_SIZE = 0x38,      /* item slots, live = bit 7 of byte 0 */
	ENEMIES = 0x20869A, ENEMY_N = 96, ENEMY_SIZE = 114,
	FL_ACTIVE = 0x80, FL_BOMB = 0x10,                     /* the struct's first byte: active (bit 7), bomb on (bit 4) */
};

typedef struct {
	int16_t part;
	uint16_t mask, value;
} HpPart;
typedef struct {
	int16_t part;
	int8_t src;
} TimePart;
typedef struct {
	uint32_t script;
	const char *name;
	HpPart hp[6];
	TimePart time[6];
} Boss;
#define ANY (-2)
#define H(p) { p, 0xF001, 0x8000 }

static const Boss bosses[] = {
	{ 0x0531B4, "CONFRICT", { { 0, 0xF201, 0x8200 }, H(118) }, { { 0, 2 } } },
	{ 0x054E38, "BAZZCOK", { H(0) }, { { 0, 4 }, { 6, 4 }, { 48, 4 }, { 50, 4 }, { 52, 4 }, { 54, 4 } } },
	{ 0x0566E2, "BOREDOM", { H(0) }, { { 0, 5 } } },
	{ 0x0581C8, "DEVIATE", { H(0), H(4), H(6) }, { { 100, 4 } } },
	{ 0x0585B8, "DEVIATE", { { -1 } }, { { 100, 4 } } },
	{ 0x060CC4, "GRUBBY", { H(0), H(2) }, { { 0, 1 } } },
	{ 0x063AB2, "DISCHARGE", { H(0), H(2) }, { { 0, -1 }, { 2, -1 } } },
	{ 0x06563A, "DISCHARGE", { H(0) }, { { 0, 2 } } },
	{ 0x065BFC, "DISCHARGE", { H(2) }, { { 2, 2 } } },
	{ 0x065D5A, "DISCHARGE", { H(2) }, { { 2, 2 } } },
	{ 0x065E82, "DISCHARGE", { H(2) }, { { 2, 2 } } },
	{ 0x075AE2, "AIRPORT", { H(0) }, { { 0, -1 } } },
	{ 0x07B282, "Z.CITY", { H(0), H(2) }, { { 0, -1 }, { 2, -1 } } },
	{ 0x07BB96, "Z.CITY", { H(0) }, { { 0, -1 } } },
	{ 0x07D424, "Z.CITY", { H(0) }, { { 0, -1 } } },
	{ 0x07A37C, "BUILDING", { H(18) }, { { 18, -1 } } },
	{ 0x079B0C, "BUILDING", { H(0) }, { { 0, -1 } } },
	{ 0x0799BE, "BUILDING", { H(28) }, { { 28, -1 } } },
	{ 0x04DE40, "BASHINET", { H(0), H(2) }, { { 2, 2 } } },
	{ 0x0516D0, "BASHImk2", { H(0) }, { { 2, 2 } } },
	{ 0x049960, "BASHI-R", { H(2) }, { { 2, 2 } } },
	{ 0x04C7F4, "GOB-ROBO", { H(0) }, { { 42, 2 } } },
	{ 0x067CAA, "B.HEART", { H(0) }, { { 0, 3 } } },
	{ 0x069456, "B.H.mk2", { H(0) }, { { 0, 3 } } },
	{ 0x06AD02, "G.SQUID", { H(0) }, { { 0, 2 } } },
	{ 0x06AE04, "G.SQUID", { H(116) }, { { 116, 6 } } },
	{ 0x06D604, "TSUMUJI", { H(2), H(10) }, { { ANY, 7 } } },
	{ 0x06E6C2, "HAJATE", { H(0), H(2), H(4), H(6), H(8), H(10) }, { { ANY, 7 } } },
	{ 0x05A348, "ENVY", { H(0) }, { { 0, 2 } } },
	{ 0x05ED6A, "BLUNT", { H(0) }, { { 0, 2 } } },
	{ 0x05C73E, "SOBUT", { H(0) }, { { 0, 2 } } },
};

/* the record, as the counters (the file's layout is the bytes; see hist_pack / hist_unpack) */
static HistCounters rec[HIST_MODES];

static int dirty;
static int cur = HIST_ARCADE;      /* the mode the last hist_vblank named */
static int in_now, elig_now;       /* the last hist_vblank's flags */
static uint8_t out_buf[HIST_MODES][HIST_BYTES];

/* the run's trackers (reset by hist_run_start) */
static int run_live;
static int run_ended;
static struct {
	int played;                    /* the side was in play this run (latched at its first in-play vblank) */
	int bomb_last;                 /* bit 4 of the flags byte at the last vblank */
	unsigned stock_last;           /* the bomb stock at the last vblank */
	uint32_t score_last;           /* the score at the last in-play vblank */
	int team_n;
	uint32_t team[4];              /* the team's rider ids (0..17), latched when the side first played */
	int lives_last;                /* H3: riders flying (+ CHASE! bank) at the last vblank */
	int lives_seen;
} sd[2];
static int x8_on;                            /* test 37 (user): the last hist_vblank said CHASE! && in_run && eligible && run_live */
static int death_pend;                       /* a hit seen; counted when a side's flags go to 0x80/0x81 (2 vblanks) */
static int dead_last[2];
static int death_miss_logged;                /* H3: log the miss warning at most once per run */
static uint8_t item_counted[ITEM_N];       /* an item already counted this life (cleared when the slot is dead) */
static int enemy_seen[ENEMY_N];            /* boss main part seen with HP > 0 (per enemy slot) */
static int enemy_done[ENEMY_N];            /* that boss's HP-to-0 edge counted */
static uint32_t enemy_script[ENEMY_N];
/* H2: the last eligible counted run's riders, for a clear credited on the SCENE edge to 0x33 */
static uint8_t pending_clear_riders[HIST_RIDERS];
static int pending_clear;
static int pending_clear_mode;

static void (*clog)(const char *, ...) = 0;
void hist_set_log(void (*fn)(const char *, ...)) { clog = fn; }
#define LOG(...) do { if (clog) clog(__VA_ARGS__); } while (0)

/* ---- big-endian record ---------------------------------------------------------------------------------------- */
static void put32(uint8_t *p, uint32_t v) { p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v; }
static void put64(uint8_t *p, uint64_t v) { put32(p, (uint32_t)(v >> 32)); put32(p + 4, (uint32_t)v); }
static uint32_t get32(const uint8_t *p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }
static uint64_t get64(const uint8_t *p) { return (uint64_t)get32(p) << 32 | get32(p + 4); }

/* the layout above (offsets as the header says): 16 header + 3 x u64 + 14 u32 (through oneups) + 2 x 18 u32 */
static void pack(int m, uint8_t *o)
{
	const HistCounters *c = &rec[m];
	uint8_t *p = o;
	memset(o, 0, HIST_BYTES);
	put32(p, HIST_MAGIC); put32(p + 4, HIST_VERSION); put32(p + 8, (uint32_t)m); put32(p + 12, 0);
	p = o + 16;
	put64(p, c->runtime); put64(p + 8, c->playtime); put64(p + 16, c->total_score);
	p = o + 40;
	put32(p, c->runs); put32(p + 4, c->clears); put32(p + 8, c->extends); put32(p + 12, c->shots);
	put32(p + 16, c->bombs); put32(p + 20, c->deaths); put32(p + 24, c->bosses); put32(p + 28, c->medals);
	put32(p + 32, c->medals_top); put32(p + 36, c->medals_top_lost);
	put32(p + 40, c->p_small); put32(p + 44, c->p_big); put32(p + 48, c->b_small); put32(p + 52, c->b_big);
	put32(p + 56, c->options); put32(p + 60, c->oneups);
	for (int i = 0; i < HIST_RIDERS; i++) {
		put32(o + 104 + 4 * i, c->chosen[i]);
		put32(o + 176 + 4 * i, c->rider_clears[i]);
	}
	put32(o + 248, c->x8);             /* test 37 (user): v4 */
}

static void unpack(int m, const uint8_t *p)
{
	HistCounters *c = &rec[m];
	memset(c, 0, sizeof *c);
	c->runtime = get64(p + 16); c->playtime = get64(p + 24); c->total_score = get64(p + 32);
	c->runs = get32(p + 40); c->clears = get32(p + 44); c->extends = get32(p + 48); c->shots = get32(p + 52);
	c->bombs = get32(p + 56); c->deaths = get32(p + 60); c->bosses = get32(p + 64); c->medals = get32(p + 68);
	c->medals_top = get32(p + 72); c->medals_top_lost = get32(p + 76);
	c->p_small = get32(p + 80); c->p_big = get32(p + 84); c->b_small = get32(p + 88); c->b_big = get32(p + 92);
	c->options = get32(p + 96); c->oneups = get32(p + 100);
	for (int i = 0; i < HIST_RIDERS; i++) {
		c->chosen[i] = get32(p + 104 + 4 * i);
		c->rider_clears[i] = get32(p + 176 + 4 * i);
	}
}

/* ---- RAM ----------------------------------------------------------------------------------------------------- */
static uint32_t rd32(uint32_t a) { return (uint32_t)br_rd16(a) << 16 | br_rd16(a + 2); }
static uint32_t side_base(int s) { return s ? P2 : P1; }
static int side_active(int s) { return (br_rd8(side_base(s)) & FL_ACTIVE) != 0; }
/* H3: lives = riders flying among the team's first TEAMSZ+1 (at most 4) + CHASE! bank (gadgets.c count_lives rule). */
static int count_lives(int m, int s)
{
	int n = (br_rd8(TEAMSZ) & 0xFF) + 1, fly = 0;
	if (n > 4)
		n = 4;
	for (int i = 0; i < n; i++) {
		const uint16_t w = br_rd16(side_base(s) + PL_TEAM + 2 * i);
		if (w != 0xFFFF && !(w & 1))
			fly++;
	}
	if (m == HIST_CHASE && s == 0)
		fly += (int)br_rd16(CS_BANK);
	return fly;
}

/* the item slot's index from its address (0..39), -1 when not an item */
static int item_index(uint32_t item)
{
	if (item < ITEMA || item >= ITEMA + ITEM_N * ITEM_SIZE)
		return -1;
	return (int)((item - ITEMA) / ITEM_SIZE);
}

static void add32(uint32_t *f) { ++*f; dirty = 1; }

/* ---- the teams ----------------------------------------------------------------------------------------------- */
static void latch_team_words(int s, const uint16_t words[4])
{
	const int n = (br_rd8(TEAMSZ) & 0xFF) + 1;
	sd[s].team_n = 0;
	for (int i = 0; i < n && i < 4; i++) {
		const uint16_t w = words[i];
		if (w == 0xFFFF)
			continue;
		const uint32_t id = ((uint32_t)w >> 4) & 31u;
		if (id < HIST_RIDERS)
			sd[s].team[sd[s].team_n++] = id;
	}
}

static void latch_team(int s)
{
	uint16_t words[4];
	for (int i = 0; i < 4; i++)
		words[i] = br_rd16(side_base(s) + PL_TEAM + 2 * i);
	latch_team_words(s, words);
}

void hist_team_chosen(int side, const uint16_t team[4])
{
	if (side < 0 || side > 1 || !team)
		return;
	latch_team_words(side, team);
	sd[side].lives_seen = 0; /* FIX_H1: relatch lives so the jump to the real team is not counted as extends */
	/* don't force played=1: only mark played if the side is/was actually in play. The vblank latches played from
	 * active state; we just update the team ids. */
	if (sd[side].team_n > 0 && (sd[side].played || side_active(side)))
		sd[side].played = 1;
	LOG("history: team chosen side %d: %u %u %u %u\n", side,
		sd[side].team_n > 0 ? (unsigned)sd[side].team[0] : 0xFFFFFFFFu,
		sd[side].team_n > 1 ? (unsigned)sd[side].team[1] : 0xFFFFFFFFu,
		sd[side].team_n > 2 ? (unsigned)sd[side].team[2] : 0xFFFFFFFFu,
		sd[side].team_n > 3 ? (unsigned)sd[side].team[3] : 0xFFFFFFFFu);
}

/* ---- run start / end ------------------------------------------------------------------------------------------ */
static void run_begin(void)
{
	memset(sd, 0, sizeof sd);
	memset(item_counted, 0, sizeof item_counted);
	memset(enemy_seen, 0, sizeof enemy_seen);
	memset(enemy_done, 0, sizeof enemy_done);
	memset(pending_clear_riders, 0, sizeof pending_clear_riders);
	pending_clear = 0;
	death_pend = 0;
	dead_last[0] = dead_last[1] = 0;
	death_miss_logged = 0;
	run_live = 1;
	run_ended = 0;
	for (int s = 0; s < 2; s++) {
		sd[s].bomb_last = (br_rd8(side_base(s)) & FL_BOMB) != 0;
		sd[s].stock_last = br_rd8(side_base(s) + PL_BOMBS);
	}
}

void hist_run_start(void)
{
	run_begin();
	LOG("history: run start (%s)\n", cur == HIST_CHASE ? "CHASE!" : "ARCADE");
}

void hist_state_loaded(void)
{
	/* relatch the edges so a load's RAM change is not counted; the run's eligibility drops at the caller */
	for (int s = 0; s < 2; s++) {
		sd[s].bomb_last = (br_rd8(side_base(s)) & FL_BOMB) != 0;
		sd[s].stock_last = br_rd8(side_base(s) + PL_BOMBS);
		sd[s].lives_seen = 0;      /* H3: relatch lives so a load does not count as gains */
	}
	memset(item_counted, 0, sizeof item_counted);
	x8_on = 0;                     /* test 37 (user): no x8 kill counts until the next hist_vblank says so */
	LOG("history: state loaded, edges relatched\n");
}

void hist_continue(void)
{
	/* FIX_H1: a continue restores riders; relatch so the refill is not counted as extends */
	for (int s = 0; s < 2; s++)
		sd[s].lives_seen = 0;
}

void hist_run_end(int eligible)
{
	HistCounters *c = &rec[cur];
	if (!run_live || run_ended)
		return;
	run_ended = 1;
	run_live = 0;
	pending_clear = 0;
	memset(pending_clear_riders, 0, sizeof pending_clear_riders);
	if (!eligible) {
		LOG("history: run end, not eligible (not counted)\n");
		return;
	}
	c->runs++;
	dirty = 1;
	{
		uint8_t seen[HIST_RIDERS];
		memset(seen, 0, sizeof seen);
		for (int s = 0; s < 2; s++) {
			if (!sd[s].played)
				continue;
			c->total_score += sd[s].score_last;
			for (int i = 0; i < sd[s].team_n; i++) {
				const uint32_t id = sd[s].team[i];
				if (id < HIST_RIDERS && !seen[id]) {
					seen[id] = 1;
					c->chosen[id]++;
				}
			}
		}
		memcpy(pending_clear_riders, seen, sizeof seen);
		pending_clear = 1;
		pending_clear_mode = cur;
	}
	LOG("history: run end: runs %u clears %u score %llu\n", (unsigned)c->runs, (unsigned)c->clears,
		(unsigned long long)c->total_score);
}

void hist_ending_reached(void)
{
	if (!pending_clear)
		return;
	{
		HistCounters *c = &rec[pending_clear_mode];
		c->clears++;
		for (int i = 0; i < HIST_RIDERS; i++)
			if (pending_clear_riders[i])
				c->rider_clears[i]++;
		dirty = 1;
		LOG("history: ending reached: clears %u\n", (unsigned)c->clears);
	}
	pending_clear = 0;
	memset(pending_clear_riders, 0, sizeof pending_clear_riders);
}

/* test 37 (user): CHASE! kills at x8. The CHASE! program's chase_kill counted path (fe.c's hook at 0x1649A6) calls
 * this once per counted kill whose multiplier (D1.w) is 8. Deduped kills, rest kills and boss hits never reach that
 * hook. Counted only when the last hist_vblank said CHASE! && in_run && eligible && run_live (x8_on). The gate is
 * dropped at a state load, so a load's frame never counts. */
void hist_x8_kill(void)
{
	HistCounters *c = &rec[HIST_CHASE];
	if (!x8_on)
		return;
	c->x8++;
	dirty = 1;
	LOG("history: CHASE! x8 kill: X8 KILLS %u (+1)\n", (unsigned)c->x8);
}

/* ---- the per-vblank detectors ---------------------------------------------------------------------------------- */
/* boss main part (hp[0]) with HP > 0 seen, then HP 0 with the part still matched: one boss destroyed. Escapes
 * (timeout, leaving) do not drive HP to 0 (checked in the harness when a boss is reached). */
static void detect_bosses(HistCounters *c)
{
	for (int i = 0; i < ENEMY_N; i++) {
		const uint32_t e = ENEMIES + (uint32_t)i * ENEMY_SIZE;
		const uint32_t script = rd32(e + 2);
		const Boss *b = NULL;
		for (unsigned k = 0; k < sizeof bosses / sizeof bosses[0]; k++)
			if (bosses[k].script == script) {
				b = &bosses[k];
				break;
			}
		if (!b || !b->hp[0].mask) {
			enemy_seen[i] = 0;
			enemy_done[i] = 0;
			continue;
		}
		if (script != enemy_script[i]) {
			enemy_script[i] = script;
			enemy_seen[i] = 0;
			enemy_done[i] = 0;
		}
		const int status = br_rd16(e);
		const int part = br_rd16(e + 32), hp = br_rd16(e + 80);
		const int matched = part == b->hp[0].part && (status & b->hp[0].mask) == b->hp[0].value;
		if (matched && hp > 0)
			enemy_seen[i] = 1;
		else if (matched && hp == 0 && enemy_seen[i] && !enemy_done[i]) {
			enemy_done[i] = 1;
			enemy_seen[i] = 0;
			add32(&c->bosses);
			LOG("history: boss %s destroyed (enemy %d)\n", b->name, i);
		}
	}
}

void hist_vblank(int in_run, int eligible, int mode)
{
	HistCounters *c = &rec[mode];
	cur = mode;
	in_now = in_run != 0;
	elig_now = eligible != 0;
	c->runtime++;
	dirty = 1;
	x8_on = (mode == HIST_CHASE && in_run && eligible && run_live) != 0;  /* test 37 (user): before the early returns */
	if (!in_run)           /* run_live stays set: the game-over edge comes here, hist_run_end is the run's end */
		return;
	if (!run_live && !run_ended)
		run_begin();           /* fallback: a run started without hist_run_start (should not happen in normal play) */
	if (!run_live)
		return;                /* H2: a run ended (ending/staff roll) - no playtime/counters until hist_run_start() */
	c->playtime++;
	const int count = eligible != 0;
	int death_seen = 0;

	for (int s = 0; s < 2; s++) {
		const uint32_t base = side_base(s);
		const int active = side_active(s);
		/* a rider lost: the struct's flags go to 0x80 or 0x81 (RESEARCH_B round 4-5; the hit alone is not enough) */
		const unsigned fl = br_rd8(base);
		const int dead = fl == 0x80 || fl == 0x81;
		if (count && death_pend && dead && !dead_last[s])
			death_seen = 1;
		dead_last[s] = dead;
		if (!active)
			continue;
		if (!sd[s].played) {
			sd[s].played = 1;
			latch_team(s);
		}
		sd[s].score_last = rd32(base + PL_SCORE);
		/* bombs: rising edge of bit 4 with the stock down by one in the same frame (RESEARCH_B sect. 3) */
		const int bomb = (br_rd8(base) & FL_BOMB) != 0;
		const unsigned stock = br_rd8(base + PL_BOMBS);
		if (count && bomb && !sd[s].bomb_last && stock + 1 == sd[s].stock_last)
			add32(&c->bombs);
		sd[s].bomb_last = bomb;
		sd[s].stock_last = stock;
		/* test 36 (user): phantom extends: SELECT TEAM writes team words (lives 0->1->2) before "fe: team";
		 * while not in play, relatch and count nothing. Every life gained while in play adds to extends. */
		if (br_rd8(IN_PLAY) != 0xFF) {
			sd[s].lives_seen = 0;
		} else {
			const int lives = count_lives(mode, s);
			if (!sd[s].lives_seen) {
				sd[s].lives_last = lives;
				sd[s].lives_seen = 1;
			} else if (lives > sd[s].lives_last) {
				const int gained = lives - sd[s].lives_last;
				if (count) {
					LOG("history: extend side %d: lives %d -> %d\n", s, sd[s].lives_last, lives);
					for (int g = 0; g < gained; g++)
						add32(&c->extends);
				}
				sd[s].lives_last = lives;
			} else {
				sd[s].lives_last = lives;
			}
		}
	}
	if (death_pend) {
		if (death_seen) {
			if (count)
				add32(&c->deaths);
			death_pend = 0;
		} else if (--death_pend == 0) {
			if (!death_miss_logged) {
				LOG("history: hit without a rider lost (flags not 0x80/0x81): not counted\n");
				death_miss_logged = 1;
			}
		}
	}
	if (count)
		detect_bosses(c);
	/* items: an item counted stays counted while its slot is live; a dead slot is cleared */
	for (int i = 0; i < ITEM_N; i++)
		if (!(br_rd8(ITEMA + (uint32_t)i * ITEM_SIZE) & 0x80))
			item_counted[i] = 0;
}

/* ---- events from the routines' entries -------------------------------------------------------------------------- */
static int event_ok(int s)
{
	if (!(in_now && elig_now && run_live))
		return 0;
	if (s < 0)                    /* a shared routine (the medal miss): any side in play */
		return side_active(0) || side_active(1);
	return s < 2 && side_active(s);
}

static int first_for_item(uint32_t item)
{
	const int i = item_index(item);
	if (i < 0)
		return 1;                     /* no item (the caller's slot not known): count */
	if (item_counted[i])
		return 0;
	item_counted[i] = 1;
	return 1;
}

void hist_pickup(int kind, int side, uint32_t item)
{
	HistCounters *c = &rec[cur];
	uint32_t *counted = 0;
	const char *name = 0;
	if (!event_ok(side))
		return;
	switch (kind) {
	case HIST_SMALL_P: counted = &c->p_small; name = "small P"; break;
	case HIST_SMALL_B: add32(&c->b_small); break;
	case HIST_BIG_P: counted = &c->p_big; name = "big P"; break;
	case HIST_BIG_B: add32(&c->b_big); break;
	case HIST_OPTION: add32(&c->options); break;
	case HIST_SPECIAL_EXTEND: counted = &c->oneups; name = "special extend"; break; /* test 36 (user) */
	case HIST_MEDAL: {
		/* read before the routine writes MEDAL: the medal picked at the top rung is the 10000 one */
		const int top = br_rd8(MEDAL) == MEDAL_TOP;
		add32(&c->medals);
		if (top)
			add32(&c->medals_top);
		break;
	}
	default:
		return;
	}
	if (counted) { /* test 36 (user) */
		add32(counted);
		LOG("history: pickup %s side %d item %06X: %u\n", name, side, (unsigned)item, (unsigned)*counted);
	}
}

/* test 36 (user): shots fired in a volley. */
void hist_shot(int side, unsigned n)
{
	HistCounters *c = &rec[cur];
	if (!event_ok(side) || n == 0 || n > 64)
		return;
	c->shots += n;
	dirty = 1;
}

void hist_medal_lost(int side, uint32_t item)
{
	HistCounters *c = &rec[cur];
	if (!event_ok(side))
		return;
	if (br_rd8(MEDAL) == MEDAL_TOP)
		add32(&c->medals_top_lost);
}

void hist_death(int side)
{
	(void)side;                  /* the side is read from the flags at the next vblank */
	if (event_ok(-1))
		death_pend = 2;
}

/* ---- file / init / clear -------------------------------------------------------------------------------------- */
void hist_init(int mode, const uint8_t *bytes, size_t len)
{
	uint32_t ver;
	size_t need;
	if (mode < 0 || mode >= HIST_MODES)
		return;
	memset(&rec[mode], 0, sizeof rec[mode]);
	/* test 37 (user): v4 is 252 bytes; v1..v3 files (248 bytes) load with x8 = 0 */
	ver = (bytes && len >= HIST_BYTES_V3) ? get32(bytes + 4) : 0;
	need = (ver == HIST_VERSION) ? HIST_BYTES : HIST_BYTES_V3;
	if (!bytes || len < need || get32(bytes) != HIST_MAGIC || ver < 1 || ver > HIST_VERSION ||
	    get32(bytes + 8) != (uint32_t)mode) {
		LOG("history: %s: no usable file (zeros)\n", mode == HIST_CHASE ? "CHASE!" : "ARCADE");
	} else {
		unpack(mode, bytes);
		if (ver == HIST_VERSION)
			rec[mode].x8 = get32(bytes + 248); /* test 37 (user): v4 field; older files keep 0 */
		if (ver == 1 || ver == 2) {
			/* test 36 (user): v1/v2 extends, oneups, shots rules were wrong */
			rec[mode].extends = 0;
			rec[mode].oneups = 0;
			rec[mode].shots = 0;
			LOG("history: %s: v%u upgraded (extends/special extends/shots zeroed)\n",
				mode == HIST_CHASE ? "CHASE!" : "ARCADE", (unsigned)ver);
		}
		LOG("history: %s loaded: runs %u\n", mode == HIST_CHASE ? "CHASE!" : "ARCADE", (unsigned)rec[mode].runs);
	}
	dirty = 0;
}

int hist_get(int mode, const uint8_t **bytes, size_t *len)
{
	if (mode < 0 || mode >= HIST_MODES)
		return 0;
	pack(mode, out_buf[mode]);
	dirty = 0;
	if (bytes)
		*bytes = out_buf[mode];
	if (len)
		*len = HIST_BYTES;
	return 1;
}

void hist_clear(int mode)
{
	if (mode < 0 || mode >= HIST_MODES)
		return;
	memset(&rec[mode], 0, sizeof rec[mode]);
	dirty = 1;
	LOG("history: %s cleared\n", mode == HIST_CHASE ? "CHASE!" : "ARCADE");
}

int hist_dirty(void) { return dirty; }

void hist_counters(int mode, HistCounters *out)
{
	if (mode >= 0 && mode < HIST_MODES && out)
		*out = rec[mode];
}

/* ---- pages ---------------------------------------------------------------------------------------------------- */
static void fmt_num(uint64_t v, char *out, size_t n)
{
	char d[24], t[32];
	int nd = 0, k = 0;
	do {
		d[nd++] = (char)('0' + v % 10);
		v /= 10;
	} while (v);
	for (int i = nd - 1; i >= 0; i--) {
		t[k++] = d[i];
		if (i > 0 && i % 3 == 0)
			t[k++] = ',';
	}
	t[k] = 0;
	snprintf(out, n, "%s", t);
}

static void fmt_hms(uint64_t vbl, char *out, size_t n)
{
	const uint64_t s = vbl / 60;
	snprintf(out, n, "%u:%02u:%02u", (unsigned)(s / 3600), (unsigned)((s / 60) % 60), (unsigned)(s % 60));
}

static void set_row(char lab[][24], char val[][32], int i, const char *l, const char *v, int max)
{
	if (i < max) {
		snprintf(lab[i], 24, "%s", l);
		snprintf(val[i], 32, "%s", v);
	}
}

int hist_page_rows(int mode, int page, char lab[][24], char val[][32], int max)
{
	const HistCounters *c;
	char v[32];
	int n = 0;
	if (mode < 0 || mode >= HIST_MODES)
		return 0;
	c = &rec[mode];
	if (page == 1) {
		fmt_hms(c->runtime, v, sizeof v); set_row(lab, val, n++, "GAME RUNTIME", v, max);
		fmt_hms(c->playtime, v, sizeof v); set_row(lab, val, n++, "PLAY TIME", v, max);
		fmt_num(c->runs, v, sizeof v); set_row(lab, val, n++, "RUNS", v, max);
		fmt_num(c->clears, v, sizeof v); set_row(lab, val, n++, "CLEARS", v, max);
		fmt_num(c->total_score, v, sizeof v); set_row(lab, val, n++, "TOTAL SCORE", v, max);
		fmt_num(c->extends, v, sizeof v);
		set_row(lab, val, n++, "EXTENDS", v, max);
		fmt_num(c->shots, v, sizeof v); /* test 36 (user) */
		set_row(lab, val, n++, "SHOTS FIRED", v, max);
		fmt_num(c->bombs, v, sizeof v); set_row(lab, val, n++, "BOMBS USED", v, max);
		fmt_num(c->deaths, v, sizeof v); set_row(lab, val, n++, "DEATHS", v, max);
		fmt_num(c->bosses, v, sizeof v); set_row(lab, val, n++, "BOSSES DESTROYED", v, max);
		return n < max ? n : max;
	}
	if (page == 2) {
		fmt_num(c->medals, v, sizeof v); set_row(lab, val, n++, "MEDALS", v, max);
		fmt_num(c->medals_top, v, sizeof v); set_row(lab, val, n++, "10000 MEDALS", v, max);
		fmt_num(c->medals_top_lost, v, sizeof v); set_row(lab, val, n++, "10000 MEDALS MISSED", v, max);
		fmt_num(c->p_small, v, sizeof v); /* test 36 (user) */
		set_row(lab, val, n++, "SHOT POWER SMALL", v, max);
		fmt_num(c->p_big, v, sizeof v); set_row(lab, val, n++, "SHOT POWER LARGE", v, max);
		fmt_num(c->b_small, v, sizeof v); set_row(lab, val, n++, "BOMBS SMALL", v, max);
		fmt_num(c->b_big, v, sizeof v); set_row(lab, val, n++, "FULL BOMBS", v, max);
		fmt_num(c->options, v, sizeof v); set_row(lab, val, n++, "OPTIONS", v, max);
		fmt_num(c->oneups, v, sizeof v);
		set_row(lab, val, n++, "SPECIAL EXTENDS", v, max);
		if (mode == HIST_CHASE) { /* test 37 (user): CHASE! only */
			fmt_num(c->x8, v, sizeof v);
			set_row(lab, val, n++, "X8 KILLS", v, max);
		}
		return n < max ? n : max;
	}
	return 0;
}

int hist_rider(int mode, int id, uint32_t *chosen, uint32_t *clears)
{
	if (mode < 0 || mode >= HIST_MODES || id < 0 || id >= HIST_RIDERS)
		return 0;
	if (chosen)
		*chosen = rec[mode].chosen[id];
	if (clears)
		*clears = rec[mode].rider_clears[id];
	return 1;
}
