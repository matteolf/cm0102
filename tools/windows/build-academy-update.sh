#!/usr/bin/env bash
# Build the standalone update with the project's existing Windows toolchain.
# Usage: bash tools/windows/build-academy-update.sh <SDL2_DIR> <original-exe> [build-dir]
set -euo pipefail
root="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
sdl="$(realpath "${1:?SDL2_DIR is required}")"
original="$(realpath "${2:?Path to your original cm0102.exe is required}")"
build="$(realpath -m "${3:-$root/build-academy-win}")"
python="${RECOMP_PYTHON:-python3}"
test -f "$original"
cmake -S "$root" -B "$build" -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$root/packaging/windows/mingw-w64-x86_64.cmake" \
  -DSDL2_DIR="$sdl" -DCM0102_EXE="$original" -DRECOMP_PYTHON="$python" \
  -DCMAKE_BUILD_TYPE=Release
cmake --build "$build" --target cm0102_recomp gold_prepare_players --parallel "${BUILD_JOBS:-2}"
out="$build/Gold-Update-3.3-Recupero-Giocatori-x64-Setup.exe"
makensis -V3 -INPUTCHARSET UTF8 "-DEXE=$build/cm0102_recomp.exe" \
  "-DPREPARER=$build/add from downloaded database.exe" "-DOUT_FILE=$out" \
  "$root/packaging/windows/academy-u12-update.nsi"
test -s "$out"
(cd "$build" && sha256sum "$(basename "$out")" > "$(basename "$out").sha256")
