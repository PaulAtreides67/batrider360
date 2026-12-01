// batrider360 test 1c: Armed Police Batrider (batriderj), the arcade board emulated on the Xbox 360 (xsdk .xex).
// Loads MAME's batrider.zip from beside the .xex, runs the board one frame per display frame (60 Hz; the board's
// 59.637 Hz plays 0.6% fast), shows the picture upright in the middle of 1280x720 (YOKO), plays its sound through
// XAudio and reads the first connected pad. Coin = BACK, start = START. (Test 14: the title's EXIT row ends it.)
// Everything it does goes to batrider360.log beside the .xex (v0.20: only when batrider360_log_on.txt is there too).
// Test 1b: three cores. The 68000, Z80 and OKIs run here (hardware thread 0); the picture (GP9001 drawing, colours,
// texture fill) on hardware thread 2 from the VDP state copied at the picture's line, one frame behind; the YM2151's
// sound and the resampler on hardware thread 4 from the frame's logged writes (core/board.c, split board: the PC
// harness gives the same frames and sound as the unsplit board). Test 1's sticks: ibara360's half-travel dead zone.
// Test 1c: the stick tests signed again (an unsigned enum made any tilt a direction); the sound queue held at its
// target by stretching each frame by 0.5% at most (the display's 59.94 Hz left it short).
// Test 2: CHASE! and the N64 front end's title. Two programs from batriderj's: ORIGINAL and CHASE! (the
// batrider-chase 68000 patch), both without the power-on ROM/RAM check, in free play. Power-on: the board's WARNING,
// COIN-OP GAME STUDIO's logo, the game's opening, then the N64 title (the arcade title's background, the BATRIDER
// CHASE! logo, START / PRACTICE / OPTIONS); START at any of them goes to the title. Half a minute idle on the title:
// the game's demonstration. MODE (CHASE! / ORIGINAL; the host menu's line on the N64, LB / RB on the title until
// test 3) picks the program START plays. The main loop's own parts are timed (test 1c's stutter at a run's start).
// Test 3: the stutters were the log: a line to batrider360.log now and then held the main loop 0.5-1.3 s (test 2's
// 2 s stutter in the demo). The log lines go through a ring to their own thread now. The title drawn without
// divides and kept while it stands still (test 2: 18.4 ms a frame on the video thread = repeated frames and an
// empty sound queue on the title, underruns when a run started); the sound queue refilled with silence when it
// runs low instead of over ~10 s.
// Test 4: the N64 front end whole (core/fe.c: PRACTICE, OPTIONS + GAME SETTINGS, the pause box, CONTINUES, rankings
// per MODE, the host menu on LB + RB, the hitbox; the title no longer stops the board, so its music plays on), the
// CHASE! HUD's top row and boss bar (core/chasehud.c), the GADGETS (core/gadgets*.c) on a canvas behind the game on
// hardware thread 3, the host menu's SCREEN (YOKO / TATE A / TATE B), the files beside the .xex written by the log
// thread. The intro's stray tiles were CHASE!'s code in ROM the opening reads as its map (batrider-chase: moved).
// Test 5: speed. Test 4 ran slow with GADGETS on and a little less with them off: the video thread took 16-21 ms a
// frame (9 ms in test 2) because the gadget thread shared its core (hardware threads 2 and 3) and spun there between
// jobs. The gadget thread moves to hardware thread 5, the sound and gadget workers sleep on an event between jobs, a
// gadget canvas is drawn only when it would change, and the stats count every wait for a worker.
// Test 8 (version 0.8): the manual on the screen (batrider360_manual.bin beside the .xex, pages read and unpacked by
// the log thread), save states (10 slots a MODE, kept in memory, written by the log thread), replays (every credit's
// pads from a state taken as it starts; kept on a YES after it; played back from the host menu's REPLAYS at 1/2 to x3),
// BRIGHTNESS / SMOOTHING / SCANLINES in the pixel shader's push constants, "PRESS LB+RB FOR MENU" on the title.
// Test 9 (version 0.9): test 8 ran slow (the main loop waited for the sound thread before each board frame: one set of
// sound jobs) and refused its manual (a page over MAN_ZMAX); every menu in ibara360's grammar and order (core/fe.c),
// CONTROLS sets each pad button (game_bits; the replays record the result, file version 2), AUTO SHOT.
// Test 10 (version 0.10): the title shows the arcade's own logo (user: no N64 logos), the title frozen white fixed
// (core/fe.c), no LB+RB shortcut, START goes to the game in play (BACK pauses), GENERAL SCREEN's PICTURE SIZE and
// ASPECT RATIO (game_rect: the game's quad each frame), SCAN STRENGTH, BRIGHTNESS percent, SOUND's ATTRACT / MUTE.
// Test 11 (version 0.11): the menu sounds on every page (core/menusnd.c: the game's SEs made once at boot, mixed in
// sound_job), ibara360's held-direction repeat, the pause's RESTART STAGE < STAGE / STATE > (restart_stage), every
// menu as a GADGETS panel (core/menudraw.c: Baffo's frame, the board's font), the ranking's "ORMAL COURSE" fixed
// (core/chasehud.c: CHASE!'s rail clear no longer wipes what the next screen drew).
// Test 12 (version 0.12): the box menus at 1.5x with the value window to the box's edge (core/fe.c hm_draw), the board
// silent through a MODE change's title (no second "BATRIDER"), a credit that took a continue keeps no score and asks
// no SAVE REPLAY? (rec_cont), the title logo's palettes put back after a START in the demo (it stayed grey).
// Test 13 (version 0.13): a CONTINUE? countdown run out with a ranked score no longer counts as a continue (the name
// entry put P1's flag back up while CONT_USED, the screens opened, was 1; core/fe.c cont_taken). Then (user: "apply the
// same rules as ibara when it comes to score validity"): ibara360's rules (core/fe.c red / rp_drop): a continue, GAME
// SETTINGS off their defaults, TRAINING, INVULNERABLE, RESTART STAGE past stage 1 or LOAD STATE make the score invalid
// (GADGETS' TOTAL and that stage red, SAVE REPLAY? still asked with the score red and "*", the replay's row red on
// REPLAY DATA); no replay after TRAINING, INVULNERABLE, RESTART STAGE past stage 1, LOAD STATE, QUIT; FULL RESTART and
// stage 1's RESTART STAGE start a new one. The rankings are the game's again (INVULNERABLE's alone kept out).
// Test 14 (version 0.14): EXIT at the bottom of the title's menu (fade, settings written, FE_REQ_EXIT); the BACK +
// START hold is gone (user). Then the user's picks: ibara360's TRAINING page (core/fe.c tr_*), HITBOX ALL (the enemies'
// and bullets' boxes), SECRET COMMANDS (the arcade's START commands as rows), the faster boot with NOW LOADING (below,
// "the faster boot").
// Test 15 (version 0.15): TRAINING's TEAM skips the arcade's SELECT TYPE (SELECT TEAM / TEAM EDIT / RANDOM EDIT /
// SELECT PLAYER) or flies CUSTOM riders; the PLAYER page (riders + types A-D, guests' FORMATION, LIVES, BOMBS, BOMB
// FRAGMENTS, SHOT POWER, OPTION POWER); no states in the training pause; SECRET COMMANDS' DEFAULT; OPTIONS' help fits.
// Test 16 (version 0.16): a menu keeps its size while it is open (pieces too long for 1.5x at 1x alone), SELECT PLAYER
// with one rider for every life (riders 2 and 3 off), TYPE rows, the DEBUG MENU's INFINITE LIVES / INFINITE BOMBS.
// Test 17 (version 0.17): the demo's music stopped by START into the title, the arcade's copyright lines back on the
// title with "CHASE HACK BY COIN-OP" under them, FORMATION's SECRET 1-5, TRAINING INFINITE LIVES, DEBUG INVINCIBILITY.
// Test 18 (version 0.18): the title menu's help lines fit (PLAY = START A RUN), TEAM at the top of the PLAYER EDIT page
// (was the TRAINING page's PLAYER), TRAINING's SHOT / OPTION POWER at the first rider start only (0xD42 hook: the
// course's forced full power no longer wins, a lost rider's power drops as in the game).

#include <stdarg.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <zlib.h>

#include "batrider360_shaders.h"
#include "board.h"
#include "fe.h"
#include "front.h"
#include "gadgets.h"
#include "menudraw.h"
#include "menusnd.h"
#include "progpatch.h"
#include "romset.h"
#include "snap.h"
#include "vdp.h"
#include "web.h" /* test 34 (user) */
#include "webjpeg.h" /* test 34 (user) */
#include "webhelp.h" /* test 35 (user) */
#include "xsdk/gpu.h"
#include "xsdk/kernel.h"

/* test 23: LOW LATENCY tearing (xsdk_present.c in this directory) */
void xsdk_present_set_tear(bool on);
#include "xsdk/log.h"
#include "xsdk/present.h"
#include "xsdk/shader.h"
#include "xsdk/texture.h"
#include "xsdk/thread.h"

enum {
	SPLASH_MS = 1500,
	BUFFERS = 2,
	SWAP_INTERVAL = 1,
	BEGIN_TIMEOUT_MS = 5000,
	// The board's picture doubled (nearest), then drawn 540x720 with linear filtering: sharp, without uneven pixels.
	TEX_W = BR_W * 2,
	TEX_H = BR_H * 2,
	TEXTURES = 3,
	VERTEX_FLOATS = 5,
	STRIDE_BYTES = VERTEX_FLOATS * 4,
	UV_OFFSET_BYTES = 12,
	QUAD_VERTICES = 6,
	// Sound: XAudio's render driver takes 256 samples x 6 channels of big-endian floats ~187.5 times a second.
	FRAME_CHANNELS = 6,
	CHANNEL_SAMPLES = 256,
	AUDIO_FRAMES = 2,
	RING = 16384,
	RING_TARGET = 2400,                 // three board frames queued
	STATS_EVERY = 600,
	STICK_DEAD_ZONE = 16384,            // half travel, as ibara360 since its test 3: the user's sticks drift
	VIDEO_THREAD = 2,
	SOUND_THREAD = 4,
	WORKER_STACK = 256 * 1024,
	LOG_THREAD = 5,
	LOG_LINES = 256,
	LOG_CHARS = 512,                    // as xsdk_log_write: 510 characters, then its '\n'
	LOG_SLEEP_MS = 10,
	YIELD_TICKS = 50000,                // a busy wait yields the hardware thread every ~1 ms
	// test 44: boot intro
	INTRO_VID_W = 1280u,
	INTRO_VID_H = 720u,
	INTRO_TATE_VID_W = 720u,
	INTRO_TATE_VID_H = 1280u,
	INTRO_FRAME_BYTES = 460800u,        // 320 x 180 DXT1 blocks (landscape), 180 x 320 (tate)
	INTRO_XFADE_LEN = 24,               // video -> logo crossfade, linear
	INTRO_SKIP_LEN = 12,                // crossfade length after a skip from the video
	INTRO_HOLD_LEN = 180,               // logo hold
	INTRO_BLACK_LEN = 24,               // fade to black, linear
	INTRO_HOLD_AFTER_JINGLE = 30u,      // video hold continues this many frames after the jingle ends
	INTRO_PH_XFADE = 0,
	INTRO_PH_HOLD = 1,
	INTRO_PH_BLACK = 2,
	ST_INTRO_VID = 0,
	ST_INTRO_LOGO = 1,
};

// Kept out of the enum: a value above INT_MAX made the whole enum unsigned, and with it the stick tests
// (thumb_ly > STICK_DEAD_ZONE, thumb_lx < -STICK_DEAD_ZONE) compared unsigned = any sign tilt was a direction
// (tests 1 and 1b's drift).
_Static_assert(-STICK_DEAD_ZONE < 0, "the enum must stay signed");
#define CLEAR_ARGB 0xFF000000u
#define ERROR_ARGB 0xFF600000u

#define TIMEBASE_HZ (3192000000ULL / 64) // as ibara360's xplat.h

static const XsdkVertexElement layout[] = {
	{ .usage = XSDK_USAGE_POSITION, .format = XSDK_VERTEX_FLOAT3, .offset_bytes = 0 },
	{ .usage = XSDK_USAGE_TEXCOORD, .format = XSDK_VERTEX_FLOAT2, .offset_bytes = UV_OFFSET_BYTES },
};

static XsdkShader vs;
// test 24 (lag fix): a pixel shader for the canvas and the manual (quad.frag) and one for each FILTER of the game
// picture, in FE_FILTER_* order (test 23's single shader ran every filter for every pixel: 5-15 frames a second).
enum { FRAG_PLAIN = 5, FRAGS };
typedef struct {
	const XsdkBuiltShader *built;
	uint32_t push, push_regs, sampler;
	XsdkShader ps;
} Frag;
static Frag frags[FRAGS] = {
	[FE_FILTER_NEAREST] = { &quad_near_frag, QUAD_NEAR_FRAG_PUSH, QUAD_NEAR_FRAG_PUSH_REGISTERS, QUAD_NEAR_FRAG_SAMPLER_0_0 },
	[FE_FILTER_SHARP] = { &quad_sharp_frag, QUAD_SHARP_FRAG_PUSH, QUAD_SHARP_FRAG_PUSH_REGISTERS, QUAD_SHARP_FRAG_SAMPLER_0_0 },
	[FE_FILTER_BILINEAR] = { &quad_bilin_frag, QUAD_BILIN_FRAG_PUSH, QUAD_BILIN_FRAG_PUSH_REGISTERS, QUAD_BILIN_FRAG_SAMPLER_0_0 },
	[FE_FILTER_BICUBIC] = { &quad_cubic_frag, QUAD_CUBIC_FRAG_PUSH, QUAD_CUBIC_FRAG_PUSH_REGISTERS, QUAD_CUBIC_FRAG_SAMPLER_0_0 },
	[FE_FILTER_LANCZOS] = { &quad_lanc_frag, QUAD_LANC_FRAG_PUSH, QUAD_LANC_FRAG_PUSH_REGISTERS, QUAD_LANC_FRAG_SAMPLER_0_0 },
	[FRAG_PLAIN] = { &quad_frag, QUAD_FRAG_PUSH, QUAD_FRAG_PUSH_REGISTERS, QUAD_FRAG_SAMPLER_0_0 },
};
static XsdkTexture tex[TEXTURES];
static XsdkSamplerState samp;
enum { CANVAS_W = 1280, CANVAS_H = 720, CANVAS_BUFFERS = 3 };
static XsdkTexture ctex[2][CANVAS_BUFFERS];  // [0] YOKO 1280x720, [1] TATE 720x1280 (as the player sees it)

// ---- test 44: boot intro ----
#include "intro/intro.h"

extern const unsigned char intro_bin[];

#define INTRO_MAGIC 0x494E5452u /* 'INTR' */
#define INTRO_VER 2u

struct intro_ent {
	uint32_t off, zlen, bg;
};

static const unsigned char *intro_base;
static uint32_t intro_nframes, intro_audio_frames, intro_vid_fade_start;
static uint32_t intro_vid_hx, intro_vid_hy, intro_logo_hx, intro_logo_hy;
static uint32_t intro_logo_bg;
static uint32_t intro_tate_nframes, intro_tate_fade_start, intro_tate_table_off;
static XsdkTexture intro_tex[2];
static int intro_tex_ok[2], intro_tex_cur;
static XsdkTexture intro_logo_tex;
static int intro_logo_ok;
static int16_t *intro_audio;
static unsigned char *intro_scratch;
static int intro_ready; /* 1 = ready to play */
static int intro_frame; /* frame on screen, -1 = none */
static uint64_t intro_t0;
static unsigned intro_shown, intro_dropped;
/* test 44: phase state. audio_end = header word 23 (first quiet video frame, >= fade_start) */
static uint32_t intro_audio_end;
static int intro_holding;       /* 1 = video done, holding frame fade_start-1 */
static int intro_state;         /* ST_INTRO_VID / ST_INTRO_LOGO */
static int intro_done;          /* 1 = intro finished */
static int intro_phase;         /* INTRO_PH_* in ST_INTRO_LOGO */
static int intro_logo_t;        /* frames into the current phase */
static uint64_t intro_logo_tb;  /* timebase at logo phase start (test 44 FIX 2) */
static int intro_logo_ticks;    /* 60 Hz ticks already applied in current logo phase */
static int intro_xfade_len;     /* 24, or 12 after a skip */
static int intro_frozen_phase;  /* picture drawn in INTRO_PH_BLACK */
static float intro_frozen_t;    /* its progress */
static int intro_armed;         /* fix: ignore button held from dashboard */
static int intro_skipped;       /* real skipped flag for log */
static int intro_screen;        /* SCREEN_YOKO / SCREEN_TATE_A / SCREEN_TATE_B */
static int intro_wide;          /* aspect: 1 = 16:9, 0 = 4:3 */
static XsdkShader intro_ps;     // intro.frag for alpha modulation
static XsdkBlendState b_alpha;  // blend state for crossfade/fade
static uint32_t *intro_audio_L, *intro_audio_R; // float bit patterns for XAudio callback
static float *intro_aframes;    // intro's own audio render frames (FIX 1)
enum { INTRO_QUADS = 8 };
static volatile uint32_t *intro_quads[INTRO_QUADS];
static int intro_quad_next;

// ---- sound: the board's frames go into a ring of float bit patterns, the driver's callback copies them out (it
// may not do floating point, docs/PITFALLS.md) ----

static uint32_t ring[RING];
static volatile uint32_t ring_w, ring_r;
static float *aframes;
static uint32_t driver;
static volatile uint32_t underruns, overruns;

static void play_frame(const uint32_t *context)
{
	(void)context;
	static uint32_t next, last;
	const uint32_t current = __atomic_load_n(&driver, __ATOMIC_ACQUIRE);
	if (!current)
		return;
	uint32_t *const f = (uint32_t *)(aframes + next * FRAME_CHANNELS * CHANNEL_SAMPLES);
	next = (next + 1) % AUDIO_FRAMES;
	uint32_t r = __atomic_load_n(&ring_r, __ATOMIC_RELAXED);
	const uint32_t w = __atomic_load_n(&ring_w, __ATOMIC_ACQUIRE);
	for (uint32_t i = 0; i < CHANNEL_SAMPLES; i++) {
		if (r != w) {
			last = ring[r % RING];
			r++;
		} else if (i == 0) {
			__atomic_fetch_add(&underruns, 1, __ATOMIC_RELAXED);
		}
		f[i] = last;
		f[CHANNEL_SAMPLES + i] = last;
	}
	__atomic_store_n(&ring_r, r, __ATOMIC_RELEASE);
	XAudioSubmitRenderDriverFrame(current, (const float *)f);
}

static bool start_audio(void)
{
	const uint32_t bytes = AUDIO_FRAMES * FRAME_CHANNELS * CHANNEL_SAMPLES * 4;
	aframes = MmAllocatePhysicalMemoryEx(0, bytes, PAGE_READWRITE, 0, UINT32_MAX, 0);
	if (!aframes) {
		xsdk_log_write("sound: MmAllocatePhysicalMemoryEx failed");
		return false;
	}
	memset(aframes, 0, bytes);
	const XAUDIO_RENDER_DRIVER_CLIENT client = { .callback = play_frame, .context = 0 };
	uint32_t registered = 0;
	const uint32_t result = XAudioRegisterRenderDriverClient(&client, &registered);
	if (result != ERROR_SUCCESS) {
		xsdk_log_write("sound: XAudioRegisterRenderDriverClient failed: 0x%08X", (unsigned)result);
		return false;
	}
	__atomic_store_n(&driver, registered, __ATOMIC_RELEASE);
	return true;
}

static void stop_audio(void)
{
	const uint32_t registered = __atomic_exchange_n(&driver, 0, __ATOMIC_ACQ_REL);
	if (registered)
		XAudioUnregisterRenderDriverClient(registered);
}

// ---- timing and the workers ----

static uint64_t tb_read(void)
{
	uint32_t u, l, u2;
	for (;;) {
		__asm__ volatile("mftbu %0" : "=r"(u));
		__asm__ volatile("mftbl %0" : "=r"(l));
		__asm__ volatile("mftbu %0" : "=r"(u2));
		if (u == u2)
			return (uint64_t)u << 32 | l;
	}
}

static uint32_t tb_us(uint64_t ticks)
{
	return (uint32_t)(ticks * 1000000 / TIMEBASE_HZ);
}

static uint64_t tb_from_us(uint32_t us)
{
	return (uint64_t)us * TIMEBASE_HZ / 1000000;
}

// A worker takes job n when kick reaches n and sets done to n when it has finished it. Test 5: a worker with a wake
// event sleeps on it between jobs instead of spinning (test 4: the idle gadget worker's spin on hardware thread 3 took
// half of core 1 from the video thread, 9 -> 17 ms a frame); without one (the video thread, alone on its core) it
// spins as before.
typedef struct {
	volatile uint32_t kick, done;
	volatile uint32_t alive;
	uint32_t us, max_us;                 // the worker's time on its jobs since the last stats line
	void (*job)(uint32_t n);
	HANDLE wake;                         // 0 = spin
	/* test 26: the worker's state for the stall detector */
	volatile uint32_t in_job;
	volatile uint64_t job_tb;
} Worker;

static void wait_for(volatile uint32_t *word, uint32_t value)
{
	if (__atomic_load_n(word, __ATOMIC_ACQUIRE) == value)
		return;
	uint64_t last = tb_read();
	__asm__ volatile("or 1,1,1");        // low SMT priority while spinning
	while (__atomic_load_n(word, __ATOMIC_ACQUIRE) != value) {
		if (tb_read() - last >= YIELD_TICKS) {
			NtYieldExecution();
			__asm__ volatile("or 1,1,1");
			last = tb_read();
		}
	}
	__asm__ volatile("or 2,2,2");
}

static uint32_t worker_main(void *context)
{
	Worker *w = context;
	uint32_t n = 0;
	__atomic_store_n(&w->alive, 1, __ATOMIC_RELEASE);
	// a set event is never lost (auto-reset, set after kick is stored); the timeout only guards against the unforeseen
	static const int64_t wake_timeout = -100LL * 10000; // 100 ms, in 100 ns units, relative
	for (;;) {
		if (w->wake)
			while (__atomic_load_n(&w->kick, __ATOMIC_ACQUIRE) != n + 1)
				NtWaitForSingleObjectEx(w->wake, USER_MODE, 0, &wake_timeout);
		else
			wait_for(&w->kick, n + 1);
		n++;
		/* test 26: the worker's state for the stall detector */
		w->job_tb = tb_read();
		w->in_job = 1;
		const uint64_t t = tb_read();
		w->job(n);
		const uint32_t us = tb_us(tb_read() - t);
		w->us += us;
		if (us > w->max_us)
			w->max_us = us;
		w->in_job = 0;
		__atomic_store_n(&w->done, n, __ATOMIC_RELEASE);
	}
	return 0;
}

// ---- the log file on its own thread (test 3) ----
// Test 2's stutters were log lines: a line to batrider360.log usually takes ~1.5 ms, but now and then one held the
// main loop 0.5-1.3 s (the 2 s stutter in the demo: the stats lines at frame 16800 took 1290 ms). The link wraps
// xsdk_log_write (CMakeLists.txt, -Wl,--wrap; xsdk's own "log: ..." lines from its log.c are not wrapped): once the log
// thread runs, a line goes into a ring and the log thread writes it; before that and at the exit, to the file at once.
// Nothing here allocates (ibara360 test 89: a malloc in the log path before xsdk's log lock exists hung the start).
void __real_xsdk_log_write(const char *format, ...) __attribute__((format(printf, 1, 2)));
static char log_ring[LOG_LINES][LOG_CHARS];
static uint32_t log_w, log_r, log_dropped;
static volatile uint32_t log_lock_word, log_drain_word, log_write_max;
static volatile bool log_async;

// Held ~1 us around a ring copy; a contended take yields its hardware thread each try (ibara360 test 47: a holder
// switched out on the same hardware thread must get it back at once).
static void spin_lock(volatile uint32_t *word)
{
	while (__atomic_exchange_n(word, 1, __ATOMIC_ACQUIRE))
		NtYieldExecution();
}

static void spin_unlock(volatile uint32_t *word)
{
	__atomic_store_n(word, 0, __ATOMIC_RELEASE);
}

