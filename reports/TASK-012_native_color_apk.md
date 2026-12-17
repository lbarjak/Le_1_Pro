# TASK-012 — Host-only Android toolchain and native C full-screen colour-test APK

**Status: COMPLETE (host build verified only; no phone install, no runtime test, no optical
claim).** Owner-approved isolated Android SDK/NDK installation on T590 succeeded, an original
minimal native C `NativeActivity` colour-test APK was built for both device-compatible ABIs,
signed with a fresh local test-only key, and statically verified. No ADB/phone operation,
install, display ioctl, framebuffer write, root use or system package change occurred.

## 1. Provenance and inputs

| Input | Pin |
|---|---|
| Agent-Orchestrator instruction | `TASK-030` via exact-job handoff (commit `08d86ee8c2568116da4a9478e2105796fec34981`, content sha256 `c8bb710cf225997399640e1fb6c92f08cd28e2bcaa5274da2fdaa44e7632e29d`) |
| Le_1_Pro base | `9edcc1b6917aea6b1035227732b069e8a570aa06` (`task/011-display-runtime-assessment`) |
| Docs read (read-only) | `AGENTS.md`, `HERMES_WORKING_RULES.md`, `handoff/PROJECT_STATE.md`, `reports/PLAN-002_display_route_decision.md`, `reports/TASK-011_display_runtime_assessment.md` |
| Work branch | `task/012-native-color-test` (isolated worktree from the exact base) |

## 2. Installed isolated SDK/NDK toolchain

Location (user-owned, no sudo/root, no `/usr` or shell profile edits):
`~/.local/share/le1pro-android-sdk/` (mode 700), SDK root `.../sdk`.

| Component | Version / evidence |
|---|---|
| Android command-line tools | `cmdline-tools` 12.0 (`sdkmanager --version` = 12.0), from official `https://dl.google.com/android/repository/commandlinetools-linux-11076708_latest.zip` (153,607,504 bytes; computed SHA256 `2d2d50857e4eb553af5a6dc3ad507a17adf43d115264b1afc116f95c92e5e258`) |
| Platform | `platforms;android-21` (`platforms/android-21/android.jar`, 25,845,286 bytes), installed by `sdkmanager` from the official Google repository (version 2) |
| Build-tools | `build-tools;28.0.3` (`aapt`, `aapt2` 2:19, `zipalign`, `apksigner` 0.8, `d8`/`dx` present), installed by `sdkmanager` from the official repository |
| NDK | `ndk;26.3.11579264` = **r26d**, clang 17.0.2, API-21 wrappers `aarch64-linux-android21-clang` and `armv7a-linux-androideabi21-clang` present; `source.properties` `Pkg.Revision = 26.3.11579264`, `Pkg.ReleaseName = r26d`; r26d is the pinned stable API21-capable NDK referenced in the task |
| JDK used | system `/usr/lib/jvm/java-21-openjdk-amd64` (JDK 21) for keytool/apksigner; no JDK installation or downgrade |
| Licenses | official `sdkmanager --licenses` flow accepted (log in isolated `downloads/licenses.log`); no sign-in, no unrelated package |
| Size / disk | installed tree 2,735,881,671 bytes (~2.6 GiB); free space after install 77,624,406,016 bytes; no SDK/NDK archive, keystore, binary or APK committed |

`sdkmanager` install log: `downloads/install.log`; no publisher checksum was invented for
`platform`/`build-tools`/`ndk` archives — they were fetched and checksum-verified by the official
`sdkmanager` repository metadata, and installed component versions/paths are recorded above and
under `sdk/*/source.properties` or `sdk/package.xml`. No dependency outside the isolated dir was
added; caches/HOME for sdkmanager were kept under that dir.

## 3. Original native C application and build system

`native-color-test/` in the worktree (original code, no third-party libraries, no Java source):

- `AndroidManifest.xml` — package `hu.barjak.le1pro.colortest`, versionCode 1 / versionName 1.0,
  `minSdkVersion=21`, `targetSdkVersion=21`, `android:hasCode="false"`, one
  `android.app.NativeActivity` exported launcher activity, `android.app.lib_name=colortest`,
  `Theme.NoTitleBar.Fullscreen`, **zero permissions**, no services/background components.
- `colortest.c` — NativeActivity lifecycle callbacks; on native window create/resize/redraw and
  resume sets `AWINDOW_FLAG_FULLSCREEN` and fills the ordinary `ANativeWindow` using
  `ANativeWindow_setBuffersGeometry(..., WINDOW_FORMAT_RGBA_8888)`, `ANativeWindow_lock`,
  stride/format/bounds-checked fill, `ANativeWindow_unlockAndPost`; logs only integer error
  codes; releases state on destroy; no animation, retry, root, ioctl, `/dev/graphics` or
  display-setting/wake call. Back/Home exits normally (standard activity lifecycle).
- `fill.h` / `fill.c` — pure C solid-green row fill: accepts only RGBA_8888/RGBX_8888, checks
  width/height (1..8192), stride (width..16384), non-null buffer and overflow; writes only the
  visible width bytes per row, leaving stride padding untouched; pattern bytes
  `00 FF 00 FF` yield green under either RGBA or RGBX byte order.
