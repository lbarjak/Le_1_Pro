# TASK-013 — Owner-approved single native colour APK install and visual trial

**Status: PASS (machine install + launch verified; optical result NOT YET RECORDED).** One
exact APK was installed once on the owner's single authorized Le 1 Pro and launched normally
via its exported `NativeActivity`; the app remains installed and in the foreground for the
owner to observe and exit normally with Back/Home. No owner observation was supplied directly
to Hermes during execution, so no optical/green claim is made: machine success is not proof of
the displayed colour or of the whole physical panel.

## 1. Provenance and inputs

| Input | Pin |
|---|---|
| Agent-Orchestrator instruction | `TASK-031` (commit `15129d4b98ba9ae16882aca8616ede08409856d0`, content sha256 `ac9442c1b021706d05020473f8f8ed3c00eda33614288ec9c7a235b81c65a0dc`) |
| Le_1_Pro source/report commit | `8f3d3633e4bd757d420b934638e78af4bfdd1321` (`task/012-native-color-test`) |
| Docs read | `AGENTS.md`, `HERMES_WORKING_RULES.md`, `native-color-test/README.md`, `reports/TASK-012_native_color_apk.md`, `reports/TASK-011_display_runtime_assessment.md` |
| Work branch | `task/013-native-color-live` (isolated worktree from the exact source commit) |

## 2. Pre-device verification (exact pinned APK)

- Local APK path: `/home/lbarjak/.local/share/le1pro-android-sdk/build/native-color-test/le1pro-colortest.apk`
- Size **25,074 bytes**; SHA256 **`91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d`** — matches the pinned digest; no rebuild/resign/replacement.
- `apksigner verify --verbose --min-sdk-version 21`: **Verifies**; v1 JAR signing `true`; v2
  signing `true`; one signer. `zipalign -c 4`: passed.
- `aapt dump badging/permissions`: package `hu.barjak.le1pro.colortest`, versionCode `1`,
  versionName `1.0`, minSdk `21`, targetSdk `21`, launchable-activity
  `android.app.NativeActivity`, native-code `arm64-v8a` + `armeabi-v7a`, **no permissions**.
  Manifest: `hasCode=false`, `exported=true`, `lib_name=colortest`.

## 3. Device target and read-only pre-checks

- Exactly one adb device; serial used locally only, never published. Identity measured:
  `x1_na` / Android `5.0.2` / SDK `21` / `Le1PRO_14S_ROW_CUOCO92` / kernel
  `3.10.49-perf-ge57b843` / `aarch64` / primary ABI `arm64-v8a` (expected `x1_na` baseline).
- Package-specific presence check before install: `hu.barjak.le1pro.colortest` **ABSENT**
  (no update/overwrite/uninstall risk).
- Read-only display/power state before install and again before launch: `mWakefulness=Awake`,
  `mInteractive=true`, `Display Power: state=ON`, `mScreenState=ON`; `mShowingLockscreen=false`,
  `mKeyguardDrawComplete=true`, `mScreenOnFully=true` (owner had woken/unlocked manually; no
  input/wake/unlock action by Hermes).
- No personal data, app inventory, screen capture, raw dump or unrelated log was collected.

## 4. Install (once, standard ADB, no root/flags)

```
adb -s <serial> install /home/lbarjak/.local/share/le1pro-android-sdk/build/native-color-test/le1pro-colortest.apk
```

- Started `2026-12-17T20:50:27Z`; completed `2026-12-17T20:50:38Z`; exit status **0**.
- Output included the device-side vendor confirmation line
  `Please select on your phone whether can install the app by The ADB command!` and then
  `Success` (25,074 bytes pushed). Hermes performed no phone input, approval or bypass; any
  on-device prompt decision was the owner's/device's. No `-r`, `-d`, `-g`, downgrade, bypass or
  root flag was used.
- Post-install package-specific verification:
  `package:/data/app/hu.barjak.le1pro.colortest-1/base.apk`; installed metadata
  `versionCode=1`, `versionName=1.0`, `targetSdk=21`, `codePath=/data/app/hu.barjak.le1pro.colortest-1`.

## 5. Launch and bounded machine checks

- Pre-launch display re-check: `mWakefulness=Awake`, `mInteractive=true`, `Display Power:
  state=ON`, `mScreenState=ON`.
- Familiar completion sound played on the host; short Hungarian text printed for the owner:
  `Nézd a Le_1_Pro kijelzőjét, most indul a zöld teszt.`; ~4 s pause given to look.
- Single normal launch at `2026-12-17T20:50:49Z`:
  `am start -W -n hu.barjak.le1pro.colortest/android.app.NativeActivity`
  → `Status: ok`, `Activity: hu.barjak.le1pro.colortest/android.app.NativeActivity`,
  `ThisTime: 214`, `TotalTime: 214`, `WaitTime: 263`, `Complete`; exit status **0**; no retry.
- Bounded post-launch checks (`2026-12-17T20:50:54Z`): app process present (`pid=8894`),
  `dumpsys activity top` shows `ACTIVITY hu.barjak.le1pro.colortest/android.app.NativeActivity
  ... pid=8894`, display `mScreenState=ON`; tag-only diagnostics `logcat -d -s le1pro-colortest`
  returned no application error lines.
- The app was left in the foreground, installed and running; no force-stop, no input, no
  display/lock setting change. Exit is the normal Back/Home action performed by the owner.

## 6. Optical result and limitations

- **Optical/green display: NOT YET RECORDED.** No direct owner observation was supplied to
  Hermes; the owner reports visual observation directly in ChatGPT, not through a Hermes menu.
  Machine install/launch success is **not** optical success, and the full physical panel
  (including any navigation bar/system UI) is not claimed.
- If the owner later states an observation directly to Hermes, it must be recorded verbatim
  and clearly attributed to the owner; nothing is inferred here.
- No error, crash, timeout or disconnect was observed; no root, framebuffer, ioctl, input
  injection, permission grant, reinstall or unrelated app activity occurred. The app remains
  installed as explicitly approved. A future uninstall is a separate owner decision.
- Tested source `8f3d3633e4bd757d420b934638e78af4bfdd1321`; report-bearing commit recorded in
  the completion message.
