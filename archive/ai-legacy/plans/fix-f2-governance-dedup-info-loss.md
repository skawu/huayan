# Fix: F2-Governance-Dedup Info Loss

## Context

F2 (Code Quality) review rejected the governance dedup changes because 2 rules were lost during `git-review-rules.md` and `security-rules.md` dedup to `AGENTS.md`.

### Lost Rules

1. **PR body 必须包含：范围、不做范围、变更文件、验证证据。**
   - Was in `git-review-rules.md`, replaced with `详见 AGENTS.md §「PR / 复核规范」`
   - But AGENTS.md PR section does NOT contain this rule.

2. **所有新依赖在 PR 合并前必须验证其许可证。**
   - Was in `security-rules.md`, replaced with `详见 AGENTS.md §「Qt / QML / CMake / 标准 C++ 规则」`
   - But AGENTS.md does NOT contain this rule either.

## Fix

### Edit 1: AGENTS.md §PR / 复核规范

Insert after line 171 (`- 每个 PR 必须引用其 Issue。`):
```
- PR body 必须包含：范围、不做范围、变更文件、验证证据。
```

### Edit 2: AGENTS.md §Qt / QML / CMake / 标准 C++ 规则

Insert after line 146 (`7. 不可引入 GPL-only 或 Commercial-only 依赖。`):
```
8. 所有新依赖在 PR 合并前必须验证其许可证。
```

## Verification

After edits:
- `grep "PR body 必须包含" AGENTS.md` → should match
- `grep "验证其许可证" AGENTS.md` → should match
- `python tools/ai-governance/check_text_encoding.py` → PASS
