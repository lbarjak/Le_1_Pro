# LE-TASK-010 — Le 1 Pro scanout: source comparison (public sources only)

**Status: COMPLETE (research only).** Public source evidence explains a plausible mechanism for the
measured discrepancy — a successful framebuffer-memory write with no visible colour — but it does
**not** prove which mechanism occurred on this phone. The active scanout path remains unresolved
and the display driver is not claimed to be defective. No device interaction happened in this
task.

## 1. Provenance

| Input | Pin |
|---|---|
| Agent-Orchestrator base | `dd1e8c08a14e0560bc04e4687849f843fba58d43`; read `reports/TASK-017_device_read_adjudication.md` |
| Le_1_Pro pinned input | `f2f538ba3ed193e38c45a6b0e16f4a1afaeab409` on `origin/agent/pilot-004-scanout-plan`; read `AGENTS.md`, `HERMES_WORKING_RULES.md`, `handoff/PROJECT_STATE.md`, `reports/TASK-009_fullscreen_color.md`, `reports/PLAN-001_scanout_next.md` |
| Historical read-only device run (sanitized) | `device-run-2026-12-17T15:51:46Z-b9bf82e5`; evidence SHA-256 `7589c48f11714e47692cd5a19173ca2ad52c9b61214ae1d0eb017734ddc369a4`; 11 recorded metadata values reproduced the pinned baseline; the run stopped on an erroneous text filter (`TASK-009` contains `sk-`); the offline re-evaluation passes the current gate, but **the review model was never called** for that run and no live review verdict exists |

Recorded device facts used below (from the pinned reports / the verified metadata run, **not**
re-measured here): `x1_na`; Snapdragon 810 / `msm8994`; Android 5.0.2 (SDK 21), EUI 5.5.014S,
build `Le1PRO_14S_ROW_CUOCO92`; kernel `3.10.49-perf-ge57b843`, `aarch64`; `fb0` visible 1440×2560,
virtual 1440×5120, 32 bpp, `line_length` 5760, `fix.id mdssfb_90000`, xoffset/yoffset 0; `/proc/fb`
lists `mdssfb_90000,mdssfb_70000,mdssfb_a0000`.

## 2. Test matrix (memory vs optical, never conflated)

| Trial | Mechanism | Memory result | Optical result (owner/supervisor) |
|---|---|---|---|
| TASK-007 | write 64 px red square into mapped fb0 page | readback ok | **negative**; the earlier "seen" claim was withdrawn |
| TASK-008 | write 256 px red square | readback ok | **negative**; the menu-derived "seen" answer was withdrawn |
| TASK-009 | write **full** visible page green, hold 5 s, restore | 3 686 400 / 3 686 400 pixels matched; restore 3 686 400, 0 skipped; yoffset unchanged | **negative** — owner: no green, only the USB-debugging authorisation notification text |
| TASK-017 metadata run (live, read-only, 11 reads) | identity + fb0 sysfs metadata | `simulated: false`, all 11 values equal the baseline | no optical claim; interpretation report stopped at a local text filter, review never ran |

Not established by any of these: which buffer/page the panel controller reads; page flips; tearing;
SurfaceFlinger/HWC/MDSS runtime state (NOT TESTED).

## 3. Source and version table

