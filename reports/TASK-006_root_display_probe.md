# TASK-006 — Read-only framebuffer comparison under existing root

**Status: COMPLETE — the same byte-identical probe that was denied as `shell` opened
fb0 successfully as root.** With the owner-authorised SuperSU context (`uid=0`,
`u:r:init:s0`), `open("/dev/graphics/fb0", O_RDONLY|O_NONBLOCK)` succeeded and both
metadata ioctls returned geometry. SELinux stayed **Enforcing** throughout, no policy
was changed, and the device was left clean.

This proves **read-only access in that context only**. It does not prove write access,
`O_RDWR`, exclusive display ownership, safe coexistence with SurfaceFlinger, or that
anything drawn would be visible and stable.

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 20:15–20:35 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/006-root-display-probe`, from `main` |
| Tested baseline commit | `4fb94bc` (= `origin/main`, the TASK-006 authorization) |
| Target | one ADB device, product `Le 1 Pro`, device `x1_na`, state `device`; selected explicitly with `adb -s "$SERIAL"`; serial local-only |
| Root mechanism | the **existing** SuperSU 2.71 installation from TASK-005; owner manually granted the ADB shell; no new installation, no policy change by the agent |

## 2. Comparison in one table

| | TASK-004 (`shell`) | TASK-006 (authorised root) |
|---|---|---|
| Binary | `sha256 51563390…`, `md5 a84ff04f…` | **byte-identical**, rebuilt from the same source, same hash |
| Effective uid | 2000 | 0 |
| SELinux context | `u:r:shell:s0` | `u:r:init:s0` |
| `getenforce` | Enforcing | Enforcing (before, during, after) |
| `open("/dev/graphics/fb0", O_RDONLY\|O_NONBLOCK)` | **DENIED, EACCES (13)** | **ok, fd=4** |
| `FBIOGET_VSCREENINFO` | not reached | **ok** |
| `FBIOGET_FSCREENINFO` | not reached | **ok** |
| SELinux AVC | `denied { search } … tclass=dir tcontext=u:object_r:graphics_device:s0` | **none for this run** |

The only variable changed between the two runs is the credential. That is what makes the
comparison meaningful: the denial in TASK-004 was *not* about the file, the binary, the
flags or the path — it was the `shell` domain's lack of `search` on the
`graphics_device` directory label, and the `init` domain has it.

## 3. Source provenance and build verification

- `src/fb_probe.c` and `src/build_fb_probe.sh` were taken **unmodified** from
  `origin/task/004-display-probe` (`git checkout origin/task/004-display-probe --
  src/fb_probe.c src/build_fb_probe.sh`); `git diff` against that branch is empty, i.e.
  the reviewed source was reused exactly as authorised.
- Rebuild with `sh src/build_fb_probe.sh` (the fail-closed gates from TASK-004):

```
gate 1  ELF 32-bit … ARM … statically linked … executable          PASSED
gate 2  Class: ELF32  Type: EXEC  Machine: ARM                     PASSED
gate 3  PT_INTERP: none                                            PASSED
gate 4  no dynamic section, no DT_NEEDED                           PASSED
ALL GATES PASSED
sha256 515633904af651d8fd543146143aa6649462888f716686d6f2487d624ca86af3
md5    a84ff04f896cd9824c508a45eedee6e1
```

Both hashes are **identical to the artefact TASK-004 executed**, so this is a
reproducible build, not merely a similar one — a property worth having when an
experiment is repeated under a different credential.

## 4. Identity and context checks

| Check | Context | Observed | Status |
|---|---|---|---|
| Ordinary shell identity | `shell` | `uid=2000(shell) gid=2000(shell)`, groups `1004(input),1007(log),1011(adb),1015,1028,3001,3002,3003,3006`, `context=u:r:shell:s0` | MEASURED |
| Shell enforcing mode | `shell` | `Enforcing` | MEASURED |
| Root identity (one narrow check) | `su -c` | `uid=0(root) gid=0(root)` | MEASURED |
| Root SELinux context | `su -c '/system/bin/id -Z'` | `context=u:r:init:s0` | MEASURED |
| Root enforcing mode | `su -c` | `Enforcing` | MEASURED |
| Enforcing mode after the run | `shell` | `Enforcing` | MEASURED |

Two observations worth recording:

1. **The root context is `u:r:init:s0`, not a dedicated `su` domain.** This is
   SuperSU's system-mode behaviour: its policy patch lets granted callers run in the
   `init` domain rather than a purpose-built one. It is a *consequence of the existing
   installation plus the owner's grant*, not something this task changed — but it also
   means "root" here means "the init domain", which is a broad domain. That is a
   security property of the current setup the owner should know about.
2. `su -c 'id -Z'` failed with `unknown option -- Z` because root's `PATH`
   (`/sbin:/vendor/bin:/system/sbin:/system/bin:/system/xbin`) resolves `id` to
   **busybox** in `/sbin` (BusyBox v1.20.2-cm9), which has no `-Z`. The toybox binary
   had to be named explicitly. This is a host-side scripting trap, not a device fault.

## 5. Deployment, single run, cleanup

| Step | Observed | Status |
|---|---|---|
| Pre-check directory absent (`/data/local/tmp/le1pro_root_fb_probe_006`) | `No such file or directory` (rc=1) | MEASURED |
| Create it, restrictive mode | `drwx------ shell shell u:object_r:shell_data_file:s0` (0700) | MEASURED |
| Push the one reviewed binary, mode 0700 | `-rwx------ shell shell u:object_r:shell_data_file:s0`, 529 412 B | MEASURED |
| Hash equality host vs device | `a84ff04f896cd9824c508a45eedee6e1` on both | MEASURED |
| Execute once through `su -c`, absolute path, time-bounded (30 s) | see §6, device-side rc=0 | MEASURED |
| Enforcing after run | `Enforcing` | MEASURED |
| New AVCs from the root run | **none** — the only `fb_probe` AVC in the ring is TASK-004's (`pid=8054`, `scontext=u:r:shell:s0`) | MEASURED |
| Remove file, remove directory (non-recursive) | `rm` rc=0, `rmdir` rc=0 | MEASURED |
| Cleanup verified | directory absent; `ls /data/local/tmp \| grep -c le1pro_` = 0 | MEASURED |
| Framebuffer write / `O_RDWR` / mmap / pixel read | not attempted (out of scope) | NOT TESTED |

## 6. Exact output of the root run

```
FB_PROBE_V1
probe: read-only reachability of /dev/graphics/fb0 (no mmap, no read, no write)
uid=0 euid=0 pointer_size=4
selinux_context: u:r:init:s0
open: ok path=/dev/graphics/fb0 flags=O_RDONLY|O_NONBLOCK fd=4
FBIOGET_VSCREENINFO: xres=1440 yres=2560 xres_virtual=1440 yres_virtual=5120
  offsets: xoffset=0 yoffset=0
  bits_per_pixel=32 grayscale=0 nonstd=0 activate=16 height=121 width=68
  rotate=0
  red:   offset=0 length=8 msb_right=0
  green: offset=8 length=8 msb_right=0
  blue:  offset=16 length=8 msb_right=0
  transp:offset=24 length=8 msb_right=0
