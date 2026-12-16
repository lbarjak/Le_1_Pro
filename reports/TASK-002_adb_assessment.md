# TASK-002 — Le 1 Pro assessment over authorized ADB

**Status: COMPLETE** — the TASK-001 assessment (§0–§5) was executed over an
authorized ADB session. Every device-side section that TASK-001 had to mark NOT
TESTED is now measured, except the routes that are blocked by design (framebuffer
access, deployment, network tests), which are recorded as such.

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 19:45–20:05 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 (the reference host) |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/002-adb-assessment`, from `main` |
| Tested baseline commit | `cbd3c34` (= `origin/main`, the TASK-002 authorization) |
| ADB | 1.0.41 (34.0.5-debian); **one** device in `device` state, selected explicitly with `adb -s "$SERIAL"` for every command; serial kept local |
| Previous report | `reports/TASK-001_initial_assessment.md` (`b828af7`) — accepted as evidence of the USB-only condition |

**Owner observations under validation** (from TASK-002): model Le 1 Pro, Android
5.0.2, EUI 5.5.014S, Snapdragon 810 8-core 2.0 GHz, kernel 3.10.49-perf-ge57b843
built 2016-05-22, build `Le1PRO_14S_ROW_CUOCO92`, ADB device `x1_na`, root an
unverified recollection.

## 2. Verdict

The phone is a **Letv Le 1 Pro (`x1_na`, MSM8994/Snapdragon 810), Android 5.0.2
(API 21), 64-bit kernel and 64-bit primary userspace, EUI 5.5.014S, user build with
SELinux Enforcing**. It boots, ADB works as the unprivileged `shell` user (uid 2000),
storage and RAM are generous (3.6 GiB / 64 GB), the touchscreen is readable **by the
shell user** (10-point protocol-B synaptics), and the GPU node is world-accessible.

The decisive negative: **the framebuffer node is unreachable to the shell user on
both DAC and SELinux grounds, and there is no DRM.** Compared with the YP-G70, this
device cannot be turned into a framebuffer HMI the way that project did — the display
route needs either root, an Android-surface application, or a GPU/EGL path. That is
the single most important architectural difference and it is a *measured* fact, not an
assumption.

Root is **not usable**: `/system/xbin/su` exists (dated 2023, i.e. later than the
2016 ROM) but `su -c id` yields nothing and exits 1, and no root-manager package is
installed. The owner's recollection of a past root is consistent with the stray `su`
binary; it is not currently giving the shell uid root.

## 3. Validation of the owner's claims

| Claim (owner / ADB listing) | Measured | Status |
|---|---|---|
| Model "Le 1 Pro" | `ro.product.model=Le 1 Pro`, `ro.product.manufacturer=Letv` | VERIFIED |
| Android 5.0.2 | `ro.build.version.release=5.0.2`, `ro.build.version.sdk=21` | VERIFIED |
| EUI 5.5.014S (Stable) | `ro.letv.release.version=5.5.014S`; `ro.build.display.id=Le1PRO_14S_ROW_CUOCO92`; `ro.build.version.incremental=154` | VERIFIED |
| Snapdragon 810, 8 cores | `ro.board.platform=msm8994`, `/proc/cpuinfo` Hardware "Qualcomm Technologies, Inc MSM8994", 8 processors; max freqs 1.5552 GHz (cpu0) and 1.9584 GHz (cpu4) → two clusters | VERIFIED (core microarchitecture partly inconsistent, see §6.4) |
| 2.0 GHz | big cluster `cpuinfo_max_freq=1 958 400 kHz` ≈ 1.96 GHz | VERIFIED (Settings rounds to 2.0) |
| Kernel 3.10.49-perf-ge57b843, built 2016-05-22 | `uname -a`: `3.10.49-perf-ge57b843 #1 SMP PREEMPT Sun May 22 03:34:45 CST 2016 aarch64`; `ro.build.date.utc=1463858953` = 2016-05-22 | VERIFIED |
| Build `Le1PRO_14S_ROW_CUOCO92` suggests a modified ROM | fingerprint `Letv/Le1Pro_US/x1_na:5.0.2/CHXOSOP5501405221S/154:user/release-keys`; build type `user`, tags `release-keys`; the ROM self-identifies as a ROW (rest-of-world) 14S build with a non-stock-looking `CUOCO92` suffix and a US product name | **PARTIALLY VERIFIED** — "not the original EUI build for this unit" is plausible but not provable from properties alone; no ROM hash or signature is available without reading partitions (out of scope) |
| ADB product/model `Le 1 Pro`/`Le_1_Pro`, codename `x1_na` | `adb devices -l` and `ro.product.device=x1_na` | VERIFIED |
| Root exists (recollection) | `su` binary present but non-functional for the shell uid; no root manager app | **NOT VERIFIED** — evidence is mixed, see §6.8 |
| Owner: phone charges | USB powered, status Charging, 76 %, 27.7 °C, `charge_type=Fast` | VERIFIED |

