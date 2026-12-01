# Diablo GBA 0.9.7.8 — 2026-11-30

This update supersedes the private Map Performance diagnostic build on main.
Display V 0.9.7.8 in Standard and EZ4 builds.

## Changes

- Retain the original fast center and corner map drawing, without the experimental dark orthogonal halos or neighbor sampling.
- Include five gameplay brightness presets (default 3), fixed UI/font colors, and brightness persistence in the existing options word. Existing saves default to preset 3.
- Standard: retain the RAM Test A byte-program routine and mask IRQs for each byte command/poll, restoring the previous IME value afterward. Copy the relocatable Thumb routine into temporary stack RAM for each save.
- Remove the diagnostic screen, per-byte version-header watches, diagnostic mismatch rereads, and diagnostic state. Keep ordinary save failure notices, bounded device waits, checksum validation, and the two-bank commit/fallback behavior.
- EZ4 retains its existing cartridge-specific SRAM/banking backend. The Standard flash change is not applied to EZ4.

## What is the A save method?

"A" is the name of the project's RAM Test A implementation used during save
troubleshooting. It is not the EZ-FLASH hardware Mode A switch or a new save
file format.

Previously, the byte-program routine executed from cartridge ROM. With the
A method, each save operation copies a small Thumb routine into the GBA's
internal stack RAM. The routine issues the flash byte-program command and
polls for completion from RAM. Interrupts are temporarily masked for each
byte's command/poll sequence, then the previous interrupt-enable state is
restored. The save data itself still goes to the cartridge's 128KB Flash
save device; RAM is used to execute the routine, not to retain the save.

## Why was it adopted?

The change was introduced to address save failures reported on EZ-FLASH
Omega DE. Running this critical routine from RAM removes cartridge ROM
instruction fetches during the byte-program sequence, while temporarily
masking interrupts prevents interrupt handlers from interrupting that
sequence. These changes reduce interference during flash programming.

RAM Test A's hardware test results motivated its inclusion in the Standard
build. The user confirmed completion of hardware validation on 2026-12-01.
This explains the design and selection; it does not establish one cause
for every previously reported save failure.

The save format, checksum validation, and alternating two-bank commit/fallback
scheme remain unchanged. The release removes diagnostic-only screens and
extra probes. EZ4 continues to use its separate cartridge-specific backend.

## Validation

- User hardware validation completed on EZ-FLASH Omega DE with the Flash 128K setting, as confirmed by the user on 2026-12-01.
- Rebuilt Standard and EZ4 from this source with the previously generated private assets and Zig 0.13. Both passed ROM header and static memory checks.
- All existing core checks passed, including interrupted saves for all three distributed flash implementations, floor validation, codecs, lobby behavior, and build regressions.
- Brightness: 163,840 RGB555 preset comparisons, 30 save combinations, and legacy default passed. All 32,768 fixed UI colors and lossless font/terrain palette remapping passed.
- No diagnostic text, FlashDiagnostic state, or header-watch code remains in the distributed source.
- Public-tree checks and all 59 reference source hashes passed.

Build hashes and static sizes are in `BUILD-0.9.7.8.json`. These ROMs were
built with existing generated inputs; full MPQ regeneration was not repeated.
The hardware validation above is the user's confirmation. It does not add
new emulator runtime, EZ4 hardware, multiplayer, stack-watermark, or FPS
measurements. Host save tests do not execute the ARM/Thumb hardware
programming path.

Source-only distribution: ROMs and generated original-game assets remain excluded.
Build from your own supported DIABDAT.MPQ as described in BUILDING.md.
