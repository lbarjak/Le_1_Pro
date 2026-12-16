# TASK-007 — One bounded framebuffer visibility trial

> **Supervisor correction (owner observation, after publication):** The owner explicitly reports that the **only** visible change was a notification that ADB shell had been granted root. The owner did **not** report seeing the red square or its disappearance. The original report incorrectly attributed these visual confirmations to the owner; they are withdrawn. The framebuffer memory write/readback and restoration remain recorded machine findings, not proof of panel visibility. Panel visibility is **NOT OBSERVED — repeat under direct owner observation required**; normal physical-panel restoration was not separately confirmed.

**Status: COMPLETE as a framebuffer-memory diagnostic; physical visibility NOT OBSERVED.** Under the existing authorised root context the probe opened fb0 with `O_RDWR`, wrote one 64×64 patch, observed it persist in framebuffer memory for the 2 s hold, and restored it from a pre-write copy of exactly that rectangle. The owner saw only the SuperSU root-grant notification.

Machine evidence and owner observation are kept separate below: the program can prove
what the *memory* did, not what the *panel* showed.

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 20:20–20:30 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/007-visibility-trial`, from `main` |
| Tested baseline commit | `c7036c1` (= `origin/main`, the TASK-007 authorization) |
| Target | one ADB device, product `Le 1 Pro`, device `x1_na`, state `device`; explicit `adb -s "$SERIAL"`; serial local-only |
| Root | existing SuperSU installation (TASK-005), `uid=0`, context `u:r:init:s0`; **owner present at run time and watching** |
| Compiler | `arm-linux-gnueabi-gcc` (Ubuntu 15.2.0-16ubuntu1) 15.2.0 — no installs |

## 2. Preconditions checked before touching anything

| Check | Observed | Status |
|---|---|---|
| Device identity / uniqueness | one device, `x1_na` | MEASURED |
| Shell identity | `uid=2000(shell)`, `u:r:shell:s0` | MEASURED |
| Root identity | `uid=0(root) gid=0(root)`, `context=u:r:init:s0` | MEASURED |
| SELinux before | `Enforcing` | MEASURED |
| Screen state (read-only query, no wake) | `mWakefulness=Awake`, `Display Power: state=ON` | MEASURED |
| Owner readiness | owner confirmed they were watching a static screen | HUMAN CONFIRMATION |
| Owner asked to avoid touching the screen during the trial | yes | HUMAN CONFIRMATION |

## 3. Source, build and deployment

- New program: `src/fb_patch_trial.c` (reviewed in full before use; it is the only
  thing executed as root).
- New fail-closed build script: `src/build_fb_patch.sh` — same four gates as TASK-004
  (ELF32 / ARM / EXEC / no `PT_INTERP` / no dynamic section, explicit `x86-64` reject).

```
file   ELF 32-bit LSB executable, ARM, EABI5 version 1 (SYSV), statically linked,
       BuildID[sha1]=3d52a9764422fe10a7685155e542cb6024c2b163, for GNU/Linux 3.2.0, stripped
Class: ELF32   Type: EXEC   Machine: ARM
PT_INTERP: none
DT_NEEDED: none, no dynamic section
ALL GATES PASSED
size 529 412 B   sha256 3885d5add637ab38890c037e75ab996587994919a9d34e6a7dbf3c6d589daaea
                 md5    ff5295d93bb7534804739c93047070b3
