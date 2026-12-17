#!/usr/bin/env bash
# Deterministic host-only build of the v2 native C colour-cycle/touch APK.
# Preserves the v1 APK and its private signing key/password unchanged.
# No ADB, no device access, no key generation, no secrets printed.
set -euo pipefail
umask 077

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SDK_ROOT="${LE1PRO_ANDROID_SDK:-$HOME/.local/share/le1pro-android-sdk/sdk}"
NDK_DIR="${LE1PRO_ANDROID_NDK:-$SDK_ROOT/ndk/26.3.11579264}"
BUILD_TOOLS="${LE1PRO_BUILD_TOOLS:-$SDK_ROOT/build-tools/28.0.3}"
PLATFORM_JAR="${LE1PRO_ANDROID_JAR:-$SDK_ROOT/platforms/android-21/android.jar}"
V1_DIR="${LE1PRO_V1_DIR:-$HOME/.local/share/le1pro-android-sdk/build/native-color-test}"
V1_APK="$V1_DIR/le1pro-colortest.apk"
V1_APK_SHA256="91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d"
KEYSTORE="$V1_DIR/le1pro-test.keystore"
PASSFILE="$V1_DIR/.keystore-pass"
BUILD_DIR="${LE1PRO_COLOR_BUILD:-$HOME/.local/share/le1pro-android-sdk/build/native-color-touch-v2}"
NDK_BIN="$NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/bin"
PACKAGE="hu.barjak.le1pro.colortest"

for f in "$NDK_BIN/aarch64-linux-android21-clang" "$NDK_BIN/armv7a-linux-androideabi21-clang" \
         "$BUILD_TOOLS/aapt2" "$BUILD_TOOLS/zipalign" "$BUILD_TOOLS/apksigner" \
         "$BUILD_TOOLS/aapt" "$PLATFORM_JAR" "$V1_APK" "$KEYSTORE" "$PASSFILE"; do
    if [ ! -e "$f" ]; then
        echo "missing required component (fail closed): $f" >&2
        exit 2
    fi
done
if [ "$(sha256sum "$V1_APK" | awk '{print $1}')" != "$V1_APK_SHA256" ]; then
    echo "original v1 APK digest mismatch (fail closed)" >&2
    exit 3
fi
if [ "$(stat -c '%a' "$KEYSTORE")" != "600" ] || [ "$(stat -c '%a' "$PASSFILE")" != "600" ]; then
    echo "original test key/passfile must be 0600 (fail closed)" >&2
    exit 4
