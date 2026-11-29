# Fling a Thing

An unofficial native reconstruction of Big Blue Bubble's Fling a Thing, based on the surviving iOS 1.0 IPA. The goal is portable C++ using [HydraLegacy](https://github.com/mlnitoon2/HydraLegacy).

## Current progress

![Estimated reimplementation](https://img.shields.io/badge/reimplemented-30%25-blue)

**Estimated game reconstruction: 30% (Pass 10).** This is a provisional behavior estimate, not binary instruction coverage. The first native implementation covers a bounded drag/fling, shot accounting (original default: 10), bubble collection, basic level advancement, and a minimal title/game/game-over shell using original art. Movement constants, bubble layouts, score values and screen transitions are approximations. Pass 2 connects the original Rev0 movingtitle.bin to the Android title preview, uses original Play button atlas frames, and moves packed frame decoding to HydraLegacy. HydraLegacy also supports early named sprite catalogs and menu texture mappings. Pass 3 connects a native MenuRedux title host and original Lua events on Android through a software framebuffer, with an asynchronous asset extractor and provisional game callbacks. Store, feeding, character/world selection and full settings persistence remain incomplete; device behavior is unverified. Pass 4 decodes the original 287-entry localization directory and the early store BIN, connects original character/world item prices and labels to Lua, and enables direct menu indexing. Pass 5 implements local star purchases and sequential power-up ownership, persistent audio preferences and selection, and uses selected original character art, world music and extra-shot upgrades in the gameplay preview. The portable save format is new, not the original iOS format. Pass 6 adds an initial fruit collection and feeding loop, persisted per-character hunger, and star rewards. Original scripts establish a hunger cap of 50; placement, score and one-star-per-fruit conversion are provisional. Pass 7 decodes all three original world pattern tables (748 placements) and seven legacy patterns, uses native Hydra PVR decoding for original backgrounds, loads world-specific music from the data, and adds upward scrolling through the three original 320-pixel background strips. Movement fields and progression mapping are inferred; exact geometry and real-money purchases remain incomplete. Asset staging validates uncompressed contents, so locally recreated ZIP files work. Pass 8 adds an initial platform-climbing/free-shot mechanic, original HUD atlas and bitmap-number rendering, state-dependent player frames and overlapping original gameplay sound playback. Platform placement, animation group mapping and HUD alignment are provisional. The binary sprite-frame parser reads the original player frame timings; state-to-animation mapping is still provisional. Original physics, full animations, MenuRedux, world generation, feeding, store and save format are not yet restored. Pass 9 addresses a device-reported Android 16 native Lua GC abort at menu initialization. The fetched Lua 5.1.4 runtime uses a bounded weak-mode scan, retaining garbage collection and Android FORTIFY. The original title animation remains enabled. Repeated startup and loop tests were added; the device fix is not yet independently verified.

The original executable is ARMv6/ARMv7 Mach-O and uses Hydra, including Box2D-backed physics, Lua/SWIG and MenuRedux. See [binary findings](docs/REVERSE_ENGINEERING.md).

Pass 10 corrects early AE composition anchoring, supplies optional image-button text defaults, interprets early text alignment, and adds a full-screen responsive menu viewport with portrait and landscape support. Gameplay retains the original portrait physics field in landscape; menus use the whole viewport. Device layout verification remains pending.

## Build

See [build instructions](docs/BUILDING.md). The Android workflow is configured to stage a root `assets.zip` and build an ARM64 APK. Upload either assets.zip or both assets.zip.part01 and assets.zip.part02 to the repository root; CI reconstructs and validates the split archive. The formatting job uses clang-format 18 for tracked C/C++ and Java before the build. [Build logs](https://github.com/mlnitoon2/FlingaThing/actions/workflows/android.yml).

## Layout

- `include/game/`, `src/`: portable game reconstruction.
- `android/`: Android host.
- `assets/`: original data, imported locally.
- `evidence/`: verified binary facts.
- `tools/`: reproducible IPA inspection and asset staging.
- `tests/`: behavior checks.

This is not original source code or an official release. Do not redistribute original assets without appropriate permission.
