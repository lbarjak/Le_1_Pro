# TASK-009 — Full-screen green test (owner-requested)

> **Supervisor validation — definitive negative optical result:** The owner reported directly in ChatGPT after the test: „Nem jelent meg a zöld. Megint az adb engedély megléte jelent meg szöveges üzenetként a képernyőn.” (No green appeared; only the ADB root-authorization text notification appeared again.) Direct fbdev writes to the tested mapped visible page are therefore closed as the display route under the measured conditions. No further writes are authorized without a distinct, approved hypothesis.

**Status: COMPLETE — machine write/readback/restoration successful; physical green display NOT OBSERVED, confirmed by direct owner report.** One full-screen green frame (1440×2560, 32 bpp, 14 745 600 bytes) was written once into the tested framebuffer page, held 5 s, counted in memory (3 686 400 / 3 686 400 pixels), and restored (3 686 400 restored, 0 skipped). The owner did not see green; only a root authorization notification appeared.

## 1. The record this task starts from

- TASK-007's report claimed the owner saw a 64 px red square. That claim was withdrawn
  by the supervisor (`3d0c021`); the owner's direct answer was **"nem"**.
- TASK-008's report recorded a menu-derived "Igen, láttam a piros négyzetet" for a
  256 px square. That is also withdrawn: the supervisor's direct check reports the
  larger square was **not visible** either.
- `HERMES_WORKING_RULES.md` gained a mandatory section (`c1d0ba3`): owner validation
  must be a single, plain-text, free-text question — no menus, no preset options — and
  a negative or ambiguous answer is a valid result. No hardware observation is verified
  because a menu selection appears to have been made.
- **Consequently this task asked the owner nothing at all.** No menu, no question, no
  interpretation. The run was announced in plain text before execution, and the visual
  outcome is recorded as HUMAN VALIDATION PENDING, to be supplied by the supervisor.

## 2. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 20:32–20:45 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/009-fullscreen-color`, from `main` |
| Tested baseline commit | `903d10c` (= `origin/main`, the TASK-009 authorization) |
| Target | one ADB device, product `Le 1 Pro`, device `x1_na`, state `device`; explicit `adb -s "$SERIAL"`; serial local-only |
| Root | existing SuperSU, `uid=0`, `u:r:init:s0`; no root, policy or permission change |
| Compiler | `arm-linux-gnueabi-gcc` 15.2.0 (Ubuntu 15.2.0-16ubuntu1) — no installs |

## 3. Source provenance and build

