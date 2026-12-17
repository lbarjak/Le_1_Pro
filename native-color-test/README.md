# Le 1 Pro native C colour-cycle/touch test APK (v2; TASK-014 / TASK-032)

Minimal original NativeActivity application (`android:hasCode="false"`, no Java source, no
permissions, no third-party code) using the supported `ANativeWindow_lock`/`unlockAndPost`
API. No `/dev/graphics`, root, ioctl, framebuffer write, network, background work, display-setting
change or forced wake/unlock. Same package/component/ABI/API as v1.

v2 behaviour: fresh launch fills the window red (255,0,0). One normal single-finger tap
anywhere in the application content changes red → yellow (255,255,0) → green (0,255,0) → red,
repeating; `taps` counts validated taps. No timer-driven colour change; resizes/redraw/resume
repaint the current colour without advancing. Back/Home exits normally (system bars, if any,
remain system-controlled; no whole-physical-panel claim beyond owner observation).

## Layout

- `AndroidManifest.xml` — same package `hu.barjak.le1pro.colortest`, versionCode 2 /
  versionName 1.1, min/target SDK 21, one exported `android.app.NativeActivity` launcher,
  `android.app.lib_name=colortest`, fullscreen framework theme, `hasCode=false`, zero permissions.
- `colortest.c` — NativeActivity lifecycle, NativeWindow redraw of the current colour,
  `AInputQueue`/`ALooper` input-queue lifecycle, single-finger tap state machine integration,
  minimal `le1pro-colortest` tag logging (posted colour/tap counts/errors only, no coordinates).
- `fill.h` / `fill.c` — stride/format-safe solid RGB fill (`fill_solid_rows`) plus v1 wrapper.
- `colour.h` / `colour.c` — red/yellow/green cycle state and RGB values.
- `touch_state.h` / `touch_state.c` — host-testable single-finger tap state machine: advance
  only on validated single-pointer release; pointer-down/up, multi-touch, cancel, moves,
  pointer-id mismatch and unrelated events never advance.
- `tests/test_fill.c` — host-only tests for all three colours/padding/formats/invalid bounds,
  colour cycle and touch state machine.
- `build.sh` — deterministic host-only build using the **existing v1 signing key** and a
  separate v2 output directory; fails closed if the original v1 APK digest
  (`91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d`), key or 0600 passfile is
  absent/mismatched; verifies v1+v2 signing, matching public certificate SHA256 digest,
  versionCode 2/versionName 1.1, package, SDK 21, both ABIs, no permissions and no classes.dex.

## Build (host only; no ADB)

```bash
export LE1PRO_ANDROID_SDK="$HOME/.local/share/le1pro-android-sdk/sdk"
export LE1PRO_V1_DIR="$HOME/.local/share/le1pro-android-sdk/build/native-color-test"
bash native-color-test/build.sh
```

The v1 APK (`$LE1PRO_V1_DIR/le1pro-colortest.apk`), its private test-only keystore and 0600
password file are kept unchanged; the v2 output defaults to
`$HOME/.local/share/le1pro-android-sdk/build/native-color-touch-v2/le1pro-colortest-v2.apk`.
No key is generated, copied into the repo or printed. Build outputs/APK/keystore stay git-ignored;
no signed APK, binary, key or password is committed.

## Live v2 update / optical test (separate owner approval only)

The live step uses one standard `adb install -r` of this same signed package (no other flags or
root), then one normal launch; no automatic deployment from this repository. The app may remain
installed/foreground; the owner exits with Back/Home and reports visual/touch observation
directly in ChatGPT (not via a Hermes menu). Machine logs confirm posted colours/transitions
only after a successful fill+unlockAndPost; they are not optical proof.
