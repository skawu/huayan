# Huayan 跨 Agent 共享记忆

> 状态：规范
> 语言：中文主体
> 维护人：Project Owner
> 最后更新：2026-08-04

`.agents/memory/` 是 Huayan **跨 Agent 共享、纳入版本治理**的长期记忆层。与 IDE 私有记忆（`.codebuddy/memory/`，瞬态、不版本化）不同，本目录是项目级事实的权威副本，任何读取了本目录的 Agent（含 CodeBuddy、Claude Code、Cursor 等）都应遵守本规范。

## 设计目标

1. **跨 Agent 共享**：纯 Git 跟踪的 Markdown，任何 Agent 只要在 prompt 中被指示"读取 `.agents/memory/`"即可消费。
2. **防无限制扩展**：每日日志只增不删于 IDE 私有区；持久事实必须定期整合进本目录并归档源日志，禁止日志无限堆积。
3. **防二义性**：每条事实**只有单一归属文件**（Single Source of Truth），禁止同事实在多处复制；MEMORY.md 仅作指针与最热事实摘要。

## 目录职责

```text
.agents/memory/
├── README.md       本规范（记忆治理契约）
├── MEMORY.md       精炼长期事实摘要（<150 行硬上限，仅指针+最热事实）
├── index.md        主题索引（每条事实 → 唯一归属 topics 文件，防二义性）
├── topics/         按主题拆分的事实原子文件（避免单文件膨胀）
│   ├── user-preferences.md
│   ├── env-build.md
│   ├── architecture.md
│   ├── known-defects.md
│   └── tooling-traps.md
└── archive/        已整合/过期的每日日志归档（保留可审计，不删）
```

## 写入与整合规则

### 瞬态 vs 持久

- **瞬态日志**：会话期探索、一次性验证结果、临时结论 → 写 IDE 私有 `.codebuddy/memory/YYYY-MM-DD.md`，不进本目录。
- **持久事实**：用户红线/偏好、环境构建基线、架构边界、已知既存缺陷、可复用工具陷阱 → 必须落入 `topics/*.md`。

### 整合触发（手动）

- 由用户显式指示"整合记忆"时执行一次整合：
  1. 扫描 `.codebuddy/memory/` 近期每日日志，抽取其中已稳定的持久事实；
  2. 按 `index.md` 归类，写入对应 `topics/*.md`（已存在则合并去重，严禁同事实多份复制）；
  3. 将已抽取的源日志移入 `archive/`；
  4. 刷新 `MEMORY.md`（仅保留指针与最热事实），校验行数 ≤ 150，超限则继续下沉到 topics/。

### 防膨胀硬约束

- `MEMORY.md` 行数上限 **150 行**；超限必须重构（下沉到 topics/ 或拆分新主题）。
- `topics/*.md` 单文件建议 ≤ 200 行；超限按子主题再拆分。
- 每日日志**不**直接堆积进本目录；本目录只承载整合后的精炼事实。

### 防二义性硬约束

- `index.md` 是**唯一事实登记表**：每条持久事实在此登记其归属文件，禁止在 MEMORY.md 与 topics/ 间复制同一事实正文。
- "当前状态/当前分支/进行中任务"等**易过期动态信息不得写入本目录**；此类信息以 Issue/PR 为动态源，本目录只记录稳定事实。
- 修改某事实时，只改其 `index.md` 指向的唯一文件，并同步更新索引登记。

## 与 CodeBuddy 私有记忆的关系

- CodeBuddy 仍只写 `.codebuddy/memory/`（其工具链硬编码该路径）。
- 整合时由 Agent 将 `.codebuddy/memory/MEMORY.md` 的精华并入本目录 `topics/`，使本目录成为**跨 Agent 权威副本**。
- 本目录优先于 `.codebuddy/memory/`；两者冲突以本目录 `topics/` 为准。

## 版本治理

- 本目录纳入 Git 跟踪，改动经独立分支 + PR 由 Owner 裁决合并，不得直推 `main`。
- 新增/删除主题文件须同步更新 `index.md` 与 `.agents/README.md` 职责表。
