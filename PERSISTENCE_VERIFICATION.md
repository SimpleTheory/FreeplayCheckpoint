# Persistent dodge metadata — validation summary

## Delivered implementation

- Original `.data` serialization and `SAVE_FILE_VERSION=1` unchanged.
- Optional `.dodge` version-1 companion file saves per-checkpoint dodge/flip/air-control metadata.
- Hashes v1 serialized bytes per checkpoint; ignores stale mismatches and invalid/truncated sidecars.
- Enhanced mode chooses an actual recorded physics frame when saving a mid-flip checkpoint, rather than persisting interpolated momentum with another tick's dodge state.
- Presets clone, rename, import, delete, and migrate companion files where present.
- In-session quick checkpoints can carry captured metadata. Old `cpv1` clipboard payloads and legacy `.data` checkpoints fall back to the unchanged resume code.
- Legacy behavior remains the default (`cpt_restore_active_dodge 0`). Enhanced resume only runs when matching dodge metadata is available.
- Source for 120 Hz sampling, input-state pairing, and overlay protocol has not been modified.

## Tests run (Linux SDK-independent environment)

- `python verification/run_portable_tests.py g++`: 9/9 passed.
- `python verification/run_portable_tests.py clang++`: 9/9 passed.
- AddressSanitizer + UndefinedBehaviorSanitizer: persistence roundtrip, mocked dodge component, and frame selection tests passed.
- Tested: missing v1 sidecar, mixed legacy/new records, exact float roundtrip, checksum mismatch, wrong record count, truncated file, unsupported sidecar version, malformed NaN, repeated sidecar saves, clone-style copied sidecar, and old `.data` bytes remaining untouched.
- Parsed Visual Studio XML and checked new header wiring.
- Verified identical bytes to experimental base for `state.cpp`, `state.h`, `PhysicsInputPairing.h`, `HistoryRing.h`, `OverlayInputProtocol.h`, `DodgeHistory.h`.

## Remaining required verification

Cannot compile a Windows BakkesMod DLL or execute Rocket League physics in this environment. Actual resume behavior of `SetbActive`, active-dodge torque, and component internal state remains **experimental**. Test A/B, exact saved mid-flip, restart/reload, fallback with `.dodge` absent, and old presets as described in `DODGE_CHECKPOINT_COMPATIBILITY.md`.
