# TASK-005 — Root restoration feasibility (research only)

**Status: COMPLETE (research conclusion) — root is not missing, it is installed and
its daemons are running; and root would not by itself solve the display question.
Recommendation: stop on root restoration for the display goal.** No device change was
made; the only device writes were none at all (one read-only copy of a system binary to
a private host directory, deleted again).

## 1. Session metadata

| | |
|---|---|
| Date/time | 2026-12-16, 20:10–20:35 CET (+0100) |
| Host | `t590` — Linux 7.0.0-48-generic, x86_64 |
| Repository | `~/Le_1_Pro`, origin `git@github.com:lbarjak/Le_1_Pro.git` |
| Branch | `task/005-root-research`, from `main` |
| Tested baseline commit | `bc8bf65` (= `origin/main`, the TASK-005 authorization) |
| Target | one ADB device, product `Le 1 Pro`, device `x1_na`, state `device`; selected with `adb -s "$SERIAL"`; serial local-only (`local/.serial`, gitignored) |
| Prior reports | TASK-002 (`a8c6ecc`), TASK-003 (`fff5cf3`), TASK-004 (`92a209c`) |

## 2. Headline finding

`/system/xbin/su` is not an orphan binary. The device carries a **complete SuperSU
2.71 system-mode installation**:

- `/system/app/SuperSU/SuperSU.apk` — the manager, installed as a **system app**
  (`versionCode 271`, `versionName 2.71`);
- `/system/xbin/su` (108 480 B), `/system/xbin/daemonsu` (108 480 B, same size),
  `/system/xbin/sugote` (108 480 B), `/system/xbin/sugote-mksh` (289 112 B),
  `/system/xbin/supolicy` (42 712 B) — all `root:root 0755`, all with mtime
  **2023-03-06 17:36**;
- `/system/etc/install-recovery.sh` (629 B, same mtime) — SuperSU's boot hook;
- **root-owned SuperSU daemons are running right now**: `daemonsu:mount:master`,
  `daemonsu:master`, `daemonsu:10138`, `daemonsu:0`.

So TASK-002's conclusion needs sharpening, not reversing: *root binary present, root
access not granted to the ADB shell* — not "root absent". The failure of `su -c id`
(rc=1, no output, never re-run here) is consistent with a SuperSU **authorisation**
decision that was never granted for the shell, not with a missing installation.

Also recorded: `sugote` carries the label `u:object_r:zygote_exec:s0` (not
`system_file`), which is the tell-tale of SuperSU's zygote-hook installation style.

## 3. Measured facts vs recollections vs research vs hypotheses

| Statement | Kind | Evidence | Confidence |
|---|---|---|---|
| `su` is a Chainfire **SuperSU** binary, not a ROM-built su | MEASURED | strings in the binary: `eu.chainfire.supersu` paths, `supersu.cfg`, `supolicy`, `sugote`, `daemonsu:sugote:%d:%d`, `NativeAccessReceiver` broadcast format, marker `2.70:SUPERSU` | **conclusive** |
| SuperSU **2.71** manager installed as a system app | MEASURED | `pm path` → `/system/app/SuperSU/SuperSU.apk`; `dumpsys package` → versionCode 271 / versionName 2.71 | conclusive |
| Companion binaries + boot hook present | MEASURED | `ls -lZ` of `/system/xbin/{su,daemonsu,sugote,sugote-mksh,supolicy}`, `/system/etc/install-recovery.sh`, all 2023-03-06 | conclusive |
| SuperSU daemons run as root | MEASURED | `ps` shows `daemonsu:master`, `daemonsu:0`, `daemonsu:10138` as user `root` | conclusive |
| Shell may not obtain root through `su` | MEASURED (TASK-002, not repeated) | `su -c id` → no output, rc=1 | conclusive for *that* caller at that time |
| Root was installed by the owner in 2023 | **HYPOTHESIS** | ROM is from 2016 (build date), all su-related files are 2023-03-06, the owner recalls rooting | plausible, unproven |
| The ROM itself ships root | **EXTERNAL RESEARCH** | CUOCO92 author thread lists "Gapps und Root"; Spanish install tutorial: "El root sí, la ROM lo trae" | strong for the ROM family, but the 2023 mtimes suggest a later re-installation |
| Owner rooted and replaced the ROM | **RECOLLECTION** | owner statement | consistent with everything above |
| Root would grant framebuffer access | **HYPOTHESIS — untested** | TASK-004's denial is an SELinux type rule on the `shell` domain; a root process runs in a different domain, which *may* have different rules | **unknown; must not be assumed** |
| Bootloader/recovery state | **UNKNOWN** | all `ro.boot.*` state properties empty (TASK-002); no fastboot on host, no recovery entered | unmeasured |

## 4. SuperSU identification details

