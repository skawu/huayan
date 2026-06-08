# Huayan Implementation Profile

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Issue: #619, #636, #638

本文定义 Huayan 对 `ai-project-os-core.md` 的项目级适配。通用 AI Project OS Core 不绑定具体项目；本文才绑定 Huayan 的事实源、技术栈、工具链和验收规则。

---

## 1. Profile 定位

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

本 Profile 的目标是：

1. 把 AI Project OS Core 落到 Huayan 当前仓库。
2. 保持 Huayan 项目不可漂移原则。
3. 明确 GitHub、OpenSpec、OpenCode、Oh-My-OpenAgent 等工具在 Huayan 中只是适配器。
4. 让 Huayan 的治理经验可迁移到其他项目。

---

## 2. Huayan 当前适配表

| Core 对象 | Huayan 当前实现 | 说明 |
|---|---|---|
| Constitution | `AGENTS.md`、`.agents/README.md`、`.agents/rules/` | AI 统一入口与规则索引 |
| Work Item | GitHub Issue / Batch Task Package | 当前最高任务事实源 |
| Spec | OpenSpec / Markdown 规格 / Issue 模板字段 | OpenSpec 是规格适配器，不是制度本身 |
| Plan | Issue 回写计划 / Oh-My-OpenAgent Prometheus 计划 / `.omo/plans/` | 计划必须回写 GitHub 或被 GitHub 指针引用 |
| Change | GitHub PR | 仓库文件变更必须走 PR |
| Validation | 本地构建、CTest、smoke、文本编码检查、CI 分类 | 私有仓库阶段本地验证优先 |
| Review | PR Review、Worker self-review、Oh-My-OpenAgent review | Review 不等于 Owner Gate |
| Gate | Owner Gate | 产品、架构、安全、发布和最终验收裁决 |
| Record | GitHub Issue / PR 评论、docs/archive/audits、docs/archive/records | 过程记录不替代事实源 |

---

## 3. Huayan 技术主线

Huayan 的技术主线不是单一 UI 技术栈，也不是单纯 Qt/QML 页面工程。

项目主线应按以下结构理解：

```text
Huayan 主线 = Qt/QML 工程界面与运行壳 + 标准 C++ 后台业务 / 领域运行时 + CMake 工程体系
```

其中：

1. Qt 6 / QML 负责工程界面、交互呈现、Designer / Runtime 外壳、工业可视化和跨平台桌面体验。
2. 标准 C++ 负责后台业务、领域模型、运行时核心、数据链路、协议适配、调度、工业逻辑和可测试业务服务。
3. CMake 负责跨平台工程组织、模块边界、构建规则和持续验证入口。

标准 C++ 后台业务 / 领域运行时是 Huayan 的一等主线，不是 Qt/QML 的附属胶水层。后续大量业务逻辑应优先沉淀为可测试、可复用、与 UI 解耦的标准 C++ 模块，再由 Runtime / Designer / QML 层进行编排、展示和交互。

标准 C++ 后台业务的分层、依赖方向、QML 边界、ProjectDocument 边界和工具适配要求以 `standard-cpp-backend-architecture.md` 为准。

---

## 4. Huayan 不可漂移原则

AI 执行者必须遵守：

1. Huayan 是模型驱动工业应用平台，不是单纯 SCADA/HMI 页面项目。
2. Qt/QML 工程界面与运行壳、标准 C++ 后台业务 / 领域运行时、CMake 工程体系共同构成当前固定技术主线。
3. Runtime First，Runtime 承载最终产品价值。
4. Designer 是工程模型编辑器，不是产品价值的唯一载体。
5. ProjectDocument 是工程事实源。
6. 协议接入必须经过 ProtocolAdapter / DataSourceNode / Runtime 数据链路。
7. 禁止 QML 直连协议。
8. 禁止 Web / React / Vue / Electron 替代 Designer 或 Runtime 主线。
9. 禁止把标准 C++ 后台业务降格为 UI 胶水层或脚本化临时实现。
10. 新增或重构后台业务时，应优先遵守 `standard-cpp-backend-architecture.md` 的分层与边界规则。
11. 禁止引入 GPL-only 或 Commercial-only 风险依赖。
12. 不得删除日志、测试、断言或错误处理来掩盖失败。

---

## 5. Huayan 标准流程

```text
GitHub Issue / Batch Task Package
  -> Atomic Task Gate
  -> Spec / OpenSpec change（按任务复杂度需要）
  -> Execution Plan / Prometheus Plan
  -> Owner Gate 判断
  -> Branch
  -> Change
  -> Local Validation
  -> Pull Request
  -> Review
  -> merged-main
  -> Source Branch Cleanup
  -> Result written back
```