void __wrap_xsdk_log_write(const char *format, ...)
{
	char line[LOG_CHARS];
	va_list ap;
	va_start(ap, format);
	vsnprintf(line, sizeof line - 1, format, ap);
	va_end(ap);
	if (!__atomic_load_n(&log_async, __ATOMIC_ACQUIRE)) {
		__real_xsdk_log_write("%s", line);
		return;
	}
	spin_lock(&log_lock_word);
	if (log_w - log_r < LOG_LINES) {
		memcpy(log_ring[log_w % LOG_LINES], line, sizeof line);
		log_w++;
	} else {
		log_dropped++;
	}
	spin_unlock(&log_lock_word);
}

// The ring's lines to the file, outside the ring's lock; the longest write goes into the stats (log_write_max).
static void log_drain(void)
{
	char line[LOG_CHARS];
	spin_lock(&log_drain_word);
	for (;;) {
		spin_lock(&log_lock_word);
		const bool more = log_r != log_w;
		if (more) {
			memcpy(line, log_ring[log_r % LOG_LINES], sizeof line);
			log_r++;
		}
		const uint32_t dropped = log_dropped;
		log_dropped = 0;
		spin_unlock(&log_lock_word);
		if (dropped)
			__real_xsdk_log_write("log: %u lines dropped (the ring was full)", (unsigned)dropped);
		if (!more)
			break;
		const uint64_t t = tb_read();
		__real_xsdk_log_write("%s", line);
		const uint32_t us = tb_us(tb_read() - t);
		if (us > log_write_max)
			log_write_max = us;
	}
	spin_unlock(&log_drain_word);
}

/* test 26: stall detector (defined after the workers) */
static void stall_check(void);

// ---- saved files (test 4: options, host settings, rankings) ----
// The front end hands a file over and goes on; the log thread writes it (a write to the HDD can take a second, test
// 2). A newer copy of the same file replaces one not yet written. Files live beside the .xex as batrider360_<name>.
enum { SAVE_SLOTS = 8, SAVE_MAX = 4096 };
typedef struct {
	char name[48];
	uint32_t len;
	bool full;
	uint8_t data[SAVE_MAX];
} SaveSlot;
static SaveSlot saves[SAVE_SLOTS];
static volatile uint32_t save_lock_word;
static uint32_t saves_written, saves_failed, saves_dropped;

static void save_path(char *p, size_t n, const char *name)
{
	snprintf(p, n, "game:/batrider360_%s", name);
}

static bool playing;                     // a replay plays (test 8): nothing it does is saved

static int plat_save(const char *name, const void *buf, int len)
{
	if (playing)
		return 0;
	if (len < 0 || len > SAVE_MAX || strlen(name) >= sizeof saves[0].name)
		return -1;
	spin_lock(&save_lock_word);
	int k = -1;
	for (int i = 0; i < SAVE_SLOTS && k < 0; i++)
		if (saves[i].full && !strcmp(saves[i].name, name))
			k = i;
	for (int i = 0; i < SAVE_SLOTS && k < 0; i++)
		if (!saves[i].full)
			k = i;
	if (k >= 0) {
		strcpy(saves[k].name, name);
		memcpy(saves[k].data, buf, (size_t)len);
		saves[k].len = (uint32_t)len;
		saves[k].full = true;
	} else {
		saves_dropped++;
	}
	spin_unlock(&save_lock_word);
	return k >= 0 ? 0 : -1;
}

// At the start only (the main thread, before the game runs): the whole file, or -1.
static int plat_load(const char *name, void *buf, int max)
{
	char p[96];
	save_path(p, sizeof p, name);
	FILE *f = fopen(p, "rb");
	if (!f)
		return -1;
	const int n = (int)fread(buf, 1, (size_t)max, f);
	fclose(f);
	return n;
}

static void save_drain(void)
{
	static SaveSlot s;                   // one slot copied out under the lock, written outside it
	static volatile uint32_t drain_word; // the log thread and the exit's drain never share s
	spin_lock(&drain_word);
	for (int i = 0; i < SAVE_SLOTS; i++) {
		spin_lock(&save_lock_word);
		const bool full = saves[i].full;
		if (full) {
			memcpy(&s, &saves[i], sizeof s);
			saves[i].full = false;
		}
		spin_unlock(&save_lock_word);
		if (!full)
			continue;
		char p[96];
		save_path(p, sizeof p, s.name);
		FILE *f = fopen(p, "wb");
		bool ok = f && fwrite(s.data, 1, s.len, f) == s.len;
		if (f && fclose(f))
			ok = false;
		if (ok)
			saves_written++;
		else
			saves_failed++;
		__real_xsdk_log_write("save: %s %s (%u bytes)", p, ok ? "written" : "FAILED", (unsigned)s.len);
	}
	spin_unlock(&drain_word);
}

// ---- big files (test 8: save states, replays) and file deletes, written by the log thread ----
// The data stays the caller's (a slot's buffer, the replay buffer) until the job's flag drops back to 0; the caller
// does not touch it before (big_wait).
enum { BIG_JOBS = 4 };
typedef struct {
	char name[48];
	const uint8_t *data;
	uint32_t len;
	bool del;
	volatile uint32_t *flag;
} BigJob;
static BigJob big[BIG_JOBS];
static volatile uint32_t big_full[BIG_JOBS];

static void big_wait(volatile uint32_t *flag)
{
	while (__atomic_load_n(flag, __ATOMIC_ACQUIRE))
		NtYieldExecution();
}

static void big_queue(const char *name, const uint8_t *data, uint32_t len, bool del, volatile uint32_t *flag)
{
	for (;;) {
		for (int k = 0; k < BIG_JOBS; k++)
			if (!__atomic_load_n(&big_full[k], __ATOMIC_ACQUIRE)) {
				snprintf(big[k].name, sizeof big[k].name, "%s", name);
				big[k].data = data;
				big[k].len = len;
				big[k].del = del;
				big[k].flag = flag;
				__atomic_store_n(flag, 1, __ATOMIC_RELEASE);
				__atomic_store_n(&big_full[k], 1, __ATOMIC_RELEASE);
				return;
			}
		NtYieldExecution();
	}
}

static void big_drain(void)
{
	for (int k = 0; k < BIG_JOBS; k++) {
		if (!__atomic_load_n(&big_full[k], __ATOMIC_ACQUIRE))
			continue;
		BigJob *j = &big[k];
		char p[96];
		save_path(p, sizeof p, j->name);
		bool ok;
		if (j->del) {
			ok = remove(p) == 0;
		} else {
			FILE *f = fopen(p, "wb");
			ok = f && fwrite(j->data, 1, j->len, f) == j->len;
			if (f && fclose(f))
				ok = false;
		}
		if (ok)
			saves_written++;
		else
			saves_failed++;
		__real_xsdk_log_write("save: %s %s (%u bytes)", p, ok ? (j->del ? "deleted" : "written") :
			(j->del ? "NOT deleted" : "FAILED"), (unsigned)j->len);
		__atomic_store_n(j->flag, 0, __ATOMIC_RELEASE);
		__atomic_store_n(&big_full[k], 0, __ATOMIC_RELEASE);
	}
}

// ---- the manual on the screen (test 8): batrider360_manual.bin (tools/mkmanual.py) beside the .xex ----
// Every page as RGB565 at two sizes (YOKO 488x720, two side by side; TATE 720x1064, one across the turned TV), each
// zlib-packed alone. The front end says which pages it wants (out.manual); the log thread reads and unpacks them into
// the texture the main loop does not show, then hands it over (man_done = which buffer | what it holds).
enum {
	MAN_YW = 488, MAN_YH = 720, MAN_TW = 720, MAN_TH = 1064, MAN_GAP = 8, MAN_TEX_YW = 1024,
	MAN_SPREAD = 2 * MAN_YW + MAN_GAP, MAN_LANGS = 2, MAN_PAGES = 128,
	MAN_ZMAX = 2 * 1024 * 1024,                  // test 9: 512 KB refused test 8's file (a TATE page packs to 812 KB)
	MAN_NONE = 0x3FFFFFFF,
};
static XsdkTexture mtex[2][2];                   // [0 YOKO spread 1024x720, 1 TATE page 720x1064][buffer]
static uint32_t man_count[MAN_LANGS];
static uint32_t man_off[MAN_LANGS][MAN_PAGES][2], man_len[MAN_LANGS][MAN_PAGES][2];
static volatile uint32_t man_want = MAN_NONE;    // lang << 16 | tate << 15 | first page
static volatile uint32_t man_done = MAN_NONE;    // buffer << 30 | the man_want it holds
// (test 8's big buffers come from the heap at the start, big_buffers: in .bss they made the .xex 23 MB longer)
static uint32_t *man_stage;                      // MAN_TW * MAN_TH >= MAN_TEX_YW * MAN_YH
static uint8_t *man_px;                          // MAN_TW * MAN_TH * 2
static uint8_t *man_z;                           // MAN_ZMAX
static uint8_t man_work[SNAP_ZWORK_INFLATE];

/* test 34 (user): website viewer */
enum { WEB_TEX_N = 12, WEB_WANT_N = 12, WEB_JPG_MAX = 1024 * 1024 }; /* test 37 (user): TATE 5 rows x 2 cols */
enum { WEB_QUADS_N = 15 }; /* test 37 (user): 10 tiles + 4 frame + 1 box */
static XsdkTexture wtex[WEB_TEX_N];
static uint8_t *web_head_buf;            /* WEB_HEAD_MAX, kept (web.c copies; the service reads the table from the buffer) */
static uint32_t web_head_n, web_file_n;
static uint8_t *web_jpg;                 /* WEB_JPG_MAX read buffer */
static uint32_t *web_px;                 /* WEB_W * WEB_H decode/upload buffer */
static volatile uint32_t web_want_lock;
static uint32_t web_want_off[WEB_WANT_N], web_want_len[WEB_WANT_N];
static int web_want_n;
static volatile uint32_t web_slot_tile[WEB_TEX_N]; /* 0 = none, else tile offset */
static uint32_t web_slot_age[WEB_TEX_N]; /* frames since last drawn */
static uint8_t web_fail[1024];           /* 1 bit-ish per tile (ntiles <= 1024) */
static int web_shown_n;
static XsdkTexture web_amber;            /* 4x4 0xFFFFD000 for link frame */
static XsdkTexture webhelp_page_tex, webhelp_art_tex; /* test 35 (user) */
static int webhelp_ok; /* test 35 (user) */
static volatile uint32_t *web_quads[4][WEB_QUADS_N]; /* ring of 4 frames x WEB_QUADS_N quads */
static int web_quad_frame;
static int web_tex_ok;