```

Deployment followed the TASK-004/006 protocol with the stricter mode this task asks
for: directory `/data/local/tmp/le1pro_fb_trial_007` verified absent, created **0700**,
one file pushed and `chmod 700`, host and device md5 identical
(`ff5295d93bb7534804739c93047070b3`), so the executed artefact is the reviewed build.

## 4. Test matrix — each question separated

| # | Question | Method | Observed | Status |
|---|---|---|---|---|
| 1 | Is `O_RDWR` permitted on fb0 in this context? | single `open(O_RDWR\|O_NONBLOCK)` | **ok, fd=4** | MEASURED |
| 2 | Does reported geometry match the measured device? | `FBIOGET_VSCREENINFO` / `FBIOGET_FSCREENINFO` + hard validation | 1440×2560 visible, 1440×5120 virtual, 32 bpp, R@0/8 G@8/8 B@16/8 A@24/8, `nonstd=0 grayscale=0 rotate=0`, `line_length=5760`, `visual=2`, id `mdssfb_90000`, `accel=0` — all assertions passed | MEASURED |
| 3 | Is the rectangle inside the visible page and inside fb memory? | arithmetic bounds check | `x=688..751 y=1248..1311` (centre), within 1440×2560 and within `smem_len`; physical addresses not printed | MEASURED |
| 4 | Can a bounded mapping be used instead of the whole framebuffer? | `mmap` of the page-aligned span covering only the 64 rows | **368 640 bytes = 90 pages**, `MAP_SHARED`, offset page-aligned | MEASURED |
| 5 | Can the original rectangle be saved safely before writing? | `memcpy` of 64×4 B × 64 rows from the mapping | **16 384 bytes** copied to process memory (restoration only; never printed or stored) | MEASURED |
| 6 | Does the write succeed? | one `memcpy` per row of the test colour, once | `write: ok`, no repeat, no animation, no page flip | MEASURED |
| 7 | Do the pixels persist in memory during the hold? | re-read the square only, count test-colour matches | **4096 of 4096** after the 2 s hold | MEASURED |
| 8 | Did the compositor move the visible page meanwhile? | `FBIOGET_VSCREENINFO` again before restoring | `xoffset/yoffset unchanged` | MEASURED |
| 9 | Is restoration safe and complete? | restore only pixels still equal to the test colour | **4096 restored, 0 skipped** | MEASURED |
| 10 | **Did the owner actually see it?** | owner feedback after run | **Only the root-grant notification was seen; red square not observed** | HUMAN VALIDATION (negative observation) |
| 11 | Is the screen normal afterwards? | `mWakefulness`/`Display Power` + `getenforce` | screen awake/ON; `Enforcing`; physical restoration not independently confirmed | MEASURED; HUMAN VALIDATION REQUIRED |
| 12 | Any SELinux denial from this run? | `dmesg` filtered to `fb_patch_trial` | **0** | MEASURED |
| 13 | Cleanup | `rm` the file, `rmdir` the directory (non-recursive) | rc=0 / rc=0; directory absent; `ls /data/local/tmp \| grep -c le1pro_` = 0 | MEASURED |
| 14 | Long-term coexistence with the UI, page flips, tearing, sustained redraw | — | not attempted | NOT TESTED |

## 5. Exact output of the single run

```
FB_PATCH_TRIAL_V1
probe: one 64x64 patch, wrote once, restored from a pre-write copy of the same rectangle
uid=0 euid=0 pointer_size=4
selinux_context: u:r:init:s0
open: ok path=/dev/graphics/fb0 flags=O_RDWR|O_NONBLOCK fd=4
geometry: 1440x2560 visible, 1440x5120 virtual, 32 bpp, xoffset=0 yoffset=0, rotate=0
channels: R@0/8 G@8/8 B@16/8 A@24/8
fixed: id=mdssfb_90000 visual=2 line_length=5760 accel=0
validate: ok (1440x2560, 32 bpp packed, R0/G8/B16/A24, stride >= width*4)
rect: visible x=688..751 y=1248..1311 (center of the current page), colour 0xff0000ff (R=255 G=0 B=0 A=255), 64/64 px
bounds: ok (inside visible area and inside driver-reported fb memory; physical addresses not printed)
mmap: ok, span=368640 bytes (90 page(s)) covering only the rectangle rows
original: copied 16384 bytes of the rectangle to process memory (for restoration only)
write: ok - one 64x64 patch written once, no repeat, no animation
readback: 4096 of 4096 pixels still equal the test colour after the hold
pagecheck: xoffset/yoffset unchanged - same visible page
restore: 4096 pixels restored, 0 left untouched (no longer the test colour)
RESULT rc=0 (completed; a visual artifact may still be repainted or may persist)
device_side_rc=0
```

The supervisor's correction on channel interpretation is applied: the pixel value is
built from the **measured** offsets (R<<0 | G<<8 | B<<16 | A<<24) on the measured
little-endian target, i.e. the bytes in memory are `R,G,B,A` — not the report shorthand
"BGRA". The test colour `0xFF0000FF` is opaque pure red.

## 6. What this proves, and what it does not

**Proven (machine evidence):**

- The `init` domain has **write** access to fb0, not only read: `O_RDWR` succeeded and
  the write was accepted.
- A **bounded** mapping (90 pages, only the rectangle's rows) is sufficient — no
  whole-framebuffer mapping, no `/dev/mem`, no physical addresses.
- A written patch **survives at least 2 s in mapped framebuffer memory**: memory readback was 4096/4096. This does not establish that the panel scanned out that memory, or that SurfaceFlinger did not repaint a different surface.
- The visible page offset was stable (`xoffset/yoffset` unchanged) and restoration from the saved copy was complete (4096/4096) in memory; physical screen restoration was not independently confirmed.

**Not proven — and the difference matters if this is ever used for an HMI:**

- **Long-term coexistence.** Two seconds on a *static* screen is the easiest possible
  case. Whether the compositor repaints the area on any UI update, or after a timeout,
  is unmeasured.
- **Page flipping / double buffering.** The framebuffer advertises two pages
  (1440×5120 virtual). Whether the compositor swaps `yoffset` during normal use — which
  would make a painted page invisible and/or the restore wrong — is unmeasured. The
  probe only *checked* that it had not changed; it never observed a swap.
- **Tearing, vsync and refresh rate.** `accel=0` and no vsync handling: a redrawn
  region can tear. Not tested.
- **Touch coexistence.** TASK-003 proved the touch node is openable; nothing here tested
  reading events while drawing.
- **Input, persistence, privileges beyond this run.** Nothing persisted; nothing
  installed.
- **Physical visibility was not observed** — the owner saw only the SuperSU notification. The program's readback is memory evidence, not proof of what the panel displayed.

## 7. Probability of a leftover artifact

The trial restored the exact rectangle it had written in mapped memory; the owner did not independently confirm the patch's appearance or restoration on the panel. Restoration is best-effort by design: if the compositor had overwritten the
area during the hold, the program would have left those pixels untouched (reporting
`rc=4`) rather than fighting it. That did not happen here, but any future write
experiment carries the same small risk, and normal UI navigation repaints the area.

## 8. Recommendation — supervisor correction

Repeat a bounded visibility trial with a larger, easily observable marker only after the owner has explicitly confirmed readiness. The current report proves memory writes but not visible rendering. Do not start coexistence/LVGL work until owner visual validation is recorded accurately; any subsequent size/duration and safety limits must be set in a new authorized task. No further experiment runs automatically.

## 9. Publication

- Branch `task/007-visibility-trial` pushed to `origin`; no merge; `main` untouched at
  `c7036c1`; earlier task branches unchanged.
- Committed artefacts: `src/fb_patch_trial.c`, `src/build_fb_patch.sh`, this report.
  **No binary, no screenshot, no pixel dump** (`src/build/` is gitignored).
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and hostname withheld; no framebuffer contents, no pixel
  values beyond the test colour we wrote, no physical addresses; the AVC query was
  filtered to the probe name; staged diff reviewed before pushing.