## 4. Test matrix

### 4.1 Host and target selection

| # | Check | Method | Observed (sanitized) | Status |
|---|---|---|---|---|
| A1 | Host identity | `pwd`, `hostname`, `uname -srmo` | `~/Le_1_Pro`, `t590`, Linux 7.0.0-48-generic x86_64 | VERIFIED |
| A2 | Repo state | `git status`, `git log` | clean, branch from `cbd3c34`, `origin/main` == `cbd3c34` | VERIFIED |
| A3 | Tool inventory | `command -v`, `--version` | adb, lsusb, file, readelf, objdump, `arm-linux-gnueabi-gcc` 15.2.0, gcc 15.2.0, python3, timeout. **Absent:** `fastboot`, `aarch64-linux-gnu-gcc`, `arm-linux-gnueabihf-gcc`, `clang`, NDK | VERIFIED |
| A4 | Target uniqueness | `adb devices -l` | exactly one entry, state `device`, product `Le 1 Pro`, device `x1_na`, transport `usb:1-4` | VERIFIED |
| A5 | Explicit selection | `adb -s "$SERIAL" shell …` for every command | serial held in `local/.serial` (gitignored), never printed in this report | VERIFIED |
| A6 | ADB server restarts | none | not needed: first `adb devices` already showed `device`; no other session disturbed | VERIFIED (not performed) |

### 4.2 Boot, power, USB

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| B1 | Boot completed | `getprop sys.boot_completed`, `init.svc.bootanim` | `1`, `stopped` | VERIFIED |
| B2 | Uptime | `uptime`, `/proc/uptime` | ~32 min; load 0.18/1.04/0.90 (8 cores) | VERIFIED |
| B3 | Identity of shell | `id`, `id -Z` | `uid=2000(shell) gid=2000(shell)`; groups `1004(input),1007(log),1011(adb),1015(sdcard_rw),1028(sdcard_r),3001(net_bt_admin),3002(net_bt),3003(inet),3006(net_bw_stats)`; context `u:r:shell:s0` | VERIFIED |
| B4 | Battery | `dumpsys battery` | level 76/100, status 2 (charging), health 2 (good), voltage 4289 mV, temperature 27.7 °C, Li-ion, USB powered, AC not powered | VERIFIED |
| B5 | Charging current (measured) | `/sys/class/power_supply/battery/{current_now,voltage_now,status,charge_type}` | `current_now = -354 154 µA`, `voltage_now = 4 289 220 µV`, `status = Charging`, `charge_type = Fast` | VERIFIED (sign convention ambiguous, §6.6) |
| B6 | USB power limit (negotiated) | `/sys/class/power_supply/usb/{current_max,online,present}` | `current_max = 500 000 µA`, `online = 1`, `present = 1`; `dc/online = 0` | VERIFIED |
| B7 | USB descriptor advertised power | TASK-001 descriptors | `MaxPower 500 mA`, bus-powered, high speed | VERIFIED |
| B8 | Bootloader state | `ro.boot.verifiedbootstate`, `ro.boot.flash.locked`, `ro.boot.vbmeta.device_state`, `ro.boot.secureboot` | all **empty** | UNKNOWN (properties absent; no inference) |
| B9 | Build security posture | `ro.secure`, `ro.debuggable`, `getenforce` | `1`, `0`, `Enforcing` | VERIFIED |

The descriptor's 500 mA is the device's *requested* bus budget; the kernel's
`usb/current_max` (500 mA) is the negotiated limit, which happens to match; the
*measured* battery-side current is ~354 mA magnitude while the device reports
`Charging`/`Fast`. None of these three numbers is the same quantity.

