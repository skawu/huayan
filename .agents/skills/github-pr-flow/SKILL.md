---
name: github-pr-flow
description: Create and maintain Huayan GitHub PRs, PR bodies, Issue links, validation evidence, review status, and write-back records without auto-merging PRs or auto-closing Issues.
---

# github-pr-flow

## Purpose

Use this Skill to deliver Huayan changes through a traceable GitHub PR.

This Skill manages PR creation, PR body maintenance, Issue linkage, evidence write-back, and review readiness. It does not merge PRs, close Issues, or replace validation.

## When to use

- After scoped changes are committed and pushed to a task branch.
- When creating a new PR for an Issue.
- When updating PR body fields after validation or CI results.
- When writing validation evidence, blockers, or review status back to GitHub.

## Inputs

- Linked GitHub Issue number.
- Task branch name and commit hash.
- Change summary and non-scope summary.
- Validation commands, results, and NOT-RUN reasons.
- Owner Gate status if applicable.
- CI or Actions status classification.

## Outputs

- Open PR linked to the Issue.
- PR body with required Huayan governance fields.
- Issue or PR comments containing validation evidence and blockers.
- Review-ready or blocked status classification.

## Steps

1. Confirm the branch is pushed and not `main`.
2. Confirm the PR has a linked Issue.
3. Create or update the PR with a clear title.
4. Fill required PR body sections:
   - `关联 Issue`
   - `变更范围`
   - `不做范围`
   - `DoD Gate`
   - `Owner Review Gate`
   - `验证命令`
   - `验证结果`
5. Record validation evidence and NOT-RUN reasons honestly.
6. Record Owner Gate status and risk notes where applicable.
7. Classify CI or Actions failures as code failure, environment failure, quota or permission failure, or baseline failure.
8. Write back results to the Issue and PR.
9. Request review or mark the PR blocked based on the evidence.
10. Leave merge, close, and branch deletion to the approved review and merge flow.

## Validation

- PR is open against `main` from a task branch.
- PR body includes all required governance fields.
- PR references the Issue without prematurely closing it unless the project convention explicitly requires it.
- Validation evidence is present and matches actual command results.
- CI failures are classified without hiding code failures.
- A PR is not marked ready for review when required validation is missing.

## GitHub write-back

Write back:

- PR URL to the Issue.
- Validation command list and results.
- CI classification.
- Owner Gate status.
- Blockers and next action.
- Post-merge source-branch cleanup expectation.

## Forbidden

- Do not auto-merge PRs.
- Do not auto-close Issues.
- Do not create PRs without an Issue link.
- Do not claim ready-for-review when required validation is missing or failed without classification.
- Do not rewrite PR evidence to hide failures.
- Do not bypass required reviewers or Owner Gate.

## Stop conditions

Stop and write back when:

- No linked Issue exists.
- Branch is not pushed.
- PR body cannot be completed truthfully.
- Validation evidence is missing.
- Owner Gate is required but unresolved.
- CI indicates a code failure that has not been addressed or classified.

## 3O alignment

- OpenSpec provides the Issue and acceptance criteria.
- OpenCode provides the branch, commit, and validation output.
- OMO may coordinate review and blocked-state routing, but cannot merge, close, or approve Owner Gate.

## Examples / QA scenarios

- Correct: Create a PR with Issue link, scope, non-scope, validation commands, results, and CI classification.
- Correct: Update PR body after a failed CI run is classified as dependency baseline failure.
- Incorrect: Merge the PR after local validation passes.
- Incorrect: Close the Issue when the PR is merely opened.
