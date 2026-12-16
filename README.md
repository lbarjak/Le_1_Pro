# Le_1_Pro — legacy Android device assessment

**Status: assessment only; no implementation or device modification approved.**

A legacy Le 1 Pro phone is reported by its owner to accept charging and be visible over USB. The owner recalls rooting it and replacing its original Android system, but its exact model/variant, current ROM, boot state, kernel, architecture and root access have not yet been verified.

This project builds on the experience of [YP-G70](https://github.com/lbarjak/YP-G70): establish facts about the installed system before choosing a minimal native application architecture. Do not copy YP-G70's ARMv7, framebuffer or Android-specific assumptions here.

## First task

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
