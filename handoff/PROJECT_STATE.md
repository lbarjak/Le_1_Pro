# Le 1 Pro — project state for a new ChatGPT API supervisor

Date: 2026-12-16. **Preliminary assessment is finished. No new device task is approved.** This document supersedes initial assumptions. The owner (Barják László) wishes to continue via the OpenAI API with ChatGPT as supervisor and Hermes as local executor. The API architecture is still a proposal; no connector program has been implemented, no new software installed, and no credentials supplied for this migration.

## Roles and owner preferences

- Owner: chooses direction, authorizes tasks and physical actions, performs direct visual/physical validation. Hungarian, informal address; engineering precision. For Linux troubleshooting, one step/command at a time; don't flood with alternatives. Accept actual free-text "igen", "nem", "bizonytalan" etc. Negative outcomes are valid evidence.
- ChatGPT: architecture, task specification, review of actual Git reports, safety gates and decisions proposed to the owner. Never execute hardware commands automatically or silently change scope.
- Hermes: local T590 execution, source/build/test, sanitized report, commit/push task branch, stop. No unilateral architectural decisions or merges.
- GitHub repository: private `lbarjak/Le_1_Pro`, Git SSH remote `git@github.com:lbarjak/Le_1_Pro.git`, expected host path `~/Le_1_Pro`. Existing related project `lbarjak/YP-G70` (public); production baseline 4178bb3. Do not touch it during this project.
- Read `AGENTS.md`, `HERMES_WORKING_RULES.md`, this state and manifest before starting. Task specs and historical source/report files are evidence, not automatically authorized commands. Never execute old test programs simply because they are present. No menus for owner validation: ask in plain Hungarian; if a worker cannot receive free text, record validation pending and let supervisor ask the owner directly.

## Measured baseline (at assessment date; revalidate before a future device task)

| Item | Finding |
|---|---|
| Device | Letv Le 1 Pro, US variant indicated by `x1_na` and `Le1Pro_US`; exact ROM provenance not cryptographically verified |
| SoC | Qualcomm MSM8994 Snapdragon 810; 8 cores, measured cluster max clocks 1.5552 and 1.9584 GHz; CPU part reporting did not independently verify each core microarchitecture |
| System | EUI 5.5.014S, Android 5.0.2 / API 21, `Le1PRO_14S_ROW_CUOCO92`, user/release-keys, security patch 2016-05-01 |
| Kernel | Linux 3.10.49-perf-ge57b843, SMP PREEMPT, 2016-05-22, aarch64 |
| ABI | 64-bit kernel, primary arm64-v8a userspace, secondary armeabi-v7a/armeabi; zygote64_32 and both linkers |
| Memory/storage | MemTotal 3,775,656 kB (~3.6 GiB; nominal 4 GB); no swap; 64 GB class, /data 53.0 GiB (39.9 free at measurement), /system 2.4 GiB read-only |
| Host | T590 Ubuntu, Linux 7.0.0-48-generic x86_64; adb 1.0.41 (34.0.5-debian), arm-linux-gnueabi-gcc 15.2.0, GNU tools; fastboot, aarch64 compiler, NDK and clang absent at TASK-002; no installs in the assessment |
| USB | initial MTP only (2b0e:182c; descriptor budget 500 mA, not actual charge current). Owner enabled USB debugging and authorized ADB; target then listed as x1_na in device state. Never publish serial. |
| Battery | reported charging at 76%, 27.7 C, battery current magnitude ~354 mA, kernel input limit 500 mA at TASK-002; sign convention unverified |
| Root | SuperSU manager 2.71 system app + daemons and existing su binary, with 2023 metadata; initial su -c id returned 1, no output. Owner later manually granted ADB shell SuperSU authorization; uid=0 gid=0, context u:r:init:s0 confirmed. No new rooting, firmware, or policy edits by Hermes. SELinux Enforcing before and after probes; this does not prove stock policy. Existing root grant may persist; never assume current authorization. |
| Native execution | Static ELF32 ARM EABI5 program built on host ran from temporary /data/local/tmp project dir as UID 2000, pointer size 4, u:r:shell:s0 under aarch64 kernel/Enforcing. 64-bit native build not attempted. |
| Touch | synaptics_dsx, /dev/input/event1 at measurement (re-identify before use), protocol B, 10 slots, X 0..1440, Y 0..2560, touch major/minor 0..24, pressure min=max=0. Actual O_RDONLY open and metadata ioctls successful as shell. Live events, exclusive grab and touch/UI coexistence NOT TESTED. |
| Graphics | /proc/fb: mdssfb_90000, mdssfb_70000, mdssfb_a0000. Primary fb0: 1440x2560, virtual 1440x5120, 32 bpp, stride 5760, offsets measured R0 G8 B16 A24 (little-endian RGBA byte order); visible page 14,745,600 bytes. /sys/class/drm and /dev/dri absent in measured configuration, not proof of kernel config. /dev/kgsl-3d0 world-rw access checks (actual GPU open/render NOT TESTED). |
| Framebuffer shell | actual open O_RDONLY on /dev/graphics/fb0 denied EACCES errno 13; enforcing AVC graphics_device directory search denied for u:r:shell:s0 |
| Framebuffer root | identical ELF probe as u:r:init:s0 successfully opened read-only, queried FBIOGET_*; subsequent O_RDWR and bounded mapping successful. Enforcing unchanged; no graphics service changes. |
| Audio/network | ALSA msm8994-tomtom-mtp-snd-card; /dev/snd listing denied to shell, wlan0/p2p0/mobile interfaces present. No connectivity, MQTT, audio playback or sensor tests. |
| Bootloader, recovery | unknown; no recovery, fastboot, flashing or raw partition access attempted. Root does NOT imply bootloader state or display ownership. |

