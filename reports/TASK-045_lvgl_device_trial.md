# TASK-045 — Deploy and launch signed native LVGL HMI v3 for first device trial

**Status: PASS for the authorized host-side artifact verification, one same-package signed
update and one explicit launch; optical/touch/performance/lifecycle validation is NOT TESTED
(no physical observation; no screenshots, input, wake/unlock or config changes).**

## 1. Assignment/approval and pins

- Assignment `task/045-lvgl-device-trial` @ `d174414dece7474e9307f60efdc4e78712625b7f`
  (Le_1_Pro dedicated inbox); explicit v2 approval `appr-20261218-task-045` (sha `bed0232f…`),
  owner decision "most mehet.", recorded/expires `2026-12-18T10:18:16Z`/`11:18:16Z`, effects
  analysis_readonly/device_adb_read_only/device_test_apk_install/report_push; continuous
  Le_1_Pro watcher `proc_1dcab68582a4` claimed at 11:18:58 with one claim and same-session
  automatic wake.
- Artifact used only from TASK-044 prebuilt location
  `~/.local/share/le1pro-android-sdk/build/native-lvgl-hmi/le1pro-lvglhmi.apk`:
  SHA-256 `d0ca423cc51326b34b9354f0b1e262a7a114c45fedfeffd190d25c4c0da699e5`, 1,217,006 bytes;
  package `hu.barjak.le1pro.colortest`, versionCode 3 / versionName 1.2, min/target 21,
  launchable `android.app.NativeActivity` label `Le1Pro LVGL HMI`, native-code arm64-v8a +
  armeabi-v7a, zero permissions, no dex; certificate DN CN=Le1Pro ColorTest and SHA-256
  `18e2ea48d3be3f252ceeb88e50bbc77eaaf1aa0931e7fb371986fbddb7e4f93a` verified matching expected.
  No source/develop/production/main change in this task.

## 2. Exact device and read-only preflight

- ADB authorized device count = **1**; product device = `x1_na`; Android 5.0.2 / SDK 21 (no
  serial/identifiers printed). Screen `mWakefulness=Awake`, `mShowingLockscreen=false`,
  `mDreamingLockscreen=false`, `mShowingDream=false`; no unlock/wake/prompt action needed.
- Before install: `dumpsys package hu.barjak.le1pro.colortest` showed `versionCode=2`,
  `versionName=1.1`, `targetSdk=21`, 0 `android.permission` entries; app not running (expected).
- Identity/version/cert matched expected; fail-closed conditions absent.

## 3. One same-package signed update and one explicit launch

- Exactly one ordinary `adb -s <sole x1_na> install -r <prebuilt APK>` (no extra flags, root,
  uninstall, clear data, downgrade, settings, security bypass, repeated install): command exit
  code **0**. Output contained vendor strings including
  "select on your phone whether can install the app by The ADB command!" and
  "app ----- PM : runInstall : opt -r" (android package `pkg:/data/local/tmp/le1pro-lvglhmi.apk`);
  no serial printed and no owner prompt was approved on their behalf. Immediate read-only check
  proved the update actually applied: `versionCode=3`, `versionName=1.2`, package path
  `/data/app/hu.barjak.le1pro.colortest-1/base.apk`; no retry was made.
- Exactly one normal explicit launch:
  `adb -s <sole x1_na> shell am start -W -n hu.barjak.le1pro.colortest/android.app.NativeActivity`
  → exit code **0**, `Status: ok`, `Activity: hu.barjak.le1pro.colortest/android.app.NativeActivity`,
  `ThisTime: 318`, `TotalTime: 318`, `WaitTime: 367`, `Complete`.
- Post-launch bounded read-only evidence: process `pid=30471`, uid=10159, ABI `arm64-v8a`;
  `dumpsys activity top` reports `ACTIVITY hu.barjak.le1pro.colortest/android.app.NativeActivity
  pid=30471`, `mResumed=true`, `mStopped=false`, `mFinished=false`; `dumpsys window` shows
  `mCurrentFocus` and `mFocusedApp` on that NativeActivity. The application was left
  available/foreground. App-specific tag `le1pro-lvglhmi` produced no log lines on launch
  (no error/rendering logs); bounded recent logcat (last 200 lines, app/crash/ANR filter) showed
  ActivityManager `START`, `Start proc ... pid=30471 ... abi=arm64-v8a`, `Displayed ... +318ms`,
  window visibility/timeline events, and zero `FATAL EXCEPTION`/`ANR in` lines. No broad logs,
  screenshots, framebuffer reads, input injection, unlocking, wake management, device config
  change, reboot, root or unrelated operations were performed.

## 4. Limitations / validation status

VERIFIED by machine facts: prebuilt artifact identity/signature/package; exact sole authorized
`x1_na` device state; package version/versionName/permissions before and after; single install
and launch exit/status; native process running arm64-v8a; resumed/focused activity; no crash/ANR
lines in bounded recent app filter. NOT TESTED / HUMAN VALIDATION PENDING: actual visual
colors/layout/selection border, touch response/latency, panel appearance, rotation/resize,
pause/resume/window recreation/repeated lifecycle, long-run stability/performance. No physical
or optical claim is made; owner was absent and no physical interaction was required. Existing
v1/v2 artifacts/key remain as before; no device settings/security touched. Rollback was not
attempted (install succeeded); normal later package update/removal would require a separate
owner-approved task. Continue using the Le_1_Pro inbox workflow; exactly one continuous
`notify=true` watcher is resumed after ack/outbox notification with same policy/state/binding
(no rearm).
