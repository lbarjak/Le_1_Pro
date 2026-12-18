# TASK-044 — Implement the first native LVGL HMI (host-only)

**Status: PASS for the scoped host-only implementation, deterministic tests and reproducible
builds; device/visual/touch runtime validation is NOT TESTED (no ADB/device/deployment in this
task).** Work on existing `develop` pinned base `cd0d47a8f9492c3b3d65f6b167f6b97d7c24bbf9`;
`main` and production pin untouched; proven native-color-test v2 source/artifacts/key preserved.

## 1. Provenance and commits

- Assignment: `task/044-inbox-smoke` @ `eb3b2acd86c2360fd30e36ac87fda520193f5f2a` (Le_1_Pro);
  exact v2 explicit approval `appr-20261218-task-044` (sha `96689d26…`), effects
  analysis_readonly/dependency_fetch/host_build/project_source_edit/report_push, owner decision
  "igen", recorded/expires `2026-12-18T10:06:07Z`/`11:06:07Z`; continuous watcher
  `proc_d23b24cc6b11` (Le_1_Pro dedicated inbox, isolated state `~/.inbox-handoff-le1pro-001`)
  delivered at local 11:06:20 with one claim, same-session automatic wake, no rearm.
- Source/docs/tests commit on `develop`: `5d29e58f6e3aea4d2b956b60507c4a4b6f076ea2` (fast-forward
  pushed `cd0d47a..5d29e58`, verified remote `refs/heads/develop`). Only new directory
  `native-lvgl-hmi/` added (11 source/docs/test files); no generated binary/APK/key/password in
  Git; no other branch/merge/rewrite/cleanup.
- Report branch commit is recorded in ack/notification (this report is the only file changed
  directly from the pinned instruction commit).

## 2. Pinned LVGL dependency

- Official `github.com/lvgl/lvgl` stable **v8.3.11**: annotated tag object
  `396f70508480f79725fc1354cd290cc83f69b2ef` → commit
  **`74d0a816a440eea53e030c4f1af842a94f7ce3d3`** (verified via `git ls-remote` and shallow clone
  `git rev-parse HEAD`); licence **MIT** (`LICENCE.txt`). Only this trusted dependency fetched;
  no upstream install scripts executed; source kept outside Git. `build.sh` fails closed if
  commit/licence mismatch.
- Verified from pinned source, not assumed: `lv_color.h` `lv_color32_t` memory order
  `blue, green, red, alpha` little-endian; `hal/lv_hal_disp.h`/`lv_refr.c` flush_cb per partial
  area + `lv_disp_flush_ready`, `monitor_cb` once after completed refresh cycle. Minimal
  `lv_conf.h`: 32-bit color, 512 KiB LVGL heap, default theme/Montserrat14, btn/label/btnmatrix/
  flex, log off; API21/NDK r26d compatible C11 build.

## 3. Implemented source (under `native-lvgl-hmi/`)

- `lvgl_hmi.c`: single-thread NativeActivity; retains full RGBA8888 image + 64×64 LVGL partial
  draw buffer. `flush_cb` only clips/converts each partial buffer into retained image and calls
  `lv_disp_flush_ready` (no window lock/post); `monitor_cb` posts the complete retained frame
  once per LVGL refresh via `ANativeWindow_lock`/`setBuffersGeometry`/`unlockAndPost`. Proven
  `AInputQueue` attached to thread `ALooper`, plus one `timerfd` (30 ms) registered on same
  looper; bounded `lv_tick_inc`/`lv_timer_handler`; actual content resolution; pause/resume/
  destroy/window recreation/input detachment handled; no worker thread, Java/dex, permissions,
  root, fbdev, MQTT/network, or intermediate partial post.
- `frame.h/.c`: retained frame allocation/clear; `frame_blit_lv32` bounds/clipping/stride checks
  and explicit LVGL32 (`a<<24|r<<16|g<<8|b`) → RGBA8888 `[R,G,B,255]` conversion;
  `frame_copy_to_window` syncs complete frame into locked RGBA_8888/RGBX_8888 buffer preserving
  destination stride padding bytes untouched; errors fail closed.
