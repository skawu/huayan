# Atomic Task Gate — 原子任务门禁制度

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #v0-1-1-0-supplement

本文定义 Huayan 的原子任务门禁制度。它继承 `ai-project-os-core.md` 的 Work Item 和 Gate 抽象，在 `huayan-implementation-profile.md` 的适配框架下落地，是 AI Worker 和 PO Agent 接手 Issue 时必须遵守的门禁流程。

本制度是对 `atomic-task-local-validation-branch-cleanup.md` 中已有 Atomic Task 原则的正式化和补充，将其扩展为完整的五阶段生命周期门禁制度，并纳入 issue-triage 和 issue-splitter 作为前置子流程。

---

## 1. 五阶段 Issue 生命周期

每个 Issue 在 Huayan 中经历五个阶段。阶段状态通过 GitHub Labels 记录和追踪。

```
[Issue Created]
      │
      ▼
┌──────────────────────────────┐
│      needs-triage            │
│  标签、里程碑、维护者未分配     │
│  范围不清晰、验收标准缺失       │
│  ── 入口：Issue 被创建        │
│  ── 出口：通过 triage 检查    │
└──────────┬───────────────────┘
           │ issue-triage 通过
           ▼
┌──────────────────────────────┐
│      atomic-ready            │
│  标签完整、范围明确            │
│  验收标准可验证               │
│  任务粒度符合 Atomic Task 定义 │
│  ── 入口：triage 通过         │
│  ── 出口：Worker 领取并开始执行 │
└──────────┬───────────────────┘
           │ Worker 领取 + 创建分支
           ▼
┌──────────────────────────────┐
│      in-progress             │
│  独立分支已创建                │
│  本地验证运行中                │
│  ── 入口：分支已创建并推送      │
│  ── 出口：PR 已创建           │
└──────────┬───────────────────┘
           │ 创建 PR
           ▼
┌──────────────────────────────┐
│      needs-review            │
│  PR 已创建                    │
│  验证证据已回写 PR 和 Issue    │
│  Review 进行中                │
│  ── 入口：PR 创建             │
│  ── 出口：Review 通过 + merged │
└──────────┬───────────────────┘
           │ merged-main + branch deleted
           ▼
┌──────────────────────────────┐
│      completed               │
│  PR 已合入 main               │
│  源分支已删除                  │
│  结果已回写 Issue              │
│  ── 入口：merge + delete 完成 │
│  ──（终态，无出口）              │
└──────────────────────────────┘
```

### 1.1 阶段标签映射

| 阶段 | GitHub Label | 说明 |
|------|-------------|------|
| needs-triage | `status/needs-triage` | 新创建的 Issue，等待 triage |
| atomic-ready | `status/atomic-ready` | 已通过 triage，可被 Worker 领取 |
| in-progress | `status/in-progress` | Worker 正在执行中 |
| needs-review | `status/needs-review` | PR 已创建，等待 review |
| completed | `status/completed` | 已合并并清理 |

组合标签示例：`scope/runtime-core` + `area/binding-engine` + `status/atomic-ready`

---

## 2. 各阶段准入与准出标准

### 2.1 needs-triage 阶段

| 维度 | 内容 |
|------|------|
| **入口条件** | Issue 被创建，可以是任何来源（用户、PO、AI） |
| **准入检查** | — |
| **必须产出** | — |
| **准出条件** | 以下所有条件满足： |
| | 1. `status/needs-triage` 标签已分配 |
| | 2. scope 标签已分配（如 `scope/runtime-core`、`scope/designer`） |
| | 3. area 标签已分配（如 `area/binding-engine`、`area/tag-service`） |
| | 4. milestone 已分配 |
| | 5. maintainer 已分配 |
| | 6. 范围描述清晰（Issue body 包含明确的 scope 和 out-of-scope） |
| | 7. 验收标准存在且可验证 |
| | 8. 无阻断性 Owner Gate 依赖 |
| **准出操作** | issue-triage 技能运行 → 如果通过 → 标签更新为 `status/atomic-ready`；如果不可执行 → 标记 `needs-splitting` 或 `blocked` |
| **验证证据** | Issue 评论记录 triage 结果（claimable / blocked / needs-splitting） |

### 2.2 atomic-ready 阶段