### 4.3 Hardware and software identity

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| C1 | Product | `getprop ro.product.*` | manufacturer `Letv`, model `Le 1 Pro`, device `x1_na`, name `Le 1 Pro`, brand `Letv` | VERIFIED |
| C2 | Board | `ro.board.platform`, `ro.hardware`, `ro.boot.hardware` | `msm8994`, `qcom`, `qcom` | VERIFIED |
| C3 | OS/ROM | `ro.build.*`, `ro.letv.*` | Android 5.0.2 / SDK 21 / incremental 154 / display id `Le1PRO_14S_ROW_CUOCO92` / `user` / `release-keys` / security patch **2016-05-01** / EUI `5.5.014S`; `ro.modversion` and `ro.lineage.version` empty | VERIFIED |
| C4 | Fingerprint | `ro.build.fingerprint` | `Letv/Le1Pro_US/x1_na:5.0.2/CHXOSOP5501405221S/154:user/release-keys` (no private data; kept because it identifies the ROM) | VERIFIED |
| C5 | Kernel | `uname -a` | `3.10.49-perf-ge57b843 #1 SMP PREEMPT Sun May 22 03:34:45 CST 2016 aarch64` | VERIFIED |
| C6 | Kernel vs userspace bitness | `uname -m`, `ro.zygote`, linker presence | kernel `aarch64`; `ro.zygote=zygote64_32`; `/system/bin/linker` **and** `linker64` both present | VERIFIED — 64-bit kernel, 64-bit primary userspace |
| C7 | ABIs | `ro.product.cpu.abi*` | `arm64-v8a`; abilist `arm64-v8a,armeabi-v7a,armeabi`; 32-bit `armeabi-v7a,armeabi`; 64-bit `arm64-v8a` | VERIFIED |
| C8 | RAM | `/proc/meminfo` | `MemTotal 3 775 656 kB` (3.6 GiB), MemFree 100 124 kB, `SwapTotal 0` | VERIFIED |
| C9 | CPU | `/proc/cpuinfo`, cpufreq | 8 processors, `CPU architecture: 8`, implementer `0x41`, features `fp asimd evtstrm aes pmull sha1 sha2 crc32`; max freqs 1 555 200 / 1 958 400 kHz | VERIFIED (see §6.4 for the core-part inconsistency) |
| C10 | Storage | `df` | `/system` 2.4 G (55.5 M free, **ro**), `/data` 53.0 G (13.0 G used, 39.9 G free), `/cache` 743.9 M, `/persist` 27.5 M, `/firmware` 80 M (ro vfat), `/bootvideo` 248 M | VERIFIED |
| C11 | Mount flags | `/proc/mounts` (filtered) | `/data` ext4 `rw,nosuid,nodev`; `/system` ext4 `ro`; `/cache` `nosuid,nodev`; `/dev` tmpfs `nosuid` | VERIFIED |
| C12 | Partition names | not read | raw block access and partition reads are out of scope | NOT TESTED |

### 4.4 Root

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| D1 | Shell uid | `id` | uid 2000, **not** root | VERIFIED |
| D2 | `su` presence | `command -v su`, `ls -lZ` | `/system/xbin/su`, `-rwxr-xr-x root root`, 108 480 B, mtime **2023-03-06** (7 years after the ROM), label `u:object_r:system_file:s0` (no dedicated su domain) | VERIFIED |
| D3 | `su` functionality | time-bounded `su -c id` | **empty output, exit 1**; no root-manager prompt appeared | VERIFIED (fails) |
| D4 | Root manager app | narrow `pm list packages -3` filter for magisk/supersu/kingroot/root | no match | VERIFIED (absent) |
| D5 | Application-root vs shell-root | — | no evidence of either; `su` present but inert for the shell uid | UNKNOWN |

No `adb root`, no exploit, no remount, no SELinux change was attempted. The `su`
binary is reported as metadata only; it was executed exactly twice, both times with a
12 s host timeout, because TASK-001 authorizes a narrowly scoped identity check.

