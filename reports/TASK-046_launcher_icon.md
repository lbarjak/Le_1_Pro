# TASK-046 — Add a native Android launcher icon to LVGL HMI

**Status: PASS for scoped host implementation, v4 build/signing/icon resource verification and
ordinary same-package update; actual home-screen icon appearance is NOT TESTED remotely.**
Work on `develop` pinned `f40a07523f988061ba018eb54049d13cf4584023`; production untouched;
existing LVGL HMI behavior/source and v3 APK preserved.

## 1. Assignment / approval / pins

- Assignment `task/046-launcher-icon` @ `f69caea6287d8dde0e961529d38574fd4c1b6aef` (Le_1_Pro);
  explicit v2 approval `appr-20261218-task-046` (sha `707a2552…`), owner decision "Akkor legyen,
  készítsd el. Egyelőre az ikonkép mindegy", effects analysis_readonly/device_adb_read_only/
  device_test_apk_install/host_build/project_source_edit/report_push; continuous Le_1_Pro watcher
  `proc_8d0b814b9b88` delivered TASK-046 at 12:05:44 with one claim and same-session automatic
  wake, no rearm.
- Source/docs/tests commit on `develop`: **`fdbc8fcd527d8618113dcf7fd88aaf54a02a7bde`**
  (fast-forward pushed `f40a075..fdbc8fc`, remote `refs/heads/develop` verified). No APK/key/
  password committed. Report-only commit is on this assignment branch (recorded in ack).

## 2. Temporary launcher icon (original, deterministic)

- `native-lvgl-hmi/tools/make_icon.py`: stdlib-only deterministic generator/checker; original
  simple recognizable icon = dark panel with stacked **red / yellow / green** indicator bands
  and light border; no external artwork/dependencies/downloads.
- Density-specific Android 5.0.2-compatible PNG resources generated and committed under
  `native-lvgl-hmi/res/` (dimensions 48/72/96/144/192 px):
  `mipmap-mdpi/ic_launcher.png` (246 B), `mipmap-hdpi/ic_launcher.png` (332 B),
  `mipmap-xhdpi/ic_launcher.png` (390 B), `mipmap-xxhdpi/ic_launcher.png` (656 B),
  `mipmap-xxxhdpi/ic_launcher.png` (867 B); `make_icon.py --check` regenerates in memory and
  verifies byte-identical PNGs/dimensions.
- `AndroidManifest.xml`: added `android:icon="@mipmap/ic_launcher"`; existing application label
  and MAIN/LAUNCHER `android.app.NativeActivity` entry unchanged; no Java/dex, permissions,
  background work or UI behavior changes.

## 3. Build v4 and artifact verification

- `build.sh` updated: fail-closed preservation checks for v1/v2/v3 APK digests and key/pass 0600,
  v3 APK `d0ca423c…` preserved; verifies icon regeneration/dimensions; compiles/links resources
  with `aapt2 compile --dir res` + `aapt2 link -R`; separate v4 output dir
  `~/.local/share/le1pro-android-sdk/build/native-lvgl-hmi-v4`; versionCode **4** /
  versionName **1.3**; APK filename `le1pro-lvglhmi-v4.apk`.
- Host tests: `hmi_model tests OK`, `frame tests OK`; LVGL v8.3.11 pinned commit
  `74d0a816a440eea53e030c4f1af842a94f7ce3d3` verified by build script.
- Built APK `~/.local/share/le1pro-android-sdk/build/native-lvgl-hmi-v4/le1pro-lvglhmi-v4.apk`:
  **1,225,604 bytes**, SHA-256
  **`7c60d565e79e2ab0643b67c3a1c1b16eb74e93029c3fcfcfc1783e0e466862cc`**; package
  `hu.barjak.le1pro.colortest`, versionCode 4/versionName 1.3, sdk/target 21, launchable
  `android.app.NativeActivity`, native-code arm64-v8a + armeabi-v7a, permissions **none**,
  `classes.dex` **none**; signed v1+v2 schemes and certificate SHA-256
  `18e2ea48d3be3f252ceeb88e50bbc77eaaf1aa0931e7fb371986fbddb7e4f93a` matching existing key.
- Badging/resources show launcher icon resource paths for all five densities:
  `application-icon-160:'res/mipmap-mdpi-v4/ic_launcher.png'`,
  `240:h dpi`, `320:xhdpi`, `480:xxhdpi`, `640:xxxhdpi`; `application: label='Le1Pro LVGL HMI'
  icon='res/mipmap-mdpi-v4/ic_launcher.png'`; `aapt dump resources` lists
  `hu.barjak.le1pro.colortest:mipmap/ic_launcher` with five density configurations.

## 4. Device update (conditional path, actual result)

- Preflight read-only: authorized device count **1**, product device `x1_na`; screen
  `mWakefulness=Awake`, `mShowingLockscreen=false`; existing package versionCode **3** /
  versionName 1.2; no owner action/prompt required; no identifiers printed.
- Exactly one ordinary same-package signed `adb install -r` of the v4 artifact (no extra flags,
  root, uninstall, clear data, settings): exit code **0**, output `Success`; no retry.
  Post-install package state: **versionCode=4**, versionName=1.3, 0 `android.permission`
  entries. Bounded read-only package dump confirms launcher resolution:
  `hu.barjak.le1pro.colortest/android.app.NativeActivity` with
  `android.intent.action.MAIN` + `android.intent.category.LAUNCHER`. Application was NOT
  separately launched/manipulated (`pidof` empty), per task.
- No launcher configuration change, shortcut creation, input injection, wake/unlock, device
  reboot or unrelated installation occurred; no screenshots/framebuffer reads.

## 5. Limits / validation status

VERIFIED: icon source/generator/density resources and badging resource paths; v4 build, ABI,
signature/cert, package/version, zero permissions/no dex; preservation of v1/v2/v3 artifacts and
key; actual device package update to versionCode 4/1.3 and launcher activity resolution.
NOT TESTED / HUMAN VALIDATION PENDING: actual home-screen icon rendering/placement/launch by
tapping the launcher icon, visual appearance, and any launcher behavior (owner is away; no
physical/remote observation or launcher manipulation). Working LVGL HMI behavior preserved in
source; existing v3 artifact remains on disk as rollback reference (`d0ca423c…`). Continue
Le_1_Pro inbox workflow; exactly one continuous `notify=true` watcher is resumed with same
policy/state/binding, no rearm/policy/binding change.
