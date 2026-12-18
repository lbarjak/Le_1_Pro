# Le_1_Pro — native LVGL HMI on an obsolete Android phone

**Status: paused · experimental · archived baseline (2026-12-18) · not a product.**
Development is paused at a working native C / `NativeActivity` + LVGL prototype for a legacy
LeTV Le 1 Pro (`x1_na`, Android 5.0.2 / API 21). This is an engineering record and a small
hardware-validated experiment, not a supported or safety-rated application. Future
usage-specific work is separate and has not started. Nothing here has been certified, and
physical behaviour was validated by the owner on one device, not by a test suite.

<p align="center">
  <img src="docs/images/Letv-one-pro.jpg" alt="LeTV Le 1 Pro phone, front display and rear panel" height="360">
</p>

<p align="center"><em>Owner-supplied image of the Le 1 Pro. The repository copy is a metadata-stripped,
sanitized JPEG; no device serial, IMEI, QR code, address or personal surroundings are visible.</em></p>

## What this is

A minimal **native Android HMI** written in C with no Java/dex code, no permissions, no root
requirement and no network stack. On the tested Android 5.0.2 installation, a `NativeActivity`
owns an `ANativeWindow`, receives touch through `AInputQueue` on an `ALooper`, renders three
large stacked **red / yellow / green** controls with **LVGL v8.3.11**, and posts a complete
retained frame once per refresh. Basic display, touch selection, launcher icon and
opening/closing/reopening were confirmed by the owner; exhaustive lifecycle, performance and
long-run behaviour were not.

The earlier direct-framebuffer experiments on the same device were optically unconfirmed; that
route is closed and is not used by this application. No MQTT, telemetry, cloud service,
background service, media pipeline or persistent configuration is implemented.

## Hardware under test

| Component | Observed reference hardware |
|---|---|
| Device | LeTV Le 1 Pro, codename `x1_na` |
| SoC | Qualcomm Snapdragon 810 (`MSM8994`), 64-bit |
| Kernel / userspace | Linux 3.10.49 aarch64; Android 5.0.2 (API 21), EUI 5.5.014S community port |
| Display | 1440×2560 physical panel (driven through Android Surface / `ANativeWindow`) |
| Memory / storage | 4 GB RAM / 64 GB storage nominal |
| App target | Package `hu.barjak.le1pro.colortest`, label **Le1Pro LVGL HMI** |

These are properties of the single reference unit and its installed ROM, not universal
hardware requirements or a compatibility guarantee for other LeTV devices.

## Verified baseline

| Item | Evidence |
|---|---|
| Native C `NativeActivity` app, no Java/dex, **zero Android permissions** | `native-lvgl-hmi/`, TASK-044 report |
| LVGL **v8.3.11**, pinned upstream commit `74d0a816a440eea53e030c4f1af842a94f7ce3d3`, MIT | pinned source verification in TASK-044; `native-lvgl-hmi/lv_conf.h` |
| Retained RGBA8888 frame + 64×64 partial LVGL buffer; `flush_cb` clips/converts partial areas, `monitor_cb` posts one complete frame per refresh | host tests `test_hmi_model`, `test_frame`; source audit |
| Single-thread `ALooper` + `AInputQueue` + 30 ms `timerfd`; bounded `lv_tick_inc` / `lv_timer_handler` | source in `native-lvgl-hmi/lvgl_hmi.c` |
| Three stacked red/yellow/green controls; exclusive single-tap selection; no double activation on duplicate up/cancel/multi-touch | host tests `test_hmi_model` |
| arm64-v8a + armeabi-v7a APK, signed with existing test key, versionCode **4** / versionName **1.3**, five density launcher PNGs | TASK-046 build/badging report; local artifact SHA-256 `7c60d565e79e2ab0643b67c3a1c1b16eb74e93029c3fcfcfc1783e0e466862cc` |
| Ordinary same-package `adb install -r` and explicit activity launch verified on the sole authorized device | TASK-045/046 reports |
| **Human validation:** v2 colour/touch, v3 LVGL display/touch selection, v4 launcher icon and open/close/reopen | `reports/OBS-002_native_color_touch_owner.md`, `reports/OBS-003_native_lvgl_hmi_owner.md`, `reports/OBS-004_launcher_icon_owner.md` |

**Not tested / not claimed:** MQTT or any network capability; long-run stability; measured
latency or performance; rotation, resize, pause/resume or exhaustive lifecycle transitions;
full physical panel coverage; multimedia; any usage-specific application. Machine readback is
not optical proof — the human-validation records above are the authority for visible
behaviour.

## Architecture

### Native application and display ownership