static uint32_t rd_be32(const uint8_t *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

// At the start: the file's table (the pages are read when shown).
static void man_open(void)
{
	FILE *f = man_stage ? fopen("game:/batrider360_manual.bin", "rb") : NULL;
	if (!f) {
		xsdk_log_write("manual: game:/batrider360_manual.bin not found (MANUAL says so)");
		return;
	}
	uint8_t h[16];
	// test 9: the log says which check refused the file (test 8 only said "not a manual file of this version")
	const char *why = NULL;
	if (fread(h, 1, 16, f) != 16 || memcmp(h, "BRMN", 4))
		why = "no BRMN header";
	else if (rd_be32(h + 4) != 1)
		why = "another file version";
	for (int l = 0; !why && l < MAN_LANGS; l++) {
		man_count[l] = rd_be32(h + 8 + 4 * l);
		if (man_count[l] > MAN_PAGES)
			why = "too many pages";
	}
	char bad[64];
	for (int l = 0; !why && l < MAN_LANGS; l++)
		for (uint32_t p = 0; !why && p < man_count[l]; p++)
			for (int s = 0; !why && s < 2; s++) {
				uint8_t e[8];
				if (fread(e, 1, 8, f) != 8) {
					why = "the page table is cut short";
					break;
				}
				man_off[l][p][s] = rd_be32(e);
				man_len[l][p][s] = rd_be32(e + 4);
				if (man_len[l][p][s] > MAN_ZMAX) {
					snprintf(bad, sizeof bad, "%s page %u (%s) packs to %u bytes, over %u", l ? "JA" : "EN",
						(unsigned)p + 1, s ? "TATE" : "YOKO", (unsigned)man_len[l][p][s], (unsigned)MAN_ZMAX);
					why = bad;
				}
			}
	fclose(f);
	if (why) {
		man_count[0] = man_count[1] = 0;
		xsdk_log_write("manual: batrider360_manual.bin refused: %s", why);
		return;
	}
	fe_manual_pages((int)man_count[0], (int)man_count[1]);
	xsdk_log_write("manual: EN %u pages, JA %u pages", (unsigned)man_count[0], (unsigned)man_count[1]);
}

/* test 34 (user): website viewer file */
static void web_open_file(void)
{
	FILE *f;
	long sz;
	uint32_t n, file_n, ndocs = 0, ntiles = 0;

	web_head_n = web_file_n = 0;
	if (!web_tex_ok || !web_head_buf || !web_jpg || !web_px) {
		xsdk_log_write("web: viewer unavailable, not opening file");
		return;
	}
	f = fopen("game:/batrider360_web.bin", "rb");
	if (!f) {
		xsdk_log_write("web: game:/batrider360_web.bin not found");
		return;
	}
	if (fseek(f, 0, SEEK_END) == 0) {
		sz = ftell(f);
		file_n = sz > 0 ? (uint32_t)sz : 0;
	} else
		file_n = 0;
	if (fseek(f, 0, SEEK_SET) != 0)
		file_n = 0;
	n = file_n < WEB_HEAD_MAX ? file_n : WEB_HEAD_MAX;
	if (!n || fread(web_head_buf, 1, n, f) != n) {
		fclose(f);
		xsdk_log_write("web: could not read batrider360_web.bin");
		return;
	}
	fclose(f);
	web_head_n = n;
	web_file_n = file_n;
	if (web_load(web_head_buf, n, file_n)) {
		ndocs = (uint32_t)web_head_buf[8] << 24 | (uint32_t)web_head_buf[9] << 16 |
			(uint32_t)web_head_buf[10] << 8 | web_head_buf[11];
		ntiles = (uint32_t)web_head_buf[16] << 24 | (uint32_t)web_head_buf[17] << 16 |
			(uint32_t)web_head_buf[18] << 8 | web_head_buf[19];
		xsdk_log_write("web: %u docs, %u tiles", (unsigned)ndocs, (unsigned)ntiles);
	} else {
		xsdk_log_write("web: %s", web_why());
	}
}

// On the log thread: the wanted pages into the hidden texture.
static void man_service(void)
{
	static FILE *f;
	const uint32_t want = __atomic_load_n(&man_want, __ATOMIC_ACQUIRE);
	const uint32_t done = __atomic_load_n(&man_done, __ATOMIC_ACQUIRE);
	if (want == MAN_NONE || want == (done & MAN_NONE))
		return;
	const uint32_t lang = want >> 16 & 1, tate = want >> 15 & 1, first = want & 0x7FFF;
	const uint32_t w = tate ? MAN_TW : MAN_YW, h = tate ? MAN_TH : MAN_YH, tw = tate ? MAN_TW : MAN_TEX_YW;
	if (!f)
		f = fopen("game:/batrider360_manual.bin", "rb");
	const uint64_t t = tb_read();
	for (uint32_t i = 0; i < tw * h; i++)
		man_stage[i] = 0xFF000000u;
	for (uint32_t k = 0; k < (tate ? 1u : 2u); k++) {
		const uint32_t p = first + k;
		if (!f || p >= man_count[lang])
			continue;
		const uint32_t n = man_len[lang][p][tate];
		if (fseek(f, (long)man_off[lang][p][tate], SEEK_SET) || fread(man_z, 1, n, f) != n ||
			snap_unpack(man_z, n, man_px, MAN_TW * MAN_TH * 2, man_work, sizeof man_work) != w * h * 2) {
			__real_xsdk_log_write("manual: page %u (%s) did not read", (unsigned)p + 1, lang ? "JA" : "EN");
			continue;
		}
		uint32_t *d = man_stage + k * (MAN_YW + MAN_GAP);
		for (uint32_t y = 0; y < h; y++)
			for (uint32_t x = 0; x < w; x++) {
				const uint32_t c = (uint32_t)man_px[(y * w + x) * 2] << 8 | man_px[(y * w + x) * 2 + 1];
				d[y * tw + x] = 0xFF000000u | ((c >> 11) * 255 / 31) << 16 | ((c >> 5 & 63) * 255 / 63) << 8 |
					(c & 31) * 255 / 31;
			}
	}
	const uint32_t b = done == MAN_NONE ? 0 : (done >> 30 ^ 1) & 1;
	xsdk_texture_upload(&mtex[tate][b], 0, man_stage, tw * 4);
	__atomic_store_n(&man_done, b << 30 | want, __ATOMIC_RELEASE);
	__real_xsdk_log_write("manual: %s page %u%s shown (%u ms)", lang ? "JA" : "EN", (unsigned)first + 1,
		tate ? "" : " and the next", (unsigned)(tb_us(tb_read() - t) / 1000));
}

/* test 34 (user): website viewer - at most ONE tile per pass */
static void web_service(void)
{
	static FILE *f;
	uint32_t want_off[WEB_WANT_N], want_len[WEB_WANT_N];
	int want_n, i, j, slot = -1, found = -1;
	uint32_t off = 0, len = 0, ndocs, nlinks, ntiles, tbase;
	uint64_t t;

	if (!web_head_n || !web_ok())
		return;
	/* copy wanted list */
	spin_lock(&web_want_lock);
	want_n = web_want_n;
	if (want_n > WEB_WANT_N) want_n = WEB_WANT_N;
	for (i = 0; i < want_n; i++) { want_off[i] = web_want_off[i]; want_len[i] = web_want_len[i]; }
	spin_unlock(&web_want_lock);
	if (want_n <= 0)
		return;
	ndocs = rd_be32(web_head_buf + 8);
	nlinks = rd_be32(web_head_buf + 12);
	ntiles = rd_be32(web_head_buf + 16);
	tbase = 32 + ndocs * 32 + nlinks * 16;
	/* first wanted tile not cached and not failed */
	for (i = 0; i < want_n; i++) {
		int cached = 0;
		uint32_t ti;
		if (!want_off[i] || !want_len[i])
			continue;
		for (j = 0; j < WEB_TEX_N; j++)
			if (__atomic_load_n(&web_slot_tile[j], __ATOMIC_SEQ_CST) == want_off[i]) { cached = 1; break; }
		if (cached)
			continue;
		found = -1;
		for (ti = 0; ti < ntiles && ti < 1024; ti++) {
			const uint8_t *tp = web_head_buf + tbase + ti * 8;
			if (rd_be32(tp) == want_off[i]) { found = (int)ti; break; }
		}
		if (found < 0 || web_fail[found])
			continue;
		off = want_off[i];
		len = want_len[i];
		break;
	}
	if (!off || !len || found < 0)
		return;
	/* pick a slot: never wanted; a free slot (tile 0) first, else greatest age, age >= 4 */
	for (i = 0; i < WEB_TEX_N; i++) {
		uint32_t t0 = __atomic_load_n(&web_slot_tile[i], __ATOMIC_SEQ_CST);
		uint32_t age;
		int in_want = 0;
		for (j = 0; j < want_n; j++)
			if (want_off[j] && want_off[j] == t0) { in_want = 1; break; }
		if (in_want)
			continue;
		age = __atomic_load_n(&web_slot_age[i], __ATOMIC_SEQ_CST);
		if (age < 4)
			continue;
		if (t0 == 0) { slot = i; break; }
		if (slot < 0 || age > __atomic_load_n(&web_slot_age[slot], __ATOMIC_SEQ_CST))
			slot = i;
	}
	if (slot < 0)
		return;
	if (len > WEB_JPG_MAX) { web_fail[found] = 1; __real_xsdk_log_write("web: tile %u decode failed", (unsigned)found); return; }
	t = tb_read();
	__atomic_store_n(&web_slot_tile[slot], 0, __ATOMIC_SEQ_CST);
	if (__atomic_load_n(&web_slot_age[slot], __ATOMIC_SEQ_CST) < 4)
		return;
	if (!f) f = fopen("game:/batrider360_web.bin", "rb");
	if (!f || fseek(f, (long)off, SEEK_SET) != 0 || fread(web_jpg, 1, len, f) != len) {
		web_fail[found] = 1;
		__real_xsdk_log_write("web: tile %u read failed", (unsigned)found);
		if (f) { fclose(f); f = NULL; }
		return;
	}
	if (!webjpeg_argb(web_jpg, len, web_px, WEB_W, WEB_H)) {
		web_fail[found] = 1;
		__real_xsdk_log_write("web: tile %u decode failed", (unsigned)found);
		return;
	}
	xsdk_texture_upload(&wtex[slot], 0, web_px, WEB_W * 4);
	__atomic_store_n(&web_slot_tile[slot], off, __ATOMIC_SEQ_CST);
	if (web_shown_n < 20) {
		web_shown_n++;
		__real_xsdk_log_write("web: tile %u shown (%u ms)", (unsigned)found, (unsigned)(tb_us(tb_read() - t) / 1000));
	}
}

static uint32_t log_main(void *context)
{
	(void)context;
	for (;;) {
		log_drain();
		save_drain();
		big_drain();
		man_service();
		web_service(); /* test 34 (user) */
		stall_check();
		xsdk_thread_sleep(LOG_SLEEP_MS);
	}
	return 0;
}

static void start_log_thread(void)
{
	HANDLE h;
	const NTSTATUS st = xsdk_thread_create_on(&h, WORKER_STACK, log_main, NULL, LOG_THREAD);
	if (!NT_SUCCESS(st)) {
		xsdk_log_write("log thread: xsdk_thread_create_on failed: 0x%08X (lines stay on the main thread)", (unsigned)st);
		return;
	}
	NtClose(h);
	xsdk_log_write("log thread: running on hardware thread %u", (unsigned)LOG_THREAD);
	__atomic_store_n(&log_async, true, __ATOMIC_RELEASE);
}

// At the exit: the lines still in the ring, then the file at once again.
static void stop_log_thread(void)
{
	__atomic_store_n(&log_async, false, __ATOMIC_RELEASE);
	log_drain();
	save_drain();                        // a file the front end handed over in the last frames
	big_drain();
}

// ---- test 26: CPU faults ----
/* test 26: the fault handler (ibara360's, proven on the console): log the fault and end the title */
enum { ORDINAL_SET_HANDLER = 0x36D, PCR_STACK_BASE = 0x70, PCR_STACK_END = 0x74 };
typedef uint32_t (*SetHandler)(uint32_t first, uint32_t handler);
static volatile uint32_t in_fault;
/* test 26: where the main loop is, for the stall detector and the fault handler */
static volatile uint32_t dbg_at, dbg_frame;
/* test 32 (user): FPS COUNTER (shown / emulated, last whole second) */
static volatile unsigned fps_shown_n, fps_emu_n, fps_emu_cnt, fps_flips0;
static uint64_t fps_t0;
static int fps_ready;
static const char *main_at_name(void);
static uint32_t hw_thread(void)
{
	return xsdk_thread_hardware_thread();   /* test 26 review: as ibara360's my_thread (no mfspr PIR in user mode) */
}

static uint32_t pcr_word(unsigned off)
{
	uint32_t r13;
	__asm__ volatile("mr %0, 13" : "=r"(r13));
	return *(volatile uint32_t *)(uintptr_t)(r13 + off);
}

static int32_t fault_handler(uint32_t first, uint32_t second, uint32_t third, uint32_t fourth)
{
	const uint32_t *ptrs = (const uint32_t *)(uintptr_t)first;
	const uint32_t *rec, *ctx;
	uint32_t base = pcr_word(PCR_STACK_BASE), end = pcr_word(PCR_STACK_END), lo, hi, fp, k;

	(void)second;
	(void)third;
	(void)fourth;
	if (__atomic_exchange_n(&in_fault, 1, __ATOMIC_ACQUIRE))
		return 0; /* a fault inside the handler passes on */
	/* test 26: get the ring's pending lines into the file first */
	__atomic_store_n(&log_async, false, __ATOMIC_RELEASE);
	/* test 26 review: a lock held by this very thread (the fault inside a ring copy or a drain) never comes free:
	 * wait ~50 ms for another holder, then drain only if both locks are free */
	for (int i = 0; i < 50 && (log_drain_word || log_lock_word); i++)
		xsdk_thread_sleep(1);
	if (!log_drain_word && !log_lock_word)
		log_drain();
	rec =(const uint32_t *)(uintptr_t)ptrs[0];
	ctx = (const uint32_t *)(uintptr_t)ptrs[1];
	__real_xsdk_log_write("FAULT: code %08X at %08X, %u parameters %08X %08X, hardware thread %u", (unsigned)rec[0],
		(unsigned)rec[3], (unsigned)rec[4], (unsigned)rec[5], (unsigned)rec[6], (unsigned)hw_thread());
	__real_xsdk_log_write("FAULT: IAR %08X LR %08X R1 %08X R3 %08X R4 %08X R5 %08X R31 %08X CR %08X", (unsigned)ctx[2],
		(unsigned)ctx[3], (unsigned)ctx[6 + 2 * 1 + 1], (unsigned)ctx[6 + 2 * 3 + 1],
		(unsigned)ctx[6 + 2 * 4 + 1], (unsigned)ctx[6 + 2 * 5 + 1], (unsigned)ctx[6 + 2 * 31 + 1],
		(unsigned)ctx[0x118 / 4]);
	__real_xsdk_log_write("FAULT: main loop at %s (frame %u); %s", main_at_name(), (unsigned)dbg_frame, fe_diag_line());
	lo = base < end ? base : end;
	hi = base < end ? end : base;
	fp = ctx[6 + 2 * 1 + 1];
	for (k = 0; k < 16 && fp >= lo && fp + 8 <= hi; k++) {
		const uint32_t next = *(const volatile uint32_t *)(uintptr_t)fp;
		if (next < lo || next + 8 > hi || next <= fp)
			break;
		__real_xsdk_log_write("FAULT: frame %u at %08X returns to %08X", (unsigned)k, (unsigned)fp,
			(unsigned)*(const volatile uint32_t *)(uintptr_t)(next + 4));
		fp = next;
	}
	__real_xsdk_log_write("FAULT: ending the title (the console goes back to the dashboard)");
	XamLoaderTerminateTitle();
	return 0;
}

static void fault_init(void)
{
	HANDLE kernel = 0;
	SetHandler set = NULL;

	if (XexGetModuleHandle("xboxkrnl.exe", &kernel) != 0 ||
	    XexGetProcedureAddress(kernel, ORDINAL_SET_HANDLER, (void **)&set) < 0 || !set) {
		xsdk_log_write("faults: no RtlSetVectoredExceptionHandler, a fault ends the title unlogged");
		return;
	}
	set((uint32_t)(uintptr_t)fault_handler, (uint32_t)(uintptr_t)fault_handler);
	xsdk_log_write("faults: handler set");
}

static bool start_worker(Worker *w, void (*job)(uint32_t), uint32_t hardware_thread, const char *name, bool sleeps)
{
	w->job = job;
	if (sleeps) {
		const NTSTATUS e = NtCreateEvent(&w->wake, NULL, SYNCHRONIZATION_EVENT, 0);
		if (!NT_SUCCESS(e)) {
			xsdk_log_write("%s thread: NtCreateEvent failed: 0x%08X (it spins between jobs)", name, (unsigned)e);
			w->wake = 0;
		}
	}
	HANDLE h;
	const NTSTATUS st = xsdk_thread_create_on(&h, WORKER_STACK, worker_main, w, hardware_thread);
	if (!NT_SUCCESS(st)) {
		xsdk_log_write("%s thread: xsdk_thread_create_on failed: 0x%08X", name, (unsigned)st);
		return false;
	}
	NtClose(h);
	const uint64_t t0 = tb_read();
	while (!__atomic_load_n(&w->alive, __ATOMIC_ACQUIRE))
		if (tb_us(tb_read() - t0) > 1000000) {
			xsdk_log_write("%s thread: did not start", name);
			return false;
		}
	xsdk_log_write("%s thread: running on hardware thread %u, %s between jobs", name, (unsigned)hardware_thread,
		w->wake ? "sleeps" : "spins");
	return true;
}

// Waits until *word == value; the time spent goes to *waited (test 5: every wait for a worker is counted; test 4's
// stats missed the one before the copies, the one that held the main loop).
static void timed_wait(volatile uint32_t *word, uint32_t value, uint32_t *waited)
{
	const uint64_t t = tb_read();
	wait_for(word, value);
	*waited += tb_us(tb_read() - t);
}

// Job n, once job n - 1 is done (the time spent waiting goes to *waited).
static void hand_over(Worker *w, uint32_t n, uint32_t *waited)
{
	timed_wait(&w->done, n - 1, waited);
	__atomic_store_n(&w->kick, n, __ATOMIC_RELEASE);
	if (w->wake)
		NtSetEvent(w->wake, NULL);
}

// The board's 800 samples of a frame, as floats, stretched to 800 +- up to 4 so the queue stays at RING_TARGET:
// the display runs at 59.94 Hz, not 60, so 800 a frame came up ~48 samples a second short and the queue ran dry
// (test 1b: 140 underruns = 5 ms holes). 0.5% at most = no audible pitch change. Starts with RING_TARGET of silence.
// Test 3: below a quarter of RING_TARGET (only after a stall: it has run dry or nearly) it is filled with silence back
// to RING_TARGET at once; the 4 samples a frame took ~10 s to rebuild it (test 2: underruns at every run start).
static uint32_t reprimes;

static void push_audio(const int16_t *s)
{
	static bool primed;
	static float avg = RING_TARGET;
	uint32_t w = __atomic_load_n(&ring_w, __ATOMIC_RELAXED);
	const uint32_t r = __atomic_load_n(&ring_r, __ATOMIC_ACQUIRE);
	if (!primed || w - r < RING_TARGET / 4) {
		if (primed)
			reprimes++;
		const uint32_t add = RING_TARGET - (w - r);
		for (uint32_t i = 0; i < add; i++)
			ring[(w + i) % RING] = 0; // +0.0f
		w += add;
		avg = RING_TARGET;
		primed = true;
	}
	const uint32_t fill = w - r;
	if (fill > RING - BR_AUDIO_PER_FRAME - 8) {
		overruns++;
		return;
	}
	avg += ((float)fill - avg) * (1.0f / 16.0f);
	int adj = (int)((RING_TARGET - avg) * (1.0f / 128.0f));
	adj = adj < -4 ? -4 : adj > 4 ? 4 : adj;
	const int n = BR_AUDIO_PER_FRAME + adj;
	const float step = (float)(BR_AUDIO_PER_FRAME - 1) / (float)(n - 1);
	for (int i = 0; i < n; i++) {
		const float p = i * step;
		int k = (int)p;
		if (k > BR_AUDIO_PER_FRAME - 2)
			k = BR_AUDIO_PER_FRAME - 2;
		const float f = p - k;
		const float v = (s[k] + (s[k + 1] - s[k]) * f) * (0.9f / 32768.0f);
		uint32_t bits;
		memcpy(&bits, &v, 4);
		ring[w % RING] = bits;
		w++;
	}
	__atomic_store_n(&ring_w, w, __ATOMIC_RELEASE);
}

// ---- pictures ----

static void write_gpu(volatile uint32_t *memory, const void *data, uint32_t size_bytes)
{
	for (uint32_t i = 0; i < size_bytes / 4; i++) {
		uint32_t word;
		memcpy(&word, (const uint8_t *)data + i * 4, 4);
		memory[i] = word;
	}
	xsdk_gpu_invalidate(xsdk_gpu_address(memory), size_bytes);
}

// Test 4: the host menu's SCREEN. YOKO = the game upright (ROT270) in the middle of an upright TV, 540x720 at 720p
// (3:4, the full height), the gadgets beside it. TATE A / TATE B = a TV on its side, its top edge on the player's left
// / right: the board's own picture unturned (A) or turned half round (B), 960x720 (3x), the gadgets in the 160-pixel
// strips above and below the game as the player sees it. quads[screen] = the gadget canvas (whole screen). uv = (u
// along the texture's x, v along its y); the corners go top left, top right, bottom left, bottom left, top right,
// bottom right (on the framebuffer).
// Test 10 (user: ibara360's 4:3 support and picture resizing): the game's quad is made each frame from GENERAL
// SCREEN's PICTURE SIZE (INTEGER / FULL / CUSTOM) and ASPECT RATIO (a 4:3 display shows the 1280x720 picture squeezed
// to 4:3: a square is 4/3 as many pixels across); the manual's quads exist for both shapes.
enum { SCREEN_YOKO, SCREEN_TATE_A, SCREEN_TATE_B, SCREENS };
enum { GAME_QUADS = 8 };                      // written in turn (a frame's change), the GPU reads at most BUFFERS back
static volatile uint32_t *quads[SCREENS];
static volatile uint32_t *gquads[GAME_QUADS];
static volatile uint32_t *mquads[2][SCREENS]; // test 8: the manual's pages; test 10: [wide]
static const float uv_canvas[SCREENS][4][2] = {
	{ { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } },
	// TATE A: the framebuffer's top edge is the player's left, its right edge the player's top. The canvas is drawn the
	// way the player sees it (720 across, 1280 down): framebuffer x = 1279 - canvas y, framebuffer y = canvas x.
	{ { 0, 1 }, { 0, 0 }, { 1, 1 }, { 1, 0 } },
	{ { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } },    // TATE B: the same turned half round
};
// the game: YOKO's top left = board (319, 0), top right = (319, 239), bottom left = (0, 0); TATE A the board's picture
// as it comes (its x = the player's up); TATE B turned half round
static const float uv_game[SCREENS][4][2] = {
	{ { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } },
	{ { 0, 0 }, { 1, 0 }, { 0, 1 }, { 1, 1 } },
	{ { 1, 1 }, { 0, 1 }, { 1, 0 }, { 0, 0 } },
};

static void put_quad(volatile uint32_t *q, const float r[4], uint32_t width, uint32_t height, const float uv[4][2])
{
	const float cx0 = r[0] / width * 2 - 1, cx1 = r[1] / width * 2 - 1;
	const float cy0 = 1 - r[2] / height * 2, cy1 = 1 - r[3] / height * 2;
	const float v[QUAD_VERTICES][VERTEX_FLOATS] = {
		{ cx0, cy0, 0, uv[0][0], uv[0][1] }, { cx1, cy0, 0, uv[1][0], uv[1][1] }, { cx0, cy1, 0, uv[2][0], uv[2][1] },
		{ cx0, cy1, 0, uv[2][0], uv[2][1] }, { cx1, cy0, 0, uv[1][0], uv[1][1] }, { cx1, cy1, 0, uv[3][0], uv[3][1] },
	};
	write_gpu(q, v, sizeof v);
}

// A rectangle as the player sees it (centre cx, cy, size w x h in square units: the screen's height is its own
// pixels) -> framebuffer pixels r = { x0, x1, y0, y1 }. xs = framebuffer pixels a square unit across (4:3: 4/3).
// TATE A: the player's right = the framebuffer's down, the player's down = its left; TATE B the other way round.
static void player_rect(int screen, uint32_t width, uint32_t height, float xs, float cx, float cy, float w, float h,
	float r[4])
{
	const float px0 = cx - w / 2, px1 = cx + w / 2, py0 = cy - h / 2, py1 = cy + h / 2;
	if (screen == SCREEN_YOKO) {
		r[0] = px0 * xs; r[1] = px1 * xs; r[2] = py0; r[3] = py1;
	} else if (screen == SCREEN_TATE_A) {
		r[0] = width - py1 * xs; r[1] = width - py0 * xs; r[2] = px0; r[3] = px1;
	} else {
		r[0] = py0 * xs; r[1] = py1 * xs; r[2] = height - px1; r[3] = height - px0;
	}
}

// the player's view of the screen in square units (pw across, ph down)
static void player_view(int screen, uint32_t width, uint32_t height, float xs, float *pw, float *ph)
{
	*pw = screen == SCREEN_YOKO ? width / xs : (float)height;
	*ph = screen == SCREEN_YOKO ? (float)height : width / xs;
}

static bool gcoop_credit;                  // test 37 (user): P2 joined an ORIGINAL credit, stays on until the credit ends
static bool gadgets_ok;                    // test 37 (user): gadgets_init() succeeded

// The game's place this frame (GENERAL SCREEN): FULL = the 3:4 picture as large as the screen holds; INTEGER = the
// board's 240x320 at the largest whole multiple; CUSTOM = FULL's at SIZE x X / Y SIZE, its centre moved by X / Y
// POSITION (720ths of the screen's height, as the player sees the game; ibara360's alone_layout).
// Test 37 (user): GADGETS on in 4:3 YOKO centres the game in gad_game_rect[layout] (canvas px mapped to player units
// with the same scale the canvas quad uses: canvas x / 1280 * pw, canvas y / 720 * ph) instead of the whole view.
static void game_rect(const FeOut *o, uint32_t width, uint32_t height, float r[4])
{
	const float xs = o->wide ? 1.0f : 4.0f / 3.0f;
	float pw, ph, w, h, aw, ah, cx, cy;
	player_view(o->screen, width, height, xs, &pw, &ph);
	aw = pw;
	ah = ph;
	cx = pw / 2;
	cy = ph / 2;
	if (gadgets_ok && o->gadgets && !o->wide && o->screen == SCREEN_YOKO) {
		const int gcoop = gcoop_credit && o->original && !o->chase_credit ? 1 : 0;
		const int layout = gadgets_layout(0, 0, o->original != 0, gcoop);
		const int16_t *gr = gad_game_rect[layout];
		const float rx = gr[0] / 1280.0f * pw;
		const float ry = gr[1] / 720.0f * ph;
		aw = gr[2] / 1280.0f * pw;
		ah = gr[3] / 720.0f * ph;
		cx = rx + aw / 2;
		cy = ry + ah / 2;
	}
	if (o->picture == FE_PIC_INTEGER) {
		int k = (int)(ah / 320) < (int)(aw / 240) ? (int)(ah / 320) : (int)(aw / 240);
		k = k < 1 ? 1 : k;
		w = 240.0f * k;
		h = 320.0f * k;
	} else {
		h = ah;
		w = h * 3 / 4;
		if (w > aw) {
			w = aw;
			h = w * 4 / 3;
		}
	}
	if (o->picture == FE_PIC_CUSTOM) {
		const float u = height / 720.0f;
		w *= o->pic_size / 1000.0f * (o->pic_sx / 1000.0f);
		h *= o->pic_size / 1000.0f * (o->pic_sy / 1000.0f);
		cx += o->pic_x * u;
		cy += o->pic_y * u;
	}
	player_rect(o->screen, width, height, xs, cx, cy, w, h, r);
}

static void make_quads(uint32_t width, uint32_t height)
{
	const float full[4] = { 0, (float)width, 0, (float)height };
	for (int sc = 0; sc < SCREENS; sc++)
		put_quad(quads[sc], full, width, height, uv_canvas[sc]);
	// test 8, the manual: YOKO a spread of two pages (984x720 of the 1024x720 texture) in the middle; TATE one page
	// (720x1064, as the player sees it, turned as the canvas is) in the middle of the turned screen. Test 10: on a 4:3
	// display made smaller to fit (984 or 1064 square units do not)
	const float mu = (float)MAN_SPREAD / MAN_TEX_YW;
	const float muv[SCREENS][4][2] = {
		{ { 0, 0 }, { mu, 0 }, { 0, 1 }, { mu, 1 } }, { { 0, 1 }, { 0, 0 }, { 1, 1 }, { 1, 0 } },
		{ { 1, 0 }, { 1, 1 }, { 0, 0 }, { 0, 1 } },
	};
	for (int wide = 0; wide < 2; wide++)
		for (int sc = 0; sc < SCREENS; sc++) {
			const float xs = wide ? 1.0f : 4.0f / 3.0f;
			float pw, ph, w = sc == SCREEN_YOKO ? MAN_SPREAD : MAN_TW, h = sc == SCREEN_YOKO ? MAN_YH : MAN_TH, r[4];
			player_view(sc, width, height, xs, &pw, &ph);
			const float k = pw / w < ph / h ? pw / w : ph / h;
			if (k < 1) {
				w *= k;
				h *= k;
			}
			player_rect(sc, width, height, xs, pw / 2, ph / 2, w, h, r);
			put_quad(mquads[wide][sc], r, width, height, muv[sc]);
		}
}

static bool make_video(void)
{
	NTSTATUS st = xsdk_shader_load(&vs, quad_vert.container, quad_vert.container_bytes);
	if (NT_SUCCESS(st))
		for (int f = 0; f < FRAGS && NT_SUCCESS(st); f++)
			st = xsdk_shader_load(&frags[f].ps, frags[f].built->container, frags[f].built->container_bytes);
	if (NT_SUCCESS(st))
		st = xsdk_shader_set_vertex_layout(&vs, layout, sizeof layout / sizeof layout[0], (const uint32_t[]){ STRIDE_BYTES });
	if (!NT_SUCCESS(st)) {
		xsdk_log_write("video: loading the shaders failed: 0x%08X", (unsigned)st);
		return false;
	}
	for (int t = 0; t < TEXTURES; t++) {
		st = xsdk_texture_create(&tex[t], XSDK_FORMAT_A8R8G8B8, TEX_W, TEX_H, 1, true);
		if (!NT_SUCCESS(st)) {
			xsdk_log_write("video: xsdk_texture_create failed: 0x%08X", (unsigned)st);
			return false;
		}
	}
	const XsdkSampler s = { .mag_filter = XSDK_FILTER_LINEAR, .min_filter = XSDK_FILTER_LINEAR,
		.mip_filter = XSDK_FILTER_POINT, .address_u = XSDK_ADDRESS_CLAMP, .address_v = XSDK_ADDRESS_CLAMP };
	xsdk_texture_sampler_state(&samp, &s);
	volatile uint32_t **all[SCREENS * 3 + GAME_QUADS];
	int na = 0;
	for (int s = 0; s < SCREENS; s++) {
		all[na++] = &quads[s];
		all[na++] = &mquads[0][s];
		all[na++] = &mquads[1][s];
	}
	for (int k = 0; k < GAME_QUADS; k++)
		all[na++] = &gquads[k];
	for (int k = 0; k < na; k++)
		if (!(*all[k] = xsdk_gpu_alloc(QUAD_VERTICES * STRIDE_BYTES))) {
			xsdk_log_write("video: xsdk_gpu_alloc failed");
			return false;
		}
	for (int k = 0; k < 2; k++) {
		st = xsdk_texture_create(&mtex[0][k], XSDK_FORMAT_A8R8G8B8, MAN_TEX_YW, MAN_YH, 1, true);
		if (NT_SUCCESS(st))
			st = xsdk_texture_create(&mtex[1][k], XSDK_FORMAT_A8R8G8B8, MAN_TW, MAN_TH, 1, true);
		if (!NT_SUCCESS(st)) {
			xsdk_log_write("video: the manual's texture: xsdk_texture_create failed: 0x%08X", (unsigned)st);
			return false;
		}
	}
	// the gadget canvases, two of each (one drawn while the other is shown): YOKO 1280x720, TATE 720x1280
	for (int k = 0; k < CANVAS_BUFFERS; k++) {
		st = xsdk_texture_create(&ctex[0][k], XSDK_FORMAT_A8R8G8B8, CANVAS_W, CANVAS_H, 1, true);
		if (NT_SUCCESS(st))
			st = xsdk_texture_create(&ctex[1][k], XSDK_FORMAT_A8R8G8B8, CANVAS_H, CANVAS_W, 1, true);
		if (!NT_SUCCESS(st)) {
			xsdk_log_write("video: the gadget canvas: xsdk_texture_create failed: 0x%08X", (unsigned)st);
			return false;
		}
	}
	/* test 34 (user): website viewer textures/quads (failure not fatal) */
	web_tex_ok = 1;
	for (int k = 0; k < WEB_TEX_N; k++) {
		st = xsdk_texture_create(&wtex[k], XSDK_FORMAT_A8R8G8B8, WEB_W, WEB_H, 1, true);
		if (!NT_SUCCESS(st)) { web_tex_ok = 0; xsdk_log_write("web: texture %d failed: 0x%08X", k, (unsigned)st); break; }
	}
	if (web_tex_ok) {
		static const uint32_t amber[16] = {
			0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,
			0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,
			0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,
			0xFFFFD000u,0xFFFFD000u,0xFFFFD000u,0xFFFFD000u };
		st = xsdk_texture_create(&web_amber, XSDK_FORMAT_A8R8G8B8, 4, 4, 1, true);
		if (NT_SUCCESS(st))
			xsdk_texture_upload(&web_amber, 0, amber, 4 * 4);
		else { web_tex_ok = 0; xsdk_log_write("web: amber texture failed: 0x%08X", (unsigned)st); }
	}
	/* test 35 (user): controls box textures; failure turns box off only */
	webhelp_ok = 0;
	if (web_tex_ok) {
		static uint32_t webhelp_px[WEBHELP_W * WEBHELP_PAGE_H];
		int okp = 1, oka = 1;
		st = xsdk_texture_create(&webhelp_page_tex, XSDK_FORMAT_A8R8G8B8, WEBHELP_W, WEBHELP_PAGE_H, 1, true);
		if (NT_SUCCESS(st)) {
			for (int i = 0; i < WEBHELP_W * WEBHELP_PAGE_H; i++)
				webhelp_px[i] = webhelp_pal[webhelp_page[i]];
			xsdk_texture_upload(&webhelp_page_tex, 0, webhelp_px, WEBHELP_W * 4);
		} else { okp = 0; xsdk_log_write("web: help page texture failed: 0x%08X", (unsigned)st); }
		st = xsdk_texture_create(&webhelp_art_tex, XSDK_FORMAT_A8R8G8B8, WEBHELP_W, WEBHELP_ART_H, 1, true);
		if (NT_SUCCESS(st)) {
			for (int i = 0; i < WEBHELP_W * WEBHELP_ART_H; i++)
				webhelp_px[i] = webhelp_pal[webhelp_art[i]];
			xsdk_texture_upload(&webhelp_art_tex, 0, webhelp_px, WEBHELP_W * 4);
		} else { oka = 0; xsdk_log_write("web: help art texture failed: 0x%08X", (unsigned)st); }
		webhelp_ok = okp && oka;
		if (!webhelp_ok)
			xsdk_log_write("web: controls box unavailable");
	}
	if (web_tex_ok) {
		for (int f = 0; f < 4 && web_tex_ok; f++)
			for (int q = 0; q < WEB_QUADS_N; q++) { /* test 35 (user) */
				web_quads[f][q] = xsdk_gpu_alloc(QUAD_VERTICES * STRIDE_BYTES);
				if (!web_quads[f][q]) { web_tex_ok = 0; xsdk_log_write("web: quad alloc failed"); break; }
			}
	}
	if (!web_tex_ok)
		xsdk_log_write("web: viewer refused (textures/quads unavailable)");
	return true;
}

_Static_assert((int)TEX_W == (int)FRONT_TEX_W && (int)TEX_H == (int)FRONT_TEX_H,"the front end draws into the game's texture");
static uint32_t texels[TEX_H * TEX_W];

// The video thread's job n: frame n's picture into texture n % TEXTURES (the GPU side, the texture cache
// invalidate, stays on the main thread: it writes the GPU's ring). Test 4: the front end (core/fe.c) finishes the
// picture: the game with its pages, pause box and hitbox; the title (kept while it stands); the splash; black; the
// fade; the host menu over it. vjob is the frame's VDP copy (out.vsrc), fjob the front end's job, both copied by
// the main thread before the hand-over.
static Vdp vjob;
static FeVideoJob fjob;

static void video_job(uint32_t n)
{
	fe_video(&vjob, &fjob, texels);
	xsdk_texture_upload(&tex[n % TEXTURES], 0, texels, TEX_W * 4);
}

// The sound thread's job: the frame's YM2151 sound and the mix, into the ring for XAudio; silence while the board
// stands still (the splash, the pause box: the music waits).
// Test 8: up to three board frames a display frame (a replay at x2 / x3): all go through the YM2151 copy, the last is
// heard.
// Test 9: two sets, frame n's board frames into set n & 1 while the sound thread still mixes set (n - 1) & 1. Test 8
// had one set, so the main loop waited for the last sound job before the board frame (7-13 ms in play: repeated flips).
enum { SJOBS = 3 };
static BrSound sjobs[2][SJOBS];
static int sjob_n[2];
static uint32_t sjob_set;                // the set this frame's board frames go into
static int16_t smix[BR_AUDIO_PER_FRAME];
static bool sound_on;
// test 11: the menu sounds started in frame n go with set n & 1 (menusnd.h), at the front end's SFX volume
static unsigned sjob_se[2];
static int sjob_se_vol[2];

static void sound_job(uint32_t n)
{
	const uint32_t s = n & 1;
	if (!sjob_n[s])
		memset(smix, 0, sizeof smix);
	for (int i = 0; i < sjob_n[s]; i++)
		br_sound_mix(&sjobs[s][i], smix);
	menusnd_mix(smix, sjob_se[s], sjob_se_vol[s]);
	if (sound_on)
		push_audio(smix);
}

// ---- the gadgets (test 4): Baffo's panels + the CHASE! ones on a canvas behind the game ----
// The main thread reads the frame's numbers from the board's RAM (gadgets_update, right after the board frame); the
// gadget thread draws them on the canvas the way the player sees it and uploads it into canvas texture
// n % CANVAS_BUFFERS. The main thread never waits for it: a new job is handed over only when the last one is done (a
// canvas is ~3.7 MB to fill and upload), and the newest finished canvas is drawn; three of them, so the one the GPU
// may still read is never the one being written. Test 5: on hardware thread 5 (core 2, beside the sound thread and
// the log thread's short writes); test 4 had it on 3, core 1's second thread, where its 11 ms a frame slowed the
// video thread past the frame. A job only when what it would draw changed (main loop).
enum { GADGET_THREAD = 5 };
static uint32_t canvas_px[CANVAS_W * CANVAS_H];
static GadgetState gstate, gjob;
static int gjob_screen, gjob_chase, gjob_orig, gjob_wide, gjob_coop;
static unsigned gjob_mask;                 // test 21: GADGETS per panel (GAD_P_ bits, FeOut.gad_mask)
static bool gjob_on;
static int gjob_drawn[CANVAS_BUFFERS];     // per canvas: the screen it was drawn for, -1 = none

static void gadget_job(uint32_t n)
{
	if (!gjob_on) {
		gjob_drawn[n % CANVAS_BUFFERS] = -1;
		return;
	}
	const int tate = gjob_screen != SCREEN_YOKO;
	const int layout = gadgets_layout(tate, gjob_wide, gjob_orig, gjob_coop);
	gadgets_draw(canvas_px, layout, gjob_chase, &gjob, br_text_glyphs(), gjob_mask);
	xsdk_texture_upload(&ctex[tate][n % CANVAS_BUFFERS], 0, canvas_px, (tate ? CANVAS_H : CANVAS_W) * 4);
	gjob_drawn[n % CANVAS_BUFFERS] = gjob_screen;
}

static Worker video, sound, gadget;

/* test 26: a main loop that has not moved for STALL_MS: one report, then again every STALL_REPEAT_MS (at most
 * STALL_REPORTS times), so the 68000 PC and the workers' state show whether anything still moves */
enum { STALL_MS = 2000, STALL_REPEAT_MS = 3000, STALL_REPORTS = 5 };
static void stall_check(void)
{
	static uint32_t seen_frame = UINT32_MAX, reports;
	static uint64_t seen_tb, next_tb;
	const uint32_t f = dbg_frame;
	const uint64_t now = tb_read();
	if (f != seen_frame) {
		if (reports)
			__real_xsdk_log_write("stall: the main loop moves again (frame %u)", (unsigned)f);
		seen_frame = f;
		seen_tb = now;
		next_tb = now + tb_from_us(STALL_MS * 1000u);
		reports = 0;
		return;
	}
	if (now < next_tb || reports >= STALL_REPORTS)
		return;
	reports++;
	next_tb = now + tb_from_us(STALL_REPEAT_MS * 1000u);
	__real_xsdk_log_write("stall %u: main loop stuck %u ms at %s (frame %u)", (unsigned)reports,
		(unsigned)(tb_us(now - seen_tb) / 1000), main_at_name(), (unsigned)f);
	__real_xsdk_log_write("stall %u: video kick %u done %u in job %u (%u ms); sound kick %u done %u in job %u (%u ms); "
		"gadget kick %u done %u in job %u (%u ms)", (unsigned)reports,
		(unsigned)video.kick, (unsigned)video.done, (unsigned)video.in_job,
		video.in_job ? (unsigned)(tb_us(now - video.job_tb) / 1000) : 0u,
		(unsigned)sound.kick, (unsigned)sound.done, (unsigned)sound.in_job,
		sound.in_job ? (unsigned)(tb_us(now - sound.job_tb) / 1000) : 0u,
		(unsigned)gadget.kick, (unsigned)gadget.done, (unsigned)gadget.in_job,
		gadget.in_job ? (unsigned)(tb_us(now - gadget.job_tb) / 1000) : 0u);
	__real_xsdk_log_write("stall %u: %s", (unsigned)reports, fe_diag_line());  
}

static uint64_t board_clock(void)
{
	return tb_read();
}

// test 24: SCREEN COLOR as a matrix (rows r, g, b, each with its offset in w) the game's shaders apply; OUTLINE is the
// identity plus the shaders' edge darkening (look.a.z). The same colours as test 23's shader worked out per pixel.
static void color_matrix(int color, float m[12])
{
	static const float L[3] = { 0.299f, 0.587f, 0.114f };
	static const float sepia[9] = { 0.393f, 0.769f, 0.189f, 0.349f, 0.686f, 0.168f, 0.272f, 0.534f, 0.131f };
	for (int r = 0; r < 3; r++) {
		for (int c = 0; c < 3; c++) {
			const float id = r == c ? 1.0f : 0.0f;
			float v;
			switch (color) {
			case 1: v = 0.9f * (0.25f * L[c] + 0.75f * id); break;   // FLAT: mix(L, rgb, 0.75) * 0.9 + 0.04
			case 2: v = L[c]; break;                                  // MONOTONE
			case 3: v = sepia[r * 3 + c]; break;                      // SEPIA
			case 5: v = -id; break;                                   // NEGATIVE: 1 - rgb
			default: v = id; break;                                   // STANDARD, OUTLINE
			}
			m[r * 4 + c] = v;
		}
		m[r * 4 + 3] = color == 1 ? 0.04f : color == 5 ? 1.0f : 0.0f;
	}
}

// The look for the next draws, as push constants of shader f (main's frags; each .frag has the same block, but only
// the registers it uses are sent, so its literals after them stay): look.a = (brightness, scan depth, OUTLINE 0/1, the
// board's lines), look.b = (1/BR_W, 1/BR_H, BR_W, BR_H) for the game texture's board grid, then SCREEN COLOR's matrix.
// Test 10: BRIGHTNESS in percent (100 = x1), SCAN STRENGTH in percent (100 = black between the lines; 0 = none).
static void set_look(const Frag *f, int bright, int scan, int color)
{
	float c[20] = { (float)bright / 100.0f, (float)scan / 100.0f, color == 4 ? 1.0f : 0.0f, (float)BR_H,
		1.0f / BR_W, 1.0f / BR_H, (float)BR_W, (float)BR_H };
	color_matrix(color, c + 8);
	const uint32_t regs = f->push_regs < 5 ? f->push_regs : 5;
	if (regs)
		xsdk_gpu_set_pixel_constants(f->push, c, regs);
}

// test 24: shader f for the next draws, its literals and its look
static float turn[4] = { 1.0f, 0.0f, 0.0f, 0.0f };  // test 23: UPSIDE DOWN (quad.vert's turn.t.x = -1)

static const Frag *use_frag(int f, int bright, int scan, int color)
{
	const Frag *const fr = &frags[f];
	xsdk_gpu_set_shaders(&vs, &fr->ps);
	xsdk_gpu_set_vertex_constants(QUAD_VERT_PUSH, turn, 1);
	xsdk_built_shader_set_literals(&quad_vert);
	xsdk_built_shader_set_literals(fr->built);
	set_look(fr, bright, scan, color);
	return fr;
}

/* test 34 (user): website viewer draw */
static int web_slot_for(uint32_t off)
{
	int i;
	for (i = 0; i < WEB_TEX_N; i++)
		if (__atomic_load_n(&web_slot_tile[i], __ATOMIC_SEQ_CST) == off)
			return i;
	return -1;
}

static int web_view_h_for(const FeOut *o, uint32_t width, uint32_t height)
{
	float pw, ph, xs = o->wide ? 1.0f : 4.0f / 3.0f;
	int vph = WEB_H;
	player_view(o->screen, width, height, xs, &pw, &ph);
	if (o->screen != SCREEN_YOKO) {
		vph = (int)(ph * WEB_W / pw + 0.5f);
		if (vph < WEB_H) vph = WEB_H;
	}
	return vph;
}

static void web_draw_rect(const FeOut *o, uint32_t width, uint32_t height,
	float vcx, float vcy, float vw, float vh, int screen,
	float vph, /* test 37 (user): visible view height in page px */
	float vx0, float vy0, float vx1, float vy1, float u0, float v0, float u1, float v1,
	const XsdkTexture *tex, volatile uint32_t *q)
{
	float r[4], uv[4][2], px0, px1, py0, py1;
	float tu0 = u0, tv0 = v0, tu1 = u1, tv1 = v1;
	const float xs = o->wide ? 1.0f : 4.0f / 3.0f;
	/* clip to view */
	if (vx0 < 0.0f) { tu0 += (tu1 - tu0) * (-vx0 / (vx1 - vx0)); vx0 = 0.0f; }
	if (vy0 < 0.0f) { tv0 += (tv1 - tv0) * (-vy0 / (vy1 - vy0)); vy0 = 0.0f; }
	if (vx1 > (float)WEB_W) { tu1 -= (tu1 - tu0) * ((vx1 - WEB_W) / (vx1 - vx0)); vx1 = (float)WEB_W; }
	if (vy1 > vph) { tv1 -= (tv1 - tv0) * ((vy1 - vph) / (vy1 - vy0)); vy1 = vph; }
	if (vx1 <= vx0 || vy1 <= vy0) return;
	px0 = vcx + (vx0 - WEB_W * 0.5f) * vw / WEB_W;
	px1 = vcx + (vx1 - WEB_W * 0.5f) * vw / WEB_W;
	py0 = vcy + (vy0 - vph * 0.5f) * vh / vph;
	py1 = vcy + (vy1 - vph * 0.5f) * vh / vph;
	player_rect(screen, width, height, xs, (px0 + px1) * 0.5f, (py0 + py1) * 0.5f, px1 - px0, py1 - py0, r);
	for (int i = 0; i < 4; i++) {
		uv[i][0] = tu0 + (tu1 - tu0) * uv_canvas[screen][i][0];
		uv[i][1] = tv0 + (tv1 - tv0) * uv_canvas[screen][i][1];
	}
	put_quad(q, r, width, height, uv);
	xsdk_gpu_invalidate(tex->address, tex->size_bytes);
	xsdk_gpu_set_texture(frags[FRAG_PLAIN].sampler, tex, &samp);
	xsdk_gpu_set_vertices(0, xsdk_gpu_address(q), QUAD_VERTICES * STRIDE_BYTES);
	xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, QUAD_VERTICES);
}

