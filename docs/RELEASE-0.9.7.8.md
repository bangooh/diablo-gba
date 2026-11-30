# Diablo GBA 0.9.7.8 — 2026-11-30

This update supersedes the private Map Performance diagnostic build on main.
Display V 0.9.7.8 in Standard and EZ4 builds.

## Changes

- Retain the original fast center and corner map drawing, without the experimental dark orthogonal halos or neighbor sampling.
- Include five gameplay brightness presets (default 3), fixed UI/font colors, and brightness persistence in the existing options word. Existing saves default to preset 3.
- Standard: retain the RAM Test A byte-program routine and mask IRQs for each byte command/poll, restoring the previous IME value afterward. Copy the relocatable Thumb routine into temporary stack RAM for each save.
- Remove the diagnostic screen, per-byte version-header watches, diagnostic mismatch rereads, and diagnostic state. Keep ordinary save failure notices, bounded device waits, checksum validation, and the two-bank commit/fallback behavior.
- EZ4 retains its existing cartridge-specific SRAM/banking backend. The Standard flash fix is not applied to EZ4.

## Validation

- Rebuilt Standard and EZ4 from this source with the previously generated private assets and Zig 0.13. Both passed ROM header and static memory checks.
- All existing core checks passed, including interrupted saves for all three distributed flash implementations, floor validation, codecs, lobby behavior, and build regressions.
- Brightness: 163,840 RGB555 preset comparisons, 30 save combinations, and legacy default passed. All 32,768 fixed UI colors and lossless font/terrain palette remapping passed.
- No diagnostic text, FlashDiagnostic state, or header-watch code remains in the distributed source.
- Public-tree checks and all 59 reference source hashes passed.

Build hashes and static sizes are in `BUILD-0.9.7.8.json`. These ROMs were
built with existing generated inputs; full MPQ regeneration was not repeated.
RAM Test A was previously confirmed by the user on hardware, but this version
removes timing-affecting diagnostic reads and needs a new physical save/reboot
test. No new emulator runtime, hardware, multiplayer, stack-watermark, or FPS
measurement is claimed for these distribution builds. Host save tests do not
execute the ARM/Thumb hardware programming path.

Source-only distribution: ROMs and generated original-game assets remain excluded.
Build from your own supported DIABDAT.MPQ as described in BUILDING.md.
