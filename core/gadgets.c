/* batrider360: GADGETS' numbers, from the 68000's RAM once a board frame.
 * Baffo's part is a port of the Lua in ref/gadgets_baffo04/0.4/default.lay (Olifante & DUBS, rank start by Miquel),
 * value for value, including its quirks (noted where they matter). The rest was found for the 360:
 * - WEAPON: the player struct's +0x104..+0x118, read off the item pickups (0x2FC64 small P: +0x111 counts to the
 *   table 2/3/4 at 0x2FCDE, then +0x110 steps up to 3, or straight to 3 with SPECIAL POWER UP 0x20E463; 0x2FD24
 *   small B: +0x113 gauge to 40 = one more bomb +0x112, at most 4; 0x2FEC8 option: +0x104 to 2, SPECIAL OPTION
 *   0x20E464; +0x118 = options spawned (0x6718/0x6762)), the respawn reset 0xE62.., and the SPECIAL course's FULL
 *   POWER UP (0xD42: +0x110 = 3, +0x104 = 2). Checked in the PC harness against the bombs on the screen.
 * - STATUS: stage number 0x20E6A9 and map 0x20E6AA (the HUD's stage name is the ROM table at 0x11C0C indexed by
 *   it; checked on the screen: 1 M.CITY, 2 AIRPORT, 3 SKY HIGH, 4 S.SYSTEM); the stage order 0x20F9E0 holds the
 *   maps of stages 2..4 minus one. The game keeps no stage clock, so the time is counted here.
 * No allocation; all state is static (one board). */
#include "gadgets.h"

#include <string.h>

#include "stio.h"

/* ---- RAM ---- */
enum {
	P1 = 0x204062, P2 = 0x2041D4,      /* player structs, 0x172 bytes */
	PL_PILOT = 0x12, PL_TEAM = 0x1A, PL_FORM = 0x22, PL_SCORE = 0xF4, PL_EXTEND = 0xF8, PL_OPTLV = 0x104, PL_RATE = 0x10C,
	PL_SHOTLV = 0x110, PL_SHOTP = 0x111, PL_BOMBS = 0x112, PL_BGAUGE = 0x113, PL_BAMOUNT = 0x114, /* test 36 (user): bomb amount stored at launch */ PL_INVT = 0x115, /* test 39 (user): invincibility frames left, -1 a game frame (harness, test 39 B) */ PL_CHARGE = 0x117, PL_OPTS = 0x118,
	IN_P1 = 0x203456, IN_P2 = 0x203457, IN_SYS = 0x203459,
	CLOCK_1024 = 0x2034DA,             /* test 34 (user): +1024 per frame */
	NEXT_DROP = 0x20E457, MEDAL = 0x20E459, DROP_P = 0x20E45A, DROP_B = 0x20E45B, DROP_M = 0x20E45C,
	DROP_BIGP = 0x20E45D, DROP_BIGB = 0x20E45E, DROP_OPT = 0x20E45F, DROP_1UP = 0x20E460,
	SP_POWER = 0x20E463, SP_OPTION = 0x20E464,
	DEMO = 0x20E69D, COURSE = 0x20E6A6, STAGE_NO = 0x20E6A9, SCENE = 0x20E6AA,
	COND_GSQUID = 0x20E6B2, COND_BASHIR, COND_BASHIMK2, COND_GOBROBO, COND_BASHI, COND_BHEART,
	BHEART_DEADLINE = 0x20E9B4,        /* test 34 (user): 0xFFFFFFFF = none */
	GLOBAL_TIMEOUT = 0x20E9B8,
	RANK = 0x20F9D0, RANK_START = 0x20F9D8, STAGE_ORDER = 0x20F9E0, TEAMSZ = 0x20F9FD, VBLANKS = 0x20FD46,
	GAME_FRAMES = 0x20342D,            /* test 36 (user): +1 each game frame, wraps */
	ENEMIES = 0x20869A, ENEMY_N = 96, ENEMY_SIZE = 114,
	BULLETS = 0x20B15A, BULLET_N = 96, BULLET_SIZE = 64,
	CS = 0x201000,                     /* CHASE!'s state */
	CS_STATE = CS + 0x000, CS_CHAIN = CS + 0x004, CS_MAXCHAIN = CS + 0x008, CS_TIMER = CS + 0x00C,
	CS_FWD = CS + 0x012, CS_REST = CS + 0x014, CS_PAUSE = CS + 0x016, CS_MSG = CS + 0x01E, CS_MSGT = CS + 0x020,
	CS_NEXTEXT = CS + 0x022, CS_BANK = CS + 0x026,
};
/* CHASE!'s rules (chase.s .equ) */
enum { TIMER_MAX = 90, WARN = 45, CHAIN_CAP = 112, MULT_STEP = 16, CASH_MIN = 4, CASH_REST = 300 };

static const uint8_t *R;
static int rd8(uint32_t a) { return R[a - 0x200000]; }
static int rd16(uint32_t a) { return R[a - 0x200000] << 8 | R[a - 0x200000 + 1]; }
static uint32_t rd32(uint32_t a) { return (uint32_t)rd16(a) << 16 | (uint32_t)rd16(a + 2); }

/* ---- tables ---- */
const int gad_drop_caps[GAD_DROPS] = { 0, 3, 3, 3, 5, 3, 3 };   /* default.lay's colour callbacks */
static const uint32_t drop_addr[GAD_DROPS] = { DROP_M, DROP_P, DROP_BIGP, DROP_OPT, DROP_B, DROP_BIGB, DROP_1UP };

/* default.lay's drop_viewer states 1..25 = the order counter + 1 (mod 25): medal, P, medal, P, option, five times
 * round, the 25th a big P (the manual: "the last of them a large power-up"). */
static int drop_item(int k)
{
	k %= 25;
	if (k == 24)
		return GAD_ITEM_BIG_POWERUP;
	if (k % 5 == 4)
		return GAD_ITEM_OPTION;
	return (k & 1) ? GAD_ITEM_POWERUP : GAD_ITEM_MEDAL;
}

static const int medal_values[19] = { 100, 200, 300, 400, 500, 600, 700, 800, 900, 1000,
	2000, 3000, 4000, 5000, 6000, 7000, 8000, 9000, 10000 };

