# O3 工作流参考

> **O3** = OpenCode + OpenSpec + Oh-My-OpenAgent
> **状态**: Canonical | **日期**: 2026-06-13
> **入口**: `AGENTS.md` → `docs/05-ai-project-os/local-ai-tooling-quickstart.md`
> **策略文档**: `.omo/plans/product-first-transition.md`

---

## 1. 三层工具角色

| 工具 | 角色 | 职责 |
|:-----|:-----|:------|
| **OpenCode** | 工作台 | 编辑器、终端、Agent 运行环境、Git 操作、LSP |
| **OpenSpec** | 规格层 | 变更提案（proposal）→ 设计（design）→ 任务（tasks） |
| **OMO** | 编排层 | Prometheus（计划）+ Sisyphus-Junior（执行）+ Skills 体系 |

---

## 2. 标准工作流

```
[GitHub Issue] 
    │
    ▼
┌─────────────────────────────────────────────┐
│ OpenCode 启动                                │
│ • 在仓库根目录启动 Agent                      │
│ • Agent 自初始化（读取 AGENTS.md + docs/）     │
└─────────────────────────────────────────────┘
    │
    ▼
┌─────────────────────────────────────────────┐
│ Prometheus（计划）                            │
│ • 读取 Issue → 明确范围 + 验收条件             │
│ • 如需要：fire explore/librarian 背景研究      │
│ • 复杂任务：consult Metis/Oracle              │
│ • 输出：.omo/plans/<plan>.md                  │
│ • Momus 审阅计划                              │
└─────────────────────────────────────────────┘
    │
    ▼
┌─────────────────────────────────────────────┐
│ OpenSpec（规格定义）— 可选，用于中大型需求      │
│ • openspec propose → proposal.md             │
│ • openspec explore → 细化                     │
│ • openspec apply → 开始实施                   │
└─────────────────────────────────────────────┘
    │
    ▼
┌─────────────────────────────────────────────┐
│ Sisyphus-Junior（执行）                       │
│ • task() 委托子 Agent（category + skills）     │
│ • 并行执行独立工作单元                         │
│ • 自行验证：lsp_diagnostics → 构建 → 测试     │
└─────────────────────────────────────────────┘
    │
    ▼
┌─────────────────────────────────────────────┐
│ 验证                                       │
│ • F1 计划合规、F2 代码质量、F3 QA、F4 范围    │
│ • Oracle / Momus 审阅                       │
│ • 构建通过 + 测试通过 + 编码检查通过          │
└─────────────────────────────────────────────┘
    │
    ▼
┌─────────────────────────────────────────────┐
│ PR + 合并                                   │
│ • pr-narrator 生成 PR 描述                    │
│ • 验证证据写回 GitHub                        │
│ • 合并 → 删除源分支                           │
└─────────────────────────────────────────────┘
```

---

## 3. 关键流程决策

### 3.1 何时用 OpenSpec

| 场景 | 使用 OpenSpec |
|:-----|:-------------|
| 单文件修复、小修改 | ❌ 直接执行 |
| 中大型需求、新功能 | ✅ proposal + design + tasks |
| 标准 C++ 后台/Runtime 变更 | ✅ 必须 |
| 治理/文档/配置 | 可选 |

### 3.2 何时用 OMO 子 Agent

| 场景 | 使用 |
|:-----|:-----|
| 简单文件修改 | 直接工具（edit/write） |
| 代码搜索 | explore（背景） |
| 外部 API 研究 | librarian（背景） |
| 复杂实施（2+ 文件） | task(category="unspecified-high") |
| 前端/UI 工作 | task(category="visual-engineering") |
| 硬逻辑/架构 | task(category="ultrabrain") 或 oracle |
| 文档/写作 | task(category="writing") |

### 3.3 验证门禁

| 门禁 | 谁执行 | 必须通过 |
|:-----|:-------|:---------|
| 编译 | cmake --build | exit 0 |
| 测试 | ctest | 100% 通过 |
| 编码检查 | check_text_encoding.py | 无新增失败 |
| 诊断 | lsp_diagnostics | 无新增 error |
| 计划合规 | Prometheus 自查 | 所有验收标准 |

---

## 4. 启动检查清单

首次进入 Huayan 仓库的 AI Agent 必须：

- [ ] 读取 `AGENTS.md`（唯一根入口）
- [ ] 读取 `.agents/README.md`
- [ ] 读取 `.agents/rules/` 各领域规则
- [ ] 读取 `docs/05-ai-project-os/` 核心文档
- [ ] 读取当前 GitHub Issue

完成以上步骤后方可开始工作。

---

## 5. 工作记录规范

| 制品 | 位置 | 用途 |
|:-----|:-----|:------|
| 计划文件 | `.omo/plans/<name>.md` | Prometheus 输出的实施方案 |
| 验证证据 | `.omo/evidence/` | 测试结果、diff 记录、截图 |
| 变更规格 | `openspec/changes/` | OpenSpec 提案和设计 |
| 架构决策 | `docs/05-ai-project-os/arch-convergence-report.md` | 已采纳的 ADR |

---

## 6. 常见模式

### 日常开发

```
Issue → Prometheus 计划 → Sisyphus 执行 + 验证 → PR
```

### 复杂功能

```
Issue → OpenSpec proposal → OpenSpec design → Prometheus 计划
  → 多 Sisyphus 并行 → 集成验证 → Oracle 审阅 → PR
```

### 快速修复

```
Issue → 直接实施 → 简单验证 → PR
（跳过 OpenSpec 和 Prometheus 详细计划）
```
