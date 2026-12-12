#!/usr/bin/env bash
set -euo pipefail

ROOT=/mnt/e/DeadIslandRiptideXbox360
ART="${ART:-$ROOT/MobileRenderer/Build/GameAPK001/Package033}"
SRC="$ROOT/Android/Source/APK026"
BASE="$ROOT/Android/Build/APK031/DeadIslandRiptide-Android031.apk"
SDKOUT="$ROOT/Tools/rexglue-sdk/out/android-arm64"
ENGINE="$ROOT/MobileRenderer/Build/GameAPK001/lib/arm64-v8a/libRiptide.so"
TOOLS=/mnt/e/AndroidDev/LinuxTools/AndroidSDK
BT="$TOOLS/build-tools/34.0.0"
PLATFORM="$TOOLS/platforms/android-35/android.jar"
KEY="${RIPTIDE_KEYSTORE:?Supply your own signing keystore}"
VERSION_CODE="${VERSION_CODE:-33}"
VERSION_NAME="${VERSION_NAME:-0.1-dev033-mobilerenderer}"
APK_NAME="${APK_NAME:-MobileRenderer001-v33.apk}"
APK_OUT="$ART/$APK_NAME"

mkdir -p "$ART/classes" "$ART/dex" "$ART/native"
cp "$SRC/AndroidManifest.xml" "$ART/AndroidManifest.xml"
if (( VERSION_CODE >= 45 )); then
  sed -i 's/android:name=".RiptideActivity" /android:name=".RiptideActivity" android:launchMode="singleTop" /' "$ART/AndroidManifest.xml"
fi
sed -i -e "s/android:versionCode=\"26\"/android:versionCode=\"$VERSION_CODE\"/" \
       -e "s/android:versionName=\"0.1-dev026\"/android:versionName=\"$VERSION_NAME\"/" \
       "$ART/AndroidManifest.xml"

"$BT/aapt2" compile --dir "$SRC/res" -o "$ART/resources.zip"
find "$SRC/java/org" "$ROOT/MobileRenderer/Android/game" -name '*.java' -print | sort > "$ART/sources.txt"
javac -encoding UTF-8 --release 8 -classpath "$PLATFORM" \
  -d "$ART/classes" @"$ART/sources.txt"
jar cf "$ART/classes.jar" -C "$ART/classes" .
"$TOOLS/cmdline-tools/latest/bin/d8" --lib "$PLATFORM" --min-api 29 \
  --output "$ART/dex" "$ART/classes.jar"
"$BT/aapt2" link -I "$PLATFORM" --manifest "$ART/AndroidManifest.xml" \
  -A "$SRC/assets" -o "$ART/Riptide-unsigned.apk" "$ART/resources.zip"

controls="$SRC/controls.c"
if (( VERSION_CODE >= 46 )); then
  unzip -q -o "$BASE" 'lib/arm64-v8a/*.so' -x 'lib/arm64-v8a/librexgpu-xenos-*.so' -d "$ART/native"
  controls="$ART/native_controls.c"
  sed '/JNI(presentCount)/d' "$SRC/controls.c" > "$controls"
else
  unzip -q -o "$BASE" 'lib/arm64-v8a/*.so' -d "$ART/native"
fi
for library in "$SDKOUT"/librex*.so; do
  name=$(basename "$library")
  if [[ -f "$ART/native/lib/arm64-v8a/$name" ]]; then
    cp "$library" "$ART/native/lib/arm64-v8a/$name"
  fi
done
cp "$ENGINE" "$ART/native/lib/arm64-v8a/libRiptide.so"
NDKBIN=/mnt/e/AndroidTools/NDK30-Clean/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/bin
LIB="$ART/native/lib/arm64-v8a"
"$NDKBIN/aarch64-linux-android29-clang" -O2 -shared -fPIC -Wl,--no-undefined \
  -I"$ROOT/Tools/rexglue-sdk/thirdparty/sdl3/include" "$controls" \
  "$ROOT/MobileRenderer/Android/game/frame_counter.c" -L"$LIB" -lSDL3 -llog -ldl \
  -o "$LIB/libRiptideControls.so"
# Retain the original binaries and symbol information in the build tree.
"$NDKBIN/llvm-strip" --strip-debug "$LIB"/librex*.so "$LIB/libRiptide.so"
if (( VERSION_CODE >= 44 && VERSION_CODE < 46 )); then
  grep -aFq '[RIPTIDE044]' "$LIB/librexgpu-xenos-vulkan.so" &&
  grep -aFq 'GPU timestamp profiling enabled' "$LIB/librexgpu-xenos-vulkan.so" || {
    echo "Stale Xenos library. Build rexgpu-xenos-vulkan explicitly before packaging." >&2
    exit 1
  }
fi
if (( VERSION_CODE == 45 )); then
  grep -aFq '[RIPTIDE045] Xenos Vulkan driver cache' "$LIB/librexgpu-xenos-vulkan.so"
fi
if (( VERSION_CODE >= 46 )); then
  if compgen -G "$LIB/librexgpu-xenos-*.so" >/dev/null; then
    echo "Choose a clean NativeX-only package directory" >&2
    exit 1
  fi
  grep -aFq 'riptide_rendered_frames' "$LIB/libRiptide.so"
fi
(cd "$ART/native" && zip -q -0 -X -r "$ART/Riptide-unsigned.apk" lib/arm64-v8a)
(cd "$ART/dex" && zip -q -X "$ART/Riptide-unsigned.apk" classes.dex)

"$BT/zipalign" -p -f 4 "$ART/Riptide-unsigned.apk" "$ART/Riptide-aligned.apk"
"$BT/apksigner" sign --ks "$KEY" --ks-key-alias androiddebugkey \
  --ks-pass "${RIPTIDE_KS_PASS:?Supply signing password source}" --key-pass "${RIPTIDE_KEY_PASS:?Supply key password source}" \
  --out "$APK_OUT" "$ART/Riptide-aligned.apk"
"$BT/apksigner" verify --verbose "$APK_OUT"
"$BT/zipalign" -c -v 4 "$APK_OUT"
sha256sum "$APK_OUT"
unzip -l "$APK_OUT" | grep 'lib/arm64-v8a/.*\.so'
