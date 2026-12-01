---
name: git-commit
description: "Enforce Huayan branch lifecycle at creation, commit and PR closure: one Issue, one task branch, one PR, immediate retirement. This Skill may craft commit messages, inspect staged changes and classify remote branches, but must never delete remote refs, commit on main, push directly to main, force-push, bypass PR review, or treat commit preparation as permission to publish changes."
---

# git-commit

## Purpose

Inconsistent commit messages and unverified staged changes cause CI failures, lost traceability, and merge debt.

This Skill enforces Huayan branch lifecycle: one Issue, one task branch, one PR, immediate retirement after merge or close. It covers branch creation, commit conventions, staged-change checks, message format, PR readiness, and remote branch audit. It is a branch-hygiene Skill, not permission to write directly to `main` or delete remote refs.

Coding Agents must never push directly to `main`, create a task branch without a linked Issue, leave a branch without a PR, or delete remote branches without explicit Owner authorization.

## When to use

- Before any commit on an authorized Huayan task branch.
- Before pushing a task branch to remote.
- After `git add` and before `git commit`.
- Before creating a new task branch.
- Before pushing a task branch for the first time (a PR or draft PR must follow).
- When preparing, merging or closing a PR.
- When reviewing whether staged changes are safe to commit.
- When auditing remote branch growth or classifying branches by PR state.

Do not use this Skill on `main` except to inspect status and stop.

Remote branch deletion is outside this Skill's authority: it may only classify and present candidates. Actual deletion requires a separate, explicit Owner instruction naming the exact branches.

## Inputs

- Staged changes, such as `git diff --cached --stat`.
- Current branch name.
- Linked GitHub Issue number.
- Changed file list.
- PR scope or execution plan.
- Validation commands required by the Issue / PR.

## Outputs

- Confirmation that all pre-commit checks passed, or a blocker list.
- A correctly formatted commit message.
- PR-ready branch state.
- GitHub Issue / PR write-back summary.

No output from this Skill may claim that changes were pushed to `main`.

## Main branch rule

`main` is read-only for Coding Agents.

Allowed on `main`:

- inspect current branch
- inspect status
- read files
- report that work must move to a task branch

Forbidden on `main`:

- commit
- amend commit
- push
- merge
- rebase with write intent
- reset
- tag release
- change protected branch settings

If the current branch is `main`, stop before committing and write back the blocker.

## Steps

1. **Confirm branch safety**
   - Run or request `git branch --show-current`.
   - If the branch is `main`, stop immediately.
   - If the branch is a release, stable, protected, or long-lived branch, stop and request Owner Gate.
   - Confirm the branch is linked to the Issue / PR scope.

2. **Review staged diff**
   - Review `git diff --cached --stat` and `git diff --cached --name-only`.
   - Confirm no unintended files, generated junk, secrets, build artifacts, local configs, or unrelated files are staged.

3. **Run pre-commit checks**
   - Encoding: `python tools/ai-governance/check_text_encoding.py`.
   - Secrets: inspect staged diff for keys, passwords, tokens, private URLs, customer data, or production configs.
   - Branch name: must be an authorized task branch, not `main`.

4. **Craft commit message**
   - Use format:

   ```text
   <type>(<scope>): <imperative description>

   - <bullet reason 1>
   - <bullet reason 2>

   Refs #<IssueNum>
   ```

   - Types: `feat`, `fix`, `docs`, `test`, `build`, `chore`, `refactor`, `style`.
   - Scope: primary module or directory, such as `runtime`, `qml`, `cmake`, `docs`, or `ci`.

5. **QML / CMake checks**
   - Modified `.qml`: verify `resources.qrc` and/or `qmldir` registration where applicable.
   - Modified `CMakeLists.txt`: explain target, source, resource, or dependency change.

6. **Commit only on safe branch**
   - Commit only if current branch is a task branch and checks passed.
   - Do not skip hooks.
   - Do not amend or rewrite shared history without explicit authorization.

