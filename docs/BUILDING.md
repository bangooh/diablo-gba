# Building Diablo GBA

## Complete MPQ generation

The tested environment is Linux x86-64, Python 3.12, GCC/G++, ffmpeg and
Zig **0.13.0**. Install Python dependencies from `requirements-assets.txt`.
Zig 0.14.1 is not a substitute: it exceeded this project's IWRAM budget.

```sh
python -m pip install -r requirements-assets.txt
python scripts/regenerate_complete.py --mpq /private/DIABDAT.MPQ \
  --output /private/new-diablo-build --zig /path/to/zig
```

Run from the repository root. The output directory must be new and outside this
source tree. It will contain extracted game assets and must remain private.
Earlier releases tested the two archives listed under MPQ checksums below.
The process can take tens of minutes. For 0.9.7.9, see the separate sprite
repair step and validation limits below.

The Standard ROM and ELF are produced under `rom/`. `complete-generation-report.json`
records the input MPQ and generated-file hashes; stage logs are retained separately.
Runtime checks are separate from a successful compile.

If a foundation stage fails, generation stops immediately and prints the log path
and its last 30 lines. Correct the problem and use a **new output directory**.
Only after the foundation has completed successfully can an extended-stage failure
be retried with the same command and `--resume`.
Completed stages are reused only when their arguments and tracked code match.
If an already completed stage changed, use a new output directory. Later stages
can overwrite earlier outputs, so bypassing that guard is unsafe. Immutable
checkpoints preserve original background, audio, floor and monster inputs.

## Preparing 0.9.7.9 assets

Audio R1 requires updated sound data. The extended stage runs both packers.
If reusing a prepared 0.9.7.9 project, update its source and tools, then
run these commands from the game directory before rebuilding both variants.

```sh
python3 tools/pack_audio_gains.py
python3 tools/pack_audio_hq.py /path/to/DIABDAT.MPQ
```

Start with a fresh output directory. The foundation stage now packs the
sarcophagus, barrel and chest sounds. The extended stage checks the bounds
of the door and wall art after building the prop atlas. An untouched
0.9.7.8 generated directory lacks the new audio header and streams.

The tested [0.9.7.9 builds](BUILD-0.9.7.9.json) used prepared graphics with
the additional [hero and NPC repair](performance/opaque-zero-audit-0979.md).
The automatic MPQ pipeline does not run this separate pass. To apply it
once to a completed Standard build, keep the generated project and its
matching object files together. Use a new destination for each command.

```sh
python3 game-source/tools/restore_actor_coverage.py \
  --root /private/new-diablo-build/game-source --mpq /private/DIABDAT.MPQ \
  --baseline-build /private/new-diablo-build/rom --output /private/repaired
python3 game-source/build.py --source-root /private/repaired \
  --zig /path/to/zig --output /private/repaired-rom
```

The hashes in the earlier repair report apply to the R3 build only.
The [validation summary](VALIDATION.md) lists checks repeated for 0.9.7.9.

## Build another variant

For freshly generated assets, build the EZ4 variant in a separate private copy:

```sh
python scripts/build_generated_variant.py --project /private/new-diablo-build/game-source \
  --variant ez4 --zig /path/to/zig --output /private/new-diablo-ez4
```

This installs `variants/flash-ez4.c` and the EZ4 frontend label without changing
the Standard source. It also accepts `--variant standard`. To use the
repaired graphics, pass `--project /private/repaired`. The EZ4 staging step
places the indexed LZ lookup wrapper in ROM to leave room for bank switching
in internal RAM. The decompression loop stays in internal RAM.

## Asset-free checks

Run the three commands in README.md. The lobby suite covers 34 departure,
rejoin and launch cases; it does not replace physical link-cable testing.

## Windows setup (WSL2)

Native Windows generation is not supported. Some packers compile and load Linux
shared libraries; Zig alone does not replace the native compiler or ffmpeg.
Use WSL2 Ubuntu 24.04 and run all generation commands inside its Linux shell:

```sh
sudo apt update
sudo apt install build-essential ffmpeg python3-venv
python3 -m venv .venv
. .venv/bin/activate
python -m pip install -r requirements-assets.txt
python scripts/check_build_environment.py --mpq /mnt/c/Games/DIABDAT.MPQ \
  --zig /home/you/zig-linux-x86_64-0.13.0/zig
python scripts/regenerate_complete.py --mpq /mnt/c/Games/DIABDAT.MPQ \
  --output /home/you/new-diablo-build --zig /home/you/zig-linux-x86_64-0.13.0/zig
```

Install the **Linux** Zig 0.13.0 distribution separately. Replace example paths
with your own; `--zig` points to the executable, not its containing directory.
Use Linux paths (`/mnt/c/...` for Windows files), not `C:/...`.
The tested generation platform is Linux x86-64; WSL itself has not yet been
validated end to end. Native macOS generation is also not supported by this entry point.

## MPQ checksums and diagnostics

The entry point now checks dependencies and prints input size, MD5 and SHA-256
before extracting assets. The final generation report also records both hashes.
These DIABDAT.MPQ files completed the Linux x86-64 pipeline in earlier tests:

| Source | Size | MD5 | SHA-256 |
| --- | ---: | --- | --- |
| Reference archive (built 0.9.7.1–0.9.7.7) | 517,501,242 bytes | `68f049866b44688a7af65ba766bef75a` | `6bc120a603fdb383ff91f374e7db599765d6230d81e5a4c1b33f8254911774e7` |
| GOG `setup_diablo_1.09_hellfire_v4_(78466).exe` | 517,501,282 bytes | `011bc6518e6166206231080a4440b373` | `63fb47d9c76484024c7640d90ab6b7ec5e13f567a7e1a917b6c03a6631d3f2b0` |

The two archives differ only in `gendata\logo.smk`: GOG re-encoded the
same Blizzard logo movie. The pipeline accepts both encodings and keeps only
the first 11 seconds of its audio, so both archives build a byte-identical ROM.

Other archives may also work. They do not reproduce the
0.9.7 release ROM byte for byte, because that release used private ending
stills and wall/prop art. If your hashes match, problems more likely come from the
environment (tools, Zig, platform) than from the archive. To stop early on a
different file, pass `--expected-mpq-sha256` with the matching SHA-256 above.

You can calculate hashes without installing the generation dependencies:

```powershell
Get-FileHash .\private\DIABDAT.MPQ -Algorithm MD5
Get-FileHash .\private\DIABDAT.MPQ -Algorithm SHA256
```

On Linux, use `md5sum /path/to/DIABDAT.MPQ` and
`sha256sum /path/to/DIABDAT.MPQ`. When reporting a failure, include the first
failing stage's log from the output directory's `logs/` folder, the hashes and
your environment details. Do not upload the MPQ or extracted assets.