/* test 41 (user): measured per amount in the PC harness (work/t41/a/REPORT_41A.md), anchored to the hardware
 * full-bomb lengths. rider 0 (orb): 43 + 4*amount (40 -> 203; test 42 (user): hardware video, the orb ends 25 frames before 68+4a); rider 14 (giant): 37 + 4*amount (40 -> 197);
 * rider 16 (skull): (70 + 7*amount) / 2, integer division (40 -> 175). a <= 0 -> 0; a clamped to 40.
 * test 43 (user): hardware video, effects that stay after bit 4: rider 2 bird 55+5a, rider 9 spheres 94+a/2,
 * rider 11 bubbles 75+3a, rider 12 flames 61+4a, rider 13 disc 37+4a. */
static int summon_frames_of(int r, int a) /* test 41 (user) */
{
	if (a <= 0)
		return 0;
	if (a > 40)
		a = 40;
	switch (r) {
	case 0:  return 43 + 4 * a; /* test 42 (user) */
	case 2:  return 55 + 5 * a;  /* test 43 (user) */
	case 9:  return 94 + a / 2;  /* test 43 (user) */
	case 11: return 75 + 3 * a;  /* test 43 (user) */
	case 12: return 61 + 4 * a;  /* test 43 (user) */
	case 13: return 37 + 4 * a;  /* test 43 (user) */
	case 14: return 37 + 4 * a;
	case 16: return (70 + 7 * a) / 2;
	default: return 0;
	}
}

/* test 36 (user): bomb length in game frames, a pure function of rider and launch amount */
static int bomb_frames_of(int r, int a)
{
	if (r < 0 || r > 17 || a <= 0)
		return 0;
	if (a > 40)
		a = 40;
	switch (r) {
	case 0:  return 27;
	case 1:  return a <= 7 ? 24 + 8 * a : 52 + 4 * a;
	case 2:  return 27;
	case 3:  return 35 + 6 * a;
	case 4:  return 42 + 3 * a;
	case 5:  return 36 + 3 * a;
	case 6:  return 37 + 4 * a;
	case 7:  return 68 + 14 * (a / 4);
	case 8:  return 21 + 4 * ((a + 1) / 2);
	case 9:  return 33;
	case 10: return 29 + 4 * a;
	case 11: return 30 + 3 * a;
	case 12: return 41 + 4 * a;
	case 13: return 26;
	case 14: return 45;
	case 15: return 11 + 9 * ((a - 1) / 4);
	case 16: return 15;
	case 17: return a <= 8 ? 33 + 16 * a : 129 + 5 * a;
	default: return 0;
	}
}

/* test 40 (user): diagnostic log when a bomb ends.
 * B held = game frames the B button (bit 0x20 of p->in) stayed down from the press
 * (stop counting at the first release). */
static void gadgets_bomb_log(int pl, int rider, int amount, int bit4_frames, int b_held_frames, int counted_frames, int total_frames)
{
	if (gad_logf)
		gad_logf("gadgets: bomb P%d rider %d amount %d bit4 %d frames, B held %d frames, counted %d (total %d)",
			pl + 1, rider, amount, bit4_frames, b_held_frames, counted_frames, total_frames);
}

/* Baffo's checkbox order */
const char *const gad_cond_names[GAD_CONDS] = {
	"BASHINET", "BASHI mk2", "BASHI-R", "GOB-ROBO", "B.HEART", "B.HEART mk2", "G.SQUID", "TSUMUJI", "HAYATE",
	"ENVY", "BLUNT", "SOBUT",
};

/* the HUD's names (ROM 0x11C0C, spaces trimmed; HIGH-WAY written as the stage list's HIGH WAY), by map */
const char *gad_scene_name(int s)
{
	static const char *const n[38] = {
		"", "M.CITY", "AIRPORT", "SKY HIGH", "S.SYSTEM", "HIGH WAY", "Z.CITY", "BUILDING",
		"BASHI mk2", "BASHI-R", "B.H.mk2", "G.SQUID", "", "", "", "", "", "", "", "", "", "", "", "",
		"CONFRICT", "BAZZCOK", "BOREDOM", "DEVIATE", "ENVY", "SOBUT", "BLUNT", "GRUBBY", "DISCHARGE",
		"BASHINET", "GOB-ROBO", "B.HEART", "TSUMUJI", "HAYATE",
	};
	return (s >= 0 && s < 38) ? n[s] : "";
}

/* default.lay's SHIP_ORIGINS / POWERS / SHOTS by rider id */
static const uint8_t ship_origin[18] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 2 };
static const uint8_t ship_power[18] = { 0, 2, 3, 3, 0, 3, 2, 1, 1, 0, 1, 0, 1, 1, 0, 2, 0, 2 };
static const uint8_t ship_shot[18] = { 1, 2, 0, 1, 0, 2, 0, 2, 1, 3, 3, 3, 3, 0, 1, 1, 2, 0 };

/* Baffo's BOSSES: per enemy script (enemy +2, u32), the parts whose HP is shown (status & mask == value) and the
 * parts whose timer is shown, with the timer's source (TIMEOUT_LOGICS 1..7, -1 the global 0x20E9B8). Part '*' =
 * any part (TSUMUJI, HAYATE). */
