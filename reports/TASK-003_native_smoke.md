# TASK-003 — Minimal native execution and touch metadata probe

**Status: COMPLETE — both questions answered affirmatively.** A project-built static
32-bit ARM binary executed on the device as the `shell` user under SELinux Enforcing,
and it opened the touch node and read its metadata through real `open()`/`ioctl()`
calls. Nothing was left behind on the device.

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 19:50–20:10 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/003-native-smoke`, from `main` |
| Tested baseline commit | `e0988ae` (= `origin/main`, the TASK-003 authorization) |
| Target | exactly one ADB device in `device` state, product `Le 1 Pro`, device `x1_na`; selected explicitly with `adb -s "$SERIAL"` for **every** command; serial kept local (`local/.serial`, gitignored) |
| Toolchain | `arm-linux-gnueabi-gcc` (Ubuntu 15.2.0-16ubuntu1) 15.2.0, target triplet `arm-linux-gnueabi` — the only ARM cross-compiler installed; no installs, no NDK, no AArch64 toolchain |
| Prior reports | `reports/TASK-002_adb_assessment.md` (`a8c6ecc`) — accepted findings; TASK-001 USB-only report |

## 2. What was tested and why

TASK-002 established two things by *permission metadata* (`access(2)` and group
membership): the shell user may read `/dev/input/event1`, and may not touch
`/dev/graphics/fb0`. Permission checks are not execution proof, so this task turned
the input question into a real syscall test, and deliberately did **not** attempt any
graphics access.

Two questions, independently reported:

- **Q1 — native execution:** does SELinux Enforcing allow a foreign, project-built
  binary in `/data/local/tmp` to *execute* as uid 2000, and with what context?
- **Q2 — input access:** can that process *open* the touch node, and what does the
  kernel report about it?

## 3. Source and build

- Source: `src/native_probe.c` (POSIX/Linux C, no third-party dependencies).
  Behaviour: prints marker, uid/gid/egid and supplementary groups, `sizeof(void *)`,
  `uname` fields, its own SELinux context; then opens **only** the node given as
  `argv[1]` with `O_RDONLY | O_NONBLOCK` and performs `EVIOCGNAME`, `EVIOCGID`,
  `EVIOCGBIT(EV)`, `EVIOCGABS` for the ABS/MT axes; closes; exits with a distinct
  status (0 ok, 1 usage, 2 open failed, 3 ioctl failed, 4 not an ABS device,
  5 internal alarm). An internal `alarm(5)` bounds the run; there is no `read()`
  loop, no `EVIOCGRAB`, no write, no injection, no other node, no network, no
  framebuffer, no sensor access and no persistent state.
- Build: `make -C src` — `arm-linux-gnueabi-gcc -O2 -Wall -Wextra -Werror -std=c11
  -static -s -o build/native_probe native_probe.c`. `src/build/` is gitignored; no
  binary is committed.
- Size and hashes of the exact deployed artefact:
  `529 412` bytes, `sha256 9c5b1522c4ac13f9ace09ae1aa02fba9c2be0891c3e4198f7248b1e4a832d760`,
  `md5 22613e5b8c3f142f25f4406fcb4eb7be` — the md5 was recomputed **on the device** and
  matched, so the executed file is byte-identical to the reviewed source build.

### 3.1 ELF verification (host)

```
$ file src/build/native_probe
src/build/native_probe: ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV),
statically linked, BuildID[sha1]=35bc3aa8dda61ca277f3d5c73898e05c890ad36f,
for GNU/Linux 3.2.0, stripped

$ readelf -h      Class: ELF32   Data: LSB   Machine: ARM   Type: EXEC   Entry: 0x104d0
$ readelf -l      LOAD R E 0x6e7c8 / LOAD RW 0x2ef8 / GNU_STACK RW     (no INTERP)
$ readelf -d      There is no dynamic section in this file.
```

ELF32, ARM EABI5, static, **no `PT_INTERP`**, **no `DT_NEEDED`**, non-executable stack.

A build-system trap worth recording: the first `make` invocation produced an
**x86-64** binary, because make's built-in `CC = cc` counts as a defined variable and
therefore defeats `CC ?= arm-linux-gnueabi-gcc`. The ELF check in the Makefile caught
it before deployment; `src/Makefile` now forces the ARM compiler only when `CC` has
make's `default` origin, so an explicit `CC=` on the command line still wins.

## 4. Selected node identification (before deployment)

The event numbering could have changed since TASK-002, so the node was re-identified
live, not assumed:

```
$ adb -s "$S" shell 'for d in /sys/class/input/event*; do n=$(cat $d/device/name); \
    case "$n" in *synaptics*) echo "$d -> $n";; esac; done'
