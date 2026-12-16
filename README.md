# batrider360

**Armed Police Batrider** (Raizing / 8ing, 1998) on the Xbox 360, with the **CHASE!** romhack, a training mode,
cheats, save states, replays, info panels beside the game, the 1998 official website, and the full instruction
manual in English and Japanese.

**This project was made with the help of AI (Anthropic's Claude Opus 5.5).**

**Every feature was tested on a real Xbox 360 (RGH / JTAG). The game can be played from start to finish, and every
mode and option works.**

**Version 0.43** (November 2026)

**New to the menus?** Press START on the opening screens to reach the title menu. Choose PLAY and press A to start.
Press BACK during a game to open the pause menu. If the CONTINUE? screen appears, press START before the countdown
reaches zero to keep playing.

**No game files are included.** You need MAME's `batrider.zip` from your own board. See [How to install](#how-to-install).

## Screenshots

All taken on a real Xbox 360.

<p>
  <img src="docs/screenshots/title_menu.jpg" width="49%" alt="The title menu with the GADGETS beside it">
  <img src="docs/screenshots/cheats.jpg" width="49%" alt="CHEATS page">
</p>
<p>
  <img src="docs/screenshots/chase_phase.jpg" width="49%" alt="CHASE!: a boss phase with the GADGETS">
  <img src="docs/screenshots/chase_boss.jpg" width="49%" alt="CHASE!: boss timer, chain and rank in the GADGETS">
</p>
<p>
  <img src="docs/screenshots/chase_bullets.jpg" width="49%" alt="CHASE! at x8">
  <img src="docs/screenshots/gadgets_boss.jpg" width="49%" alt="A secret boss with the GADGETS">
</p>
<p>
  <img src="docs/screenshots/website.jpg" width="49%" alt="THE OFFICIAL WEBSITE: the 1998 8ing site">
  <img src="docs/screenshots/website_page.jpg" width="49%" alt="THE OFFICIAL WEBSITE in English">
</p>
<p>
  <img src="docs/screenshots/screen_settings.jpg" width="49%" alt="GENERAL SCREEN settings">
  <img src="docs/screenshots/manual.jpg" width="49%" alt="The manual on screen">
</p>

## The story

**2019 AD.**

Zenovia is a man-made island 2 kilometres south of Manhattan.

It was built 15 years ago as a desperate measure by a government worried about rising crime in overcrowded Manhattan.
Gigantec Cybertron (GC), a fast-growing company at the time, built a huge facility there, and people who had given up
on Manhattan moved to the island one after another. It was the start of the "New New York" boom. But as time went on,
disputes over the island's location and ownership came to the surface, and instead of falling as everyone had hoped,
crime began to rise.

All the while, the island itself kept growing, one new section after another, and it was only a matter of time before
it turned into a slum. A few years later it had grown into a twisted, nightmarish sprawl of strange, ever-changing
structures, with the GC tower looming at its centre.

The island became a lawless zone, overrun by every kind of crime, where thugs with cybernetic implants roamed free.
And the trouble didn't stay there: the "old" New York City was also seeing more violent crime than ever before.

Fed up, the government made secret deals with captured criminals: serve the police, and earn your freedom. They were
organised as a unit outside the official police force and named the "Zero Cops", the cops who aren't supposed to
exist, and sent in against violent crime and illegal operations.

Every Zero Cop is controlled by a tiny chip implanted in the temple. Once they have done enough, they are set free.
Disobey an order, and the chip brings pain, or a swift death.

Their new mission: invade Zenovia in teams of three. The GC Corporation has taken full control of the island, and it
must answer for its cybernetic surgery experiments and for testing its new weapons on criminals.

## CHASE!

This release includes the **CHASE!** romhack by Coin-Op Game Studio. It adds a chain-based scoring system, medals that
are pulled towards your ship, a Chase Break button that trades your multiplier for a screen full of medals, and changes
to rank and extra lives for a faster game. How to play it is explained [below](#playing-chase).

## Features

### Modes
- **ORIGINAL**: the original arcade game (Version B).
- **CHASE!**: the romhack described above.
- **ADVANCE SPECIAL**: jump straight into the arcade's harder ADVANCE course, with all nine secret bosses unlocked from
  the start, whichever ship you pick.
- **TRAINING**: practise any stage or boss with your own settings (see below).

### Picture and GADGETS
- **GADGETS**: info panels beside the game in the style of M2's console ports, based on Baffo's Batrider MAME artwork.
  There are 16:9 and 4:3 layouts for ORIGINAL and CHASE!, and two-player layouts that appear when a second player joins
  an ORIGINAL game.
- The GADGETS show boss timers (including GOB-ROBO, BAZZCOK, HAYATE and an estimate for DEVIATE's last phase), a bomb
  timer for every rider's bomb (including summons and effects that linger, based on how much of the gauge was used),
  and a STATUS box (course, bullets on screen, next extra life, special extra life, how long you stay invincible after
  losing a life).
- **Vertical screen (TATE) support, picture filters and colour presets.**
- **LOW LATENCY** (in OPTIONS): up to two frames less input lag, at the cost of some screen tearing. Stays smooth when
  the game slows down.

### TRAINING
- Choose your team, players and course, including custom teams and every ship and type.
- Set lives, bombs, shot and option power, show hitboxes (OFF, PLAYER or ALL), and use the arcade's secret commands.
- Set the starting rank (X locks it), the game speed, and keep the game's own bombs when you respawn.

### CHEATS
- Invincibility, infinite lives and bombs, hitboxes, auto-bomb, fixed rank, fewer bullets, bullet speed, item fall
  speed, item magnet, medal penalty, CHASE! chain decay and hitbox size. They work in TRAINING too.
- A game with cheats on saves no save states, replays, scores or history.

### BATTLE HISTORY
- Statistics for ARCADE and CHASE!: games played, riders chosen, clears, extra lives, bombs, shots, items and (in
  CHASE!) kills at x8, saved next to the game.

### THE OFFICIAL WEBSITE
- The 1998 8ing / Raizing Batrider website, which you can browse like a real website from the title menu: follow links
  with the D-pad and A, go back with B, and switch between Japanese and English with X on the translated pages. It also
  has a gallery of the site's art. Works in TATE too.

### OTHER SETTINGS
- Continues, staff roll, frame rate counter, language, and resetting the rankings or the history.

### Save states and replays
- **Save states**: 10 slots per game, each with a picture preview. Saved next to the game.
- **Replays**: after entering your name at the end of a game, you can save a replay and watch it from REPLAY DATA.
  LB / RB change the speed and START pauses. Up to 30 replays can be saved.

### Manual
- The full instruction booklet is included as PDFs (English and Japanese), and can also be read on screen from
  OPTIONS > MANUAL, the title menu or the pause menu.

## Controls

| Button | What it does |
| --- | --- |
| Left stick / D-pad | Move your ship. In menus: move the cursor. |
| **A** | SHOT (hold to fire). In menus: select. |
| **B** | BOMB. In menus: go back. |
| **X** | SPECIAL: changes the option formation of the Battle Garegga guest riders. In CHASE!: the Chase Break. |
| **RT** | AUTO SHOT (fires while held). |
| **BACK** | Pause menu during a game. During a replay: pause. |
| **START** | On the opening screens: go to the title. During play: the arcade's own START button (for its secret commands). |
| **LB / RB** | During a replay: slower / faster. In the manual: previous / next page. |

You can change any of these in **OPTIONS > CONTROLS**. The menus always use A, B, X, START and BACK.

## Playing CHASE!

- **Chain**: every kill adds to your chain. Every 16 kills raise the multiplier by one step, up to x8.
- **Chain timer**: each kill refills it, to 1.5 seconds if you're in the top half of the screen, or 1 second in the
  bottom half. When it runs out, you drop two multiplier steps (or the chain breaks if you're at x1).
- **Losing a life** halves your multiplier and the medal value, and stops the timer for three seconds.
- **Medals** near your ship are pulled in. Hold SHOT to pull in all of them. Missing a medal worth 1,000 or more breaks
  your chain.
- **Chase Break**: at x4 or higher, press SPECIAL. Bullets and small enemies turn into medals, and your multiplier is
  locked at x1 for five seconds.
- **Extra lives**: every 1,000,000 points brings back a lost rider, up to five lives.
- **Rank** starts at 50% and stays between 50% and 75%.

## How to install

What you need:
- An Xbox 360 that can run homebrew (RGH / JTAG, started from a dashboard such as Aurora).
- MAME's `batrider.zip`. Inside that zip, add a folder named `batriderj`, and put the contents of `batriderj.zip`
  inside that folder. **Not included here.**

Use your **unpatched** game files. CHASE! is already built into `batrider360.xex` and is added when the game starts.
Don't use the CHASE! patch files on the Xbox 360 version: they are only for MAME on a PC (see [MAME (PC)](#mame-pc)),
and patched files fail the game's file check (the screen stays dark red).

Steps:
1. Copy `batrider360.xex`, `batrider360_manual.bin`, `batrider360_web.bin` (THE OFFICIAL WEBSITE) and `batrider.zip`
   into the same folder, on the console's hard drive or a FAT32 USB drive, for example `Hdd1:\Games\batrider360\`.
2. Start `batrider360.xex` from your dashboard.
3. The first time, NOW LOADING appears while the game files are read, and a menu sounds file is created in the same
   folder. If the screen stays dark red, your `batrider.zip` was not found or isn't the right version.

Settings, rankings, save states, replays and the log are all saved in the same folder as `batrider360.xex`.

## MAME (PC)

The `mame` folder in the download lets you play both games in MAME on a PC, with the same GADGETS.
- `artwork/batriderj/`: the GADGETS for MAME, one layout for both games.
- `batrider_chase.bat` and `batrider_original.bat`: double-click to start either game.
- `chase_xdelta/` (PC only, the Xbox 360 doesn't need it): CHASE! as patch files. No game files are included. Copy
  your `batrider.zip` next to `make_batriderj.bat` and run it (it needs `xdelta3.exe`), then move the new
  `out\batriderj.zip` into `mame\roms\`.

`mame\README_MAME.txt` in the download has the details.

## Credits

- Armed Police Batrider (c) 1998 RAIZING / 8ing.
- CHASE! and its front end: Coin-Op Game Studio's Batrider CHASE! kit.
- GADGETS: Baffo's Batrider MAME layout v0.4 (design baf, Lua Olifante & DUBS, rank start bar Miquel).
- THE OFFICIAL WEBSITE: [https://www.8ing.co.jp/museum/prd/batrider/](https://www.8ing.co.jp/museum/prd/batrider/),
  (c) 1998 EIGHTING / RAIZING. English translations of its story, characters, stages and poll pages:
  [shmuplations.com](https://shmuplations.com/) and
  [eightingraizing.fandom.com](https://eightingraizing.fandom.com/wiki/Eighting-Raizing_Wiki), with corrections; the
  timeline translation is also from shmuplations (NTSC-J, shmupforums).
- Third-party code (Musashi, superzazu's z80, ymfm, zlib) is in `third_party/` with its licences.

This is a non-commercial fan project. No game files are included.

How to build it, for developers: see [TECHNICAL.md](TECHNICAL.md).