```mermaid
graph LR
  subgraph device["Le 1 Pro · Android 5.0.2 (API 21)"]
    ACT["NativeActivity<br/>native C · no Java/dex"]
    LOOPER["ALooper<br/>main thread"]
    INPUT["AInputQueue<br/>touch events"]
    TIMER["timerfd · 30 ms<br/>lv_tick_inc + lv_timer_handler"]
    MODEL["hmi_model<br/>3 controls · exclusive single-tap"]
    LVGL["LVGL v8.3.11<br/>64×64 partial draw buffer"]
    FRAME["retained RGBA8888 frame"]
    WINDOW["ANativeWindow<br/>lock / unlockAndPost"]
  end

  INPUT -- "touch callback" --> LOOPER
  TIMER -- "timer callback" --> LOOPER
  LOOPER --> LVGL
  LOOPER --> MODEL
  MODEL --> LVGL
  LVGL -- "flush_cb: clip + convert<br/>partial area" --> FRAME
  LVGL -- "monitor_cb: once per refresh" --> WINDOW
  FRAME -- "copy with stride handling" --> WINDOW

  classDef dev fill:#0f2b3d,stroke:#4fc3f7,stroke-width:2px,color:#e6f5ff
  classDef render fill:#1f2a13,stroke:#9ccc65,stroke-width:2px,color:#f1f8e9
  classDef input fill:#3a1f13,stroke:#ffb74d,stroke-width:2px,color:#fff3e0
  class ACT,LOOPER,WINDOW dev
  class LVGL,FRAME,MODEL render
  class INPUT,TIMER input
```

### Rendering and input path

```mermaid
sequenceDiagram
  autonumber
  participant T as Touch / timer
  participant A as ALooper (main thread)
  participant M as hmi_model
  participant L as LVGL v8.3.11
  participant R as Retained RGBA8888 frame
  participant W as ANativeWindow

  T->>A: AInputQueue touch or 30 ms timerfd tick
  A->>M: validate single-finger selection / tick LVGL
  M->>L: update selected button state
  A->>L: lv_timer_handler()
  L->>R: flush_cb per partial area (clip + convert)
  L-->>A: lv_disp_flush_ready()
  L->>A: monitor_cb after completed refresh
  A->>W: lock → copy full frame → unlockAndPost
  Note over A,W: One complete frame posted per refresh;<br/>no partial intermediate posts
```

### Development workflow (archived)

```mermaid
graph LR
  OWNER["Owner<br/>hardware · physical validation"]
  CHATGPT["ChatGPT<br/>architect · supervisor · review"]
  HERMES["Hermes Agent<br/>approved implementation · tests"]
  REPO["GitHub repository<br/>task branches · sanitized reports<br/>v1.3.0 tag · archive tags"]

  OWNER <--> CHATGPT
  CHATGPT -- "task specification" --> REPO
  REPO -- "approved task" --> HERMES
  HERMES -- "source + sanitized report" --> REPO
  REPO -- "review evidence" --> CHATGPT
  OWNER -- "free-text observations" --> CHATGPT

  classDef human fill:#3a1f13,stroke:#ffb74d,stroke-width:2px,color:#fff3e0
  classDef agent fill:#0f2b3d,stroke:#4fc3f7,stroke-width:2px,color:#e6f5ff
  classDef repo fill:#241a3a,stroke:#b39ddb,stroke-width:2px,color:#f3e5ff
  class OWNER human
  class CHATGPT,HERMES agent
  class REPO repo
```

## Source, build prerequisites and reproducibility limits

