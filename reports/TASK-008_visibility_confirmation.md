# TASK-008 — Confirm physical visibility of a larger bounded framebuffer patch

**Status: COMPLETE — physical visibility CONFIRMED by the owner at 256×256 px.**
A single 256×256 red square (≈12 mm at the driver's reported 68 mm width) was drawn
once into the visible framebuffer page, held 5 s, and restored; the owner reports
seeing it and reports it gone afterwards. Machine results and the owner's words are
kept strictly separate below.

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

## 6. Owner observation (verbatim)

Asked after the run, in Hungarian, exactly as the task specifies.

**Q1 — "Láttál a kijelző közepén egy kb. 12 mm-es piros négyzetet? Igen / nem /
bizonytalan."**
→ *"Igen, láttam a piros négyzetet"*

**Q2 — "Mi történt a négyzet eltűnésekor?"** (options: disappeared / still there /
flickered / did not look)
→ *"nem"* — this does not map to any offered option, so it was **not** interpreted.
A follow-up question was asked instead.

**Q2 (follow-up) — "a piros négyzet jelenleg is látszik-e a kijelzőn, vagy eltűnt?"**
→ *"Eltűnt — most nincs piros négyzet a képernyőn"*

Visual outcome: **VISIBLE, then absent afterwards** — HUMAN VALIDATION, answered.

## 7. Machine outcome vs visual outcome vs restoration

| Aspect | Result | Evidence |
|---|---|---|
| Framebuffer write accepted | yes | `write` path ok, readback 65536/65536 |
| Patch present in mapped memory for 5 s | yes | in-memory count |
| Visible on the panel | **yes** | owner: "Igen, láttam a piros négyzetet" |
| Gone afterwards | **yes** | owner: "Eltűnt — most nincs piros négyzet a képernyőn" |
| Restoration performed by the program | yes, complete | 65536 restored, 0 skipped, page unchanged |
| Screen normal afterwards | consistent with the owner's answer; no separate "is everything normal" confirmation was requested this time | HUMAN VALIDATION (partial) |
| Cleanup | complete | directory and file gone, verified |

Note the ordering that now makes sense: at 64 px the marker was ~3 mm and may have
been hidden behind the SuperSU toast or simply missed; at 256 px it was unmistakable.
The corrected record therefore does **not** contradict the earlier memory result — it
never contradicted it, it simply had no valid visual evidence until now.

## 8. What this establishes and what it does not

**Established:**

- The active fbdev page (`mdssfb_90000`, page 0, `yoffset=0`) **is** what the panel
  scans out: a written patch is visible.
- A root process in `u:r:init:s0` can write, hold and restore a bounded region on a
  live Android 5.0.2 UI **without the framework repainting it within 5 s** while the
  screen is static.
- Bounded operation works in practice: 360 pages mapped, 262 KB copied, one write, full
  restoration, no SELinux denials, `Enforcing` throughout.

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

## 9. One recommended next decision (not implementation)

**Decide whether to authorise one coexistence measurement**, because it is now the
single unknown that gates everything else: *does a written region survive when the UI
is not static?*

Minimal shape, if authorised: while the owner scrolls a Settings list, sample
`FBIOGET_VSCREENINFO` `xoffset`/`yoffset` at a bounded rate and — without any pixel
capture — record whether a previously verified static region is still equal to its
written colour after N seconds of UI activity, plus whether the page offset ever
changes. No drawing loop, no LVGL, no service, nothing installed.

If the answer is "the compositor owns the screen and will overwrite us", the project
should stop pursuing a framebuffer HMI on this phone and take the Android-surface
application route instead. That choice is the owner's/supervisor's, not something this
report decides.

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
