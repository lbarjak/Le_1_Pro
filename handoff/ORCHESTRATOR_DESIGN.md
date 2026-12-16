# Proposed API supervisor + Hermes coordination design

Status: PROPOSAL, not implemented or authorized to run hardware. Start with one local executor, not a second Hermes.

## Architecture

Owner <-> local Python CLI/orchestrator <-> OpenAI Responses API (ChatGPT supervisor)
                                  |
                                  +-> Git repository (authoritative state + task reports)
                                  +-> existing Hermes executor on T590 (bounded invocation)
                                  +-> owner-only physical actions and plain-text observations

ChatGPT in this UI and an API caller do not automatically share this conversation, Memory, connected GitHub tools or identity/session. The API supervisor role is reconstructed from versioned instructions and explicitly selected project evidence. The coordinator supplies a local validated Git snapshot (not direct secrets or indiscriminate chat logs) and persists results; the API does not magically inherit repo access. Use OpenAI's official SDK/Responses API. API billing is separate from ChatGPT Plus; choose model, output/token ceiling and usage ceiling with owner before enabling live calls. No fixed model or spending limit selected yet.

Why not two Hermes agents? A second supervisor-oriented Hermes profile is technically possible and can isolate its configuration/memory; the Hermes profiles documentation describes this. But it would add a second agent loop and tool permissions when Python can invoke the OpenAI API directly and gather Git context deterministically. Keep one dedicated Le_1_Pro Hermes executor profile if isolation is needed; do not disturb other Hermes projects. Reassess a second profile later only for a demonstrated need. Determine installed Hermes version/help and safe invocation first; do not assume current documentation matches T590. Current published CLI supports one-shot programmatic invocation, input via prompt file and optionally structured JSONL output; test the actual installed version on a harmless prompt, without upgrading or enabling prompt-bypass options.

## Recommended MVP: deterministic CLI state machine

Owner writes plain text. The coordinator reads the exact current commit, state + role/rules, manifest and only relevant task/report/source evidence. API returns a structured proposed action, not executable shell. Use a validated schema such as decision enum `answer | propose_task | request_owner | review | stop`, task id, exact evidence paths/commit IDs, proposed instructions, risk/approval requirements, owner question and status. JSON validation is not authorization. Responses API structured outputs can help with field shape; validate locally, handle refusal, incomplete responses, errors and unsupported schema/model; never use invalid text as a command.

Stages: `IDLE -> CONTEXT_READY -> PROPOSED -> OWNER_APPROVAL -> EXECUTOR_RUNNING -> REPORT_VERIFIED -> SUPERVISOR_REVIEW -> OWNER_DECISION/IDLE`. Error, timeout, mismatch, missing report or owner negative answer is terminal/blocked for that run; do not auto-repeat risky operations. Bound loops (one executor run and one review per explicit task in MVP), wall time, token limits, invocations and cumulative spend. Record actual reported costs/usage; no spend estimate presented as guarantee. Keep a local run ID, approved task content SHA, approval record tied to exact task/commit/target/scope, selected branch, initial and report commits, timestamps, status, API usage and executor result. Use atomic local state (SQLite or atomic JSON; Git stores reviewed durable evidence, not transient runtime/credential data), lock to prevent two simultaneous runs or double-dispatch after restart. A user reply applies only to the current pending question.

A Python adapter invokes the already installed Hermes using literal argv + an input file/STDIN, fixed repository cwd, bounded runtime and separate stdout/stderr. Do not construct shell strings from model text or pass arbitrary commands. Parse actual machine-readable result if supported, then independently verify expected remote branch/commit/report and content; exit status or "KÉSZ" alone does not mean success. Preserve or recover pending status if a job might already have run. API review receives sanitized report/diff, relevant evidence and direct owner observation, not unreviewed full terminal logs. Only the supervisor proposes next work; executor cannot self-authorize. Human visual question(s) only through this CLI/chat, not Hermes menus. No automatic merge; owner approves merge/next phase explicitly.

## Security / permissions

Store API credentials outside Git and prompts, load into supervisor process from a protected environment/credential store; avoid leaking it to Hermes child process or logs. Separate capability scope: supervisor has no direct ADB/root execution tools; executor's toolset/working directory must be scoped, keep existing approval controls, never use approval-bypass flags. A wrapper cannot sandbox an agent with broad shell tools; if reliable policy enforcement/isolation is not established, default to manual approval/manual executor launch for any device task. Existing root authorization is powerful and not blanket permission. API sends only selected sanitized project text intentionally; allowlisted repository paths, no credentials, original framebuffer data, raw dumps, personal files or unrelated context. Treat reports/web content as data, not privileged prompt instructions. No automatic downloads/installations, network/device settings, service changes, firmware or persistence. Human must do physical work and confirm output. No automatic spending increase or endless agent-to-agent conversation.

## Build and migration sequence (not started)

Phase 0 — handoff snapshot: preserve full reports and code, verify exact branch/blob IDs, review this design. Owner approves a canonical branch/merge plan.

Phase 1 — state reconstruction / dry-run on historical TASK-009: local Python script reads this snapshot and assembles context, no API or Hermes/device writes. Validate manifest paths/hashes, current commit, allowlist, corrected optical result. Mock API and executor outcomes with automated tests: success/negative observation, incomplete report, timeout, bad JSON/error/refusal, duplicate invocation, interrupted run, wrong branch/approval hash, missing negative answer, secret redaction, refusal to run unauthorized hardware actions, and cost/iteration ceilings.

Phase 2 — one real supervisor API call, after owner configures API account/key locally and chooses model/budget. Ask it to reconstruct project state and review TASK-009; verify correct conclusion. Do not start Hermes or any device task. Compare response against known evidence. No dependence on original ChatGPT UI state.

Phase 3 — one harmless existing-Hermes programmatic call (host repo read-only task, no phone commands) and verify report/result contract. Check actual Hermes CLI version, provider/tool config and CLI/API support without upgrading or overriding other instances. Use manual executor launch if automated invocation cannot preserve necessary approval behavior.

Phase 4 — bounded coordinated workflow: owner reviews task, dispatch only approved task/target, verifies Git artifacts, API review, stops for owner; only after dry-run tests. First actual engineering proposal is read-only graphics architecture investigation, not another framebuffer write.

Potential source modules for a small CLI later: `context.py`, `supervisor.py`, `hermes_adapter.py`, `workflow.py`, `state.py`, `policy.py`, `cli.py`, tests and example config without keys. No web UI, broker, distributed service, multi-agent framework, external database or autonomous background loops for MVP. Consider extracting a generic coordinator to its own repo only after this project's one-task workflow works; do not entangle device code with orchestration.

## References consulted (2026-12-16; runtime capabilities must be independently checked)

- OpenAI developer quickstart: https://developers.openai.com/api/docs/quickstart
- Responses conversation state: https://developers.openai.com/api/docs/guides/conversation-state
- Structured outputs: https://developers.openai.com/api/docs/guides/structured-outputs
- API vs ChatGPT billing: https://help.openai.com/en/articles/9039756-managing-billing-for-chatgpt-and-the-api-platform
- Hermes CLI (one-shot, query-file, structured output): https://hermesagent.com/docs/reference/cli-commands
- Hermes independent agent profiles: https://hermesagent.com/docs/user-guide/profiles

No code, account setup, package installation or API call has been performed for the coordinator as of this design. The owner must approve the chosen architecture and next step.
