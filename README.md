# Dead Island: Riptide — Recompiled

**POPEYEPLAY | Xbox 360 static recompilation for modern platforms**

![Windows](https://img.shields.io/badge/Windows-x64-0078D4?logo=windows)
![Vulkan](https://img.shields.io/badge/Vulkan-Verified-AC162C?logo=vulkan)
![Android](https://img.shields.io/badge/Android-ARM64_in_development-3DDC84?logo=android)
![Status](https://img.shields.io/badge/Development-Early_gameplay-22863A)
![SDK](https://img.shields.io/badge/ReXGlue-0.14.0-555555)

An unofficial project bringing the original Xbox 360 edition of **Dead Island: Riptide (2013)** to modern hardware through static recompilation. The original PowerPC game code is translated into native machine code using ReXGlue, with the Xbox 360 Xenos graphics pipeline translated to modern graphics APIs.

**Windows x64 gameplay has been achieved, including the opening ship level. Android ARM64 with Vulkan is the next major target.**

[Development roadmap](DEVELOPMENT.md) · [Releases](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/releases) · [Report an issue](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/issues)

## Highlights

- Native Windows x64 execution of recompiled Xbox 360 game code.
- Direct Xenos-to-Vulkan graphics backend; Direct3D 12 also initialized in early testing.
- Original main menu and offline campaign gameplay.
- Keyboard and mouse input through virtual Xbox controller mapping.
- No Steam client, Wine, Winlator or PC streaming required for the tested Windows build.
- Planned standalone Android ARM64 version with touchscreen controls.

## Platform status

| Platform | Architecture | Graphics | Status |
| --- | --- | --- | --- |
| Windows | x86-64 | Vulkan | Opening level playable |
| Windows | x86-64 | Direct3D 12 | Initial rendering verified |
| Android | ARM64 | Vulkan | Planned / in development |

## Verified development build

| Item | Result |
| --- | --- |
| Original game | Xbox 360, Dead Island: Riptide |
| SDK | ReXGlue 0.14.0 |
| Test GPU | NVIDIA GeForce RTX 4060 Ti |
| Vulkan swapchain | 1920 × 1080 |
| Startup crash | Resolved by recovering an original 80-entry jump table |
| Gameplay | Main menu and opening ship level tested |
| Latest milestone | December 10, 2026 |

The full campaign, audio, save/load behavior, multiplayer and additional hardware configurations still require testing.

## Availability and requirements

This repository currently contains project documentation. A public downloadable build and full build instructions are not yet available.

The project requires original Xbox 360 game data from a legally obtained copy. PC-version game files are not interchangeable with the Xbox 360 input used for this project. Original copyrighted game files and recompiled game binaries are not distributed here.

### Development-build launch example (Windows)

For an already compiled local development build, run from the directory containing Riptide.exe and its runtime DLLs in PowerShell:

```powershell
.\Riptide.exe "--game_data_root=E:\Path\To\Xbox360GameFiles" "--gpu.driver=vulkan" "--hid.mnk_mode=true" "--hid.mnk_mouse=true" "--hid.mnk_passthrough=false" "--hid.keybind_left_shoulder=1,J" "--hid.keybind_right_shoulder=3,H"
```

Replace the example path with the extracted original Xbox 360 game directory. Select Single Player in the game's online options to test the offline campaign.

### Keyboard and mouse

The tested development configuration maps keyboard and mouse input to Xbox controller actions. Start with Enter or X, confirm with Space (A), and use WASD and mouse movement for movement and camera control. The launch example explicitly binds LB to 1/J and RB to 3/H.

## Android ARM64

The Android version will build on the working recompilation and recovered control flow. The goal is a standalone ARM64 APK with native Vulkan presentation, touchscreen controls, configurable settings and a game folder picker. The initial performance target is 30 FPS where hardware permits; no Android performance result or compatibility claim has been established yet.

Follow the [development roadmap](DEVELOPMENT.md) for technical milestones and known limitations.

## Credits

- **Techland** — original game and engine.
- **Deep Silver** — original publisher.
- **[ReXGlue contributors](https://github.com/rexglue/rexglue-sdk)** — static recompilation SDK, runtime and graphics backends.
- **[POPEYEPLAY](https://github.com/PopeyeP1ay)** — Riptide-specific recompilation, control-flow recovery, compatibility work, testing and planned Android adaptation.

## Disclaimer

This is an independent, unofficial fan development project and is not affiliated with or endorsed by Techland, Deep Silver or Microsoft. All original game assets, trademarks and code belong to their respective rights holders. Third-party components retain their respective licenses.

If you are interested in the Android port, star the repository to follow its development.