| 维度 | 内容 |
|------|------|
| **入口条件** | Issue 通过 triage，标签为 `status/atomic-ready` |
| **准入检查** | 1. 所有标签完整（status + scope + area） |
| | 2. 验收标准明确且可验证 |
| | 3. 粒度符合 Atomic Task 定义（见 §3） |
| | 4. 无未解决的 Owner Gate 阻塞 |
| **必须产出** | —（等待 Worker 领取） |
| **准出条件** | Worker 领取 Issue，创建独立分支并开始执行 |
| **准出操作** | Worker 在 Issue 评论中回写执行计划 → 创建分支 → 标签更新为 `status/in-progress` |
| **验证证据** | Issue 评论中的执行计划（范围、涉及文件、验证方法） |

### 2.3 in-progress 阶段

| 维度 | 内容 |
|------|------|
| **入口条件** | Worker 已领取 Issue，分支已创建 |
| **准入检查** | 1. 分支从 main 创建 |
| | 2. 分支命名符合规范 |
| | 3. 执行计划已回写 Issue |
| **必须产出** | 1. 代码变更（一个或多个 commit） |
| | 2. 本地验证结果（见 §4） |
| | 3. 变更文件列表（`git diff origin/main...HEAD --name-only`） |
| **准出条件** | 以下所有条件满足： |
| | 1. 代码变更完成 |
| | 2. 本地验证通过（build + test + encoding + LSP + QRC） |
| | 3. 变更范围与 Issue scope 一致，无超范围文件 |
| | 4. 验证证据已整理 |
| **准出操作** | 创建 PR → 将验证证据回写 PR 描述和 Issue 评论 → 标签更新为 `status/needs-review` |
| **验证证据** | PR 描述中的验证结果 + Issue 评论中的完整验证记录 |

### 2.4 needs-review 阶段

| 维度 | 内容 |
|------|------|
| **入口条件** | PR 已创建，标签为 `status/needs-review` |
| **准入检查** | 1. PR 描述包含验证证据 |
| | 2. Issue 评论包含相同的验证证据 |
| | 3. PR 标题引用 Issue 编号 |
| **必须产出** | Review 结论 |
| **准出条件** | 以下所有条件满足： |
| | 1. Review 通过（或 reviewer 无 blocking 意见） |
| | 2. 所有验证检查通过 |
| | 3. Owner Gate 审批完成（如需） |
| | 4. 无超范围文件 |
| | 5. 无未解决的 review thread |
| **准出操作** | PR 合入 main → 删除源分支 → 标签更新为 `status/completed` |
| **验证证据** | Review 结论和 merge 事件 |

### 2.5 completed 阶段

| 维度 | 内容 |
|------|------|
| **入口条件** | PR 已 merged-main，源分支已删除 |
| **准入检查** | 1. PR 已 merged |
| | 2. 源分支已删除 |
| **必须产出** | 结果回写（PR 编号、变更摘要、验证结果） |
| **准出条件** | —（终态） |
| **验证证据** | Issue 评论中的完成记录 + PR merge 事件 + branch delete 确认 |

---

## 3. Atomic Task 粒度定义

### 3.1 定义

Atomic Task（原子任务）是 Huayan 中最小的可独立领取、独立完成、独立验证的工作单元。

一个 Atomic Task **必须同时满足**以下所有条件：

1. **一个目标** — 用一句话描述这个任务要做什么。
2. **一个主模块** — 一个主要模块或明确文件组，不跨多个无关模块。
3. **可独立完成** — 不依赖其他 in-flight 任务。前置依赖必须声明（`none` 或明确的 Issue 引用）。
4. **一个 PR 可完成** — 不会因为 PR 过大而需要拆分成多个 PR。
5. **不做范围明确** — 明确声明本次不做什么。
6. **验收标准可验证** — 可通过 build + test + encoding + LSP 验证。
7. **不跨层** — 不同时涉及模型（model）、后端逻辑（backend）、UI（UI/QML）、协议（protocol）等多个层级。
8. **可独立测试** — 有对应的验证命令或测试方法。

### 3.2 粒度示例

#### 正确粒度（通过 Atomic Task 测试）

