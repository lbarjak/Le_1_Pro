# PLAN-002 — Display route decision after read-only precheck planning

Date: 2026-12-17
Actor: chatgpt (interactive supervisor)
Role: review / project handoff

## Confirmed device baseline, no new measurement

Pinned Le_1_Pro input: `22c74be3d74f6100399d2914f5fcb0526e7ac9a3` (TASK-010 source comparison; includes PLAN-001 and TASK-009). Device x1_na / MSM8994, Android 5.0.2 SDK21, kernel 3.10.49-perf-ge57b843, aarch64. fb0 visible 1440x2560 RGBA32, virtual 1440x5120, stride 5760. TASK-009 proved 3,686,400 green pixels in the mapped memory and restoration; **owner never saw green on the panel**. TASK-017 read-only collector reproduced all 11 pinned metadata values. The live API report was stopped by a false-positive filter; later offline adjudication passed with corrected filter, but there was no live review.

The exact vendor kernel revision was not found in TASK-010 research. Compatible msm8994 3.10.49 plus exact AOSP Android 5.0.2 sources support plausible alternative buffer composition / absent display submission hypotheses, not a proven active display route. Runtime SF/HWC/MDSS state remains NOT TESTED.

## Two completed delegated reviews

The bounded same-session Git inbox (Agent-Orchestrator TASK-026) delivered both jobs, Hermes published results, and the interactive ChatGPT received their notification messages and reviewed the pinned reports:

- [TASK-027 display test plan](https://github.com/lbarjak/Agent-Orchestrator/blob/a39a8e7c7e047bc75bd648ddedb51822b0933426/reports/TASK-027_le1pro_display_test_plan.md), Hermes, commit `a39a8e7c7e047bc75bd648ddedb51822b0933426`. Compared a separately approved future write+FBIOPAN_DISPLAY test with limited read-only composition metadata, recommending the latter first. A negative optical result cannot establish an absent fb base layer (could be covered by HWC layers, different path or no visible submission).
- [TASK-028 read-only precheck](https://github.com/lbarjak/Agent-Orchestrator/blob/6b645eca2745e182fdb256ff4f79a138e1361466/reports/TASK-028_le1pro_readonly_precheck.md), Hermes, commit `6b645eca2745e182fdb256ff4f79a138e1361466`. Six candidate non-personal runtime observations: primary awake/power, HWC version, composition summary, MDSS/MDP state, refresh/VSync, panel state. **0 of 6 have a verified shell-readable privacy-safe interface in the pinned evidence**. This is a feasibility limitation, NOT a measured negative on the device. Raw dumps/debugfs/root escalation not authorized. Future precheck only if a suitable version-matched interface is verified and owner explicitly approves at most six fixed reads / 90 seconds; no writes.

Both are planning only, no phone interaction, no actual new measurements. Project repository untouched by Hermes in these jobs.

## Supervisor decision: next development route

Prefer offline feasibility/design of an Android-supported native surface (NativeActivity / NDK approach for API 21) and a minimal full-screen colour test rather than further speculative direct fb writes or repeating already-known geometry. Preserve preference for a native C HMI, minimal Android glue if unavoidable, no root dependency by design. Investigate actual installed host toolchain, supported ABI and API 21 availability, packaging requirements, full-screen and lifecycle behaviour; distinguish what is verified from what is only proposed. No tool installation, build, APK installation, ADB, phone operation or display ioctl is authorized by this decision. Any tooling installation or device deployment/test needs separate approval. If there is a feasible build plan, later offline implementation can be scoped independently. A future optical test requires owner watching the screen and explicit approval. The FBIOPAN_DISPLAY path is not disproven, but further writes are deferred until an informed decision or a new distinct safely approved hypothesis.

Original evidence, report commit IDs and attribution remain immutable on their branches. This note consolidates the latest supervisor decision, no main merge.
