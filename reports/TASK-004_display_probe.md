# TASK-004 — Framebuffer reachability (actual syscall)

**Status: COMPLETE — diagnostic answered.** `open("/dev/graphics/fb0",
O_RDONLY|O_NONBLOCK)` from a native process running as uid 2000 was **denied with
EACCES (errno 13)**, and the kernel audit log shows the denial comes from **SELinux**
(the `shell` domain has no `search` on the `graphics_device` directory label), not from
file permission bits. Per TASK-004 this is a completed diagnostic outcome, not a failed
task: the probe executed correctly and produced the expected evidence.

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 20:05–20:20 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/004-display-probe`, from `main` |
| Tested baseline commit | `77b561d` (= `origin/main`, the TASK-004 authorization) |
| Target | exactly one ADB device, product `Le 1 Pro`, device `x1_na`, state `device`; selected with `adb -s "$SERIAL"` for every command; serial local-only (`local/.serial`, gitignored) |
| Toolchain | `arm-linux-gnueabi-gcc` (Ubuntu 15.2.0-16ubuntu1) 15.2.0, target `arm-linux-gnueabi`; no installs |
| Prior reports | `reports/TASK-003_native_smoke.md` (`fff5cf3`), `reports/TASK-002_adb_assessment.md` (`a8c6ecc`) |

## 2. Scope of the probe

One question, one syscall: can an unprivileged native process open fb0 **read-only**,
and if so, what geometry does the kernel disclose?

Deliberately excluded (and stated here so no reader over-reads the result): no `mmap`,
no `read()` of pixel data, no write, no drawing, no `O_RDWR`/`O_WRONLY`, no second open
attempt, no root, no alternative access mechanism (no `su`, no `/dev/graphics/fb1`,
no alternate paths), no touch events, no packages, no network tests, no persistent
changes.

## 3. Build, with fail-closed gates

TASK-003's review noted two real weaknesses in that task's Makefile: it *printed* the
ELF facts without asserting them, and its `DT_NEEDED` check ended in a trailing `||`
that could mask a failure. TASK-004 therefore uses a self-contained script,
`src/build_fb_probe.sh`, in which every property is a **gate** that aborts the build
before anything can be pushed:

| Gate | Assertion | Result |
|---|---|---|
| 1 | `file(1)` says ELF 32-bit, ARM, statically linked, executable — **and** rejects `x86-64` explicitly | PASSED |
| 2 | `readelf -h`: `Class: ELF32`, `Machine: ARM`, `Type: EXEC` (each independently checked; an `X86-64` machine type is an explicit failure) | PASSED |
| 3 | no `PT_INTERP` in the program headers | PASSED (none) |
| 4 | no `DT_NEEDED` **and** no dynamic section at all | PASSED (`There is no dynamic section in this file.`) |

Gate 1 exists because TASK-003's first `make` run silently produced an **x86-64**
binary (make's built-in `CC=cc` beats `CC ?=`); the same failure mode would otherwise
reach the device again.

Command and exact flags (also in the script):

```
arm-linux-gnueabi-gcc -O2 -Wall -Wextra -Werror -std=c11 -static -s \
    -o src/build/fb_probe src/fb_probe.c
```

```
ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV), statically linked,
BuildID[sha1]=298a6c93af417bed7fc615f1f426fd2989a79f36, for GNU/Linux 3.2.0, stripped

Class: ELF32   Type: EXEC   Machine: ARM
PT_INTERP: none
DT_NEEDED: none, no dynamic section

529 412 bytes
sha256 515633904af651d8fd543146143aa6649462888f716686d6f2487d624ca86af3
md5    a84ff04f896cd9824c508a45eedee6e1
```

## 4. Pre-run reconfirmation of the node geometry

Before deploying, the framebuffer state was re-read (numbers, never pixels):

```
$ adb -s "$S" shell 'cat /proc/fb'
0 mdssfb_90000
1 mdssfb_70000
2 mdssfb_a0000

