/* batrider360 test 31: game-object cheats (B1-B6). Board access through board.h only. */
#ifndef BR_CHEATFX_H
#define BR_CHEATFX_H

#include <stdint.h>

typedef struct {
	int fewer;       /* 0 off, 1 on: half of enemy bullet groups */
	int bullet_pct;  /* 100 off: enemy bullet speed percent (50..150 step 10) */
	int fall_pct;    /* 100 off: falling item speed percent (50..150 step 10) */
	int magnet;      /* 0 off, 1 on (test 32: RELEASE removed) */
	int range;       /* 0 close, 1 full (not a cheat alone) */
	int penalty;     /* 0 default, 5 = 5 down, 3 = 3 down */
	int hitbox_pct;  /* 100 off: player hitbox size percent (25..300 step 25) */
	int chain_decay; /* test 37 (user): 0 off, 1 slow, 2 fast (CHASE! chain timer speed) */
} CheatFx;

void cheatfx_reset(void);
/* test 37 (user): chase=1 when a CHASE! credit is in play */
void cheatfx_after_frame(const CheatFx *c, int chase);
/* B5: medal penalty hook helper. Returns 1 if it handled the miss (wrote MEDAL and
 * logged), 0 to run the original clr.b. penalty is 0/3/5. */
int cheatfx_medal_miss(int penalty);
/* B6: scale a player hitbox half-size word read from collision. */
uint16_t cheatfx_scale_hw(uint16_t hw, int pct);
void cheatfx_set_log(void (*fn)(const char *, ...));
/* round 3b (test 32 part A): debug - did do_magnet pull an item this frame? (cleared per frame by the caller) */
int cheatfx_magnet_pulled(void);
/* round 3b: per-slot pull flag for the current frame (valid after cheatfx_after_frame when magnet on) */
int cheatfx_magnet_pulled_slot(int i);

#endif
