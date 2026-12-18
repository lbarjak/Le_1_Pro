# Le_1_Pro — paused native Android HMI baseline (closure 2026-12-18)

**Status: development paused and archived at a working baseline. This is not an active
feature project.** Owner decision: „tedd rendbe a repót, most lezárjuk, félretesszük amíg
kitalálom, mire fogom használni. Ez már egy másik történet lesz.” Any future usage-specific
project is separate and not started. No automatic tasks, device changes, builds or deployments
follow from this documentation.

## Stable release

- `production` and `develop` are pinned unchanged at
  `20dd0494933ff90f4a960bc1250dc45eebde65ce` and tagged **`v1.3.0`** (tag points to that exact
  commit; non-overwriting).
- Working deliverable: separate native C `NativeActivity` app using **LVGL v8.3.11** (pinned
  upstream commit `74d0a816a440eea53e030c4f1af842a94f7ce3d3`, MIT) under `native-lvgl-hmi/`.
  Package `hu.barjak.le1pro.colortest`, application label **Le1Pro LVGL HMI**, versionCode **4**
  / versionName **1.3**, min/target SDK 21, native ABIs arm64-v8a + armeabi-v7a, zero
  permissions, no Java/dex, existing test-only signing key/certificate
  (`18e2ea48…` SHA-256). Three stacked large red/yellow/green LVGL controls; exclusive
  single-tap selection; temporary deterministic launcher icon (dark panel with red/yellow/green
  bands) in five density PNGs; retained-frame draw with one full frame post per refresh.
- `main` was fast-forwarded to stable production (`20dd049…`) before this closure documentation
  commit; closure docs now sit ahead on `main` only. `production`/`develop` remain the immutable
  code release references; `main` is the repository archive/closure index.
- Working v4 artifact remains local (outside Git):
  `~/.local/share/le1pro-android-sdk/build/native-lvgl-hmi-v4/le1pro-lvglhmi-v4.apk`,
  1,225,604 bytes, SHA-256
  `7c60d565e79e2ab0643b67c3a1c1b16eb74e93029c3fcfcfc1783e0e466862cc`.
  Prior local artifacts/keys are preserved: v3
  `.../build/native-lvgl-hmi/le1pro-lvglhmi.apk` (`d0ca423c…`), v2
  `.../build/native-color-touch-v2/le1pro-colortest-v2.apk` (`c32fe10d…`), v1 color-test;
  keystore/password remain local 0600 and are never committed. Current device runtime is left
  unchanged; app is installed as versionCode 4/1.3.

## Verified scope and limits

VERIFIED / HUMAN CONFIRMED:

- Host implementation/tests/builds: deterministic `test_hmi_model` and `test_frame` host tests OK;
  both ABIs, package/badging/icon density resources/signatures, zero permissions/no dex; v4
  ordinary same-package `adb install -r` succeeded on sole authorized `x1_na` and package
  manager resolves `hu.barjak.le1pro.colortest/android.app.NativeActivity` with
  MAIN/LAUNCHER (TASK-044/045/046 reports; archived tags in index below).
- Owner-confirmed v2 native C color cycle + touch (reports/OBS-002), v3 LVGL visual display +
  touch selection (reports/OBS-003), and v4 launcher icon plus opening/closing/reopening in
  ordinary use (reports/OBS-004; owner words „nagyon szuper lett! bezárható, megnyitható
  rendben.”). Basic visual/touch/launcher behavior is human-validated; machine facts do not
  replace owner observation.

NOT TESTED / NOT CLAIMED: exhaustive lifecycle/rotation/resize/pause/resume transitions,
long-run stability, measured latency/performance, full physical panel coverage, multimedia,
network/MQTT, or any usage-specific application. No new tests were invented during closure.
Historical direct fbdev memory-write display trials remained optically unconfirmed; the tested
YP-G70-style direct fbdev path is closed and must not be repeated. Root, flashing, security/
SELinux changes, system modifications and unapproved persistent services are out of scope.

## Reproducible build (host-only; no device/ADB)

