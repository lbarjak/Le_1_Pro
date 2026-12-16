# TASK-001 — Preliminary Le 1 Pro discovery

**Authorization:** read-only investigation of the owner's USB-connected Le 1 Pro on the development host. Scope ends with a report and recommendations, not implementation.

## Objective

Determine whether the device can actually boot, what system is installed, and how far the YP-G70 approach can be reused. Produce a factual capability map and a proposed sequence of small follow-up tests. The owner reports charging and USB visibility, and recalls a previous root and ROM replacement. These are unverified starting observations. Do not assume the device is a specific regional variant or has a specific SoC.

## 0. Host and target selection

- Confirm `pwd`, `hostname`, `git remote -v`, `git status --short --branch`, and available versions/paths of `adb`, `fastboot`, `lsusb`, `file`, `readelf`, and installed cross-compilers (`command -v`, `--version` where present). Do not install tools.
- On a fresh clone, start `task/001-initial-assessment` from `main`; use an existing matching branch only if its state is understood. Do not overwrite any local work.
- Examine `lsusb` and `adb devices -l`; optionally `fastboot devices` if installed. Identify the target by USB vendor/product IDs and model when available, with owner confirmation if there is ambiguity. Record only sanitized classifications, never serials. If no target can be identified, stop and publish a partial report.
- Use explicit selection (`adb -s "$SERIAL" ...`, where SERIAL stays local) for every target command. Use host-side `timeout` for probes (typically 5–15 s; no indefinite polling). Never reboot or switch modes just to obtain a result.
- Distinguish USB presence, charging-only, authorized/unauthorized/offline ADB, fastboot, recovery, and a possible vendor diagnostic mode. A USB enumeration alone is not proof of boot. Treat a diagnostic/EDL-only target as blocked and do nothing beyond identification; no programmer, recovery attempt, or flashing.

## 1. Boot and power state

If authorized Android ADB is available, check selected boot properties (e.g. `sys.boot_completed`, `init.svc.bootanim`), `uname -a`, `id`, `uptime` and `dumpsys battery` when supported. Note level/charging/temperature and boot evidence; the screen and physical condition are owner validation. Do not bypass an unauthorized ADB connection, unlock a screen, inject input or alter power settings. Ask owner for only the physical confirmation needed if blocked.

If already in fastboot, only the read-only, narrowly scoped `getvar product` and `getvar unlocked` may be attempted on the explicitly selected target; skip unsupported commands. Never use `getvar all`. If already in recovery, identify the mode only; do not mount, decrypt, inspect user storage or issue recovery operations. No attempt to boot/reboot from any mode. If Android cannot be assessed, mark remaining sections NOT TESTED and publish a partial report.

## 2. Identify installed hardware and software

Use a whitelist, not an unrestricted `getprop` dump:

- Product: `ro.product.manufacturer`, `ro.product.model`, `ro.product.device`, `ro.product.name`, `ro.board.platform`, `ro.hardware`.
- OS/ROM: `ro.build.version.release`, `ro.build.version.sdk`, `ro.build.display.id`, `ro.build.fingerprint` (redact if nonstandard value embeds private data), `ro.build.type`, `ro.build.tags`, `ro.build.version.security_patch`, `ro.modversion`, `ro.lineage.version` when present. Record unknowns, don't infer stock/custom from a single tag.
- Architecture: `uname -m`, `ro.product.cpu.abi`, `ro.product.cpu.abilist`, `ro.product.cpu.abilist32`, `ro.product.cpu.abilist64`. CPU model/core info and MemTotal from filtered `/proc/cpuinfo` and `/proc/meminfo`; exclude any Serial or Hardware ID data. Determine bitness of kernel versus user space, available system executable/linker paths (`/system/bin/linker*`, `/system/bin/sh`) and applicable libc/ABI with a clear evidence source.
- Kernel version, enabled relevant interfaces and SELinux mode (`getenforce` when available). Android properties such as `ro.boot.verifiedbootstate`, `ro.boot.flash.locked`, `ro.boot.vbmeta.device_state` may inform bootloader state, but absent or inconsistent properties must remain unknown.
- Storage: capacity from relevant `df` output and sanitized partition/mount metadata if readable. No raw partition access, file traversal under user storage or device backups.

Any missing tool, property, node or permission is recorded rather than guessed. If ROM identification remains ambiguous, list possible explanations and what is missing.

## 3. Existing root status

