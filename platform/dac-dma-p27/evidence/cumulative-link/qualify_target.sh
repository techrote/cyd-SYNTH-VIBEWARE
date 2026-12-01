#!/usr/bin/env bash
# Explicit compile-only route for the already pinned cumulative P27 candidate.
# No flash, execution, firmware packaging or implicit SDK mutation.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
p=$(cd "$here/../.." && pwd)
if [[ $# != 5 || ( $1 != --prepare-only && $1 != --link-after-independent-qa ) ]]; then
  echo 'usage: qualify_target.sh --prepare-only|--link-after-independent-qa DISPOSABLE_SDK CONSUMER_CHECKOUT QA054_HEADER FRESH_WORK' >&2
  exit 2
fi
mode=$1
sdk=$(realpath -e "$2"); consumer=$(realpath -e "$3"); supervisor=$(realpath -e "$4")
work=$(realpath -m "$5")
python3 - "$work" "$p" "$sdk" "$consumer" <<'PY'
import pathlib, sys
w, *roots = map(pathlib.Path, sys.argv[1:])
if w.exists() or any(w.is_relative_to(r) for r in roots):
    raise SystemExit('fresh separate work directory required')
PY
# Protect all exact candidate source inputs and the unchanged assertion gate.
test "$(git hash-object "$here/prepare.py")" = c74c67263d06bb4ffd1d4e6ad303c141b9061bb3
test "$(git hash-object "$here/main.cpp")" = e8a510353c901913ec122c49aa15723b2fee09ab
test "$(git hash-object "$here/CMakeLists.txt")" = f2a569ea723240f924b64a7b0d9f3d1d912dad13
test "$(git hash-object "$p/assert_contract.c")" = cce3661c1b6752850df6abd587f6ef1a1c497038
git -C "$sdk" diff --quiet --; git -C "$sdk" diff --cached --quiet --
mkdir "$work"; r="$work/receipts"; mkdir "$r"
git -C "$p" rev-parse HEAD HEAD^{tree} > "$r/platform.txt"
git -C "$consumer" rev-parse HEAD HEAD^{tree} > "$r/consumer.txt"
git -C "$sdk" rev-parse HEAD > "$r/sdk.txt"
python3 "$here/prepare.py" "$sdk" "$consumer" "$supervisor" "$work/stage" | tee "$r/prepare.log"
cp "$work/stage/manifest.json" "$r/manifest.json"
python3 "$here/run_stage.py" "$work/stage" g++ | tee "$r/staged-native-gcc.log"
# Full source cumulative-body regression is a separate two-compiler gate.
if command -v clang++ >/dev/null; then
  python3 "$here/run_stage.py" "$work/stage" clang++ | tee "$r/staged-native-clang.log"
  python3 "$here/run_host.py" "$work/stage" "$sdk" | tee "$r/full-body-native.log"
else
  echo 'NOT RUN: Clang and full two-compiler native-body campaign; separate qualification required' | tee "$r/native-pending.txt"
fi
if [[ "$mode" == --prepare-only ]]; then
  echo 'PREPARED ONLY; target NOT RUN; SDK unchanged'
  git -C "$sdk" diff --quiet --; git -C "$sdk" diff --cached --quiet --
  exit 0
fi
# Only use this mode after independent admission of the exact cumulative
# source batch and qualification runner; the supplied SDK checkout is disposable.
# No implicit recovery or reset of someone else's checkout.
export IDF_PATH="$sdk"
dac=components/esp_driver_dac
for item in dac_continuous.c dac_common.c linker.lf; do
  cp "$work/stage/overlay/$dac/$item" "$sdk/$dac/$item"
done
test "$(git hash-object "$sdk/$dac/dac_continuous.c")" = c729391d052f8892e3e959cd92d93161ceaba71e
test "$(git hash-object "$sdk/$dac/dac_common.c")" = 567de7430375a5324039632e60bba152b479e3ae
test "$(git hash-object "$sdk/$dac/linker.lf")" = 6031cc7419d2b4a872fd1893f4f2c0bdae8c3b78
git -C "$sdk" diff -- "$dac/dac_continuous.c" "$dac/dac_common.c" "$dac/linker.lf" > "$r/sdk-overlay.diff"
# Preserve the frozen SDK assertion macro witness (silent/normal/disabled).
witness="$work/assert-witness"; mkdir "$witness"
cp "$sdk/components/newlib/platform_include/assert.h" "$witness/assert.h"
for silent in 0 1; do
  printf '#define CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_SILENT %s\n' "$silent" > "$witness/sdkconfig.h"
  gcc -std=c11 -Wall -Wextra -Werror -O2 -I "$witness" "$p/assert_contract.c" -o "$witness/test"
  "$witness/test"; rc=0; "$witness/test" fail || rc=$?; test "$rc" = 86
  printf 'mode=%s normal=0 failure=%s PASS\n' "$silent" "$rc" | tee -a "$r/assert-contract.txt"
done
if gcc -DNDEBUG -I "$witness" "$p/assert_contract.c" -o "$witness/disabled" 2>"$witness/negative.log"; then
  echo 'FAIL: disabled assertions accepted' >&2; exit 1
fi
grep -F 'Assertions must not be disabled' "$witness/negative.log" >> "$r/assert-contract.txt"
set +u
. "$sdk/export.sh"
set -u
idf.py --version >> "$r/sdk.txt"
project="$work/stage/project"; build="$work/build"
idf.py -C "$project" -B "$build" -D IDF_TARGET=esp32 build 2>&1 | tee "$r/build.log"
cp "$build/cyd_dma_p27.map" "$r/"; cp "$project/sdkconfig" "$r/"
sha256sum "$build/cyd_dma_p27.elf" > "$r/elf.sha256"
xtensa-esp32-elf-nm -S "$build/cyd_dma_p27.elf" > "$r/symbols.txt"
for symbol in app_main cyd_dma_worker_start cyd_dma_worker_stop cyd_dma_shutdown_request cyd_dma_shutdown_poll cyd_dma_stage_block cyd_dma_stage_touch cyd_dma_stage_rows cyd_dma_stage_mute cyd_dma_stage_capture cyd_dma_stage_intent cyd_dma_stage_rearm cyd_dma_stage_lease_poll dac_continuous_new_channels dac_continuous_start_async_writing dac_continuous_write_asynchronously dac_continuous_disable __assert_func; do
  grep -E "[[:space:]]$symbol$" "$r/symbols.txt"
done
xtensa-esp32-elf-objdump -d "$build/cyd_dma_p27.elf" > "$r/disassembly.txt"
idf.py -C "$project" -B "$build" -D IDF_TARGET=esp32 size | tee "$r/size.txt"
for option in DAC_DMA_AUTO_16BIT_ALIGN DAC_ISR_IRAM_SAFE DAC_CTRL_FUNC_IN_IRAM COMPILER_OPTIMIZATION_CHECKS_SILENT COMPILER_OPTIMIZATION_ASSERTIONS_SILENT; do
  grep -Fx "CONFIG_${option}=y" "$r/sdkconfig"
done
grep -Fx 'CONFIG_COMPILER_OPTIMIZATION_ASSERTION_LEVEL=1' "$r/sdkconfig"
if grep -Fx 'CONFIG_COMPILER_OPTIMIZATION_ASSERTIONS_DISABLE=y' "$r/sdkconfig"; then exit 1; fi
helper_rc=0
if test "$(grep -c -E '[[:space:]]s_dac_load_data_into_buf$' "$r/symbols.txt")" = 1 &&
   grep -E '^400[89][[:xdigit:]]{4}[[:space:]]+[[:xdigit:]]+[[:space:]]+[tT][[:space:]]+s_dac_load_data_into_buf$' "$r/symbols.txt" | tee "$r/refill-helper-placement.txt"; then
  echo 'PASS: linked refill helper in IRAM (placement only)' | tee -a "$r/refill-helper-placement.txt"
else
  helper_rc=1; echo 'FAIL: missing, ambiguous or non-IRAM refill helper' | tee -a "$r/refill-helper-placement.txt"
fi
screen_rc=0
python3 "$p/audit_iram.py" "$r/disassembly.txt" | tee "$r/iram-audit.txt" || screen_rc=$?
# Evidence for independent inspection, not a cache or atomic correctness pass.
grep -E '(__atomic_|[[:space:]]s32c1i[[:space:]]|IdfBridge|ShutdownSupervisor)' "$r/disassembly.txt" > "$r/atomic-review.txt" || true
printf '%s\n' 'Inspect app_main, neutral stores, callback gate atomics and all unresolved cache edges; no target timing, electrical or execution evidence.' > "$r/review-required.txt"
(cd "$r" && find . -maxdepth 1 -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
test "$helper_rc" = 0 && test "$screen_rc" = 0
# Publish ONLY receipts/, never work/stage, work/build, ELF or firmware.
