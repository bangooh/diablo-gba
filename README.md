# Diablo GBA — source distribution (0.9.7.8)

## Version 0.9.7.8

Five brightness presets and fixed UI colors, original fast maps, and the
Standard RAM byte-write save fix. Diagnostic screens and probes are removed.
See [changes, RAM Test A explanation and validation results](docs/RELEASE-0.9.7.8.md).

## Version 0.9.7.7

Move the corner minimap diagonally on diagonal steps, and target enemies as
far below the hero as above.
See [changes and validation limits](docs/RELEASE-0.9.7.7.md).
Previous [0.9.7.6 diagonal wobble and minimap label](docs/RELEASE-0.9.7.6.md).




A C-based GBA-specific engine developed with reference to Devilution and
DevilutionX. Unofficial fan project by Bangoo; not affiliated with Blizzard
Entertainment or Nintendo. Special thanks to DevilutionX and team Mupung.

This source-available package includes the runtime, MPQ asset-generation
scripts, and approved custom font inputs with their existing attribution.
Game artwork, sound, music, videos, ROMs and save fixtures are not included.
Repository: https://github.com/bangooh/diablo-gba

## Version 0.9.7.6

Stop diagonal walking from wobbling, and show the LEVEL/DIFFICULTY label in the
minimap's colour only while the minimap is on.
See [changes and validation limits](docs/RELEASE-0.9.7.6.md).

## Version 0.9.7.5

Add a 64×64 corner minimap (Options > Minimap: Right, the new default, or
Center), colour the ending movie, animate the epilogue and restore the 75%
wall stipple on floors 1–4.
See [changes and validation limits](docs/RELEASE-0.9.7.5.md).

## Version 0.9.7.4

Stop stippling wall faces in front of thick wall mass, where the player cannot
walk behind them, on every dungeon level.
See [fixes and validation limits](docs/RELEASE-0.9.7.4.md).

## Version 0.9.7.3

Fix the CPU rogue firing without a target and the brief idle pose CPU party
members showed between steps.
See [fixes and validation limits](docs/RELEASE-0.9.7.3.md).

## Version 0.9.7.2

Restore complete MPQ generation from the public tree, fix hero sprite
corruption when monsters die in freshly generated builds, and reduce minimap
and floor-list work per frame.
See [fixes and validation limits](docs/RELEASE-0.9.7.2.md).

## Version 0.9.7.1

Fix monster continuous spell damage and Balrog attack timing, restore the missing
lightning-resistance row, and improve new-game quest seed variation.
See [fixes and validation limits](docs/RELEASE-0.9.7.1.md).

## Version 0.9.7

Renderer and VBlank scheduling improvements, menu sounds, smoother co-op motion,
and restored co-op music with a separate item-effect cache.
See [changes, measurements and validation limits](docs/RELEASE-0.9.7.md).

## Version 0.9.6

ROM-resident simulation modules now use Thumb/O2. Matched mGBA tests show
higher rendering FPS in the measured scenes; physical GBA performance and
link-cable behavior still need testing. Offline CPU parties remain available
even when the serial port identifies the console as a client.
See [changes and validation](docs/RELEASE-0.9.6.md).

## Video

[![Watch the Diablo GBA video on YouTube](https://img.youtube.com/vi/I-gR6Kp92YA/hqdefault.jpg)](https://youtu.be/I-gR6Kp92YA?si=mzzW67gmksj5jmxJ)

Click the thumbnail to watch on YouTube.

## Build and check

See [build instructions](docs/BUILDING.md) and the
[asset-generation guide](docs/REGENERATION.md). The complete generation entry point
is `scripts/regenerate_complete.py`; a legally obtained `DIABDAT.MPQ` is required.
The historical `game-source/build-recipe.py --graphics` is not the supported
clean-generation entry point.

Asset-free checks require Python 3.12+ and a native C compiler:

```sh
python scripts/check_public_tree.py
python scripts/verify_reference_sources.py
python scripts/test_core.py
```

## License and provenance

The root [Sustainable Use License](LICENSE.md) governs this project's code
contributions; upstream-derived material retains its upstream terms and notices.
See [NOTICE](NOTICE.md) and [third-party scope](docs/THIRD_PARTY.md).
No game-asset rights are granted.
This non-commercial license is not an OSI-approved open-source license.
The checks are not legal clearance or proof of independent authorship for every line.

## Verified scope

Previous integration checks covered a complete Diablo 1.0 MPQ build and
mGBA fresh-hero, dungeon, save and reload checks. This is not a claim of an
independent unattended clean build. GOG MPQ generation and physical GBA/EZ4/link
checks remain unverified. See [validation summary](docs/VALIDATION.md).

Windows users: see the [WSL setup and MPQ checksum guidance](docs/BUILDING.md#windows-setup-wsl2).