Huayan 的完成定义仍为：

```text
Issue completed = PR merged-main + source branch deleted + result written back
```

缺少任一条件，不得标记 completed。

---

### 完成定义 — Ready-for-Merge 替代路径

当人类 PO 不可用且无预先授权时，Agent 可将 PR 标记为 `ready-for-merge` 状态。

触发条件：
- PR 已通过 F1-F4 全验证
- 验证证据已写回 GitHub
- 已等待 24h 无人类 PO 响应

此路径**不**适用于涉及安全修复或外部依赖的 PR。

---

### Owner Gate 超时绕过

当 Owner Gate pending 超过 4h 且无 Owner 响应时，Agent 可采用 bypass-with-record 机制继续执行。

触发条件：
- Owner Gate 已 pending ≥ 4h。
- Agent 已至少一次在 GitHub 上提醒 Owner。
- 风险声明已记录至 PR comment，格式见 `openspec/specs/ai-project-os/spec.md §5.5`。

此机制**仅**适用于 Owner Gate，不适用于 Security Gate / Architecture Gate / Release Gate。

---

## 5. OpenSpec 在 Huayan 中的边界

OpenSpec 用于规格化中大型变更，适合：

- 新功能闭环。
- 架构影响明确的改动。
- 多模块设计。
- 标准 C++ 后台业务、领域模型或运行时核心变更。
- 需要 Spec / Design / Tasks 分离的任务。

OpenSpec 不替代：

- GitHub Issue。
- Huayan Issue 模板。
- AGENTS.md。
- Owner Gate。
- PR 验证。

OpenSpec 目录中的内容如与当前 GitHub Issue / PR 最新裁决冲突，应以最新 GitHub 裁决和 canonical 文档为准，并回写修正。

---

## 6. OpenCode 与 Oh-My-OpenAgent 在 Huayan 中的边界

OpenCode 是执行 Runtime 之一。Oh-My-OpenAgent 是 OpenCode 的协作增强层。

在启用 Oh-My-OpenAgent 时，Huayan 不再要求用户显式使用 OpenCode 原生 plan/build 作为操作入口，而采用以下抽象：

| Core 抽象 | Oh-My-OpenAgent 当前适配 |
|---|---|
| Planning Agent | Prometheus |
| Execution Agent | Atlas / Sisyphus / 受控 Hephaestus |
| Review Agent | Oracle / 专项 reviewer / PR review |
| Cost Gate | token-budget + Owner Gate |

约束：

1. Prometheus 计划不得替代 GitHub Issue / PR 回写。
2. `/start-work` 前必须确认任务已通过 Atomic Task Gate 或治理授权。
3. Ultrawork / Hephaestus 不得默认用于 Runtime、模型格式、协议链路、发布或依赖变更。
4. Team Mode 默认不作为 Huayan 核心代码开发入口；需要时必须经过 Owner Gate。
5. `.omo/` 下的计划和运行状态是工具输出，不是 canonical 规范源。

---

## 7. OpenGraph 当前不纳入核心链路

OpenGraph 当前不属于 Huayan AI Project OS 核心研发链路。

它不参与：

- Work Item。
- Spec。
- Plan。
- Execution。
- Review。
- Gate。
- Validation。

只有当 openhuayan.com 官网、发布页、文档站、链接预览、品牌传播存在真实需求时，才可作为 Publishing / Branding Adapter 另行评估。

在此之前，不得为了凑工具组合而把 OpenGraph 写入研发主流程。

---

## 8. Huayan Context Budget Profile

Huayan 继续使用 S/M/L/XL token-budget：

| Budget | Huayan 读取策略 |
|---|---|
| S | Context Pack + 当前 Issue / PR + 目标文件 |
| M | Context Pack + 相关源码或文档 + 当前 Issue / PR |
| L | Context Pack + 相关规范文档 + 相关源码 + 当前 Issue / PR |
| XL | 完整规范 + Issue 历史 + 相关源码 + Owner Gate |

任务入口不应承载完整长文。详细规格放 Spec，执行计划放 Plan，结果和证据放 PR / Record。

---

## 9. 迁移到其他项目的方法

从 Huayan 迁移 AI Project OS 经验时，不应复制 Huayan 的全部技术规则，而应复制：

1. Core 对象模型。
2. Gate 思想。
3. 工具适配器边界。
4. 权限模型。
5. 上下文预算。
6. 验证证据链。

然后为新项目重写：

- 项目定义。
- 技术主线。
- 事实源平台。
- Issue / Work Item 模板。
- CI / 本地验证方式。
- Owner Gate 触发条件。
- 许可证、安全和发布要求。

Huayan 经验可复用，但 Huayan Profile 不可原样套用到其他项目。
