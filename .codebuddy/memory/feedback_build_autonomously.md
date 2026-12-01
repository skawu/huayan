---
name: Build/verify autonomously, don't ask first
description: When a build or test run is needed to verify a change, run it autonomously instead of asking the user for permission/direction
type: feedback
---

When verification (build/test) is the obvious next step to confirm a change, run it autonomously — do not stop to ask the user "what next" or seek approval to build.

**Why:** An earlier build appeared "canceled by user"; the user clarified: "我没有取消构建，应该是超时了，你应该自行构建，不需要问问" (it was a timeout, not a cancel — you should build it yourself, no need to ask). They expect the agent to drive verification itself. This follows an earlier pushback on over-asking ("你这个需要Human决策的必要性是什么？").

**How to apply:** After a code change with a clear validation path (e.g., Huayan `build.cmd dev`), run it directly and stream output so it stays observable per AGENTS.md §6 (continuous real output / heartbeat <3s; never redirect to a file with no stdout or the control-plane reads as stalled). Only surface a question when a genuine decision must be owned by the user (architecture/authority gate, destructive action, scope ambiguity). Build only via the project entry `build.cmd`: `dev` = configure + build + unit tests; `verify`/`release` add more stages. Note: `build.cmd test_bindingengine` is NOT a valid subcommand — use `build.cmd dev --scope desktop-core`.