### 4.5 Display

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| E1 | Screen size/density | `wm size`, `wm density` | physical 1440×2560, density 560 dpi | VERIFIED |
| E2 | fbdev presence | `/proc/fb` | **present**: `0 mdssfb_90000`, `1 mdssfb_70000`, `2 mdssfb_a0000` | VERIFIED |
| E3 | fb0 geometry | `/sys/class/graphics/fb0/*` | name `mdssfb_90000`, `virtual_size 1440,5120`, `stride 5760`, `bits_per_pixel 32`, `modes U:1440x2560p-0`, `state 0` → 32 bpp, double-buffered 1440×2560 | VERIFIED |
| E4 | fb device node access | `test -r/-w/-x /dev/graphics/fb0`, `ls -ld /dev/graphics` | **no read, no write, no exec**; even the metadata of `/dev/graphics` is denied (SELinux, context `u:r:shell:s0`) | VERIFIED (denied) |
| E5 | DRM | `/sys/class/drm`, `/dev/dri` | **absent** | VERIFIED (absent) |
| E6 | GPU node | `ls -lZ /dev/kgsl-3d0`, access test | `crw-rw-rw- system system`, `u:object_r:gpu_device:s0`, **read+write by shell** | VERIFIED |
| E7 | Backlight | `/sys/class/leds` | `lcd-backlight` present, `max_brightness 255` (read only, nothing written) | VERIFIED |
| E8 | Compositor ownership | not probed (no `dumpsys SurfaceFlinger` needed) | Android 5.0.2 with SurfaceFlinger running (the framework is up: `sys.boot_completed=1`) | INFERENCE, not measured |

Existence of fbdev in the kernel, permission metadata and actual access are three
different things: E2/E3 are **existence and geometry**, E4 is **access**, and E4 says
the shell user has none.

### 4.6 Input

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| F1 | Input nodes | `ls -l /dev/input` | `event0..event5` (crw-rw---- root:input), `mice`, `mouse0` | VERIFIED |
| F2 | Device names | `/proc/bus/input/devices` | HDMI CEC, **synaptics_dsx**, qpnp_pon, gpio-keys, two ALSA jack devices | VERIFIED |
| F3 | Touch identification | `getevent -pl` | `event1` = `synaptics_dsx`, `INPUT_PROP_DIRECT`, `ABS_X/Y 0..1440 / 0..2560`, `ABS_MT_SLOT 0..9`, `ABS_MT_TRACKING_ID 0..65535`, `BTN_TOUCH`, `KEY_HOME/MENU/BACK` | VERIFIED |
| F4 | Multi-touch protocol | axes present | SLOT + TRACKING_ID ⇒ **protocol B**, **10 simultaneous** contacts | VERIFIED |
| F5 | Shell access to touch | `test -r/-w`, `id` groups | readable **and writable** (group `input` = 1004) | VERIFIED |
| F6 | Key nodes | `/proc/bus/input/devices` | `qpnp_pon` = power+volume-down, `gpio-keys` = volume-up, ALSA jacks | VERIFIED |

No event was captured, grabbed or injected.

### 4.7 Other interfaces and native feasibility

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| G1 | Audio | `/proc/asound/cards`, `/dev/snd` | card 0 `msm8994-tomtom-mtp-snd-card`; `/dev/snd` listing denied to shell | VERIFIED |
| G2 | Network interfaces | `ls /sys/class/net` | `wlan0`, `p2p0`, `rmnet_data0..7`, `rmnet_ipa0`, `dummy0`, `sit0`, `lo` — names only, no SSID/MAC/IP collected | VERIFIED |
| G3 | Sensors | — | considered trivial, not collected (no sensor node listing attempted) | NOT TESTED |
| G4 | `/data/local/tmp` | `ls -ld`, access test | `drwxrwx--x shell shell` (0771), **read+write+exec** for the shell user; `/data` is `nosuid,nodev` but not `noexec` | VERIFIED |
| G5 | `/data/local` | `ls -ld` | `drwxr-x--x root root` — not writable by shell | VERIFIED |
| G6 | SELinux | `getenforce`, `dmesg` | `Enforcing`; `dmesg` readable by shell; 36 `avc:` lines in the visible ring since boot (ring truncated, so this is a floor, not a total) | VERIFIED |
| G7 | Deployment / execution of a new binary | — | not authorized in TASK-002; `/data` `nosuid` rules out setuid tricks, exec bit is available | NOT TESTED |
| G8 | Network connectivity test | — | not authorized (no connections made) | NOT TESTED |

## 5. Command log (sanitized, host time)