- `src/fb_fullscreen_green.c` derives from TASK-008's reviewed
  `src/fb_patch_trial_256.c` (which derives from TASK-007's `src/fb_patch_trial.c`).
  Reviewed logic reused unchanged: one `O_RDWR` open, geometry assertions, overflow-safe
  bounds against driver metadata, page-aligned bounded mapping, pre-write copy of exactly
  what will be written, single write, bounded hold, in-memory match count, page-offset
  recheck, restore-only-pixels-still-equal-to-the-test-colour.
- Documented deltas, and nothing else:

| Item | TASK-008 | TASK-009 |
|---|---|---|
| Marker | 256×256 centre square | **entire visible page** 1440×2560 at x=0,y=0 |
| Colour | red `0xff0000ff` | **green** `0xff00ff00` (R=0 G=255 B=0 A=255) |
| Announcement pause | 3 s | **5 s** |
| Internal alarm | 40 s | **60 s** |

- Build gates: TASK-008's fail-closed script pointed at the new source
  (`src/build_fb_fullscreen_green.sh`) — ELF32 / ARM / EXEC / no `PT_INTERP` / no dynamic
  section, explicit `x86-64` reject.

```
file   ELF 32-bit LSB executable, ARM, EABI5, statically linked, for GNU/Linux 3.2.0, stripped
Class: ELF32   Type: EXEC   Machine: ARM    PT_INTERP: none    DT_NEEDED: none
ALL GATES PASSED
size 529 412 B   sha256 e343e48019718f1a609658b6fc9ab175175f28ac542b50593eb0e4f7cb0d85c2
                 md5    a552c4e211330b67a8945f0e9e6695c6
```

Deployed into `/data/local/tmp/le1pro_fs_green_009` (verified absent, created **0700**,
one file `chmod 700`); host and device md5 identical (`a552c4e211330b67a8945f0e9e6695c6`).

## 4. Preconditions

| Check | Observed | Status |
|---|---|---|
| Device identity / uniqueness | one device, `x1_na` | MEASURED |
| Root identity / context | `uid=0(root) gid=0(root)`, `context=u:r:init:s0` | MEASURED |
| SELinux before | `Enforcing` | MEASURED |
| Screen | `mWakefulness=Awake` (queried; never woken programmatically) | MEASURED |
| Device memory before | `MemFree 83 388 kB` — enough for the 14.7 MB pre-write copy | MEASURED |

## 5. Machine results

| # | Question | Observed | Status |
|---|---|---|---|
| 1 | `O_RDWR` on fb0 | ok, `fd=4` | MEASURED |
| 2 | Geometry validated against the device | 1440×2560 visible, 1440×5120 virtual, 32 bpp, R@0/8 G@8/8 B@16/8 A@24/8, `line_length=5760`, `visual=2`, `rotate=0`, `xoffset=0 yoffset=0`, id `mdssfb_90000`, `accel=0` | MEASURED |
| 3 | Target region | **whole visible page** x=0..1439, y=0..2559; the second (virtual) page never mapped or touched | MEASURED |
| 4 | Bounds | inside the visible area and inside driver-reported fb memory; overflow-safe arithmetic; no physical addresses printed | MEASURED |
| 5 | Mapping | 14 745 600 B = **3600 pages**, page-aligned, covering only the visible region | MEASURED |
| 6 | Pre-write copy | **14 745 600 B** of the visible page into private process RAM, stride preserved; never printed, hashed, transmitted or captured | MEASURED |
| 7 | Announcement | `GREEN_FULLSCREEN_IN_5S` printed, 5 s pause before the write | MEASURED |
| 8 | Write | one full-page green frame, once; no repeat, no animation, no pan, no flip, no ioctl setters | MEASURED |
| 9 | Hold | 5000 ms (the task maximum) | MEASURED |
| 10 | In-memory match after hold | **3 686 400 of 3 686 400** pixels still equal the test colour | MEASURED |
| 11 | Visible page unchanged | `xoffset/yoffset unchanged` | MEASURED |
| 12 | Restoration | **3 686 400 restored, 0 skipped** | MEASURED |
| 13 | SELinux after / new AVCs | `Enforcing`; `dmesg` filtered to `fb_fullscreen_green` → **0** | MEASURED |
| 14 | Device memory after | `MemFree 81 340 kB` — the copy was released, no leak | MEASURED |
| 15 | Cleanup | `rm` rc=0, `rmdir` rc=0, directory absent, `ls /data/local/tmp \| grep -c le1pro_` = 0 | MEASURED |
| 16 | **Did the panel show green?** | owner directly reported no green, only the ADB root-authorization text notification | **HUMAN VALIDATION: negative** |

## 6. Exact output

```
FB_FULLSCREEN_GREEN_V1
probe: one 1440x2560 patch, wrote once, restored from a pre-write copy of the same rectangle
uid=0 euid=0 pointer_size=4
selinux_context: u:r:init:s0
open: ok path=/dev/graphics/fb0 flags=O_RDWR|O_NONBLOCK fd=4
geometry: 1440x2560 visible, 1440x5120 virtual, 32 bpp, xoffset=0 yoffset=0, rotate=0
channels: R@0/8 G@8/8 B@16/8 A@24/8
fixed: id=mdssfb_90000 visual=2 line_length=5760 accel=0
validate: ok (1440x2560, 32 bpp packed, R0/G8/B16/A24, stride >= width*4)
rect: visible x=0..1439 y=0..2559 (WHOLE visible page), colour 0xff00ff00 (R=0 G=255 B=0 A=255), 1440/2560 px
bounds: ok (inside visible area and inside driver-reported fb memory; physical addresses not printed)
mmap: ok, span=14745600 bytes (3600 page(s)) covering only the rectangle rows
original: copied 14745600 bytes of the rectangle to process memory (for restoration only)
ready: holding a 1440x2560 patch for 5000 ms after a 5000 ms announcement pause
GREEN_FULLSCREEN_IN_5S: watch the whole screen now
DRAWN: one 1440x2560 patch written once, held 5000 ms, no repeat, no animation
readback: 3686400 of 3686400 pixels still equal the test colour after the hold
pagecheck: xoffset/yoffset unchanged - same visible page
restore: 3686400 pixels restored, 0 left untouched (no longer the test colour)
RESULT rc=0 (completed; a visual artifact may still be repainted or may persist)
device_side_rc=0
```

## 7. What the machine evidence does and does not establish

**Established by measurement:**

- The `init` domain can map and write the **entire** visible framebuffer page
  (14.7 MB / 3600 pages) with `O_RDWR`, once, without SELinux denials, with `Enforcing`
  unchanged before and after.
- The written content persists in mapped memory for the full 5 s hold (all 3 686 400
  pixels), and the visible-page offset did not change during it.
- A complete, stride-correct copy of the visible page can be held in RAM and restored
  exactly, with no residue and no memory leak.

**Not established by measurement — and the reason this report claims nothing about the
panel:**

- Nothing here proves **optical scan-out**. Mapped-memory readback is a statement about
  RAM/IOMMU-visible memory, not about what the display controller is reading or what the
  panel shows. If the compositor feeds the panel from a different buffer (or from the
  second virtual page, or from a writeback/overlay path), every number above would look
  identical while the screen stayed unchanged — which is exactly the pattern TASK-007 and
  TASK-008 produced.
- Tearing, refresh behaviour, coexistence with SurfaceFlinger, page flips and sustained
  redraw remain untested.

Per the task: **if the owner later reports no green screen, the supervisor's conclusion
is that repeated direct fbdev memory writes do not establish optical scan-out, and
further write trials stop unless a new distinct hypothesis is approved.** Nothing in
this report contradicts that outcome or pre-empts it.

## 8. Supervisor decision

The owner reported no green screen. The YP-G70-style direct framebuffer-memory write route is **closed for the tested fb0 page and write mechanism, in the current Android configuration**. The strong machine result and negative optical result are consistent with a separate scan-out/compositor/overlay/commit path, not proof of which such path is active. Do not retry the same writes or write other pages without a genuinely distinct, approved hypothesis. A normal Android-surface application or separate documented graphics architecture research are potential future directions, not authorized by this report.

## 9. Publication

- Branch `task/009-fullscreen-color` pushed to `origin`; no merge; `main` untouched at
  `903d10c`; earlier task branches (including the supervisor's TASK-007/008 corrections)
  unchanged.
- Committed artefacts: `src/fb_fullscreen_green.c`,
  `src/build_fb_fullscreen_green.sh`, this report. **No binary, no screenshot, no pixel
  data, no capture of the original screen contents.**
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and hostname withheld; no framebuffer contents; only the
  test colour we wrote is named; AVC query filtered to the probe name; staged diff
  reviewed before pushing.