fb0/name            = mdssfb_90000
fb0/virtual_size    = 1440,5120
fb0/stride          = 5760
fb0/bits_per_pixel  = 32
fb0/modes           = U:1440x2560p-0
fb0/state           = 0
/sys/class/graphics: fb0 -> …/graphics/fb0, fb1, fb2 (all root:root symlinks)
```

Identical to TASK-002, so the node under test is the same primary display.

## 5. Test matrix

| # | Check | Method | Observed | Status |
|---|---|---|---|---|
| 1 | Toolchain present, no installs | `command -v arm-linux-gnueabi-gcc`, `--version` | 15.2.0, target `arm-linux-gnueabi` | MEASURED |
| 2 | Build gates 1–4 | `sh src/build_fb_probe.sh` | all passed, `ALL GATES PASSED`, rc=0 | MEASURED |
| 3 | Artefact identity | host `md5sum` vs **device-side** `md5sum` | identical `a84ff04f896cd9824c508a45eedee6e1`, 529 412 B | MEASURED |
| 4 | Directory absent before deploy | `ls -ld /data/local/tmp/le1pro_fb_probe_004` | `No such file or directory` (rc=1) | MEASURED |
| 5 | Create it, no overwrite | `mkdir …_004` | created, `drwxrwxrwx shell shell u:object_r:shell_data_file:s0` | MEASURED |
| 6 | Push the one binary, chmod it | `adb push`, `chmod 755` | `1 file pushed, 0 skipped`; `-rwxr-xr-x shell shell` | MEASURED |
| 7 | **Execution** of the probe | one time-bounded run, `timeout 25 adb shell` | ran, printed identity, device-side rc=2 | MEASURED |
| 8 | **`open()` of fb0** | single `O_RDONLY\|O_NONBLOCK` attempt | **DENIED, errno 13 EACCES** | MEASURED (denied) |
| 9 | `FBIOGET_VSCREENINFO` | would follow a successful open | **not reached** (the descriptor never existed) | NOT REACHED |
| 10 | `FBIOGET_FSCREENINFO` | would follow a successful open | **not reached** | NOT REACHED |
| 11 | `close()` check | would follow a successful open | not reached | NOT REACHED |
| 12 | Denying layer | `dmesg` audit lines (read-only, no retry) | `avc: denied { search } … comm="fb_probe" … scontext=u:r:shell:s0 tcontext=u:object_r:graphics_device:s0 tclass=dir permissive=0` | MEASURED |
| 13 | Cleanup: remove file | `rm <file>` | rc=0 | MEASURED |
| 14 | Cleanup: remove directory (non-recursive) | `rmdir <dir>` | rc=0 | MEASURED |
| 15 | Cleanup verified | `ls -ld <dir>`; `ls /data/local/tmp \| grep -c le1pro_` | `No such file or directory`; `0` | MEASURED |
| 16 | Pixels read / written, mmap, drawing | — | not attempted, not authorized | NOT TESTED |
| 17 | `O_RDWR`/`O_WRONLY` open | — | not attempted; a read-only success would not have implied it either | NOT TESTED |
| 18 | Any access as root | — | not attempted, no root available | NOT TESTED |

## 6. Exact output (single run)

```
FB_PROBE_V1
probe: read-only reachability of /dev/graphics/fb0 (no mmap, no read, no write)
uid=2000 euid=2000 pointer_size=4
selinux_context: u:r:shell:s0
open: DENIED path=/dev/graphics/fb0 flags=O_RDONLY|O_NONBLOCK errno=13 (Permission denied)
RESULT rc=2 (diagnostic: open denied)
device_side_rc=2
```

Open outcome and ioctl outcomes are reported **separately**, as required: the open was
denied, therefore the two metadata ioctls were never issued. No geometry was obtained
from the driver in this task; the numbers quoted in §4 come from sysfs, not from the
framebuffer device.

## 7. What the denial actually is

The audit record is precise about the mechanism:

```
avc: denied { search } for pid=8054 comm="fb_probe" name="graphics"
     dev="tmpfs" ino=12474
     scontext=u:r:shell:s0 tcontext=u:object_r:graphics_device:s0
     tclass=dir permissive=0