| # | Source (pinned) | Version match | What it establishes | What it does not |
|---|---|---|---|---|
| S1 | `LineageOS/android_device_letv_x1na` `BoardConfig.mk` @ `3064d02e` (branch `cm-12.1`) — https://github.com/LineageOS/android_device_letv_x1na/blob/3064d02ef1161f12bb44738e72dede54e07da193/BoardConfig.mk | **compatible reference** (community device tree for the same `x1na` device, Android 5.1 CM) | `TARGET_BOOTLOADER_BOARD_NAME := MSM8994` (L34), `TARGET_BOARD_PLATFORM := msm8994`, GPU `qcom-adreno430` (L38–39), `TARGET_KERNEL_SOURCE := kernel/letv/msm8994` (L71), `TARGET_KERNEL_CONFIG := msm8994-x1na-perf_defconfig` (L72), `BOARD_USES_QCOM_HARDWARE := true` (L77) | it is a 5.1 community tree, not EUI 5.5.014S / 5.0.2; it contains no kernel code; the `-perf` config name matches the measured `-perf` kernel suffix only as a naming pattern |
| S2 | `OnePlusOSS/android_kernel_oneplus_msm8994` @ `bd36fb0f` (branch `5.1.1`), `Makefile`: `VERSION 3 PATCHLEVEL 10 SUBLEVEL 49` — https://github.com/OnePlusOSS/android_kernel_oneplus_msm8994/blob/bd36fb0fe9968517b9d9cc4d2ac429d237106d77/Makefile | **compatible reference**: same SoC family (`msm8994`), same kernel sublevel (3.10.49), Android 5.1 CAF base | the CAF-style `mdss_fb` / `mdss_mdp_overlay` code shape described in §4 | it is **not** the `x1_na` vendor kernel (`3.10.49-perf-ge57b843`); vendor config choices (e.g. triple buffering) are unknown |
| S3 | AOSP `frameworks/native`, tag `android-5.0.2_r1`, `services/surfaceflinger/DisplayHardware/HWComposer.cpp` — https://android.googlesource.com/platform/frameworks/native/+/refs/tags/android-5.0.2_r1/services/surfaceflinger/DisplayHardware/HWComposer.cpp | **exact version** (Android 5.0.2) | L112–117: when an fbdev HAL and HWC ≥ 1.1 are both present the fbdev HAL is closed and `mFbDev = NULL`; L167–182: `ALOG_ASSERT(!(mHwc && hwcHasApiVersion(mHwc, HWC_DEVICE_API_VERSION_1_1)), "should only have fbdev if no hwc or hwc is 1.0")`, display properties then come from `queryDisplayProperties` (HWC); L239–250 loads the FB HAL via gralloc (`framebuffer_open`) only to be dropped in that case; L829–843 `mFbDev->post(...)` is the fbdev-only path | nothing about Qualcomm's HWC internals |
| S4 | AOSP `frameworks/native`, tag `android-5.0.2_r1`, `.../DisplayHardware/FramebufferSurface.cpp` | **exact version** | L53–69: the "main framebuffer management" for SurfaceFlinger is a `ConsumerBase` over a `BufferQueue` of gralloc buffers (`GRALLOC_USAGE_HW_FB | GRALLOC_USAGE_HW_RENDER | GRALLOC_USAGE_HW_COMPOSER`), size from HWC — i.e. the GPU/CPU composition target is a gralloc buffer queue, not the fbdev mapping | it does not show which consumer the qcom HWC uses internally |
| S5 | `LineageOS/android_hardware_qcom_display` @ `00888771` (branch `cm-12.1-caf-8994`) | **compatible reference** (CAF display HAL for msm8994, cm-12.1) | `libhwcomposer/hwc.cpp` L1036: the HWC module advertises `HWC_DEVICE_API_VERSION_1_4` (so S3 applies: ≥ 1.1); `libhwcomposer/hwc_utils.h` L578–585: `openFb(dpy)` opens `/dev/graphics/fb0` `O_RDWR`; `hwc_utils.cpp` L181–236: it only issues `FBIOGET_VSCREENINFO`, `MSMFB_METADATA_GET` (`metadata_op_frame_rate`) and `FBIOGET_FSCREENINFO` on that fd and keeps it for `FBIOBLANK` (L246; `hwc.cpp` L522); L255–272 `changeDefaultAppBufferCount()` opens fb0 `O_RDONLY` for geometry only | it is the cm-12.1 CAF HWC, not necessarily the exact EUI build; the running HWC version on the phone is not measured |
| S6 | S2 files: `drivers/video/msm/mdss/mdss_fb.c`, `drivers/video/msm/mdss/mdss_mdp_overlay.c`, `include/uapi/linux/msm_mdp.h` @ `bd36fb0f` | **compatible reference** (as S2) | see §4 with file/line citations | exact vendor deltas unknown |

