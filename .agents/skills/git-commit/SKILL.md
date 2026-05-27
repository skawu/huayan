# git-commit

## When to use

Before any commit, after staged changes are ready.

## Pre-commit checks

Run these before committing:

```bash
# 1. Staged diff review
git diff --cached --stat

# 2. Encoding check (if Python available)
python tools/ai-governance/check_text_encoding.py

# 3. No secrets in staged files
git diff --cached -S"api_key" --diff-filter=AM
git diff --cached -S"password" --diff-filter=AM
git diff --cached -S"token" --diff-filter=AM
git diff --cached -S"secret" --diff-filter=AM

# 4. Check for credentials patterns
git diff --cached --diff-filter=AM -G"(AKIA|-----BEGIN.*KEY-----)" -- .
```

## Branch naming

Use unified prefix (see `.agents/rules/git-review-rules.md`):

| Type | Prefix |
|------|--------|
| Feature | `feature/` |
| Fix | `fix/` |
| Docs | `docs/` |
| Test | `test/` |
| Build | `build/` |
| Chore | `chore/` |

Format: `<prefix>/<kebab-desc>-<IssueNum>`

## Commit message format

```
<type>(<scope>): <imperative description>

- <bullet reason 1>
- <bullet reason 2>

Refs #<IssueNum>
```

### Type

| Type | When |
|------|------|
| `feat` | new feature |
| `fix` | bug fix |
| `docs` | documentation only |
| `test` | test addition/fix |
| `build` | CMake, CI, tooling |
| `chore` | maintenance, cleanup, governance |
| `refactor` | code change with no behavior change |
| `style` | formatting, whitespace |

## QML / CMake specific

- Modified `.qml`? Check `resources.qrc` includes new file.
- Modified `CMakeLists.txt`? Explain target / source / resource change in commit body.

## Completion

Commit + push → create PR following `pr-narrator` skill.
