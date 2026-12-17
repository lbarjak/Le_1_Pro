# TASK-011 — Live Le 1 Pro display runtime assessment (owner-authorized, read-only)

**Status: COMPLETE (read-only investigation).** Bounded live diagnostic exploration completed
successfully within the authorized envelope (19 diagnostic device operations, ≤ 20; ~39 s device
time, ≤ 900 s). No device write, no framebuffer write, no display-state change, no wake/unlock,
no input injection, no install, no reboot, no debugfs mount/read, no unfiltered dump crossed USB
or was stored on the host. No claim that the scanout route is solved or that optical output was
tested.

## 1. Provenance and inputs

| Input | Pin |
|---|---|
| Instruction | Agent-Orchestrator `TASK-029` (inbox handoff commit `e10b958bcc3f6da170e6d26969dcd064b1f3f00b`, content sha256 `136f0642b21a7692541afe5afa5c1aa9df659c6471eea5d8c219539f46c6b57f`) |
| Le_1_Pro base | `2e976df19aa3c833ffe4f5b3547784ecaef79916` (`supervisor/plan-002-native-surface`) |
| Docs read (read-only) | `AGENTS.md`, `HERMES_WORKING_RULES.md`, `handoff/PROJECT_STATE.md`, `reports/PLAN-001_scanout_next.md`, `reports/PLAN-002_display_route_decision.md`, `reports/TASK-009_fullscreen_color.md`, `reports/TASK-010_scanout_source_research.md` |
| Prior AO evidence | TASK-027 plan `a39a8e7c7e04…`, TASK-028 read-only precheck `6b645eca2745…` (pinned in PLAN-002) |
| Work branch | `task/011-display-runtime-assessment`, isolated clone/worktree from the exact base |

Owner authorization recorded in the pinned instruction: 2026-12-17 *„mehet tovább a project.
nyugodtan turkálhat a mobilban.”* This is a new bounded exploration scope; it does not authorize
writes, installs, policy bypass, persistent services or a later live optical test.

## 2. Target connection validation (excluded from the 20-op cap)

One ADB target, exactly one device; target reported `x1_na` / `5.0.2` / SDK `21` /
`Le1PRO_14S_ROW_CUOCO92` / `3.10.49-perf-ge57b843` / `aarch64`, matching the pinned baseline.
No serial or other identifier is recorded here. Local time window: 19:22:49Z–19:23:37Z.

## 3. Actual measured runtime evidence (19 bounded operations)

All queries were filtered **on the phone** to allowlisted scalar/count/enum tokens before any
output crossed USB; no unfiltered service dump or framebuffer data was captured. Commands that
matched nothing or an absent path are reported as unavailable/NOT TESTED, not as zero.