| 任务描述 | 涉及文件 | 为什么通过 |
|----------|----------|-----------|
| 在 TagService 中添加标签名校验 | `src/runtime/core/tagservice.cpp`, `src/runtime/core/tagservice.h`, 对应 test | 单模块、单目标、可独立验证 |
| 将新的报警阈值 QML 组件注册到 resources.qrc | `resources.qrc`, `runtime/qml/AlarmThreshold.qml` | 单一文件组、明确操作 |
| 修复 ProtocolAdapter 链中 MQTT 重连的空指针崩溃 | `src/runtime/protocol/mqttadapter.cpp` | 单模块、问题定位明确 |
| 更新 CI build workflow 的缓存策略 | `.github/workflows/build.yml` | 单文件、单目标 |

#### 错误粒度（不通过 Atomic Task 测试）

| 任务描述 | 为什么失败 |
|----------|-----------|
| 添加设备配置页面（涉及数据模型、REST API、QML 表单、Modbus 协议） | 跨层（model + backend + UI + protocol），必须拆分 |
| 实现报警系统和趋势图 | 多目标（报警 + 趋势）、跨模块 |
| 重构整个 Runtime 核心 | 粒度过大、多个 PR 才可能完成 |
| 修复所有 LSP 警告 | 目标不单一，涉及文件范围不确定 |

### 3.3 不满足时的处理

如果 Issue 不满足 Atomic Task 定义：

1. Worker 不得直接领取开发。
2. Worker 必须运行 issue-splitter 技能将 Issue 拆分为多个 Atomic Task。
3. 每个拆分后的子任务必须独立通过 Atomic Task 测试。
4. 拆分提案必须回写 Issue 评论，等待 PO 确认后再创建子 Issue。

### 3.4 Batch Task 与 Atomic Task 的关系

Batch Task（批量任务）是包含多个明确 Atomic Items 的有界集合。详见 `atomic-task-local-validation-branch-cleanup.md` §2。

Batch Task 的每个 item 仍须按 completed 阶段定义处理。

---

## 4. 验证证据检查清单

每个 Atomic Task 进入 `needs-review` 阶段前，Worker 必须完成以下验证检查。验证证据必须写入 PR 描述和 Issue 评论。

### 4.1 标准检查清单

| 序号 | 检查项 | 命令/方法 | 必须？ | 失败时操作 |
|------|--------|-----------|--------|-----------|
| 1 | 构建通过 | `cmake --build build --parallel` | 是 | 修复编译错误，不得跳过或隐藏 |
| 2 | 测试通过 | `ctest --test-dir build --output-on-failure` | 是 | 修复测试失败，不得删除或禁用失败测试 |
| 3 | LSP 诊断无错误 | `lsp_diagnostics <changed-files>` | 是 | 修复 LSP 错误，不得忽略 |
| 4 | 文本编码检查 | `python tools/ai-governance/check_text_encoding.py` | 是 | 修复编码问题（UTF-8、无 BOM、无乱码） |
| 5 | QRC 注册检查 | 检查 `resources.qrc` 是否包含新增 QML 文件 | 仅涉及 QML 时 | 在 `resources.qrc` 或 `qmldir` 中注册新文件 |
| 6 | 源分支删除 | 合并后立即删除源分支或创建 branch-cleanup 任务 | 是 | 创建 branch-cleanup Atomic Task |
| 7 | 变更范围检查 | `git diff origin/main...HEAD --name-only` | 是 | 移除超范围文件，不得混入无关变更 |

### 4.2 验证证据回写格式

PR 描述和 Issue 评论必须包含以下格式的验证结果：

```markdown
## 验证结果

| 检查项 | 状态 | 说明 |
|--------|------|------|
| 构建通过 | ✅/❌ | cmake --build build 输出 |
| 测试通过 | ✅/❌/⏭️ | ctest 结果（N/M passed），⏭️ 表示无测试 |
| LSP 诊断 | ✅/❌ | lsp_diagnostics 结果 |
| 文本编码 | ✅/❌ | check_text_encoding.py 结果 |
| QRC 注册 | ✅/❌/⏭️ | ⏭️ 表示未涉及 QML 文件 |
| 源分支清理 | ✅/❌/⏭️ | ⏭️ 表示 PR 尚未合并 |
| 变更范围 | ✅/❌ | 与 Issue scope 一致 |

### 备注
- 失败原因及处理方式：
- Pre-existing 失败（已有 Issue 跟踪）：
```

### 4.3 验证证据位置

| 位置 | 内容 | 目的 |
|------|------|------|
| PR 描述 | 完整的验证结果表 | 供 reviewer 快速检查 |
| Issue 评论 | 完整的验证结果表（与 PR 描述一致） | 保留完整审计痕迹 |
| GitHub Check | CI 运行结果（如可用） | 自动化门禁 |

