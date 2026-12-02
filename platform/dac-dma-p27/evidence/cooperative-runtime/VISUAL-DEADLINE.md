# Visual deadline admission — author successor, 2 December 2026

Base frozen custody head 0f8fe7419e8f1a41f631a883d7eb5d53c789a286. This is a separate experimental correction, not admission of the pending QA086 actual-TU replay. Original audio queue admission alone permitted a visual transfer within its declared budget to cross an absolute acquisition deadline, causing avoidable cancellation of running audio. Now raster and transfer also require remaining acquisition time strictly greater than the declared operation cost, touch budget and guard. Audio refill and acquisition remain unchanged. Pending raster remains owned until a subsequent admitted transfer; no new electrical authority.

Executed local exact-header witness: original Cooperative and RunningWindow blobs 8e40fce102153653e3b16d6c5b2bc3293c36a485 / 7e0ff28872140b58e2df0f3cc33aa9ea08c22d01 verified by git hash-object. With 8 ms touch period, 10 ms gap, 6 ms transfer budget and modeled 4 ms transfer starting after 6 ms, original GCC witness reproduces cancellation. Corrected witness defers transfer, resumes retained strip after acquisition at 8 ms, no cancellation or rerasterization. Raster deferral, producer priority, true expiry, and budget overrun fault verified. Updated existing window model retains missed-acquisition, generation and fault checks; changed short-gap case verifies pre-operation deferral and still cancels at actual expiry.

Commands (both g++ and clang++, locally, in this directory):
```sh
$CXX -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie deadline_test.cpp -o /tmp/p27-deadline && /tmp/p27-deadline
$CXX -std=c++17 -O1 -g -Wall -Wextra -Werror -fsanitize=address,undefined -fno-sanitize-recover=all -no-pie window_test.cpp -o /tmp/p27-window && /tmp/p27-window
```
All four executions PASS. For negative control copy deadline_test.cpp beside original exact headers and run with argument baseline. Updated run_window.py pins the changed scheduler and adds the regression to its existing host gates; full staged TU replay and target build NOT RUN in this invocation. Time and peripherals modeled. No target admission, physical evidence, or relaxation of cache requirements. The eleven cache edges and physical HOLD remain.