### Vendor kernel availability (attempted, not found)

- GitHub repository searches for `android_kernel_letv`, `android_kernel_leeco`, `letv msm8994
  kernel` returned msm8996 / msm8976 / MT6795 / x3 trees only (`LineageOS/android_kernel_leeco_msm8996`,
  `LineageOS/android_kernel_leeco_msm8976`, `Le1s/android_kernel_leeco_x3`, `DroidThug/android_kernel_leeco_MT6795`);
  a search for `x1_na kernel msm8994` returned 0 repositories.
- Contemporary reporting (GizChina, 2016-11-30, "LeEco releases kernel source codes for multiple
  devices") lists Le S3, Le 1s, Le 1s Eco, Le 2, Le Max, Le Max 2 and TVs — **not** the Le 1 Pro
  X800/x1_na; the linked portal `http://opensource.le.com` no longer resolves (DNS failure).
- A 2016 XDA thread ("Mission to obtain LE1 Pro X800 US edition source code") records owners
  complaining that LeEco had not released the X800 source.
- Conclusion: **no verified public `x1_na` msm8994 vendor kernel source was found.** The trace
  below therefore uses the compatible msm8994 3.10.49 reference and is labelled as such.

## 4. The traced path (with citations to S2/S6 @ `bd36fb0f`)

**4.1 fbdev registration and geometry.** `mdss_fb.c`:
- L58–62: `MDSS_FB_NUM` is 3 with `CONFIG_FB_MSM_TRIPLE_BUFFER`, otherwise 2.
- L965: `mfd->fb_page = MDSS_FB_NUM;`
- L2319–2321: `var->xres_virtual = var->xres; var->yres_virtual = panel_info->yres * mfd->fb_page;
  var->bits_per_pixel = bpp * 8;`
- L2335: `fix->smem_len = PAGE_ALIGN(fix->line_length * var->yres) * mfd->fb_page;`
- L2338–2340: `id = (int *)&mfd->panel; snprintf(fix->id, sizeof(fix->id), "mdssfb_%x", (u32) *id);`

  → The measured `virtual 1440×5120 = 2 × visible height` matches `fb_page = 2` (the non-triple
  configuration). The `mdssfb_XXXXX` name is the **low 32 bits of a kernel pointer**
  (`&mfd->panel`), not a stable device identifier: three fb instances exist (three mdss fb
  devices), so `/proc/fb` shows three names, and the names change with memory layout. Mirror of
  the measured `/proc/fb` values: measured `mdssfb_90000` was also the measured `fb0` `fix.id`.

**4.2 Memory vs submission.** `mdss_fb.c`:
- L2072–2074: fb_ops = `fb_blank`, `fb_pan_display = mdss_fb_pan_display`, `fb_ioctl = mdss_fb_ioctl`.
- L2980–3040 `mdss_fb_pan_display_ex`: validates offsets, then `atomic_inc` commit/kickoff counters,
  `wake_up_all(&mfd->commit_wait_q)` — i.e. a **submit** step that wakes the commit thread.
- L3042–3065 `mdss_fb_pan_display`: wraps `_ex` with `wait_for_finish = true`.
- L4044: the `MSMFB_DISPLAY_COMMIT` ioctl case (also `MSMFB_OVERLAY_PREPARE` at L3944; the uapi
  header `include/uapi/linux/msm_mdp.h` defines `MSMFB_OVERLAY_SET/UNSET/PLAY/GET` L18–30, and
  `MSMFB_DISPLAY_COMMIT` L61–62).

  → A plain write into the mmap'd fb memory (TASK-009's probe did exactly that, with no setters,
  pan, flip or ioctl) never calls any of these: **memory content changes, but nothing is
  submitted.**

