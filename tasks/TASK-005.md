# TASK-005 — Root restoration feasibility (research only)

**Owner-approved scope:** investigate whether root can be restored on this particular owner-owned Le 1 Pro, without changing the phone. This task does not authorize restoring root, weakening SELinux, modifying the bootloader, rebooting, entering recovery, installing software, flashing, or running an exploit.

## Background and supervisor decision

Review TASK-002–004 reports from their remote branches. Native ELF32 ARM execution and read-only touch-node open are verified. The exact direct framebuffer path is denied from the unprivileged shell domain, with a matching enforcing SELinux AVC for directory search on `graphics_device:dir`. UID 0 alone would not demonstrate that the required SELinux domain or policy permits framebuffer access. Do not equate root status with display ownership.

Measured identity: Letv Le 1 Pro, `x1_na`, MSM8994, Android 5.0.2/API 21, Linux 3.10.49-perf-ge57b843 aarch64, EUI 5.5.014S, display build `Le1PRO_14S_ROW_CUOCO92`; fingerprint `Letv/Le1Pro_US/x1_na:5.0.2/CHXOSOP5501405221S/154:user/release-keys`. Exact ROM provenance and bootloader/recovery state are unverified. Existing `/system/xbin/su` is an ordinary root-owned 0755 file, 108480 bytes, mtime 2023-03-06; `su -c id` returned rc=1 with no output in TASK-002. A narrowly filtered third-party package list found no familiar manager. Neither finding proves that root was never configured or that no other root-manager mechanism exists.

## 0. Repository and operating boundaries

Read all working rules and previous task reports. Use the clean `main` branch updated fast-forward, create `task/005-root-research` from current main. Preserve earlier branches; do not merge. On the host, verify target identity and explicit ADB selection before any narrow read-only probe; a disconnected phone does not prevent document research.

No device writes, new software downloads to the phone, package installations, privilege escalation, exploit execution, attempts to bypass authorization, SELinux changes, remounts, raw partition reads, system modifications or mode transitions. No root prompts or repeated su execution; the previous failure suffices. Do not run suspicious or unknown phone binaries on the host. No data/account/app-private storage inspection. Do not install host tools. Keep hardware identifiers local; no unpublished firmware or binaries in Git.

## 1. Identify the existing su implementation (static, read-only)

- Consult previous measured evidence first. If ADB is available and the target is unambiguous, confirm metadata of the exact known path `/system/xbin/su` (mode, owner, size, label, file type and link status), and a hash if an existing on-device tool can produce it.
- Optional: for static identification only, copy this exact existing regular system binary from the phone to a private, ignored host directory in the project (e.g. `local/root-research/`), provided shell can read it. If the path is a symlink, nonregular file or redirected outside the known system path, stop this probe and report the fact; do not follow it. No access workaround. Never commit or upload the binary, raw binary dumps, or unsanitized strings; do not inspect other files as part of this exception.
- Analyze the local copy without executing it: use existing `file`, `readelf`, `objdump` (metadata only) and narrowly filtered identifying strings if present. Determine ELF class, ABI, interpreter/dependencies, build ID, recognizable implementation/version/manager or service markers where supported by evidence. Do not reconstruct exploit payloads or produce bypass instructions. SHA-256 may be documented for matching public release artifacts if appropriate. Distinguish conclusive identification from suggestive strings and absent evidence. Delete the local copy when no longer needed; never touch its device copy.
- Use the existing recorded failure of `su -c id`; do not run it again. Distinguish ordinary file permissions, daemon/manager-mediated root, context restrictions and missing prerequisites as hypotheses until evidence supports them. Do not run `adb root` or change properties.

## 2. Research exact variant and ROM provenance

Research public sources for the exact `x1_na` / Le1Pro_US variant and `Le1PRO_14S_ROW_CUOCO92` build. Prefer original ROM developer posts, attributable device-specific documentation, source repositories, release notes and trustworthy archived copies. Track source URL/title/date, variant/build applicability and limitations. A similar-looking X800, another region, or model family is not evidence that recovery/firmware is compatible.

Identify whether the specific build originally included root, its intended root-management mechanism if documented, and any documented ROM-specific dependency or recovery prerequisite. Do not guess links, use unknown downloads, fetch firmware archives or root payloads, or treat a forum anecdote as proven compatibility. If sources are unavailable or inconsistent, say so plainly.

## 3. Feasibility and safeguards

Compare these possibilities without implementing them:

- No change / keep currently working Android, using framework display APIs for a future native-C-backed Android app.
- A supported restoration path for the exact ROM's existing root mechanism, **if** documentation and variant evidence establish one.
- A separate, higher-risk recovery/bootloader/firmware path only if credible exact-variant documentation exists; this is a proposal category, not operational instructions. Distinguish unknown bootloader state, unknown recovery state, data-loss/bricking/security risks, verification of signed/known-origin artifacts, backup/rollback requirements, and owner approval.

Do not provide a generic rooting recipe, exploit details, or commands that disable security. Require an independently checkable recovery and preservation plan before recommending any modification. Explain what root access alone would and would not establish about SELinux, actual framebuffer open, Android compositor ownership and display/input coexistence. Compare against an ordinary, removable app using supported Android surface APIs.

## 4. Deliverable

Publish `reports/TASK-005_root_research.md` including:
- measured facts vs owner recollections vs external research vs unresolved hypotheses;
- safe commands, return codes, sanitized local metadata and any exact provenance evidence for `su`;
- links to original sources and their variant/build relevance, contradictions, confidence and unknowns;
- route comparison (root restoration, normal Android application, no change), risk, reversibility, prerequisites and impact on the experimental display goal;
- ONE recommendation, including a stop/go judgment and precise decision required from the owner. If evidence is insufficient to safely recommend root restoration, this is a legitimate completed research conclusion, not permission to try it anyway.

No device action after research. Sanitize, review staged diff, commit and push the task branch, verify remote commit, no merge. Follow the completion signal rules and summarize findings in Hungarian with report link, branch and SHA. Stop for supervisor/owner decision.
