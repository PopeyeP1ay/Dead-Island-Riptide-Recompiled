# Android development source snapshot

This is a source candidate export of the current local working tree, including changes after APK048 where present. It is **not** a verified exact reconstruction of the APK048 release candidate. The source export has not been independently built from a clean checkout.

Original game archives, XEX files, generated guest code, APKs, binary libraries, signing keys, and caches are excluded. Launcher artwork is included only when explicitly selected for rights review. Obtain original Xbox 360 game input lawfully; regenerate the game code locally. Supply or recreate missing authorized resources and upstream dependency inputs.

## Build notes

The development toolchain used Android NDK r30, CMake 3.31.8, Android SDK platform 35, build-tools 34.0.0 and a Java compiler targeting Java 8. The Android build used `arm64-v8a` and API 29. Configure the Android project with `RIPTIDE_BUILD_NATIVE_X_EXPERIMENT=ON` and `POPEYE_RIPTIDE_ANDROID=ON`; consult included CMake files for other required options.

The known local build targets are `native_x_renderer` and `RiptideAndroid`. NativeX is linked into `libRiptide.so`; modified SDK shared libraries must be rebuilt separately as required. The historical packaging script expects an earlier locally built APK031 for runtime libraries, Android/Source/APK026 resources, the rebuilt engine and SDK libraries. That dependency and hardcoded local paths still need removal before a clean public build is possible. Supply your own signing key and signing-password sources via environment variables; do not commit them.

## Dependency revisions (where independently detected)

- `Tools/NativeXRenderer-Experimental`: `fd9ef9a2ab0c57566b4733591a45ac03ec7d7e0c` (working tree may differ)
```text
074060cfd1db73064d7a18cf40df86af6531520c thirdparty/diligent-core (074060c)
 f11ba9f0b21ba8fc15153d50a2a1ae31ab1cf8f7 thirdparty/diligent-core/ThirdParty/SPIRV-Cross (vulkan-sdk-1.4.363.0)
 496543121ce6419f23d6fa5d7194ba66c36212d2 thirdparty/diligent-core/ThirdParty/SPIRV-Headers (v2026.08.0-2-g4965431)
 ef96ed763b43b59b33b31b362f09a02b729fa1c9 thirdparty/diligent-core/ThirdParty/SPIRV-Tools (v2022.4-1347-gef96ed76)
 6802bb4733b63ed5efd3adb308a6c885ef180ea1 thirdparty/diligent-core/ThirdParty/Vulkan-Headers (v1.4.363)
 e1b562a8bed273a02f30b59b66a5d499793cede5 thirdparty/diligent-core/ThirdParty/glslang (11.1.0-1566-ge1b562a8)
 988ea2c1798de7779f656df2281dd36d6039a17a thirdparty/diligent-core/ThirdParty/googletest (release-1.8.0-3743-g988ea2c1)
 54fc0d7a72887cbfc5b030d26897b2b40ac53fb8 thirdparty/diligent-core/ThirdParty/volk (vulkan-sdk-1.4.363.0)
 680bf463fa1ca0461b9a7c2dab7556e1f54cf4cf thirdparty/diligent-core/ThirdParty/xxHash (diligent-v2.5.6-366-g680bf46)
```
- `Tools/rexglue-sdk`: `54dc932a01b044847f022810a6abbb9d4f8ca4d4` (working tree may differ)
```text
0604b464c7cb4ebc94940cf1f324a3b26b87717c thirdparty/FFmpeg (remotes/origin/xenia-ffmpeg-canary-full)
 9fbc2a782ee3f8a4db64e7d991e23da75e893f44 thirdparty/Vulkan-Headers (v1.4.367)
 0f1a757da579831283413295cc7f3b47eb521c77 thirdparty/VulkanMemoryAllocator (v2.1.0-1073-g0f1a757)
 88abf9bf325c798c33f54f6b9220ef885b267f4f thirdparty/catch2 (v3.12.0)
 bfffd37e1f804ca4fae1caae106935791696b6a9 thirdparty/cli11 (v1.7.1-618-gbfffd37)
 088094585aee1694cdeef9a9330d29d14aef9203 thirdparty/excrypt (heads/master)
 f4f1d8a352ca1908943aea2ad8c54b39b4879080 thirdparty/glslang (8.13.3743-252-gf4f1d8a3)
 6d910d5487d11ca567b61c7824b0c78c569d62f0 thirdparty/imgui (v1.62-5055-g6d910d548)
 7d1b4600b68595085a949743331c2e5673f511ea thirdparty/inja (v3.5.0)
 305907723a4e7ab2018e58040059ffb5e77db837 thirdparty/libmspack (v1.11)
 147a8ee32dbf9ac02f3794964490687b6bbda1bc thirdparty/sdl3 (release-3.4.14)
 71fd833d9666141edcd1d3c109a80e228303d8d7 thirdparty/simde (v0.8.2)
 da8f73412998e4f1adf1100dc187533a51af77fd thirdparty/simde/test/munit (v0.2.0-37-gda8f734)
 79524ddd08a4ec981b7fea76afd08ee05f83755d thirdparty/spdlog (v1.2.1-2548-g79524ddd)
 deff9ab509341f264addbd3c8ada533678591905 thirdparty/tlsf (heads/master)
 30172438cee64926dc41fdd9c11fb3ba5b2ba9de thirdparty/tomlplusplus (v3.4.0)
 05cceee0df3b8d7c6fa87e9638af311dbabc63cb thirdparty/tracy (v0.13.1)
 e626a72bc2321cd320e953a0ccf1584cad60f363 thirdparty/xxHash (v0.8.3)
```
- `MobileRenderer/thirdparty/SDL2-2.32.10`: `5d249570393f7a37e037abf22cd6012a4cc56a71` (working tree may differ)

Preserve all upstream licenses. No license is claimed over proprietary game code. See CONTRIBUTING.md and issue #1 for reporting fixes.
