---
name: git-commit
description: Craft consistent git commits following Huayan project conventions — format, pre-commit checks, branch naming, and PR readiness.
---

## Purpose

Inconsistent commit messages and unverified staged changes cause CI failures, lost traceability, and merge debt. This skill enforces Huayan's commit conventions — pre-commit checks, branch naming, message format, and QML/CMake-specific rules — so every commit is uniform and audit-ready.

## When to use

- Before any commit on a Huayan branch.
- Before pushing staged changes to remote.
- After `git add` and before `git commit`.
- When preparing a PR from multiple commits.

## Inputs

- Staged changes (`git diff --cached --stat`).
- Current branch name.
- Linked Issue number.
- Changed file list.

## Outputs

- Confirmation that all pre-commit checks passed (or list of blockers).
- A correctly formatted commit message.
- Push-ready branch state.

## Steps

1. **Review staged diff**: `git diff --cached --stat` and `git diff --cached --name-only`. Confirm no unintended files are staged.
2. **Run pre-commit checks**:
   - Encoding: `python tools/ai-governance/check_text_encoding.py`
   - Secrets: `git diff --cached --diff-filter=AM -G"(AKIA|-----BEGIN.*KEY-----|api_key|password|token|secret)" -- .`
   - Branch name: must follow `<type>/<kebab-desc>-<IssueNum>` (e.g. `fix/binding-crash-123`). Types: `feature/`, `fix/`, `docs/`, `test/`, `build/`, `chore/`.
3. **Craft commit message** using format:
   ```
   <type>(<scope>): <imperative description>
   
   - <bullet reason 1>
   - <bullet reason 2>
   
   Refs #<IssueNum>
   ```
   Types: `feat`, `fix`, `docs`, `test`, `build`, `chore`, `refactor`, `style`.
   Scope: primary module or directory (e.g. `runtime`, `qml`, `cmake`, `docs`, `ci`).
4. **QML/CMake checks**: modified `.qml` → verify `resources.qrc` updated and/or new component registered in `qmldir`; modified `CMakeLists.txt` → explain target/source/resource change in bullet.
5. **Commit**: `git commit -m "<message>"`. Do not skip hooks.
6. **Verify**: `git log -1 --oneline` to confirm the commit looks correct.

## QA Scenarios

### Scenario: Commit includes a secret by accident
- **Tool**: `git diff --cached`, grep for secret patterns
- **Preconditions**: User staged a config file that inadvertently contains an API key.
- **Steps**: Run the secrets check in step 2; the pattern matches the staged file; review blocks the commit until the secret is removed or replaced with a placeholder.
- **Expected Result**: Commit is blocked. User unstages the file, removes the secret, re-stages, re-runs checks.
- **Evidence**: Grep output showing the matched pattern + path.

### Scenario: QML added but resources.qrc missing
- **Tool**: `git diff --cached --name-only`, file read of `resources.qrc`
- **Preconditions**: Staged files include `src/runtime/qml/NewPage.qml` but `resources.qrc` is not in the staged diff.
- **Steps**: Cross-reference staged `.qml` files against `resources.qrc` content. The new file is missing.
- **Expected Result**: Commit is warned. User should add the QML file to `resources.qrc` and amend or create a follow-up commit.
- **Evidence**: Diff comparison showing the QML file staged without corresponding `.qrc` entry.