| # | Category | Sanitized observed result |
|---|---|---|
| 1 | Shell filtering tools | `grep`, `sed`, `awk`, `head`, `cut`, `tr`, `wc` all present |
| 2 | Shell identity | `uid=2000(shell)` with ordinary shell groups, context `u:r:shell:s0` |
| 3 | Existing root grant check (`su -c id`, read-only) | `uid=0(root) gid=0(root)`; no prompt/policy change; root was not needed for the accepted reads |
| 4 | `dumpsys -l` allowlisted service names | no allowlisted match (output grammar/availability unknown → NOT TESTED) |
| 5 | Power/display power state (filtered) | `mWakefulness=Asleep`, `mInteractive=false`, `Display Power: state=OFF` |
| 6 | DisplayManagerService state (filtered) | `Display Devices: size=1`, `mDisplayId=0`, `mState=OFF`, `mScreenState=OFF` |
| 7 | SurfaceFlinger aggregate (filtered) | `h/w composer present`, `Visible layers (count = 11)` |
| 8 | `service list` allowlisted names | no allowlisted match (NOT TESTED) |
| 9 | SurfaceFlinger HWC state/version refined filter | `h/w composer present and enabled`; no allowlisted HWC/HAL version token matched (version NOT TESTED) |
| 10 | `/sys/class/graphics` names | `fb0`, `fb1`, `fb2` (three framebuffer class nodes) |
| 11 | `/sys/class/graphics/fb0` listing (symlink form) | printed the symlink itself; no attribute names (corrected in op 15) |
| 12 | `/sys/class/backlight` child listing | no entries found |
| 13 | `/sys/bus/platform/drivers` display-related allowlist | `mdp`, `mdss_dsi_ctrl`, `mdss_fb`, `mdss_pll`, `mdss_wb` (plus `msm*` entries; names only, no addresses) |
| 14 | fb0 `blank`/`mode` read attempt (symlink path) | both returned empty via that form (corrected listing in op 15) |
| 15 | `/sys/class/graphics/fb0/` attribute names | `ad, bits_per_pixel, blank, console, cursor, dev, dyn_pu, idle_notify, idle_time, mdp, mdss_fb, mode, modes, msm_cmd_autorefresh_en, msm_fb_panel_info, msm_fb_split, msm_fb_src_split_info, msm_fb_thermal_level, msm_fb_type, name, pan, power, rotate, show_blank_event, state, stride, subsystem, uevent, virtual_size, vsync_event` |
| 16 | `/sys/class/backlight` existence | class absent |
| 17 | Existing debugfs mount check | `debugfs` present in `/proc/mounts`; **not read** — no matching documented scalar/aggregate field and safe parser established, so NOT USED/NOT TESTED |
| 18 | fb0 display-only scalar attrs (read-only) | `blank=empty`, `mode=empty`, `pan=0,0`, `state=0`, `rotate=0` (empty means the read returned no value; not interpreted as 0) |
| 19 | SurfaceFlinger aggregate tokens (repeat filter) | `Visible layers (count = 11)`, `Displays (1 entries)`, `h/w composer present and enabled` |

No timeout or disconnect occurred; no privacy-sensitive output appeared; all outputs are scalars,
counts, emums or display-only node names. Existing baseline values (`fb0` geometry/stride/bpp,
`/proc/fb`, identity) were not re-measured beyond validation.

### 3.1 Confirmed new findings

- **Panel/display is currently OFF/asleep:** `mWakefulness=Asleep`, `mInteractive=false`,
  `Display Power: state=OFF`, display `mState=OFF`, `mScreenState=OFF`. This is a runtime state,
  not a failure; no programmatic wake/unlock was attempted. Any future optical trial needs the
  owner to wake/unlock the screen himself first.
- **HWC is present and enabled** (`h/w composer present and enabled`), with one display and
  11 visible layers in SurfaceFlinger. HWC version was not obtained by the allowlisted filters
  (NOT TESTED); reference HWC ≥ 1.1 remains compatible-source inference, not measured proof.
- **Display kernel driver presence:** platform display driver names `mdp`, `mdss_fb`,
  `mdss_dsi_ctrl`, `mdss_pll`, `mdss_wb`; three framebuffer class nodes (`fb0/fb1/fb2`); no
  backlight class; fb0 exposes display-only sysfs attributes including `pan`, `state`, `blank`,
  `mode`, `msm_fb_*` (names only; no values/registers dumped).
- **Screen-off state resolves the earlier ambiguity of a future negative optical test:** any
  optical result observed while the display is OFF would prove nothing. The panel state must be
  verified awake before a later optical trial.

### 3.2 Unavailable / NOT TESTED fields

HWC/HAL version (no matched allowlisted token); composition base-vs-overlay breakdown (would
need raw SurfaceFlinger/HWC layer data or debugfs, rejected); MDSS/MDP pipeline/registers
(debugfs not read, no matched documented parser); refresh/VSync and active display mode values
(no matched allowlisted service token; `mode`/`blank` reads empty in this sysfs form);
backlight/brightness attributes (class absent); debugfs contents (present but not read);
optical output (no write/test, owner not asked; screen OFF); panel-awake response to owner
interaction (owner action only); any actual Active scanout route or fb base-layer participation
(unresolved; no optical claim).

## 4. Host feasibility inspection (read-only metadata, no installation)