---

## 5. 微小变更豁免路径

对于不改变运行时逻辑的微小变更，可走简化验证流程，降低门禁开销。

### 5.1 豁免条件

一个变更**必须同时满足**以下所有条件才能获得豁免：

1. 影响文件数 ≤ 2。
2. 变更行数 ≤ 5（净增 + 净删合计）。
3. 不改变运行时行为 — 仅涉及：
   - 注释修正（注释中的错别字、格式调整）
   - 文档修正（Markdown、README、注释中的描述修正）
   - 代码中的 typo 修正（变量名、函数名中的拼写错误，不影响编译）
4. 不涉及：
   - 运行时逻辑修改（if/else、循环、算法变更）
   - 测试代码修改
   - 构建配置修改（`CMakeLists.txt`、`.github/workflows/`）
   - 配置文件修改
   - 资源文件修改（`.qrc`、图片、字体）

### 5.2 简化验证流程

豁免后的验证要求：

| 检查项 | 必须？ | 说明 |
|--------|--------|------|
| 构建通过 | 是 | 确保 typo 修正不破坏编译 |
| 文本编码检查 | 是 | 确保文件编码合规 |
| 测试通过 | 否 | 豁免 |
| LSP 诊断 | 否 | 豁免 |
| QRC 注册 | 否 | 豁免 |
| 源分支删除 | 是 | 合并后仍需清理 |

### 5.3 豁免判断示例

| 变更 | 豁免？ | 理由 |
|------|--------|------|
| 修复注释中的 typo："retrun" → "return" | 是 | 仅注释变更，≤ 5 行 |
| 修正 README 中的拼写错误 | 是 | 文档变更，不涉及运行时 |
| 修复变量名 typo：`conut` → `count` | 是 | 仅重命名，编译器可验证 |
| 添加一个日志语句 | 否 | 修改运行时逻辑 |
| 修复 CMakeLists.txt 中的拼写错误 | 否 | 构建配置变更 |
| 修正 QML 文件中的属性绑定拼写 | 否 | 可能改变运行时行为 |
| 调整 QML 组件间距（数值变更） | 否 | 修改运行时行为（UI 布局） |

### 5.4 豁免标注

豁免变更必须在 PR 描述中标注 `micro-change` 标签，并说明豁免理由：

```markdown
## Micro-change Exemption

- 类型：typo fix / comment fix / doc fix
- 变更行数：N
- 影响文件：file1, file2
- 不改变运行时行为：是
- 简化验证：build + encoding only
```

---

## 6. 与 issue-triage 和 issue-splitter 的集成

### 6.1 集成总图

```
[Issue Created]
      │
      ▼
┌───────────────────────────────────────┐
│ issue-triage 技能                      │
│                                       │
│  1. 检查标签、里程碑、维护者             │
│  2. 检查范围清晰度和验收标准             │
│  3. 检查 Owner Gate 阻塞               │
│  4. 检查 open PR 冲突                  │
│                                       │
│  输出分类：                            │
│  - atomic-task → atomic-ready         │
│  - needs-splitting → issue-splitter   │
│  - parent / epic → 标记等待拆分子任务   │
│  - blocked → 回写阻塞原因               │
└──────────┬────────────────────────────┘
           │ 需要拆分
           ▼
┌───────────────────────────────────────┐
│ issue-splitter 技能                    │
│                                       │
│  1. 对父 Issue 执行 Atomic Task 测试   │
│  2. 识别自然模块边界                    │
│  3. 拆分为多个 Atomic Task             │
│  4. 声明依赖关系和执行顺序              │
│  5. 回写拆分提案等待 PO 确认            │
│                                       │
│  输出：每个子 Issue                    │
│  - 独立通过 Atomic Task 测试           │
│  - 独立进入 needs-triage 阶段           │
└──────────┬────────────────────────────┘
           │
           ▼ 每个子 Issue
     ┌──────────┐
     │needs-    │
     │triage    │ ← 独立进入生命周期
     └──────────┘
```

### 6.2 issue-triage 集成细节

issue-triage 技能（`.agents/skills/issue-triage/SKILL.md`）是本门禁制度的**入口子流程**。

triage 职责：