All commands were issued on the host and dispatched with an explicit device
selection and a `timeout`; nothing was written to the device.

```
19:45  git checkout -b task/002-adb-assessment (from cbd3c34)      rc=0
19:45  adb devices -l                                               rc=0  one device, state "device"
19:46  getprop sys.boot_completed | init.svc.bootanim               rc=0  "1" | "stopped"
19:46  uname -a                                                     rc=0  3.10.49-perf-ge57b843 aarch64, 2016-05-22
19:46  id; id -Z                                                    rc=0  uid 2000, groups incl. input, u:r:shell:s0
19:46  uptime; cat /proc/uptime                                     rc=0  1916 s
19:47  dumpsys battery                                             rc=0  76 %, 27.7 °C, USB powered, charging
19:47  getprop ro.product.* ro.board.* ro.hardware                 rc=0  Letv / Le 1 Pro / x1_na / msm8994 / qcom
19:47  getprop ro.build.* (allowlist) ro.letv.release.version       rc=0  5.0.2, SDK 21, Le1PRO_14S_ROW_CUOCO92, 5.5.014S
19:47  getprop ro.product.cpu.abi*; uname -m                        rc=0  arm64-v8a; abilist 64+32; aarch64
19:48  grep (MemTotal|cores|cpufreq)                                rc=0  3 775 656 kB, 8 cores, 1.55/1.96 GHz
19:48  getenforce; ro.secure; ro.debuggable; ro.boot.*bootstate     rc=0  Enforcing / 1 / 0 / empty
19:48  ls -l /system/bin/{sh,linker,linker64}; ls -ld /data/local/tmp  rc=0  64-bit linker present; tmp 0771 shell
19:49  command -v su; ls -lZ /system/xbin/su                        rc=0  present, 2023 mtime, system_file label
19:49  timeout 12 su -c id                                          rc=1  empty output  (twice, no retry loop)
19:49  pm list packages -3 | grep -iE root-manager names            rc=1  no match
19:50  df (filtered)                                                rc=0  /data 53 G, /system 2.4 G ro
19:50  grep " /data | /system | /dev " /proc/mounts                 rc=0  /data nosuid,nodev; /system ro
19:51  wm size; wm density                                          rc=0  1440x2560, 560
19:51  ls -l /dev/graphics | /dev/fb* | /dev/dri                    rc=2  Permission denied | absent | absent
19:51  cat /proc/fb                                                 rc=0  three mdssfb nodes
19:52  cat /sys/class/graphics/fb0/{name,virtual_size,stride,bits_per_pixel,modes,state}  rc=0  1440x5120, stride 5760, 32 bpp
19:53  ls -lZ /dev/kgsl-3d0 /dev/input/event1                       rc=0  kgsl world-rw, event1 root:input
19:53  getevent -pl                                                 rc=0  event1 synaptics_dsx, protocol B, 10 slots
19:53  grep /proc/bus/input/devices                                 rc=0  six devices listed
19:54  access tests on fb0 / event1 / kgsl / tmp / sh                rc=0  fb0 none; event1 rw; kgsl rw; tmp rwx
19:55  cat /proc/asound/cards; ls -l /dev/snd                       rc=0/2  card 0 present; listing denied
19:55  ls /sys/class/net                                            rc=0  wlan0, rmnet*, p2p0, ...
19:56  /sys/class/power_supply/battery + usb (read-only)            rc=0  354 mA, 4289 mV, Fast, 500 mA limit
19:56  awk CPU part over /proc/cpuinfo; cpufreq max for cpu0/cpu4    rc=0  0xd03; 1.5552 / 1.9584 GHz
```

Safety and authorization decisions: **no writes** (no push, no install, no mount, no
`su` beyond the identity check, no input injection, no reboot, no mode switch, no raw
block access, no screenshots); the touch node was access-tested, never read; no user
data, accounts, messages, media or Wi-Fi configuration was inspected; the serial
never left the local machine.

## 6. Findings

### 6.1 Device identity

Letv **Le 1 Pro**, codename `x1_na`, product name "Le 1 Pro", Qualcomm **MSM8994**
(Snapdragon 810). The USB product string in TASK-001 was the generic `Android`; the
identification now comes from system properties, not from the USB descriptor.

### 6.2 System