Historical records and sanitized evidence are in `reports/`; task specs are in `tasks/`;
`native-lvgl-hmi/` contains source, tests, icon generator/assets and `build.sh` at the stable
pin. The commands below are the closure reference for v4 (use the pinned stable source; the
frozen `native-lvgl-hmi/README.md` contains detailed design notes):

```bash
# Prerequisites already provisioned on T590 (no download performed by closure):
#   SDK: ~/.local/share/le1pro-android-sdk/sdk (NDK r26d, build-tools 28.0.3, platform android-21)
#   Pinned LVGL v8.3.11 checkout at commit 74d0a816a440eea53e030c4f1af842a94f7ce3d3
#   Existing test key/pass under .../build/native-color-test (0600, local only)
export LE1PRO_ANDROID_SDK="$HOME/.local/share/le1pro-android-sdk/sdk"
export LE1PRO_V1_DIR="$HOME/.local/share/le1pro-android-sdk/build/native-color-test"
export LE1PRO_V2_DIR="$HOME/.local/share/le1pro-android-sdk/build/native-color-touch-v2"
export LE1PRO_V3_DIR="$HOME/.local/share/le1pro-android-sdk/build/native-lvgl-hmi"
export LE1PRO_LVGL_DIR="$HOME/.local/share/le1pro-android-sdk/deps/lvgl-8.3.11"
# In a clean checkout of the stable commit:
bash native-lvgl-hmi/build.sh
```

`build.sh` fails closed on missing toolchain/platform, v1/v2/v3 artifact digest drift, key/pass
permissions (0600), LVGL commit/licence mismatch, or launcher icon regeneration/dimension drift;
it runs host tests, rebuilds arm64-v8a + armeabi-v7a, uses a separate v4 output directory
(`.../build/native-lvgl-hmi-v4/le1pro-lvglhmi-v4.apk`), checks badging/density icon paths and
signatures. No generated APK/binary/key/password belongs in Git. Re-fetching upstream LVGL in a
future task requires separate network/dependency authorization and the exact pinned commit.

## Relaunch / future device use

- Normal use on the owner's device: open the **Le1Pro LVGL HMI** launcher icon; it was verified
  openable/closable/reopenable (OBS-004). No Hermes action is needed; the device is at home and
  owner is remote-only now.
- A future device deployment/validation must be a separate owner-approved task, verify the sole
  authorized `x1_na` (Android 5.0.2/SDK 21), exact artifact digest/certificate, package state and
  screen state before acting, use only ordinary same-package `adb install -r` and explicit
  `am start -n hu.barjak.le1pro.colortest/android.app.NativeActivity` when authorized, and never
  manipulate root/settings/wake/lockscreen/screenshot/input. Physical validation belongs to the
  owner only.

## Branches and archived history

Retained live refs after closure:

- `main` — closure index/documentation (fast-forwarded to stable production, then docs commit).
- `production`, `develop` — unchanged stable code pin `20dd0494933ff90f4a960bc1250dc45eebde65ce`
  (`v1.3.0`).
- `inbox/t590` — dedicated Le_1_Pro Git inbox at
  `255d1a1936e8ee1500e72032b0558d0cb393dc87`; never edited by archival work.
- `task/047-project-closeout` — TASK-047 assignment/report branch pinned at
  `16a447b476582a4176afb02123837fd8c03540b6`; retained until supervisor closes the manifest/ack.

All other 22 obsolete agent/handoff/supervisor/task branches were preserved **before deletion**
as lightweight immutable archive tags `archive/2026-12-18/<original-branch-name>` pointing to
the exact original tip; each remote tag was independently verified to equal the original branch
tip before branch-ref removal. No unique history was erased; tags are never to be deleted or
moved. Map (original branch → archived tip; tag is `archive/2026-12-18/` + branch name):

