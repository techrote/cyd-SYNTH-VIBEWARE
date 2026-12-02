# Exact cooperative runtime host-stage inputs (QA085)

Source-only, Draft/HOLD. This is a custody snapshot for independent reproduction of author candidate `870368b8f82b321165f64dfd4b155f8dfe90d311`, not a new runtime or qualification disposition. QA085 requested these exact inputs in #2 comment 7340117486. No firmware, SDK overlay, CMake project, target activation or physical authorization is included. Original #48 remains frozen.

From the enclosing cooperative-runtime directory run:

```sh
python3 run_window.py host qa-host-stage qa-host-stage/mock g++
python3 run_window.py host qa-host-stage qa-host-stage/mock clang++
```

The existing runner checks all 13 input Git blobs before compiling the model and nine actual staged-TU modes. It composes into a fresh temporary directory. The original callback-close transform is at `../callback-close/close_witness.py`, pinned in `../cumulative-link/prepare.py`; its two output headers were reconstructed from the original pinned source headers and the resulting Git blob identities were verified. Other inputs are unchanged original Git objects, including the Grimoire source at consumer pin `68e0d8606dd20099e1e4d3fef950182ae60f1b9d` and the supervisor from the reviewed cumulative stage. See original stage provenance in `../cumulative-link/prepare.py` and `STAGED-WINDOW.md`. The following paths exactly match the existing runner pins:

- `project/main/main.cpp`: `e8a510353c901913ec122c49aa15723b2fee09ab`
- `project/main/dma_session.hpp`: `fa1390dfa5193eba576d7c285acc27d25d129b6a`
- `project/main/idf_bridge.hpp`: `2f805df8281f6a43ae8886017a7c2019b4c3baf3`
- `project/main/shutdown_supervisor.hpp`: `b986dc3195d52e3b952187a0685b9eaf08a3ce53`
- `project/main/lease_monitor.hpp`: `73156fc80f7a0c27c4781e8efa8ed15f514ff796`
- `project/main/fresh_intent.hpp`: `d695f23c6f1e39e37ecc048fe8cf3856c7432157`
- `project/main/consumer/core.hpp`: `795adf3691a93badda0371e4c4f7b07d64b5ef7f`
- `project/main/consumer/panel.hpp`: `0c36fdd78f9c857e3c0d02e782d099dc42f6bc78`
- `project/main/consumer/strip.hpp`: `504f71f4948ad62c320e171ee5952f560224bb0a`
- `project/main/consumer/touch.hpp`: `b4cecd86d4691b0a9fe8c785e011b5033e0cf001`
- `mock/driver/dac_continuous.h`: `13b772fbf5113b9f03c0e9f6caf03998df4973a7`
- `mock/esp_attr.h`: `1baae9f69ca2389e29b1cc8f61a5a89d06eb9515`
- `mock/sdkconfig.h`: `24bbab314fc63e9807c3cf3372ae5fa37a722750`

This handoff does not claim a new native execution, target compile/link, real timing, electrical isolation, or independent acceptance. Target preparation remains a separate exact SDK operation after independent admission. All existing safety and physical HOLDs remain.
