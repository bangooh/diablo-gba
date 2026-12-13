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
With Zig, the extended stage compiles object files first, repairs actor
coverage, compacts the frame pools, then links both variants. This avoids
linking oversized intermediate assets. Allow several GB of private space.
The final ROMs and ELF files are in `variants/rom/` (Standard) and
`variants/ez4/` (EZ4). The complete generation report records both hashes.
Without Zig, generation stops before actor repair. Runtime tests are separate.

If a foundation stage fails, generation stops immediately and prints the log path
and its last 30 lines. Correct the problem and use a **new output directory**.
Only after the foundation has completed successfully can an extended-stage failure
be retried with the same command and `--resume`.
If a failed link has already created `variants/`, move that private directory
aside before retrying. The build refuses to overwrite existing output.
Completed stages are reused only when their arguments and tracked code match.
If an already completed stage changed, use a new output directory. Later stages
can overwrite earlier outputs, so bypassing that guard is unsafe. Immutable
checkpoints preserve original background, audio, floor and monster inputs.

## Reusing prepared 0.9.7.9 assets

Use a private copy of the completed extended project **before** the separate
[actor repair](performance/opaque-zero-audit-0979.md). Keep its original WAVs,
MPQ inputs and generated data. Replace src, tools and link.ld with this
revision. Do not start from a previously repaired or compacted project.
Run from the repository root with absolute paths.

```sh
set -e
project=/private/prepared/game-source
mpq=/private/DIABDAT.MPQ
cp -R game-source/src game-source/tools game-source/link.ld "$project/"
(
  cd "$project"
  python tools/pack_npc_greetings.py --mpq "$mpq"
  python tools/pack_audio_stage66.py --mpq "$mpq"
  python tools/pack_music_regions_stage71.py
  python tools/pack_music_delta.py
  python tools/pack_audio134.py "$mpq"
  python tools/pack_audio_gains.py
  python tools/pack_audio_hq.py "$mpq"
  python tools/pack_entry_cows.py "$mpq"
  python tools/pack_asset_sizes.py
)
python scripts/build_wounded.py --project "$project" --mpq "$mpq" \
  --zig /path/to/zig --output /private/new-variants
```

The output directory must be new. Use a new destination for a retry after
a failed build. The two ROMs are under `rom/` and `ez4/` inside that directory.
Compare `rom-sha256.json` with [the reference builds](BUILD-0.9.7.9.json).
The final packing pass checks 60,432 decoded frames. Each link checks the
Wound01 payload, voice table entry and effect guards. EZ4 keeps bank switching
in internal RAM and moves the indexed lookup wrapper to ROM.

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