/sys/class/input/event1 -> synaptics_dsx
```

Exactly one match; `/dev/input/event1` was therefore passed to the probe as an
argument (the program has no built-in path).

## 5. Deployment, single run, cleanup

| Step | Command (sanitized) | Observed | Status |
|---|---|---|---|
| Pre-check the directory does not exist | `ls -ld /data/local/tmp/le1pro_native_probe_003` | `No such file or directory` (rc=1) | MEASURED |
| Create it, no overwrite | `mkdir /data/local/tmp/le1pro_native_probe_003` | created, `drwxrwxrwx shell shell u:object_r:shell_data_file:s0` | MEASURED |
| Push the one binary | `adb push src/build/native_probe <dir>/native_probe` | `1 file pushed, 0 skipped`, 529 412 B | MEASURED |
| Permissions | `chmod 755 <file>` | `-rwxr-xr-x shell shell u:object_r:shell_data_file:s0` | MEASURED |
| Integrity | device-side `md5sum` vs host `md5sum` | identical (`22613e5b…`) | MEASURED |
| Run once, time-bounded | `timeout 25 adb shell '<dir>/native_probe /dev/input/event1; echo rc=$?'` | see §6, device-side rc=0 | MEASURED |
| Remove the file | `rm <file>` | rc=0 | MEASURED |
| Remove only that directory | `rmdir <dir>` (not recursive) | rc=0 | MEASURED |
| Verify cleanup | `ls -ld <dir>`; `ls /data/local/tmp \| grep -c le1pro_native_probe` | `No such file or directory`; `0` | MEASURED |

No pre-existing file was touched, no recursive removal was used, no app or system
directory was altered, and the device was not rebooted or reconnected.

## 6. Actual run output (single execution)

```
NATIVE_PROBE_V1
build: static 32-bit ARM probe, project-built (see reports/TASK-003)
uid=2000 euid=2000 gid=2000 egid=2000
groups=1004,1007,1011,1015,1028,3001,3002,3003,3006
pointer_size=4 bits=32
sysname=Linux
kernel_release=3.10.49-perf-ge57b843
machine=aarch64
hostname_len=9
selinux_context: u:r:shell:s0
open: ok path=/dev/input/event1 flags=O_RDONLY|O_NONBLOCK
EVIOCGNAME: synaptics_dsx
EVIOCGID: bustype=0x0000 vendor=0x0000 product=0x0003 version=0x2003
EV bits: SYN=1 KEY=1 ABS=1 REL=0 MSC=0 FF=0 SW=0
ABS_X: value=0 min=0 max=1440 fuzz=0 flat=0 resolution=0
ABS_Y: value=0 min=0 max=2560 fuzz=0 flat=0 resolution=0
ABS_MT_SLOT: value=0 min=0 max=9 fuzz=0 flat=0 resolution=0
ABS_MT_POSITION_X: value=0 min=0 max=1440 fuzz=0 flat=0 resolution=0
ABS_MT_POSITION_Y: value=0 min=0 max=2560 fuzz=0 flat=0 resolution=0
ABS_MT_TRACKING_ID: value=0 min=0 max=65535 fuzz=0 flat=0 resolution=0
ABS_MT_TOUCH_MAJOR: value=0 min=0 max=24 fuzz=0 flat=0 resolution=0
ABS_MT_TOUCH_MINOR: value=0 min=0 max=24 fuzz=0 flat=0 resolution=0
ABS_PRESSURE: value=0 min=0 max=0 fuzz=0 flat=0 resolution=0
close: ok
RESULT rc=0
device_side_rc=0
```

(`hostname_len=9` is printed instead of the hostname itself, so the report carries no
device name.)

## 7. Findings

| Question | Answer | Evidence | Status |
|---|---|---|---|
| **Q1 — native execution as `shell` under SELinux Enforcing** | **YES** | the process ran and printed; uid/euid 2000, `u:r:shell:s0`, from `shell_data_file` in `/data/local/tmp` | VERIFIED |
| Process bitness | **32-bit process on a 64-bit kernel** — `pointer_size=4`, `uname -m = aarch64` | printf + `uname` | VERIFIED |
| Effective identity | uid/euid 2000, gid/egid 2000, groups `1004(input),1007(log),1011(adb),1015(sdcard_rw),1028(sdcard_r),3001,3002,3003,3006` | `getuid`/`getgroups` | VERIFIED |
| **Q2 — touch node open** | **YES**, `open(O_RDONLY\|O_NONBLOCK)` returned a descriptor | `open: ok` | VERIFIED |
| Touch metadata | `synaptics_dsx`, EV_SYN+KEY+ABS, X 0..1440, Y 0..2560, 10 slots, tracking IDs 0..65535, touch major/minor 0..24, **pressure min=max=0** | ioctls | VERIFIED |
| Identical artefact executed | md5 on device == host | `22613e5b…` | VERIFIED |
| Cleanup | directory and file gone, no project traces | `ls`, `grep -c` | VERIFIED |
| Touch **event** stream decodes correctly | — | deliberately not read; no events captured | NOT TESTED |
| `EVIOCGRAB` (exclusive grab) allowed | — | not attempted (would take the panel away from Android) | NOT TESTED |
| Framebuffer `open()` from a native binary | — | **not attempted in this task** (out of scope); TASK-002's fb0 result remains an `access(2)` measurement, not an `open()` failure | NOT TESTED |
| 64-bit native build | — | no AArch64 toolchain by design | NOT TESTED |

Two direct consequences for the architecture:

1. **The 32-bit path is viable.** The measured ABI list allowed it, and the runtime
   proved it: a 32-bit static binary works on this device, so the missing AArch64
   toolchain is an inconvenience, not a blocker.
2. **Input is not the problem; display is.** The touchscreen is openable and fully
   described to an unprivileged native process. Everything now depends on whether a
   display surface can be obtained — and that is the one question this task did not
   test, on purpose.

Correction of emphasis for TASK-002: its fb0 conclusion came from `access(2)` and a
denied directory listing. Those are strong indicators but not proof that a real
`open()` fails. This task's input result is the counter-example that justifies the
distinction — `access(2)` said readable, and `open()` really was readable. The mirror
statement for fb0 (that `open()` fails) is still **unproven**.

## 8. Limitations

- **One run, one node, metadata only.** The probe proves openability, not that events
  decode correctly, not that they arrive at a useful rate, and not that a grab would
  be permitted.
- **No screen test at all.** No `open()`, no `mmap`, no ioctl on any graphics node was
  attempted; all display conclusions in the report set still rest on TASK-002.
- **SELinux context is inherited from the shell**, so this proves the `shell` domain's
  policy treats `shell_data_file` executions and `input_device` opens as allowed — not
  that an app domain, an init service or a different label would.
- **Only the 32-bit toolchain** was exercised; a 64-bit binary may hit different
  loader/SELinux behaviour.
- The device was on USB power throughout; nothing was measured under battery-only
  conditions.
- `ABS_PRESSURE` reports `min=max=0` — the driver does not expose pressure; a UI must
  not rely on it.

## 9. Recommendation

**Stop/go: STOP after this report.** No implementation, no display work, no further
device writes beyond the already-cleaned deployment.

**One smallest next task (proposal, not started): a display-node reachability probe.**

- Extend the same probe pattern (new task, new file, same bounded deploy/cleanup
  protocol) with a single additional syscall: `open("/dev/graphics/fb0",
  O_RDONLY | O_NONBLOCK)` and, if it succeeds, `FBIOGET_VSCREENINFO` /
  `FBIOGET_FSCREENINFO` to report geometry — **no `mmap`, no read of pixels, no write,
  no drawing**.
- Purpose: replace TASK-002's `access(2)`-based conclusion with a real syscall result.
  If `open()` fails, the shell-based display route is conclusively closed and the only
  remaining options are an Android-surface application or root (both owner decisions).
  If it unexpectedly succeeds, the YP-G70 pattern is back on the table and the next
  step is a write test on a corner pixel.
- Nothing about this proposal touches the boot chain, root, packages or system files.

## 10. Publication

- Branch `task/003-native-smoke` pushed to `origin`; no merge; `main` untouched at
  `e0988ae`; earlier task branches unchanged.
- Committed artefacts: `src/native_probe.c`, `src/Makefile`, this report. **No binary
  is committed** (`src/build/` is gitignored).
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and device hostname withheld; no MAC, SSID, IP, account
  or user data collected; the staged diff was reviewed for identifiers before pushing.
