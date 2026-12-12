# Development status

**Project:** Dead Island: Riptide — Recompiled / POPEYEPLAY  
**Baseline:** Xbox 360 version, ReXGlue SDK 0.14.0

## Verified milestones — December 10, 2026

| Checkpoint | Result |
| --- | --- |
| Recomp001–002 | Native Windows x64 executable built; original engine and graphics initialized. Repeatable illegal-instruction crash identified. |
| Recomp003 | Recovered all 80 destinations of an original PowerPC jump table. Runtime trace confirmed that case 72 was missing from the generated switch. |
| Recomp004 | Manifest override restored the switch control flow; title screen reached and clean exit observed. |
| Recomp005 | Xenos-to-Vulkan backend initialized on RTX 4060 Ti; 1920×1080 swapchain created. Main menu, keyboard/mouse input and playable opening ship level subsequently reported by the developer. |

The affected guest function was `0x83094AD8`; the recovered indirect branch was at `0x83094D94`. The correction uses the original table destinations rather than suppressing the illegal-instruction trap.

## Windows follow-up

- [x] Original engine startup and title screen
- [x] Main menu and offline campaign entry
- [x] Keyboard/mouse controller mapping
- [x] Opening ship level gameplay
- [ ] Extended campaign, save/load and audio verification
- [ ] Performance benchmarks and compatibility testing on other GPUs
- [ ] Document reproducible local builds and publish distributable project files

## Android ARM64 roadmap — December 12, 2026

| Milestone | Status |
| --- | --- |
| Android NDK cross-compilation | ARM64 APK built |
| Native window and Vulkan initialization | Achieved |
| NativeXRenderer / DiligentCore integration | Early gameplay reached |
| Launcher, folder management and touchscreen controls | Implemented; further validation needed |
| APK048 | Intended first alpha candidate; final testing pending |
| APK049–055 | Experimental renderer and launcher changes; not the selected release baseline |
| Correct flickering / missing geometry | Open |
| Stable 20–30 FPS where hardware permits | Target, not achieved |

### Current priorities

- [x] Reach original main menu on Android
- [x] Reach early campaign gameplay on physical hardware
- [x] Add graphics presets, resolution and performance controls
- [ ] Verify release candidate, audio, controls, saves and lifecycle
- [ ] Diagnose render-target aliasing, depth/resolve and draw-state discrepancies
- [ ] Profile CPU and Vulkan workload using a consistent gameplay scene
- [ ] Validate actual engine-level graphics reductions
- [ ] Review distributable source and dependency licenses
- [ ] Document reproducible builds and broaden GPU compatibility

Test device: HONOR X6c (Mali-G52 MC2). Earlier gameplay was approximately 1–6 FPS even at 256×144, with flickering. These are observations, not controlled benchmark results.

See [issue #1](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/issues/1) for the active renderer investigation.

## Scope

The opening level is playable in the development build; full campaign compatibility is not yet established. Android has reached early gameplay; a public APK release is pending final testing and redistribution review. Online multiplayer is not verified. This repository currently documents progress; it does not include the original game or a ready-to-run build.

See [README](README.md) for project overview and credits.