| Item | Observed |
|---|---|
| Target native ARM toolchain | `arm-linux-gnueabi-gcc` 15.2.0 (`-dumpmachine`: `arm-linux-gnueabi`), present; usable for the previously proven static 32-bit ARM EABI5 probes |
| aarch64 / clang / NDK | `aarch64-linux-gnu-gcc`, `arm-linux-gnueabihf-gcc`, `clang`, `ndk-build`: **absent** |
| Android SDK | `/usr/lib/android-sdk` contains **only platform-tools** (`adb` 1.0.41); no `platforms/android-21` (`android.jar`), no `build-tools` (`aapt`/`aapt2`/`d8`/`dx`/`apksigner`/`zipalign`), no `sdkmanager`, no `gradle` |
| Java | `javac 25.0.5.1`, OpenJDK 25, `keytool`/`jarsigner` present; no Android build-tools to consume classes |
| Android native headers | `/usr/include/android`, NDK headers (`android_native_app_glue.h`), `/usr/include/EGL`, `/usr/include/GLES2` absent |
| Other SDK/NDK locations | `/opt/android-sdk`, `/opt/android-ndk`, `~/Android/Sdk`, `~/Android/Sdk/ndk-bundle` absent |

**Concrete missing dependencies for an Android-supported API 21 NativeActivity/EGL or pure C
ANativeWindow test:** an Android 5.0.2/API-21 SDK platform (`android.jar`), Android build-tools
(APK packaging/signing/d8/apksigner/zipalign), and an NDK or Android-compatible clang/aarch64
toolchain with libandroid/libEGL/GLESv2 headers and stubs (plus native app glue if
NativeActivity). Without these, no APK or EGL surface test can be built on this host using only
installed tools; no download/install was performed. The existing arm-linux-gnueabi-gcc can build
static non-Android-linked ARM probes only; linking against Android Bionic/EGL needs the NDK
stubs.

## 5. Proposed single next experiment and approval boundary

**Runtime evidence does not newly justify an FBIOPAN_DISPLAY write trial now:** the panel is OFF,
the base-layer/overlay composition breakdown is still unknown, and PLAN-002 defers further
direct fb writes. If the owner still wants that bounded check later, it needs: owner wakes/unlocks
the panel first; fresh explicit owner approval; owner physically watching; the separate
documented design from TASK-010/027 (single visible page write + one `FBIOPAN_DISPLAY` submit,
in-memory restore, bounded hold, abort/cleanup, no retries, no guarantee if process/device fails).
No such write/ioctl is performed or authorized here.

**Recommended concrete next experiment (native surface path, PLAN-002):** obtain owner approval
to install the missing Android SDK platform-21 + build-tools + NDK/clang build dependencies (no
package installation in this task), then offline-build and review a minimal full-screen
solid-colour API-21 NativeActivity/EGL (or pure C ANativeWindow) test APK in a future task.
Only after a separate fresh approval and with the owner's phone awake and physically watched,
deploy/install that APK and perform the optical colour test. Owner approval question (plain
Hungarian text, no menu): *"Engedélyezed, hogy telepítsem a hiányzó Android SDK 21 / build-tools
/ NDK csomagokat, hogy egy külön jóváhagyott következő lépésben offline össze tudjak állítani egy
minimális natív felületű képernyőtesztet?"* Installation and any live phone test remain separate
approvals; this task ends here.

## 6. Errors, limitations, scope compliance

- Screen is OFF/asleep; no optical observation possible and none attempted. No wake/unlock, no
  input injection, no display-state change.
- HWC version, composition breakdown, MDSS pipeline and debugfs fields remain NOT TESTED; no raw
  dumps, layer/app names, user content, registers, buffers or kernel logs were collected; no
  raw pointer/address or serial published.
- 19 diagnostic operations ≤ 20; ~39 s ≤ 900 s; no retry loops; no timeout/disconnect.
- Host toolchain facts are read-only metadata; no installation, download, compile, APK build,
  push or device write occurred.
- Only one artifact added: `reports/TASK-011_display_runtime_assessment.md`; no code change, no
  main merge, no Agent-Orchestrator edit except the separate TASK-029 pointer report.
- Tested baseline `2e976df19aa3c833ffe4f5b3547784ecaef79916`; report-bearing commit recorded in
  the completion message (a commit cannot cite its own hash).