enum { ANY = -2 };
typedef struct { int16_t part; uint16_t mask, value; } HpPart;
typedef struct { int16_t part; int8_t src; } TimePart;
typedef struct {
	uint32_t script;
	const char *name;
	HpPart hp[6];
	TimePart time[6];
} Boss;
#define H(p) { p, 0xF001, 0x8000 }
static const Boss bosses[] = {
	{ 0x0531B4, "CONFRICT", { { 0, 0xF201, 0x8200 }, H(118) }, { { 0, 2 } } },
	/* test 33 (T): only the main part's clock (+0x4A, runs to 0 and the boss leaves: no-fire run, 11580 frames). The pods
	 * 48..54 have their own clocks that stop when they go dying (8F00), and the last slot wins, so they froze the timer */
	{ 0x054E38, "BAZZCOK", { H(0) }, { { 0, 4 } } },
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
	{ 0x0516D0, "BASHImk2", { H(0) }, { { 0, 0 } } },
	{ 0x051128, "BASHImk2", { { -1 } }, { { 2, 2 } } }, /* test 34 (user): script 0x051128 part 2 */
	{ 0x049960, "BASHI-R", { H(2) }, { { 2, 2 } } },
	/* test 33 (T): GOB-ROBO's clock is part 42 of its own enemy 0x04C23C (f46 counts down ~1 per frame, log gob_orig);
	 * the main part 0 (0x04C7F4) has none */
	{ 0x04C7F4, "GOB-ROBO", { H(0) }, { { 0, 0 } } },
	{ 0x04C23C, "GOB-ROBO", { { -1 } }, { { 42, 2 } } },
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
#undef H
/* Unused slots are zero ({0, 0, 0} for hp, {0, 0} for time): a zero mask / zero source marks the end. DEVIATE
 * 0x0585B8 has no HP parts: its {-1} has mask 0 and ends the list at once. */

/* TIMEOUT_LOGICS of default.lay */
static int32_t timeout(uint32_t e, int src)
{
	switch (src) {
	case 1: return (int32_t)rd32(e + 66);
	case 2: return (int32_t)rd32(e + 70);
	case 3: { /* test 34 (user): B.HEART/B.H.mk2 2 phases + deadline phase 3 */
		const uint16_t phase = (uint16_t)rd16(e + 70);
		const int w48 = rd16(e + 72);
		const uint32_t deadline = rd32(BHEART_DEADLINE);
		const uint32_t clock = rd32(CLOCK_1024);
		const int32_t left = deadline == 0xFFFFFFFFu ? -1 :
			deadline > clock ? (int32_t)((deadline - clock) / 1024) : 0;
		if (phase >= 4)
			return left;
		{
			int v = 0x960 - w48;
			if (v < 0) v = 0;
			if (left >= 0 && left < v) v = left;
			return v;
		}
	}
	case 4: return rd16(e + 74);
	case 5: return rd16(e + 104);
	case 6: return rd16(e + 70);
	case 7: {                              /* test 22 (user): TSUMUJI / HAJATE's byte +0x60 is NOT a clock: it is the attack-cycle
		                                * count, +1 per attack (68000 06D8C4, 06E7FE); the boss leaves when it reaches 15 (06D8BA,
		                                * 06EB68). So this counts DOWN: the digits show attacks left (15 .. 0), not seconds */
		const int v = 15 - rd8(e + 96);
		return v < 0 ? 0 : v * 60;
	}
	default: return rd16(GLOBAL_TIMEOUT);
	}
}

/* Composers of tunes 0x00..0x19 (MUSIC TEST's numbers; the titles are the sound ROM's own). The game credits Namiki,
 * Koyano and Sakimoto; the split per tune is the VGMRips pack's GD3 tags (after Santaruru = Namiki's MDX set), the
 * guest bosses' tunes are Mahou Daisakusen's (Motoyama) and Shippu Mahou Daisakusen's (Iwata), arranged by Namiki. */
static const char *const music_by[0x1A] = {
	"", "H.Sakimoto", "M.Namiki", "M.Namiki", "M.Namiki", "M.Namiki", "M.Namiki", "M.Namiki",
	"K.Koyano/H.Sakimoto", "K.Koyano/H.Sakimoto", "M.Namiki", "M.Namiki", "K.Koyano/H.Sakimoto",
	"A.Motoyama/M.Namiki", "M.Iwata/M.Namiki", "M.Namiki", "K.Koyano/H.Sakimoto", "M.Namiki", "M.Namiki",
	"M.Namiki", "M.Namiki", "M.Namiki", "M.Namiki", "M.Namiki", "M.Namiki", "H.Sakimoto",
};

void gadgets_music(GadgetState *g, int tune, const char *title)
{
	g->music = tune >= 0 && tune < 0x1A && title && *title ? tune : -1;
	g->music_title[0] = 0;
	g->music_by = "";
	if (g->music < 0)
		return;
	strncpy(g->music_title, title, sizeof g->music_title - 1);
	g->music_title[sizeof g->music_title - 1] = 0;
	g->music_by = music_by[tune];
}

/* ---- history ---- */
static struct {
	int last_in[2], current;
	int was_in_credit;
	int cur_row;
	uint32_t last_score[2];
	uint16_t last_vbl;
	uint32_t score[2][GAD_STAGES], time[GAD_STAGES];
	int played[GAD_STAGES];
} H;

/* test 36 (user): bomb run per player, last finished bomb per rider. Not in STIO.
 * test 40 (user): added bit4_frames, b_held_frames for diagnostic log.
 * test 40 fix A: added b_released for B held counting from rising edge to first release. */
static struct {
	int on[2], n[2], rider[2], total[2], amount[2], last[18]; /* test 41 (user): amount[pl] = launch PL_BAMOUNT */
	uint8_t frame_last[2];
	int bit4_frames[2];    /* frames bit 4 was high this bomb */
	int b_held_frames[2];  /* frames B button (0x20 of p->in) held from press */
	int b_released[2];     /* test 40 fix A: B was released (stop counting hold frames) */
	int bit4_prev[2];      /* test 40 fix B: previous bit4 for rising edge */
} BH;
/* test 39 (user): invincibility per player: the timer at PL_INVT, its last reload (a rise) = the last length */
static struct {
	int prev[2], last[2];
} INV = { { 0, 0 }, { -1, -1 } };
/* test 34 (user): SPECIAL latches [pl][0=power,1=option], 0/1/-1 unknown */
static int sp_latch[2][2];

/* test 37 (user): DEVIATE's phase 3 estimate. Phase 3 = the DEVIATE main slot (script 0x0581C8 part 0) is live and its
 * script pointer (the longword at slot +0x3E) is one of these steps, and the pods' clock (script 0x0585B8 part 100,
 * +0x4A) reads 0 or the pods are gone. Each step's length in game frames, ORIGINAL / CHASE!: measured no-shot runs,
 * work/t37/d/REPORT_D.txt round 4; an estimate. The steps are condition waits, so the sum is a guess. The last step
 * (0x025B62) leads to the exit at 0x025B64. The first step (0x025AE2) is CHASE!'s only: 50 / 50, not measured. */
enum { DV_MAIN_SCRIPT = 0x0581C8, DV_POD_SCRIPT = 0x0585B8, DV_POD_PART = 100 };
static const struct { uint32_t ptr; int orig, chase; } DV_STEP[] = {
	{ 0x025AE2, 50, 50 },
	{ 0x025AEC, 32, 50 },
	{ 0x025AF2, 166, 166 },
	{ 0x025AF8, 49, 50 },
	{ 0x025AFE, 1, 1 },
	{ 0x025B02, 711, 797 },
	{ 0x025B08, 1, 1 },
	{ 0x025B0C, 49, 55 },
	{ 0x025B12, 287, 329 },
	{ 0x025B18, 49, 58 },
	{ 0x025B1E, 1, 1 },
	{ 0x025B22, 431, 489 },
	{ 0x025B28, 1, 1 },
	{ 0x025B2C, 49, 54 },
	{ 0x025B32, 216, 247 },
	{ 0x025B38, 49, 59 },
	{ 0x025B3E, 1, 1 },
	{ 0x025B42, 437, 496 },
	{ 0x025B48, 1, 1 },
	{ 0x025B4C, 49, 54 },
	{ 0x025B52, 215, 249 },
	{ 0x025B58, 1, 2 },
	{ 0x025B5C, 815, 861 },
	{ 0x025B62, 1, 1 },
};
enum { DV_N = sizeof DV_STEP / sizeof DV_STEP[0] };
static struct {
	int idx;                           /* index into DV_STEP, -1 = not in phase 3 */
	int spent;                         /* game frames spent at step idx */
	uint8_t last;                      /* GAME_FRAMES at the last update */
} DV;

/* the step index of a script pointer, -1 = not a DEVIATE phase 3 step */
static int dv_index(uint32_t ptr)
{
	for (int i = 0; i < DV_N; i++)
		if (DV_STEP[i].ptr == ptr)
			return i;
	return -1;
}

/* frames left: the rest of step idx after spent frames, plus every later step in full (ORIGINAL or CHASE! column) */
static int dv_remaining(int idx, int spent, int chase)
{
	int rem = 0;
	for (int i = idx; i < DV_N; i++) {
		const int len = chase ? DV_STEP[i].chase : DV_STEP[i].orig;
		if (i != idx)
			rem += len;
		else if (len > spent)
			rem += len - spent;
	}
	return rem;
}

void gadgets_reset(void)
{
	memset(&H, 0, sizeof H);
	memset(&BH, 0, sizeof BH);
	BH.rider[0] = BH.rider[1] = -1; /* test 36 (user) */
	memset(sp_latch, 0, sizeof sp_latch); /* test 34 (user) */
	memset(&DV, 0, sizeof DV); /* test 37 (user) */
	DV.idx = -1;
	H.last_in[0] = H.last_in[1] = 0xFF;  /* default.lay: p1_last_input = 0xff, so the first frame sets P1 */
	H.cur_row = -1;
}

/* test 8: the history (STAGES' scores and times, the current player) goes into save states */
void gadgets_state_io(Stio *s)
{
	STIO(s, H);
	if (s->load) { /* test 36 (user): STIO shape unchanged; a load still sets on[] = 0 */
		sp_latch[0][0] = sp_latch[0][1] = -1;
		sp_latch[1][0] = sp_latch[1][1] = -1;
		BH.on[0] = BH.on[1] = 0;
		DV.idx = -1; /* test 37 (user): the step restarts at 0 frames after a load */
	}
}

static void player(GadgetPlayer *p, uint32_t base, int in_addr, int start_bit)
{
	p->active = (rd16(base) & 0x8000) != 0;
	const int cur = rd16(base + PL_PILOT);
	int team[3];
	for (int i = 0; i < 3; i++)
		team[i] = rd16(base + PL_TEAM + 2 * i);
	/* default.lay: the current rider's place in the first three team words (1 when not found), then the next two
	 * round the three */
	int k = 0;
	for (int i = 0; i < 3; i++)
		if (team[i] == cur)
			k = i;
	const int nx = team[(k + 1) % 3], th = team[(k + 2) % 3];
	p->pilot = p->active && cur != 0xFFFF ? (cur >> 4) & 31 : -1;
	p->next = p->active && nx != 0xFFFF ? (nx >> 4) & 31 : -1;
	p->third = p->active && th != 0xFFFF ? (th >> 4) & 31 : -1;
	p->next_down = nx != 0xFFFF && (nx & 1);
	p->third_down = th != 0xFFFF && (th & 1);
	p->type = (cur >> 2) & 3;
	p->score = rd32(base + PL_SCORE);
	p->extend = rd32(base + PL_EXTEND);
	p->shot_charge = rd8(base + PL_CHARGE);
	p->in = (rd8(in_addr) & 0x7F) | ((rd8(IN_SYS) & start_bit) ? 0x80 : 0);
	p->shot_lv = rd8(base + PL_SHOTLV) + 1;
	p->shot_p = rd8(base + PL_SHOTP);
	static const uint8_t need[4] = { 2, 3, 4, 0 };   /* 0x2FCDE */
	p->shot_p_need = need[rd8(base + PL_SHOTLV) & 3];
	p->options = rd8(base + PL_OPTS);
	p->option_lv = rd8(base + PL_OPTLV);
	p->bombs = rd8(base + PL_BOMBS);
	p->bomb_gauge = rd8(base + PL_BGAUGE);
	p->rate = rd8(base + PL_RATE);
	const int f = rd16(base + PL_FORM);
	p->formation = p->pilot < 9 || p->pilot > 12 ? -1 : f <= 8 && !(f & 1) ? f / 2 : 5;
}

/* Condition bits: default.lay's precondition / team / event logic */
static int cond3(int forced, int team_ok, int event)
{
	return forced ? GAD_COND_MET : !team_ok ? GAD_COND_NA : event ? GAD_COND_MET : GAD_COND_OPEN;
}

/* test 21 (user: the attract and demo show empty gadgets): every value zero or "-" (the caller sets the music after) */
static void attract_blank(GadgetState *g)
{
	const int in = g->in_credit, course = g->course;
	memset(g, 0, sizeof *g);
	g->in_credit = in;
	g->course = course;
	g->music = -1;
	g->music_by = "";
	g->boss_hp = g->boss_timer = g->boss_secs = -1;
	g->mult = 1;
	g->timer_max = TIMER_MAX;
	g->timer_state = GAD_TIMER_BLUE;
	g->stage_cur = -1;
	for (int pl = 0; pl < 2; pl++) {
		g->p[pl].pilot = g->p[pl].next = g->p[pl].third = -1;
		g->p[pl].formation = -1;
	}
}

void gadgets_special_taken(int pl, int option) /* test 34 (user) */
{
	if (pl >= 0 && pl < 2 && (option == 0 || option == 1))
		sp_latch[pl][option] = 1;
}

void gadgets_update(GadgetState *g, const uint8_t *ram, int chase_mode)
{
	R = ram;
	static int inited;
	if (!inited) {
		gadgets_reset();
		inited = 1;
	}
	memset(g, 0, sizeof *g);
	g->music = -1;
	g->music_by = "";

	const int demo = rd8(DEMO);
	g->in_credit = (demo & 0xC0) == 0;
	if (g->in_credit && !H.was_in_credit) {    /* a credit starts: the stage rows start over */
		const int li0 = H.last_in[0], li1 = H.last_in[1], cp = H.current;
		gadgets_reset();
		H.last_in[0] = li0, H.last_in[1] = li1, H.current = cp;
	}
	H.was_in_credit = g->in_credit;
	g->course = rd8(COURSE);

	/* rank */
	g->rank = rd32(RANK);
	g->rank_start = rd32(RANK_START);
	{
		/* (1 - rank / 0xFF0000) * 1e6 in integers; get_digits() drops the fraction and the sign */
		const int64_t v = 1000000 - (int64_t)g->rank * 1000000 / 0xFF0000;
		g->rank_ppm = (int32_t)(v < 0 ? -v : v);
		const int64_t b = 65536 - (int64_t)g->rank * 65536 / 0xFF0000;
		g->rank_bar_q16 = (int32_t)(b < 0 ? 0 : b);
		const int64_t s = 65536 - (int64_t)g->rank_start * 65536 / 0xFF0000;
		g->rank_start_bar_q16 = (int32_t)(s < 0 ? 0 : s);
	}

	/* drops */
	g->next_drop = rd8(NEXT_DROP);
	for (int i = 0; i < GAD_NEXT_DROPS; i++)
		g->next_items[i] = drop_item(g->next_drop + i);
	for (int i = 0; i < GAD_DROPS; i++) {
		g->drops[i] = rd8(drop_addr[i]);
		g->drop_at_cap[i] = gad_drop_caps[i] && g->drops[i] == gad_drop_caps[i];
	}
	g->medal_rung = rd8(MEDAL);
	g->medal_step = (g->medal_rung & 1) || g->medal_rung > 36 ? 18 : g->medal_rung / 2;
	g->medal_value = medal_values[g->medal_step];

	/* players and input: whose input changed last is "current" */
	player(&g->p[0], P1, IN_P1, 0x20);
	player(&g->p[1], P2, IN_P2, 0x40);
	/* test 36 (user): bomb runs while bit 4 of the player's first flags byte is set. Length is a pure function of
	 * rider and the launch amount (PL_BAMOUNT), counted in GAME_FRAMES (not vblanks).
	 * test 40 (user): summoned bombs (riders 0, 14, 16) have fixed visible frames measured on hardware: (test 43: also 2, 9, 11, 12, 13)
	 * rider 0 = purple orb, visible to +228; rider 14 = red giant, visible to +197; rider 16 = red skull, visible to +175.
	 * bit 4 (bomb button) lasts only 27 / 45 / 15 frames. For these riders the bomb keeps counting
	 * game frames after bit 4 falls until the summon length is reached. test 41 (user): the summon length is summon_frames_of(rider, launch amount).
	 * If bit 4 rises again while a summon is still counting, start a new bomb (rising edge) as now.
	 * Death (p->active == 0) ends a running bomb at once. */
	for (int pl = 0; pl < 2; pl++) {
		GadgetPlayer *p = &g->p[pl];
		const uint32_t base = pl ? P2 : P1;
		const int bit4 = p->active && (rd8(base) & 0x10) != 0;
		const int b_held = (p->in & 0x20) != 0;  /* bit 5 of input byte = B button */
		/* test 41 (user): summon length depends on the launch amount, not the rider alone. */
		const int rise = bit4 && !BH.bit4_prev[pl];

		if (bit4) {
			BH.bit4_frames[pl]++;
		}

		if (bit4) {
			if (rise || !BH.on[pl]) { /* rising edge: new bomb or new rise during summon */
				/* test 40 fix B: if a summon was still counting, finish it first */
				/* test 41 (user): running bomb's summon length uses its launch amount. */
				if (BH.on[pl] && summon_frames_of(BH.rider[pl], BH.amount[pl]) > 0 && BH.n[pl] < BH.total[pl]) {
					const int r = BH.rider[pl];
					/* finish old bomb exactly like the "summon reached total" path */
					gadgets_bomb_log(pl, r, BH.amount[pl], /* test 41 (user): log OLD bomb's amount */
						BH.bit4_frames[pl], BH.b_held_frames[pl],
						BH.n[pl], BH.total[pl]);
					if (r >= 0 && r < 18 && BH.n[pl] > 0)
						BH.last[r] = BH.n[pl];
				}
				BH.on[pl] = 1;
				BH.n[pl] = 0;
				BH.rider[pl] = p->pilot;
				BH.amount[pl] = rd8(base + PL_BAMOUNT); /* test 41 (user) */
				BH.total[pl] = bomb_frames_of(BH.rider[pl], BH.amount[pl]);
				{
					const int s = summon_frames_of(BH.rider[pl], BH.amount[pl]); /* test 41 (user) */
					if (s > BH.total[pl])
						BH.total[pl] = s;
				}
				BH.frame_last[pl] = (uint8_t)rd8(GAME_FRAMES);
				BH.bit4_frames[pl] = 1;
				BH.b_held_frames[pl] = b_held ? 1 : 0;
				BH.b_released[pl] = b_held ? 0 : 1;
			} else { /* held/paused adds game frames */
				const uint8_t now = (uint8_t)rd8(GAME_FRAMES);
				const uint8_t d = (uint8_t)(now - BH.frame_last[pl]);
				BH.frame_last[pl] = now;
				BH.n[pl] += d;
				/* test 41 (user): amount may be 0 on the first bit-4 frame; read again and recompute. */
				if (BH.amount[pl] == 0) {
					const int a = rd8(base + PL_BAMOUNT);
					if (a > 0) {
						BH.amount[pl] = a;
						BH.total[pl] = bomb_frames_of(BH.rider[pl], a);
						{
							const int s = summon_frames_of(BH.rider[pl], a);
							if (s > BH.total[pl])
								BH.total[pl] = s;
						}
					}
				}
				/* test 40 fix A: count B held frames only from rising edge until first release */
				if (!BH.b_released[pl]) {
					if (b_held)
						BH.b_held_frames[pl]++;
					else
						BH.b_released[pl] = 1;
				}
			}
			p->bomb_on = 1;
			p->bomb_left = BH.total[pl] > BH.n[pl] ? BH.total[pl] - BH.n[pl] : 0;
			p->bomb_last = BH.total[pl];
		} else {
			if (BH.on[pl]) {
				/* test 40 (user): for summoned bombs, keep counting until total is reached.
				 * For non-summoned, end immediately on bit 4 falling (original behavior).
				 * Death (p->active == 0) ends a running bomb at once. */
				if (!p->active) {
					/* death ends bomb at once */
					BH.n[pl] += (uint8_t)(rd8(GAME_FRAMES) - BH.frame_last[pl]);
					const int r = BH.rider[pl];
					if (r >= 0 && r < 18 && BH.n[pl] > 0)
						BH.last[r] = BH.n[pl];
					/* diagnostic log */
					gadgets_bomb_log(pl, r, BH.amount[pl], /* test 41 (user) */
						BH.bit4_frames[pl], BH.b_held_frames[pl],
						BH.n[pl], BH.total[pl]);
					BH.on[pl] = 0;
					BH.amount[pl] = 0; /* test 41 (user) */
					BH.bit4_frames[pl] = 0;
					BH.b_held_frames[pl] = 0;
					BH.b_released[pl] = 0;
				} else if (summon_frames_of(BH.rider[pl], BH.amount[pl]) > 0 && BH.n[pl] < BH.total[pl]) { /* test 41 (user): running bomb's summon length */
					/* summoned bomb: keep counting game frames after bit 4 falls */
					const uint8_t now = (uint8_t)rd8(GAME_FRAMES);
					const uint8_t d = (uint8_t)(now - BH.frame_last[pl]);
					BH.frame_last[pl] = now;
					BH.n[pl] += d;
					p->bomb_on = 1;
					p->bomb_left = BH.total[pl] > BH.n[pl] ? BH.total[pl] - BH.n[pl] : 0;
					p->bomb_last = BH.total[pl];
					/* test 40 fix B: B held counting also runs in summon-counting branch */
					if (!BH.b_released[pl]) {
						if (b_held)
							BH.b_held_frames[pl]++;
						else
							BH.b_released[pl] = 1;
					}
					/* check if bomb ended naturally (reached total) */
					if (BH.n[pl] >= BH.total[pl]) {
						/* diagnostic log */
						gadgets_bomb_log(pl, BH.rider[pl], BH.amount[pl], /* test 41 (user) */
							BH.bit4_frames[pl], BH.b_held_frames[pl],
							BH.n[pl], BH.total[pl]);
						const int r = BH.rider[pl];
						if (r >= 0 && r < 18 && BH.n[pl] > 0)
							BH.last[r] = BH.n[pl];
						BH.on[pl] = 0;
						BH.amount[pl] = 0; /* test 41 (user) */
						BH.bit4_frames[pl] = 0;
						BH.b_held_frames[pl] = 0;
						BH.b_released[pl] = 0;
					}
				} else {
					/* non-summoned or summon reached total: normal falling edge */
					BH.n[pl] += (uint8_t)(rd8(GAME_FRAMES) - BH.frame_last[pl]);
					const int r = BH.rider[pl];
					if (r >= 0 && r < 18 && BH.n[pl] > 0)
						BH.last[r] = BH.n[pl];
					/* diagnostic log */
					gadgets_bomb_log(pl, r, BH.amount[pl], /* test 41 (user) */
						BH.bit4_frames[pl], BH.b_held_frames[pl],
						BH.n[pl], BH.total[pl]);
					BH.on[pl] = 0;
					BH.amount[pl] = 0; /* test 41 (user) */
					BH.bit4_frames[pl] = 0;
					BH.b_held_frames[pl] = 0;
					BH.b_released[pl] = 0;
				}
			}
			if (!BH.on[pl]) {
				const int r = p->pilot;
				p->bomb_on = 0;
				p->bomb_left = 0;
				p->bomb_last = r >= 0 && r < 18 ? BH.last[r] : 0; /* test 36 (user) */
			}
		}
		/* test 40 fix B: update bit4_prev at end of loop (every path) */
		BH.bit4_prev[pl] = bit4;
		/* test 39 (user): the invincibility timer: counts down a game frame; a rise is a new reload = the last length */
		{
			/* 0xFF = dead (the hit sets it until the respawn): not a length, it reads 0 and is no reload; the respawn's
			 * FF -> F0 then records 240 */
			const int raw = rd8(base + PL_INVT);
			const int v = raw == 0xFF ? 0 : raw;
			if (v > INV.prev[pl])
				INV.last[pl] = v;
			INV.prev[pl] = v;
			p->inv_left = v;
			p->inv_last = INV.last[pl];
		}
	}
	for (int i = 0; i < 2; i++)
		if (g->p[i].in != H.last_in[i]) {
			H.last_in[i] = g->p[i].in;
			H.current = i;
		}
	g->current = H.current;

	/* secret bosses */
	{
		unsigned types = 0, origins = 0, powers = 0, shots = 0;
		for (int pl = 0; pl < 2; pl++) {
			const uint32_t base = pl ? P2 : P1;
			if (!(rd16(base) & 0x8000))
				continue;
			for (int i = 0; i < 3; i++) {
				const int s = rd16(base + PL_TEAM + 2 * i), idx = (s >> 4) & 31;
				if (idx >= 18)                 /* 0xFFFF: the Lua would index nil here; skipped */
					continue;
				types |= 1u << ((s >> 2) & 3);
				origins |= 1u << ship_origin[idx];
				powers |= 1u << ship_power[idx];
				shots |= 1u << ship_shot[idx];
			}
		}
		const int ntypes = __builtin_popcount(types), npowers = __builtin_popcount(powers),
			nshots = __builtin_popcount(shots);
		const int s2 = rd8(STAGE_ORDER), s3 = rd8(STAGE_ORDER + 1), s4 = rd8(STAGE_ORDER + 2);
		g->sp_power = rd8(SP_POWER) != 0;
		g->sp_option = rd8(SP_OPTION) != 0;
		/* test 34 (user): SPECIAL ticks clear at death */
		for (int pl = 0; pl < 2; pl++) {
			const uint32_t base = pl ? P2 : P1;
			if (!g->p[pl].active || rd8(base + 0x115) == 0xFF) {
				sp_latch[pl][0] = sp_latch[pl][1] = 0;
			} else {
				if (sp_latch[pl][0] < 0)
					sp_latch[pl][0] = g->sp_power && rd8(base + PL_SHOTLV) == 3 ? 1 : 0;
				if (sp_latch[pl][1] < 0)
					sp_latch[pl][1] = g->sp_option && rd8(base + PL_OPTLV) == 2 ? 1 : 0;
			}
			g->p[pl].sp_power = sp_latch[pl][0] == 1 && g->sp_power;
			g->p[pl].sp_option = sp_latch[pl][1] == 1 && g->sp_option;
		}
		const int o1 = (origins & 1) != 0, o2 = (origins & 2) != 0, o4 = (origins & 4) != 0;
		const int envy = cond3(s2 == 1, o1, (s3 == 1 && g->sp_power) || (s4 == 1 && g->sp_option));
		const int blunt = cond3(s2 == 2, o1, (s3 == 2 && g->sp_power) || (s4 == 2 && g->sp_option));
		const int sobut = cond3(s2 == 3, o1, (s3 == 3 && g->sp_power) || (s4 == 3 && g->sp_option));
		const int gsquid = cond3(0, o2, rd8(COND_GSQUID) == 4);
		const int bashir = cond3(0, o4, rd8(COND_BASHIR) == 3);
		const int bashimk2 = cond3(0, o4, rd8(COND_BASHIMK2) == 2);
		const int gobrobo = cond3(0, o4, rd8(COND_GOBROBO) == 2);
		const int bashi = cond3(0, o4, rd8(COND_BASHI) == 0);
		const int bheart = cond3(0, o2, rd8(COND_BHEART) == 5);
		/* these three have no event: met by the team alone, else the minus (never an empty box) */
		const int hayate = npowers >= 3 && o4 ? GAD_COND_MET : GAD_COND_NA;
		const int tsumuji = nshots >= 3 && o4 ? GAD_COND_MET : GAD_COND_NA;
		const int bheartmk2 = ntypes >= 2 && o2 ? GAD_COND_MET : GAD_COND_NA;
		const int c[GAD_CONDS] = { bashi, bashimk2, bashir, gobrobo, bheart, bheartmk2, gsquid, tsumuji, hayate,
			envy, blunt, sobut };
		memcpy(g->cond, c, sizeof c);
	}

	/* boss: the last enemy (in table order) that matches wins, as in the Lua */
	g->boss_hp = -1;
	g->boss_timer = -1;
	g->boss_secs = -1;
	const char *hp_name = NULL, *t_name = NULL;
	int src7_t = -1; /* test 36 (user): TSUMUJI/HAJATE src 7: smallest t wins this update, 0 valid */
	const char *src7_name = NULL;
	int dv_main = 0, dv_pods = 0, dv_pod_zero = 0; /* test 37 (user): DEVIATE's main slot, live pods, pod clock 0 */
	uint32_t dv_ptr = 0;
	for (int i = 0; i < ENEMY_N; i++) {
		const uint32_t e = ENEMIES + (uint32_t)i * ENEMY_SIZE;
		const int status = rd16(e);
		const uint32_t script = rd32(e + 2);
		const int part = rd16(e + 32), hp = rd16(e + 80);
		if (status & 0x8000 && hp > 0)
			g->enemies++;
		if (script == DV_MAIN_SCRIPT && part == 0 && (status & 0x8000)) { /* test 37 (user) */
			dv_main = 1;
			dv_ptr = rd32(e + 0x3E);
		}
		if (script == DV_POD_SCRIPT && (status & 0x8000)) { /* test 37 (user) */
			dv_pods++;
			if (part == DV_POD_PART && rd16(e + 74) == 0)
				dv_pod_zero = 1;
		}
		const Boss *b = NULL;
		for (unsigned k = 0; k < sizeof bosses / sizeof bosses[0]; k++)
			if (bosses[k].script == script) {
				b = &bosses[k];
				break;
			}
		if (!b)
			continue;
		for (int k = 0; k < 6 && b->hp[k].mask; k++)
			if (b->hp[k].part == part && hp > 0 && (status & b->hp[k].mask) == b->hp[k].value) {
				g->boss_hp = hp;
				hp_name = b->name;
			}
		/* the part's own timer, else '*' */
		int src = 0;
		for (int k = 0; k < 6 && b->time[k].src; k++)
			if (b->time[k].part == part)
				src = b->time[k].src;
		if (!src)
			for (int k = 0; k < 6 && b->time[k].src; k++)
				if (b->time[k].part == ANY)
					src = b->time[k].src;
		if (src == 7 && (!(status & 0x8000) || part > 16)) /* test 36 (user): skip freed/helper src 7 parts */
			src = 0;
		if (src) {
			const int32_t t = timeout(e, src);
			if (src == 3) { /* test 34 (user): show 0, hide negative */
				if (t >= 0) {
					g->boss_timer = t;
					t_name = b->name;
				}
			} else if (src == 7) { /* test 36 (user): smallest t wins, 0 valid */
				if (src7_t < 0 || t < src7_t) {
					src7_t = t;
					src7_name = b->name;
				}
			} else if (t != 0) {
				g->boss_timer = t < 0 ? -t : t;   /* the digits show |t| / 60 */
				t_name = b->name;
			}
		}
	}
	if (src7_t >= 0) { /* test 36 (user) */
		g->boss_timer = src7_t < 0 ? -src7_t : src7_t;
		t_name = src7_name;
	}
	/* test 37 (user): the step's frame count at this update (game frames: a pause adds 0; reset when the pointer moves) */
	{
		const uint8_t now = (uint8_t)rd8(GAME_FRAMES);
		const uint8_t dt = (uint8_t)(now - DV.last);
		const int idx = dv_main ? dv_index(dv_ptr) : -1;
		DV.last = now;
		if (idx < 0 || idx != DV.idx) {
			DV.idx = idx;
			DV.spent = 0;
		} else {
			DV.spent += dt;
		}
	}
	/* test 37 (user): phase 3 shows the estimate as the seconds of the boss timer; 0 is valid until the boss leaves */
	if (DV.idx >= 0 && (dv_pod_zero || !dv_pods)) {
		g->boss_timer = dv_remaining(DV.idx, DV.spent, chase_mode);
		t_name = "DEVIATE";
	}
	if (g->boss_timer >= 0)
		g->boss_secs = (int)((uint32_t)g->boss_timer / 60 % 1000);
	if (g->boss_hp > 999)
		g->boss_hp %= 1000;                       /* three digits */
	g->boss_name = hp_name ? hp_name : t_name;

	for (int i = 0; i < BULLET_N; i++) {
		const uint32_t b = BULLETS + (uint32_t)i * BULLET_SIZE;
		if ((rd8(b) & 0xB8) == 0x88 && !(rd8(b + 1) & 1))
			g->bullets++;
	}

	/* status + stages */
	g->stage_no = rd8(STAGE_NO);
	g->stage_scene = rd8(SCENE);
	g->stage_name = gad_scene_name(g->stage_scene);
	{
		const uint16_t vbl = (uint16_t)rd16(VBLANKS);
		const uint16_t dv = (uint16_t)(vbl - H.last_vbl);
		H.last_vbl = vbl;
		const int playing = g->in_credit && g->stage_no >= 1 && g->stage_no <= GAD_STAGES &&
			((g->stage_scene >= 1 && g->stage_scene <= 11) || (g->stage_scene >= 24 && g->stage_scene <= 37));
		const int row = playing ? g->stage_no - 1 : -1;
		if (row >= 0) {
			if (row != H.cur_row) {        /* a new stage: its score counts from here */
				H.last_score[0] = g->p[0].score;
				H.last_score[1] = g->p[1].score;
				H.cur_row = row;
			}
			H.played[row] = 1;
			if (dv < 600)                      /* a jump = the counter was reset, not time */
				H.time[row] += dv;
		}
		/* points go to the stage they were made in, the clear bonus included (scored before the next stage);
		 * a score that drops (a continue starts from zero) is a new base, not a loss */
		if (H.cur_row >= 0 && g->in_credit)
			for (int pl = 0; pl < 2; pl++) {
				const uint32_t s = g->p[pl].score;
				if (s > H.last_score[pl])
					H.score[pl][H.cur_row] += s - H.last_score[pl];
				H.last_score[pl] = s;
			}
		g->stage_cur = row;
		for (int r = 0; r < GAD_STAGES; r++) {
			/* the map of each row from the course's order (the scene byte changes a frame apart from the stage
			 * number, and secret bosses have their own scenes, so it is not recorded) */
			int sc = r + 1;
			if (r >= 1 && r <= 3) {
				const int o = rd8(STAGE_ORDER + r - 1);
				sc = (o >= 1 && o <= 3) ? o + 1 : 0;
			}
			g->stage_row_scene[r] = sc;
			g->stage_played[r] = H.played[r];
			g->stage_time[r] = H.time[r];
			for (int pl = 0; pl < 2; pl++) {
				g->stage_score[pl][r] = H.score[pl][r];
				g->stage_total[pl] += H.score[pl][r];
			}
		}
		if (row >= 0) {
			g->stage_frames = H.time[row];
			g->stage_min = (int)(g->stage_frames / 3600);
			g->stage_sec = (int)(g->stage_frames / 60 % 60);
		}
	}

	/* CHASE! */
	if (chase_mode && rd16(CS_STATE) == 2) {
		g->chase = 1;
		g->chain = rd32(CS_CHAIN);
		g->max_chain = rd32(CS_MAXCHAIN);
		g->mult = (int)((g->chain > CHAIN_CAP ? CHAIN_CAP : g->chain) / MULT_STEP) + 1;
		const int rest = rd16(CS_REST);
		if (rest) {
			g->timer = rest;
			g->timer_max = CASH_REST;
			g->timer_state = GAD_TIMER_REST;
		} else {
			g->timer = rd16(CS_TIMER);
			g->timer_max = TIMER_MAX;
			g->timer_state = g->timer < WARN ? GAD_TIMER_RED : GAD_TIMER_BLUE;
		}
		g->timer_q16 = g->timer >= g->timer_max ? 65536 : g->timer * 65536 / g->timer_max;
		g->timer_frozen = rd16(CS_PAUSE) != 0;
		g->break_ready = g->mult >= CASH_MIN && !rest;
		g->forward = rd16(CS_FWD) != 0;
		/* count_lives: P1's riders still flying among the team's first TEAMSZ+1 (at most 4), plus the bank */
		int n = rd8(TEAMSZ) + 1, fly = 0;
		if (n > 4)
			n = 4;
		for (int i = 0; i < n; i++) {
			const int w = rd16(P1 + PL_TEAM + 2 * i);
			if (w != 0xFFFF && !(w & 1))
				fly++;
		}
		g->banked = rd16(CS_BANK);
		g->lives = fly + g->banked;
		g->next_extend = rd32(CS_NEXTEXT);
		g->to_extend = g->next_extend > g->p[0].score ? g->next_extend - g->p[0].score : 0;
		g->msg = rd16(CS_MSGT) ? rd16(CS_MSG) : 0;
		if (g->msg < 0 || g->msg > 3)
			g->msg = 0;
	}

	if (!g->in_credit)
		attract_blank(g);
}
