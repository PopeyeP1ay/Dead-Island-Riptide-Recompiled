# Contributing to Riptide Recompiled

Thank you for helping improve the Android and Windows ports. The priority is correct rendering first, followed by measured performance improvements.

## Getting started

- Read [the development roadmap](DEVELOPMENT.md) and [the Android testing guide](docs/ANDROID_TESTING.md).
- Start with [the current rendering investigation](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/issues/1).
- Discuss the proposed change before large renderer rewrites. Source publication and reproducible build instructions are still being prepared.

## Pull requests

Keep changes focused and explain the underlying problem. Preserve existing launcher controls, original game behavior and upstream attribution. Avoid suppressing required draw calls merely to improve reported FPS. Include the revision, device, graphics settings, reproduction steps and before/after evidence. Distinguish correctness fixes from experimental performance options. Where possible, verify behavior against the Xenos reference backend.

## Reporting issues

Use the bug-report template. Include a screenshot or short recording, relevant sanitized logs, device/GPU and Android version, APK version, internal resolution and exact reproduction steps. Report whether the issue also occurs with original-sized secondary targets. For performance reports, note frame time, FPS, temperature and whether recording was active.

## Distribution

Contribute only material you have permission to distribute. Do not include copyrighted game assets, original executables, proprietary generated game code, private signing keys, tokens or personal identifiers. Preserve third-party license notices. No blanket license is asserted over the original game or upstream code.
