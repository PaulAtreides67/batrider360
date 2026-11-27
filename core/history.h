/* batrider360 test 32 B1: BATTLE HISTORY (history.h). Cumulative counters per mode (ARCADE = the ORIGINAL program,
 * CHASE! = the CHASE! program), read from game RAM through board.h only. No file I/O here: the caller (fe, B2) gives
 * and takes the record bytes (hist_get / hist_init) and saves them with plat.save / plat.load.
 *
 * Record (252 bytes, big-endian = the 360's PowerPC order; the PC harness writes the same bytes):
 *   u32 magic 'BRHS', u32 version (4), u32 mode (0 ARCADE, 1 CHASE!), u32 reserved (0),
 *   u64 runtime_frames, u64 playtime_frames, u64 total_score,
 *   u32 runs, clears, extends, shots, bombs, deaths, bosses, medals, medals_top, medals_top_lost,
 *   u32 p_small, p_big, b_small, b_big, options, oneups,
 *   u32 rider_chosen[18], rider_clears[18],
 *   u32 x8 (test 37 (user): CHASE! enemies destroyed at x8; v4 field at offset 248, record is 252 bytes)
 *
 * Gates: runtime every hist_vblank; playtime while in_run; the detectors and the pickup / death / medal / shot calls
 * count only while the last hist_vblank said in_run && eligible. Counters are added to the record of the mode the last
 * hist_vblank named. */
#ifndef BR_HISTORY_H
#define BR_HISTORY_H

#include <stddef.h>
#include <stdint.h>

enum {
	HIST_ARCADE = 0, HIST_CHASE = 1, HIST_MODES = 2,
	HIST_BYTES = 252,                 /* the record's size on disk (test 37 (user): v4, was 248) */
	HIST_BYTES_V3 = 248,              /* v1..v3 record size: no x8 field */
	HIST_RIDERS = 18,                 /* rider ids 0..17 (fe.c tr_pilot_names) */
	HIST_MAGIC = 0x42524853,          /* 'BRHS' */
	HIST_VERSION = 4,                 /* v4: x8 kills (test 37 (user)); v3: extends/oneups/shots rules fixed (v1/v2 load zeroed for those) */
};

/* pickup kinds for hist_pickup (the routine that counts each) */
enum {
	HIST_SMALL_P,   /* small shot P: 0x2FD12 credit (CLR.B DROP_P) */
	HIST_SMALL_B,   /* small bomb B: 0x2FD24 */
	HIST_BIG_P,     /* big shot P: 0x2FD8C */
	HIST_BIG_B,     /* full bomb: 0x2FE0A */
	HIST_OPTION,    /* option: 0x2FEC8 */
	HIST_MEDAL,     /* medal: 0x2FFF8 (call BEFORE the routine writes MEDAL) */
	HIST_SPECIAL_EXTEND, /* test 36 (user): special extend (non-score life gain) pickup */
};
#define HIST_1UP HIST_SPECIAL_EXTEND /* compat name */

/* Log lines go through this (cheatfx_set_log pattern); NULL = silent. */
void hist_set_log(void (*fn)(const char *, ...));

/* once at boot / a mode's file read: bytes = the file's content (len bytes) or NULL/short/bad = zeros. Bad magic,
 * version or mode leaves the record zeroed (with a log line). */
void hist_init(int mode, const uint8_t *bytes, size_t len);

/* the record's bytes for the file (HIST_BYTES). Clears the dirty flag. The pointer stays valid until the next call. */
int hist_get(int mode, const uint8_t **bytes, size_t *len);

/* INITIALIZE HISTORY for one mode: zero the counters (magic / version / mode kept), dirty = 1 */
void hist_clear(int mode);

/* once per emulated vblank (the frame loop, after the frame). in_run: a credit is on (TRAINING and loaded states
 * included; not the attract demo, not replay playback). eligible: the run may count (no cheats, continue, LOAD STATE,
 * TRAINING, replay). Also sets the mode the counters go to. */
