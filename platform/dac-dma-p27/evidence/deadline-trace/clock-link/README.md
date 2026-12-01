# P27 clock/placement witness — detached Draft/HOLD, 1 December 2026

Separate inert ESP-IDF link project; no existing P27 target or workflow changes, no DAC, display, GPIO, radio, ISR instrumentation, firmware publication or physical activation. Parent 4a44d87199ec2d7b9413b409e518091c55858882. Recorder blob 262d8677548912b891175b118335748a45128e55. SDK API reviewed at ESP-IDF f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0, components/esp_timer/include/esp_timer.h blob b02adf865806ede46006d1cf56be140ba77f32f1: signed int64_t esp_timer_get_time(void), microseconds since initialization. No SDK implementation copied.

The two-read empty bracket and two-read recorder bracket provide separate observation controls for a future authorized serial-task experiment. Never subtract individual quantized brackets or infer a target duration from the host fixture. Compare distributions, include storage and dropped cases separately, keep raw maxima and zero values; only measure after initialization and with a single serial owner. Record actual service intervals using a separately defined clock/epoch, not the bracket timestamps. Negative/reversed time invalidates the bracket; record wrapper revokes access on a clock fault, but a caller holding the returned pointer must discard that capture, including already mutated rows. Re-begin replaces the prior object; do not retain/use the old pointer. This is not an output safety mechanism or a claim of cache-off suitability. Storage is explicitly aligned and marked DRAM_ATTR; actual target placement must be checked.

Host commands (from this directory):

    g++ -std=c++17 -Wall -Wextra -Werror -O2 -I.. -Imock main/main.cpp test.cpp -o /tmp/p27-gcc
    /tmp/p27-gcc
    clang++ -std=c++17 -Wall -Wextra -Werror -O1 -g -fsanitize=address,undefined -I.. -Imock main/main.cpp test.cpp -o /tmp/p27-clang
    /tmp/p27-clang
    objdump -t /tmp/p27-gcc | grep -E 'cyd_clock_storage|app_main'

Author executed GCC 14.2 and Clang 17 ASan/UBSan, both PASS. Each includes 300 record brackets (256 stored, 44 dropped), uninitialized call refusal, signed/equal/reversed and extreme time, before/after fault revocation, invalid sequence, and inert app_main. Synthetic timer and mock attribute; host storage symbol 0xc28 bytes in mock .probe_dram only. No target timing, placement or stack measurement.

After independent QA review, use one isolated compile-only campaign with the exact pinned SDK (no existing P27 campaign rerun). From this directory:

    test "$(git -C "$IDF_PATH" rev-parse HEAD)" = f5c3654a1c2d2a01f7f67def7a0dc48e691f63c0
    test "$(git hash-object "$IDF_PATH/components/esp_timer/include/esp_timer.h")" = b02adf865806ede46006d1cf56be140ba77f32f1
    idf.py -C . -B /tmp/p27-clock-link -D IDF_TARGET=esp32 build
    xtensa-esp32-elf-nm -S /tmp/p27-clock-link/cyd_p27_clock_link.elf
    xtensa-esp32-elf-objdump -t -d /tmp/p27-clock-link/cyd_p27_clock_link.elf
    idf.py -C . -B /tmp/p27-clock-link size

Inspect exact ELF/map/section placement and alignment of cyd_clock_storage, all three retained probe functions, actual esp_timer call sites and inert app_main disassembly. Save only nonfirmware receipts: source/tree/SDK/toolchain IDs, ELF digest, map, symbols, disassembly, sdkconfig, size and build log. Compare added bytes with a matched link baseline before adoption; do not present standalone image size as P27 incremental cost. No firmware or ELF distribution. No flash or execution authorization. Target compile/link NOT RUN (local SDK and Xtensa compiler absent; git DNS failed); QA pending. Frozen #33/#17 and 11 unresolved cache edges, shutdown and physical gates unchanged.