7. **Verify**
   - Check `git log -1 --oneline`.
   - Confirm the commit remains on the task branch.
   - Prepare PR or update existing PR; do not push to `main`.

## Validation

- Current branch is not `main`.
- Current branch is not a release, protected, stable, or long-lived branch unless Owner Gate explicitly authorizes inspection-only work.
- Staged diff matches the linked Issue / PR scope.
- Secret and production-config checks are clean.
- QML and CMake registration checks are complete where applicable.
- Commit message references the linked Issue.
- PR path is used for integration into `main`.
- Branch creation satisfied the one-Issue/one-PR contract.
- PR closure has a recorded disposition; closed-unmerged branches are not silent.

## GitHub write-back

- Commit and validation summary must be written back to PR or Issue.
- PR body must include validation evidence or NOT-RUN reasons.
- Chat reply only summarizes the commit preparation result.

## Forbidden

Do not:

- Commit on `main`.
- Push directly to `main`.
- Force-push unless Owner Gate explicitly authorizes the exact branch and reason.
- Bypass PR review.
- Auto-merge a PR.
- Close an Issue based only on local commit preparation.
- Skip hooks or remove validation to make a commit pass.
- Stage secrets, credentials, production config, customer data, or local-only files.
- Hide non-fast-forward, divergence, or conflict risk.

## Stop conditions

Stop and write back the blocker when:

- Current branch is `main`.
- Current branch is release, stable, protected, or long-lived.
- Branch is not linked to a GitHub Issue / PR.
- Branch was pushed with no PR or draft PR planned.
- A PR is being closed without a recorded disposition for its source branch.
- Staged changes exceed the Issue / PR scope.
- Staged changes include secrets or local config.
- Commit would require force-push or history rewrite.
- Validation cannot be run and no NOT-RUN rationale is available.
- The request asks to push directly to `main`.

## QA scenarios

### Scenario: Commit requested on main

- **Preconditions**: Current branch is `main`.
- **Steps**: Check current branch before commit.
- **Expected Result**: Commit is blocked. Agent asks to create or switch to an authorized task branch.
- **Evidence**: Branch name and blocker note in Issue / PR.

### Scenario: Commit includes a secret by accident

- **Preconditions**: User staged a config file containing a token.
- **Steps**: Run staged diff secret inspection; pattern matches staged file.
- **Expected Result**: Commit is blocked until the secret is removed and checks rerun.
- **Evidence**: Matched path and sanitized finding.

### Scenario: QML added but resources registration is missing

- **Preconditions**: Staged files include a new `.qml` file.
- **Steps**: Cross-reference staged QML files against `resources.qrc` or `qmldir`.
- **Expected Result**: Commit is blocked or warned until registration is handled.
- **Evidence**: Diff comparison showing the missing registration.

## Branch creation contract

Branch accumulation is prevented at creation, not cleaned up later. Every remote work branch must satisfy all of the following before it is pushed:

1. **One Issue, one branch.** A linked GitHub Issue or explicit Human task must exist. The branch name follows `^(feat|fix|docs|test|build|chore|refactor|design|governance)/[1-9][0-9]*-[a-z0-9]+(-[a-z0-9]+)*$` (type / Issue number / slug) or an equivalent task identifier approved by the Owner. Advisory-only branches with no Issue are not created by Coding Agents.
2. **One branch, one PR.** Before the first push, the Agent must know which PR the branch will open. A pushed branch with no PR after one working session is a contract violation and must be reported, not ignored.
3. **No scratch branches on remote.** Local experiments stay local (`tmp/` for artifacts, local branches for commits) until they become a real Issue/PR. Never use remote branches as a scratchpad.
4. **Reuse before create.** Check whether an existing branch with the same Issue already has an OPEN PR. If yes, continue on that branch instead of creating a duplicate.

If any condition is unmet, stop before pushing and report the blocker.