| 检查项 | 方法 | 通过条件 |
|--------|------|----------|
| 标签完整性 | `gh issue view` | status + scope + area 标签已分配 |
| 里程碑 | `gh issue view` | milestone 已分配 |
| 维护者 | `gh issue view` | assignee 已分配 |
| 范围清晰度 | Issue body 检查 | 有明确的 scope 和 out-of-scope |
| 验收标准 | Issue body 检查 | 验收标准存在且可验证 |
| Owner Gate 阻塞 | 根据变更类型判断 | 无未解决的 Owner Gate |
| 开放 PR 冲突 | `gh pr list` 检查 | 无同范围 open PR |

triage 输出分类：

| 分类 | 下一个操作 | 标签变更 |
|------|-----------|----------|
| `atomic-task` | 直接进入 atomic-ready | 移除 `status/needs-triage`，添加 `status/atomic-ready` |
| `needs-splitting` | 调用 issue-splitter 技能 | 添加 `needs-splitting` 标签 |
| `parent` / `epic` | 等待拆分或明确子任务 | 添加 `parent-task` / `epic` 标签 |
| `blocked` | 回写阻塞原因并等待 | 添加 `blocked` 标签及原因注释 |

### 6.3 issue-splitter 集成细节

issue-splitter 技能（`.agents/skills/issue-splitter/SKILL.md`）是**前置子流程**，在 `needs-triage` → `atomic-ready` 之间被触发。

splitter 职责：

1. 对父 Issue 执行 Atomic Task 测试（§3）。如果通过，停止拆分。
2. 识别自然模块边界：数据模型、后端逻辑、UI、协议、测试、文档。不跨层拆分。
3. 每个子任务必须符合 Atomic Task 定义。
4. 声明依赖关系（`none` 或 Issue 引用）。
5. 回写拆分提案到父 Issue 评论。
6. PO 确认后创建子 Issue。
7. 每个子 Issue 独立进入 `needs-triage` 阶段——每个子任务仍须通过完整的 Atomic Task Gate。

### 6.4 边界条件

| 场景 | 处理 |
|------|------|
| Issue 已经是 Atomic Task | 跳过 issue-splitter，直接设为 `atomic-ready` |
| Issue 拆分后仍有超粒度子任务 | 递归拆分，每个子任务必须独立通过 Atomic Task 测试 |
| 拆分后产生跨层依赖 | 在子任务中明确声明 `Depends on` 依赖链 |
| PO 不同意拆分方案 | 在 Issue 评论中更新拆分方案，直到 PO 确认 |

---

## 7. 与现有规范的继承关系

本制度继承以下现有规范：

| 现有规范 | 继承关系 |
|----------|----------|
| `ai-project-os-core.md` §2（Work Item 对象模型） | Issue = Work Item，本制度定义了 Work Item 的五阶段生命周期 |
| `ai-project-os-core.md` §3（通用流程） | 本制度的五个阶段映射到通用流程中的节点 |
| `huayan-implementation-profile.md` §2（Huayan 适配表） | 本制度中的标签、PR、验证均为 Huayan 当前实现 |
| `atomic-task-local-validation-branch-cleanup.md` §2（Atomic Task 原则） | 本制度将其扩展为完整门禁制度，增加阶段状态模型和验证 checklist |
| `atomic-task-local-validation-branch-cleanup.md` §5（源分支删除） | 本制度将其作为 completed 阶段的必须检查项 |
| `atomic-task-local-validation-branch-cleanup.md` §9（PR 范围门禁） | 本制度的验证检查清单包含变更范围检查 |
| `.agents/skills/issue-triage/SKILL.md` | 本制度将其列为入口子流程 |
| `.agents/skills/issue-splitter/SKILL.md` | 本制度将其列为前置子流程 |

---

## 8. 禁止事项

1. 不得在 Issue 未被 triage 为 `atomic-ready` 时直接开始开发。
2. 不得跳过验证证据检查清单（除非符合微小变更豁免条件）。
3. 不得删除、跳过或隐藏失败的测试来使验证通过。
4. 不得将验证证据仅放在 PR 描述而不回写 Issue 评论。
5. 不得在 Issue 标记 `completed` 前未删除源分支。
6. 不得将非 Atomic Task（parent、epic、needs-splitting）直接标记为 `atomic-ready`。
7. 不得将 micro-change 豁免用于运行时逻辑变更。
8. 不得删除日志、断言或错误处理来掩盖失败。