- `hmi_model.h/.c`: three stacked large red/yellow/green controls geometry; exclusive single-tap
  selection state; valid single-finger release inside same control selects once; duplicate
  up/move-out/cancel/pointer-mismatch/multi-touch never double activate; explicit clear API and
  outside tap preserve clear selected state; labels RED/YELLOW/GREEN; LVGL button objects styled
  with selected border/opa.
- `AndroidManifest.xml`: same test package `hu.barjak.le1pro.colortest`, versionCode **3** /
  versionName **1.2**, min/target SDK 21, one exported `android.app.NativeActivity`,
  `android.app.lib_name=lvglhmi`, fullscreen theme, `hasCode=false`, zero permissions.
- `build.sh`: fail-closed checks for NDK r26d/API21/build-tools 28.0.3/platform android-21, v1
  and v2 APK digest preservation, key/pass 0600, LVGL commit/licence, separate output dir; host
  tests; NDK compile/link arm64-v8a + armeabi-v7a; deterministic zip/aligned/sign with existing
  test key; verifies v1+v2 signatures, matching certificate, badging, no permissions/no dex.
- `tests/test_hmi_model.c`, `tests/test_frame.c`: host deterministic tests. **Both OK** (build
  log: `hmi_model tests OK`, `frame tests OK`): hit geometry/gaps/edges, tap selection/exclusive
  selection/no double activation/multi-touch/cancel/pointer mismatch/resize/clear; known pixel
  conversion for red/green/custom, partial flush clipping before/after bounds, source stride,
  sentinel padding preservation, two rotating fake native buffers full-frame equality, RGBX
  alpha, invalid input failures.

## 4. Build and artifact evidence

- Build command (host-only, no ADB):

```bash
LE1PRO_ANDROID_SDK=/home/lbarjak/.local/share/le1pro-android-sdk/sdk \
LE1PRO_V1_DIR=/home/lbarjak/.local/share/le1pro-android-sdk/build/native-color-test \
LE1PRO_V2_DIR=/home/lbarjak/.local/share/le1pro-android-sdk/build/native-color-touch-v2 \
LE1PRO_LVGL_DIR=/home/lbarjak/.hermes/cache/scratch/lvgl-v8311 \
bash native-lvgl-hmi/build.sh
```

- Result: `hmi_model tests OK`, `frame tests OK`, LVGL v8.3.11 commit pinned, signed APK built
  at `~/.local/share/le1pro-android-sdk/build/native-lvgl-hmi/le1pro-lvglhmi.apk` (outside Git),
  **1,217,006 bytes**, SHA-256
  **`d0ca423cc51326b34b9354f0b1e262a7a114c45fedfeffd190d25c4c0da699e5`**; certificate SHA-256
  `18e2ea48d3be3f252ceeb88e50bbc77eaaf1aa0931e7fb371986fbddb7e4f93a` (matches existing v1/v2 test
  key); v1+v2 signatures verified, zipalign OK.
- Independent APK inspection: package `hu.barjak.le1pro.colortest` versionCode 3/versionName 1.2;
  sdk/target 21; launchable `android.app.NativeActivity` label `Le1Pro LVGL HMI`; native-code
  `arm64-v8a`, `armeabi-v7a`; libs `lib/arm64-v8a/liblvglhmi.so`,
  `lib/armeabi-v7a/liblvglhmi.so`; permissions none; classes.dex none.
- Existing v1/v2 APKs, keystore/passfile untouched (build script fail-closed digest/0600
  checks); signed artifact/key/password not committed.

## 5. Limitations / remaining validation

VERIFIED: source/pin/API/byte-order/flush semantics from pinned LVGL; host deterministic tests;
both ABI builds and signed APK structure; v1/v2 artifact preservation. NOT TESTED: any
ADB/device installation, launch, visual colors/selection, touch coordinates/latency, rotation/
resize/pause/resume/window recreation on the phone, teardown under repeated lifecycle, actual
panel appearance. No physical/visual claim made. Next step requires a separate owner-approved
device deployment/validation task (same package/key policy, versionCode 3; live v2 app remains
untouched until then). If host toolchain/dependency fails later, exact blocker should be
reported rather than bypassed.