Source lives under `native-lvgl-hmi/`: `lvgl_hmi.c`, `frame.c/.h`, `hmi_model.c/.h`, `lv_conf.h`,
`AndroidManifest.xml`, tests, deterministic icon generator/resources and `build.sh`. The stable
code baseline is the `production`/`develop` pin
`20dd0494933ff90f4a960bc1250dc45eebde65ce`, tagged **`v1.3.0`**
(https://github.com/lbarjak/Le_1_Pro/tree/v1.3.0). `main` carries this public README and the
closure/archive index.

**This is not a standalone build for strangers.** `build.sh` intentionally fails closed and
expects a host already provisioned with:

- Android SDK with NDK r26d, build-tools 28.0.3 and platform `android-21`;
- a local checkout of official LVGL **v8.3.11** at commit
  `74d0a816a440eea53e030c4f1af842a94f7ce3d3` (MIT), not downloaded by the build script;
- the **existing local test signing key and passfile** (kept outside Git, mode `0600`) and
  preserved legacy v1/v2/v3 artifacts for the script's fail-closed digest checks.

The signing key, passfile and generated APKs are not committed; therefore a stranger cannot
reproduce the exact signed artifact from this repository alone. A future owner-provisioned
host can rebuild v4 with:

```bash
export LE1PRO_ANDROID_SDK=/path/to/android-sdk
export LE1PRO_V1_DIR=/path/to/preserved-v1-artifacts
export LE1PRO_V2_DIR=/path/to/preserved-v2-artifacts
export LE1PRO_V3_DIR=/path/to/preserved-v3-artifacts
export LE1PRO_LVGL_DIR=/path/to/lvgl-8.3.11
bash native-lvgl-hmi/build.sh
```

The build runs the host unit tests, compiles LVGL + app for `arm64-v8a` and `armeabi-v7a`, writes
the v4 APK into a separate build directory, and verifies package/version, five density icon
paths, signatures, zero permissions and absence of `classes.dex`. The current local v4 APK
(not in Git) is 1,225,604 bytes with SHA-256
`7c60d565e79e2ab0643b67c3a1c1b16eb74e93029c3fcfcfc1783e0e466862cc`.
See `native-lvgl-hmi/README.md` at the pinned release for detailed design notes.

## Normal app launch

On the reference device the app is installed as **Le1Pro LVGL HMI**
(`hu.barjak.le1pro.colortest`, versionCode 4 / versionName 1.3):

- **Owner use:** open the launcher icon **Le1Pro LVGL HMI**; close/reopen as a normal Android
  app. No root, special permission, network or background service is involved.
- **With authorized ADB:** `adb shell am start -n hu.barjak.le1pro.colortest/android.app.NativeActivity`
  starts the existing activity. Installation/reinstallation and all device changes require an
  explicit owner-approved task; do not bypass lockscreen/wake/security or manipulate launcher
  settings.

## Evidence and archive index

Sanitized reports and task specifications are preserved in `reports/` and `tasks/`. Key records:
TASK-044 (native LVGL HMI implementation/build), TASK-045 (first device deployment), TASK-046
(launcher icon and v4), TASK-047 (closure/archival), and the owner-validation notes OBS-002,
OBS-003 and OBS-004.

Branches at closure: `main` (this documentation), `production` and `develop` (stable code,
tag `v1.3.0`), and the dedicated inbox branch. Every earlier agent/handoff/supervisor/task
branch was preserved as an immutable tag under `archive/2026-12-18/<original-branch-name>`
before its branch ref was removed; the archive tags remain available for evidence:

<details>
<summary>Archived branches (22 tags)</summary>

- `archive/2026-12-18/agent/pilot-004-scanout-plan`
- `archive/2026-12-18/handoff/preliminary-assessment`
- `archive/2026-12-18/supervisor/obs-001-native-color`
- `archive/2026-12-18/supervisor/obs-002-native-color-touch`
- `archive/2026-12-18/supervisor/plan-002-native-surface`
- `archive/2026-12-18/task/001-initial-assessment`
- `archive/2026-12-18/task/002-adb-assessment`
- `archive/2026-12-18/task/003-native-smoke`
- `archive/2026-12-18/task/004-display-probe`
- `archive/2026-12-18/task/005-root-research`
- `archive/2026-12-18/task/006-root-display-probe`
- `archive/2026-12-18/task/007-visibility-trial`
- `archive/2026-12-18/task/008-visibility-confirmation`
- `archive/2026-12-18/task/009-fullscreen-color`
- `archive/2026-12-18/task/010-scanout-source-research`
- `archive/2026-12-18/task/011-display-runtime-assessment`
- `archive/2026-12-18/task/012-native-color-test`
- `archive/2026-12-18/task/013-native-color-live`
- `archive/2026-12-18/task/014-native-color-touch`
- `archive/2026-12-18/task/044-inbox-smoke`
- `archive/2026-12-18/task/045-lvgl-device-trial`
- `archive/2026-12-18/task/046-launcher-icon`

</details>

## Licensing

No project-wide license file has been selected for this repository; that decision belongs to
the owner. The pinned LVGL dependency is **MIT** licensed (© LVGL authors); see its upstream
licence before redistributing. Do not assume the application source carries a license merely
because it is publicly visible.

## Safety and evidence notes

This was a read-only-to-controlled experiment on one legacy device. Earlier unreviewed
framebuffer writes were optically unconfirmed and are closed; no firmware, bootloader, root
provisioning, security settings or system partitions were changed. The repository contains no
credentials, signing keys, raw device dumps or personal device contents. Commit metadata,
historical local paths and owner observations are retained in history as project evidence;
they are not active authorizations. The project remains paused.
