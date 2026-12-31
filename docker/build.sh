#!/usr/bin/env bash
# Run the complete MPQ generation (docs/BUILDING.md) inside an isolated
# Docker container. Nothing is installed on the host: Python, ffmpeg, Zig
# and the Arm GNU Toolchain all live inside the image built from
# docker/Dockerfile.
#
# Usage:
#   docker/build.sh --mpq /path/to/DIABDAT.MPQ --output /path/to/new-dir [extra args]
#   docker/build.sh --installer /path/to/setup_diablo_*.exe --output /path/to/new-dir [extra args]
#
# --installer extracts DIABDAT.MPQ from a GOG Inno Setup installer with
# innoextract before generation; use --mpq if you already have the archive.
# Extra args are forwarded to scripts/regenerate_complete.py, e.g. --resume
# or --expected-mpq-sha256 (see docs/BUILDING.md).
set -euo pipefail

ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE=diablo-gba-builder

mpq=""
installer=""
output=""
extra_args=()

while [[ $# -gt 0 ]]; do
    case "$1" in
        --mpq) mpq=$2; shift 2 ;;
        --installer) installer=$2; shift 2 ;;
        --output) output=$2; shift 2 ;;
        *) extra_args+=("$1"); shift ;;
    esac
done

if [[ -z "$output" || ( -z "$mpq" && -z "$installer" ) ]]; then
    echo "Usage: $0 (--mpq DIABDAT.MPQ | --installer setup_*.exe) --output DIR [extra regenerate_complete.py args]" >&2
    exit 1
fi

mkdir -p "$output"
output=$(cd "$output" && pwd)

docker build -t "$IMAGE" -f "$ROOT/docker/Dockerfile" "$ROOT"

if [[ -n "$installer" ]]; then
    installer=$(cd "$(dirname "$installer")" && pwd)/$(basename "$installer")
    mkdir -p "$output/gog-extract"
    docker run --rm \
        -v "$installer:/input/setup.exe:ro" \
        -v "$output/gog-extract:/extract" \
        "$IMAGE" innoextract -e -d /extract /input/setup.exe
    mpq="$output/gog-extract/DIABDAT.MPQ"
fi

mpq=$(cd "$(dirname "$mpq")" && pwd)/$(basename "$mpq")

docker run --rm \
    -v "$ROOT:/src:ro" \
    -v "$mpq:/private/DIABDAT.MPQ:ro" \
    -v "$output:/output" \
    -w /src \
    "$IMAGE" python scripts/regenerate_complete.py \
        --mpq /private/DIABDAT.MPQ --output /output/build --zig /opt/zig/zig \
        "${extra_args[@]}"

echo "Done. ROMs are under $output/build/variants/rom and $output/build/variants/ez4."
