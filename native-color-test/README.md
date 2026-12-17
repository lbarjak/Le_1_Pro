# Le 1 Pro native C colour-test APK (TASK-012 / TASK-030)

Minimal, original NativeActivity application (`android:hasCode="false"`, no Java source, no
permissions, no third-party code) that fills its ordinary `ANativeWindow` with solid green
using the supported `ANativeWindow_lock`/`unlockAndPost` API. It does not touch `/dev/graphics`,
does not use root, ioctls, framebuffer writes or display settings, and does not force wake or
unlock. Normal Back/Home exits the activity; the built-in launcher icon starts it.

## Layout

- `AndroidManifest.xml` — package `hu.barjak.le1pro.colortest`, min/target SDK 21, one
  `android.app.NativeActivity` launcher activity, `android.app.lib_name=colortest`, fullscreen
  framework theme, no permissions, `android:hasCode="false"`.
- `colortest.c` — NativeActivity lifecycle and `ANativeWindow` fill callback.
- `fill.h` / `fill.c` — bounded stride/format-safe solid green row fill (host-testable).
- `tests/test_fill.c` — host-only logic tests (valid geometry, stride padding untouched,
  RGBA/RGBX formats, invalid dimensions/stride/format/null buffer).
- `build.sh` — deterministic host-only build (no ADB, no device access).

## Toolchain (isolated, installed with owner approval)

`~/.local/share/le1pro-android-sdk/sdk`: cmdline-tools 12.0, `platforms;android-21`
(android.jar), `build-tools;28.0.3` (aapt2/zipalign/apksigner), `ndk;26.3.11579264` (r26d,
clang 17, API21 wrappers `aarch64-linux-android21-clang` and `armv7a-linux-androideabi21-clang`).
The system JDK 21 (`/usr/lib/jvm/java-21-openjdk-amd64`) is used for the official signing tools;
no system packages were changed.

## Build

```bash
export LE1PRO_ANDROID_SDK="$HOME/.local/share/le1pro-android-sdk/sdk"
bash native-color-test/build.sh
```

Build outputs (ABIs, unsigned/aligned intermediates, local test-only keystore/password file,
signed APK) stay under `native-color-test/build/` and are git-ignored. The keystore is a fresh
local test-only key; it is not committed and its password is never printed. The APK contains
`lib/arm64-v8a/libcolortest.so` and `lib/armeabi-v7a/libcolortest.so`, no `classes.dex`, no
permissions.

## Deployment / optical test

NOT performed here. A later separately approved live step is required: owner wakes/unlocks the
phone and watches the screen while the APK is installed and launched; no automatic deployment.
