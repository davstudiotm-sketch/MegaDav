# Eclipse Menu source review

## Scope

The Eclipse Menu archive supplied for this project identifies itself as version 1.8.3, targets Geode 5.3.0 and Geometry Dash 2.2081 on its listed platforms, and declares the Eclipse Public License 2.0. MegaDav currently targets Geode 6.0.0 and Geometry Dash 2.2091. This version gap matters especially for hooks and binary patches.

This document records technical observations from the supplied source archive. The current MegaDav UI and scheduler changes are independently implemented; no Eclipse source file has been copied into MegaDav.

## Reviewed implementations

### Speedhack

Reference: `src/hacks/Global/Speedhack.cpp`

- Multiplies the delta passed to `CCScheduler::update` by the configured speed.
- Resets the toggle to disabled during initialization to avoid an unexpected speed state during startup.
- On Windows, detects Click Between Frames physics bypass and also adjusts the director's actual delta when that integration is active.
- MegaDav's development implementation now applies its speed multiplier in a `CCScheduler::update` hook rather than setting the scheduler-wide time scale.
- The Windows Click Between Frames integration has not been implemented in MegaDav.

### TPS Bypass

Reference: `src/hacks/Global/TPSBypass.cpp`

- Uses platform- and architecture-specific code paths.
- Searches for target instruction sequences and installs patches that provide an expected tick count.
- Has separate handling for Android 64-bit, Android 32-bit, Windows, iOS and macOS.
- Uses additional update and progress-calculation handling.
- Some documented instruction offsets and signatures explicitly target GD 2.2074 or 2.2081. They must not be reused blindly for MegaDav's GD 2.2091 target.
- MegaDav has not adopted these binary patches. The current development change only adds guards against invalid time-warp and timestep values in its existing delta calculation.

### Vertical Sync

Reference: `src/hacks/Global/VerticalSync.cpp`

- The entire implementation is guarded by `GEODE_IS_WINDOWS`.
- Updates the game's VerticalSync variable and calls `AppDelegate::toggleVerticalSync`.
- It does not provide an Android or iOS implementation. MegaDav must not expose a working mobile VSync toggle until a platform-supported method is established and tested.

### FPS Bypass

Reference: `src/hacks/Global/FPSBypass.cpp`

- Also guarded by `GEODE_IS_WINDOWS`.
- Updates the game's unlock-FPS variable, custom FPS target and `CCDirector::setAnimationInterval`.
- Disables VSync when FPS bypass is enabled.
- This is not a portable mobile FPS unlock implementation.

### Noclip

Reference: `src/hacks/Player/Noclip.cpp`

- Supports separate Player 1 and Player 2 toggles.
- Adds optional accuracy and death limits.
- Supports a configurable screen tint with color, opacity and fade time.
- Tracks noclip deaths and accuracy through temporary configuration values.
- MegaDav currently has player selection and practice-only options, but not these additional visual and limit controls.

### Show Trajectory

Reference: `src/hacks/Player/ShowTrajectory.cpp`

- Creates separate simulated player objects and advances them through collision checks.
- Supports a configurable simulation iteration count, with a default of 300 and a UI range up to 1000.
- Hooks input and game-layer collision behavior to draw predicted movement.
- This is a trajectory predictor, not frame extrapolation. It must be implemented and named as a separate feature.

### Show Hitboxes

Reference: `src/hacks/Level/ShowHitboxes.cpp`

- Draws hitboxes for active level objects using the game's section data.
- Supports separate colors for solid, passable, hazard, trigger and player hitboxes, plus fill alpha and border width.
- Includes editor and post-death options.
- This is a useful reference for a future visual-debugging module, but it is not present in the current MegaDav implementation.

## Compatibility and licensing notes

- Eclipse's supplied `mod.json` specifies Geode 5.3.0 and GD 2.2081. MegaDav specifies Geode 6.0.0 and GD 2.2091.
- Binary patches, internal offsets, signatures and private-field assumptions require fresh verification for the target GD build and architecture.
- Eclipse declares EPL-2.0 in `LICENSE.md`. If MegaDav later incorporates Eclipse source code or creates a modified work from it, the applicable EPL notices, license copy, source availability and distribution conditions must be followed. A credit line alone does not replace those requirements.
- This UI redesign and scheduler-hook adjustment were written independently after reviewing the source. No Eclipse implementation files were copied.

## Verification status

- Source archive inspected and selected module implementations reviewed.
- MegaDav source-level edits inspected for missing `Text` identifiers and balanced delimiters.
- No C++ build or in-game test has been run: a Geode SDK development tree is not available in the current workspace.