void hist_vblank(int in_run, int eligible, int mode);

/* a credit started: latch the teams of the sides in play and reset the run's trackers. Call it at the run's first
 * vblank (fe: h_credit / a full restart). */
void hist_run_start(void);

/* latch a side's chosen team (the same 4 team words fe.c logs at "fe: team"). Call when the team is chosen; relatches
 * the run's team so rider use counts the picked riders, not stale RAM. side 0 = P1, 1 = P2. team[i] = the raw word
 * (rider id = (word >> 4) & 31, 0xFFFF = empty). */
void hist_team_chosen(int side, const uint16_t team[4]);

/* a save state was loaded: relatch the per-run edges (bomb, items, the sides' scores) before the next vblank */
void hist_state_loaded(void);

/* a continue was taken: relatch lives so the rider refill is not counted as extends */
void hist_continue(void);

/* the run is over (game over, quit): eligible runs add runs++, each played side's last score, the riders chosen.
 * Once per run (later calls are ignored until the next hist_run_start). */
void hist_run_end(int eligible);

/* the ending was reached (SCENE edge to 0x33): adds clears +1 and rider_clears for the remembered teams of the last
 * eligible counted run, once, only if no new run started. */
void hist_ending_reached(void);

/* a pickup, from its routine's entry (before the routine changes anything). side = 0 P1, 1 P2 (the struct it runs
 * on: A6 = P1 0x204062, P2 0x2041D4). item = the item slot's address (A4 or A6 of the routine, 0x207DDA + n * 0x38):
 * each routine entry is one award (RESEARCH_B B1: the gauge rises match the hook hits 1:1; no dedupe). */
void hist_pickup(int kind, int side, uint32_t item);

/* test 36 (user): shots fired in a volley (n shot objects allocated). */
void hist_shot(int side, unsigned n);

/* test 37 (user): a CHASE! kill at x8 (the CHASE! program's chase_kill hook, fe.c). Adds 1 to X8 KILLS when the last
 * hist_vblank said CHASE! && in_run && eligible && run_live; otherwise nothing. */
void hist_x8_kill(void);

/* a medal lost (the miss routine 0x38410 at entry, before CLR.B MEDAL): counts medals_top_lost when MEDAL was the top
 * step (0x24). item as in hist_pickup; side -1 = the shared routine (any side in play). */
void hist_medal_lost(int side, uint32_t item);

/* a ship hit (0x2FBE6 at entry). Counted when a side in play then has its flags at 0x80 or 0x81 within 2 vblanks (a rider lost);
 * the side is read from the flags, not from A6 (A6 disagreed with the flags at 8055 in the B1 run). */
void hist_death(int side);

/* 1 when a counter changed since the last hist_get */
int hist_dirty(void);

/* BATTLE HISTORY pages 1 and 2 (the mode's record): rows' labels and values (h:mm:ss, commas, "-" for none). Returns
 * the row count (at most max); 0 for any other page. Page 3 (the riders) is hist_rider. */
int hist_page_rows(int mode, int page, char lab[][24], char val[][32], int max);

/* page 3: rider id 0..17's chosen / clears counts for the mode. Returns 0 for a bad id. */
int hist_rider(int mode, int id, uint32_t *chosen, uint32_t *clears);

/* the raw counters, for the harness and the log lines */
typedef struct {
	uint64_t runtime, playtime, total_score;
	uint32_t runs, clears, extends, shots, bombs, deaths, bosses;
	uint32_t medals, medals_top, medals_top_lost;
	uint32_t p_small, p_big, b_small, b_big, options, oneups;
	uint32_t chosen[HIST_RIDERS], rider_clears[HIST_RIDERS];
	uint32_t x8;                     /* test 37 (user): CHASE! kills at x8 */
} HistCounters;
void hist_counters(int mode, HistCounters *out);

#endif
