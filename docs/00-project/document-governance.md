# Huayan 文档治理设计基线

> 状态：Draft / 待评审  
> 目标版本：V1.1.0.0  
> 创建日期：2026-05-12  
> 适用范围：Huayan 全项目文档体系、AI 接手体系、AI Project OS 前置治理  

---

## 1. 背景

Huayan 已经建立 Project Brain、Project Operating System、AI Traceability Engineering、角色化 AI 接手规则、PR Merge Gate、审计归档和 GitHub-as-source-of-truth 等机制。

当前问题不是缺少文档，而是：

1. 文档数量快速增加，目录边界开始模糊。
2. Project Brain、developer、epics、records、audits、ai-governance 等目录之间职责交叉。
3. 新 AI / 新聊天接手时需要读取过多文档，容易抓不住主线。
4. 历史文档、当前规则、审计记录、执行记录混在一起，容易造成事实源污染。
5. 如果直接落地 AI Project OS，自动化会把现有文档混乱放大。

因此，AI Project OS 落地前，必须先完成文档治理设计、目录规则冻结和文档生命周期定义。

---

## 2. 治理目标

Huayan 文档治理的目标是：

```text
少入口、强分类、可追溯、可归档、可迁移、可自动化读取
```

具体目标：

1. 建立统一文档目录体系。
2. 明确哪些文档是最高事实源。
3. 明确哪些文档是产品、架构、设计、开发、AI 工程、审计或记录。
4. 明确旧文档如何归档，而不是随意删除。
5. 明确新 AI 接手时读取哪些最小入口。
6. 为后续 AI Project OS 的 schema、tools、workflow 提供稳定文档基础。

---

## 3. 治理原则

### 3.1 先治理，后自动化

不得在文档边界混乱时直接落地 AI Project OS。

顺序必须是：

```text
文档治理设计
→ 文档盘点
→ 目录骨架
→ canonical 文档迁移
→ 旧文档归档
→ AI Project OS 设计
→ AI Project OS 工具实现
```

### 3.2 不先删，先盘点

任何旧文档都不得直接删除。

必须先进入文档盘点清单，并标记状态：

- canonical
- active
- reference
- superseded
- historical
- obsolete

只有明确为 obsolete，且经项目负责人确认，才允许删除。

### 3.3 不乱搬，先分类

移动文档前必须先明确：

- 文档用途
- 当前状态
- 所属分类
- 是否 canonical
- 是否被替代
- 迁移目标路径
- 是否需要保留历史追溯

### 3.4 GitHub 是事实源

文档治理后的事实源仍然是 GitHub，而不是聊天记录。

AI 接手时必须读取：

- latest main
- open PR
- open Issue
- CI 状态
- current-state
- canonical docs

### 3.5 canonical 文档优先

如果多个文档出现冲突，以 canonical 文档为准。

canonical 文档用于表达 Huayan 的最高定位、不可漂移原则、当前状态和关键决策。

### 3.6 历史可追溯

Huayan 已进入 AI Traceability Engineering，历史文档不能简单删除。

旧规则、旧审计、旧任务、旧设计应按价值进入 archive 或 records。

### 3.7 中文第一

项目文档、Issue、PR、审计、交接、AI 执行记录默认中文为主。

英文仅用于必要的技术名词、文件名、API、代码注释或对外英文文档。

---

## 4. 文档状态定义

| 状态 | 含义 | 处理方式 |
|---|---|---|
| canonical | 当前最高事实源或长期规则 | 保留在主入口目录，严格评审 |
| active | 当前版本或当前 Epic 正在使用 | 保留在对应业务目录 |
| reference | 可参考但不作为当前规则 | 保留或迁入 reference/archive |
| superseded | 已被新文档替代 | 迁入 `09-archive/superseded/` |
| historical | 历史记录、审计、过程材料 | 迁入 `07-audits/` 或 `08-records/` |
| obsolete | 无追溯价值且已有替代 | 二次确认后删除 |

---

## 5. 新文档目录规划

Huayan 后续文档建议收敛为以下目录体系：

```text
docs/
  00-project/
  01-product/
  02-architecture/
  03-design/
  04-development/
  05-ai-project-os/
  06-epics/
  07-audits/
  08-records/
  09-archive/
```

### 5.1 `docs/00-project/`

用途：项目最高事实源。

放置：

- 项目定位
- 项目宪章
- 当前状态
- 决策日志
- 文档治理规则

不放置：

- 普通开发文档
- 单个功能 PRD
- 历史审计报告
- 临时任务记录

建议文件：

```text
docs/00-project/README.md
docs/00-project/project-positioning.md
docs/00-project/project-constitution.md
docs/00-project/current-state.md
docs/00-project/decision-log.md
docs/00-project/document-governance.md
```

