# Setup CodeGraph Gitignore + Playwright Install

## TL;DR

> **Quick Summary**: Two trivial setup tasks — exclude `.codegraph/` from git tracking and install Playwright npm for the project.
> 
> **Deliverables**: 
> - `.gitignore` updated with `.codegraph/` entry
> - `node_modules/playwright` installed in project root
> 
> **Estimated Effort**: Quick (< 5 min)
> **Parallel Execution**: YES — both tasks independent

---

## Context

CodeGraph index (`143 files, 1,721 nodes, 4,621 edges`) was built locally. Per project convention, `.codegraph/` must not be committed to git.

Playwright was globally installed (`playwright@1.60.0`) but needs a local `node_modules/` for project-level scripting.

---

## TODOs

- [ ] 1. Add `.codegraph/` to `.gitignore`

  **What to do**:
  - Edit `.gitignore` in project root
  - Add a new entry `# CodeGraph local index` before the `# dotenv` section
  - Add `.codegraph/` on the next line

  **Recommended Agent Profile**: quick

  **Acceptance Criteria**:
  - `cat .gitignore | grep codegraph` returns `.codegraph/`
  - `git check-ignore .codegraph/` returns `.codegraph/` (confirming git ignores it)

  **Commit**: YES (group with Task 2)
  - Message: `chore: add .codegraph/ to .gitignore`
  - Files: `.gitignore`

- [ ] 2. Install Playwright for project

  **What to do**:
  - Run `npm init -y` if no `package.json` exists in project root
  - Run `npm install playwright` in project root
  - Verify `node_modules/playwright/package.json` exists

  **Recommended Agent Profile**: quick

  **Acceptance Criteria**:
  - `ls node_modules/playwright/package.json` exists
  - `node -e "require('playwright')"` does not throw error
  - `package.json` has `playwright` in dependencies

  **Commit**: YES
  - Message: `chore: install playwright`
  - Files: `package.json`, `package-lock.json`, `node_modules/`

---

## Success Criteria

- [ ] `.gitignore` contains `.codegraph/`
- [ ] Playwright is installable via `require('playwright')`