# Huayan Acceptance Standard

This file defines the general acceptance standard for AI-assisted Huayan work.

Task-specific acceptance criteria in Issues always take priority. This file provides the baseline standard when a task is incomplete, vague or cross-cutting.

## 1. Universal acceptance standard

Every AI-delivered task must satisfy:

- The task scope is traceable to a GitHub Issue, PR or explicit owner instruction.
- Required context files were read or missing context was reported.
- Deliverables were written to GitHub, not only to ChatGPT chat.
- The work avoids unrelated scope expansion.
- The output is reviewable by the project owner or maintainer.
- Risks, assumptions and validation gaps are disclosed.
- The result does not silently contradict accepted decisions in `DECISION_LOG.md`.

## 2. Documentation acceptance standard

Documentation work is acceptable only if:

- It has a clear purpose and target reader.
- It does not duplicate large blocks of existing context unnecessarily.
- It provides actionable guidance, not only high-level slogans.
- It is placed under an appropriate `docs/` location.
- It references or aligns with existing project decisions.
- It can be used by future AI tasks as context.

## 3. Product planning acceptance standard

Product planning output is acceptable only if it includes:

- Target users or scenarios.
- Problem background.
- Product goal.
- Functional scope.
- Explicit non-scope.
- Version or phase suggestion.
- Acceptance criteria.
- Risks and dependencies.
- Development or design handoff value.

## 4. UI/UX design acceptance standard

UI/UX output is acceptable only if it includes:

- Screen-level or state-level design thinking.
- Empty states.
- Normal states.
- Error or validation states where relevant.
- Interaction flow.
- Developer handoff details.
- Modern industrial HMI/SCADA visual direction.
- Clear distinction between concept, requirement and implementation detail.

UI/UX output is not acceptable if it is only a text-heavy concept description.

## 5. Development acceptance standard

Code or engineering changes are acceptable only if:

- The change is minimal and focused.
- The PR links the source Issue.
- The PR describes files changed and why.
- Build/test/validation evidence is provided.
- Known risks are documented.
- Runtime startup, QML resources, packaging or install layout are considered when relevant.
- No unrelated refactoring is mixed into the task.

## 6. Runtime/build acceptance standard

Runtime or build-related changes must consider:

- Designer startup.
- Runtime startup with project input.
- Runtime startup without parameters where relevant.
- QML resource completeness.
- Install/package structure.
- CI or script validation when available.
- Regression impact on previous P0 startup fixes.

## 7. Review acceptance standard

A review is acceptable only if it states:

- Pass / fail / conditional pass.
- Scope reviewed.
- Evidence reviewed.
- Unmet criteria, if any.
- Required next action.

## 8. Chat response acceptance standard

For AI engineering tasks, ChatGPT chat should only include:

- Status.
- GitHub location.
- One or two sentence summary.
- Next action.

Long-form deliverables should be written to GitHub unless the project owner explicitly requests chat output.

## 9. Rejection conditions

A task should be rejected or sent back for rework when:

- It only exists in chat and not in GitHub.
- It ignores required context references.
- It changes project direction without decision update.
- It lacks validation evidence.
- It is too broad to review.
- It mixes unrelated scopes.
- UI/UX output is low-fidelity, old-fashioned or not productized.
- Code changes are not traceable to a task.