EUI **5.5.014S** on **Android 5.0.2 (API 21)**, build `Le1PRO_14S_ROW_CUOCO92`
(incremental 154), build type `user`, `release-keys`, security patch **2016-05-01**,
`ro.secure=1`, `ro.debuggable=0`, **SELinux Enforcing**. Both `su`-related
"eng"-style properties are absent; nothing in the property set proves or disproves a
modified ROM beyond the `CUOCO92` suffix and the `Le1Pro_US` product name.

### 6.3 Architecture

**64-bit kernel (aarch64) with a 64-bit primary userspace** (`ro.zygote=zygote64_32`,
`linker64` present), 32-bit secondary ABI `armeabi-v7a` available. This is the single
biggest difference from the YP-G70 (pure ARMv7, 32-bit, Android 2.3.6) — any
YP-G70-style static ARMv7 binary would run here only as a *32-bit* process, and a
native 64-bit build is the natural target.

### 6.4 CPU and memory

8 cores in two clusters: little **1.5552 GHz**, big **1.9584 GHz** (max freq per
cluster read from cpufreq). `/proc/cpuinfo` advertises `CPU part 0xd03`
(Cortex-A53) and does **not** distinguish the big cores, which is a known kernel
reporting quirk on some Snapdragon 810 firmware; the SoC specification (4×A57 +
4×A53) is **not confirmed** by `cpuinfo` and is therefore stated as "per SoC
documentation, not measured here". RAM: 3 775 656 kB total, no swap.

### 6.5 Storage

64 GB class device: `/data` 53.0 G (39.9 G free), `/system` 2.4 G **read-only**
(55.5 M free — a real constraint if anything ever needs to go there), `/cache` 744 M,
`/persist` 27.5 M, `/firmware` 80 M. `/data` is mounted `nosuid,nodev` — no setuid
escalation path, but execution is not forbidden by mount flags.

### 6.6 Power and charging

Three different numbers that are easy to conflate, now separated:

| Quantity | Value | Source |
|---|---|---|
| USB descriptor **requested** budget | 500 mA | TASK-001 `MaxPower` |
| Kernel **negotiated** input limit | 500 000 µA (500 mA) | `/sys/class/power_supply/usb/current_max` |
| **Measured** battery current | −354 154 µA | `/sys/class/power_supply/battery/current_now` |

The fuel-gauge driver reports a negative value while `status=Charging` and
`charge_type=Fast`; the sign convention of `current_now` is not documented on this
kernel, so only the **magnitude (~354 mA)** is used as a measurement, and it is below
the negotiated 500 mA — consistent with a phone that is charging while running, not
with the descriptor's budget being drawn.

### 6.7 Display — the decisive finding

- The kernel **does** have fbdev: three `mdssfb_*` framebuffers, fb0 = 1440×2560 at
  32 bpp, stride 5760, virtual 1440×5120 (two pages).
- **DRM does not exist** on this kernel/ROM (`/sys/class/drm` absent, no `/dev/dri`).
- **The shell user cannot reach `/dev/graphics/fb0`**: `access(2)` says no read, no
  write, no exec, and even the directory metadata is denied from the `shell` SELinux
  domain. The shell is **not** in a `graphics` group (groups: input, log, adb,
  sdcard_rw, sdcard_r, net_bt_admin, net_bt, inet, net_bw_stats).
- `/dev/kgsl-3d0` **is** world read-write (`u:object_r:gpu_device:s0`), so the GPU
  device is reachable — but reaching the screen through it requires EGL/GLES and a
  window surface, i.e. an Android-side component.

Consequence: the YP-G70 pattern (*write pixels into `/dev/graphics/fb0` from a shell
binary*) is **not available here**. Display access would need root (to open fb0),
an Android application (SurfaceView + EGL), or a GPU compositor route.

### 6.8 Root

`/system/xbin/su` exists, 108 480 B, `root:root 0755`, label `u:object_r:system_file:s0`
— i.e. an ordinary file in `/system`, with **no su domain** and **no manager app**
(Magisk/SuperSU absent from the third-party package list). Its mtime (2023-03-06) is
seven years after the ROM build (2016-05-22), which is consistent with the owner
having placed a root binary there at some point. It does **not** work for the shell
uid: `su -c id` produced no output and exited 1, twice, with no on-device prompt.
Assessed as: **root binary present, root access not available**; the owner's
recollection is plausible but the capability does not exist today.