```

Three things follow:

1. The denial is **SELinux**, not classic Unix permissions. `permissive=0` means the
   policy is in enforcing mode; the `graphics_device` directory label is not searchable
   by the `shell` domain at all. Unix mode bits on `/dev/graphics/fb0` were never even
   consulted, because directory traversal fails first — which also explains why
   TASK-002 could not list or `stat` the path.
2. Any node **inside** `/dev/graphics` is equally out of reach for this domain; this is
   a directory-level policy decision, not a per-node one.
3. Earlier `avc` records in the same ring confirm the same denial from `sh` (TASK-002's
   listing attempts) and from `ls` (the `getattr` denial). The ring shows 37 `avc:`
   lines in total since boot, of which these are the graphics ones.

Distinguishing evidence for the TASK-002 report: its `access(2)` result was an
indicator; this task turned it into a syscall result **and** named the layer. The
mirror conclusion holds in the other direction too — TASK-003 proved that an
`access(2)` "readable" on the touch node corresponded to a real, successful `open()`.

## 8. Implications

**Closed (measured):** the YP-G70 pattern — a shell-uid native binary opening
`/dev/graphics/fb0` and writing pixels — **cannot work on this device as configured**.
Not because the file is missing (fbdev exists, three `mdssfb` nodes, 1440×2560, 32 bpp,
stride 5760) and not because of Unix mode bits, but because the `shell` SELinux domain
may not traverse the graphics directory. Retrying, renaming, using fb1/fb2 or another
path inside `/dev/graphics` would hit the same directory rule; that is why no retry was
attempted.

**Not closed (explicitly):**

- **Root** would run in a different domain and could plausibly pass this check. Not
  available today and not researched here.
- **An Android application** does not need `/dev/graphics/fb0`: it draws through
  SurfaceFlinger with a `Surface`/`SurfaceView` and EGL, i.e. through a domain that the
  policy already trusts. Whether such an app is acceptable (signing, installation) is
  an owner decision, not a technical unknown of this task.
- **GPU/EGL from a native process** (`/dev/kgsl-3d0` is world read-write) is a third,
  unexplored route; a native process on API 21 cannot normally obtain a window surface
  without an app-side component.
- The denial says nothing about **whether the display works** — only that this
  unprivileged path to it is policed.

## 9. Recommendation

**Stop/go: STOP. No implementation.** The diagnostic question is answered; the
remaining questions are decisions, not measurements.

**One recommended next step (a decision task, not code):** write a short architecture
decision note — *"Le 1 Pro display route: Android-surface application vs root-enabled
fbdev vs stop"* — for supervisor/owner approval, containing:

- the measured constraints already established (SELinux denial on
  `graphics_device:dir` for `shell`; fbdev present but unreachable; no DRM; GPU node
  world-readable; touch openable; 32-bit native execution proven);
- the cost and reversibility of each route (an APK is installable and removable; root
  changes the device's security posture; a GPU-only approach still needs an app for a
  surface);
- the single question only the owner can answer: may software be installed on the
  phone at all?

No device work, and in particular no further probing of `/dev/graphics`, is proposed
until that decision exists.

## 10. Publication

- Branch `task/004-display-probe` pushed to `origin`; no merge; `main` untouched at
  `77b561d`; `task/001`…`task/003` unchanged.
- Committed artefacts: `src/fb_probe.c`, `src/build_fb_probe.sh`, this report. **No
  binary** (`src/build/` is gitignored).
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and device hostname withheld; no MAC/SSID/IP, no
  framebuffer contents, no physical addresses (`smem_start`/`smem_len` deliberately not
  printed by the probe); staged diff reviewed before pushing.
