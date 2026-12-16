# TASK-001 — Preliminary Le 1 Pro discovery

**Status: BLOCKED — no authorized ADB access; partial report published for supervisor review.**
No device command was executed. The device was identified at the USB level only; every
question about the installed system remains unanswered because neither Android ADB nor
fastboot was reachable and the working rules forbid changing that state from the host.

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16 19:35 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 (matches the reference host named in `README.md`) |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/001-initial-assessment`, created from `main` |
| Tested baseline commit | `13946bf` (= `origin/main`) |
| Objective | Is the device usable, what is installed, and how far can the YP-G70 approach be reused? Read-only. |

**Initial owner observations — explicitly unverified:**

- the phone accepts charging;
- it is visible over USB;
- the owner *recalls* having rooted it and having replaced the original Android system.

None of these is confirmed by this session beyond "a USB device enumerates". The
recollection is treated as a hypothesis, not a fact.

## 2. Verdict in one paragraph

The device enumerates as a USB 2.0 high-speed device (`ID 2b0e:182c`, strings
`Android`/`Android`) with **exactly one interface: a vendor-specific `ff/ff/00`
interface whose interface string is `MTP`**. `adb devices -l` is empty before and
after a fresh ADB server start, there is no ADB interface in the descriptors, no mass
storage and no serial gadget appears, and the host has no `fastboot` binary. Enabling
USB debugging, switching the USB mode, unlocking, rebooting or otherwise changing the
device is outside TASK-001, so **the assessment stops here**: the report is
deliverable, the task is *blocked on access*, not a verdict that the device is broken.

## 3. Test matrix

Status vocabulary per the working rules: VERIFIED / HUMAN VALIDATION REQUIRED /
FAILED / NOT TESTED.

### 3.1 Host and target selection (§0)

| # | Check | Method | Observed (sanitized) | Status |
|---|---|---|---|---|
| A1 | Host identity | `pwd`, `hostname`, `uname -srmo` | `/home/lbarjak/Le_1_Pro`, `t590`, `Linux 7.0.0-48-generic x86_64 GNU/Linux` | VERIFIED |
| A2 | Repo/remote/branch | `git remote -v`, `git status --short --branch` | origin `git@github.com:lbarjak/Le_1_Pro.git`, branch `task/001-initial-assessment` from `13946bf`, clean tree | VERIFIED |
| A3 | Tool inventory | `command -v`, `--version` | `adb` 1.0.41 (34.0.5-debian), `lsusb` 019, `file` 5.46, `readelf`, `objdump`, `arm-linux-gnueabi-gcc` 15.2.0, `gcc` 15.2.0, `python3`, `timeout`. **Absent:** `fastboot`, `arm-linux-gnueabihf-gcc`, `aarch64-linux-gnu-gcc`, `arm-none-eabi-gcc`, `clang` | VERIFIED |
| A4 | USB presence of a phone-class target | `lsusb` | one target only: `ID 2b0e:182c LeEco Android` (vendor ID 2b0e is LeEco/Letv; product string `Android`) | VERIFIED |
| A5 | Target uniqueness | `lsusb` + `adb devices -l` | exactly one candidate on the bus; no Samsung/other phone present; nothing to disambiguate | VERIFIED |
| A6 | USB descriptors | `/sys/bus/usb/devices/1-4/**`, `lsusb -v -d 2b0e:182c` | 1 configuration, 1 interface, class `ff/ff/00`, iInterface = **`MTP`**, 3 endpoints (bulk OUT 512 B, bulk IN 512 B, interrupt IN 28 B / 4 ms), bus-powered 500 mA, high speed (480 Mb/s), bcdUSB 2.10, bcdDevice ff.ff | VERIFIED |
| A7 | ADB interface present | descriptors + `adb devices -l` (fresh server) | **no** ADB interface (no `ff/42/01`); device list empty; `adb start-server` retried with the same result | VERIFIED (absent) |
| A8 | fastboot mode | `fastboot devices` | host has no `fastboot`; installation is not permitted | NOT TESTED |
| A9 | Mass storage / serial gadget | `lsblk`, `/dev/ttyACM*`, `/dev/ttyUSB*` | no USB block device, no tty node | VERIFIED (absent) |
| A10 | MTP actually consumed | `pgrep -af gvfs-mtp` | only `gvfs-mtp-volume-monitor` runs (the desktop's volume *monitor*); nothing is mounted. Deliberately **not** mounted: browsing the storage is user-data access and out of scope | VERIFIED (not mounted) |
| A11 | Interface driver bound | `readlink /sys/.../1-4:1.0/driver` | `DRIVER=usb`, the interface has no driver — expected, because Android's MTP is a userspace protocol, not a kernel driver | VERIFIED |
| A12 | Device serial | kernel log / sysfs | present (8-character ASCII), **redacted, not published** | VERIFIED (exists, withheld) |

### 3.2 Device assessment (§1–§5)

| # | Check | Status | Why |
|---|---|---|---|
| B1 | Boot completed (`sys.boot_completed`, `init.svc.bootanim`), `uptime` | NOT TESTED | no ADB shell |
| B2 | `uname -a`, `id`, boot evidence, `dumpsys battery` | NOT TESTED | no ADB shell |
| B3 | Product/board identity (`ro.product.*`, `ro.board.platform`, `ro.hardware`) | NOT TESTED | no ADB shell; USB product string is the generic `Android` |
| B4 | ROM/OS (`ro.build.*`, `ro.build.fingerprint`, `ro.modversion`, `ro.lineage.version`) | NOT TESTED | no ADB shell |
| B5 | Architecture (`uname -m`, `ro.product.cpu.abilist*`, `/proc/cpuinfo`, `/proc/meminfo`) | NOT TESTED | no ADB shell |
| B6 | Kernel version, SELinux mode, bootloader state properties | NOT TESTED | no ADB shell |
| B7 | Storage capacity and mounts | NOT TESTED | no ADB shell |
| B8 | Root status (`id`, `command -v su`, bounded `su -c id`) | NOT TESTED | no ADB shell — the owner's recollection of a past root stays a recollection |
| B9 | Display: `wm size`/`wm density`, `/dev/graphics`, `/proc/fb`, DRM metadata | NOT TESTED | no ADB shell |
| B10 | Input: `getevent -pl`, `/proc/bus/input/devices` | NOT TESTED | no ADB shell |
| B11 | Audio/Wi-Fi/sensors metadata | NOT TESTED | no ADB shell |
| B12 | `/data/local/tmp` presence and permissions | NOT TESTED | no ADB shell |
| B13 | Native execution (compile/deploy/run) | NOT TESTED | explicitly out of scope for TASK-001 |

Negative results are claimed only where tested: "no ADB interface", "no mass storage",
"no serial gadget". Nothing is claimed about the phone's hardware, firmware or boot
state.

## 4. Command log (sanitized)

All commands ran on the host; **no command was sent to the device** — there was no
channel to send one through. Times are wall-clock CET.

```
19:34  git clone git@github.com:lbarjak/Le_1_Pro.git            rc=0
19:35  pwd; hostname; uname -srmo                                rc=0  -> /home/lbarjak/Le_1_Pro, t590, Linux 7.0.0-48-generic x86_64
19:35  git remote -v; git status --short --branch                rc=0  -> origin git@github.com:lbarjak/Le_1_Pro.git, clean main...origin/main
19:35  for t in adb fastboot lsusb ...; command -v $t            rc=0  -> fastboot MISSING; arm-linux-gnueabi-gcc present
19:35  adb version | head -3                                     rc=0  -> 1.0.41 / 34.0.5-debian
19:35  git checkout -b task/001-initial-assessment               rc=0
19:35  lsusb                                                     rc=0  -> single target 2b0e:182c "LeEco Android"
19:35  adb devices -l                                            rc=0  -> empty list
19:35  command -v fastboot                                       rc=1  -> not installed (skipped)
19:36  sysfs walk of /sys/bus/usb/devices/*/idVendor=2b0e        rc=0  -> 1-4: single interface ff/ff/00, no driver, 500 mA, 480 Mb/s
19:36  udevadm info -q property -p /sys/bus/usb/devices/1-4      rc=0  -> DRIVER=usb, DRIVER bound to device only
19:36  dmesg | grep -iE "usb 1-4|2b0e"                           rc=0  -> three enumerations (18:53, 18:55, 19:14), all identical single-interface MTP
19:36  lsusb -v -d 2b0e:182c (iSerial filtered out)              rc=0  -> iInterface "MTP", 3 endpoints
19:37  lsblk; ls /dev/ttyACM* /dev/ttyUSB*                       rc=0/2 -> no USB block device, no tty
19:37  pgrep -af "gvfsd-mtp|mtp"                                 rc=0  -> only the volume monitor
19:38  adb kill-server; adb start-server; timeout 15 adb devices -l  rc=0 -> still empty
```

Safety and authorization decisions taken during the session:

- **No write of any kind**: no `adb shell`, no `adb push`, no mount, no mode switch, no
  `fastboot`, no installation on the host or the device, no file access on the phone.
- The MTP interface was **not** mounted or browsed: the phone's storage is user data.
- No attempt was made to switch the USB mode, enable USB debugging, unlock the screen
  or reboot: those are device setting changes and are outside the task.
- The device serial is kept local and is not reproduced here. Host bus/port numbers
  (`bus 1, port 4`) are not device identifiers and are reported only for reproducibility.
- Device output was treated as evidence only; nothing in it was executed or followed.

## 5. Findings and unknowns

| Item | Result |
|---|---|
| USB presence | **VERIFIED** — enumerates at high speed, 500 mA, and stayed enumerated across three plug events (18:53, 18:55, 19:14) |
| USB mode | **VERIFIED** — MTP only (one vendor-specific interface, `iInterface = MTP`, 2 bulk + 1 interrupt endpoint); no ADB, no PTP, no mass storage, no diagnostic/EDL composition |
| Vendor/product | **VERIFIED** — `2b0e:182c`, strings `Android`/`Android`; vendor ID belongs to LeEco/Letv, consistent with a Le 1 Pro, but **PID-level model and regional variant are not established** |
| Boot / Android version | **UNKNOWN** — a live USB enumeration proves the device is powered and its USB controller is configured; it does not prove Android finished booting, and MTP-only mode says nothing about the ROM |
| Architecture / kernel / RAM | **UNKNOWN** |
| Root | **UNKNOWN** — recollection only. Note: `adb root`-style access is not attempted; if root exists behind a device-side manager, whether the `shell` uid can use it is exactly what an ADB session would have established |
| Display / input / storage interfaces | **UNKNOWN** |
| Why ADB is unavailable | **UNKNOWN, candidates:** USB debugging disabled in Settings; USB mode forced to MTP/charging; adbd stopped; a boot-time state (bootloader/charging-only) that exposes a generic MTP interface; the device sitting at a lockscreen where the setting is not reachable. The host side is clean (fresh server, no udev rule problem: the kernel enumerated the device, and no adb interface exists to bind) |

## 6. Comparison with YP-G70 (baseline vs this target)

YP-G70 facts below are quoted from that project's own verified reports (read-only
inspection of `~/YP-G70`, baseline `4178bb3`). They are **not** transferable
assumptions.

| Aspect | YP-G70 (verified) | Le 1 Pro (this session) |
|---|---|---|
| Device class | Android multimedia player, 2010 | **phone, unknown variant** |
| SoC / CPU | Samsung S5PC110, Cortex-A8, ARMv7-A | **UNKNOWN** |
| RAM | 385 576 kB reported | **UNKNOWN** |
| OS / kernel | Android 2.3.6 / Linux 2.6.35.7 | **UNKNOWN** (owner recalls a replaced ROM) |
| Root | none (stock `user` build) | **UNKNOWN** (owner recalls root) |
| Display path | `/dev/graphics/fb0`, `s3cfb`, no `/dev/fb0` | **UNKNOWN** — 2015-era phones typically have DRM/msm and may have no fbdev; hypothesis only |
| Touch | `/dev/input/event5`, Type A MT | **UNKNOWN** |
| ADB access | shell uid 2000, no root needed for the HMI | **BLOCKED** — no ADB interface at all |
| Native ARM binaries | measured, static, no root | **NOT TESTED** |
| USB now | — | MTP only, `2b0e:182c` |

The single safe statement: **nothing about the Le 1 Pro resembles or contradicts the
YP-G70 yet**, because nothing about it has been measured. Any design that assumes
ARMv7, a 2010-era Android or a framebuffer would be guesswork here.

## 7. Feasibility matrix (proposal, not authorization)

Each row is a *route*, with its verdict **today** and what would have to be true.

| Route | Verdict | Evidence / reasoning | Prerequisites | Risks | Reversibility | Next test |
|---|---|---|---|---|---|---|
| Read-only system assessment over ADB | **BLOCKED** | no ADB interface (`A7`) | owner enables USB debugging and accepts the host key prompt | none (read-only) | full | TASK-002: re-run §1–§4 of TASK-001 |
| Model/ROM identification over MTP `DeviceInfo` only | **UNCERTAIN** | MTP interface exists (`A6`); `DeviceInfo` returns manufacturer/model/device version without touching files | a tool or handshake the rules do not currently authorize; explicit supervisor approval needed | opening the MTP session talks to the device's media service; a buggy client could corrupt state | high (read-only by design) | propose as an explicitly scoped probe |
| Native C smoke test | **UNCERTAIN** | depends entirely on measured ABI/toolchain/loader, none of which is known | working ADB + a deployed binary (needs a later task) | SELinux/`noexec` refusals on modern Android; deployment could brick nothing but may be blocked | high (file in `/data/local/tmp`) | after TASK-002 |
| Display backend (fbdev or DRM) | **UNCERTAIN** | nothing measured; 2015-era phones usually expose DRM and often no `/dev/fb0`; compositor ownership likely stricter than Android 2.3 | ADB access, node metadata, permission check | wrong assumption wastes a port; drawing under SurfaceFlinger can flicker or be overpainted | high (no writes) | enumerate `/proc/fb`, `/dev/dri`, node modes |
| Touch input | **UNCERTAIN** | modern Android denies `/dev/input` to the shell uid in many configurations; unknown here | ADB access + `getevent -pl` + actual open test | mis-identifying the touch node | high | same as above |
| LVGL HMI | **UNCERTAIN, blocked behind the two rows above** | needs display + input + native exec | all of the above | — | — | later |
| MQTT connectivity | **UNCERTAIN** | no network facts measured; a static, TLS-less client worked on YP-G70, but the toolchain here is unknown | ADB access, Wi-Fi state, a build for the measured ABI | network policy changes are out of scope | high | after TASK-002 |
| Android application instead of native | **UNCERTAIN** | depends on SDK level and signing/installation policy, both unknown | APK signing + install (not authorized today) | installation changes the device | medium | after TASK-002 |
| Root-based access | **UNCERTAIN / not to be pursued** | owner recollection only; no evidence | verified existing root, owner-authorised | weakening security is out of scope; a root attempt can trip bootloader state | low | not proposed |
| Separate Linux (chroot or full boot) | **BLOCKED as a first step** | requires unlocked bootloader and kernel/partition work; nothing about this device is known | explicit separate approval, unlocked bootloader, recovery plan | high — boot-chain changes can leave the phone unbootable | low | not proposed |

## 8. Recommendation

**Stop/go: STOP.** The device is present and enumerating but offers no software access
path, so no further discovery is possible without a change on the device side, which
only the owner may make.

**One smallest next task (proposed, needing supervisor approval):**
*owner-side access enablement, then a repeat of this assessment.*

- Owner: on the phone, enable **Settings → Developer options → USB debugging** (and, if
  the MTP-only mode is a manual choice, leave the cable in the same port). If Android
  shows *"Allow USB debugging?"* for this host, the owner decides — Hermes will not
  approve, guess or bypass it.
- Then: re-run exactly §0–§4 of TASK-001 read-only, producing the capability matrix that
  this report could not.

Explicitly **not** proposed: flashing, bootloader unlocking, root provisioning, mode
forcing from the host, MTP mounting, or any recovery attempt.

### Questions for the owner (device facts only, no personal data)

1. Does the screen turn on and reach a home screen or lockscreen? Any version text?
2. Is **USB debugging** currently enabled, or was it ever?
3. Did the phone ever show an *"Allow USB debugging"* prompt that was dismissed?
4. What USB mode is selected on the phone (charging only / MTP / PTP)?
5. Which ROM do you recall installing (stock EUI, a custom ROM, a port) and roughly
   which Android version?
6. Is a root manager app (e.g. SuperSU, Magisk) visible in the app list, and is root
   currently granted to anything?

## 9. Publication

- Branch `task/001-initial-assessment` pushed to `origin`; **no merge**, `main`
  untouched at `13946bf`.
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation performed before committing: device serial removed, no hostnames or
  addresses beyond the local machine name, no user data, no raw USB dumps, no binaries.
  `git diff` and the staged content were reviewed for identifiers before the push.