### 6.9 Input

`/dev/input/event1` = `synaptics_dsx`, direct-input touchscreen, `ABS_X/Y` mapped to
the full 1440×2560 panel, **protocol B** multi-touch with 10 slots, plus `BTN_TOUCH`
and `KEY_HOME/MENU/BACK`. Crucially, the **shell uid is in the `input` group and the
node is readable** — the opposite situation from the display. A native binary could
consume touch today; nothing was read during this task.

### 6.10 Audio and network

ALSA card 0 (`msm8994-tomtom-mtp-snd-card`) present, `/dev/snd` not listable by the
shell user. Network interfaces: `wlan0`, `p2p0`, `rmnet_data0..7` (mobile data),
`dummy0`, `sit0`, `lo` — existence only; no SSID, MAC address, IP address or
connection was inspected or created.

### 6.11 Native execution environment

- `/data/local/tmp`: mode 0771 `shell:shell`, **read+write+exec** for the shell user;
  `/data` is `nosuid,nodev` (no setuid, exec allowed).
- SELinux **Enforcing**; 36 `avc:` denials in the visible `dmesg` ring (truncated — a
  floor).
- Toolchain gap on the host: `arm-linux-gnueabi-gcc` (32-bit, softfp) exists, but
  **no aarch64 compiler, no clang, no NDK**. A 64-bit build is not possible today
  without installing a toolchain, which TASK-002 explicitly forbids.

## 7. Comparison with the YP-G70 baseline (`4178bb3`)

| Aspect | YP-G70 (verified) | Le 1 Pro (measured here) | Matters for? |
|---|---|---|---|
| Class / year | Android multimedia player, 2010 | Phone, 2016 | — |
| SoC | Samsung S5PC110, Cortex-A8 | Qualcomm MSM8994 (Snapdragon 810), 8 cores | native code |
| Bitness | 32-bit only (ARMv7) | **64-bit kernel + 64-bit userspace**, 32-bit secondary | toolchain, all binaries |
| OS / kernel | Android 2.3.6 / 2.6.35.7 | Android 5.0.2 (API 21) / 3.10.49 | syscall/API differences |
| Root | none, and not needed | `su` present but inert; root unavailable | all device access |
| Shell uid groups | no graphics, no input in some builds | **input ✓, no graphics** | touch yes, display no |
| Display path | `/dev/graphics/fb0` readable+writable by shell, `s3cfb` | fbdev exists (mdss) but **unreachable by shell**; **no DRM** | **native HMI is blocked** |
| GPU node | n/a | `/dev/kgsl-3d0` world RW | possible EGL route |
| Touch | `/dev/input/event5`, Type A, lies about BTN_TOUCH | `event1`, protocol B, 10 slots, honest axes | native touch input |
| SELinux | absent | **Enforcing** | every node access |
| Deploy dir | `/data/local/tmp` usable | `/data/local/tmp` 0771, exec allowed, `/data` nosuid | deployment |
| RAM / storage | 385 MB / 8 GB | 3.6 GiB / 64 GB | headroom is not the problem |

The reusable part of YP-G70 is the *methodology* (measure, never assume; static
binaries; confirmed-state semantics), **not** the display architecture. The
assumption "Android ⇒ framebuffer HMI" is exactly what this task disproved.

## 8. Feasibility matrix

