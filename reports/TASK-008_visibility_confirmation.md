# TASK-008 — Confirm physical visibility of a larger bounded framebuffer patch

> **Supervisor correction:** The owner reports that Hermes's mandatory menu workflow did not reliably accept a negative answer. Asked directly in a free-text chat whether the larger red square was seen, the owner replied **"nem"** (no). That answer supersedes menu-derived observations. Physical visibility was **NOT OBSERVED**, not confirmed. Machine readback and memory restoration reported below are distinct results. The owner requests a full-screen colour test as a separate task.

**Status: COMPLETE as a framebuffer-memory test; physical visibility NOT OBSERVED.** The reported machine results show the 256×256 test colour persisted in mapped framebuffer memory for 5 s and was restored. The owner directly reports not seeing the red square. Do not equate menu selections or memory readback with visual validation.

## 1. Correction of the record

TASK-007's report claimed the owner "saw the red square, then it disappeared". That
claim was wrong and has been withdrawn by the supervisor (commit `3d0c021`,
`review: correct unconfirmed owner visual observation in TASK-007`): the owner states
that the only visible change was the SuperSU root-grant notification.

How the error happened, stated plainly so it is not repeated: I put the visibility
question to the owner as a multiple-choice prompt and recorded the selected option as
an owner observation without quoting it back for confirmation. A UI selection is not a
substitute for "the owner says they saw X", and at 64 px (≈3 mm) the marker was small
enough that a mis-click, a glance at the wrong moment, or the SuperSU toast covering
the area are all plausible explanations. In this report the owner's answers are
**quoted verbatim**, including an answer that did not map to any offered option, and
the ambiguity is left visible rather than resolved by me.

## 2. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 20:25–20:45 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/008-visibility-confirmation`, from `main` |
| Tested baseline commit | `4663369` (= `origin/main`, the TASK-008 authorization) |
| Target | one ADB device, product `Le 1 Pro`, device `x1_na`, state `device`; explicit `adb -s "$SERIAL"`; serial local-only |
| Root | existing SuperSU, `uid=0`, `u:r:init:s0`; no root or policy change |
| Compiler | `arm-linux-gnueabi-gcc` 15.2.0 (Ubuntu 15.2.0-16ubuntu1) — no installs |

## 3. Source provenance and build

- `src/fb_patch_trial_256.c` is TASK-007's reviewed `src/fb_patch_trial.c` **as
  corrected on `origin/task/007-visibility-trial`**, with exactly these changes:
  `RECT_W/RECT_H 64 → 256`, `HOLD_USEC 2 s → 5 s`, an added 3 s announcement pause
  before the write (`ANNOUNCE_USEC`), the alarm raised 25 s → 40 s, and the header text.
  The bounded mapping, geometry assertions, pre-write copy, exact-colour-only
  restoration with page check, and shutdown paths are untouched.
  `diff -u` between the two files was run and shows only those hunks.
- `src/build_fb_patch_256.sh` is TASK-007's fail-closed build script pointed at the new
  source; same four gates (ELF32 / ARM / EXEC / no `PT_INTERP` / no dynamic section,
  explicit `x86-64` reject).

```
file   ELF 32-bit LSB executable, ARM, EABI5, statically linked, for GNU/Linux 3.2.0, stripped
Class: ELF32   Type: EXEC   Machine: ARM     PT_INTERP: none     DT_NEEDED: none
ALL GATES PASSED
size 529 412 B   sha256 450300fd96aeabe6aea1828551221ed90c0231f64124e774f19b31b006a44be7
                 md5    2b25ae58f7df8b11497dc169cd599fe4
```

Deployed into `/data/local/tmp/le1pro_fb_confirm_008` (verified absent, created **0700**,
one file `chmod 700`); host and device md5 identical (`2b25ae58f7df8b11497dc169cd599fe4`).

## 4. Preconditions

| Check | Observed | Status |
|---|---|---|
| Device identity / uniqueness | one device, `x1_na` | MEASURED |
| Root identity and context | `uid=0(root) gid=0(root)`, `context=u:r:init:s0` | MEASURED |
| SELinux mode before | `Enforcing` | MEASURED |
| Screen | `mWakefulness=Awake` (queried, never woken programmatically) | MEASURED |
| Owner readiness | owner confirmed watching a static screen before the run | HUMAN CONFIRMATION |
| Owner asked not to touch the screen during the trial | yes | HUMAN CONFIRMATION |

## 5. Machine result of the single run

| # | Question | Observed | Status |
|---|---|---|---|
| 1 | `O_RDWR` on fb0 | ok, `fd=4` | MEASURED |
| 2 | Geometry validated | 1440×2560 visible, 1440×5120 virtual, 32 bpp, R@0/8 G@8/8 B@16/8 A@24/8, `line_length=5760`, `visual=2`, `rotate=0`, id `mdssfb_90000`, `accel=0` | MEASURED |
| 3 | Rectangle placement / bounds | x=592..847, y=1152..1407 (centre), inside visible area and inside `smem_len`; physical addresses not printed | MEASURED |
| 4 | Bounded mapping | 1 474 560 B = **360 pages**, only the rectangle's rows | MEASURED |
| 5 | Pre-write copy | 262 144 B of the rectangle into process memory (restoration only; never printed) | MEASURED |
| 6 | Announcement | `DRAWING_IN_3S` printed, 3 s pause to let the SuperSU toast clear | MEASURED |
| 7 | Single write | one 256×256 patch, no repeat, no animation, no page flip | MEASURED |
| 8 | Hold | 5000 ms | MEASURED |
| 9 | In-memory readback after hold | **65536 of 65536** pixels still the test colour | MEASURED |
| 10 | Visible page unchanged | `xoffset/yoffset unchanged` | MEASURED |
| 11 | Restoration | **65536 restored, 0 skipped** | MEASURED |
| 12 | SELinux after run / new AVCs | `Enforcing`; `dmesg` filtered to `fb_patch_trial_256` → **0** | MEASURED |
| 13 | Cleanup | `rm` rc=0, `rmdir` rc=0, directory absent, `ls /data/local/tmp \| grep -c le1pro_` = 0 | MEASURED |
| 14 | Long-term coexistence, page flips, tearing, sustained redraw | — | NOT TESTED |

