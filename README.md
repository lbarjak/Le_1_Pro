# Le_1_Pro — legacy Android device assessment

**Status: initial assessment complete; direct fbdev memory-write display path closed under the tested Android configuration. No persistent implementation approved.**

A legacy Le 1 Pro phone is reported by its owner to accept charging and be visible over USB. The owner recalls rooting it and replacing its original Android system, but its exact model/variant, current ROM, boot state, kernel, architecture and root access have not yet been verified.

This project builds on the experience of [YP-G70](https://github.com/lbarjak/YP-G70): establish facts about the installed system before choosing a minimal native application architecture. Do not copy YP-G70's ARMv7, framebuffer or Android-specific assumptions here.

## Assessment results (2026-12-16)

- Android 5.0.2 (EUI 5.5.014S, CUOCO92 build), kernel 3.10.49 aarch64, MSM8994 Snapdragon 810, nominal 4 GB RAM / 64 GB storage, 1440×2560 display; target `x1_na`.
- Static ELF32 ARM native execution and real read-only touchscreen open/metadata ioctls verified as the ADB shell. No NDK required for those probes.
- Existing SuperSU installation works after the owner's manual authorization; root UID 0 / `u:r:init:s0`, SELinux Enforcing. No new root installation or policy change by Hermes.
- fb0 is denied to ordinary shell but accessible read/write in the existing authorized root context. Framebuffer metadata, short-lived memory writes, matching readback and memory restoration verified.
- **The owner did not see either bounded red square or the full-screen green frame.** Machine write/readback is not proof of optical scan-out. The YP-G70-style direct writes to the tested fb0 active-page mapping are closed for this configuration. No more writes without a distinct approved hypothesis. A normal Android Surface/EGL route or read-only graphics architecture research are possible separate directions; neither has been authorized for implementation.
- Temporary test binaries/directories cleaned after each reported test. Human observations supersede any menu-derived claims in earlier reports.

Key reports: [native execution](https://github.com/lbarjak/Le_1_Pro/blob/task/003-native-smoke/reports/TASK-003_native_smoke.md), [root framebuffer probe](https://github.com/lbarjak/Le_1_Pro/blob/task/006-root-display-probe/reports/TASK-006_root_display_probe.md), [full-screen green trial and supervisor's optical result](https://github.com/lbarjak/Le_1_Pro/blob/task/009-fullscreen-color/reports/TASK-009_fullscreen_color.md). Reports and source remain in individual task branches for review, not merged into main.

## First task (historical specification)

- [TASK-001 — initial non-destructive assessment](tasks/TASK-001.md)
- [Hermes working rules](HERMES_WORKING_RULES.md)
- [Agent entry point](AGENTS.md)

The first result will be a measured capability matrix and a recommendation: is the device usable, which interfaces are available, and what approaches (native C, LVGL, Android integration or eventually a different Linux environment) are worth exploring? No flashing, bootloader operations, new root, system changes or native deployment in this phase.

## Workflow

Owner: hardware decisions and physical validation. ChatGPT: supervisor, architect and reviewer. Hermes Agent: approved task execution, testing and documentation.

All deliverables go into a task branch and are pushed for review. Keep `main` unchanged by Hermes until explicitly authorized to merge. The initial reference host is expected to be the owner's T590 (verify before proceeding). The repository is private during assessment; strip identifying information even from private reports.

## Repository map

- `tasks/`: supervisor-approved task specifications.
- `reports/`: sanitized evidence, measured results, limitations and recommendations.
- `AGENTS.md`: mandatory task entry point.
- `HERMES_WORKING_RULES.md`: operating rules.

No firmware, personal device contents, secrets, generated binaries or raw device dumps belong in Git.
