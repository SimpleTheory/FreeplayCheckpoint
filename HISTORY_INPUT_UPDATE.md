# FreeplayCheckpoint — physics-synchronized history and controller inputs

This is a direct source-code update to the SimpleTheory FreeplayCheckpoint checkout you uploaded, based on the previous 120 Hz history implementation you successfully built. **No patcher is needed.** BakkesMod integration has not been compiled/tested in this environment; test on your Windows setup.

## What changed in this revision

- History recording now uses `Function TAGame.Car_TA.SetVehicleInput` via `HookEventWithCallerPost<CarWrapper>`, filtered to the local Freeplay car. The BakkesMod documentation identifies this as a once-per-car-per-physics-tick hook, nominally 120 Hz.
- Your measured jump trace found that PRE and POST observe the *same* car state, and the jump's resulting velocity is visible at the next physics frame. Therefore we **buffer input for physics step N and pair it with the resulting game state observed at step N+1**.
- `PhysicsInputPairing.h` deduplicates repeated frame IDs, rejects missed physics-step pairings, and detects counter resets. Freeze/unfreeze and changes to the local player reset the pending input. The first observed input after a reset is seeded, *not* paired with an unknown state.
- `HistoryFrame` still stores the complete SDK `ControllerInput`, a `GameState`, and a measured timestamp. It now also stores the **result-state physics frame** for diagnostics. On frame N, stored input is the one applied in frame N-1.
- `PlayerMove` remains exclusively responsible for rewind/fast-forward controls, so scrubbing can update at its own cadence while snapshots are recorded at the physics cadence.
- `cpt_snapshot_interval 0` (default) records on every matched physics frame. Values `1..10` optionally decimate the physical snapshots using 10..100 ms minimum intervals.
- The time-limited ring buffer is sized for approximately 144 frames/sec of headroom rather than the old 240 callbacks/sec. At nominal 120 Hz, thirty seconds of history is about 3600 snapshots; trimming continues to use timestamps.
- The saved checkpoint/preset data format, history interpolation, and the separate controller overlay CVars have not changed.

## Build and install

1. Back up the DLL you were testing and save/commit any local changes to your source tree (including the temporary PRE/POST diagnostic, if you want to keep it).
2. Make a new Git branch in your existing `C:\projects\clones\FreeplayCheckpoint` checkout, or use a separate copy of the project.
3. Copy the supplied modified files over the corresponding files in your project, retaining paths. You can use the *changed-files* ZIP instead of replacing the entire source checkout.
4. Open `CheckpointPlugin.sln` in Visual Studio, build **Release | x64**, and install the resulting `plugins\CheckpointPlugin.dll` as before.
5. Reload the plugin in Freeplay and enter:

```text
cpt_snapshot_interval 0
cpt_history_length 30
cpt_history_profile 1
```

## What the profiler reports

One line every **600 recorded frames**, normally about **5 seconds** apart in a 120 Hz session:

```text
[Checkpoint] capture mean=... us max=... us; recorded=... Hz; physics=... frames/game-sec; history=... frames (... s); gaps=...
```

- **recorded**: successfully stored frames per wall-clock second (derived over 599 recording intervals).
- **physics**: difference in engine physics frame counters divided by elapsed in-game seconds across the same window. This may differ slightly from wall-clock rate when the game runs faster/slower than real time.
- **history**: actual buffered frame count and recorded duration. It should eventually approach 30 seconds at 120 Hz.
- **gaps**: cumulative number of times a physics-frame discontinuity caused a potentially incorrect input/state pairing to be discarded. A nonzero count is not necessarily a fatal error, but a rapidly growing count deserves investigation.
- **capture mean/max**: measured time inside the game-state capture operation only, not the full hook or game frame time.

## Tests to run

1. Idle/driving in Freeplay for 35+ seconds: `recorded` should approach 120 Hz and buffered duration should approach 30 seconds. `gaps` should stay near zero.
2. Jump from rest and rewind across takeoff: the saved jump input should correspond to the physics step that produced the vertical velocity change, rather than the next button press.
3. Scrub a flip, steering, boost tap, and ball collision in both directions; check smoothness, start/end boundaries, freeze, resume, and future-history truncation.
4. Optionally query `cpt_overlay_history_active` and `cpt_overlay_history_input` from the F6 console to inspect inputs without installing the separate overlay.
5. Compare frame-time stability with history recording and profiling on/off if you want a performance benchmark.

## Limitations

- The input pairing assumes that the behavior in your PRE/POST jump diagnostic (state resulting from step N visible at SetVehicleInput on step N+1) generalizes to normal Freeplay. Verify the one-step offset with several discrete inputs and collisions.
- The POST hook captures the parameter state visible at callback return; this is more appropriate than copying `CarWrapper::GetInput()` during an unrelated `PlayerMove` callback, but other plugins could modify input at different stages.
- If a physics-frame gap occurs, the corresponding state/input sample is skipped rather than guessed. Normal playback interpolation remains timestamp-based.
- Full BakkesMod build and live testing must be performed on your Windows machine; Linux-only unit tests cannot prove SDK compatibility or actual physics rate.

## Files changed in this revision

`CheckpointPlugin.cpp`, `CheckpointPlugin.h`, `SettingsFile.cpp`, `CheckpointPlugin.vcxproj`, `CheckpointPlugin.vcxproj.filters`, and `HISTORY_INPUT_UPDATE.md`.

New file: `PhysicsInputPairing.h` and its test `tests/physics_input_pairing_test.cpp`.

The `ControllerInputOverlay/` subdirectory is included unchanged from the previously provided project, and remains independently optional.
