---
name: Verify → wrap-up → continue cadence
description: User's preferred end-of-batch workflow — build-verify, wrap the PR, then proceed to the next slice without stopping
type: feedback
---

When finishing a batch of work, the user's expected sequence is: **验证后收尾再继续** — (1) verify (run the build / confirm green), (2) wrap up (mark the PR ready / update its body with accurate scope), (3) then continue to the next slice. Do not stop and ask "what next?".

**Why:** Stated explicitly on 2026-10-20 after a long asset-package + dashboard session. It complements the existing "Agent is the Owner / drive end-to-end" and "Ask Human only with necessity + options" memories: the agent should keep momentum and close out work cleanly, not ping-pong for direction on every slice.

**How to apply:** After completing a slice, run the build to confirm BUILD_RC=0 (and any integrity checks available), mark the in-flight PR ready + refresh its description, then pick and start the next logical slice on your own. Surface a fork only when it is a genuine architecture/direction question with options — not a routine "continue" decision.