// The gadget canvas (canvas: NULL = none, GADGETS off or nothing drawn yet), then the game texture t over it; or
// (test 8) the manual's page texture alone (page: NULL = black while the first pages load).
static void draw(const FeOut *o, const XsdkTexture *canvas, int t, const XsdkTexture *page, uint32_t address,
	uint32_t width, uint32_t height)
{
	const int screen = o->screen;
	// test 10: the game's quad, written again only when its place changed (the next buffer: the GPU may still read
	// the last ones)
	// v0.20: also when ROTATION changes (LEFT and RIGHT give a centred picture the same rectangle, so the game kept
	// the first direction it was turned)
	static float last[4] = { -1, -1, -1, -1 };
	static int gq = -1, last_screen = -1;
	float r[4];
	game_rect(o, width, height, r);
	if (gq < 0 || memcmp(r, last, sizeof r) || screen != last_screen) {
		gq = (gq + 1) % GAME_QUADS;
		put_quad(gquads[gq], r, width, height, uv_game[screen]);
		memcpy(last, r, sizeof r);
		last_screen = screen;
	}
	xsdk_gpu_set_target(width, height);
	// test 23: UPSIDE DOWN turns the whole frame half round (quad.vert's turn.t.x; use_frag sets it)
	turn[0] = o->flip ? -1.0f : 1.0f;
	/* test 34 (user): website viewer */
	if (o->web) {
		use_frag(FRAG_PLAIN, 100, 0, 0);
		float pw, ph, vw, vh, vcx, vcy, vph;
		const float xs = o->wide ? 1.0f : 4.0f / 3.0f;
		int qi = 0, qf;
		player_view(screen, width, height, xs, &pw, &ph);
		if (screen == SCREEN_YOKO) { /* YOKO: 16:9 letterbox, unchanged */
			vw = pw; vh = pw * 9.0f / 16.0f;
			if (vh > ph) { vh = ph; vw = ph * 16.0f / 9.0f; }
		} else { /* test 37 (user): TATE fills the screen, page keeps aspect */
			vw = pw; vh = ph;
		}
		vph = (float)web_view_h_for(o, width, height);
		vcx = pw * 0.5f; vcy = ph * 0.5f;
		qf = web_quad_frame++ & 3;
		if (web_tex_ok && web_ok()) {
			for (int ti = 0; ti < o->webv.ntile && qi < WEB_QUADS_N; ti++) { /* test 35 (user) */
				const int si = web_slot_for(o->webv.tile[ti].off);
				if (si < 0) continue;
				__atomic_store_n(&web_slot_age[si], 0, __ATOMIC_SEQ_CST);
				if (__atomic_load_n(&web_slot_tile[si], __ATOMIC_SEQ_CST) != o->webv.tile[ti].off)
					continue;
				web_draw_rect(o, width, height, vcx, vcy, vw, vh, screen, vph,
					(float)o->webv.tile[ti].x, (float)o->webv.tile[ti].y,
					(float)o->webv.tile[ti].x + WEB_W, (float)o->webv.tile[ti].y + WEB_H,
					0.0f, 0.0f, 1.0f, 1.0f, &wtex[si], web_quads[qf][qi++]);
			}
			if (o->webv.sel && qi + 4 <= WEB_QUADS_N) { /* test 35 (user) */
				/* test 35 (user): frame OUTSIDE the text: outer rect sx-4,sy-3,sx+sw+4,sy+sh+3, 3px thick inwards */
				const float sx = (float)o->webv.sx, sy = (float)o->webv.sy;
				const float sw = (float)o->webv.sw, sh = (float)o->webv.sh;
				const float ox0 = sx - 4.0f, oy0 = sy - 3.0f, ox1 = sx + sw + 4.0f, oy1 = sy + sh + 3.0f;
				const float T = 3.0f;
				/* top, bottom, left, right */
				web_draw_rect(o, width, height, vcx, vcy, vw, vh, screen, vph, ox0, oy0, ox1, oy0 + T, 0,0,1,1, &web_amber, web_quads[qf][qi++]);
				web_draw_rect(o, width, height, vcx, vcy, vw, vh, screen, vph, ox0, oy1 - T, ox1, oy1, 0,0,1,1, &web_amber, web_quads[qf][qi++]);
				web_draw_rect(o, width, height, vcx, vcy, vw, vh, screen, vph, ox0, oy0 + T, ox0 + T, oy1 - T, 0,0,1,1, &web_amber, web_quads[qf][qi++]);
				web_draw_rect(o, width, height, vcx, vcy, vw, vh, screen, vph, ox1 - T, oy0 + T, ox1, oy1 - T, 0,0,1,1, &web_amber, web_quads[qf][qi++]);
			}
			/* test 35 (user): controls box, last (after frame), also while tiles still load */
			if (webhelp_ok && qi < WEB_QUADS_N) {
				const int art = o->webv.art < 0 ? 0 : 1;
				const int bw = WEBHELP_W;
				const int bh = art ? WEBHELP_ART_H : WEBHELP_PAGE_H;
				const int by = (int)vph - 10 - bh; /* test 37 (user): bottom of visible window */
				int bx = 10;
				if (o->webv.sel && (o->webv.sx - 4) < (bx + bw) && (o->webv.sy + o->webv.sh + 3) > by)
					bx = WEB_W - 10 - bw;
				web_draw_rect(o, width, height, vcx, vcy, vw, vh, screen, vph,
					(float)bx, (float)by, (float)(bx + bw), (float)(by + bh),
					0.0f, 0.0f, 1.0f, 1.0f,
					art ? &webhelp_art_tex : &webhelp_page_tex, web_quads[qf][qi++]);
			}
		}
		xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);
		return;
	}
	if (o->manual) {
		const Frag *const fr = use_frag(FRAG_PLAIN, 100, 0, 0);
		if (page) {
			xsdk_gpu_set_texture(fr->sampler, page, &samp);
			xsdk_gpu_set_vertices(0, xsdk_gpu_address(mquads[o->wide != 0][screen]), QUAD_VERTICES * STRIDE_BYTES);
			xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, QUAD_VERTICES);
		}
		xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);
		return;
	}
	if (canvas) {
		const Frag *const fr = use_frag(FRAG_PLAIN, o->bright, 0, 0);
		xsdk_gpu_set_texture(fr->sampler, canvas, &samp);
		xsdk_gpu_set_vertices(0, xsdk_gpu_address(quads[screen]), QUAD_VERTICES * STRIDE_BYTES);
		xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, QUAD_VERTICES);
	}
	// test 25 (user): the menus are drawn into this texture with alpha 0 (core/menudraw.c), and every shader draws
	// those texels plain, so FILTER and SCREEN COLOR never touch a menu and the picture keeps its look while a menu shows
	const int filter = o->smooth < 0 || o->smooth > FE_FILTER_LANCZOS ? FE_FILTER_NEAREST : o->smooth; /* test 27 (user): FILTER without SHARP */
	const Frag *const fr = use_frag(filter, o->bright, o->scan, o->color);
	xsdk_gpu_set_texture(fr->sampler, &tex[t], &samp);
	xsdk_gpu_set_vertices(0, xsdk_gpu_address(gquads[gq]), QUAD_VERTICES * STRIDE_BYTES);
	xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, QUAD_VERTICES);
	xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);
}


// ---- save states (test 8): 10 slots a MODE, all kept in memory (read at the start), written by the log thread ----
// File batrider360_state_<c|o><01..10>.bin: "BRST", version 1, MODE, the slot's text (32 bytes), the picture
// (FE_THUMB_W x FE_THUMB_H RGB565, big-endian, the board's orientation), the packed state's length, the packed state
// (core/snap.c: a state of another build family is refused when it is loaded).
enum { SLOT_HEAD = 4 + 4 + 4 + 32 + FE_THUMB_W * FE_THUMB_H * 2 + 4, SLOT_CAP = 192 * 1024 };
typedef struct {
	bool used;
	char text[32];
	uint16_t pic[FE_THUMB_W * FE_THUMB_H];
	uint32_t len;                        // bytes of data (the whole file)
	uint8_t data[SLOT_CAP];
	volatile uint32_t writing;           // its file write is queued
} Slot;
static Slot (*slots)[FE_SLOTS];            // [2], from the heap
static uint8_t state_raw[SNAP_RAW_MAX];
static uint8_t zwork[SNAP_ZWORK_DEFLATE];
// Test 11: the pause's RESTART STAGE (fe_set_restart). STAGE = a state taken in memory when this credit's stage byte
// (0x20E6A9) turns to another stage; STATE = the slot last saved or loaded in this credit. A credit's end drops both.
enum { STAGE_BYTE = 0x20E6A9 };
static uint8_t *stage_raw;               // SNAP_RAW_MAX from the heap
static size_t stage_raw_n;
static int stage_seen, stage_have;       // the stage byte last seen in this credit; the stage stage_raw starts
static int state_mode = -1, state_slot = -1;
static unsigned state_gen;               // + 1 at each save or load (fe_set_restart: STATE becomes the first choice)
static uint32_t board_pic[BR_W * BR_H];

static void slot_name(char *n, size_t size, int mode, int i)
{
	snprintf(n, size, "state_%c%02d.bin", mode == FE_CHASE ? 'c' : 'o', i + 1);
}

// The slot's text and picture from its file's bytes (data, len).
static bool slot_parse(Slot *s, int mode)
{
	const uint8_t *d = s->data;
	if (s->len < SLOT_HEAD || memcmp(d, "BRST", 4) || rd_be32(d + 4) != 1 || rd_be32(d + 8) != (uint32_t)mode ||
		rd_be32(d + SLOT_HEAD - 4) != s->len - SLOT_HEAD)
		return false;
	memcpy(s->text, d + 12, 32);
	s->text[31] = 0;
	for (int i = 0; i < FE_THUMB_W * FE_THUMB_H; i++)
		s->pic[i] = (uint16_t)(d[44 + 2 * i] << 8 | d[45 + 2 * i]);
	return true;
}

static void slots_read(void)
{
	int n = 0;
	for (int m = 0; m < 2; m++)
		for (int i = 0; i < FE_SLOTS; i++) {
			Slot *s = &slots[m][i];
			char name[32], p[96];
			slot_name(name, sizeof name, m, i);
			save_path(p, sizeof p, name);
			FILE *f = fopen(p, "rb");
			if (!f)
				continue;
			s->len = (uint32_t)fread(s->data, 1, sizeof s->data, f);
			fclose(f);
			s->used = slot_parse(s, m);
			n += s->used;
			if (!s->used)
				xsdk_log_write("states: %s is not a state file of this version (left alone)", p);
		}
	xsdk_log_write("states: %d slots in use", n);
}

static void plat_slot(int mode, int i, FeSlot *out)
{
	const Slot *s = &slots[mode & 1][i];
	out->used = s->used;
	snprintf(out->text, sizeof out->text, "%s", s->used ? s->text : "");
	out->pic = s->used ? s->pic : NULL;
}

// ---- replays (test 8) ----
// File batrider360_replay_<01..30>.bin: a 64-byte head ("BRRP", version 2 (test 9: the pads carry CONTROLS' SHOT /
// BOMB / SPECIAL bits; version 1's had the pad's A / B / X only and are not shown), number, MODE, stage, score, frames,
// packed state length, pad runs), the packed start state (with OPTIONS and LANGUAGE), the runs (held, press, count:
// 16 bits each, big-endian). The newest has the highest number; at 30 the oldest gives way.
enum { RP_VERSION = 2, REPLAYS = 30, RP_HEAD = 64, REC_RUNS = 600000, RP_BUF = RP_HEAD + SNAP_RAW_MAX + REC_RUNS * 6 };
typedef struct {
	bool used;
	uint32_t seq, mode, stage, score, frames;
	bool red;                            // test 13: the header's flags (offset 36) bit 0: the score was invalid
} ReplayInfo;
static ReplayInfo rpi[REPLAYS];
static uint8_t *rp_buf;                  // RP_BUF: a replay file being written, or read to play
static volatile uint32_t rp_writing;
static SnapPads rec = { NULL, 0, REC_RUNS, 0, 0 };   // .run: REC_RUNS from the heap
static uint8_t rec_start[SNAP_RAW_MAX];
static size_t rec_start_n;
static bool recording;
static int rec_gone;
static uint32_t rec_mode, rec_stage, rec_score;
static bool rec_red;                   // test 13: the recorded credit's score went invalid (SAVE REPLAY? red)
static unsigned rec_gen;               // test 13: fe's credit_gen of the last replay begun (a new credit = a new one)
static bool rec_again;                 // test 13: stage 1's RESTART STAGE: a new replay from it

static void replay_name(char *n, size_t size, int k)
{
	snprintf(n, size, "replay_%02d.bin", k + 1);
}

static void replays_read(void)
{
	int n = 0;
	for (int k = 0; k < REPLAYS; k++) {
		char name[32], p[96];
		replay_name(name, sizeof name, k);
		save_path(p, sizeof p, name);
		FILE *f = fopen(p, "rb");
		if (!f)
			continue;
		uint8_t h[RP_HEAD];
		const bool ok = fread(h, 1, RP_HEAD, f) == RP_HEAD && !memcmp(h, "BRRP", 4) && rd_be32(h + 4) == RP_VERSION;
		fclose(f);
		if (!ok)
			continue;
		rpi[k] = (ReplayInfo){ true, rd_be32(h + 8), rd_be32(h + 12), rd_be32(h + 16), rd_be32(h + 20),
			rd_be32(h + 24), (rd_be32(h + 36) & 1) != 0 };
		n++;
	}
	xsdk_log_write("replays: %d kept", n);
}

// The k-th newest (its file index), -1 = none; *count = how many there are.
static int replay_nth(int nth, int *count)
{
	int order[REPLAYS], n = 0;
	for (int k = 0; k < REPLAYS; k++)
		if (rpi[k].used) {
			int at = n++;
			while (at > 0 && rpi[order[at - 1]].seq < rpi[k].seq) {
				order[at] = order[at - 1];
				at--;
			}
			order[at] = k;
		}
	if (count)
		*count = n;
	return nth >= 0 && nth < n ? order[nth] : -1;
}

