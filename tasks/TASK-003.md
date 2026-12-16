# TASK-003 — Minimal native execution and touch metadata probe

**Start only when the owner sends explicit authorization to execute this task.** This is a bounded feasibility test, not permission to implement an HMI or modify the installed Android system.

## Supervisor review of TASK-002

Read `origin/task/002-adb-assessment:reports/TASK-002_adb_assessment.md`. Findings accepted: working authorized ADB, x1_na/MSM8994, Android 5.0.2/API 21, Linux 3.10.49 aarch64, primary 64-bit ABI and secondary ARMv7, 3 775 656 kB RAM, 1440×2560 32-bpp double-buffered fbdev, touch metadata/protocol B, unusable existing `su -c id`, and shell access checks denying fb0. The display is NOT accessible using the YP-G70 shell-based framebuffer method as measured; do not generalize this to impossibility of all display architectures. Access checks alone do not prove which enforcement layer independently denies access, or that opening a different node, launching a GPU context or drawing would succeed. Root access is unverified/unavailable through the tested path, not proven impossible everywhere. No additional root research in this task.

## Scope and preparation

- Read `AGENTS.md`, `HERMES_WORKING_RULES.md`, TASK-001, TASK-002 and both reports; update from main with a clean worktree, create `task/003-native-smoke` from current main. Preserve earlier task branches.
- Verify host t590, target x1_na in authorized ADB state; explicitly select that exact device for every command with local-only serial. If ambiguous, stop.
- Use only the already-installed `arm-linux-gnueabi-gcc`. No package install, no AArch64 toolchain/NDK installation or external dependencies. The 32-bit ABI was measured available. A native 64-bit test is deferred.

## Test program

Create `src/native_probe.c`, minimal POSIX/Linux C. Build statically with the existing ARM cross-compiler, document exact version/flags and original source; use `file` and `readelf` to verify ELF32 ARM, static linkage/no PT_INTERP. No network, UI, framebuffer, persistent state, or sensor reading.

The program prints a recognizable marker, process UID/GID, `uname` machine/kernel, `sizeof(void *)`, and, if permitted, its own SELinux context. Then it opens only the touch node identified by TASK-002 after confirming current metadata still identifies it (event node numbering may change), with `O_RDONLY | O_NONBLOCK`. Accept the validated node path as argument or use a fixed path only after host validation. Perform metadata-only `EVIOCGNAME`, `EVIOCGID`, `EVIOCGBIT`, `EVIOCGABS` for relevant ABS/MT axes, reporting bounds and capabilities, not live event samples. Close descriptor. No read loop, no write, no injection, no grab, no event stream, no reading other input nodes. Record errno and meaningful distinct return status for native execution versus input test failure. Use a short internal alarm/timeout to bound duration.

## Temporary deployment (sole device-write exception)

A single new uniquely named project-owned directory beneath `/data/local/tmp/` may be created as the existing shell user. Ensure it did not exist and use mkdir without overwriting. Push the one probe binary into that new directory (no overwriting); chmod only that owned file if needed, validate file size/path. Run once with time-bounded ADB, capture sanitized output/return codes, then remove only that file and rmdir only that newly created directory once finished, including on failure if connection is available. Verify cleanup. Do not remove any pre-existing file, use recursive removal, or alter app/system directories. If disconnected, report exact remaining project-owned path and cleanup status, no mode switching. No root used, no reboot, no network/USB changes, no APK, no graphics access, no changes to system services or security.

If compilation or deployment fails, preserve source and report exactly why; do not change platform/toolchain, security policy or device configuration to force success. If native execution succeeds but input open is denied, report these independently. Permission checks are not execution proof.

## Deliverables

- `src/native_probe.c`, reproducible build instructions or a minimal dedicated Make target if useful; do not commit generated binaries.
- `reports/TASK-003_native_smoke.md`: baseline, toolchain, ELF verification, selected node identification, each command and status, process bitness, effective identity/context, actual open/ioctl results, cleanup verification, limitations, and exactly one proposed next task. Label measured, failed, untested, or human validation required.
- Review staged data for identifiers, commit and push task branch, verify remote SHA, no merge. Report in Hungarian with KÉSZ or ELAKADT and completion signal per working rules.