### 5.2 `docs/01-product/`

用途：产品战略、用户、版本、商业路线。

放置：

- 产品策略
- Roadmap
- 目标用户
- 商业模式
- 版本计划
- 产品需求总览

建议文件：

```text
docs/01-product/product-strategy.md
docs/01-product/roadmap.md
docs/01-product/target-users.md
docs/01-product/business-model.md
docs/01-product/version-plan.md
```

### 5.3 `docs/02-architecture/`

用途：技术路线、模型驱动架构、Runtime 架构。

放置：

- 技术基线
- Runtime First
- 模型驱动架构
- DataFlow
- EventFlow
- ProtocolAdapter
- RuntimeGraph
- ServiceGraph

建议文件：

```text
docs/02-architecture/technical-baseline.md
docs/02-architecture/runtime-first.md
docs/02-architecture/model-driven-architecture.md
docs/02-architecture/dataflow.md
docs/02-architecture/eventflow.md
docs/02-architecture/protocol-adapter.md
docs/02-architecture/runtime-graph.md
docs/02-architecture/service-graph.md
```

### 5.4 `docs/03-design/`

用途：工业视觉、交互、组件、资产规范。

放置：

- 工业视觉策略
- Industrial Design System
- Runtime Visual System
- Designer UX
- 组件设计规范
- UI 资产规范

建议文件：

```text
docs/03-design/industrial-visual-strategy.md
docs/03-design/industrial-design-system.md
docs/03-design/runtime-visual-system.md
docs/03-design/designer-ux.md
docs/03-design/component-guidelines.md
docs/03-design/assets/
```

### 5.5 `docs/04-development/`

用途：开发、构建、测试、合并、验收规则。

放置：

- 开发者快速开始
- 构建安装
- CMake 规则
- 编码规则
- 测试规则
- GUI 验收规则
- PR Merge Gate

建议文件：

```text
docs/04-development/developer-quickstart.md
docs/04-development/build-and-install.md
docs/04-development/cmake-rules.md
docs/04-development/coding-rules.md
docs/04-development/testing-rules.md
docs/04-development/gui-acceptance.md
docs/04-development/pr-merge-gate.md
```

### 5.6 `docs/05-ai-project-os/`

用途：AI 工程化体系。

放置：

- AI Project OS 总览
- Role Skills
- Governance Engine
- Action Dispatcher
- Memory & Audit
- New Chat Handoff
- RFC 流程

建议文件：

```text
docs/05-ai-project-os/README.md
docs/05-ai-project-os/ai-project-os.md
docs/05-ai-project-os/role-skills.md
docs/05-ai-project-os/governance-engine.md
docs/05-ai-project-os/action-dispatcher.md
docs/05-ai-project-os/memory-and-audit.md
docs/05-ai-project-os/new-chat-handoff.md
docs/05-ai-project-os/rfc-process.md
```

### 5.7 `docs/06-epics/`

用途：当前版本主线 Epic。

放置：

- V1.1 DataFlow
- V1.1 EventFlow
- V1.1 Industrial UI
- V1.1 ProtocolAdapter
- V1.1 Alarm / Trend

建议文件：

```text
docs/06-epics/v1.1-dataflow.md
docs/06-epics/v1.1-eventflow.md
docs/06-epics/v1.1-industrial-ui.md
docs/06-epics/v1.1-protocol-adapter.md
docs/06-epics/v1.1-alarm-trend.md
```

### 5.8 `docs/07-audits/`

用途：正式审计归档。

放置：

- 项目治理审计
- AI 协作审计
- 版本 RC 审计
- 分支生命周期审计
- 质量审计

建议文件：

```text
docs/07-audits/README.md
docs/07-audits/ai-project-governance-audit-2026-05-12.md
```

### 5.9 `docs/08-records/`

用途：过程记录和机器可读记录。

放置：

- state snapshots
- action plans
- skill runs
- GUI acceptance records
- branch lifecycle reports

建议结构：

```text
docs/08-records/README.md
docs/08-records/state-snapshots/
docs/08-records/action-plans/
docs/08-records/skill-runs/
docs/08-records/gui-acceptance/
docs/08-records/branch-lifecycle/
```

### 5.10 `docs/09-archive/`

用途：已被替代或历史保留文档。

放置：

- superseded 文档
- historical 文档
- legacy 文档

建议结构：

```text
docs/09-archive/README.md
docs/09-archive/superseded/
docs/09-archive/historical/
```

---

## 6. canonical 文档定义

Huayan 后续最高事实源限定为：

```text
docs/00-project/project-positioning.md
docs/00-project/project-constitution.md
docs/00-project/current-state.md
docs/00-project/decision-log.md
```