static void mmss(char *b, size_t n, uint32_t frames)
{
	const uint32_t s = frames / 60;
	snprintf(b, n, "%u:%02u", (unsigned)(s / 60 % 1000), (unsigned)(s % 60));
}

static int plat_replay(int i, FeReplayInfo *r)
{
	int n;
	const int k = replay_nth(i, &n);
	if (k >= 0 && r) {
		char t[12];
		mmss(t, sizeof t, rpi[k].frames);
		snprintf(r->text, sizeof r->text, "%s ST%u %9u%s %6s",
			rpi[k].mode == FE_CHASE ? "CHA" : rpi[k].mode == FE_REPLAY_SPECIAL ? "ADV" : "ORG",
			(unsigned)rpi[k].stage, (unsigned)rpi[k].score, rpi[k].red ? "*" : " ", t);
		r->red = rpi[k].red;
	}
	return n;
}

// ---- test 8: what the front end asks for (out.req), done between frames with the workers idle ----

static void quiesce_workers(void)
{
	wait_for(&sound.done, sound.kick);   // its YM2151 copy is in a state
	wait_for(&video.done, video.kick);   // vdp_render's scratch (the slot picture)
}

static void state_save(int mode, int i)
{
	Slot *s = &slots[mode][i];
	big_wait(&s->writing);
	quiesce_workers();
	const uint64_t t = tb_read();
	const size_t raw = snap_save(state_raw, sizeof state_raw, 0);
	const size_t packed = raw ? snap_pack(state_raw, raw, s->data + SLOT_HEAD, sizeof s->data - SLOT_HEAD, zwork,
		sizeof zwork) : 0;
	if (!packed) {
		s->used = false;
		fe_state_failed(1);
		xsdk_log_write("states: slot %d did not save (state %u bytes)", i + 1, (unsigned)raw);
		return;
	}
	// the picture: the game as the board last drew it, a quarter across and down (4 x 4 averaged)
	vdp_render(br_vdp_snapshot(), board_pic);
	for (int y = 0; y < FE_THUMB_H; y++)
		for (int x = 0; x < FE_THUMB_W; x++) {
			uint32_t r = 0, g = 0, b = 0;
			for (int k = 0; k < 16; k++) {
				const uint32_t c = board_pic[(y * 4 + (k >> 2)) * BR_W + x * 4 + (k & 3)];
				r += c >> 16 & 255;
				g += c >> 8 & 255;
				b += c & 255;
			}
			s->pic[y * FE_THUMB_W + x] = (uint16_t)((r / 16 >> 3) << 11 | (g / 16 >> 2) << 5 | (b / 16 >> 3));
		}
	state_mode = mode;
	state_slot = i;
	state_gen++;
	if (gstate.stage_no > 0)
		snprintf(s->text, sizeof s->text, "ST%d %u", gstate.stage_no, (unsigned)gstate.p[0].score);
	else
		snprintf(s->text, sizeof s->text, "%u", (unsigned)gstate.p[0].score);
	uint8_t *d = s->data;
	memcpy(d, "BRST", 4);
	snap_be32(d + 4, 1);
	snap_be32(d + 8, (uint32_t)mode);
	memset(d + 12, 0, 32);
	memcpy(d + 12, s->text, strlen(s->text));
	for (int k = 0; k < FE_THUMB_W * FE_THUMB_H; k++) {
		d[44 + 2 * k] = (uint8_t)(s->pic[k] >> 8);
		d[45 + 2 * k] = (uint8_t)s->pic[k];
	}
	snap_be32(d + SLOT_HEAD - 4, (uint32_t)packed);
	s->len = (uint32_t)(SLOT_HEAD + packed);
	s->used = true;
	char name[32];
	slot_name(name, sizeof name, mode, i);
	big_queue(name, s->data, s->len, false, &s->writing);
	xsdk_log_write("states: %s slot %d saved (%s; state %u bytes, packed %u) in %u us",
		mode == FE_CHASE ? "CHASE!" : "ORIGINAL", i + 1, s->text, (unsigned)raw, (unsigned)packed,
		(unsigned)tb_us(tb_read() - t));
}

static bool state_load(int mode, int i)
{
	Slot *s = &slots[mode][i];
	if (!s->used)
		return false;
	quiesce_workers();
	const uint64_t t = tb_read();
	const size_t raw = snap_unpack(s->data + SLOT_HEAD, s->len - SLOT_HEAD, state_raw, sizeof state_raw, zwork,
		sizeof zwork);
	if (!raw || snap_load(state_raw, raw)) {
		fe_state_failed(0);
		xsdk_log_write("states: %s slot %d did not load (another version's state?)",
			mode == FE_CHASE ? "CHASE!" : "ORIGINAL", i + 1);
		return false;
	}
	fe_state_loaded(0);
	recording = false;                   // test 13: a credit in the loaded state gets no replay (fe: rp_drop)
	state_mode = mode;
	state_slot = i;
	state_gen++;
	// test 11: the stage's start stays RESTART STAGE's while the loaded state is in the same stage
	stage_seen = br_rd8(STAGE_BYTE);
	if (stage_have != stage_seen)
		stage_have = 0;
	xsdk_log_write("states: %s slot %d loaded (%s) in %u us", mode == FE_CHASE ? "CHASE!" : "ORIGINAL", i + 1,
		s->text, (unsigned)tb_us(tb_read() - t));
	return true;
}

static void state_delete(int mode, int i)
{
	Slot *s = &slots[mode][i];
	big_wait(&s->writing);
	s->used = false;
	char name[32];
	slot_name(name, sizeof name, mode, i);
	big_queue(name, NULL, 0, true, &s->writing);
}

// The kept credit into the next replay file (a free one, else the oldest's).
static void replay_keep(void)
{
	big_wait(&rp_writing);
	int k = -1;
	uint32_t seq = 0;
	for (int i = 0; i < REPLAYS; i++)
		if (rpi[i].used && rpi[i].seq > seq)
			seq = rpi[i].seq;
	for (int i = 0; i < REPLAYS && k < 0; i++)
		if (!rpi[i].used)
			k = i;
	if (k < 0)
		k = replay_nth(REPLAYS - 1, NULL);
	const size_t packed = snap_pack(rec_start, rec_start_n, rp_buf + RP_HEAD, SNAP_RAW_MAX, zwork, sizeof zwork);
	if (!packed || k < 0) {
		xsdk_log_write("replays: not kept (the start state did not pack)");
		return;
	}
	uint8_t *h = rp_buf;
	memset(h, 0, RP_HEAD);
	memcpy(h, "BRRP", 4);
	const uint32_t v[8] = { RP_VERSION, seq + 1, rec_mode, rec_stage, rec_score, rec.frames, (uint32_t)packed, rec.n };
	for (int f = 0; f < 8; f++)
		snap_be32(h + 4 + 4 * f, v[f]);
	snap_be32(h + 36, rec_red ? 1u : 0u);   // test 13: flags (older files: 0)
	uint8_t *r = rp_buf + RP_HEAD + packed;
	for (uint32_t n = 0; n < rec.n; n++, r += 6) {
		const SnapRun *u = &rec.run[n];
		const uint16_t w[3] = { u->held, u->press, u->count };
		for (int q = 0; q < 3; q++) {
			r[2 * q] = (uint8_t)(w[q] >> 8);
			r[2 * q + 1] = (uint8_t)w[q];
		}
	}
	rpi[k] = (ReplayInfo){ true, seq + 1, rec_mode, rec_stage, rec_score, rec.frames, rec_red };
	char name[32];
	replay_name(name, sizeof name, k);
	big_queue(name, rp_buf, (uint32_t)(r - rp_buf), false, &rp_writing);
	xsdk_log_write("replays: kept as %s (%u frames, %u runs, state packed %u bytes)", name, (unsigned)rec.frames,
		(unsigned)rec.n, (unsigned)packed);
}

static void replay_delete(int nth)
{
	const int k = replay_nth(nth, NULL);
	if (k < 0)
		return;
	big_wait(&rp_writing);
	rpi[k].used = false;
	char name[32];
	replay_name(name, sizeof name, k);
	big_queue(name, NULL, 0, true, &rp_writing);
}

// ---- playing a replay ----
static uint8_t ret_state[SNAP_RAW_MAX];  // the board as it was before the replay (back after it)
static size_t ret_n;
static int pb_speed = 1;                 // 0 = 1/2, 1 = x1, 2 = x2, 3 = x3 (board frames a display frame)
static SnapReader pb;
static uint32_t pb_frames;
static SnapRun *pb_runs;                 // REC_RUNS
static const char *const pb_speed_names[4] = { "1/2", "x1", "x2", "x3" };

static int pb_nth;                       // the replay playing (its place, 0 = newest): RESTART REPLAY

static bool replay_play(int nth)
{
	const int k = replay_nth(nth, NULL);
	if (k < 0)
		return false;
	big_wait(&rp_writing);
	char name[32], p[96];
	replay_name(name, sizeof name, k);
	save_path(p, sizeof p, name);
	FILE *f = fopen(p, "rb");
	const size_t n = f ? fread(rp_buf, 1, RP_BUF, f) : 0;
	if (f)
		fclose(f);
	const uint32_t packed = n >= RP_HEAD ? rd_be32(rp_buf + 28) : 0, runs = n >= RP_HEAD ? rd_be32(rp_buf + 32) : 0;
	if (n < RP_HEAD || memcmp(rp_buf, "BRRP", 4) || rd_be32(rp_buf + 4) != RP_VERSION || runs > REC_RUNS || RP_HEAD + packed + (size_t)runs * 6 > n) {
		xsdk_log_write("replays: %s did not read", p);
		fe_open_replays("THAT REPLAY DID NOT READ");
		return false;
	}
	quiesce_workers();
	const size_t raw = snap_unpack(rp_buf + RP_HEAD, packed, state_raw, sizeof state_raw, zwork, sizeof zwork);
	ret_n = snap_save(ret_state, sizeof ret_state, 1);
	if (!raw || !ret_n || snap_load(state_raw, raw)) {
		xsdk_log_write("replays: %s did not load (another version's replay?)", p);
		fe_open_replays("THAT REPLAY DID NOT LOAD");
		return false;
	}
	const uint8_t *r = rp_buf + RP_HEAD + packed;
	for (uint32_t i = 0; i < runs; i++, r += 6)
		pb_runs[i] = (SnapRun){ (uint16_t)(r[0] << 8 | r[1]), (uint16_t)(r[2] << 8 | r[3]), (uint16_t)(r[4] << 8 | r[5]) };
	pb = (SnapReader){ pb_runs, runs, 0, 0, 0 };
	pb_frames = rd_be32(rp_buf + 24);
	pb_speed = 1;
	pb_nth = nth;
	playing = true;
	recording = false;
	fe_state_loaded(1);
	fe_playback(1);
	xsdk_log_write("replays: playing %s (%u frames)", name, (unsigned)pb_frames);
	return true;
}

static void replay_end(const char *msg)
{
	quiesce_workers();
	if (snap_load(ret_state, ret_n))
		xsdk_log_write("replays: the board did not come back (state refused)");
	playing = false;
	fe_playback(0);
	fe_state_loaded(1);
	fe_open_replays(msg);
	xsdk_log_write("replays: %s at frame %u of %u", msg, (unsigned)pb.frame, (unsigned)pb_frames);
}

// Test 9: the replay pause menu's RESTART REPLAY: the board back as it was before the replay, then the same one again.
static void replay_restart(void)
{
	quiesce_workers();
	if (snap_load(ret_state, ret_n))
		xsdk_log_write("replays: the board did not come back (state refused)");
	playing = false;
	fe_playback(0);
	xsdk_log_write("replays: RESTART REPLAY");
	replay_play(pb_nth);
}

// The big buffers, once at the start (main thread, before the log thread: nothing else allocates then).
static bool big_buffers(void)
{
	man_stage = malloc(MAN_TW * MAN_TH * 4);
	man_px = malloc(MAN_TW * MAN_TH * 2);
	man_z = malloc(MAN_ZMAX);
	slots = calloc(2, sizeof *slots);
	rp_buf = malloc(RP_BUF);
	rec.run = malloc(REC_RUNS * sizeof(SnapRun));
	pb_runs = malloc(REC_RUNS * sizeof(SnapRun));
	stage_raw = malloc(SNAP_RAW_MAX);
	/* test 34 (user): website viewer buffers */
	web_head_buf = malloc(WEB_HEAD_MAX);
	web_jpg = malloc(WEB_JPG_MAX);
	web_px = malloc(WEB_W * WEB_H * 4);
	if (!web_head_buf || !web_jpg || !web_px) {
		xsdk_log_write("web: buffers unavailable, viewer off");
		web_tex_ok = 0;
	}
	return man_stage && man_px && man_z && slots && rp_buf && rec.run && pb_runs && stage_raw;
}

// ---- one board frame (test 8: also a replay's, several a display frame) ----
static FeOut out;                         // the front end's latest frame
typedef struct {
	uint32_t emu_us, emu_max, slow, fe_us, fe_max;
} StepStats;
static StepStats ss;

static void board_step(const FePad *pad)
{
	uint64_t t = tb_read();
	fe_frame(pad, &out);
	uint32_t us = tb_us(tb_read() - t);
	ss.fe_us += us;
	if (us > ss.fe_max)
		ss.fe_max = us;
	if (recording && out.rec)
		snap_pads_add(&rec, pad);
	if (out.run) {
		t = tb_read();
		br_run_frame();
		fps_emu_cnt++; /* test 32 (user): FPS COUNTER */
		us = tb_us(tb_read() - t);
		ss.emu_us += us;
		if (us > ss.emu_max)
			ss.emu_max = us;
		if (us > 16000)
			ss.slow++;
		if (sjob_n[sjob_set] < SJOBS)
			br_sound_take(&sjobs[sjob_set][sjob_n[sjob_set]++]);
	}
	fe_after_board_frame();
	sjob_se[sjob_set] |= out.se;
	sjob_se_vol[sjob_set] = out.se_vol;
	if (out.run && !out.held) {
		gadgets_update(&gstate, br_ram(), out.chase_credit);
		gstate.all_secrets = out.special;      // test 21: ADVANCE SPECIAL's Secret bosses panel (gadgets_draw)
		// test 13: an invalid score's TOTAL red, and the stage it went invalid in (ibara360's continue stage)
		static uint8_t stage_red[GAD_STAGES];
		static unsigned red_gen;
		static int red_prev;
		if (out.credit_gen != red_gen) {
			memset(stage_red, 0, sizeof stage_red);
			red_gen = out.credit_gen;
			red_prev = 0;
		}
		const int inv = out.in_credit && out.invalid;
		if (inv && !red_prev && gstate.stage_cur >= 0)
			stage_red[gstate.stage_cur] = 1;
		red_prev = inv;
		gstate.invalid = inv;
		memcpy(gstate.stage_red, stage_red, sizeof stage_red);
	}
}

// Test 11: the pause's RESTART STAGE (FE_REQ_RESTART_STAGE): 0 = the stage's start, 1 = the last state
static void restart_stage(int to_state)
{
	if (to_state) {
		if (state_slot >= 0 && state_load(state_mode, state_slot)) {
			fe_restart_loaded(0);
			xsdk_log_write("restart stage: STATE (%s slot %d)", state_mode == FE_CHASE ? "CHASE!" : "ORIGINAL",
				state_slot + 1);
		}
		return;
	}
	if (!stage_have || !stage_raw_n)
		return;
	quiesce_workers();
	const uint64_t t = tb_read();
	if (snap_load(stage_raw, stage_raw_n)) {
		xsdk_log_write("restart stage: the stage %d state did not load", stage_have);
		return;
	}
	fe_restart_loaded(stage_have);
	recording = false;                   // test 13: stage 1's start begins a new replay, a later stage none (fe)
	rec_again = stage_have == 1;
	xsdk_log_write("restart stage: STAGE %d in %u us", stage_have, (unsigned)tb_us(tb_read() - t));
}

// Test 8, between frames once this frame's sound is through: what the front end asked for (out.req).
static void do_request(int req, int arg)
{
	switch (req) {
	case FE_REQ_RESTART_STAGE: restart_stage(arg); break;
	case FE_REQ_SAVE_STATE: state_save(arg / FE_SLOTS, arg % FE_SLOTS); break;
	case FE_REQ_LOAD_STATE: state_load(arg / FE_SLOTS, arg % FE_SLOTS); break;
	case FE_REQ_DELETE_STATE: state_delete(arg / FE_SLOTS, arg % FE_SLOTS); break;
	case FE_REQ_PLAY_REPLAY: replay_play(arg); break;
	case FE_REQ_DELETE_REPLAY: replay_delete(arg); break;
	case FE_REQ_KEEP_REPLAY: replay_keep(); break;
	case FE_REQ_DROP_REPLAY: xsdk_log_write("replays: not kept (%u frames)", (unsigned)rec.frames); break;
	}
}

// ---- the ROMs ----

static uint8_t *read_file(const char *path, size_t *len)
{
	FILE *f = fopen(path, "rb");
	if (!f)
		return NULL;
	fseek(f, 0, SEEK_END);
	const long n = ftell(f);
	fseek(f, 0, SEEK_SET);
	uint8_t *b = n > 0 ? malloc((size_t)n) : NULL;
	if (b && fread(b, 1, (size_t)n, f) != (size_t)n) {
		free(b);
		b = NULL;
	}
	fclose(f);
	*len = (size_t)n;
	return b;
}

static bool load_roms(BrRoms *roms)
{
	static const char *const paths[] = { "game:/batrider.zip", "game:/batriderj.zip", "game:/roms/batrider.zip" };
	for (unsigned i = 0; i < sizeof paths / sizeof paths[0]; i++) {
		size_t len = 0;
		uint8_t *zip = read_file(paths[i], &len);
		if (!zip) {
			xsdk_log_write("roms: %s not found", paths[i]);
			continue;
		}
		char err[160];
		const int r = romset_load(zip, len, roms, err, sizeof err);
		free(zip);
		if (!r) {
			xsdk_log_write("roms: batriderj loaded from %s (%u bytes)", paths[i], (unsigned)len);
			return true;
		}
		xsdk_log_write("roms: %s: %s", paths[i], err);
	}
	return false;
}

// ---- pads ----

// The first connected pad. Test 4: the front end (core/fe.c) maps it: stick or d-pad, A shot, B bomb, X special
// (through OPTIONS' button map), START start / the pause box, BACK the pause box, LB + RB the host menu.
static uint16_t pad_buttons(INPUT_GAMEPAD *g)
{
	for (uint32_t p = 0; p < 4; p++) {
		INPUT_STATE s = { 0 };
		if (XamInputGetState(p, 0, &s) == ERROR_SUCCESS) {
			*g = s.gamepad;
			return 1;
		}
	}
	memset(g, 0, sizeof *g);
	return 0;
}

static int stick_rescale(int v, int dead)
{
	int a;

	if (dead >= 32767)
		return 0;
	a = v < 0 ? -v : v;
	if (a <= dead)
		return 0;
	a = (a - dead) * 32767 / (32767 - dead);
	return v < 0 ? -a : a;
}

// The pad as the front end's bits: the d-pad or the stick past its dead zone (test 23: STICK DEADZONE from OPTIONS,
// fe_stick_dead(); test 1c: signed tests).
static uint16_t fe_bits(const INPUT_GAMEPAD *g)
{
	const uint16_t b = g->buttons;
	const int dead = fe_stick_dead();
	uint16_t f = 0;
	if (b & INPUT_GAMEPAD_DPAD_UP || g->thumb_ly > dead)
		f |= FE_UP;
	if (b & INPUT_GAMEPAD_DPAD_DOWN || g->thumb_ly < -dead)
		f |= FE_DOWN;
	if (b & INPUT_GAMEPAD_DPAD_LEFT || g->thumb_lx < -dead)
		f |= FE_LEFT;
	if (b & INPUT_GAMEPAD_DPAD_RIGHT || g->thumb_lx > dead)
		f |= FE_RIGHT;
	static const struct { uint16_t xinput, fe; } map[] = {
		{ INPUT_GAMEPAD_A, FE_A }, { INPUT_GAMEPAD_B, FE_B }, { INPUT_GAMEPAD_X, FE_X }, { INPUT_GAMEPAD_Y, FE_Y },
		{ INPUT_GAMEPAD_START, FE_START }, { INPUT_GAMEPAD_BACK, FE_BACK },
		{ INPUT_GAMEPAD_LEFT_SHOULDER, FE_LB }, { INPUT_GAMEPAD_RIGHT_SHOULDER, FE_RB },
	};
	for (unsigned i = 0; i < sizeof map / sizeof map[0]; i++)
		if (b & map[i].xinput)
			f |= map[i].fe;
	return f;
}

// Test 9: the buttons CONTROLS sets (fe.h FE_K_*), the triggers past XInput's threshold (ibara360's AF_TRIGGER), as
// SHOT / BOMB / SPECIAL bits for the pad fe_frame gets (and a replay records). Once a frame: AUTO SHOT counts frames.
enum { TRIGGER_DOWN = 30 };
static uint16_t game_bits(const INPUT_GAMEPAD *g)
{
	const uint16_t b = g->buttons;
	static const uint16_t key[FE_KEYS - 2] = { INPUT_GAMEPAD_A, INPUT_GAMEPAD_B, INPUT_GAMEPAD_X, INPUT_GAMEPAD_Y,
		INPUT_GAMEPAD_LEFT_SHOULDER, INPUT_GAMEPAD_RIGHT_SHOULDER };
	unsigned down = 0;
	for (int k = 0; k < FE_KEYS - 2; k++)
		if (b & key[k])
			down |= 1u << k;
	if (g->left_trigger > TRIGGER_DOWN)
		down |= 1u << FE_K_LT;
	if (g->right_trigger > TRIGGER_DOWN)
		down |= 1u << FE_K_RT;
	return fe_controls(down);
}

static uint32_t us_since(const struct timespec *a)
{
	struct timespec n;
	clock_gettime(CLOCK_MONOTONIC, &n);
	return (uint32_t)((n.tv_sec - a->tv_sec) * 1000000 + (n.tv_nsec - a->tv_nsec) / 1000);
}

static void error_screen(uint32_t width, uint32_t height)
{
	// No ROMs: a dark red screen until BACK (the log says what was looked for).
	for (;;) {
		INPUT_GAMEPAD g;
		pad_buttons(&g);
		if (g.buttons & INPUT_GAMEPAD_BACK)
			return;
		uint32_t address;
		if (!NT_SUCCESS(xsdk_present_begin(&address, BEGIN_TIMEOUT_MS)))
			return;
		xsdk_gpu_set_target(width, height);
		xsdk_gpu_resolve(address, width, height, ERROR_ARGB);
		xsdk_present_end();
	}
}

// ---- the front end's platform ----

static void fe_log(const char *fmt, ...)
{
	char line[LOG_CHARS];
	va_list ap;
	va_start(ap, fmt);
	vsnprintf(line, sizeof line, fmt, ap);
	va_end(ap);
	xsdk_log_write("%s", line);
}

// Before the front end resets the board for a MODE change: the sound thread's chip copy is reset with the board's.
static void fe_quiesce(void)
{
	wait_for(&sound.done, sound.kick);
}

static const char *const screen_names[] = { "YOKO", "TATE A", "TATE B" };
_Static_assert((int)SCREEN_YOKO == (int)FE_YOKO && (int)SCREEN_TATE_A == (int)FE_TATE_A &&
	(int)SCREEN_TATE_B == (int)FE_TATE_B, "the host menu's SCREEN indexes the quads");

// ---- test 14: the faster boot (user: "faster boot with a NOW LOADING ticker") ----
// Test 13's boot: the xsdk logo held 1.5 s doing nothing, then the zip read and unpacked on one thread (1034 ms), the
// graphics decoded a pixel at a time (936 ms), the menu sounds rendered by the board (938 ms). Now: the logo fades in
// while a loader thread reads the zip; its members unpack on four hardware threads (romset_set_runner); the graphics
// decode a row at a time (vdp.c); the menu sounds come from a file made at the first boot (batrider360_menusnd.bin);
// from the ROMs on a NOW LOADING ticker (a GADGETS panel in the board's own font, its glyphs read straight from the
// program ROM at 0x100000, the same the 68000 copies to the text layer) shows until the main loop's first frame.

enum { BOOT_HELPERS = 3, TICKER_THREAD = 2, TICKER_STEP = 5, TICKER_BLOCKS = 12, TICKER_FADE = 12, GLYPHS_ROM = 0x100000 };
static const uint32_t boot_hw[BOOT_HELPERS] = { 2, 4, 1 };   // the other two cores first (the main thread is on 0)