fi
case "$BUILD_DIR" in
    "$V1_DIR"|"$V1_DIR"/*)
        echo "v2 build directory must be separate from the v1 directory" >&2
        exit 5
        ;;
esac

mkdir -p "$BUILD_DIR/lib/arm64-v8a" "$BUILD_DIR/lib/armeabi-v7a" "$BUILD_DIR/tests"
chmod 700 "$BUILD_DIR"
rm -rf "$BUILD_DIR/lib" "$BUILD_DIR/tests" "$BUILD_DIR/unsigned-raw.apk" \
    "$BUILD_DIR/unsigned.apk" "$BUILD_DIR/aligned.apk" "$BUILD_DIR/le1pro-colortest-v2.apk"
mkdir -p "$BUILD_DIR/lib/arm64-v8a" "$BUILD_DIR/lib/armeabi-v7a" "$BUILD_DIR/tests"

# Host-only pure logic tests: fill/format/stride, colour cycle, touch state machine.
if command -v cc >/dev/null 2>&1; then
    cc -std=c11 -O2 -Wall -Wextra -Werror -I"$SCRIPT_DIR" \
        "$SCRIPT_DIR/tests/test_fill.c" "$SCRIPT_DIR/fill.c" "$SCRIPT_DIR/colour.c" \
        "$SCRIPT_DIR/touch_state.c" -o "$BUILD_DIR/tests/test_fill"
    "$BUILD_DIR/tests/test_fill"
fi

CFLAGS=(-std=c11 -O2 -fPIC -Wall -Wextra -Werror -I"$SCRIPT_DIR")
SRC=("$SCRIPT_DIR/colortest.c" "$SCRIPT_DIR/fill.c" "$SCRIPT_DIR/colour.c" "$SCRIPT_DIR/touch_state.c")

"$NDK_BIN/aarch64-linux-android21-clang" "${CFLAGS[@]}" -shared "${SRC[@]}" \
    -landroid -llog -Wl,--no-undefined -Wl,-z,relro,-z,now \
    -o "$BUILD_DIR/lib/arm64-v8a/libcolortest.so"
"$NDK_BIN/armv7a-linux-androideabi21-clang" "${CFLAGS[@]}" -shared "${SRC[@]}" \
    -landroid -llog -Wl,--no-undefined -Wl,-z,relro,-z,now \
    -o "$BUILD_DIR/lib/armeabi-v7a/libcolortest.so"

"$BUILD_TOOLS/aapt2" link \
    -o "$BUILD_DIR/unsigned-raw.apk" \
    --manifest "$SCRIPT_DIR/AndroidManifest.xml" \
    -I "$PLATFORM_JAR" \
    --min-sdk-version 21 --target-sdk-version 21 \
    --version-code 2 --version-name 1.1
cp "$BUILD_DIR/unsigned-raw.apk" "$BUILD_DIR/unsigned.apk"
touch -d "2020-01-01 00:00:00 UTC" "$BUILD_DIR/lib/arm64-v8a/libcolortest.so" \
    "$BUILD_DIR/lib/armeabi-v7a/libcolortest.so"
(cd "$BUILD_DIR" && zip -X -q -0 "$BUILD_DIR/unsigned.apk" \
    lib/arm64-v8a/libcolortest.so lib/armeabi-v7a/libcolortest.so)
"$BUILD_TOOLS/zipalign" -f -p 4 "$BUILD_DIR/unsigned.apk" "$BUILD_DIR/aligned.apk"

APK="$BUILD_DIR/le1pro-colortest-v2.apk"
"$BUILD_TOOLS/apksigner" sign \
    --ks "$KEYSTORE" --ks-key-alias le1pro-test \
    --ks-pass "file:$PASSFILE" \
    --min-sdk-version 21 --v1-signing-enabled true --v2-signing-enabled true \
    --out "$APK" "$BUILD_DIR/aligned.apk"

"$BUILD_TOOLS/zipalign" -c 4 "$APK"
VERIFY="$("$BUILD_TOOLS/apksigner" verify --verbose --min-sdk-version 21 "$APK")"
echo "$VERIFY" | grep -q "Verified using v1 scheme (JAR signing): true"
echo "$VERIFY" | grep -q "Verified using v2 scheme (APK Signature Scheme v2): true"

CERT_V1="$("$BUILD_TOOLS/apksigner" verify --print-certs "$V1_APK" | grep 'certificate SHA-256 digest:' | head -n1)"
CERT_V2="$("$BUILD_TOOLS/apksigner" verify --print-certs "$APK" | grep 'certificate SHA-256 digest:' | head -n1)"
if [ "$CERT_V1" != "$CERT_V2" ] || [ -z "$CERT_V1" ]; then
    echo "signing certificate digest mismatch between v1 and v2 (fail closed)" >&2
    exit 6
fi

BADGING="$("$BUILD_TOOLS/aapt" dump badging "$APK")"
echo "$BADGING" | grep -q "^package: name='$PACKAGE' versionCode='2' versionName='1.1'"
echo "$BADGING" | grep -q "^sdkVersion:'21'"
echo "$BADGING" | grep -q "^targetSdkVersion:'21'"
echo "$BADGING" | grep -q "native-code: 'arm64-v8a' 'armeabi-v7a'"
if "$BUILD_TOOLS/aapt" dump permissions "$APK" | grep -q "uses-permission"; then
    echo "unexpected permission in APK (fail closed)" >&2
    exit 7
fi
if unzip -l "$APK" | grep -q "classes.dex"; then
    echo "unexpected classes.dex in APK (fail closed)" >&2
    exit 8
fi

echo "APK=$APK"
sha256sum "$APK"
stat -c 'bytes=%s' "$APK"
echo "CERT_SHA256=$CERT_V2"
