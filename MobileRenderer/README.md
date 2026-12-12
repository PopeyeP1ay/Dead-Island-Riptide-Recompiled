# MobileRenderer V1

An isolated Android ARM64 renderer experiment for Dead Island Riptide. Existing APK031/APK032 and the ReXGlue Xenos renderer remain the fallback. This does not recreate or modify the game.

## Source layout

- NativeXRenderer 0.12.1 is reused directly from `Tools/NativeXRenderer-Experimental` through `MOBILE_RENDERER_NATIVE_X_SOURCE`; the Android build output remains under `MobileRenderer/Build`.
- `thirdparty/SDL2-2.32.10` is the official SDL2 release tag `release-2.32.10`.
- DiligentCore remains the existing NativeXRenderer submodule at `thirdparty/NativeXRenderer-Experimental/thirdparty/diligent-core`.
- `include/mobile_renderer` and `src` contain Android `ANativeWindow` lifetime and surface-generation primitives. SDL2 and the existing ReXGlue SDL3 runtime use separate APK/JNI owners during Phase 1.

## Build order

1. Build SDL2 2.32.10 as an Android `arm64-v8a` shared library in `Build/SDL2-arm64` using COD-Nativ and the existing Android NDK r30.
2. Configure a separate ARM64 integration build with the ReXGlue 0.14.0 SDK target first, then add this directory to build NativeXRenderer and DiligentCore Vulkan. No configuration points at `Android/Build/SDK004` for writes.
3. Resolve SDK API migration and Android-only compile failures in the experimental source. Build an SDL2 Android foundation APK that creates a Diligent Vulkan swapchain on the current `ANativeWindow`, uploads a small checker texture, draws it, accepts touch events, and logs pause/resume and surface generations. Current status: the full static NativeXRenderer ARM64 target and foundation APK build; the foundation has been checked on the Honor X6c, including selecting its card from Android Overview.
4. Only after that foundation is correct, add the Riptide XDK call profile/hooks and run the original engine with `gpu.driver=native` behind an explicit experimental launcher option. Keep Xenos selectable.

## Current scope boundary

`NativeXRenderer` has a useful direct-host-target/resolve registry and keeps the guest PM4 command processor for synchronization. It assumes a game-specific XDK profile and still needs further runtime validation on Android. Its existing `src/device.cpp` constructs DiligentCore's Android `NativeWindow` from the passed SDL window, and the full static target compiles for ARM64. Device/swapchain recreation has only been exercised in the foundation app; the renderer driver itself is not linked into the game. ReXGlue 0.14's translator uses integer/static resolution scales, while NativeXRenderer computes fractional output-fit and per-target scales, so that compatibility needs a coordinate-preserving design before engine integration. No game function addresses have been accepted as correct yet.