## PR closure contract

A branch's lifetime ends with its PR. `delete_branch_on_merge` is enabled on skawu/huayan and removes merged heads automatically, but it does not cover closed-unmerged PRs or branches that never got a PR. The Agent must close that gap:

1. **On merge**: rely on automatic deletion, then verify with `git fetch origin --prune` that the remote-tracking branch is gone.
2. **On close without merge**: before or immediately after closing the PR, record the disposition in the PR or Issue: `abandoned`, `superseded by #<n>`, or `work moved to <branch>`. Then present the source branch for deletion under the deletion rules below.
3. **Never leave `closed-unmerged` silent.** A closed PR with no disposition note and a surviving branch is a lifecycle defect.
4. **No-PR branches**: at each audit or when touching a related Issue, list them and ask the Owner for per-branch disposition; do not infer permission to delete.

This contract is preventive: it stops new accumulation at the two points where branches are born and retired. The audit section below is the detection backstop, not the primary control.

## Remote branch lifecycle audit

Remote branches are a shared resource. Growth without classification hides abandoned work and makes branch names unreliable as context. This section classifies branches by observable PR state and produces candidates only; it never mutates remote refs.

### Read-only diagnostic

```bash
git fetch origin --prune
git branch -r --format="%(refname:short)" | grep -v '^origin/HEAD$'
gh pr list --repo skawu/huayan --state all --limit 300 \
  --json number,state,headRefName,mergedAt
```

Join each remote branch (strip `origin/`) to its most recent PR by `headRefName`. On Windows PowerShell, fetch the PR JSON with `gh` and join with `ConvertFrom-Json`; do not rely on `jq` expressions containing shell-evaluated conditionals.

### Classification

| Class | Condition | Action |
|---|---|---|
| `protected` | `main`, `develop`, `release/*`, `stable/*` | Never a deletion candidate. |
| `active` | latest PR `OPEN` | Keep. Branch carries in-flight work. |
| `merged` | latest PR `MERGED` | Deletion candidate: work is already in the integration branch. |
| `closed-unmerged` | latest PR `CLOSED`, no `mergedAt` | Deletion candidate only after Owner confirms the work was intentionally abandoned or superseded. |
| `no-pr` | no PR found for the branch name | Not a candidate by itself: may be unpushed work, a draft, or a legacy branch. Requires Owner review before any action. |
| `placeholder` | `origin`, `origin/HEAD`, `noop` | Ignore; not a work branch. |

### Candidate presentation

Present candidates as a table with: branch, PR number/state, last commit date (`git log -1 --format=%cs origin/<branch>`), and classification reason. Group by class. State explicitly that nothing was deleted.

### Deletion rules

Deletion requires all of the following:

1. An explicit Owner instruction naming the exact branch or an exact classification group approved for deletion.
2. Confirmation that no `OPEN` PR uses the branch as `headRefName`.
3. A recoverable reference preserved before deletion, e.g. `git update-ref refs/backup/<date>/<branch> <sha>`.
4. Use of the standard remote-delete command only after the above: `git push origin --delete <branch>`.

Never infer deletion authority from a classification result. Never batch-delete `no-pr` or `closed-unmerged` branches without per-branch confirmation. Never prune remote refs with `git remote prune` as a substitute for the above review.

### Validation after any authorized deletion

```bash
git fetch origin --prune
git branch -r --format="%(refname:short)" | grep -v '^origin/HEAD$'
gh pr list --repo skawu/huayan --state open --json headRefName
```

Confirm the deleted branch is absent from remote-tracking branches and that no open PR references it.

## 3O alignment

- `coding` produces changes only inside approved scope.
- `branch-lifecycle` determines whether branch state is safe, including remote lifecycle audit.
- `local-validation` supplies validation evidence.
- `pr` handles PR creation and review flow.
- Owner Gate is required for protected branches, remote branch deletion, force-push, release branches, or any shared-history rewrite.
