# ci-workflow-review

## When to use

When creating or modifying `.github/workflows/*.yml` or `.github/ISSUE_TEMPLATE/*`.

## Review checklist

### Permissions

- `contents: write` — only when workflow must push to the repo.
- `contents: read` — minimum for checkout and read-only operations.
- `pull-requests: write` — only when creating/updating PR comments or labels.
- `issues: write` — only when creating/closing issues.
- `actions: write` — only when managing workflow runs.

Default: prefer `contents: read` and `pull-requests: read`.

### Secrets

- `${{ secrets.GITHUB_TOKEN }}` — scoped, safe for in-repo operations.
- Custom secrets (e.g. `WECOM_WEBHOOK`, `OWNER_TOKEN`) — declare intent in PR body.
- Never log or echo secrets:
  ```yaml
  run: echo "secret=${{ secrets.MY_SECRET }}"   # ❌ FORBIDDEN
  ```

### Runner

- `runs-on: ubuntu-latest` — default, ok.
- `runs-on: self-hosted` — requires Owner Gate.
- `runs-on: windows-latest` — only for Windows-specific tests.

### Checkout depth

- `fetch-depth: 0` — full history, only when needed (e.g., branch-cleanup).
- `fetch-depth: 1` — default shallow clone, prefer this.
- Omit `fetch-depth` — defaults to 1.

### Trigger safety

- `pull_request_target` — 🚨 DANGEROUS. Runs in the context of the base branch. Only use with explicit `ref` checkout.
- `pull_request` — safe, uses merge commit context.
- `push:` — check which branches.

### Approval gate

- CI workflow changes requiring elevated permissions → Owner Gate.
- CI workflow changes affecting release, deployment, or external resources → Owner Gate.
- Routine CI maintenance (path filter, step name, cache key) → no gate needed.

## Output

```markdown
## CI Workflow Review

| Workflow | Permissions | Secrets | Runner | Issues |
|----------|-------------|---------|--------|--------|
| `.github/workflows/xxx.yml` | ... | ... | ... | ... |
```