**4.3 The fb page as an MDP layer.** `mdss_mdp_overlay.c`:
- L2317–2393 `mdss_mdp_overlay_get_fb_pipe`: builds an `mdp_overlay` request for the framebuffer
  with `req.src.format = mfd->fb_imgType`, `src.height = fbi->var.yres`,
  `src.width = fix.line_length / bpp` (L2350–2352) and `req.z_order = MDSS_MDP_STAGE_BASE`
  (L2378) — the fb page is a **base-stage layer**, the lowest z-order.
- L2395–2490 `mdss_mdp_overlay_pan_display`: `offset = fbi->var.xoffset * bpp +
  fbi->var.yoffset * fbi->fix.line_length` (L2435–2436); the base pipe's buffer address is
  `mfd->iova` (IOMMU-mapped fb memory) or `fix.smem_start` (L2474–2483), then `+= offset`
  (L2485).

  → The `yoffset` page selection and the base layer only matter when this path runs — that is,
  when the fbdev `pan_display`/commit path is invoked. In that path the fb page is *behind*
  every other layer.

**4.4 What Android 5.0.2 does with fbdev.** S3/S4: with a HWC ≥ 1.1 present, SurfaceFlinger's
`HWComposer` drops the fbdev HAL (`mFbDev = NULL`, S3 L112–117) and gets display properties from
HWC; its composition target is `FramebufferSurface`, a queue of gralloc buffers (S4 L53–69).
S5: the msm8994 CAF HWC advertises HWC 1.4 (`hwc.cpp` L1036) and touches `/dev/graphics/fb0`
only to read geometry/frame rate (`hwc_utils.cpp` L181–236) and to issue `FBIOBLANK`
(`hwc_utils.cpp` L246, `hwc.cpp` L522); it never maps or writes the fb memory.

**4.5 Synthesis.** The Android UI (composed by HWC via MDP overlay pipes / GPU into gralloc
buffers) is therefore **not** drawn into the mdssfb framebuffer page and does not depend on it.
The probe wrote into that page and read it back (a statement about that memory), while the
panel was being scanned out from buffers owned by the composition pipeline. The observed result
— memory matched for 5 s, screen unchanged, a notification text visible — is exactly what that
arrangement produces.

## 5. Evidence, inference, uncertainty

**Established (source citations above; compatible-reference caveat for S2/S5/S6):**
1. The `mdssfb_*` fb device has a double-buffer page layout (`yres_virtual = 2 × yres`) by default,
   consistent with the measured geometry; its name suffix is pointer-derived.
2. Writing fb memory changes that memory only; the display only scans it out when the MDP base
   stage is configured from it **and** a commit (`fb_pan_display`/`MSMFB_DISPLAY_COMMIT`) is
   issued. The TASK-009 probe issued neither.
3. In Android 5.0.2 with HWC ≥ 1.1 (the msm8994 CAF HWC is 1.4), SurfaceFlinger does not use the
   fbdev HAL; the UI scanout is composed from gralloc buffers via HWC/MDP.
4. The qcom msm8994 HWC opens `/dev/graphics/fb0` only for geometry/frame-rate metadata and
   `FBIOBLANK`.

**Inference (not established for this phone):** that during the TASK-009 test the active layer
stack was HWC-composed with no fb base layer (or with an opaque UI layer covering it), so the fb
page was not part of the scanout. Two sub-cases — (a) base stage absent/disabled in the active
composition, (b) base stage present but covered by opaque overlay layers — cannot be separated
with the existing device evidence. Also inferential: that EUI 5.5.014S on 5.0.2 runs a qcom HWC
≥ 1.1 like the cm-12.1 reference (its AOSP consequence needs only ≥ 1.1, so it is robust to the
exact version).

