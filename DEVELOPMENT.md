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

## Android ARM64 roadmap

- [ ] Audit ReXGlue runtime and dependencies for Android NDK compatibility
- [ ] Cross-compile the recovered guest code for AArch64
- [ ] Implement Android lifecycle, memory, filesystem and threading support where needed
- [ ] Connect Vulkan presentation to an Android native window and check mobile GPU feature requirements
- [ ] Implement audio and touchscreen controller mapping
- [ ] Build standalone launcher and APK using user-provided game data
- [ ] Validate first frame, main menu and actual gameplay on physical devices
- [ ] Profile performance, targeting 30 FPS where feasible

Initial planned test device: Honor X6c (Mali-G52 MC2). Mobile compatibility and performance have not yet been demonstrated.

## Scope

The opening level is playable in the development build; full campaign compatibility is not yet established. Android is a development target, not an available release. Online multiplayer is not verified. This repository currently documents progress; it does not include the original game or a ready-to-run build.

See [README](README.md) for project overview and credits.
