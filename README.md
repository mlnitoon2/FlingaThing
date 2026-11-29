# Fling a Thing

An unofficial native reconstruction of Big Blue Bubble's Fling a Thing, based on the surviving iOS 1.0 IPA. The goal is portable C++ using [HydraLegacy](https://github.com/mlnitoon2/HydraLegacy).

## Current progress

![Estimated reimplementation](https://img.shields.io/badge/reimplemented-6%25-blue)

**Estimated game reconstruction: 6% (Pass 1).** This is a provisional behavior estimate, not binary instruction coverage. The first native implementation covers a bounded drag/fling, shot accounting (original default: 10), bubble collection, basic level advancement, and a minimal title/game/game-over shell using original art. Movement constants, bubble layouts, score values and screen transitions are approximations. The binary sprite-frame parser reads the original player frame timings; state-to-animation mapping is still provisional. Original physics, full animations, MenuRedux, world generation, feeding, store and save format are not yet restored. No Android device run has been verified.

The original executable is ARMv6/ARMv7 Mach-O and uses Hydra, including Box2D-backed physics, Lua/SWIG and MenuRedux. See [binary findings](docs/REVERSE_ENGINEERING.md).

## Build

See [build instructions](docs/BUILDING.md). The Android workflow is configured to stage a root `assets.zip` and build an ARM64 APK. The archive must be uploaded separately; the source-only commit does not include it. [Build logs](https://github.com/mlnitoon2/FlingaThing/actions/workflows/android.yml).

## Layout

- `include/game/`, `src/`: portable game reconstruction.
- `android/`: Android host.
- `assets/`: original data, imported locally.
- `evidence/`: verified binary facts.
- `tools/`: reproducible IPA inspection and asset staging.
- `tests/`: behavior checks.

This is not original source code or an official release. Do not redistribute original assets without appropriate permission.
