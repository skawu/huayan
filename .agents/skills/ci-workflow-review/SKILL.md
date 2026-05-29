---
name: ci-workflow-review
description: Review Huayan CI/CD workflows for correctness, security, and regression risk before merge.
---

## Purpose

Huayan CI workflows touch repo permissions, secrets, runner environments, and release gates. A single misconfiguration can leak credentials, trigger unauthorized deploys, or break the build pipeline silently. This skill enforces a consistent security-and-correctness review checklist for every `.github/workflows/*.yml` change.

## When to use

- Creating or modifying `.github/workflows/*.yml`.
- Changing `.github/ISSUE_TEMPLATE/*` or `.github/dependabot.yml`.
- A PR diff contains workflow or CI-related changes.
- After a CI run fails unexpectedly and the workflow YAML needs audit.

## Inputs

- Path(s) to changed workflow YAML files.
- PR number and linked Issue number.
- Current CI run logs if investigating a failure.

## Outputs

- Review table with per-workflow rows: Permissions, Secrets, Runner, Trigger, Approval Gate.
- Concrete issues flagged by severity (block / warn / ok).
- GitHub write-back: review comment on the PR summarizing findings.

## Steps

1. List all changed workflow files from `git diff --name-only`.
2. For each workflow, check:
   - **Permissions**: Default is `contents: read`. Flag any `write` permissions without justification.
   - **Secrets**: `${{ secrets.GITHUB_TOKEN }}` is safe. Custom secrets (e.g. `WECOM_WEBHOOK`) require intent declared in PR body. Flag any `echo ${{ secrets.X }}` or log exposure.
   - **Runner**: `ubuntu-latest` is default-safe. `self-hosted` requires Owner Gate. `windows-latest` only for Windows-specific tests.
   - **Checkout**: `fetch-depth: 0` only when full history is essential (e.g. branch-cleanup). Default to shallow.
   - **Triggers**: `pull_request_target` is dangerous — flag immediately. Verify branch filters on `push:`.
3. Classify each issue: Block (merge-blocker), Warn (should fix before merge), Ok.
4. Determine Owner Gate: changes to release/deploy workflows or self-hosted runners require Owner Gate.
5. Write findings to the PR as a review comment. Keep chat reply short.

## QA Scenarios

### Scenario: Self-hosted runner introduced
- **Tool**: `git diff`, file read of `.github/workflows/*.yml`
- **Preconditions**: A PR changes `runs-on: ubuntu-latest` to `runs-on: self-hosted`.
- **Steps**: Read the workflow file; confirm no Owner Gate approval comment exists on the PR; check if runner label is documented.
- **Expected Result**: Review marks this as Block until Owner Gate approval is recorded.
- **Evidence**: Review comment on PR.

### Scenario: Workflow logs a secret
- **Tool**: `git diff`, grep for `${{ secrets.` in changed YAML
- **Preconditions**: A workflow step contains `echo ${{ secrets.DEPLOY_KEY }}`.
- **Steps**: Grep changed files for secret interpolation in `run:` blocks; trace whether output goes to logs.
- **Expected Result**: Review marks this as Block with explanation of exposure risk.
- **Evidence**: Review comment on PR + code suggestion to use masked output or environment variable.
