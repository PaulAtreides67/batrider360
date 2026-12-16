# Technical notes

For players, everything you need is in the [README](README.md).

batrider360 runs the arcade board under emulation inside an xsdk `.xex` (retail-kernel homebrew, no XDK).
The ROM set must be MAME's merged `batrider.zip` (with `batriderj` inside); the game checks every file's CRC, and a
failed check shows a dark red screen. CHASE! is applied in memory as a 68000 patch when the ROMs load.

## Building

- The `.xex`: `xsdk/build.sh` (xsdk toolchain image `xsdk-base:1` with the `xsdk-gcc` volume; the command is at the top
  of the script).
- The PC harness (headless board, scripted inputs, frame and RAM dumps): `pc/build.sh` in the `br-tools:1` image
  (`docker/Dockerfile`).
- Generated headers: `build/gen/chase_patch.h` (CHASE!'s 68000 patch), `front_assets.h` (`tools/mkfront.py`),
  `gadgets_art.h` (`tools/mkgadgets.py`); Musashi's opcode tables are made by `build.sh`.
- The manual: `tools/manual/build.py` (PDFs), then `tools/mkmanual.py` (`batrider360_manual.bin`).
- THE OFFICIAL WEBSITE: `tools/web/mkweb.py` (`batrider360_web.bin`, from a local mirror of the 1998 site).
- The release folder and zip: `sh tools/mkrelease.sh <version>`.

## Third-party code

Musashi (68000), superzazu's z80, ymfm (YM2151) and zlib, in `third_party/` with their licences.