| Original branch | Tip commit |
|---|---|
| agent/pilot-004-scanout-plan | f2f538ba3ed193e38c45a6b0e16f4a1afaeab409 |
| handoff/preliminary-assessment | 611ddc225aae03c1fa3cdd3616ab02fd829d138b |
| supervisor/obs-001-native-color | 09c74101add9057a507ad1bd510ff6b9677d588c |
| supervisor/obs-002-native-color-touch | cd0d47a8f9492c3b3d65f6b167f6b97d7c24bbf9 |
| supervisor/plan-002-native-surface | 2e976df19aa3c833ffe4f5b3547784ecaef79916 |
| task/001-initial-assessment | b828af7102e1296f8b37ecac3e0ee98d96f79c8c |
| task/002-adb-assessment | a8c6eccc28f3faf719dc7d8087c9baa386bfe004 |
| task/003-native-smoke | fff5cf35edaf63ef8817d5a7b9ce8c44e6f9fe84 |
| task/004-display-probe | 92a209c3c3037eee49102ae6b542a1b4605b26bb |
| task/005-root-research | 071e978443d33cdb56b262726ff41bf8d501f597 |
| task/006-root-display-probe | 583a9b30955a6358b76e95a11e6b4fd90263cec2 |
| task/007-visibility-trial | 3d0c0212d596f8167d0e297a1c45365513027bef |
| task/008-visibility-confirmation | 3f0a2277b9a01fa8170d8766ddf158684462f7f0 |
| task/009-fullscreen-color | e72ce6435331881c4badf5cdba8ce9aa87d84196 |
| task/010-scanout-source-research | 22c74be3d74f6100399d2914f5fcb0526e7ac9a3 |
| task/011-display-runtime-assessment | 9edcc1b6917aea6b1035227732b069e8a570aa06 |
| task/012-native-color-test | 8f3d3633e4bd757d420b934638e78af4bfdd1321 |
| task/013-native-color-live | 00f21b5bd2afd11448220553564d183610aa25f3 |
| task/014-native-color-touch | f8c7d64b58fcbcd5c2dcfb0dc949b1d00a7a586c |
| task/044-inbox-smoke | 471497574951a5f716094378f9b52d44e081ef0e |
| task/045-lvgl-device-trial | 05cb6e8a7a1ada1975f8144b67289ff52c3ba4cd |
| task/046-launcher-icon | 0c46d611b43dff4c98a05602895d2a25caf0916d |

Local-only branches/worktrees from the development session may remain on T590 and were not
force-cleaned; their local refs are not authoritative — use the archived tags/stable pins above.
Any local branch left behind must not be mistaken for unarchived unique work without inspection.

## Dedicated inbox and safe resumption

Le_1_Pro uses its own Git inbox branch `inbox/t590` and isolated local state directory
`~/.inbox-handoff-le1pro-001/` (policy `watch-delegation-policy.json`, ledger/outbox state);
do not mix it with Agent-Orchestrator mirror/ancestry state. The existing ChatGPT notification binding/outbox mechanism was preserved. Closure leaves the
watcher idle on Le_1_Pro; do not start a second watcher, do not edit policy/binding/outbox state,
do not reset/replay/force-migrate, and do not edit `inbox/t590`.
Resumption of any future task requires explicit owner authorization and a fresh approved task
from supervisor; the future usage-specific project is separate and not started. Hardware safety,
privacy and owner free-text validation rules remain in `HERMES_WORKING_RULES.md` and
`AGENTS.md` (AGENTS.md is retained as the historical handoff entry note; this README is the
current closure status/index). No firmware, personal device contents, secrets, generated binaries or raw dumps
belong in Git.

## Historical assessment snapshot

The project began 2026-12-16 with read-only capability assessment on Android 5.0.2 (EUI 5.5.014S,
CUOCO92 build), kernel 3.10.49 aarch64, MSM8994, target `x1_na`; existing SuperSU root was used
only as already authorized. Direct fb0 access is denied to ordinary shell and the tested root
framebuffer write route was optically unconfirmed/closed. Later authorized native
Surface/ANativeWindow work produced the v2 color/touch test and then the LVGL v3/v4 prototype
documented above. Earlier completed findings and sanitized reports remain accessible through
the archive tags and `reports/`; they are evidence, not active authorizations.
