#!/usr/bin/env bash
# Author diagnostic only. Never publish partial capture output or an ELF.
set -euo pipefail
if (( $# < 2 || $# > 3 )); then exit 64; fi
elf=$1
receipts=$2
tool=${3:-xtensa-esp32-elf-objdump}
script_dir=$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)
out="$receipts/alternate-entry.json"
test ! -e "$out"
tmp=$(mktemp)
trap 'rm -f -- "$tmp"' EXIT
python3 "$script_dir/capture.py" "$elf" "$receipts" --objdump "$tool" > "$tmp"
python3 - "$tmp" <<'PY'
import json, sys
with open(sys.argv[1]) as f:
    result = json.load(f)
if (result['cache_safety'] != 'BLOCKED' or not result['rows']
        or any(r['disposition'] != 'UNRESOLVED' for r in result['rows'])
        or not result['entries']):
    raise SystemExit('capture receipt violates HOLD contract')
PY
mv -- "$tmp" "$out"