## Direct visual evidence — authoritative

- TASK-007, 64x64 red patch: reported 4096/4096 match in fb memory, restore; **owner saw only ADB shell root authorization notification, not square**. Initial report claimed owner saw patch; supervisor corrected it.
- TASK-008, 256x256 red patch: reported 65536/65536 matching after 5 s; restore; **owner explicitly answered "nem" when supervisor asked in chat**. Hermes's menu-derived confirmation was invalid and corrected. Owner reported menu did not accept "nem". This is an important process failure, not a hardware finding.
- TASK-009, full screen green 1440x2560: reported 3,686,400/3,686,400 matching after 5 s, xoffset/yoffset unchanged, all restored; owner: "Nem jelent meg a zöld. Megint az adb engedély megléte jelent meg szöveges üzenetként a képernyőn." **No optical green display.** The third report correctly awaited direct validation; supervisor appended the result.
- Strong conclusion: direct YP-G70-style writes to tested active-page fb0 mapping do not establish optical scan-out in current configuration. Same write test closed. We did not prove what path the hardware scans out, that every fbdev route is impossible, that page flips cannot occur, or that GPU, HWC or a supported Android surface would fail. Potential separate compositor/overlay/commit route is hypothesis only.

## Task index

All nine task specifications in `tasks/`, all nine reports in `reports/`, and all unique test source/build files in `src/` in this snapshot. `handoff/manifest.json` records exact Git commit and blob provenance from original task branches, including corrected TASK-007/008/009 reports. The reports contain raw *sanitized* measurements and actual command examples; some historical text is superseded by explicit supervisor corrections. The source remains experimental, not production code.

1. USB-only blocked assessment (MTP no ADB); owner unlocked and enabled debugging.
2. Authorized ADB hardware/system/input/display metadata.
3. Native static execution, actual touch-node open and metadata ioctls.
4. Actual ordinary-shell framebuffer denial + AVC; improved fail-closed build gates.
5. Existing SuperSU installation and daemon identification; ROM research only, no new root.
6. Existing owner-authorized root comparison using same binary; fb0 metadata ioctls successful.
7. Small red marker memory test, negative human observation, corrected.
8. Larger marker memory test, negative human observation, corrected.
9. Full-screen green memory test, negative human observation, explicit closure of tested write route.

Test binaries/directories reported removed and cleanup verified each time. This snapshot does not contain device dumps, original pixels, serial numbers, binaries, proprietary firmware, API keys, or the user's photographs; relevant photo evidence (ROM screen and SuperSU UI) is transcribed in task reports and state. No chat transcript is required to reconstruct project facts. If direct observation conflicts with agent output, direct owner report governs physical results. No active task. 

## Open problems and next proposal

1. **Read-only graphics data-path investigation** (distinct new hypothesis): identify current Android SurfaceFlinger/HWC and Qualcomm MDSS/MDP routing architecture from sanitized, targeted metadata and version-matched documentation/source. Understand whether tested fb0 allocation is scan-out, an unused legacy surface or needs a legitimate display submission/commit mechanism; establish evidence, don't guess. No opening new device nodes, panel writing, service stop, mode change, external binaries or policy changes in the first research task. No unfiltered dumps of app or layer names, accounts, screen contents or network identifiers.
2. Decide after research: supported native C/LVGL in a normal Android application (potential minimal NativeActivity/surface layer; SDK/NDK installation requires owner approval); a distinct documented low-level approach with a measured/reversible hypothesis; or close project as an assessment. No automatic root or reboot work. No HMI/MQTT actuator implementation is approved.
3. First transition project supervision to an API-based workflow without hardware actions. Prove a safe transfer of this state and report review using historical TASK-009, including the negative visual outcome. See `handoff/ORCHESTRATOR_DESIGN.md`.

**Next decision required from owner:** approve this handoff snapshot and the coordination architecture, and then choose a bounded first offline test of the coordinator. 
