#!/usr/bin/env bash
# Clean rebuild from the extracted package, never from checkout source or prebuilt EXEs.
set -euo pipefail
[[ $# == 5 ]] || { echo 'usage: verify-extracted.sh checkout extracted new-directory expected-head windows|native' >&2; exit 2; }
repo=$(realpath "$1")
source=$(realpath "$2")
out=$(realpath -m "$3")
expected=$4
mode=$5
[[ "$mode" == windows || "$mode" == native ]] || exit 2
[[ "$out" != "$source" && "$out" != "$source/"* ]] || exit 2
[[ $(git -C "$repo" rev-parse HEAD) == "$expected" ]]
cmp "$source/SOURCE.txt" <(git -C "$repo" rev-parse HEAD 'HEAD^{tree}')
(cd "$source" && sha256sum -c SHA256SUMS.txt)
files=(core.hpp numeric_table.hpp replay.cpp board.hpp board_test.cpp desktop.cpp target/main.cpp platformio.ini README.md M1R.md M2.md verify-extracted.sh renaissance_test.cpp)
for f in "${files[@]}"; do
  [[ $(git hash-object --no-filters "$source/$f") == $(git -C "$repo" rev-parse "HEAD:instruments/membrane/$f") ]]
done
mkdir "$out"
for f in "${files[@]}"; do
  mkdir -p "$out/$(dirname "$f")"
  cp "$source/$f" "$out/$f"
  [[ $(git hash-object --no-filters "$out/$f") == $(git -C "$repo" rev-parse "HEAD:instruments/membrane/$f") ]]
done
cd "$out"
mkdir media renaissance-media
flags=(-std=c++17 -O2 -ffp-contract=off -Wall -Wextra -Werror)
if [[ "$mode" == windows ]]; then
  g++ "${flags[@]}" replay.cpp -o replay.exe -static
  g++ "${flags[@]}" board_test.cpp -o board-test.exe -static
  g++ "${flags[@]}" -I/ucrt64/include/SDL2 desktop.cpp -o MEMBRANE.exe -lSDL2 -static-libgcc -static-libstdc++
  cp "$source/"*.dll .
  test -f SDL2.dll
  g++ "${flags[@]}" renaissance_test.cpp -o renaissance-test.exe -static
  ./renaissance-test.exe renaissance-media
  ./replay.exe media
  ./board-test.exe
else
  g++ "${flags[@]}" replay.cpp -o replay
  g++ "${flags[@]}" board_test.cpp -o board-test
  g++ "${flags[@]}" renaissance_test.cpp -o renaissance-test
  ./renaissance-test renaissance-media
  ./replay media
  ./board-test
fi
# Exact comparison is intentional; never silently allow cross-toolchain PCM drift.
diff -qr "$source/media" media
diff -qr "$source/renaissance-media" renaissance-media
printf 'clean extracted %s rebuild PASS; source=%s\n' "$mode" "$expected"