FBIOGET_FSCREENINFO: id=mdssfb_90000 type=0 visual=2 line_length=5760 accel=0
  (smem_start and smem_len omitted on purpose)
close: ok
RESULT rc=0
device_side_rc=0
```

Driver-reported geometry, consistent with the sysfs values measured in TASK-002 and
TASK-004: 1440×2560 visible, 1440×5120 virtual (**two pages**), 32 bpp, BGRA
(`visual=2` = `FB_VISUAL_TRUECOLOR`, R0/G8/B16/A24, 8 bits each), stride 5760 bytes,
`accel=0` (no kernel acceleration), id `mdssfb_90000`.

## 7. What this proves and what it does not

**Proven:**

- The `init` SELinux domain can open fb0 read-only and query its geometry; therefore
  TASK-002/TASK-004's denial was a domain rule on `shell`, and it is now measured from
  both sides with the same binary.
- The screen is a 1440×2560 BGRA double-buffered fbdev surface with no kernel
  acceleration, reachable read-only in the authorised root context.

**Not proven — and easy to over-read:**

- **Write access.** The probe never opened `O_RDWR` and never wrote. `O_RDONLY`
  success says nothing about `FBIO_WRITE`-class operations or writing mapped memory.
- **Display ownership.** SurfaceFlinger is the compositor on a live Android 5.0.2 UI.
  A process that wrote into fb0 would be painting *underneath* it; whether pixels
  survive, flicker, or are immediately repainted is unmeasured and is the classic
  failure mode the YP-G70 project documented.
- **Exclusivity and input coexistence.** No `EVIOCGRAB`, no compositor interaction, no
  service stop — all out of scope here.
- **Persistence.** Nothing is installed, no init hook, no daemon; the access dies with
  the grant.
- **Safety of drawing on a live panel.** Untested; a wrong assumption here can produce
  tearing or a black screen on a device the owner actually uses.

## 8. Unexplained change in policy or state

None observed that contradicts the records: enforcing mode and the graphics AVC set are
unchanged, and no new denial appeared. The one state change since TASK-005 is the
**owner's grant in SuperSU** (previously the shell's request was not authorised), which
is exactly the owner-reported fact this task was built on. Nothing here suggests the
policy was altered; the `init` domain already had the permission.

## 9. Recommendation — exactly one next research step

**A single-pixel visibility trial, as its own explicitly authorised task.** It is the
one experiment that answers the question this project actually cares about: *if a
process writes a known pixel into fb0 under a live SurfaceFlinger, is it visible, and
does it stay visible?*

Minimal shape: write one pixel of a known colour at a documented coordinate, then
(without any pixel capture) verify by re-reading **only that pixel**, and have the owner
confirm visually whether it appears, flickers or is repainted — the same technique the
YP-G70 project used to prove its viewport, but reduced to one pixel.

It is **not** started here because TASK-006 forbids writes to the framebuffer. It would
also settle whether the `O_RDWR` open is even permitted in the `init` domain, which is
currently unknown.

Nothing else is proposed: no daemon, no LVGL port, no service change, no persistence.

## 10. Publication

- Branch `task/006-root-display-probe` pushed to `origin`; no merge; `main` untouched at
  `4fb94bc`; earlier task branches unchanged.
- Committed artefacts: `src/fb_probe.c` and `src/build_fb_probe.sh` (verbatim from
  `task/004-display-probe`, provenance recorded above) plus this report. **No binary**
  (`src/build/` is gitignored).
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and hostname withheld; no framebuffer contents, no pixels,
  no physical addresses; the AVC query was filtered to `fb_probe` only; staged diff
  reviewed before pushing.
