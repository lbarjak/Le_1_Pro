# OBS-001 — Native colour test: owner optical confirmation

- Date: 2026-12-17 (Europe/Budapest)
- Recorder: ChatGPT (interactive supervisor; actor `chatgpt`), not chatgpt-api or Hermes
- Related: Le_1_Pro TASK-013 / Agent-Orchestrator TASK-031
- Machine evidence: Le_1_Pro commit `00f21b5bd2afd11448220553564d183610aa25f3` on `task/013-native-color-live`
- Hermes coordination report: Agent-Orchestrator commit `234b64ba1bd4ee202c285463572765c044f0e8c9` on `task/031-le1pro-native-color-live`
- APK: `hu.barjak.le1pro.colortest`, 25,074 bytes, SHA-256 `91ec21d06aab1a92454cecb4aaed7332cb76abea317145895916312a1ff7720d`.

## Owner observation

In the interactive ChatGPT conversation, in response to the native green display test, the owner directly reported (verbatim, Hungarian):

> megjelent, előtte a telepítést le kellett okéznom.

The green visual result appeared; the owner also manually confirmed the installation prompt. This is owner testimony, not a screenshot or a machine measurement. No assertion is made about complete physical-panel coverage or absence of navigation/status bars.

## Combined result

- Machine: PASS — single exact APK installation succeeded, single NativeActivity launch succeeded, foreground activity and awake display verified by Hermes; no application tag errors observed.
- Optical: PASS for visible green — confirmed by owner above.
- Rendering path: native C via Android NativeActivity and ANativeWindow lock/stride-aware RGBA fill/unlockAndPost, rather than direct fb0 writes.
- Root was not required or used by the app. No additional device operation was authorized or performed by this review.
- TASK-009 direct framebuffer memory readback succeeded but green was not seen; that scanout route remains unresolved. It is not necessary to resolve it to continue along the now optically proven Android-native surface route.
- The display baseline is 1440 × 2560; this is not a measurement of the actual colour application's content area.
- APK remains installed; owner may leave it with Back/Home. Sustained rendering, repeated colour changes, touch, animation, actual content area and HMI/MQTT are not yet tested by this trial.

## Suggested next experiment

Subject to a separate owner decision, extend the native C application with repeatable red/yellow/green transitions and touch input; verify visual and input behaviour separately before building an HMI. No new task dispatched by this record.

The original Hermes report intentionally retained its optical-pending status at publication. This additive record supplies subsequent owner evidence without rewriting Hermes history.
