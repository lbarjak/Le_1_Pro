#!/usr/bin/env bash
# Deterministic host-only build of the minimal native C colour-test APK.
# No ADB, no device access. Outputs stay in the private build directory.
set -euo pipefail
umask 077

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SDK_ROOT="${LE1PRO_ANDROID_SDK:-$HOME/.local/share/le1pro-android-sdk/sdk}"
NDK_DIR="${LE1PRO_ANDROID_NDK:-$SDK_ROOT/ndk/26.3.11579264}"
BUILD_TOOLS="${LE1PRO_BUILD_TOOLS:-$SDK_ROOT/build-tools/28.0.3}"
PLATFORM_JAR="${LE1PRO_ANDROID_JAR:-$SDK_ROOT/platforms/android-21/android.jar}"
BUILD_DIR="${LE1PRO_COLOR_BUILD:-$SCRIPT_DIR/build}"
NDK_BIN="$NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/bin"
PACKAGE="hu.barjak.le1pro.colortest"

for f in "$NDK_BIN/aarch64-linux-android21-clang" "$NDK_BIN/armv7a-linux-androideabi21-clang" \
         "$BUILD_TOOLS/aapt2" "$BUILD_TOOLS/zipalign" "$BUILD_TOOLS/apksigner" \
         "$BUILD_TOOLS/aapt" "$PLATFORM_JAR"; do
    if [ ! -e "$f" ]; then
        echo "missing required build component: $f" >&2
        exit 2
    fi
done

mkdir -p "$BUILD_DIR/lib/arm64-v8a" "$BUILD_DIR/lib/armeabi-v7a" "$BUILD_DIR/tests"
chmod 700 "$BUILD_DIR"
rm -rf "$BUILD_DIR/lib" "$BUILD_DIR/tests" "$BUILD_DIR/APK" "$BUILD_DIR/unsigned.apk" \
    "$BUILD_DIR/unsigned-raw.apk" "$BUILD_DIR/aligned.apk" "$BUILD_DIR/le1pro-colortest.apk"
mkdir -p "$BUILD_DIR/lib/arm64-v8a" "$BUILD_DIR/lib/armeabi-v7a" "$BUILD_DIR/tests"

# Host-only pure logic/stride/invalid-buffer tests.
if command -v cc >/dev/null 2>&1; then
    cc -std=c11 -O2 -Wall -Wextra -Werror -I"$SCRIPT_DIR" \
        "$SCRIPT_DIR/tests/test_fill.c" "$SCRIPT_DIR/fill.c" -o "$BUILD_DIR/tests/test_fill"
    "$BUILD_DIR/tests/test_fill"
fi

CFLAGS=(-std=c11 -O2 -fPIC -Wall -Wextra -Werror -I"$SCRIPT_DIR")

# arm64-v8a and armeabi-v7a API 21 shared libraries (no C++ runtime).
"$NDK_BIN/aarch64-linux-android21-clang" "${CFLAGS[@]}" -shared \
    "$SCRIPT_DIR/colortest.c" "$SCRIPT_DIR/fill.c" -landroid -llog \
    -Wl,--no-undefined -Wl,-z,relro,-z,now \
    -o "$BUILD_DIR/lib/arm64-v8a/libcolortest.so"
"$NDK_BIN/armv7a-linux-androideabi21-clang" "${CFLAGS[@]}" -shared \
    "$SCRIPT_DIR/colortest.c" "$SCRIPT_DIR/fill.c" -landroid -llog \
    -Wl,--no-undefined -Wl,-z,relro,-z,now \
    -o "$BUILD_DIR/lib/armeabi-v7a/libcolortest.so"

# Manifest-only APK (no Java code, no resources, no permissions).
"$BUILD_TOOLS/aapt2" link \
    -o "$BUILD_DIR/unsigned-raw.apk" \
    --manifest "$SCRIPT_DIR/AndroidManifest.xml" \
    -I "$PLATFORM_JAR" \
    --min-sdk-version 21 --target-sdk-version 21 \
    --version-code 1 --version-name 1.0
cp "$BUILD_DIR/unsigned-raw.apk" "$BUILD_DIR/unsigned.apk"
touch -d "2020-01-01 00:00:00 UTC" "$BUILD_DIR/lib/arm64-v8a/libcolortest.so" \
    "$BUILD_DIR/lib/armeabi-v7a/libcolortest.so"
(cd "$BUILD_DIR" && zip -X -q -0 "$BUILD_DIR/unsigned.apk" \
    lib/arm64-v8a/libcolortest.so lib/armeabi-v7a/libcolortest.so)

"$BUILD_TOOLS/zipalign" -f -p 4 "$BUILD_DIR/unsigned.apk" "$BUILD_DIR/aligned.apk"

# Local test-only signing key; never committed and never printed.
KEYSTORE="$BUILD_DIR/le1pro-test.keystore"
PASSFILE="$BUILD_DIR/.keystore-pass"
if [ ! -f "$KEYSTORE" ]; then
    python3 -c 'import secrets,sys; sys.stdout.write(secrets.token_urlsafe(32))' > "$PASSFILE"
    chmod 600 "$PASSFILE"
    keytool -genkeypair -keystore "$KEYSTORE" -storetype PKCS12 \
        -storepass:file "$PASSFILE" -keypass:file "$PASSFILE" \
        -alias le1pro-test -keyalg RSA -keysize 2048 -validity 10000 \
        -dname "CN=Le1Pro ColorTest, OU=Local Test, O=Local" >/dev/null 2>&1
    chmod 600 "$KEYSTORE"
fi

APK="$BUILD_DIR/le1pro-colortest.apk"
"$BUILD_TOOLS/apksigner" sign \
    --ks "$KEYSTORE" --ks-key-alias le1pro-test \
    --ks-pass "file:$PASSFILE" \
    --min-sdk-version 21 --v1-signing-enabled true --v2-signing-enabled true \
    --out "$APK" "$BUILD_DIR/aligned.apk"

"$BUILD_TOOLS/zipalign" -c 4 "$APK"
"$BUILD_TOOLS/apksigner" verify --verbose --min-sdk-version 21 "$APK" | grep -q "Verified using v1 scheme (JAR signing): true"

echo "APK=$APK"
sha256sum "$APK"
ls -l "$APK"