- `tests/test_fill.c` — host-only tests (run by build): valid geometry, stride padding and guard
  bytes untouched, RGBA/RGBX accepted, invalid dimensions/stride/format/null refused with
  expected error codes. Result: **host fill tests PASSED (2 tests, 0 failures)**.
- `build.sh` — deterministic host build: host test → NDK API21 clang builds both ABIs →
  `aapt2 link` manifest-only APK → add stored libs with fixed timestamps → `zipalign` → local
  test keystore generation/`apksigner` sign → `zipalign -c`/v1 signature check. Outputs and the
  test-only keystore/password file (both 0600, build dir 700) stay under the private build dir;
  `.gitignore` excludes them.
- `README.md` — toolchain, build command, artifact/next-step notes.

## 4. Build and static verification results

Build command (JDK 21 on PATH; no device):

```
PATH=/usr/lib/jvm/java-21-openjdk-amd64/bin:$PATH \
LE1PRO_ANDROID_SDK=$HOME/.local/share/le1pro-android-sdk/sdk \
LE1PRO_COLOR_BUILD=$HOME/.local/share/le1pro-android-sdk/build/native-color-test \
bash native-color-test/build.sh
```

- Final APK (stored outside Git in the private build path):
  `/home/lbarjak/.local/share/le1pro-android-sdk/build/native-color-test/le1pro-colortest.apk`
- Size **25,074 bytes**; SHA256 **`91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d`**
- Reproducibility: two consecutive builds with the same local key produced byte-identical APK
  (observed sha256 `c21e9af0229f7832ec23847cafe2971c27450edaa346922383012b65da4fde05` in the
  scratch build; the final preserved build uses its own fresh local test key and has the hash
  above); source/libs timestamps fixed, libs stored uncompressed.
- `apksigner verify --verbose --min-sdk-version 21` → **Verifies**; **v1 JAR signing: true**;
  v2 signing: true; 1 signer. `zipalign -c 4` → passed.
- `aapt dump badging`: package `hu.barjak.le1pro.colortest`, sdkVersion `21`, targetSdkVersion
  `21`, launchable-activity `android.app.NativeActivity` label `Le1Pro ColorTest`, native-code
  `arm64-v8a` `armeabi-v7a`; `aapt dump permissions` shows no permission entries; manifest
  xmltree confirms `hasCode=false`, `exported=true`, `lib_name=colortest`, min/target 21.
- APK contents (7 entries): `AndroidManifest.xml`, `resources.arsc`, `lib/arm64-v8a/libcolortest.so`
  (8,056 B stored), `lib/armeabi-v7a/libcolortest.so` (6,080 B stored), and v1 `META-INF`
  `MANIFEST.MF`/`LE1PRO-T.SF`/`LE1PRO-T.RSA`; **no `classes.dex`** (no Java code).
- ELF checks (`llvm-readelf`): arm64-v8a = ELF64 AArch64 shared object; armeabi-v7a = ELF32 ARM
  shared object; both `NEEDED`: `libandroid.so`, `liblog.so`, `libdl.so`, `libc.so`; no
  `libc++`/`libstdc++` dependency, no TEXTREL; `ANativeActivity_onCreate` exported; no C++
  runtime imports beyond C runtime `__cxa_*` symbols provided by libc.
- Local key/permissions: fresh test-only PKCS12 key in the build dir (`le1pro-test.keystore` and
  `.keystore-pass`, 0600; build dir 700); never committed, never printed; no owner key used.

## 5. Limitations and proposed next approval

- **Not runtime-tested:** no APK install, launch, rendering or optical observation was done; the
  existing pinned device panel was OFF during TASK-011 and must be woken/unlocked by the owner.
  Static/API compatibility is established, not Android 5.0.2 runtime behaviour.
- **No phone operation** in this task: no ADB, push/install, input, root, ioctl, reboot or
  display change; no automatic deployment; SDK/NDK and build artifacts are host-local only.
- **Next owner approval (single step):** install this one test APK on the owner's Le_1_Pro and
  briefly launch it while the owner has woken/unlocked the phone and watches the whole screen
  for a solid green full-window result, then exit normally (Back/Home). Proposed plain-language
  question (no menu): *"Engedélyezed, hogy egy külön következő lépésben telepítsem és röviden
  elindítsam ezt az egy teszt APK-t az ébren lévő telefonon, miközben te a képernyőt nézed?"*
  That live install/visual test is a separate task/approval; no automatic follow-up here.
- If the APK later fails to install or render on the device, preserve sanitized diagnostics and
  stop; do not retry blindly or add permissions/root/framebuffer tricks.

## 6. Publication

Only `reports/TASK-012_native_color_apk.md`, `native-color-test/` source/build script/README and
`.gitignore` were added on `task/012-native-color-test`; no binaries, keystore, SDK/NDK archives
or APK were committed; `main` untouched. Base commit
`9edcc1b6917aea6b1035227732b069e8a570aa06`; report-bearing commit recorded in the completion
message.