```
device path      /system/xbin/su
type             regular file, not a symlink, not redirected
size             108 480 bytes
mode / owner     0755 root:root
SELinux label    u:object_r:system_file:s0
mtime            2023-03-06 17:36  (ROM build date is 2016-05-22)
md5              1b163880050e3eb152016efc21b5ee64
sha256           2481e347a91ca68fdaed156ea8db9be1c4c12824ac6a168e9a60cf4c908b0553

host copy (private, local/root-research/su.bin, since deleted)
file             ELF 64-bit LSB shared object, ARM aarch64, dynamically linked,
                 interpreter /system/bin/linker64, stripped
readelf -h       ELF64, AArch64, Type DYN (PIE shared object)
readelf -l       Requesting program interpreter: /system/bin/linker64
readelf -d       NEEDED libdl.so, libstdc++.so, libm.so, libc.so  (bionic)
version marker   "2.70:SUPERSU"
```

Identification is **conclusive** for the implementation family: the strings are
Chainfire SuperSU's own (`eu.chainfire.supersu` configuration/log/request paths, the
`supolicy` and `sugote` helpers, the `NativeAccessReceiver` broadcast used for its
access prompts). The exact patch level is **suggestive only** (`2.70:SUPERSU` inside a
2.71 manager), because SuperSU's su binary is not individually versioned in a way that
can be matched to a release without the original zip's manifest.

The binary was copied once to `local/root-research/` (gitignored), analysed without
execution (`file`, `readelf`, filtered `strings`), and **deleted**; the device copy was
never touched. No raw binary, dump or unsanitised string table is in Git.

## 5. ROM provenance (external research)

| Source | Title | Date | Relevance | Confidence |
|---|---|---|---|---|
| https://androidfilehost.com/?flid=64249&sort_by=date&sort_dir=DESC&w=files | *Downloads for: LETV LeEco Le1 Pro X800* — file `Le1PRO_US_X800-ROW-PB-v60-CUOCO92-5.5.014S.zip`, 1.3 GB, upload Jul 03 2016 | 2016-07-03 | The build string on our device is `Le1PRO_14S_ROW_CUOCO92`; this is the only matching published artifact, for the **US X800** variant | high (file listing, not a download — nothing was fetched) |
| https://xdaforums.com/t/letv-1-pro-us-version-cuoco92-5-5-014s-zip.3410819/ | *Letv 1 pro US version CUOCO92 5.5.014S.zip* — "The CUOCO92 release new Rom For US Version **PORTING FROM X900 RELEASE**" | 2016-07-04 | Establishes that this is a **community port of the Le Max (X900) 5.5.014S EUI build**, not an official X800 firmware | high for "port", from the release thread itself |
| https://www.movilesdualsim.com/tema/letv-le1pro-x800-version-us-cuoco92-12s-14s-beta-port-x900.144590/ | *LeTV Le1Pro X800+ Versión US CUOCO92 12s-14s (beta port x900)* | 2016-07-03 | Independently confirms the X900 port lineage and lists user-reported defects (lag, heat, poor battery on 14S; SIM1 2G-only; no double-tap) | medium (community, but a dated, detailed write-up) |
| https://www.movilesdualsim.com/tema/instalacion-rom-cuoco92-para-letv-x800-us.142784/ | *Instalación de TWRP modelo US y rom de Cuoco92* | 2016 | The documented installation path for this ROM is **TWRP recovery + ROM zip**, and the author states the ROM brings root: "El root sí, la ROM lo trae" | medium-high |
| http://www.chinamobiles.org/threads/leeco-le1pro_cn-us-x800-multilanguage-rom-cuoco92.47343/ | *LeEco (Le1Pro_CN/US) X800+ MULTILANGUAGE ROM CUOCO92* | 2016-06 | Changelog of the CUOCO92 series lists "Gapps und Root" among modifications | medium |

Contradictions and gaps, stated plainly:

- **No official Letv/EUI documentation was found** for this exact build string; every
  source above is community material. Nothing was downloaded, so no artifact was
  verified by hash against the phone's system partition — that would need raw partition
  reads, which are out of scope.
- The **2023 mtimes** on the SuperSU files do not match a 2016 ROM flash. Either the
  system partition was modified later (a separate SuperSU install or a re-flash) or the
  ROM's own timestamps were normalised differently. The mtimes are evidence that
  something was written in 2023; the mechanism is not established.
- XDA posts in that thread allege that US CUOCO92 builds carried the *Ghost Push*
  trojan and that users removed it with a third-party scanner. **Unverified**, and
  expressly not investigated here (no scanning, no app inspection). It is a reason for
  caution about re-flashing this ROM, not a finding about the current system.
- Nothing in the sources describes whether this ROM's `su` domain can traverse
  `/dev/graphics`, because nobody asked that question.

## 6. What root would and would not establish