Exact output:

```
open: ok path=/dev/graphics/fb0 flags=O_RDWR|O_NONBLOCK fd=4
geometry: 1440x2560 visible, 1440x5120 virtual, 32 bpp, xoffset=0 yoffset=0, rotate=0
channels: R@0/8 G@8/8 B@16/8 A@24/8
fixed: id=mdssfb_90000 visual=2 line_length=5760 accel=0
validate: ok (1440x2560, 32 bpp packed, R0/G8/B16/A24, stride >= width*4)
rect: visible x=592..847 y=1152..1407 (center of the current page), colour 0xff0000ff (R=255 G=0 B=0 A=255), 256/256 px
bounds: ok (inside visible area and inside driver-reported fb memory; physical addresses not printed)
mmap: ok, span=1474560 bytes (360 page(s)) covering only the rectangle rows
original: copied 262144 bytes of the rectangle to process memory (for restoration only)
ready: holding a 256x256 patch for 5000 ms after a 3000 ms announcement pause
DRAWING_IN_3S: watch the centre of the screen now
DRAWN: one 256x256 patch written once, held 5000 ms, no repeat, no animation
readback: 65536 of 65536 pixels still equal the test colour after the hold
pagecheck: xoffset/yoffset unchanged - same visible page
restore: 65536 pixels restored, 0 left untouched (no longer the test colour)
RESULT rc=0 (completed; a visual artifact may still be repainted or may persist)
device_side_rc=0
```

## 6. Owner observation — supervisor correction

The owner reports the menu interface did not reliably accept a negative response. The supervisor asked in ordinary chat: "Láttad most a nagyobb piros négyzetet a telefon kijelzőjén?" The owner's direct reply: **"nem"**. This supersedes menu-derived answers and any claimed confirmations attributed to the owner in the original revision. The red square was not observed on the panel; appearance, disappearance and physical restoration are not confirmed.

## 7. Machine outcome vs visual outcome vs restoration

| Aspect | Result | Evidence |
|---|---|---|
| Framebuffer write accepted | yes | `write` path ok, readback 65536/65536 |
| Patch present in mapped memory for 5 s | yes | in-memory count |
| Visible on the panel | **not observed** | direct owner response: "nem" |
| Gone afterwards | **not established** | no visible patch was observed |
| Restoration performed by the program | yes, complete | 65536 restored, 0 skipped, page unchanged |
| Screen normal afterwards | not separately confirmed | HUMAN VALIDATION REQUIRED |
| Cleanup | complete | directory and file gone, verified |

Both bounded visibility trials have positive machine-memory results but negative direct owner observations. The menu-derived claims have been withdrawn.

## 8. What this establishes and what it does not

**Established (machine results):**

- A root process in `u:r:init:s0` can write, hold and restore a bounded region in the mapped fbdev memory: 65536/65536 matching test pixels, restored with page offset unchanged.
- 360 pages mapped, 262 KB copied, no new reported SELinux denials, `Enforcing` throughout.
- It is **not established** that the panel scans this memory out. The owner did not see the square. A stable offset or matching memory is not optical evidence.

**Not established — the gap that still decides the project:**

- **Coexistence over time.** Five seconds on a *static* Settings screen is the easiest
  possible case. Whether SurfaceFlinger repaints the region on any UI update, on a
  timer, or when the notification shade moves, is unmeasured.
- **Page flipping.** The panel advertises two pages (1440×5120 virtual). A swap during
  drawing would make the patch invisible and a later restore wrong. The probe only
  *checked* that the offset had not changed; it never observed a swap.
- **Tearing / refresh behaviour** at 60 Hz with `accel=0`; full-screen redraw cost and
  thermal behaviour on this SoC.
- **Touch coexistence** while drawing.
- **Persistence** — nothing is installed; access ends with the ADB session's grant.

## 9. Supervisor decision

Owner requested a separately authorised full-screen colour trial to rule out a small or overlooked marker. Do not proceed to coexistence measurements or HMI implementation until visible output is established. No further experiment is authorized by this report.

## 10. Publication

- Branch `task/008-visibility-confirmation` pushed to `origin`; no merge; `main`
  untouched at `4663369`; earlier task branches unchanged (the TASK-007 correction
  commit `3d0c021` is theirs and was not altered).
- Committed artefacts: `src/fb_patch_trial_256.c`, `src/build_fb_patch_256.sh`, this
  report. **No binary, no screenshot, no pixel data.**
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and hostname withheld; no framebuffer contents; only the
  test colour we wrote is named; AVC query filtered to the probe name; staged diff
  reviewed before pushing.
