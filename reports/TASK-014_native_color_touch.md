# TASK-014 — Native C colour-cycle and touch test (v2) on Le 1 Pro

**Status: PASS (machine update + launch + posted colour/touch-transition logs verified);
physical optical/touch observation NOT YET RECORDED by owner-to-Hermes evidence.** One standard
signed update (`adb install -r`) of the v2 APK and one launch succeeded on the single authorized
Le 1 Pro; the app remains installed/foreground for owner observation and normal Back/Home exit.
Machine logs confirm posted colours and tap counts, not visual/physical verification.

## 1. Provenance and inputs

| Input | Pin |
|---|---|
| Agent-Orchestrator instruction | `TASK-032` (commit `64196dcef9c43536d3ebf7b26393e9fd7d178833`, content sha256 `0487eaf3cbf4930369fd27d39b1337449d30f29876f9f8ba085a14845c9ce546`) |
| Le_1_Pro base | `09c74101add9057a507ad1bd510ff6b9677d588c` (`supervisor/obs-001-native-color`) |
| Owner observation | `reports/OBS-001_native_color_owner.md`: owner optical PASS for v1 green after manual install confirmation |
| Work branch | `task/014-native-color-touch` (isolated worktree from the exact base) |

Preserved v1: original APK digest rechecked before and after
`91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d` (unchanged); original
keystore and 0600 password file unchanged (0600, not printed, not copied into Git). No new key,
no new dependency, no install/security setting change.

## 2. Implemented v2 (same package/component/ABI/API)

`native-color-test/` extended on the branch (no Java, no third-party libs, no permissions):

- Manifest: same package/component, **versionCode 2 / versionName 1.1**, min/target SDK 21,
  `hasCode=false`, `lib_name=colortest`, fullscreen framework theme, zero permissions.
- `colortest.c`: NativeActivity lifecycle; fresh launch red (255,0,0); validated single-finger
  tap advances red→yellow (255,255,0)→green (0,255,0)→red; resume/resize/redraw repaint the
  current colour without advancing; no timer or animation. Supported `AInputQueue`/`ALooper`
  attach/detach lifecycle with pre-dispatch/finish, only touchscreen motion events handled;
  pointer down/up, moves, cancel, multi-touch, pointer-id mismatch and unrelated events are
  ignored/non-advancing; queue/window teardown safely clears pointers. Minimal `le1pro-colortest`
  logs only after successful fill+`unlockAndPost` (`posted colour=<name> taps=<n>`, `tap
  transition=<name> taps=<n>`) plus sanitized error codes; no coordinates, no raw input logging.
- `colour.h/.c`: red/yellow/green state, RGB values, cycle/tap counter. `fill.h/.c`:
  `fill_solid_rows` for all RGB colours, stride/format/overflow hard checks, padding untouched;
  v1 `fill_green_rows` kept. `touch_state.h/.c`: host-testable single-finger tap state machine.
- `tests/test_fill.c`: 4 host tests, **0 failures** — all three colours/padding, RGBA/RGBX,
  invalid dims/stride/format/null; colour cycle/taps wrap; tap state machine (down/up, duplicate
  up, up-without-down, move, cancel, multi-touch, pointer-id change, unrelated events).
- `build.sh`: separate v2 output dir; fails closed if v1 APK digest/key/0600 passfile missing or
  mismatched; builds both ABIs with NDK r26d API21; signs with the existing v1 test key; checks
  v1+v2 signing, exact same public certificate SHA256, versionCode 2/1.1, package, SDK21, both
  ABIs, no permissions, no `classes.dex`, zipalign. README updated for v2/key separation/update.

## 3. Host build verification

- New APK (separate private path):
  `/home/lbarjak/.local/share/le1pro-android-sdk/build/native-color-touch-v2/le1pro-colortest-v2.apk`
- Size **41,458 bytes**; SHA256 **`c32fe10da62fdd5b54eefd011aa81a64131517e760dfc0675c4f3e64a3a24549`**
- `apksigner verify --verbose --min-sdk-version 21`: Verifies, **v1 JAR true**, v2 true, one
  signer; `zipalign -c 4` passed.
- Public certificate SHA256 digest matches v1 exactly:
  `18e2ea48d3be3f252ceeb88e50bbc77eaaf1aa0931e7fb371986fbddb7e4f93a` (v1 and v2).
- `aapt dump badging`: package `hu.barjak.le1pro.colortest`, versionCode `2`, versionName `1.1`,
  min/target 21, launchable `android.app.NativeActivity`, native-code `arm64-v8a` `armeabi-v7a`;
  permissions dump has only the package line (zero permissions); archive has 7 entries, no
  `classes.dex`; ELF64 AArch64 and ELF32 ARM, NEEDED only `libandroid.so`, `liblog.so`,
  `libdl.so`, `libc.so`, no TEXTREL; `ANativeActivity_onCreate` exported.
