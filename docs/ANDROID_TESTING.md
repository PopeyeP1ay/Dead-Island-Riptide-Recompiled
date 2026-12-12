# Android testing guide

## Scope

Experimental ARM64 static recompilation of the original 2013 Xbox 360 release. Android gameplay has been reached; rendering and performance remain under investigation. The intended first public candidate is development APK048, subject to final testing and redistribution review. This page is not a claim that an APK is currently available.

## Installation overview

1. Check the [Releases page](https://github.com/PopeyeP1ay/Dead-Island-Riptide-Recompiled/releases) for a published, authorized build.
2. Use legally obtained original Xbox 360 game data. PC and Definitive Edition data are not interchangeable.
3. Install the APK from the project release, if available.
4. Open **Game Files Management** and select the extracted game folder using the launcher. Follow the on-screen requirements.
5. Open **Graphics & Performance**, choose a conservative preset, then press **Play**. Changes apply on the next launch.

Do not uninstall a working development APK just to downgrade: app-managed data may be deleted. Back up saves and game files before changing builds.

## Conservative test profile

| Option | Starting point |
| --- | --- |
| Graphics preset | Ultra Low |
| Internal resolution | 256 × 144 or 320 × 180 |
| Upscaling | Bilinear |
| Anisotropic filtering | Off |
| Secondary target scaling | Off for correctness comparison |
| Threaded rendering | On |
| Read buffers at draw time | On for baseline; compare separately |
| Persistent shader/pipeline cache | On |
| Reuse texture bindings | Off for baseline |
| Pixel shader specialization | Off for baseline |
| Detailed GPU pass logging | Off except targeted diagnostics |
| Performance overlay | On |

These are diagnostic starting values, not a proven optimal configuration. Change one option at a time. Let a hot device cool before repeating tests.

## Compatibility

| Device | GPU | Result |
| --- | --- | --- |
| HONOR X6c | Mali-G52 MC2 | Original menu and early gameplay reached; intermittent flicker and low FPS |

Other devices are not yet verified. A faster GPU may help but does not guarantee compatibility. Report results using the issue template.

## Release checklist

- [ ] APK identity, signing and installation verified
- [ ] Original launcher, game folder selection and saved settings
- [ ] Main menu and new game
- [ ] Touchscreen movement, aiming and actions
- [ ] Audio, saves, relaunch and lifecycle
- [ ] Same-scene FPS and rendering comparison
- [ ] Known limitations documented
- [ ] Distribution rights and third-party notices reviewed
