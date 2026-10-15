# ControllerInputOverlay

This is the stand-alone CMake C++ plugin that displays live controller input as analog bars and button indicators. It also supports the optional shared CVar protocol exposed by the included `../integration/patch_simpletheory.py` patch to SimpleTheory's FreeplayCheckpoint fork.

**For setup and build instructions, use `../README.md` at the root of the combined kit.**

## CVars

- `cio_enabled 1` displays the overlay
- `cio_history_enabled 1` switches to recorded input whenever a patched FreeplayCheckpoint is actually scrubbing history
- `cio_x 40` and `cio_y 160` position the overlay

With no checkpoint plugin present, or when history is disabled, the overlay reads the current local car's applied inputs. The checkpoint plugin is not a build or runtime requirement for this overlay.

BakkesMod SDK headers/libs and a compatible Windows game build are required. The Linux unit tests only verify serialization; Windows DLL compilation and in-game timing are unverified.
