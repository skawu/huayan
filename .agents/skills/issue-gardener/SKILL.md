# issue-gardener（Issue 梳理）

## 用途
将模糊需求整理为清晰的、可执行的 GitHub Issue，包含范围、验收标准和 Atomic Task Gate 分类。

## 执行步骤
1. 分析输入需求，识别模糊点。
2. 拆分为 Epic / Parent Task / Atomic Task。
3. 每个 Atomic Task 必须满足：一个目标、一个主模块、前置依赖明确、一个 PR 可完成、明确不做范围、有验证命令。
4. 为每个 Atomic Task 编写范围、验收标准、不做范围。

## 输出
```markdown
## Issue 梳理结果
- Epic: ...
- Parent Task: ...
- Atomic Tasks:
  - AT-1: ...
  - AT-2: ...
```

## 禁止
- 不得将非 Atomic Task 标记为可领取。
- 不得猜测或扩大范围。
