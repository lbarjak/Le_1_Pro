# Le 1 Pro native LVGL HMI prototype (host-only; TASK-044; icon v4 TASK-046)

Separate native C NativeActivity prototype under `native-lvgl-hmi/`; the proven v2 color/touch
app source, APKs, key and password remain untouched. No Java/dex, permissions, root, fbdev,
MQTT or network; no device/ADB/deployment in this task.

Temporary launcher icon (TASK-046): original dark panel with stacked red/yellow/green indicator
bands, generated deterministically by stdlib-only `tools/make_icon.py` into Android 5.0.2
density-specific PNG resources `res/mipmap-{mdpi 48,hdpi 72,xhdpi 96,xxhdpi 144,xxxhdpi 192}/
ic_launcher.png`; manifest references `@mipmap/ic_launcher`. Build versionCode **4** /
versionName **1.3**, output default `.../build/native-lvgl-hmi-v4/le1pro-lvglhmi-v4.apk`;
v1/v2/v3 APKs/key/pass are verified unchanged by fail-closed digest/permission checks. No
launcher settings/shortcuts/input/display changes are performed by the app or build.

## Pinned dependency

- Upstream official `github.com/lvgl/lvgl` stable release **v8.3.11**.
- Verified annotated tag object `396f70508480f79725fc1354cd290cc83f69b2ef` → commit
  **`74d0a816a440eea53e030c4f1af842a94f7ce3d3`**; licence **MIT** (`LICENCE.txt`).
- Reproducible fetch (only this trusted dependency; no upstream scripts executed):

```bash
git clone --depth 1 --branch v8.3.11 https://github.com/lvgl/lvgl.git \
  "$HOME/.local/share/le1pro-android-sdk/deps/lvgl-8.3.11"
test "$(git -C "$HOME/.local/share/le1pro-android-sdk/deps/lvgl-8.3.11" rev-parse HEAD)" = \
  74d0a816a440eea53e030c4f1af842a94f7ce3d3
```

## Source/config evidence (pinned LVGL v8.3.11)

- `lv_conf.h`: `LV_COLOR_DEPTH 32`, `LV_COLOR_16_SWAP 0`, `LV_USE_LOG 0`, minimal widgets
  (`LV_USE_BTN`, `LV_USE_LABEL`, `LV_USE_FLEX`, default theme, Montserrat 14), 512 KiB LVGL heap.
- `lv_color.h` defines `lv_color32_t` struct fields in memory order `blue, green, red, alpha`;
  `frame_lv32_to_rgba()` performs explicit extraction to RGBA8888 bytes `[R,G,B,255]` (verified
  by host known-pixel tests).
- `lv_hal_disp.h` `flush_cb` is called per partial area and must call `lv_disp_flush_ready()`;
  `monitor_cb` is called once after every completed refresh cycle (`lv_refr.c`). `flush_cb` only
  copies/clips each partial LVGL draw buffer (64×64 `lv_disp_draw_buf`) into the retained full
  RGBA8888 image and marks ready; `monitor_cb` posts the complete retained frame once through
  `ANativeWindow_lock`/`unlockAndPost`. No intermediate partial post; destination stride padding
  is never written.
- Single-thread design: NativeActivity callbacks + `AInputQueue` attached to the thread's
  `ALooper` (proven v2 pattern) and one `timerfd` registered on the same looper at 30 ms; timer
  callback drains expirations, advances `lv_tick_inc` and calls one bounded `lv_timer_handler`;
  input callback validates touch and updates the model/UI; no worker thread or network.
- Three stacked large red/yellow/green LVGL button objects (`hmi_model.c` hit geometry and
  exclusive selection state); valid single-finger release selects exactly one control, duplicate
  up/move-out/cancel/pointer mismatch/multi-touch never double-activate, explicit clear API and
  outside-tap preserve clear semantics.

## Build and tests (host-only; no ADB)

```bash
export LE1PRO_ANDROID_SDK="$HOME/.local/share/le1pro-android-sdk/sdk"
export LE1PRO_V1_DIR="$HOME/.local/share/le1pro-android-sdk/build/native-color-test"
export LE1PRO_V2_DIR="$HOME/.local/share/le1pro-android-sdk/build/native-color-touch-v2"
export LE1PRO_LVGL_DIR="$HOME/.local/share/le1pro-android-sdk/deps/lvgl-8.3.11"
bash native-lvgl-hmi/build.sh
```

`build.sh` fails closed on missing NDK r26d/API21, build-tools 28.0.3, platform android-21,
v1/v2 APK digest mismatch, key/passfile permissions != 0600, or LVGL commit/licence mismatch;
builds host deterministic test binaries, compiles pinned LVGL source + app for `arm64-v8a` and
`armeabi-v7a`, packages same package `hu.barjak.le1pro.colortest` with versionCode **3** /
versionName **1.2**, lib_name `lvglhmi`, zero permissions, no dex, signed with the existing
test-only key; verifies v1+v2 signatures, matching certificate, badging and APK structure.
Output defaults to `~/.local/share/le1pro-android-sdk/build/native-lvgl-hmi/le1pro-lvglhmi.apk`;
no generated binary/APK/key/password is committed to Git.