**Plausible reasons for the discrepancy (none claimed as what actually happened):**
- HWC/MDP overlay composition scans out gralloc buffers, not the fb0 page (best supported);
- the fb base layer exists but is fully covered by the current opaque UI layers;
- no commit/submit followed the write (definitely true of the probe's own actions);
- a different buffer/page than the mapped one (weakened by the measured yoffset = 0 and unchanged
  offset, but page selection is only meaningful inside the pan path);
- panel not refreshing / blanked (not observed: the UI was live on screen);
a display-driver defect is **not** claimed and nothing here supports one.

**Uncertainties / NOT TESTED:** vendor kernel and its config (`-perf` defconfig content, triple
buffer off/on beyond the geometry inference); the running HWC version and the actual active MDP
layer stack; SurfaceFlinger/HWC/MDSS runtime state; page flips, tearing, sustained redraw;
whether the fb base layer is enabled in this configuration; whether `yoffset` would have selected
the page the controller reads.

## 6. Recommended next step (one approach; recommendation only, not approved here)

**Hypothesis to test:** the fbdev page *is* (or can be) on the active scanout stack, and the
missing element in TASK-007/009 was **submission**, not memory.

**Approach — smallest bounded observable:** one temporary native C probe under
`/data/local/tmp` (same pattern as TASK-009: single static ARM binary, owner-visible, announced
in plain text), which opens `/dev/graphics/fb0` `O_RDWR`, verifies geometry with the existing
assertions, maps the visible page, writes one full-page test frame, and then calls the documented
fbdev submit path once — `FBIOPAN_DISPLAY` (the `fb_pan_display` op → `mdss_fb_pan_display` →
`mdss_mdp_overlay_pan_display`, §4.2/§4.3) with the current variable info — holds 5 s, counts,
restores, and submits once more to restore the page. No overlay ioctls, no fb memory writes
beyond the already-tested page, no other node, no service or display restart.

**Success criterion (one observable):** the owner reports the panel shows the test colour
(or a green flash) during the hold.
- **Visible** → the fbdev base stage is live and the missing piece was submission: a native C HMI
  on the fbdev path is feasible (write + per-frame pan), which fits the preferred architecture.
- **Not visible** → the fb0 base layer is not on the active scanout stack in this configuration;
  the next route becomes a supported Android-surface approach (native window/SurfaceFlinger
  client) and further fbdev write trials stop.

**Approval boundary:** this is a *device write plus a display-pipeline ioctl*, a distinct
hypothesis from TASK-007/009 — it needs its own explicit owner approval, the owner physically
watching the phone, and the standing stop rules (identity check first, abort on heat/swelling/
disconnect/restart, no root/policy changes, no retries). **Nothing in this task authorises it**,
and no command sequence is provided here as an approved action.

## 7. Scope compliance and diff

- Work was done in an isolated clone of `lbarjak/Le_1_Pro` (`f2f538b`); the owner's checked-out
  tree was not touched. No Agent-Orchestrator change, no settings/skill change, no API call, no
  paid pilot, no credential use, no private state directory read, no phone/ADB/MTP/sysfs access,
  no reboot. Public sources were downloaded to temporary space only; nothing retrieved was
  executed or installed. Downloaded material was treated as untrusted data.
- The only repository change is **one new Markdown file**:

```
 git diff --stat HEAD
  reports/TASK-010_scanout_source_research.md |  202 ++++++++++++++++++++++++++++++++++
  1 file changed, 202 insertions(+)
```

## 8. Status

**COMPLETE (research only)** — a bounded public-source pass with exact/versioned citations. The
vendor `x1_na` kernel source is not publicly available; the trace rests on compatible msm8994
3.10.49 references and the exact AOSP 5.0.2 platform code. **The scanout path is not solved**, no
optical result is claimed, and the recommended device step is a proposal with its own approval
boundary.