static struct {
	void (*fn)(int, void *);
	void *arg;
	int n, next;
} run_job;

static void run_take(void)
{
	for (;;) {
		const int i = __atomic_fetch_add(&run_job.next, 1, __ATOMIC_ACQ_REL);
		if (i >= run_job.n)
			return;
		run_job.fn(i, run_job.arg);
	}
}

static uint32_t run_main(void *context)
{
	(void)context;
	run_take();
	return 0;
}

// romset's runner: the calling thread and BOOT_HELPERS threads take the jobs in turn
static void boot_runner(void (*fn)(int, void *), void *arg, int n)
{
	run_job.fn = fn;
	run_job.arg = arg;
	run_job.n = n;
	__atomic_store_n(&run_job.next, 0, __ATOMIC_RELEASE);
	HANDLE h[BOOT_HELPERS];
	int k = 0;
	for (int i = 0; i < BOOT_HELPERS; i++)
		if (NT_SUCCESS(xsdk_thread_create_on(&h[k], WORKER_STACK, run_main, NULL, boot_hw[i])))
			k++;
	run_take();
	for (int i = 0; i < k; i++) {
		NtWaitForSingleObjectEx(h[i], 0, 0, NULL);
		NtClose(h[i]);
	}
}

static bool load_roms(BrRoms *roms);
static BrRoms boot_roms;
static bool boot_have_roms;
static uint32_t boot_rom_ms;

static uint32_t loader_main(void *context)
{
	(void)context;
	struct timespec t0;
	clock_gettime(CLOCK_MONOTONIC, &t0);
	boot_have_roms = load_roms(&boot_roms);
	boot_rom_ms = (uint32_t)(us_since(&t0) / 1000);
	return 0;
}

// the menu sounds: the file of an earlier boot, else rendered and the file written for the next
static void menu_sounds(void)
{
	static const char path[] = "game:/batrider360_menusnd.bin";
	struct timespec t0;
	clock_gettime(CLOCK_MONOTONIC, &t0);
	size_t len = 0;
	uint8_t *b = read_file(path, &len);
	const bool cached = b && len <= MENUSND_FILE_MAX && !menusnd_unpack(b, (int)len);
	free(b);
	if (!cached) {
		const int ms = menusnd_render();
		uint8_t *f = ms ? NULL : malloc(MENUSND_FILE_MAX);
		const int n = f ? menusnd_pack(f) : 0;
		FILE *o = n ? fopen(path, "wb") : NULL;
		const bool written = o && fwrite(f, 1, (size_t)n, o) == (size_t)n;
		if (o)
			fclose(o);
		free(f);
		xsdk_log_write("menu sounds: %s (%s)", ms ? "out of memory" : "made", written ? "batrider360_menusnd.bin "
			"written for the next boot" : "batrider360_menusnd.bin NOT written");
	}
	xsdk_log_write("menu sounds: %s in %u ms (cursor %d, decide %d, pause %d frames)", cached ?
		"read from batrider360_menusnd.bin" : "made", (unsigned)(us_since(&t0) / 1000), menusnd_frames(MS_CURSOR),
		menusnd_frames(MS_DECIDE), menusnd_frames(MS_PAUSE));
}

// The ticker: the display's frames from its own thread while the main thread loads (the workers are not up yet, so
// it has the GPU, texels and tex[] to itself). A GADGETS panel, NOW LOADING on its plate, a lit run of blocks
// crossing a row of them; it fades in, and out once ticker_stop asks.
static volatile int tk_state;          // 1 running, 2 fade out asked, 0 done
static HANDLE tk_thread;
static uint32_t tk_w, tk_h, tk_frames;
static int tk_wide;

static void ticker_picture(uint32_t frame, int level)
{
	md_target(texels);
	md_fill(0, 0, MD_W, MD_H, 0xFF000000u);
	const int bw = 12, gap = 6, row = TICKER_BLOCKS * (bw + gap) - gap;
	const int w = row + 2 * 26, h = MD_TOP + MD_BOTTOM + 34, x = (MD_W - w) / 2, y = (MD_H - h) / 2;
	md_panel(x, y, w, h);
	static const char text[] = "NOW LOADING";
	md_text(x + (w - md_text_w(3, text)) / 2, y + MD_PLATE_Y + (MD_PLATE_H - 12) / 2, 3, MD_YELLOW, text);
	const int head = (int)(frame / TICKER_STEP) % (TICKER_BLOCKS + 3);
	for (int i = 0; i < TICKER_BLOCKS; i++) {
		const int d = head - i;      // the run: its head, then two dimmer blocks behind
		const uint32_t c = d == 0 ? 0xFFFFC040u : d == 1 ? 0xFFC08020u : d == 2 ? 0xFF704010u : 0xFF282828u;
		md_fill(x + 26 + i * (bw + gap), y + MD_BODY_Y + 10, bw, bw, c);
	}
	front_fade(texels, level);
}

static uint32_t ticker_main(void *context)
{
	(void)context;
	FeOut o;
	memset(&o, 0, sizeof o);
	o.screen = FE_YOKO;
	o.picture = FE_PIC_FULL;
	o.wide = tk_wide;
	o.bright = 100;
	int out = -1;                      // frames of the fade out, -1 not begun
	for (uint32_t k = 0; out < TICKER_FADE; k++) {
		if (out < 0 && __atomic_load_n(&tk_state, __ATOMIC_ACQUIRE) == 2)
			out = 0;
		const int in = k < TICKER_FADE ? (int)k * 256 / TICKER_FADE : 256;
		const int level = out < 0 ? in : in * (TICKER_FADE - out) / TICKER_FADE;
		ticker_picture(k, level);
		const int t = (int)(k % TEXTURES);
		xsdk_texture_upload(&tex[t], 0, texels, TEX_W * 4);
		uint32_t address;
		if (!NT_SUCCESS(xsdk_present_begin(&address, BEGIN_TIMEOUT_MS)))
			break;
		draw(&o, NULL, t, NULL, address, tk_w, tk_h);
		xsdk_present_end();
		tk_frames = k + 1;
		if (out >= 0)
			out++;
	}
	__atomic_store_n(&tk_state, 0, __ATOMIC_RELEASE);
	return 0;
}

// the board's font from the program ROM's glyphs (vdp_text_glyphs' pixels: 1024 x 64, a nibble each; the ROM holds
// them in pixel order, two a byte), then the ticker's thread
static void ticker_start(const uint8_t *prg, uint32_t width, uint32_t height, int wide)
{
	uint8_t *glyphs = malloc(1024 * 64);   // (on the heap: .bss grows the .xex)
	if (glyphs)
		for (int i = 0; i < 1024 * 32; i++) {
			glyphs[i * 2] = prg[GLYPHS_ROM + i] >> 4;
			glyphs[i * 2 + 1] = prg[GLYPHS_ROM + i] & 15;
		}
	const int font = md_font(glyphs);
	free(glyphs);
	if (!font) {
		xsdk_log_write("now loading: no letters in the program ROM at 0x%X (no ticker)", (unsigned)GLYPHS_ROM);
		return;
	}
	tk_w = width;
	tk_h = height;
	tk_wide = wide;
	tk_state = 1;
	if (!NT_SUCCESS(xsdk_thread_create_on(&tk_thread, WORKER_STACK, ticker_main, NULL, TICKER_THREAD))) {
		tk_state = 0;
		xsdk_log_write("now loading: the ticker's thread did not start");
	}
}

static void ticker_stop(void)
{
	if (!tk_state)
		return;
	__atomic_store_n(&tk_state, 2, __ATOMIC_RELEASE);
	NtWaitForSingleObjectEx(tk_thread, 0, 0, NULL);
	NtClose(tk_thread);
	xsdk_log_write("now loading: %u frames shown", (unsigned)tk_frames);
}

// v0.20 (user: "stop the game from generating batrider360 log files"): xsdk's start opened batrider360.log before
// main; it is closed and deleted here, so lines go nowhere from now on. xsdk's log lock exists by now, so remove()'s
// allocations may log (ibara360 test 89 hung on a delete before the lock). batrider360_log_on.txt beside the .xex keeps
// the log, for a hardware test.
static void log_file_off(void)
{
	FILE *f = fopen("game:/batrider360_log_on.txt", "rb");
	if (f) {
		fclose(f);
		xsdk_log_write("log: kept, as batrider360_log_on.txt asks");
		return;
	}
	xsdk_log_close();
	(void)remove("game:/batrider360.log");
}

/* test 26: where the main loop is, for the stall detector and the fault handler */
enum { AT_TOP, AT_PAD, AT_BOARD, AT_AFTER_BOARD, AT_SOUND_HAND, AT_SNAP_WAIT, AT_SNAP, AT_REQUEST, AT_VIDEO_WAIT,
	AT_LOWLAG, AT_GADGET, AT_DRAW, AT_PRESENT, AT_STATS, AT_N };
static const char *main_at_name(void)
{
	static const char *const names[AT_N] = { "loop top", "pad", "board step", "after board", "sound hand-over",
		"wait for sound (states/replays)", "state/replay save or load", "request", "wait for video",
		"low latency wait", "gadget hand-over", "draw", "present", "stats" };
	const uint32_t a = dbg_at;
	return a < AT_N ? names[a] : "?";
}

// ---- test 44: boot intro ----

static uint32_t intro_be32(const unsigned char *p)
{
	return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3];
}

static int intro_inflate(const unsigned char *z, uint32_t zlen, void *out, uint32_t outlen)
{
	z_stream st;
	uLongf got = outlen;

	memset(&st, 0, sizeof(st));
	st.next_in = (Bytef *)z;
	st.avail_in = zlen;
	if (inflateInit(&st) != Z_OK)
		return -1;
	st.next_out = (Bytef *)out;
	st.avail_out = outlen;
	if (inflate(&st, Z_FINISH) != Z_STREAM_END) {
		inflateEnd(&st);
		return -1;
	}
	got = outlen - st.avail_out;
	inflateEnd(&st);
	return got == outlen ? 0 : -1;
}

static int intro_init(int screen, int wide)
{
	const unsigned char *p = intro_bin;
	uint32_t magic, ver, nframes, fps, vw, vh, logo_w, logo_h;
	uint32_t audio_off, audio_zlen, logo_off, logo_zlen, table_off, vid_fade_start;
	uint32_t tate_nframes, tate_fade_start, tate_table_off;
	uint32_t need;
	uint64_t t0;
	int i;
	int tate = (screen != SCREEN_YOKO);

	intro_ready = 0;
	intro_screen = screen;
	intro_wide = wide;
	t0 = tb_read();
	if (!p)
		return -1;
	magic = intro_be32(p + 0);
	ver = intro_be32(p + 4);
	nframes = intro_be32(p + 8);
	fps = intro_be32(p + 12);
	vw = intro_be32(p + 16);
	vh = intro_be32(p + 20);
	intro_vid_hx = intro_be32(p + 24);
	intro_vid_hy = intro_be32(p + 28);
	logo_w = intro_be32(p + 32);
	logo_h = intro_be32(p + 36);
	intro_logo_hx = intro_be32(p + 40);
	intro_logo_hy = intro_be32(p + 44);
	intro_logo_bg = intro_be32(p + 48) & 0xFFFFFFu;
	intro_audio_frames = intro_be32(p + 52);
	audio_off = intro_be32(p + 56);
	audio_zlen = intro_be32(p + 60);
	logo_off = intro_be32(p + 64);
	logo_zlen = intro_be32(p + 68);
	table_off = intro_be32(p + 72);
	vid_fade_start = intro_be32(p + 76);
	tate_nframes = intro_be32(p + 80);
	tate_table_off = intro_be32(p + 84);
	tate_fade_start = intro_be32(p + 88);
	intro_audio_end = intro_be32(p + 92); /* word 23: audio_end_frame */

	if (magic != INTRO_MAGIC || ver != INTRO_VER || vw != INTRO_VID_W || vh != INTRO_VID_H ||
	    logo_w != INTRO_VID_W || logo_h != 832u || fps != 60u) {
		xsdk_log_write("intro: BAD HEADER (magic=%08X ver=%u %ux%u fps=%u)", magic, ver, vw, vh, fps);
		return -1;
	}
	need = table_off + nframes * 12u;
	if (need > INTRO_BIN_SIZE || audio_off + audio_zlen > INTRO_BIN_SIZE ||
	    logo_off + logo_zlen > INTRO_BIN_SIZE) {
		xsdk_log_write("intro: TABLE/BLOB OUTSIDE intro.bin");
		return -1;
	}
	for (i = 0; i < (int)nframes; i++) {
		const unsigned char *e = p + table_off + (uint32_t)i * 12u;
		uint32_t off = intro_be32(e), zlen = intro_be32(e + 4);
		if (off + zlen > INTRO_BIN_SIZE) {
			xsdk_log_write("intro: FRAME %d OUTSIDE intro.bin", i);
			return -1;
		}
	}

	if (vid_fade_start == 0 || vid_fade_start > nframes)
		vid_fade_start = nframes;
	
	/* Check tate table if present */
	if (tate_nframes > 0) {
		if (tate_table_off + tate_nframes * 12u > INTRO_BIN_SIZE) {
			xsdk_log_write("intro: TATE TABLE OUTSIDE intro.bin");
			return -1;
		}
		for (i = 0; i < (int)tate_nframes; i++) {
			const unsigned char *e = p + tate_table_off + (uint32_t)i * 12u;
			uint32_t off = intro_be32(e), zlen = intro_be32(e + 4);
			if (off + zlen > INTRO_BIN_SIZE) {
				xsdk_log_write("intro: TATE FRAME %d OUTSIDE intro.bin", i);
				return -1;
			}
		}
		if (tate_fade_start == 0 || tate_fade_start > tate_nframes)
			tate_fade_start = tate_nframes;
	}
	
	if (intro_audio_end == 0 || intro_audio_end < vid_fade_start)
		intro_audio_end = vid_fade_start;
	intro_base = p;
	intro_nframes = nframes;
	intro_vid_fade_start = vid_fade_start;
	intro_tate_nframes = tate_nframes;
	intro_tate_table_off = tate_table_off;
	intro_tate_fade_start = tate_fade_start;

	/* Two DXT1 textures: one size for both tracks cannot work (1280x720 vs 720x1280).
	 * Create the textures for the track that will play: tate ? 720x1280 : 1280x720. */
	if (tate) {
		for (i = 0; i < 2; i++) {
			intro_tex_ok[i] = NT_SUCCESS(xsdk_texture_create(&intro_tex[i], XSDK_FORMAT_DXT1, INTRO_TATE_VID_W, INTRO_TATE_VID_H, 1, false)) ? 1 : 0;
			if (!intro_tex_ok[i]) {
				xsdk_log_write("intro: NO DXT1 TEXTURE %d (TATE)", i);
				return -1;
			}
		}
	} else {
		for (i = 0; i < 2; i++) {
			intro_tex_ok[i] = NT_SUCCESS(xsdk_texture_create(&intro_tex[i], XSDK_FORMAT_DXT1, INTRO_VID_W, INTRO_VID_H, 1, false)) ? 1 : 0;
			if (!intro_tex_ok[i]) {
				xsdk_log_write("intro: NO DXT1 TEXTURE %d", i);
				return -1;
			}
		}
	}

	/* one 460800-byte scratch for frame inflation */
	intro_scratch = (unsigned char *)malloc(INTRO_FRAME_BYTES);
	if (!intro_scratch) {
		xsdk_log_write("intro: NO SCRATCH");
		return -1;
	}

	/* logo: inflate into A8R8G8B8 texture */
	{
		unsigned char *logo_raw = (unsigned char *)malloc((size_t)logo_w * logo_h * 4u);
		if (!logo_raw) {
			xsdk_log_write("intro: NO LOGO BUFFER");
			return -1;
		}
		if (intro_inflate(p + logo_off, logo_zlen, logo_raw, logo_w * logo_h * 4u)) {
			xsdk_log_write("intro: LOGO INFLATE FAILED");
			free(logo_raw);
			return -1;
		}
		// Create texture from logo data - similar to make_tex pattern
		NTSTATUS st = xsdk_texture_create(&intro_logo_tex, XSDK_FORMAT_A8R8G8B8, logo_w, logo_h, 1, true);
		if (!NT_SUCCESS(st)) {
			xsdk_log_write("intro: LOGO TEXTURE CREATE FAILED: 0x%08X", (unsigned)st);
			free(logo_raw);
			return -1;
		}
		xsdk_texture_upload(&intro_logo_tex, 0, logo_raw, logo_w * 4);
		xsdk_gpu_invalidate(intro_logo_tex.address, intro_logo_tex.size_bytes);
		free(logo_raw);
		intro_logo_ok = 1;
	}

	/* audio: inflate into malloc'd int16 buffer (s16 BE stereo 48 kHz) */
	{
		uint32_t audio_bytes = intro_audio_frames * 4u; // stereo s16 = 4 bytes/frame
		int16_t *abuf = (int16_t *)malloc(audio_bytes);
		unsigned char *zbuf;
		if (!abuf) {
			xsdk_log_write("intro: NO AUDIO BUFFER");
			return -1;
		}
		zbuf = (unsigned char *)malloc(audio_bytes);
		if (!zbuf) {
			free(abuf);
			xsdk_log_write("intro: NO AUDIO TEMP");
			return -1;
		}
		if (intro_inflate(p + audio_off, audio_zlen, zbuf, audio_bytes)) {
			xsdk_log_write("intro: AUDIO INFLATE FAILED");
			free(zbuf);
			free(abuf);
			return -1;
		}
		/* s16 BE in file -> CPU order */
		for (i = 0; i < (int)(audio_bytes / 2u); i++)
			abuf[i] = (int16_t)((uint16_t)zbuf[i * 2] << 8 | zbuf[i * 2 + 1]);
		free(zbuf);
		intro_audio = abuf;
		
		/* Convert to float bit patterns (uint32_t) for XAudio callback (no floating point in callback).
		 * FIX 1: intro_audio_frames is a count of SAMPLES (stereo pairs), not 256-sample blocks. */
		intro_audio_L = (uint32_t *)malloc((size_t)intro_audio_frames * 4u);
		intro_audio_R = (uint32_t *)malloc((size_t)intro_audio_frames * 4u);
		if (!intro_audio_L || !intro_audio_R) {
			xsdk_log_write("intro: NO AUDIO FLOAT BUFFERS");
			if (intro_audio_L) { free(intro_audio_L); intro_audio_L = NULL; }
			if (intro_audio_R) { free(intro_audio_R); intro_audio_R = NULL; }
			return -1;
		}
		for (uint32_t s = 0; s < intro_audio_frames; s++) {
			float l = (float)intro_audio[s * 2] / 32768.0f;
			float r = (float)intro_audio[s * 2 + 1] / 32768.0f;
			uint32_t lbits, rbits;
			memcpy(&lbits, &l, 4);
			memcpy(&rbits, &r, 4);
			intro_audio_L[s] = lbits;
			intro_audio_R[s] = rbits;
		}
	}

	/* Load intro.frag shader for alpha modulation */
	NTSTATUS st = xsdk_shader_load(&intro_ps, intro_frag.container, intro_frag.container_bytes);
	if (!NT_SUCCESS(st)) {
		xsdk_log_write("intro: intro.frag load failed: 0x%08X", (unsigned)st);
		return -1;
	}
	// Set up blend state for crossfade/fade (same as ibara's b_alpha)
	const XsdkBlend alpha = { .color_source = XSDK_BLEND_SRC_ALPHA, .color_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA,
	                          .color_op = XSDK_BLEND_OP_ADD, .alpha_source = XSDK_BLEND_ONE,
	                          .alpha_dest = XSDK_BLEND_ONE_MINUS_SRC_ALPHA, .alpha_op = XSDK_BLEND_OP_ADD,
	                          .write_mask = XSDK_WRITE_ALL };
	xsdk_gpu_blend_state(&b_alpha, &alpha);

	intro_quad_next = 0;
	for (int i = 0; i < INTRO_QUADS; i++) {
		intro_quads[i] = xsdk_gpu_alloc(QUAD_VERTICES * STRIDE_BYTES);
		if (!intro_quads[i]) {
			xsdk_log_write("intro: NO QUAD BUFFER");
			for (int j = 0; j < i; j++) {
				xsdk_gpu_free(intro_quads[j]);
				intro_quads[j] = NULL;
			}
			return -1;
		}
	}

	intro_ready = 1;
	intro_frame = -1;
	intro_tex_cur = 0;
	intro_shown = 0;
	intro_dropped = 0;
	intro_logo_t = 0;
	intro_phase = INTRO_PH_XFADE;
	intro_holding = 0;
	intro_state = ST_INTRO_VID;
	intro_done = 0;
	intro_skipped = 0;
	intro_armed = 0;
	xsdk_log_write("intro: READY, %u FRAMES (FADE %u), %u AUDIO FRAMES, LOGO %ux%u, SCREEN %d ASPECT %s",
	           nframes, vid_fade_start, intro_audio_frames, logo_w, logo_h, screen, wide ? "16:9" : "4:3");
	return 0;
}

/* Get the table offset for the current track (tate or landscape) */
static uint32_t intro_get_table_off(void)
{
	const int tate = (intro_screen != SCREEN_YOKO);
	return tate ? intro_tate_table_off : intro_be32(intro_base + 72);
}

/* Get the number of frames for the current track */
static uint32_t intro_get_nframes(void)
{
	const int tate = (intro_screen != SCREEN_YOKO);
	return tate ? intro_tate_nframes : intro_nframes;
}

/* Get the fade start frame for the current track */
static uint32_t intro_get_fade_start(void)
{
	const int tate = (intro_screen != SCREEN_YOKO);
	return tate ? intro_tate_fade_start : intro_vid_fade_start;
}

/* Get the video dimensions for the current track */
static void intro_get_vid_dims(uint32_t *w, uint32_t *h)
{
	const int tate = (intro_screen != SCREEN_YOKO);
	if (tate) {
		*w = INTRO_TATE_VID_W;
		*h = INTRO_TATE_VID_H;
	} else {
		*w = INTRO_VID_W;
		*h = INTRO_VID_H;
	}
}

/* Get the row_bytes for texture upload for the current track */
static uint32_t intro_get_row_bytes(void)
{
	const int tate = (intro_screen != SCREEN_YOKO);
	return tate ? 1440u : 2560u; /* (width / 4) * 8 */
}

static void intro_show_frame(int n)
{
	uint32_t table_off = intro_get_table_off();
	const unsigned char *e = intro_base + table_off + (uint32_t)n * 12u;
	uint32_t off = intro_be32(e);
	uint32_t zlen = intro_be32(e + 4);
	int dst = intro_tex_cur ^ 1;

	if (intro_inflate(intro_base + off, zlen, intro_scratch, INTRO_FRAME_BYTES)) {
		xsdk_log_write("intro: FRAME %d INFLATE FAILED", n);
		return;
	}
	uint32_t row_bytes = intro_get_row_bytes();
	xsdk_texture_upload(&intro_tex[dst], 0, intro_scratch, row_bytes);
	xsdk_gpu_invalidate(intro_tex[dst].address, intro_tex[dst].size_bytes);
	intro_tex_cur = dst;
	intro_frame = n;
	intro_shown++;
}

static void intro_end_to_boot(void)
{
	intro_done = 1;
	xsdk_log_write("intro: DONE");
}

static int intro_phase_len(int p)
{
	switch (p) {
	case INTRO_PH_XFADE:
		return intro_xfade_len;
	case INTRO_PH_HOLD:
		return INTRO_HOLD_LEN;
	default:
		return INTRO_BLACK_LEN;
	}
}

static float intro_frac(int p)
{
	const int n = intro_phase_len(p);
	float f;

	if (n <= 0)
		return 1.0f;
	f = (float)intro_logo_t / (float)n;
	if (f > 1.0f)
		f = 1.0f;
	return f;
}

static void intro_begin_logo(int xfade_len)
{
	intro_xfade_len = xfade_len;
	intro_phase = INTRO_PH_XFADE;
	intro_logo_t = 0;
	intro_state = ST_INTRO_LOGO;
	intro_logo_tb = tb_read();
	intro_logo_ticks = 0;
}

static void intro_enter_black(int from, float t)
{
	intro_frozen_phase = from;
	intro_frozen_t = t;
	intro_phase = INTRO_PH_BLACK;
	intro_logo_t = 0;
	intro_logo_tb = tb_read();
	intro_logo_ticks = 0;
}

