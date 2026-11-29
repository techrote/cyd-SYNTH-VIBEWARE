#!/usr/bin/env bash
set -euo pipefail
d="$(cd "$(dirname "$0")" && pwd)"
c="$(cd "${1:?exact Grimoire source directory required}" && pwd)"
test "$(git hash-object "$c/core.hpp")" = 795adf3691a93badda0371e4c4f7b07d64b5ef7f
test "$(git hash-object "$c/panel.hpp")" = 0c36fdd78f9c857e3c0d02e782d099dc42f6bc78
test "$(git hash-object "$c/strip.hpp")" = 504f71f4948ad62c320e171ee5952f560224bb0a
test "$(git hash-object "$c/touch.hpp")" = b4cecd86d4691b0a9fe8c785e011b5033e0cf001
tmp="$(mktemp -d)"
trap 'rm -rf "$tmp"' EXIT
for f in test combined_test bridge_test; do
  g++ -std=c++17 -O2 -Wall -Wextra -Werror -I "$c" -I "$d/mock" "$d/$f.cpp" -o "$tmp/$f"
  "$tmp/$f"
done
