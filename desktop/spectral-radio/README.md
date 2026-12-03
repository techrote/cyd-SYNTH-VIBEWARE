# Spectral RadioSurface desktop evaluator

Draft/HOLD engineering evaluator. Extract the complete Windows ZIP and run **Start Spectral.cmd**. Do not copy individual files out of the package. Mouse press/drag changes pitch and level; release to silence. R switches standalone/modeled auxiliary computation; B switches modeled blackout/auxiliary. M or bottom safety strip mutes. Release and press again to rearm. Escape quits; focus loss cancels contact.

The auxiliary node and outage are modeled in-process, not actual RF or an external node. SDL dummy replay is not Windows foreground or real audio qualification. Timing differences during blackout are expected and retained. No hard-real-time or physical claim.

Original three HYBRID114 source blobs are unchanged; QA115 independently admitted desktop/kernel composition: https://github.com/techrote/cyd-SYNTH-VIBEWARE/issues/7#issuecomment-7379166923 . Source archive includes cluster and binding dependencies; configure CMake at desktop/spectral-radio. Runtime versions and notices accompany the package. No physical or mainline approval.
