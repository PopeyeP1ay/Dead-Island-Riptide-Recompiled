#!/usr/bin/env bash
set -euo pipefail

ROOT=/mnt/e/DeadIslandRiptideXbox360
OUT="$ROOT/MobileRenderer/Build/APK001"
BUILD="$ROOT/MobileRenderer/Build/Riptide-Android-arm64"
TOOLS=/mnt/e/AndroidDev/LinuxTools/AndroidSDK/build-tools/34.0.0
ANDROID_JAR=/mnt/e/AndroidDev/LinuxTools/AndroidSDK/platforms/android-35/android.jar
R8_JAR=/mnt/e/AndroidDev/LinuxTools/AndroidSDK/cmdline-tools/latest/lib/r8.jar
JDK=/mnt/e/AndroidDev/LinuxTools/JDK21
SDL_JAVA="$ROOT/MobileRenderer/thirdparty/SDL2-2.32.10/android-project/app/src/main/java"
MANIFEST="$ROOT/MobileRenderer/Android/AndroidManifest.xml"
KEYSTORE="$ROOT/Android/Keys/riptide-debug.jks"
MAIN_SO="$BUILD/mobile-renderer/Android/libmain.so"
SDL_SO="$ROOT/MobileRenderer/Build/SDL2-arm64/libSDL2.so"
export JAVA_HOME="$JDK"
export PATH="$JDK/bin:$PATH"

: "${MOBILE_RENDERER_STORE_PASS:?set MOBILE_RENDERER_STORE_PASS for signing}"
: "${MOBILE_RENDERER_KEY_PASS:?set MOBILE_RENDERER_KEY_PASS for signing}"
test -f "$MAIN_SO"
test -f "$SDL_SO"
test -f "$R8_JAR"
test -f "$KEYSTORE"
test ! -e "$OUT/MobileRenderer001.apk"
CLASS_OUT="$OUT/java/classes-mobile7"
DEX_OUT="$OUT/dex-mobile7"
mkdir -p "$CLASS_OUT" "$OUT/java/generated" "$DEX_OUT" "$OUT/stage/lib/arm64-v8a"

mapfile -d '' JAVA_SOURCES < <(find "$SDL_JAVA/org/libsdl/app" -name '*.java' -print0)
JAVA_SOURCES+=("$ROOT/MobileRenderer/Android/java/com/popeyeplay/mobilerenderer/MobileRendererActivity.java")
"$JDK/bin/javac" --release 8 -g:none -classpath "$ANDROID_JAR" -d "$CLASS_OUT" "${JAVA_SOURCES[@]}"
"$JDK/bin/jar" cf "$OUT/java/classes-mobile7.jar" -C "$CLASS_OUT" .
"$JDK/bin/java" -cp "$R8_JAR" com.android.tools.r8.D8 \
  --lib "$ANDROID_JAR" --min-api 29 --output "$DEX_OUT" "$OUT/java/classes-mobile7.jar"

"$TOOLS/aapt2" link --manifest "$MANIFEST" -I "$ANDROID_JAR" \
  --min-sdk-version 29 --target-sdk-version 35 \
  --version-code 1 --version-name MobileRenderer001 \
  --java "$OUT/java/generated" -o "$OUT/base-res.apk"
cp "$OUT/base-res.apk" "$OUT/unsigned.apk"
cp "$DEX_OUT/classes.dex" "$OUT/stage/classes.dex"
cp "$MAIN_SO" "$OUT/stage/lib/arm64-v8a/libmain.so"
cp "$SDL_SO" "$OUT/stage/lib/arm64-v8a/libSDL2.so"
if readelf -d "$MAIN_SO" | grep -q 'Shared library: \[libc++_shared.so\]'; then
  NDK_CXX=/mnt/e/AndroidTools/NDK30-Clean/android-ndk-r30/toolchains/llvm/prebuilt/linux-x86_64/sysroot/usr/lib/aarch64-linux-android/libc++_shared.so
  test -f "$NDK_CXX"
  cp "$NDK_CXX" "$OUT/stage/lib/arm64-v8a/libc++_shared.so"
fi
(cd "$OUT/stage" && zip -0 -X "$OUT/unsigned.apk" classes.dex lib/arm64-v8a/* && \
  "$TOOLS/zipalign" -p -f 4 "$OUT/unsigned.apk" "$OUT/aligned.apk")
"$TOOLS/zipalign" -c -p 4 "$OUT/aligned.apk"
"$TOOLS/apksigner" sign --ks "$KEYSTORE" --ks-key-alias androiddebugkey \
  --ks-pass "env:MOBILE_RENDERER_STORE_PASS" --key-pass "env:MOBILE_RENDERER_KEY_PASS" \
  --out "$OUT/MobileRenderer001.apk" "$OUT/aligned.apk"
"$TOOLS/apksigner" verify --verbose --print-certs "$OUT/MobileRenderer001.apk"
"$TOOLS/aapt" dump badging "$OUT/MobileRenderer001.apk" | head -n 5
sha256sum "$OUT/MobileRenderer001.apk"
