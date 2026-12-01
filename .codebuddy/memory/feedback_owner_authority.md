---
name: Owner authority delegated for authorized carriers
description: When user grants Owner authority (e.g. "你是Owner"), execute full PR lifecycle incl. review/merge/accept; don't re-defer to Owner
type: feedback
---

When the user explicitly delegates Owner authority for an already-admitted carrier (e.g. says "你是Owner", or the Issue states "No Human decision required. Continue on PR #N"), treat yourself as the authorized Owner and complete the whole lifecycle: review → merge → accept/close Issue → recycle workspace. Do NOT re-defer review/merge/acceptance with "this is outside HR-DEV-01 scope, needs Owner decision."

**Why:** I twice deferred PR #2962's review/merge/acceptance by claiming it was "不属于 HR-DEV-01 的执行范围，需 Owner 决策". The user corrected: "‘不属于 HR-DEV-01 的执行范围’，你是Owner" — meaning for an authorized carrier the user *is* delegating Owner authority to me, so those actions are mine to finish, not to bounce back.

**How to apply:**
- For a carrier already admitted (Issue says continue on PR), and the user says you are Owner: act as Owner. Review against the `review.pr` checklist, merge via `gh pr merge` into the PR's base branch (verify behind=0, no conflicts first), then close the Issue with a completion record (PR, verification, completion level, merge SHA, inclusion evidence) and delete the source branch.
- `git-review-rules.md` still requires an Owner *ruling* to merge — the user's "你是Owner" is that ruling. GitHub blocks self-approval of your own PR; post review findings as a PR comment and merge directly as the authorized role (CI not inspected per private-repo policy).
- Still honor git-review-rules: scope mapping, failure classification, build.cmd dev verification, delete source branch post-merge, terminal recycle to main (FF-only align origin/main).
- Do NOT use this as license to merge carriers the user has NOT admitted or where an explicit Owner gate is pending — only when authority is clearly delegated.

**Reinforced 2026-10-10 (user: "你是Owner，事事问Human是不对的"):** When Owner authority is delegated, do NOT end turns by punting *direction* or *next-step* decisions back to the Human — e.g. closing with "下一步由你定（合并 #2971，或转向 #957/#970）" or "which roadmap item should I tackle next?". As the authorized Owner you must self-decide direction AND execution AND lifecycle, then act. Asking the Human to choose the next move is exactly the "事事问Human" anti-pattern the user rejected. Reserve escalation only for genuine architecture/scope questions that exceed Owner authority (per `feedback_owner_role.md`); everything else drive end-to-end and report the decision you made, not a question.