| Route | Verdict | Evidence | Prerequisites | Risks | Reversibility | Next test |
|---|---|---|---|---|---|---|
| Read-only ADB assessment | **promising — done** | this report | authorized ADB | none | full | — |
| Native C smoke test (32-bit static) | **promising** | `/data/local/tmp` rwx, `/data` not `noexec`, 32-bit ABI present, SELinux Enforcing (unproven for exec from `shell_data_file`) | one authorized deploy task; `arm-linux-gnueabi-gcc` exists | an exec denial under SELinux is likely to be the first obstacle | full (delete the file) | deploy a 40-line static binary that prints uid/arch and exits |
| Native C smoke test (64-bit) | **uncertain** | 64-bit userspace confirmed, but the host has **no aarch64 toolchain/NDK** | installing a toolchain (needs approval) | toolchain install changes the host, not the device | full | after toolchain decision |
| Touch input | **promising** | `event1` readable, group `input` present, protocol B | a binary that reads evdev | SELinux may still deny open() from a foreign domain | full | read-only `EVIOCG*` ioctl dump from a native test |
| Display backend — fbdev | **blocked** (shell), **possible with root** | fb0 exists but `access(2)` denies everything and the dir metadata is SELinux-denied | root, or a policy change | writing pixels under SurfaceFlinger can tear/flicker | high if root | not proposed without owner decision |
| Display backend — DRM | **blocked** | no `/sys/class/drm`, no `/dev/dri` | a different kernel/ROM | — | — | none |
| Display backend — GPU/EGL | **uncertain** | `/dev/kgsl-3d0` world RW | bionic EGL/GLES client + a surface (SurfaceFlinger or a SurfaceView), i.e. an Android process | complexity, driver-specific | full | study whether a *native* process can create a surface on API 21 (it generally cannot without an app) |
| LVGL HMI (YP-G70 style) | **blocked** | needs fb0 write | root or Android surface | — | — | — |
| LVGL inside an Android app | **uncertain** | GPU node + no install rights measured | APK signing + install (not authorized) | installation changes the device | medium | separate proposal |
| MQTT connectivity | **uncertain** | `wlan0` + `inet` group exist; nothing else measured | network test authorization, a working binary | network policy, TLS-less broker | high | after the smoke test |
| Separate Linux chroot on the *existing* kernel | **uncertain, likely blocked** | chroot needs root (`CAP_SYS_CHROOT`) + mounts; root unavailable. A `proot`-style userspace would need ptrace, which SELinux may deny | root, or a ptrace-capable policy, plus an aarch64/userland tarball | ptrace-based emulation is slow and fragile; no writes yet | high | not proposed in this phase |
| Changing kernel / boot chain | **blocked / high risk** | bootloader state unknown (all `ro.boot.*` state props empty); `su` inert | unlocked bootloader + recovery plan + owner decision | can make the phone unbootable; loses the only working unit | low | explicitly not proposed |

Distinction required by TASK-002: a **userspace/chroot on the installed kernel** is not
a bootloader-unlock operation in principle — but on *this* unit it is blocked earlier,
at root availability, not at the boot chain. Changing the **kernel or boot chain** is
the high-risk class that would need explicit approval; nothing here proposes it.

## 9. Recommendation

**Stop/go: STOP after this report.** The assessment is complete; no implementation.

**One smallest next task (proposal, not started):** *TASK-003 — minimal native
execution and touch probe.*

- Deploy **one** static 32-bit ARM binary (host toolchain already present) into a
  unique project directory under `/data/local/tmp`, run it as the shell uid, and have
  it print: uid/gid/SELinux context, `uname`, and the result of `EVIOCG*` metadata
  ioctls on `/dev/input/event1` (no events read, no writes to the device).
- Purpose: settle the two open questions that gate everything else —
  (a) does SELinux Enforcing allow **exec** from `/data/local/tmp` for the shell
  domain, and (b) is the touch node **openable** from a foreign process (not just
  permission-readable)?
- It must not attempt display access; that route is already known to be blocked and
  needs an owner decision (root vs Android app) first.

Open questions for the owner / supervisor:

1. **Display**: is an Android-side application acceptable (an APK install), or should
   this stay a no-root, no-install project? Without one of those, no GUI is possible
   on this device.
2. **Toolchain**: may an aarch64 cross-compiler (or the Android NDK) be installed on
   the host for a 64-bit build, or should everything stay 32-bit?
3. **Root**: was the `su` binary deliberately placed there, and is re-enabling root a
   route the owner wants to keep open, or should it be treated as dead?
4. **MQTT/broker**: is there a broker reachable from the phone's Wi-Fi for a later,
   explicitly authorized connectivity test?

## 10. Publication

- Branch `task/002-adb-assessment` pushed to `origin`; no merge; `main` untouched at
  `cbd3c34`; `task/001-initial-assessment` unchanged.
- Report-bearing commit: see the completion message (a commit cannot cite its own
  hash).
- Sanitisation: device serial never printed and not stored in the repository
  (`local/.serial`, gitignored); no MAC addresses, SSIDs, IP addresses, account names,
  user files or raw dumps; `dumpsys battery` filtered to the fields reported above.
  The staged diff was reviewed for identifiers before the push.