- Report shell `id`, whether `su` is available via `command -v su` and selected file metadata if relevant. Distinguish presence of su from successful UID 0.
- If the owner permits the already-configured root path (this task authorizes a narrowly scoped identity check), try only a time-bounded `su -c id` on the selected device. If a root-manager dialog is shown or approval is required, stop and ask the owner; do not auto-approve, retry repeatedly or circumvent it.
- Record verified UID, access restrictions, SELinux context if available (`id -Z`), and the difference between shell-root and application-root. No new rooting, `adb root`, privilege escalation exploits, remounting or weakening security.
- If UID 0 is verified, root-only read-only metadata checks for explicitly named hardware nodes below may be used, one narrow command at a time; no arbitrary root shell or file content dumps.

## 4. Graphics and input feasibility

Use metadata only; do not open device nodes for pixel data or write anything.

- Read supported screen size/density (`wm size`, `wm density` query only, not setters); list graphics device-node metadata in `/dev/graphics`, `/dev/fb*`, `/dev/dri` where present.
- Inspect `/proc/fb`, selected readable framebuffer sysfs values (name, virtual_size, bits_per_pixel, stride, modes where present), DRM card/connector metadata (status/modes) if present, and node owner/group/mode/SELinux labels. Determine whether fbdev/DRM exists; distinguish existence, permission metadata and actual access (the latter not proven by a listing). Note Android SurfaceFlinger/compositor implications as hypotheses, not verified display ownership. No direct rendering or dumps.
- Enumerate input device metadata using `getevent -p` or `getevent -pl` with timeout; additionally `/proc/bus/input/devices` and `ls -l /dev/input` where readable. Identify likely touch node, ABS axes/ranges and multi-touch protocol if supported. Do not capture live key/touch events, grab or inject input.
- Check relevant display/power metadata if available without changing brightness, wake state or lockscreen. Note whether Android activity lifecycle will be a concern.
- Basic audio interface metadata (`/proc/asound/cards`, `/dev/snd`), Wi-Fi interface existence without SSID/MAC/IP or config collection, and relevant sensors only if trivial and permitted. Do not actively test playback, network connections or hardware outputs.

## 5. Native development feasibility

From the measured target, propose candidate host toolchain(s), ABI and static vs Android NDK/bionic linking strategy. Do not install tools, compile or deploy test executables in TASK-001. Document whether existing `/data/local/tmp` is present and its permission metadata; executable deploy/run access is NOT TESTED. Identify kernel/display/input compatibility risks for LVGL, framebuffer or DRM, and Android-native alternatives (e.g. surface-backed application) if direct display access is unsuitable.

If considering a Linux userspace/chroot or full Linux boot, describe only a feasibility hypothesis and prerequisites, risks and likely blockers. Distinguish native userspace on the installed Android kernel from changing the OS or boot chain. Do not download images, access boot partitions, start a chroot or attempt booting. Any such work requires separate approval.

Comparison with YP-G70: briefly review its README and working rules, e.g. if `~/YP-G70` already exists read only, otherwise use GitHub through existing access. No edits to that project. Compare hardware bits, kernel/OS, root, display path, input access, native execution, lifecycle and potential HMI/MQTT applicability. Do not assume compatibility merely because both devices run Android.

## 6. Required deliverable

Create `reports/TASK-001_initial_assessment.md`. This is the deliverable even if the device will not boot.

Include:

1. Date/time (host timezone), host, repo/branch, tested baseline commit, objective and initial owner observations explicitly marked unverified.
2. Test matrix with columns: check, method/command, observed sanitized value/error and status (VERIFIED / HUMAN VALIDATION REQUIRED / FAILED / NOT TESTED). Use VERIFIED only for what the evidence demonstrates; negative findings limited to what was tested.
3. Actual command log with timeouts, exit statuses when available, and relevant sanitized evidence; no blind raw logs. Summarize safety/authorization decisions and whether any writes occurred (expected none on device).
4. Device identity, ROM/OS/kernel/CPU/RAM/storage, USB mode, boot, root, display, input and interface inventory as findings/unknowns.
5. Side-by-side comparison of verified Le 1 Pro vs YP-G70 baseline. Distinguish differences that matter for native C, LVGL and MQTT.
6. Feasibility matrix with each candidate route marked **promising / uncertain / blocked** with evidence, prerequisites, risks, reversibility and next test. In particular evaluate: native C smoke test, display backend, touch, LVGL HMI, MQTT connectivity, Android integration and separate Linux feasibility. This is a proposal, not authorization.
7. Recommend ONE smallest next task, a stop/go judgment and precise questions for the owner if needed. No new development task automatically.
8. Report-bearing commit SHA on remote and any errors in publication in the completion message. Commit only sanitized report(s) after inspection and push the task branch for supervisor review. No merge.

A complete assessment may have NOT TESTED entries. If boot/ADB access cannot be established, the task is **blocked**, not a device failure verdict; publish what is known first. Return a concise Hungarian completion message, branch name, report link, commit SHA, principal findings and KÉSZ or ELAKADT. Play the completion signal as specified in the working rules.
