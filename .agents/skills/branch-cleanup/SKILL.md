---
name: branch-cleanup
description: Delete a merged PR source branch after verifying merged-main status, open PR usage, and GitHub write-back requirements for Huayan atomic branch-cleanup tasks.
---

## Purpose

Provide a minimal, reusable procedure for Huayan branch-cleanup atomic tasks.

## When to use

- The current GitHub Issue is explicitly a branch-cleanup task.
- A PR has already been merged into `main`.
- The remaining work is to verify and delete the remote source branch.

## Inputs

- GitHub Issue number for the cleanup task.
- Source Issue number.
- Source PR number.
- Source branch name.

## Outputs

- Confirmed PR merge state: `mergedAt` timestamp and `mergeCommit` SHA via `gh pr view <pr> --json state,mergedAt,mergeCommit`.
- Source branch not-in-use confirmation: no open PR references the source branch (`gh pr list --state open --head <branch>`).
- Remote branch deletion confirmation: branch `<name>` deleted from `origin` with success exit code.
- Re-verified branch absence: `git ls-remote --heads origin <branch>` returns empty; `gh api repos/<owner>/<repo>/branches/<branch>` returns 404.
- GitHub Issue result comment: posted with evidence commands and output links.
- Branch deletion evidence path: `gh api repos/<owner>/<repo>/branches/<branch>` → HTTP 404.

## QA scenario

- **Scenario**: Source branch appears deleted locally but still exists on remote. Worker verifies via `git ls-remote --heads origin <branch>` and `gh api`, detects the mismatch, re-issues remote deletion, then re-verifies absence before marking completed.

## Steps

1. Read the cleanup Issue and use it as the only task source.
2. Confirm the source PR is `MERGED` into `main`.
3. Confirm the source branch is not used by any open PR.
4. Confirm the remote source branch still exists.
5. Delete the remote source branch.
6. Re-check branch absence with both Git and GitHub API or equivalent GitHub CLI output.
7. Write detailed result back to the cleanup Issue.

## Validation

- `gh pr view <pr> --json state,mergedAt,mergeCommit,headRefName,baseRefName`
- `gh pr list --state open --head <branch>`
- `git ls-remote --heads origin <branch>`
- `gh api repos/<owner>/<repo>/branches/<branch>`

## GitHub write-back

- Write `claimed` to the cleanup Issue before execution.
- Write `result` to the cleanup Issue after deletion and verification.
- Chat reply stays in three lines only.

## Forbidden

- Do not modify code or docs.
- Do not create a PR.
- Do not create an extra worktree for cleanup; branch-cleanup only deletes already-merged source branches (PRIMARY_MODE reuses the current checkout).
- Do not close unrelated Issues.
- Do not delete a branch before checking merged-main and open PR usage.

## Blocked conditions

- Source PR is not merged into `main`.
- Source branch is still used by an open PR.
- Branch deletion fails and the cause cannot be resolved safely.
- The cleanup Issue conflicts with current GitHub facts.