- v1 source/commit remains in ancestry (`8f3d363…` → `09c7410…` base → this branch); no binary,
  APK, keystore or password committed; `.gitignore` covers build outputs.

## 4. Device trial (one target, standard update once, one launch)

- Target validation: exactly one ADB device, `x1_na` / Android 5.0.2 / SDK 21 /
  `Le1PRO_14S_ROW_CUOCO92` / kernel `3.10.49-perf-ge57b843` / `aarch64` / primary ABI
  `arm64-v8a`; serial local-only, not published.
- Installed package before update: `package:/data/app/hu.barjak.le1pro.colortest-1/base.apk`,
  `versionCode=1`, `versionName=1.0`, `primaryCpuAbi=arm64-v8a`, `secondaryCpuAbi=null`.
  Display before update/launch: `mWakefulness=Awake`, `mInteractive=true`, `Display Power:
  state=ON`, `mScreenState=ON`, `mScreenOnFully=true`, `mShowingLockscreen=false` (owner
  awake/unlocked manually; no Hermes input/wake/unlock).
- v2 APK SHA256 rechecked immediately before use; familiar blutty played. Standard update once
  (`adb -s <local serial> install -r <v2 APK>`, no other flags/root) from
  `2026-12-17T21:01:13Z` to `21:01:24Z`: device-side prompt line
  `Please select on your phone whether can install the app by The ADB command!` followed by
  `Success`, exit **0**. Hermes did not touch/approve the prompt or change security settings;
  whether the owner selected any "don't show again" option is UNKNOWN and not changed by Hermes.
- Post-update package verification: `/data/app/hu.barjak.le1pro.colortest-2/base.apk`,
  `versionCode=2`, `versionName=1.1`, `primaryCpuAbi=arm64-v8a`; display `Awake/ON`.
- Launch notice: blutty played and plain Hungarian text printed:
  `Nézd a Le_1_Pro kijelzőjét. Pirosról indul. Érintsd meg háromszor, egyesével: sárga, zöld, piros. Írd meg a ChatGPT-nek, mit láttál.`
  then ~4 s pause. Single `am start -W -n hu.barjak.le1pro.colortest/android.app.NativeActivity`
  at `2026-12-17T21:02:41Z`: `Status: ok`, `ThisTime: 246`, `TotalTime: 246`, `WaitTime: 300`,
  `Complete`, exit **0**; no retry. Post-launch (`21:02:42Z`): `pid=10857`,
  `dumpsys activity top` shows `ACTIVITY hu.barjak.le1pro.colortest/android.app.NativeActivity
  ... pid=10857`, display `mScreenState=ON`.
- Bounded app-tag-only log observation (only `logcat -d -v time -s le1pro-colortest`, filtered to
  `posted colour=|tap transition=|failed:`, no global clear, up to 45 s; observation ended
  `21:02:55Z`, 13 s after launch): initial `posted colour=red taps=0` (window
  create/redraw/resume); then machine-logged transitions:
  `yellow taps=1` (22:02:44.624 device time), `green taps=2` (22:02:46.169), `red taps=3`
  (22:02:49.109), `yellow taps=4` (22:02:50.206), `green taps=5` (22:02:52.491), `red taps=6`
  (22:02:53.714), `yellow taps=7` (22:02:54.445), `green taps=8` (22:02:55.149); each transition
  was followed by a successful `posted colour=... taps=...` line; **no `failed:` error lines**.
  No commands were sent after the observation budget ended.

## 5. Machine vs optical separation and limitations

- **Machine PASS:** verified host gates, single v2 update (`versionCode 2`), single launch,
  foreground activity/PID, awake display, and machine-logged posted colour transitions with
  validated single-finger tap counts 1..8 cycling yellow/green/red repeatedly without error.
  This proves the touch events were delivered to the app and the app posted the colour state;
  it is **not** proof of the physical displayed colour or of the owner's touch experience.
- **Optical/touch physical observation: NOT YET RECORDED** via direct owner-to-Hermes evidence.
  The owner reports directly in ChatGPT (not a Hermes menu); no chat transcript is read. The
  test was machine-exercised (8 logged tap transitions), but physical colour/touch verification
  awaits owner observation. No whole-physical-panel/navigation-bar coverage is claimed.
- App remains installed and in the foreground (owner exits with Back/Home); no force-stop,
  input injection, root, framebuffer, ioctl, display setting, uninstall or extra package. No
  timeout/disconnect/heat/error observed; no raw dump/user data/screenshot collected.
- Tested base `09c74101add9057a507ad1bd510ff6b9677d588c`; report-bearing commit recorded in the
  completion message (a commit cannot cite its own hash). Only `native-color-test/` source/tests/
  build/docs and this report changed on the branch; no main merge.
