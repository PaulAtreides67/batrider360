ARMED POLICE BATRIDER + CHASE! for the Xbox 360 — batrider360 version @VERSION@
==========================================================================

The arcade game Armed Police Batrider (Raizing / 8ing, 1998), its board emulated on the Xbox 360, together with
CHASE! — the scoring mode and the whole front end of the Coin-Op Game Studio N64 version — and the GADGETS side
panels after Baffo's Batrider MAME layout (v0.4).

The full instructions are in the manuals beside this file:
  batrider360_manual_en.pdf   (English)
  batrider360_manual_ja.pdf   (Japanese)
and on the screen: OPTIONS > MANUAL, from the title's menu or the pause menu (it reads batrider360_manual.bin, which
must stay beside the .xex).
THE OFFICIAL WEBSITE (the 1998 8ing / Raizing Batrider site, on the title menu) reads batrider360_web.bin, which
must stay beside the .xex too.


WHAT YOU NEED
-------------
- An Xbox 360 that runs unsigned .xex files (RGH / JTAG, started from a dashboard such as Aurora).
- MAME's batrider.zip (the merged set, MAME 0.2xx), from your own board. It is NOT included.
- Use your UNPATCHED ROM set. CHASE! is built into batrider360.xex and is applied when the game loads. Do not use
  the CHASE! xdelta patches (mame\chase_xdelta) for the 360: they are only for MAME on a PC, and a patched ROM fails
  the 360's CRC check (the screen stays dark red).


INSTALL
-------
1. Copy this folder to the console's HDD or a USB stick (FAT32), e.g. Hdd1:\Games\batrider360\.
2. Put batrider.zip in the same folder as batrider360.xex (batriderj.zip, or roms\batrider.zip, also work).
3. Start batrider360.xex from your dashboard. The first start shows NOW LOADING while the ROM set is read. If the
   screen stays dark red, the ROM set was not found or did not pass the CRC check.

Settings, rankings, save states, replays and the log (batrider360_*.txt / .bin, batrider360.log) are written beside
the .xex.


QUICK CONTROLS (the manual has the rest)
----------------------------------------
  A  SHOT        B  BOMB        X  SPECIAL (formation; in CHASE! also the Chase Break)
  RT             AUTO SHOT      (OPTIONS > CONTROLS changes which button does what)
  BACK           the pause menu (START stays the game's own: its START commands work in play)
  Title menu     PLAY, TRAINING, LOAD STATE, REPLAY DATA, BATTLE HISTORY, WEBSITE, OPTIONS, EXIT
  Replays        after a run: SAVE REPLAY? -> REPLAY DATA (LB / RB speed, START pause)


MAME (PC)
---------
The mame folder plays both games in MAME on a PC with the same GADGETS: CHASE! and the original game. No ROM data
is included: CHASE! comes as xdelta patches (mame\chase_xdelta) that build its program ROMs from your own
batrider.zip. See mame\README_MAME.txt.


CREDITS
-------
Armed Police Batrider (c) Raizing / 8ing 1998. CHASE! and the N64 front end: Coin-Op Game Studio's
Batrider CHASE! kit. GADGETS: Baffo's Batrider MAME layout v0.4 (design baf, Lua Olifante & DUBS, rank start
bar Miquel), ported to the 360 with new CHASE! panels.
THE OFFICIAL WEBSITE: the Batrider web page (c) 1998 EIGHTING / RAIZING; English translations from shmuplations.com
(with corrections), the timeline translation also from shmuplations (NTSC-J, shmupforums).
Built with xsdk; the board uses Musashi (68000), superzazu's z80, ymfm (YM2151) and zlib — their licences are in
the licences folder.

This is a fan project. No ROM data is included: you need your own MAME batrider.zip.