The supervisor's point is confirmed by measurement order: TASK-004's denial was an
enforcing **SELinux type rule** — `avc: denied { search } … scontext=u:r:shell:s0
tcontext=u:object_r:graphics_device:s0` — not a Unix permission bit. Therefore:

| Question | Would UID 0 answer it? |
|---|---|
| Can a root process open `/dev/graphics/fb0`? | **No, not by itself.** It runs in a different domain (`su`, `init`, or `zygote`-derived); whether *that* domain has `graphics_device:dir search` is a separate SELinux fact, unmeasured here. |
| Does root own the display? | **No.** SurfaceFlinger is the compositor; a root process writing into fb0 would be drawing *underneath* an active compositor, with the tearing/overpaint problems the YP-G70 project already documented on a device where nobody else was compositing. |
| Would root let LVGL coexist with Android's UI? | **Unknown, and likely worse on this device** — a 1440×2560 phone with an active framework, versus a 2010 player whose framework was nearly idle. |
| Would root make the app-install route unnecessary? | No: an app needs no root at all. |

The only honest statement today: **root might be one way to reach fb0, and nobody has
measured whether it is.** Closing that gap would require running a root-context probe —
i.e. exactly the kind of security-relevant action this task does not authorise.

## 7. Route comparison

| | **A. No change — Android application using supported surface APIs** | **B. Authorise the existing SuperSU root** | **C. Recovery / bootloader / firmware path** |
|---|---|---|---|
| What it means | A normal APK (SurfaceView/EGL, or a native library behind a small Java shell) draws through SurfaceFlinger | Grant the shell/adb a SuperSU authorisation and re-probe as root | TWRP / re-flash / bootloader work to change the ROM |
| Prerequisites | signing + **installation of an APK** (owner decision); Java/Android build chain (currently absent on the host) | SuperSU app present ✔; owner taps an allow/deny prompt; **no exploit needed** | unlocked bootloader (state unknown), recovery (unknown), trusted firmware (none verified), rollback plan |
| Reversibility | **high** — uninstall the app | **medium-high** — revoke in the app; but the policy edits SuperSU performs are not trivially undone | **low** — data loss, bricking, anti-rollback, and no verified stock image |
| Risk | low: no security weakening, no system change | medium: knowingly widening privilege; `supolicy` may patch SELinux policy, i.e. exactly "weaken security" | **high**: unknown bootloader, 2016 community port of unknown integrity, alleged trojan in that ROM family |
| Effect on the display goal | likely the only supported route; the compositor stays in charge, which is what an app wants | **unproven** for fb0; if it works, it is an unattended full-screen takeover of a phone UI | unproven for the display goal and irrelevant to it unless a ROM with better policy is the aim |
| Verdict | **recommended** | **not recommended for this goal** | **not recommended** |

## 8. Recommendation

**Stop/go: STOP on root restoration.** The evidence does not support it as a route to
the display goal, and the risk/benefit is poor: root is already installed, granting it
buys an *unmeasured* chance at fb0 while requiring a deliberate privilege decision, and
the supported alternative (an app) needs neither root nor a security change.

The legitimate conclusion of this research is the **negative** one: *insufficient
evidence that restoring/authorising root would deliver display access, therefore do not
proceed.* That is a completed task, not a reason to try it anyway.

**ONE recommendation:** pursue **route A** — a small Android application that uses the
supported surface APIs (and can host native code later), with the research question
being *"what is the smallest APK that draws and reads touch on this device?"* — and
drop the fbdev/LVGL-on-framebuffer idea for this phone.

**Precise decisions required from the owner:**

1. **May software be installed on this phone at all** (an APK signed and sideloaded via
   ADB)? Everything else follows from this. If the answer is no, the experimental
   display goal stops here.
2. **Is root wanted for any purpose other than the display?** If not, leave the
   SuperSU installation exactly as it is — it is inert for our purposes and needs no
   maintenance.
3. If root *is* wanted for the display experiment despite the unknown, that is a
   separate, explicitly authorised task with a stated acceptance of privilege widening;
   it must be measured, not assumed, and it must not weaken SELinux globally.

No device action was taken after the research, and none is proposed without these
decisions.

## 9. Publication

- Branch `task/005-root-research` pushed to `origin`; no merge; `main` untouched at
  `bc8bf65`; earlier task branches unchanged.
- Committed artefacts: `reports/TASK-005_root_research.md` only. **No binary, no dump,
  no string table** — the single host copy of `su` was deleted
  (`local/root-research/` is empty and gitignored).
- Report-bearing commit: see the completion message (a commit cannot cite its own hash).
- Sanitisation: device serial and hostname withheld; no account, app-data or user-file
  inspection; the package query was narrowed to one package name; the process listing
  was filtered to SuperSU daemon names; hashes of a stock system binary are reported,
  not its contents.