static void intro_advance(void)
{
	intro_logo_t++;
	while (intro_logo_t >= intro_phase_len(intro_phase)) {
		if (intro_phase == INTRO_PH_BLACK) {
			intro_end_to_boot();
			return;
		}
		if (intro_phase == INTRO_PH_HOLD) {
			intro_enter_black(INTRO_PH_HOLD, 1.0f);
			return;
		}
		intro_phase++;
		intro_logo_t = 0;
	}
}

static void intro_start_vid(void)
{
	intro_frame = -1;
	intro_tex_cur = 0;
	intro_shown = 0;
	intro_dropped = 0;
	intro_phase = INTRO_PH_XFADE;
	intro_logo_t = 0;
	intro_holding = 0;
	intro_armed = 0; /* fix: ignore button held from dashboard */
	intro_state = ST_INTRO_VID;
	intro_done = 0;
	intro_skipped = 0;
	intro_t0 = tb_read();
	xsdk_log_write("intro: START");
}

static void intro_step(unsigned press)
{
	uint32_t fade_start = intro_get_fade_start();
	uint32_t nframes = intro_get_nframes();
	uint32_t hold_to = intro_audio_end + INTRO_HOLD_AFTER_JINGLE;

	if (intro_state == ST_INTRO_VID) {
		/* Fix: ignore button held from dashboard on first frame */
		if (!intro_armed) {
			if (!(press & (FE_A | FE_B | FE_START))) {
				intro_armed = 1;
				xsdk_log_write("intro: SKIP ARMED AT FRAME 0");
			}
		}

		if (intro_armed && (press & (FE_A | FE_B | FE_START))) {
			/* skip in video -> crossfade with 12 frames */
			intro_skipped = 1;
			xsdk_log_write("intro: VIDEO SKIPPED AT FRAME %d", intro_frame < 0 ? 0 : intro_frame);
			intro_begin_logo(INTRO_SKIP_LEN);
			return;
		}
		{
			uint64_t now = tb_read();
			uint32_t want = (uint32_t)((uint64_t)tb_us(now - intro_t0) * 60u / 1000000u);

			if (want >= fade_start) {
				/* V2 hold of frame fade_start-1 until INTRO_HOLD_AFTER_JINGLE frames after the jingle */
				if (intro_frame != (int)fade_start - 1 && fade_start > 0)
					intro_show_frame((int)fade_start - 1);
				if (!intro_holding) {
					intro_holding = 1;
					xsdk_log_write("intro: VIDEO DONE, %u FRAMES SHOWN, %u DROPPED, HOLD TO FRAME %u",
					           intro_shown,
					           intro_shown ? (fade_start > intro_shown ? fade_start - intro_shown : 0) : 0, hold_to);
				}
				if (want < hold_to)
					return;
				intro_begin_logo(INTRO_XFADE_LEN);
				return;
			}
			if ((int)want != intro_frame) {
				if (intro_frame >= 0 && (int)want > intro_frame + 1)
					intro_dropped += (unsigned)((int)want - intro_frame - 1);
				if ((int)want < (int)nframes)
					intro_show_frame((int)want);
			}
		}
		return;
	}

	/* Logo state */
	if ((press & (FE_A | FE_B | FE_START)) && intro_phase != INTRO_PH_BLACK) {
		intro_skipped = 1;
		xsdk_log_write("intro: LOGO SKIPPED");
		intro_enter_black(intro_phase, intro_frac(intro_phase));
		return;
	}
	{
		uint64_t now = tb_read();
		uint32_t total = (uint32_t)((uint64_t)tb_us(now - intro_logo_tb) * 60u / 1000000u);
		uint32_t due = total - intro_logo_ticks;
		while (due > 0) {
			int prev_state = intro_state;
			int prev_phase = intro_phase;
			intro_advance();
			if (intro_done || intro_state != prev_state || intro_phase != prev_phase)
				break;
			intro_logo_ticks++;
			due--;
		}
	}
}

/* test 44 FIX 2: landscape rule: cover the canvas, but keep the content (half extents hx, hy) inside 92% of it */
static float intro_fit(float W, float H, float src_w, float src_h, uint32_t hx, uint32_t hy)
{
	float s = W / src_w > H / src_h ? W / src_w : H / src_h;

	if (hx && 0.92f * W / (2.0f * hx) < s) s = 0.92f * W / (2.0f * hx);
	if (hy && 0.92f * H / (2.0f * hy) < s) s = 0.92f * H / (2.0f * hy);
	return s;
}

/* FIX 1 item 5: one picture draw; the whole canvas is covered (CLAMP edge texels fill the rest). */
static void intro_quad(const XsdkTexture *t, float src_w, float src_h, float s, float m, float a,
	uint32_t width, uint32_t height)
{
	const int tate = (intro_screen != SCREEN_YOKO);
	const float W = tate ? 720.0f : (intro_wide ? 1280.0f : 960.0f);
	const float H = tate ? (intro_wide ? 1280.0f : 960.0f) : 720.0f;
	const float qw = src_w * s, qh = src_h * s, qx = (W - qw) * 0.5f, qy = (H - qh) * 0.5f;
	const float u0 = -qx / qw, u1 = (W - qx) / qw, v0 = -qy / qh, v1 = (H - qy) / qh;
	float uv[4][2];
	for (int i = 0; i < 4; i++) {
		uv[i][0] = u0 + (u1 - u0) * uv_canvas[intro_screen][i][0];
		uv[i][1] = v0 + (v1 - v0) * uv_canvas[intro_screen][i][1];
	}
	const float full[4] = { 0.0f, (float)width, 0.0f, (float)height };
	volatile uint32_t *q = intro_quads[intro_quad_next];
	intro_quad_next = (intro_quad_next + 1) % INTRO_QUADS;
	put_quad(q, full, width, height, uv);

	xsdk_gpu_set_shaders(&vs, &intro_ps);
	const float turn_id[4] = { 1.0f, 0.0f, 0.0f, 0.0f };
	xsdk_gpu_set_vertex_constants(QUAD_VERT_PUSH, turn_id, 1);
	xsdk_built_shader_set_literals(&quad_vert);
	xsdk_built_shader_set_literals(&intro_frag);
	const float a4[4] = { m, a, 0.0f, 0.0f };
	xsdk_gpu_set_pixel_constants(INTRO_FRAG_PUSH, a4, 1);
	xsdk_gpu_set_blend(&b_alpha);
	xsdk_gpu_set_texture(frags[FRAG_PLAIN].sampler, t, &samp);
	xsdk_gpu_set_vertices(0, xsdk_gpu_address(q), QUAD_VERTICES * STRIDE_BYTES);
	xsdk_gpu_draw(XSDK_PRIMITIVE_TRIANGLE_LIST, QUAD_VERTICES);
}

// XAudio callback for intro audio - uses separate driver
static uint32_t intro_audio_driver = 0;
static volatile uint32_t intro_audio_frame = 0;

static void intro_play_frame(const uint32_t *context)
{
	(void)context;
	static uint32_t next;
	const uint32_t current = __atomic_load_n(&intro_audio_driver, __ATOMIC_ACQUIRE);
	if (!current || !intro_aframes)
		return;
	uint32_t *const f = (uint32_t *)(intro_aframes + next * FRAME_CHANNELS * CHANNEL_SAMPLES);
	next = (next + 1) % AUDIO_FRAMES;

	const uint32_t block = __atomic_load_n(&intro_audio_frame, __ATOMIC_ACQUIRE);
	for (uint32_t i = 0; i < CHANNEL_SAMPLES; i++) {
		const uint32_t s = block * CHANNEL_SAMPLES + i;
		f[i] = s < intro_audio_frames ? intro_audio_L[s] : 0;
		f[CHANNEL_SAMPLES + i] = s < intro_audio_frames ? intro_audio_R[s] : 0;
	}
	/* Channels 2-5 zero */
	for (uint32_t i = 0; i < CHANNEL_SAMPLES; i++) {
		f[2 * CHANNEL_SAMPLES + i] = 0;
		f[3 * CHANNEL_SAMPLES + i] = 0;
		f[4 * CHANNEL_SAMPLES + i] = 0;
		f[5 * CHANNEL_SAMPLES + i] = 0;
	}
	__atomic_fetch_add(&intro_audio_frame, 1, __ATOMIC_RELEASE);
	XAudioSubmitRenderDriverFrame(current, (const float *)f);
}

// Blocking intro play function
static void intro_play(uint32_t width, uint32_t height)
{
	if (!intro_ready)
		return;

	/* FIX 1 item 2: intro's own audio render frames (start_audio() hasn't run yet). */
	const uint32_t audio_bytes = AUDIO_FRAMES * FRAME_CHANNELS * CHANNEL_SAMPLES * 4u;
	intro_aframes = (float *)MmAllocatePhysicalMemoryEx(0, audio_bytes, PAGE_READWRITE, 0, UINT32_MAX, 0);
	if (!intro_aframes) {
		xsdk_log_write("intro: NO AUDIO FRAME BUFFER");
		return;
	}
	memset(intro_aframes, 0, audio_bytes);

	intro_start_vid();

	/* Register XAudio client for intro audio (separate from game audio). */
	const XAUDIO_RENDER_DRIVER_CLIENT client = { .callback = intro_play_frame, .context = 0 };
	uint32_t registered = 0;
	uint32_t result = XAudioRegisterRenderDriverClient(&client, &registered);
	if (result != ERROR_SUCCESS) {
		xsdk_log_write("intro: XAudioRegisterRenderDriverClient failed: 0x%08X", (unsigned)result);
		MmFreePhysicalMemory(0, intro_aframes);
		intro_aframes = NULL;
		return;
	}
	__atomic_store_n(&intro_audio_driver, registered, __ATOMIC_RELEASE);
	__atomic_store_n(&intro_audio_frame, 0, __ATOMIC_RELEASE);

	for (;;) {
		INPUT_GAMEPAD g;
		pad_buttons(&g);
		unsigned press = fe_bits(&g) | game_bits(&g);

		intro_step(press);

		/* FIX 1 item 6: one present per vblank, no sleep. */
		uint32_t address = 0;
		if (NT_SUCCESS(xsdk_present_begin(&address, BEGIN_TIMEOUT_MS))) {
			xsdk_gpu_set_target(width, height);

			const int tate = (intro_screen != SCREEN_YOKO);
			const float W = tate ? 720.0f : (intro_wide ? 1280.0f : 960.0f);
			const float H = tate ? (intro_wide ? 1280.0f : 960.0f) : 720.0f;
			uint32_t vid_w, vid_h;
			intro_get_vid_dims(&vid_w, &vid_h);
			const float vscale = tate ? W / 720.0f
			                          : intro_fit(W, H, (float)vid_w, (float)vid_h, intro_vid_hx, intro_vid_hy);
			const float ls = intro_logo_hx ? (tate ? 0.60f : 0.40f) * W / (2.0f * (float)intro_logo_hx)
			                               : W / 1280.0f;

			if (intro_state == ST_INTRO_VID) {
				if (intro_frame >= 0)
					intro_quad(&intro_tex[intro_tex_cur], (float)vid_w, (float)vid_h, vscale, 1.0f, 1.0f, width,
					           height);
			} else if (intro_phase == INTRO_PH_BLACK) {
				/* fade to black of the frozen picture (video and logo both) */
				const float t = intro_frac(INTRO_PH_BLACK);
				const float m = 1.0f - t;
				if (intro_frozen_phase == INTRO_PH_XFADE) {
					if (intro_frame >= 0)
						intro_quad(&intro_tex[intro_tex_cur], (float)vid_w, (float)vid_h, vscale, m, 1.0f, width,
						           height);
					intro_quad(&intro_logo_tex, 1280.0f, 832.0f, ls, m, intro_frozen_t, width, height);
				} else { /* INTRO_PH_HOLD */
					intro_quad(&intro_logo_tex, 1280.0f, 832.0f, ls, m, 1.0f, width, height);
				}
			} else if (intro_phase == INTRO_PH_XFADE) {
				const float t = intro_frac(INTRO_PH_XFADE);
				if (intro_frame >= 0)
					intro_quad(&intro_tex[intro_tex_cur], (float)vid_w, (float)vid_h, vscale, 1.0f, 1.0f, width,
					           height);
				intro_quad(&intro_logo_tex, 1280.0f, 832.0f, ls, 1.0f, t, width, height);
			} else { /* INTRO_PH_HOLD */
				intro_quad(&intro_logo_tex, 1280.0f, 832.0f, ls, 1.0f, 1.0f, width, height);
			}

			xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);
			xsdk_present_end();
		}

		if (intro_done)
			break;
	}

	/* FIX 2 item 5: present one black frame and wait so the GPU is past every intro draw before freeing textures. */
	{
		uint32_t address = 0;
		if (NT_SUCCESS(xsdk_present_begin(&address, BEGIN_TIMEOUT_MS))) {
			xsdk_gpu_set_target(width, height);
			xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);
			xsdk_present_end();
		}
		xsdk_gpu_wait(xsdk_gpu_fence(), 1000);
	}

	/* FIX 1 item 8: unregister, free everything NOW. */
	const uint32_t reg = __atomic_exchange_n(&intro_audio_driver, 0, __ATOMIC_ACQ_REL);
	if (reg)
		XAudioUnregisterRenderDriverClient(reg);
	if (intro_aframes) {
		MmFreePhysicalMemory(0, intro_aframes);
		intro_aframes = NULL;
	}
	if (intro_audio_L) { free(intro_audio_L); intro_audio_L = NULL; }
	if (intro_audio_R) { free(intro_audio_R); intro_audio_R = NULL; }
	if (intro_audio) { free(intro_audio); intro_audio = NULL; }
	if (intro_scratch) { free(intro_scratch); intro_scratch = NULL; }
	for (int i = 0; i < 2; i++) {
		if (intro_tex_ok[i]) {
			xsdk_texture_free(&intro_tex[i]);
			intro_tex_ok[i] = 0;
		}
	}
	if (intro_logo_ok) {
		xsdk_texture_free(&intro_logo_tex);
		intro_logo_ok = 0;
	}
	for (int i = 0; i < INTRO_QUADS; i++) {
		if (intro_quads[i]) {
			xsdk_gpu_free(intro_quads[i]);
			intro_quads[i] = NULL;
		}
	}
	xsdk_log_write("intro: shown %u dropped %u skipped %d", intro_shown, intro_dropped, intro_skipped);
}

