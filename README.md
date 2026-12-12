# Dead Island: Riptide — Recompiled

**POPEYEPLAY | Xbox 360 static recompilation for modern platforms**

![Windows](https://img.shields.io/badge/Windows-x64-0078D4?logo=windows)
![Vulkan](https://img.shields.io/badge/Vulkan-Verified-AC162C?logo=vulkan)
![Android](https://img.shields.io/badge/Android-ARM64_experimental-3DDC84?logo=android)
![Status](https://img.shields.io/badge/Development-Early_gameplay-22863A)
![SDK](https://img.shields.io/badge/ReXGlue-0.14.0-555555)

An unofficial project bringing the original Xbox 360 edition of **Dead Island: Riptide (2013)** to modern hardware through static recompilation. The original PowerPC game code is translated into native machine code using ReXGlue, with the Xbox 360 Xenos graphics pipeline translated to modern graphics APIs.

**Windows x64 gameplay has been achieved, including the opening ship level. Android ARM64 now reaches the original menu and early gameplay using NativeXRenderer / DiligentCore Vulkan. Rendering corruption and low frame rates remain unresolved.**

[Android testing guide](docs/ANDROID_TESTING.md) · [Development roadmap](DEVELOPMENT.md) · [Contribute](CONTRIBUTING.md) · [Releases](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/releases) · [Report an issue](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/issues)

## Project status

| Release track | Current state |
| --- | --- |
| Android v0.1 Alpha | APK048 selected for pre-release testing |
| Windows development | Opening level reached |
| Public source | Publication and license review pending |
| Community help | [Rendering and performance investigation #1](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/issues/1) |

## Highlights

- Native Windows x64 execution of recompiled Xbox 360 game code.
- Direct Xenos-to-Vulkan graphics backend; Direct3D 12 also initialized in early testing.
- Original main menu and offline campaign gameplay.
- Keyboard and mouse input through virtual Xbox controller mapping.
- No Steam client, Wine, Winlator or PC streaming required for the tested Windows build.
- Experimental standalone Android ARM64 version with touchscreen controls, game-folder selection and configurable graphics.

## Screenshots

<!-- launcher-screenshot -->
Launcher screenshot pending upload.

## Platform status

| Platform | Architecture | Graphics | Status |
| --- | --- | --- | --- |
| Windows | x86-64 | Vulkan | Opening level playable |
| Windows | x86-64 | Direct3D 12 | Initial rendering verified |
| Android | ARM64 | NativeXRenderer / Vulkan | Early gameplay; flicker and low FPS |

## Verified Windows development build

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

Android now boots and reaches early gameplay on a HONOR X6c (Mali-G52 MC2). The experimental renderer uses NativeXRenderer with DiligentCore Vulkan, alongside the ReXGlue runtime. The launcher includes resolution, filtering, upscaling, threading, caching and other performance controls.

**Help wanted:** intermittent missing/flickering geometry and low FPS remain the primary blockers. Earlier gameplay observations were approximately 1–6 FPS even at 256×144 internal resolution; this is not a controlled benchmark. The 20–30 FPS target is not yet achieved. Device-specific results may vary. APK053 was built, signed and installed; subsequent launcher corrections are development changes, not a verified stable release.

We welcome contributions to render-target ownership, depth/resolve handling, vertex/index upload synchronization, shader translation and safe workload reductions. Source and build material should be published only after review for third-party licenses and proprietary game content.

Follow the [development roadmap](DEVELOPMENT.md) for technical milestones and known limitations.

## Technical architecture

```mermaid
flowchart TD
    A[Original Xbox 360 game input] --> B[ReXGlue static recompilation]
    B --> C[Native ARM64 execution]
    C --> D[NativeXRenderer]
    D --> E[DiligentCore Vulkan]
    E --> F[Android native window]
    G[Android launcher and touch controls] --> C
```

Conceptual overview of the Android development path. This is not a complete build specification.

## Contributing

Renderer developers, Vulkan specialists and Android testers are welcome. See the [contribution guide](CONTRIBUTING.md) and [open issues](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/issues). Please provide reproducible test results rather than unverified performance claims.

## Credits

- **Techland** — original game and engine.
- **Deep Silver** — original publisher.
- **[ReXGlue contributors](https://github.com/rexglue/rexglue-sdk)** — static recompilation SDK, runtime and graphics backends.
- **[NativeXRenderer](https://github.com/ElGuslml/NativeXRenderer)** and DiligentCore contributors — native graphics translation and Vulkan rendering infrastructure.
- **[POPEYEPLAY](https://github.com/PopeyeP1ay)** — Riptide-specific recompilation, control-flow recovery, compatibility work, Android adaptation and testing.

## Disclaimer

This is an independent, unofficial fan development project and is not affiliated with or endorsed by Techland, Deep Silver or Microsoft. All original game assets, trademarks and code belong to their respective rights holders. Third-party components retain their respective licenses.

If you are interested in the Android port, star the repository to follow its development.
