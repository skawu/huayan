# Huayan AI Workflow

## 1. Purpose

This document defines how AI assistants should participate in Huayan engineering work.

The goal is to move long-form project work out of ChatGPT conversation history and into GitHub. GitHub is the task pool, context library, delivery area and audit trail.

## 2. Operating model

```text
Project owner -> creates/plans/audits/accepts tasks
GitHub Issue -> task input and context reference
AI assistant -> reads task, executes, writes back to GitHub
Pull Request -> code/document/design delivery unit
GitHub comments -> execution notes and acceptance evidence
ChatGPT chat -> lightweight command console only
```

## 3. Golden rules

1. GitHub is the only durable fact source.
2. ChatGPT conversation history is not a reliable project memory.
3. AI must not execute without a task or an explicit GitHub target.
4. AI must read the Issue and referenced context files before execution.
5. AI must write durable results back to GitHub.
6. AI must keep chat replies short and status-oriented.
7. AI must not directly push to `main` unless explicitly authorized.
8. AI must not silently change product direction, acceptance standards or confirmed decisions.

## 4. Standard task lifecycle

### 4.1 Task creation

The project owner or product manager creates a GitHub Issue using one of the templates:

- Product task
- Design task
- Development task

Each Issue should include:

- Goal.
- Target version.
- Scope.
- Non-scope.
- Required context references.
- Delivery location.
- Acceptance criteria.
- Priority.

### 4.2 Task readiness

A task can be executed by AI only when it has:

- A clear title.
- A clear expected outcome.
- `context_refs` or equivalent context links.
- Acceptance criteria.
- Label `ai-ready`.

If the task lacks these, AI should comment with what is missing and add or request `ai-blocked`.

### 4.3 Task pickup

When AI starts a task, it should:

1. Read the Issue body.
2. Read Issue comments if relevant.
3. Read every file listed in `context_refs`.
4. Check `docs/archive/ai-governance/DECISION_LOG.md`.
5. Check `docs/archive/ai-governance/ACCEPTANCE_STANDARD.md`.
6. Move status from `ai-ready` to `ai-running` when label operations are available.
7. Add a short Issue comment: task accepted, scope understood, expected delivery type.

### 4.4 Execution

AI should execute only the requested scope.

For documentation or product/design work:

- Write or update repository Markdown files.
- Add a concise Issue comment summarizing the output and linking the files.

For code work:

- Create a feature/fix branch.
- Commit minimal focused changes.
- Open a PR linked to the Issue.
- Include validation evidence in the PR body.

For review/audit work:

- Add a review comment or Issue comment with pass/fail result.
- Explicitly list unmet acceptance criteria.

### 4.5 Delivery

AI delivery must be written to one or more durable GitHub locations:

- Issue comment.
- PR description.
- PR review.
- Repository file under `docs/`.
- Code commit.

ChatGPT must not be the only place where the result exists.

### 4.6 Review and acceptance

After delivery, AI should mark or request state:

- `needs-review` when project owner review is needed.
- `needs-acceptance` when functional acceptance is needed.
- `accepted` only after explicit acceptance.
- `rejected` when the owner rejects the output.

## 5. Label state machine

Recommended labels:

```text
ai-ready          Ready for AI execution
ai-running        AI is executing
ai-blocked        AI is blocked
needs-review      Requires owner or maintainer review
needs-acceptance  Requires acceptance validation
accepted          Accepted by owner or maintainer
rejected          Rejected and needs rework
```

Area labels:

```text
area-product
area-design
area-uiux
area-runtime
area-designer
area-docs
area-build
area-iec61499
```

Priority labels:

```text
priority-p0
priority-p1
priority-p2
```

## 6. Required AI response format in ChatGPT

When executing GitHub-based tasks, chat responses should use this concise format:

```text
Status: done | running | blocked | needs-review
GitHub location: Issue #x / PR #y / docs/...
Summary: one or two sentences only
Next action: owner review / acceptance / none
```

Do not paste long documents, full plans, long code review reports or full design specifications into chat unless explicitly requested.

## 7. Required Issue execution comment format

When AI writes back to an Issue, use:

```markdown
## AI Execution Summary

### Status
Done / Blocked / Needs review

### Scope handled
- ...

### Deliverables
- ...

### Validation / Evidence
- ...

### Risks / Notes
- ...

### Requested next action
- Owner review / acceptance / decision required
```

## 8. PR requirements

Every AI-generated PR should include:

- Linked Issue.
- Scope summary.
- Files changed.
- Validation performed.
- Risks.
- Rollback notes if relevant.
- Confirmation that no direct main push was used.

## 9. Blocking conditions

AI must mark or report a task as blocked when:

- Context references are missing.
- Acceptance criteria are absent.
- The task conflicts with confirmed decisions.
- The requested action would require direct main push without authorization.
- The task requires unavailable secrets, credentials or external resources.
- The requested scope is too broad to be safely completed in one PR.

## 10. Anti-patterns

Do not:

- Use ChatGPT chat as the only output location.
- Re-ask already answered background questions.
- Produce text-heavy UI/UX output without screen/state-level design thinking.
- Mix product planning, design and implementation in one uncontrolled task.
- Close Issues without evidence.
- Rewrite historical decisions silently.
- Create large unreviewable PRs.
