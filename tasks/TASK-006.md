# TASK-006 — Read-only framebuffer comparison under existing root

**Execute only when the owner sends this task to Hermes.** The owner has manually authorized the existing SuperSU request and verified `adb shell su -c id` returned `uid=0(root) gid=0(root)`. No new root installation or policy change was required by the owner. This task assesses the existing authorized context only; it is not permission to change SELinux, enable persistence, install software, bypass controls or write to the framebuffer.

## Objective

Repeat TASK-004's read-only framebuffer probe with the currently available, already-authorized root mechanism, keeping the installed OS unchanged. Compare actual open/ioctl results, effective UID and SELinux context with the measured unprivileged failure. Root access does not imply compositor ownership or safe drawing.

## Preparation

- Read repository work rules and TASK-002–005 reports; TASK-005 found installed SuperSU daemons and manager. Correct its prior shell-root limitation with the new owner observation. If owner approval has expired or a prompt appears, stop for the owner; do not approve, use alternate privilege mechanisms or modify SuperSU configuration.
- On a clean worktree, fast-forward main, create `task/006-root-display-probe` from current main. Preserve earlier task branches. Verify unique authorized x1_na device, select explicitly by local-only serial for all ADB operations.
- Review the known `src/fb_probe.c` and `src/build_fb_probe.sh` from `origin/task/004-display-probe` (exact source and build script; no arbitrary downloads). Reuse the versioned source as-is for a fair comparison, or reproduce it byte-for-byte from that branch in the new branch with provenance. Do not execute anything under root that has not been reviewed. The same verified ELF32 ARM static executable is sufficient; do not install tools.
- First record a single narrow existing-root identity check, effective SELinux context and current enforcing mode (e.g. id, id -Z, getenforce, using normal existing su mechanism). Record ordinary shell context and enforcing mode too. If root is denied, current mode is unexpectedly permissive, or target/device state is ambiguous, stop and report rather than changing security controls.

## Bounded deployment and run

- Same temporary device-write exception as TASK-004: create a new uniquely named directory entirely under `/data/local/tmp/`, initially absent, owner shell, restrictive 0700 if feasible (owned path only); copy only reviewed probe with controlled mode. Verify local and on-device hash and expected ELF assertions before executing. No pre-existing file changes, no arbitrary root shell, no world-writable executable directory.
- Run the vetted probe exactly once through the existing SuperSU `su -c` mechanism on the explicitly selected device, time-bounded, using its absolute validated path and only the fixed `/dev/graphics/fb0` target. Capture exit code and actual process UID/context. If root cannot execute it, record the error rather than adjusting security.
- Only `open(O_RDONLY | O_NONBLOCK)` and, on success, metadata-only `FBIOGET_VSCREENINFO` and `FBIOGET_FSCREENINFO` for the same fb0; close FD. No actual framebuffer read, pixel capture, mmap, write, O_RDWR/O_WRONLY open, manipulation of display, service stops, or input events. No switching modes, remounting, policy patching, permissions changes outside the one project-owned temporary directory, or root persistence. Any SELinux audit evidence may be read narrowly and sanitized; do not inspect unrelated data.
- Verify enforcing mode remains unchanged. Clean up the probe file and directory as existing shell, without recursive delete, and verify. If disconnected, report any remaining exact project-owned path; never recover by changing modes.

## Deliverables

Publish `reports/TASK-006_root_display_probe.md` on task branch with source provenance and build verification, exact sanitized output (uid/gid, SELinux context, enforcing mode, open/ioctl results and errno if relevant), comparison with TASK-004 and cleanup. Read-only success would prove access in this context, not write permission or exclusive display ownership. Denial is also a completed diagnostic finding. Note any unexplained change in policy or state; stop rather than remediate. Recommend exactly one next research step, not implementation; no automatic continuation. Review staged content for identifying information, commit and push, verify remote SHA, no merge. Follow reporting and completion sound rules.
