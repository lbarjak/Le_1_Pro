#!/usr/bin/env bash
# Deterministic host-only build of the native LVGL HMI prototype APK (TASK-044/046).
# No ADB/device, no network fetch, no key generation, no secrets printed.
# Preserves native-color-test source, v1/v2/v3 APKs and the existing test key/pass unchanged.
set -euo pipefail
umask 077

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SDK_ROOT="${LE1PRO_ANDROID_SDK:-$HOME/.local/share/le1pro-android-sdk/sdk}"
NDK_DIR="${LE1PRO_ANDROID_NDK:-$SDK_ROOT/ndk/26.3.11579264}"
BUILD_TOOLS="${LE1PRO_BUILD_TOOLS:-$SDK_ROOT/build-tools/28.0.3}"
PLATFORM_JAR="${LE1PRO_ANDROID_JAR:-$SDK_ROOT/platforms/android-21/android.jar}"
LVGL_DIR="${LE1PRO_LVGL_DIR:-$HOME/.local/share/le1pro-android-sdk/deps/lvgl-8.3.11}"
LVGL_COMMIT="74d0a816a440eea53e030c4f1af842a94f7ce3d3"
V1_DIR="${LE1PRO_V1_DIR:-$HOME/.local/share/le1pro-android-sdk/build/native-color-test}"
V1_APK="$V1_DIR/le1pro-colortest.apk"
V1_APK_SHA256="91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d"
V2_DIR="${LE1PRO_V2_DIR:-$HOME/.local/share/le1pro-android-sdk/build/native-color-touch-v2}"
V2_APK="$V2_DIR/le1pro-colortest-v2.apk"
V2_APK_SHA256="c32fe10da62fdd5b54eefd011aa81a64131517e760dfc0675c4f3e64a3a24549"
V3_DIR="${LE1PRO_V3_DIR:-$HOME/.local/share/le1pro-android-sdk/build/native-lvgl-hmi}"
V3_APK="$V3_DIR/le1pro-lvglhmi.apk"
V3_APK_SHA256="d0ca423cc51326b34b9354f0b1e262a7a114c45fedfeffd190d25c4c0da699e5"
KEYSTORE="$V1_DIR/le1pro-test.keystore"
PASSFILE="$V1_DIR/.keystore-pass"
BUILD_DIR="${LE1PRO_LVGL_HMI_BUILD:-$HOME/.local/share/le1pro-android-sdk/build/native-lvgl-hmi-v4}"
NDK_BIN="$NDK_DIR/toolchains/llvm/prebuilt/linux-x86_64/bin"
PACKAGE="hu.barjak.le1pro.colortest"

for f in "$NDK_BIN/aarch64-linux-android21-clang" "$NDK_BIN/armv7a-linux-androideabi21-clang" \
         "$BUILD_TOOLS/aapt2" "$BUILD_TOOLS/zipalign" "$BUILD_TOOLS/apksigner" \
         "$BUILD_TOOLS/aapt" "$PLATFORM_JAR" "$V1_APK" "$V2_APK" "$V3_APK" "$KEYSTORE" "$PASSFILE" \
         "$LVGL_DIR/lvgl.h" "$LVGL_DIR/LICENCE.txt" "$SCRIPT_DIR/tools/make_icon.py"; do
    if [ ! -e "$f" ]; then
        echo "missing required component (fail closed): $f" >&2
        exit 2
    fi
done
if [ "$(sha256sum "$V1_APK" | awk '{print $1}')" != "$V1_APK_SHA256" ] \
        || [ "$(sha256sum "$V2_APK" | awk '{print $1}')" != "$V2_APK_SHA256" ] \
        || [ "$(sha256sum "$V3_APK" | awk '{print $1}')" != "$V3_APK_SHA256" ]; then
    echo "existing v1/v2/v3 APK digest mismatch (fail closed)" >&2
    exit 3
fi
if ! python3 "$SCRIPT_DIR/tools/make_icon.py" --check; then
    echo "launcher icon resource check failed (fail closed)" >&2
    exit 8
