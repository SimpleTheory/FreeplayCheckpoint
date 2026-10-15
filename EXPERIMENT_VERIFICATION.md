# Experimental active-dodge fork: verification summary

## Base / compatibility

- Derived from `FreeplayCheckpoint_120Hz_Stable_Rollback.zip`, the user's previously tested physics-synchronized version (~119.95 Hz, 30-second history).
- **Byte-identical to the stable baseline:** `state.cpp`, `state.h`, `bindings.cpp`, `HistoryRing.h`, `HistoryTimeline.h`, `PhysicsInputPairing.h`, `OverlayInputProtocol.h`, and the separate controller overlay.
- `SAVE_FILE_VERSION` stays `1`; original `.data` presets and `cpv1` clipboard checkpoints retain their existing binary/text layout. Old saves cannot contain active-dodge metadata.
- No code calls `SetFrozen()`, disables collision flags, or restores zero movement velocities for rewind.
- Experimental `cpt_restore_active_dodge` defaults to `0`. Legacy resume logic remains the same in that mode; runtime sampling includes additional component reads for opt-in use.

## Tests completed in this environment

- GCC and Clang: 9/9 SDK-independent C++17 tests pass each.
- New mock-wrapper test compiles the **actual template capture and restoration functions** and verifies active flag, timer, direction, torque, air-control timer, flip-component timer, absent optional components, and inactive/null component guards.
- New nearest-frame test checks 120 Hz sample selection, boundaries, 3,600 frames, future-history trimming, invalid/loaded-checkpoint guards.
- New persistent metadata sidecar tests cover old presets, new sidecars, file fingerprint mismatches, missing and truncated files, unsupported versions, NaN values, and strict v1 byte preservation.
- Original randomized 100,000-operation ring-buffer test and 3-minute simulated history/timeline test remain passing.
- Source and Visual Studio project XML validated; CRC/ZIP integrity to be checked when packaging.
- Clang sanitizers exercised the new standalone tests (AddressSanitizer and UndefinedBehaviorSanitizer).

## Not verified

- Cannot build the Windows BakkesMod DLL here or exercise Rocket League's `SetbActive` field behavior in game.
- The SDK exposes several dodge fields but may not expose all private simulation state. The implementation may fail to continue a flip, lose the dodge torque, or leave game state inconsistent. Toggle off / revert DLL immediately if observed.
- Newly added `CMakeLists.txt` is designed for the user's MSVC/CLion setup but has not been compiled with their local SDK and toolchain.

## Suggested high-value tests

1. `cpt_restore_active_dodge 0`: verify original straight aerial and mid-flip resume behavior.
2. `cpt_restore_active_dodge 1`, `cpt_dodge_restore_debug 1`, variance all zero: compare from a live rewind midway through flip, including early/late flip, steering and reverse-direction flips.
3. Watch for double dodge activation after resuming with jump held. Resume with jump released first for initial tests.
4. Test ordinary aerial to ensure motion isn't adversely affected by new exact-frame resumption.
5. Test a saved legacy `.data` preset and original clipboard checkpoint; they should still work, but cannot restore missing active-dodge state.
6. Save a new checkpoint from mid-flip, restart the game and reload it with `.dodge` available, then test with the sidecar temporarily removed. See `DODGE_CHECKPOINT_COMPATIBILITY.md`.