int main(void)
{
	log_file_off();
	xsdk_log_write("batrider360 version 0.44 (test 44): boot intro (XBOX LIVE + 360clusive), no xsdk logo; test 43: riders 2, 9, 11, 12, 13 bomb countdowns include their summons and lingering effects; test 42: rider 0's summoned orb countdown 25 frames shorter; test 41: summoned bombs last by the fragments used (partial gauge bombs shorter); test 40: summoned bombs counted (riders 0, 14, 16), TRAINING respawns keep the game's bombs; test 39: CONTROLS box steady, GAME SPEED right = faster, STATUS invincibility row; test 38: TRAINING rank %% = start value (X locks it), menus no longer jump; test 37: history columns, ROTATION labels, CHAIN DECAY cheat, website full width when rotated; test 36: HAYATE timer, bomb countdown by amount, history shots / small P / special extends, ALL ON removed, ADVANCE SPECIAL button guard; test 35: WEBSITE link boxes + frame, controls box, shmuplations English; test 34: WEBSITE (official site JA/EN + art gallery), bomb countdown, special ticks end at death, magnet fix, BASHI mk2 / HAYATE / TSUMUJI / B.HEART timers; test 33: BATTLE HISTORY rider counts from the chosen team, clears from the ending, EXTENDS / SPECIAL EXTENDS, GOB-ROBO + BAZZCOK boss timers, magnet diagnostic log; test 32: OTHER SETTINGS (LOW LATENCY, LANGUAGE, CONTINUES, STAFF ROLL, FPS COUNTER; no DEFAULT SETTINGS), RANKINGS ARCADE/CHASE!, SHOT FREQUENCY, MANUAL last, magnet fix (no RELEASE), shorter helps; test 31: CHEATS page (ALL CHEATS, INVINCIBLE, INFINITE LIVES/BOMBS moved from TRAINING, HITBOXES, AUTOBOMB, FIXED RANK); test 30: LOW LATENCY stays one frame behind once late (no repeat + skip); test 29: no START jump to the title while booting; the name entry's background stays still; test 28: START RUN and HITBOX helps as ibara360's; test 27b: SCREEN COLOR OUTLINE; test 26's fault handler and stall detector kept"); /* test 44 (user) */
	struct timespec boot_t0, t0;
	clock_gettime(CLOCK_MONOTONIC, &boot_t0);
	NTSTATUS st = xsdk_gpu_open();
	if (!NT_SUCCESS(st)) {
		xsdk_log_write("xsdk_gpu_open failed: 0x%08X", (unsigned)st);
		return 1;
	}
	// test 14: the zip read and unpacked on the loader's thread (in parallel with intro)
	romset_set_runner(boot_runner);
	HANDLE loader;
	const bool loader_up = NT_SUCCESS(xsdk_thread_create_on(&loader, WORKER_STACK, loader_main, NULL, LOG_THREAD));
	if (!loader_up)
		xsdk_log_write("roms: the loader's thread did not start (loading here)");
	if (!make_video())
		return 1;
	if (front_init()) {
		xsdk_log_write("front: the pictures did not unpack");
		return 1;
	}
	{
		const int grc = gadgets_init();
		if (grc < 0) {
			xsdk_log_write("gadgets: init failed (%d)", grc);
			gadgets_ok = false;
		} else {
			gadgets_ok = true;
		}
	}
	/* test 37 (user): log a layout that could not be made (gadget thread, layout_ready in gadgets_draw) */
	gadgets_set_log(__wrap_xsdk_log_write);

	// the display: xsdk_present_open, make_quads, VdQueryVideoMode (moved up from below)
	uint32_t width = 0, height = 0;
	st = xsdk_present_open(XSDK_DISPLAY_720P, BUFFERS, SWAP_INTERVAL, &width, &height);
	if (!NT_SUCCESS(st)) {
		xsdk_log_write("xsdk_present_open failed: 0x%08X", (unsigned)st);
		return 1;
	}
	xsdk_log_write("video: %ux%u", (unsigned)width, (unsigned)height);
	make_quads(width, height);
	// test 10: the console's display shape for ASPECT RATIO's AUTO (ibara360's VdQueryVideoMode)
	VIDEO_MODE vm;
	memset(&vm, 0, sizeof vm);
	VdQueryVideoMode(&vm);

	// Read SCREEN and ASPECT from host.txt before fe_init (FIX 1: 1024-byte buffer, aspect=)
	char buf[1024];
	int screen = SCREEN_YOKO;
	int aspect = 0; /* 0 AUTO */
	int n = plat_load("host.txt", buf, sizeof buf - 1);
	if (n > 0) {
		buf[n] = 0;
		char *p = strstr(buf, "screen=");
		if (p) {
			p += 7;
			screen = atoi(p);
			if (screen < SCREEN_YOKO || screen > SCREEN_TATE_B)
				screen = SCREEN_YOKO;
		}
		p = strstr(buf, "aspect=");
		if (p) {
			p += 7;
			aspect = atoi(p);
		}
	}
	int wide;
	if (aspect == 1)
		wide = 1;
	else if (aspect == 2)
		wide = 0;
	else
		wide = vm.is_widescreen ? 1 : 0; /* AUTO */
	xsdk_log_write("intro: screen %d aspect %s", screen, wide ? "16:9" : "4:3");

	// Initialize intro (blocking on main thread while loader thread reads/unpacks ROMs in parallel)
	if (intro_init(screen, wide) != 0) {
		xsdk_log_write("intro: init failed");
	} else {
		intro_play(width, height);
	}

	// Wait for loader thread
	if (loader_up) {
		NtWaitForSingleObjectEx(loader, 0, 0, NULL);
		NtClose(loader);
	} else {
		loader_main(NULL);
	}
	BrRoms roms = boot_roms;
	static uint8_t *progs[2];
	bool have_roms = boot_have_roms;
	xsdk_log_write("roms: %u ms (the logo up after %u ms)", (unsigned)boot_rom_ms, (unsigned)(us_since(&boot_t0) /
		1000));
	if (have_roms)
		ticker_start(roms.prg, width, height, vm.is_widescreen != 0);

	if (have_roms) {
		clock_gettime(CLOCK_MONOTONIC, &t0);
		if (br_init(&roms)) {
			xsdk_log_write("board: br_init failed (out of memory?)");
			return 1;
		}
		xsdk_log_write("board: graphics decoded in %u ms", (unsigned)(us_since(&t0) / 1000));
		for (int m = 0; m < 2 && have_roms; m++) {
			progs[m] = malloc(BR_PRG_SIZE);
			const int e = progs[m] ? progpatch_make(roms.prg, progs[m], m == FE_CHASE) : -3;
			if (e) {
				xsdk_log_write("programs: %s failed (%d: -1 CHASE!'s CRC, -2 boot site, -3 memory)",
					m == FE_CHASE ? "CHASE!" : "ORIGINAL", e);
				have_roms = false;
			}
		}
		if (have_roms) {
			xsdk_log_write("programs: ORIGINAL and CHASE! made (no ROM/RAM check)");
			// test 11: the menu sounds, played once by the board's sound side (the front end resets the board after);
			// test 14: from the file an earlier boot wrote
			menu_sounds();
			// The front end takes the board from here: its hooks in both programs, the saved MODE's program, the
			// DIPs per MODE (the N64's: free play, CHASE! 0xC6FC, ORIGINAL from GAME SETTINGS, DSWC 0xE0 = the
			// secret characters and modes on, Stage Edit off), the files beside the .xex.
			static const FePlatform plat = { plat_load, plat_save, fe_log, fe_quiesce, plat_slot, plat_replay };
			fe_display(vm.is_widescreen != 0);
			xsdk_log_write("display: the console says %s", vm.is_widescreen ? "16:9" : "4:3");
			if (fe_init(&plat, progs)) {
				xsdk_log_write("front end: fe_init failed (a hook site held other bytes, see above)");
				have_roms = false;
			} else {
				// test 8: the manual's table, the save states (all of them, into memory), the replays' heads
				if (!big_buffers()) {
					xsdk_log_write("test 8: out of memory for the states / replays / manual buffers");
					return 1;
				}
				man_open();
				web_open_file(); /* test 34 (user) */
				slots_read();
				replays_read();
			}
		}
	}
	ticker_stop();
	xsdk_log_write("boot: %u ms to the first frame", (unsigned)(us_since(&boot_t0) / 1000));
	if (!have_roms) {
		xsdk_log_write("roms: put MAME's batrider.zip (merged set, 0.2xx) beside batrider360.xex");
		error_screen(width, height);
		xsdk_present_close();
		xsdk_gpu_close();
		return 1;
	}
	sound_on = start_audio();
	/* test 26: log a fault and where the main loop stopped */
	fault_init();
	start_log_thread();
	br_set_split(1);
	br_set_clock(board_clock);
	if (!start_worker(&video, video_job, VIDEO_THREAD, "video", false) ||
		!start_worker(&sound, sound_job, SOUND_THREAD, "sound", true) ||
		!start_worker(&gadget, gadget_job, GADGET_THREAD, "gadget", true))
		return 1;

	uint32_t draw_us = 0, wait_us = 0, vwait = 0, swait = 0, gwait = 0;
	// test 2: the main loop's other parts (test 1c's stutter came from outside the timed ones); test 4: the front end
	// (board_step's StepStats since test 8)
	uint32_t pad_us = 0, pad_max = 0, log_us = 0, log_max = 0, loop_max = 0, loop_frame = 0;
	uint16_t last_bits = 0;
	int last_screen = -1, last_gadgets = -1, last_wide = -1, last_pic = -1;
	uint32_t gkick = 0, gskipped = 0;       // the gadget jobs handed over; frames that found the last one unfinished
	uint32_t gsame = 0;                     // test 5: frames with nothing new to draw (no job)
	static GadgetState glast;               // what the last job was handed (gjob may still be read by the gadget thread)
	int glast_screen = -1, glast_chase = -1, glast_on = -1, glast_orig = -1, glast_wide = -1, glast_coop = -1;
	unsigned glast_mask = 0;                // test 21: the GADGETS panels of the last job (FeOut.gad_mask)
	int glast_layout = -1;                  // test 37 (user): log the layout name once when it changes
	gcoop_credit = false;
	for (int k = 0; k < CANVAS_BUFFERS; k++)
		gjob_drawn[k] = -1;
	static FeOut shown;                     // what this frame shows: the front end's last frame (+ a replay's banner)
	/* test 23: LOW LATENCY - show job n's texture when it is ready in time (may tear), else n - 1 */
	uint64_t prev_present_tb = 0;
	uint32_t lowlag_late = 0, lowlag_total = 0;
	/* test 30: LOW LATENCY stays one frame behind once a frame was late (the n / n-1 flip-flop repeated a frame and
	 * then skipped one); it catches up only when the skipped picture equals a shown one, or after LL_CATCHUP early
	 * frames in a row (one skip at most every ~5 s) */
	bool ll_behind = false;
	uint32_t ll_streak = 0, ll_catchups = 0, ll_forced = 0;
	bool ll_same_prev = false;   // job n-1's picture input equalled job n-2's
	uint64_t loop_t = tb_read();
	enum { LL_CATCHUP = 300 };
	for (uint32_t frame = 0;; frame++) {
		/* test 26: loop checkpoints for the stall detector */
		dbg_frame = frame; dbg_at = AT_TOP;
		uint64_t t = tb_read();
		const uint32_t loop = tb_us(t - loop_t);
		if (frame > 1 && loop > loop_max) {
			loop_max = loop;
			loop_frame = frame;
		}
		loop_t = t;
		dbg_at = AT_PAD;
		INPUT_GAMEPAD g;
		pad_buttons(&g);
		// test 23: hold LT to hide the menu box (fe_frame's jobs drop it; the game picture shows under it)
		fe_hide_menu(g.left_trigger > 30);
		/* test 34 (user): website viewer axes (sticks summed past dead zone, y down; D-pad alone) */
		{
			const int dead = fe_stick_dead();
			int ax = stick_rescale((int)g.thumb_lx, dead) + stick_rescale((int)g.thumb_rx, dead);
			int ay = -(stick_rescale((int)g.thumb_ly, dead) + stick_rescale((int)g.thumb_ry, dead));
			unsigned dpad = 0;
			if (ax < -32767) ax = -32767; else if (ax > 32767) ax = 32767;
			if (ay < -32767) ay = -32767; else if (ay > 32767) ay = 32767;
			if (g.buttons & INPUT_GAMEPAD_DPAD_UP) dpad |= FE_UP;
			if (g.buttons & INPUT_GAMEPAD_DPAD_DOWN) dpad |= FE_DOWN;
			if (g.buttons & INPUT_GAMEPAD_DPAD_LEFT) dpad |= FE_LEFT;
			if (g.buttons & INPUT_GAMEPAD_DPAD_RIGHT) dpad |= FE_RIGHT;
			fe_web_axes(ax, ay, dpad);
		}
		const uint16_t bits = fe_bits(&g) | game_bits(&g);
		const FePad pad = { bits, (uint16_t)(bits & ~last_bits) };
		last_bits = bits;
		uint32_t us = tb_us(tb_read() - t);
		pad_us += us;
		if (us > pad_max)
			pad_max = us;

		// ---- the front end and the board's frame (test 8: a replay's 0..3 of them, from its recorded pads) ----
		const uint32_t n = frame + 1;
		// set n & 1 was last mixed by job n - 2, done before job n - 1 was handed over
		sjob_set = n & 1;
		sjob_n[sjob_set] = 0;
		sjob_se[sjob_set] = 0;
		const char *pb_over = NULL;
		bool pb_restart = false;
		fe_set_restart(playing ? 0 : stage_have, playing || state_slot < 0 ? 0 : state_gen);
		/* test 26: loop checkpoints for the stall detector */
		dbg_at = AT_BOARD;
		if (playing) {
			const int act = fe_playback_input(&pad);
			sjob_se[sjob_set] |= fe_menu_sounds_take();
			if (act == FE_PB_SLOWER && pb_speed > 0)
				pb_speed--;
			else if (act == FE_PB_FASTER && pb_speed < 3)
				pb_speed++;
			if (act == FE_PB_QUIT)
				pb_over = "REPLAY STOPPED";
			if (act == FE_PB_RESTART)
				pb_restart = true;
			/* test 37 (user): set web view height before input/update */
			web_set_view_h(web_view_h_for(&out, width, height));
			const int steps = fe_playback_paused() || pb_over || pb_restart ? 0 : pb_speed ? pb_speed : (int)(frame & 1);
			for (int k = 0; k < steps; k++) {
				FePad rp;
				if (!snap_pads_next(&pb, &rp)) {
					pb_over = "REPLAY OVER";
					break;
				}
				board_step(&rp);
			}
			shown = out;
			fe_playback_decorate(&shown, pb_speed_names[pb_speed], pb.frame, pb_frames);
		} else {
			/* test 37 (user): set web view height before input/update */
			web_set_view_h(web_view_h_for(&out, width, height));
			board_step(&pad);
			shown = out;
		}
		dbg_at = AT_AFTER_BOARD;
		{
			// test 6: the Music panel follows the sound side, which plays on while the 68000 is held
			char title[24];
			const int tune = br_music();
			br_music_title(tune, title, sizeof title);
			gadgets_music(&gstate, tune, title);
		}
		if (shown.screen != last_screen || shown.gadgets != last_gadgets || shown.wide != last_wide ||
			shown.picture != last_pic) {
			static const char *const pic_words[] = { "INTEGER", "FULL", "CUSTOM" };
			xsdk_log_write("screen: %s, %s, picture %s, gadgets %s", screen_names[shown.screen], shown.wide ? "16:9" :
				"4:3", pic_words[shown.picture], shown.gadgets ? "on" : "off");
			last_screen = shown.screen;
			last_gadgets = shown.gadgets;
			last_wide = shown.wide;
			last_pic = shown.picture;
		}

		// the workers' job n is this frame (job 0 never runs)
		/* test 26: loop checkpoint for the stall detector */
		dbg_at = AT_SOUND_HAND;
		hand_over(&sound, n, &swait);

		// ---- test 8: replays and states, between frames ----
		// A credit's replay starts from a state taken after the frame it began in (its pads from the next frame) and
		// ends 60 frames after it is over (it flickers out for a frame at a QUIT). States are taken and loaded once
		// this frame's sound is through the sound thread's YM2151 copy, which is part of them.
		bool rec_begin = false;
		if (!playing) {
			// test 13: a new credit (fe's credit_gen) or stage 1's RESTART STAGE, not one without a replay (rp_drop)
			rec_begin = out.in_credit && !recording && !out.rp_drop && (out.credit_gen != rec_gen || rec_again);
			if (recording && out.rp_drop) {
				recording = false;
				xsdk_log_write("replays: none for this credit (%s, %u frames dropped)", out.rp_why, (unsigned)rec.frames);
			}
			rec_gone = out.in_credit ? 0 : rec_gone + 1;
			if (recording && out.in_credit) {
				rec_mode = out.chase_credit ? FE_CHASE : out.special ? FE_REPLAY_SPECIAL : FE_ORIGINAL;
				if (gstate.stage_no > 0)
					rec_stage = (uint32_t)gstate.stage_no;
				rec_score = gstate.p[0].score;
				rec_red |= out.invalid != 0;
			}
			if (recording && rec_gone >= 60) {
				recording = false;
				xsdk_log_write("replays: the credit is over (%u frames%s)", (unsigned)rec.frames,
					rec.full ? ", cut short: the pad buffer was full" : "");
				if (rec.frames >= 600) {
					char l[3][32], tm[12];
					mmss(tm, sizeof tm, rec.frames);
					snprintf(l[0], sizeof l[0], "%s  STAGE %u",
						rec_mode == FE_CHASE ? "CHASE!" : rec_mode == FE_REPLAY_SPECIAL ? "ADVANCE SPECIAL" : "ORIGINAL",
						(unsigned)rec_stage);
					snprintf(l[1], sizeof l[1], "SCORE %u%s", (unsigned)rec_score, rec_red ? "*" : "");
					snprintf(l[2], sizeof l[2], "TIME %s%s", tm, rec.full ? " (CUT)" : "");
					fe_replay_prompt(l[0], l[1], l[2], rec_red);
				if (rec_red)
					xsdk_log_write("replays: SAVE REPLAY? with the score invalid");
				}
			}
		}
		// test 11: RESTART STAGE's stage start (taken with the replay's start, once the frame's sound is through)
		bool stage_take = false;
		if (!playing && !out.in_credit) {
			stage_seen = stage_have = 0;
			state_slot = -1;
		} else if (!playing) {
			const int st = br_rd8(STAGE_BYTE);
			if (st > 0 && st < 0x80 && st != stage_seen) {   // (0x80 on the select screens)
				stage_seen = st;
				stage_take = true;
			}
		}
		if (rec_begin || pb_over || pb_restart || out.req || stage_take) {
			/* test 26: loop checkpoints for the stall detector */
			dbg_at = AT_SNAP_WAIT;
			timed_wait(&sound.done, n, &swait);
			dbg_at = AT_SNAP;
			if (pb_restart) {
				replay_restart();
			} else if (pb_over) {
				replay_end(pb_over);
			} else if (rec_begin) {
				rec_start_n = snap_save(rec_start, sizeof rec_start, 1);
				rec.n = rec.frames = 0;
				rec.full = 0;
				rec_stage = 0;
				rec_red = false;
				rec_gen = out.credit_gen;
				rec_again = false;
				recording = rec_start_n != 0;
				xsdk_log_write("replays: recording the credit (start state %u bytes)", (unsigned)rec_start_n);
			}
			if (stage_take) {
				stage_raw_n = snap_save(stage_raw, SNAP_RAW_MAX, 0);
				stage_have = stage_raw_n ? stage_seen : 0;
				xsdk_log_write("restart stage: stage %d start kept (%u bytes)", stage_seen, (unsigned)stage_raw_n);
			}
			if (out.req == FE_REQ_EXIT)
				break;                       // test 14: the title's EXIT (the BACK + START hold is gone)
			dbg_at = AT_REQUEST;
			do_request(out.req, out.req_arg);
			out.req = FE_REQ_NONE;
		}

		/* test 26: loop checkpoint for the stall detector */
		dbg_at = AT_VIDEO_WAIT;
		timed_wait(&video.done, n - 1, &vwait);
		/* test 30: job n's picture input equals job n-1's (vjob / fjob still hold job n-1's) */
		bool ll_same = false;
		if (shown.low_lag) {
			FeVideoJob a = fjob, b = shown.job;
			a.fps_on = b.fps_on = 0;
			a.fps_shown = b.fps_shown = 0;
			a.fps_emu = b.fps_emu = 0;
			ll_same = memcmp(&vjob, shown.vsrc, sizeof vjob) == 0 && memcmp(&a, &b, sizeof a) == 0;
		}
		memcpy(&vjob, shown.vsrc, sizeof vjob);
		fjob = shown.job;
		/* test 32 (user): FPS COUNTER (shown / emulated, last whole second) */
		{
			const uint64_t now = tb_read();
			XsdkPresentStats ps;
			xsdk_present_stats(&ps);
			if (!fps_ready) {
				fps_t0 = now;
				fps_emu_cnt = 0;
				fps_flips0 = ps.flips;
				fps_ready = 1;
			} else if (tb_us(now - fps_t0) >= 1000000) {
				fps_shown_n = ps.flips - fps_flips0;
				fps_emu_n = fps_emu_cnt;
				fps_emu_cnt = 0;
				fps_flips0 = ps.flips;
				fps_t0 = now;
			}
		}
		fjob.fps_on = shown.fps_counter;
		fjob.fps_shown = fps_shown_n;
		fjob.fps_emu = fps_emu_n;
		// job n - 1's texture is done (its done count was just waited for): drawn while job n is made
		hand_over(&video, n, &vwait);
		/* test 23: LOW LATENCY - wait for job n only until ~2 ms before the next vblank */
		int show_tex_n = (int)((n - 1) % TEXTURES);
		if (shown.low_lag) {
			/* test 26: loop checkpoint for the stall detector */
			dbg_at = AT_LOWLAG;
			// test 24: 14.0 ms (was 14.7) leaves the draw and the GPU ~2.7 ms before the vblank; the spin runs at low
			// SMT priority and yields every ~1 ms, as wait_for
			const uint64_t deadline_tb = prev_present_tb ? prev_present_tb + tb_from_us(14000) : 0;
			bool ready = (int32_t)(__atomic_load_n(&video.done, __ATOMIC_ACQUIRE) - n) >= 0;
			if (!ready && deadline_tb) {
				uint64_t last = tb_read();
				__asm__ volatile("or 1,1,1");
				while (tb_read() < deadline_tb) {
					if ((int32_t)(__atomic_load_n(&video.done, __ATOMIC_ACQUIRE) - n) >= 0) { ready = true; break; }
					if (tb_read() - last >= YIELD_TICKS) {
						NtYieldExecution();
						__asm__ volatile("or 1,1,1");
						last = tb_read();
					}
				}
				__asm__ volatile("or 2,2,2");
			}
			if (!ready)
				ready = __atomic_load_n(&video.done, __ATOMIC_ACQUIRE) >= n;
			lowlag_total++;
			if (!ready)
				lowlag_late++;
			if (!ll_behind) {
				if (ready) {
					show_tex_n = (int)(n % TEXTURES);
				} else {
					ll_behind = true;     // stay on n - 1 from now on (no repeat-then-skip)
					ll_streak = 0;
				}
			} else {
				ll_streak = ready ? ll_streak + 1 : 0;
				// last frame showed n - 2; showing n skips n - 1: unseen only if n - 1 == n - 2 or n - 1 == n
				if (ready && (ll_same_prev || ll_same || ll_streak >= LL_CATCHUP)) {
					if (!ll_same_prev && !ll_same)
						ll_forced++;
					ll_catchups++;
					ll_behind = false;
					show_tex_n = (int)(n % TEXTURES);
				}
			}
		} else {
			ll_behind = false;
		}
		ll_same_prev = ll_same;
		// the gadget thread's last job finished: the next one (otherwise it goes on and this frame's numbers wait).
		// Test 5: only when the canvas would change: other numbers, screen shape, CHASE! panels, GADGETS on / off,
		// or P1's full shot charge (its bar flashes every drawn frame).
		// Test 37 (user): layout can also change with wide (16:9/4:3) and co-op (P2 joined an ORIGINAL credit).
		/* test 26: loop checkpoint for the stall detector */
		dbg_at = AT_GADGET;
		const uint32_t gdone = __atomic_load_n(&gadget.done, __ATOMIC_ACQUIRE);
		const int gon = gadgets_ok && shown.gadgets != 0, gshape = shown.screen != SCREEN_YOKO;
		const int gwide = shown.wide != 0;
		/* co-op: P2 active in an ORIGINAL credit latches on until the credit ends; CHASE! never co-op.
		 * gadgets.c marks a player active as bit 15 of its struct (P1 0x204062, P2 0x2041D4): gstate.p[1].active. */
		if (!shown.in_credit)
			gcoop_credit = false;
		if (shown.original && !shown.chase_credit && gstate.p[1].active)
			gcoop_credit = true;
		const int gcoop = gcoop_credit && shown.original && !shown.chase_credit ? 1 : 0;
		const int glayout = gadgets_layout(gshape, gwide, shown.original != 0, gcoop);
		if (gon && glayout != glast_layout) {
			static const char *const glayout_names[GAD_LAYOUTS] = {
				"16:9 CHASE!", "TATE", "16:9 ORIGINAL", "4:3 CHASE!", "4:3 ORIGINAL", "16:9 CO-OP", "4:3 CO-OP"
			};
			xsdk_log_write("gadgets: layout %s", glayout_names[glayout]);
			glast_layout = glayout;
		}
		const bool gchanged = gon != glast_on || (gon && (gshape != (glast_screen != SCREEN_YOKO) ||
			shown.chase_credit != glast_chase || shown.original != glast_orig || gwide != glast_wide ||
			gcoop != glast_coop || shown.gad_mask != glast_mask ||
			gstate.p[0].shot_charge == 0x48 || memcmp(&gstate, &glast, sizeof gstate)));
		if (!gchanged) {
			gsame++;
		} else if (gdone == gkick) {
			gjob = glast = gstate;
			gjob_screen = glast_screen = shown.screen;
			gjob_chase = glast_chase = shown.chase_credit;
			gjob_orig = glast_orig = shown.original;
			gjob_wide = glast_wide = gwide;
			gjob_coop = glast_coop = gcoop;
			gjob_mask = glast_mask = shown.gad_mask;
			glast_on = gon;
			gjob_on = gon != 0;
			gkick++;
			hand_over(&gadget, gkick, &gwait);
		} else {
			gskipped++;
		}

		/* test 23: tearing (LOW LATENCY) paces like vsync but resolves into the buffer on screen */
		xsdk_present_set_tear(shown.low_lag != 0);
		t = tb_read();
		uint32_t address;
		/* test 26: loop checkpoint for the stall detector */
		dbg_at = AT_PRESENT;
		st = xsdk_present_begin(&address, BEGIN_TIMEOUT_MS);
		if (!NT_SUCCESS(st)) {
			xsdk_log_write("xsdk_present_begin failed: 0x%08X", (unsigned)st);
			break;
		}
		prev_present_tb = tb_read();
		wait_us += tb_us(prev_present_tb - t);
		t = tb_read();
		if (n > 1) {
			XsdkTexture *tx = &tex[show_tex_n];
			xsdk_gpu_invalidate(tx->address, tx->size_bytes);
			// the newest finished canvas, if it was drawn for a canvas of the same shape as the screen now (a SCREEN
			// change between YOKO and TATE shows the game at once and its gadgets a job later; none while GADGETS is off)
			XsdkTexture *cv = NULL;
			const int gs = gdone ? gjob_drawn[gdone % CANVAS_BUFFERS] : -1;
			if (shown.gadgets && gs >= 0 && (gs != SCREEN_YOKO) == (shown.screen != SCREEN_YOKO)) {
				cv = &ctex[gs != SCREEN_YOKO][gdone % CANVAS_BUFFERS];
				xsdk_gpu_invalidate(cv->address, cv->size_bytes);
			}
			// test 8: the manual's pages the front end shows (the log thread loads them; the last ones meanwhile)
			const XsdkTexture *page = NULL;
			if (shown.manual) {
				const uint32_t tate = shown.screen != SCREEN_YOKO;
				const uint32_t first = (uint32_t)(tate ? shown.man_page : shown.man_page & ~1);
				__atomic_store_n(&man_want, (uint32_t)shown.man_lang << 16 | tate << 15 | first, __ATOMIC_RELEASE);
				const uint32_t d = __atomic_load_n(&man_done, __ATOMIC_ACQUIRE);
				if (d != MAN_NONE && (d >> 15 & 1) == tate) {
					page = &mtex[tate][d >> 30 & 1];
					xsdk_gpu_invalidate(page->address, page->size_bytes);
				}
			}
			/* test 34 (user): website viewer wanted tiles */
			if (shown.web && web_tex_ok && web_ok()) {
				int wi = 0;
				for (int si = 0; si < WEB_TEX_N; si++) {
					uint32_t age = __atomic_load_n(&web_slot_age[si], __ATOMIC_SEQ_CST);
					if (age < 0xFFFFFFFFu)
						__atomic_store_n(&web_slot_age[si], age + 1, __ATOMIC_SEQ_CST);
				}
				spin_lock(&web_want_lock);
				web_want_n = 0;
				for (int ti = 0; ti < shown.webv.ntile && wi < WEB_WANT_N; ti++, wi++) {
					web_want_off[wi] = shown.webv.tile[ti].off;
					web_want_len[wi] = shown.webv.tile[ti].len;
					web_want_n = wi + 1;
				}
				for (int pi = 0; pi < shown.webv.npre && wi < WEB_WANT_N; pi++, wi++) {
					web_want_off[wi] = shown.webv.pre[pi].off;
					web_want_len[wi] = shown.webv.pre[pi].len;
					web_want_n = wi + 1;
				}
				spin_unlock(&web_want_lock);
			} else if (web_want_n) {
				spin_lock(&web_want_lock);
				web_want_n = 0;
				spin_unlock(&web_want_lock);
			}
			/* test 26: loop checkpoint for the stall detector */
			dbg_at = AT_DRAW;
			draw(&shown, cv, show_tex_n, page, address, width, height);
		} else {
			xsdk_gpu_set_target(width, height);
			xsdk_gpu_resolve(address, width, height, CLEAR_ARGB);
		}
		xsdk_present_end();
		draw_us += tb_us(tb_read() - t);

		/* test 26: loop checkpoint for the stall detector */
		dbg_at = AT_STATS;
		if ((frame + 1) % STATS_EVERY == 0) {
			t = tb_read();
			BrProfile pr;
			br_profile_take(&pr);
			xsdk_log_write("frame %u: board %u us avg (max %u; 68000 %u, Z80 %u, OKI+YM timers %u), %u frames over 16 ms; "
				"video thread %u us (max %u), sound thread %u us (max %u), gadget thread %u us (max %u), waits for them "
				"%u / %u / %u us; draw %u us, present wait %u us; sound queue %u, underruns %u, overruns %u; low latency: %u of %u frames late, %s, %u catch-ups (%u forced)",
				(unsigned)(frame + 1), (unsigned)(ss.emu_us / STATS_EVERY), (unsigned)ss.emu_max,
				(unsigned)(tb_us(pr.m68k) / STATS_EVERY), (unsigned)(tb_us(pr.z80) / STATS_EVERY),
				(unsigned)(tb_us(pr.sound) / STATS_EVERY), (unsigned)ss.slow,
				(unsigned)(video.us / STATS_EVERY), (unsigned)video.max_us, (unsigned)(sound.us / STATS_EVERY),
				(unsigned)sound.max_us, (unsigned)(gadget.us / STATS_EVERY), (unsigned)gadget.max_us,
				(unsigned)(vwait / STATS_EVERY), (unsigned)(swait / STATS_EVERY), (unsigned)(gwait / STATS_EVERY),
				(unsigned)(draw_us / STATS_EVERY), (unsigned)(wait_us / STATS_EVERY),
				(unsigned)(ring_w - ring_r), (unsigned)underruns, (unsigned)overruns,
				(unsigned)lowlag_late, (unsigned)lowlag_total, ll_behind ? "behind" : "on time", (unsigned)ll_catchups, (unsigned)ll_forced);
			XsdkPresentStats ps;
			xsdk_present_stats(&ps);
			xsdk_log_write("present: %u vblanks, %u flips, %u repeated (no frame ready), %u late flips, longest begin "
				"wait %u us", (unsigned)ps.vblanks, (unsigned)ps.flips, (unsigned)ps.missed, (unsigned)ps.late,
				(unsigned)ps.longest_wait_us);
			xsdk_log_write("main loop: longest frame %u us at frame %u; pad reads %u us avg (max %u); front end %u us "
				"avg (max %u); the last stats lines took %u us (into the ring; max %u); the log thread's longest file "
				"write %u us; sound queue refilled %u times; files written %u, failed %u, dropped %u; gadget frames late %u, unchanged %u; %s%s%s",
				(unsigned)loop_max, (unsigned)loop_frame, (unsigned)(pad_us / STATS_EVERY), (unsigned)pad_max,
				(unsigned)(ss.fe_us / STATS_EVERY), (unsigned)ss.fe_max, (unsigned)log_us, (unsigned)log_max,
				(unsigned)log_write_max, (unsigned)reprimes, (unsigned)saves_written, (unsigned)saves_failed,
				(unsigned)saves_dropped, (unsigned)gskipped, (unsigned)gsame, out.in_credit ? (out.chase_credit ? "CHASE! credit" : "ORIGINAL credit") :
				"no credit", out.paused ? ", paused" : "", out.host_menu ? ", host menu" : "");
			if (playing || recording)
				xsdk_log_write("replays: %s, frame %u", playing ? "playing" : "recording", (unsigned)(playing ? pb.frame : rec.frames));
			log_write_max = 0;
			memset(&ss, 0, sizeof ss);
			draw_us = wait_us = vwait = swait = gwait = 0;
			lowlag_late = lowlag_total = 0;
			ll_catchups = ll_forced = 0;
			pad_us = pad_max = loop_max = gskipped = gsame = 0;
			video.us = video.max_us = sound.us = sound.max_us = gadget.us = gadget.max_us = 0;
			us = tb_us(tb_read() - t);
			log_us = us;
			log_max = us;
		}
	}
	xsdk_log_write("exit: the title's EXIT");
	// the workers finish their last jobs before the sound and the GPU go away
	wait_for(&sound.done, sound.kick);
	wait_for(&video.done, video.kick);
	wait_for(&gadget.done, gadget.kick);
	if (sound_on)
		stop_audio();
	xsdk_present_close();
	xsdk_gpu_close();
	stop_log_thread();
	xsdk_log_write("exit: status 0");
	return 0;
}