fi
if [ "$(stat -c '%a' "$KEYSTORE")" != "600" ] || [ "$(stat -c '%a' "$PASSFILE")" != "600" ]; then
    echo "test key/passfile must be 0600 (fail closed)" >&2
    exit 4
fi
if [ "$(git -C "$LVGL_DIR" rev-parse HEAD)" != "$LVGL_COMMIT" ]; then
    echo "LVGL dependency commit mismatch (fail closed)" >&2
    exit 5
fi
if ! grep -q 'MIT licence' "$LVGL_DIR/LICENCE.txt"; then
    echo "LVGL licence check failed (fail closed)" >&2
    exit 6
fi
case "$BUILD_DIR" in
    "$V1_DIR"|"$V1_DIR"/*|"$V2_DIR"|"$V2_DIR"/*|"$V3_DIR"|"$V3_DIR"/*)
        echo "LVGL v4 build directory must be separate from v1/v2/v3 directories" >&2
        exit 7
        ;;
esac

mkdir -p "$BUILD_DIR/tests" "$BUILD_DIR/obj/arm64-v8a" "$BUILD_DIR/obj/armeabi-v7a"
chmod 700 "$BUILD_DIR"

# Host deterministic tests (no LVGL dependency for pure logic).
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$SCRIPT_DIR" \
    "$SCRIPT_DIR/tests/test_hmi_model.c" "$SCRIPT_DIR/hmi_model.c" -o "$BUILD_DIR/tests/test_hmi_model"
"$BUILD_DIR/tests/test_hmi_model"
cc -std=c11 -O2 -Wall -Wextra -Werror -I"$SCRIPT_DIR" \
    "$SCRIPT_DIR/tests/test_frame.c" "$SCRIPT_DIR/frame.c" -o "$BUILD_DIR/tests/test_frame"
"$BUILD_DIR/tests/test_frame"

compile_abi() {
    local abi="$1" cc="$2"
    local objdir="$BUILD_DIR/obj/$abi"
    local libout="$BUILD_DIR/lib/$abi/liblvglhmi.so"
    mkdir -p "$objdir" "$(dirname "$libout")"
    local cflags_lvgl=(-std=c11 -Os -fPIC -w -DLV_CONF_INCLUDE_SIMPLE -I"$SCRIPT_DIR" -I"$LVGL_DIR" -I"$LVGL_DIR/src")
    local cflags_app=(-std=c11 -Os -fPIC -Wall -Wextra -Werror -DLV_CONF_INCLUDE_SIMPLE -I"$SCRIPT_DIR" -I"$LVGL_DIR" -I"$LVGL_DIR/src")
    local objs=()
    while IFS= read -r src; do
        rel="${src#"$LVGL_DIR"/src/}"
        obj="$objdir/${rel%.c}.o"
        mkdir -p "$(dirname "$obj")"
        "$cc" "${cflags_lvgl[@]}" -c "$src" -o "$obj"
        objs+=("$obj")
    done < <(find "$LVGL_DIR/src" -name '*.c' | sort)
    for src in lvgl_hmi.c frame.c hmi_model.c; do
        obj="$objdir/app_${src%.c}.o"
        "$cc" "${cflags_app[@]}" -c "$SCRIPT_DIR/$src" -o "$obj"
        objs+=("$obj")
    done
    "$cc" -shared -o "$libout" "${objs[@]}" \
        -landroid -llog -Wl,--no-undefined -Wl,-z,relro,-z,now
}

compile_abi arm64-v8a "$NDK_BIN/aarch64-linux-android21-clang"
compile_abi armeabi-v7a "$NDK_BIN/armv7a-linux-androideabi21-clang"

APK_UNSIGNED_RAW="$BUILD_DIR/unsigned-raw.apk"
APK_UNSIGNED="$BUILD_DIR/unsigned.apk"
APK_ALIGNED="$BUILD_DIR/aligned.apk"
APK="$BUILD_DIR/le1pro-lvglhmi-v4.apk"
RES_ZIP="$BUILD_DIR/compiled-res.zip"
"$BUILD_TOOLS/aapt2" compile --dir "$SCRIPT_DIR/res" -o "$RES_ZIP"
"$BUILD_TOOLS/aapt2" link \
    -o "$APK_UNSIGNED_RAW" \
    --manifest "$SCRIPT_DIR/AndroidManifest.xml" \
    -I "$PLATFORM_JAR" \
    -R "$RES_ZIP" \
    --min-sdk-version 21 --target-sdk-version 21 \
    --version-code 4 --version-name 1.3
cp "$APK_UNSIGNED_RAW" "$APK_UNSIGNED"
touch -d "2020-01-01 00:00:00 UTC" "$BUILD_DIR/lib/arm64-v8a/liblvglhmi.so" \
    "$BUILD_DIR/lib/armeabi-v7a/liblvglhmi.so"
(cd "$BUILD_DIR" && zip -X -q -0 "$APK_UNSIGNED" \
    lib/arm64-v8a/liblvglhmi.so lib/armeabi-v7a/liblvglhmi.so)
"$BUILD_TOOLS/zipalign" -f -p 4 "$APK_UNSIGNED" "$APK_ALIGNED"
"$BUILD_TOOLS/apksigner" sign \
    --ks "$KEYSTORE" --ks-key-alias le1pro-test \
    --ks-pass "file:$PASSFILE" \
    --min-sdk-version 21 --v1-signing-enabled true --v2-signing-enabled true \
    --out "$APK" "$APK_ALIGNED"
"$BUILD_TOOLS/zipalign" -c 4 "$APK"
VERIFY="$("$BUILD_TOOLS/apksigner" verify --verbose --min-sdk-version 21 "$APK")"
echo "$VERIFY" | grep -q "Verified using v1 scheme (JAR signing): true"
echo "$VERIFY" | grep -q "Verified using v2 scheme (APK Signature Scheme v2): true"
CERT_V1="$("$BUILD_TOOLS/apksigner" verify --print-certs "$V1_APK" | grep 'certificate SHA-256 digest:' | head -n1)"
CERT_NEW="$("$BUILD_TOOLS/apksigner" verify --print-certs "$APK" | grep 'certificate SHA-256 digest:' | head -n1)"
if [ "$CERT_V1" != "$CERT_NEW" ] || [ -z "$CERT_V1" ]; then
    echo "signing certificate digest mismatch (fail closed)" >&2
    exit 8
fi
BADGING="$("$BUILD_TOOLS/aapt" dump badging "$APK")"
echo "$BADGING" | grep -q "^package: name='$PACKAGE' versionCode='4' versionName='1.3'"
echo "$BADGING" | grep -q "^sdkVersion:'21'"
echo "$BADGING" | grep -q "^targetSdkVersion:'21'"
echo "$BADGING" | grep -q "native-code: 'arm64-v8a' 'armeabi-v7a'"
echo "$BADGING" | grep -q "^launchable-activity: name='android.app.NativeActivity'"
ICON_LINES="$(echo "$BADGING" | grep '^application-icon-')"
echo "$ICON_LINES" | grep -q "mipmap-mdpi"
echo "$ICON_LINES" | grep -q "mipmap-hdpi"
echo "$ICON_LINES" | grep -q "mipmap-xhdpi"
echo "$ICON_LINES" | grep -q "mipmap-xxhdpi"
echo "$ICON_LINES" | grep -q "mipmap-xxxhdpi"
echo "$BADGING" | grep -q "^application: label='Le1Pro LVGL HMI' icon='res/mipmap"
if "$BUILD_TOOLS/aapt" dump permissions "$APK" | grep -q "uses-permission"; then
    echo "unexpected permission in APK (fail closed)" >&2
    exit 9
fi
if unzip -l "$APK" | grep -q "classes.dex"; then
    echo "unexpected classes.dex in APK (fail closed)" >&2
    exit 10
fi

echo "LVGL_VERSION=v8.3.11 LVGL_COMMIT=$LVGL_COMMIT"
echo "APK=$APK"
sha256sum "$APK"
stat -c 'bytes=%s' "$APK"
echo "CERT_SHA256=$CERT_NEW"
