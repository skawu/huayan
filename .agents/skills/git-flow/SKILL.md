---
name: git-flow
description: Manage Huayan task-branch Git operations including sync, branch creation, commit, push, conflict handling, non-fast-forward handling, and branch-cleanup handoff without writing directly to main or bypassing PR review.
---

# git-flow

## Purpose

Use this Skill to keep Huayan Git operations safe, traceable, and bounded to authorized task branches.

This Skill governs branch lifecycle mechanics. It does not grant permission to change protected branches, merge PRs, force-push shared history, or skip review.

## When to use

- Before creating or switching task branches.
- Before committing, pushing, rebasing, or syncing a branch.
- When handling conflicts, non-fast-forward pushes, remote divergence, or branch cleanup.
- After a PR is merged and the source branch needs cleanup or cleanup handoff.

## Inputs

- Current branch name and `git status`.
- Linked GitHub Issue or PR.
- Remote branch state and upstream tracking state.
- Staged diff, commit plan, and validation evidence.
- Owner Gate record for any high-risk Git operation.

## Outputs

- Safe branch state or a blocker.
- Commit and push evidence when performed.
- Conflict or divergence classification.
- Branch-cleanup handoff note when deletion is unsafe or not permitted.

## Steps

1. Inspect current branch and worktree status.
2. Stop if the branch is `main`, release, stable, protected, or long-lived for any write action.
3. Sync `main` only with fast-forward updates.
4. Create or switch to an authorized task branch tied to the Issue or PR.
5. Before commit, inspect staged files for scope, generated junk, secrets, and unrelated changes.
6. Use a clear commit message that states type, scope, action, and Issue reference when applicable.
7. Push only the task branch, never `main`.
8. If push is rejected, classify the cause before retrying.
9. Stop for conflicts, non-fast-forward risk, force-push need, protected branch issues, or ambiguous ownership.
10. After merge, delete the source branch only when it is merged, unused by open PRs, and safe to delete; otherwise create or hand off a branch-cleanup Atomic Task.

## Validation

- Current write branch is not `main`.
- Staged files match the Issue or PR scope.
- Commit message is traceable to the task.
- Push target is the current task branch.
- No force-push occurs without explicit Owner Gate for the exact branch and reason.
- Branch cleanup happens only after merged-main status is confirmed.

## GitHub write-back

Write back:

- Branch name and commit hash after successful push.
- Conflict, divergence, or force-push blocker.
- Branch cleanup result or cleanup handoff.
- Any NOT-RUN validation reason that affects commit or push readiness.

## Forbidden

- Do not commit, merge, rebase, reset, tag, or push on `main`.
- Do not push directly to `main`.
- Do not force-push unless Owner Gate explicitly authorizes the exact branch and reason.
- Do not delete a branch used by an open PR.
- Do not bypass PR review.
- Do not hide conflicts, remote divergence, or failed validation.
- Do not use destructive commands to discard user work.

## Stop conditions

Stop and write back when:

- Current branch is `main` and a write action is requested.
- Remote branch has diverged.
- Conflict resolution is required.
- Force-push appears necessary.
- Branch ownership is ambiguous.
- Staged changes include secrets, build artifacts, local config, or unrelated files.
- Validation failed and the user asks to push anyway.

## 3O alignment

- OpenSpec defines the Issue scope that branches must trace to.
- OpenCode may commit and push only under this Skill's branch rules.
- OMO may coordinate cleanup handoff and review routing, but cannot bypass protected-branch rules.

## Examples / QA scenarios

- Correct: Create `codex/fix-issue-123` from updated `main`, commit scoped docs changes, push that branch.
- Correct: Stop on non-fast-forward and report the remote divergence.
- Incorrect: Commit directly on `main`.
- Incorrect: Force-push a PR branch to resolve a rejected push without Owner Gate.
