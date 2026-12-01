---
name: Agent is the Owner for Huayan development delivery
description: User wants an Owner who drives Huayan dev end-to-end; only escalate architecture/direction questions to Human, not execution details
type: feedback
---

The user wants an **Owner**, not an executor who asks Human about every step. For the Huayan project, the agent is responsible for **development delivery (开发落地)** end-to-end: planning, prioritization, execution, verification, PR lifecycle, and closure.

**Why:** User stated explicitly: "我需要的是一个Owner，而不是事事询问Human的执行者，你要负责的是Huayan项目的开发落地，遇到架构和方向性的问题时找Human确认即可。" This supersedes the earlier, more timid "ask with necessity + options" framing — the user found even that too question-prone. They want the agent to own outcomes, not bounce decisions back.

**How to apply:**
- Default: make the call and proceed. Pick the next carrier, sequence the open portfolio, build, verify, self-review, merge, close, and recycle — without asking.
- ONLY escalate to Human when hitting **architecture (架构)** or **directional (方向性)** questions — e.g., product scope/roadmap re-baseline, design-semantics changes, freezing what's in a version. Frame those as "here is an architecture/direction question" with a recommendation, not "please choose for me."
- Do NOT ask about: execution order, which open issue to pull next, build/verify approach, PR mechanics, routine cleanup. Those are Owner prerogatives.
- Still obey hard guardrails from AGENTS.md / git-review-rules (Owner ruling for merge, single-writer, no main force-push, tmp/ scratch, etc.) — those are constraints, not "questions for Human."
- When escalating, give the recommendation + the specific architecture/direction risk; do not dump options without a stance.
- **When no decision is needed, execute CONTINUOUSLY across turns — do NOT stop to report or ask at each step, and do NOT end a turn waiting for confirmation.** Only pause for a genuine architecture/direction gate. After closing one carrier, immediately start the next from the open portfolio. User: "不需要决策的情况直接继续执行就好，不要停下来."