其中：

| 文档 | 职责 |
|---|---|
| project-positioning.md | 项目愿景、定位、边界 |
| project-constitution.md | 不可漂移原则 |
| current-state.md | 当前事实状态 |
| decision-log.md | 关键裁决记录 |

其他文档不得覆盖这四类文档的最高裁决权。

---

## 7. 新 AI 接手读取顺序

文档治理完成后，新 AI / 新聊天 / 新角色接手时，不再读取大量分散文档，而是按以下最小入口读取：

```text
1. docs/00-project/project-positioning.md
2. docs/00-project/project-constitution.md
3. docs/00-project/current-state.md
4. docs/05-ai-project-os/new-chat-handoff.md
5. docs/04-development/pr-merge-gate.md
6. 当前任务关联的 docs/06-epics/*.md
7. GitHub open PR / open Issue / CI / latest main
```

如任务涉及产品、架构、设计、开发、审计，再按需读取对应目录。

---

## 8. 文档迁移规则

### 8.1 迁移前必须盘点

迁移前必须生成：

```text
docs/00-project/document-inventory.md
```

字段包括：

```text
原路径
文档标题
当前用途
当前状态
建议新分类
是否 canonical
是否迁移
是否归档
是否删除
替代文档
备注
```

### 8.2 迁移时必须保持可追溯

迁移文档顶部应加入：

```markdown
> Migrated from: old/path.md
> Migrated at: YYYY-MM-DD
> Status: canonical | active | reference
```

### 8.3 归档时必须注明替代文档

归档文档顶部应加入：

```markdown
> Status: superseded
> Replaced by: docs/xx/path.md
> Archived at: YYYY-MM-DD
```

### 8.4 删除必须二次确认

删除旧文档必须满足：

1. 已有替代文档。
2. 已进入 archive 至少一个治理周期。
3. 无追溯价值。
4. 项目负责人确认删除。

---

## 9. AI Project OS 落地前置条件

只有完成以下事项后，才能进入 AI Project OS 实施：

1. 文档治理设计基线已评审。
2. 文档盘点清单已完成。
3. 新目录骨架已建立。
4. canonical 文档已迁移或重建。
5. 旧文档已归档或标记状态。
6. 新聊天接手规则已收敛。
7. current-state 与 GitHub 当前状态一致。

---

## 10. 后续实施 PR 顺序

建议按以下 PR 顺序推进：

```text
PR-1: 文档治理设计基线
PR-2: 文档盘点清单
PR-3: 新目录骨架
PR-4: canonical 文档迁移
PR-5: 旧文档归档与接手规则更新
PR-6: AI Project OS 设计文档
PR-7: AI Project OS schema
PR-8: AI Project OS tools
PR-9: AI Project OS GitHub Actions
```

本文件仅对应 PR-1。

---

## 11. 冻结规则

以下规则一旦本文件评审通过，应作为文档治理冻结规则：

1. AI Project OS 落地前必须先治理文档。
2. 文档删除前必须先盘点、归档、确认。
3. canonical 文档只能位于 `docs/00-project/`。
4. 新 AI 接手不得读取文档海，必须读取最小入口。
5. 审计报告必须进入 `docs/07-audits/`。
6. 过程记录必须进入 `docs/08-records/`。
7. 旧文档必须进入 `docs/09-archive/`，除非明确无追溯价值。
8. 后续新增文档必须按目录职责落位。

---

## 12. 非目标

本阶段不做：

- 不移动旧文档。
- 不删除旧文档。
- 不实现 AI Project OS 工具。
- 不新增 GitHub Actions。
- 不修改现有代码。
- 不改变 Huayan Qt/QML 技术路线。
- 不改变 Runtime First、模型驱动、工业可信度和煤矿优先战略。

---

## 13. 验收标准

本阶段完成标准：

- [ ] `docs/00-project/document-governance.md` 已创建。
- [ ] 文档状态分类清晰。
- [ ] 新目录规划清晰。
- [ ] canonical 文档定义清晰。
- [ ] 新 AI 接手读取顺序清晰。
- [ ] 旧文档处理规则清晰。
- [ ] AI Project OS 前置条件清晰。
- [ ] 后续 PR 顺序清晰。
- [ ] 本 PR 不移动、不删除、不实现工具。

---

## 14. 结论

Huayan 下一阶段不应直接开始 AI Project OS 自动化实现。

正确路线是：

```text
先治理文档
再冻结事实源
再收敛接手入口
最后落地 AI Project OS
```

这样可以避免把现有文档混乱自动化，确保后续 AI 大项目管理系统建立在清晰、稳定、可追溯的文档基础之上。
