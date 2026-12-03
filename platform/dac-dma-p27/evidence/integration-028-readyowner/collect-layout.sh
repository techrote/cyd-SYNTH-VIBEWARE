#!/bin/bash
set -euo pipefail
elf=$1; r=$2; prefix=${3:-}; mkdir -p "$r"
"${prefix}nm" -S "$elf" > "$r/symbols.txt"
"${prefix}readelf" -h -SW -lW -sW "$elf" > "$r/elf-layout.txt"
for spec in 'cyd_dma_cooperative_abi_sizes:36' 'cyd_dma_ready_profile:40'; do
  sym=${spec%:*}; bytes=${spec#*:}
  mapfile -t matches < <(awk -v sym="$sym" '$4 == sym' "$r/symbols.txt")
  if test "${#matches[@]}" != 1; then echo "FAIL: ambiguous/missing $sym"; exit 1; fi
  read -r addr size kind name <<< "${matches[0]}"
  if ! [[ $addr =~ ^[[:xdigit:]]{1,16}$ && $size =~ ^[[:xdigit:]]{1,16}$ ]] || test "$((16#$size))" != "$bytes"; then echo "FAIL: wrong size/address $sym"; exit 1; fi
  mapfile -t indices < <(awk -v sym="$sym" '$8 == sym && $7 ~ /^[0-9]+$/ {print $7}' "$r/elf-layout.txt" | sort -u)
  if test "${#indices[@]}" != 1; then echo "FAIL: ambiguous/missing section $sym"; exit 1; fi
  idx=${indices[0]}
  section=$(sed -E 's/^ *\[ *([0-9]+)\] */\1 /' "$r/elf-layout.txt" | awk -v i="$idx" '$1 == i {print $2}')
  if ! [[ $section =~ ^\.[[:alnum:]_.-]+$ ]]; then echo "FAIL: invalid section $sym"; exit 1; fi
  {
    printf 'symbol=%s address=0x%s size=%s nm_type=%s section_index=%s section=%s\n' "$sym" "$addr" "$bytes" "$kind" "$idx" "$section"
    "${prefix}objdump" -s -j "$section" --start-address="0x$addr" --stop-address="$(printf '0x%x' "$((16#$addr + bytes))")" "$elf"
  } > "$r/$sym.txt"
done
