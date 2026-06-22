# Huayan Skills Registry

> Status: active
> Language: CN
> Maintainer: Project Owner
> Applies to: `.agents/skills/*/SKILL.md`
> Last updated: 2026-06-17

本文定义 Huayan / OpenHuayan AI Project OS 在 3O 工作体系下使用的 Skills 基线。

Skills 用于约束 AI Agent 的任务接手、计划、代码实现、Git 操作、验证、PR 交付、复核和人工裁决边界。Skills 不授予 Agent 越权执行权限；所有事实源、执行结论、验证证据和人工裁决均以 GitHub Issue / PR 为准。

---

## 1. 3O 工作体系

Huayan 使用 OpenSpec、OpenCode、Oh-My-OpenAgent / OMO 形成 3O 工作体系。

| 角色 | 主要职责 | Skills 作用 |
|---|---|---|
| OpenSpec | 需求澄清、规格表达、任务拆分、验收标准 | 提供任务接手和计划输入。 |
| OpenCode | 在授权任务分支上完成代码或文档修改 | 受 coding、git-flow、validation、github-pr-flow 约束。 |
| Oh-My-OpenAgent / OMO | 流程组织、复核、回写、上下文管理 | 受 planning、code-review、owner-gate、context-pruning 约束。 |

3O 体系下，默认执行链只加载必要 Skill；其他辅助能力仅在 Issue / PR 明确需要时使用。

---

## 2. 默认执行链

默认执行链用于日常 AI 开发闭环，覆盖任务接手、计划、分支、实现、验证、PR、复核和人工裁决。

| 顺序 | Skill | 作用 | 执行权限 | 证据要求 |
|---|---|---|---|---|
| 1 | task-intake | 判断任务是否清楚、是否可执行、是否需要拆分、是否需要 Owner Gate。 | no | Issue intake comment |
| 2 | owner-gate | 处理安全、许可证、外部依赖、架构、发布等人工裁决。 | manual-only | Owner Gate record |
| 3 | planning | 形成执行计划、范围、依赖、验收标准和验证路径。 | no | Plan comment |
| 4 | git-flow | 约束 branch、commit、push、sync、conflict、non-fast-forward、force-push、cleanup handoff。 | yes-scoped | Branch / commit evidence |
| 5 | coding | 在授权范围内完成代码或文档修改。 | yes-scoped | Diff + implementation summary |
| 6 | validation | 执行验证规则、本地验证、失败分类、NOT-RUN 说明和证据回写。 | yes-scoped | Validation report |
| 7 | github-pr-flow | 创建或更新 PR，维护 PR body，关联 Issue，回写验证证据。 | no | PR body + Issue write-back |
| 8 | code-review | 对 PR 范围进行复核，覆盖安全、Qt/QML/CMake、CI workflow 和验收标准。 | no | Review comment |
| 9 | qt-cmake-qml-debug | 处理 Huayan Qt / QML / CMake 构建和运行问题。 | yes-scoped | Build / runtime evidence |
| 10 | context-pruning | 控制上下文加载范围，保留必要事实源和验证证据。 | no | Context summary |

默认执行链中的任意写操作均不得直接作用于 `main`。进入 `main` 的唯一方式是经过授权任务分支、验证证据、PR 复核和人工合并。

---

## 3. 默认 Skills 职责

### 3.1 task-intake

`task-intake` 用于接手 GitHub Issue 前的任务判断。

职责：

- 判断 Issue 是否有明确目标。
- 判断任务是否适合一次分支和一次 PR 完成。
- 判断任务是否需要拆分。
- 判断任务是否需要 Owner Gate。
- 判断任务是否适合进入 OpenCode 执行。

边界：

- 不修改代码。
- 不创建实现分支。
- 不替代 Owner Gate。
- 不从聊天记录补全缺失验收标准。

### 3.2 owner-gate

`owner-gate` 用于记录和执行 Project Owner / PO 的人工裁决。

触发条件：

- 涉及凭据、密钥、生产配置、客户数据。
- 涉及外部服务、webhook、MCP、第三方 API。
- 涉及许可证兼容性。
- 涉及架构核心模块、发布、`main` 保护、force-push。

边界：

- Agent 不得自行批准 Owner Gate。
- Agent 不得伪造授权记录。
- 未完成 Owner Gate 时不得推进受阻事项。

### 3.3 planning

`planning` 用于把已接手任务形成可执行计划。

职责：

- 明确任务范围。
- 明确不做范围。
- 明确依赖关系。
- 明确验证路径。
- 明确 Owner Gate 触发点。
- 明确 PR 交付标准。

边界：

- planning 不等于批准执行。
- planning 不直接修改代码。
- planning 不把 `.omo`、聊天记录或临时草稿作为正式事实源。

### 3.4 git-flow

`git-flow` 用于约束 Huayan 项目的 Git 操作流程。

职责：

- 创建和识别任务分支。
- 检查当前分支是否安全。
- 检查 staged diff 和工作区状态。
- 生成符合规范的 commit message。
- 限制 push、rebase、merge、force-push、reset、tag 等高风险操作。
- 对 conflict、non-fast-forward、remote ahead、保护分支等情况停止并回写。
- 在安全条件满足时处理已完成分支的清理建议或交接。

边界：

- 不直接 push `main`。
- 不在 `main` 上 commit、merge、rebase、reset、tag。
- 不 force-push，除非 Owner Gate 明确授权具体分支和原因。
- 不删除 open PR 使用的分支。
- 不绕过 PR review。

### 3.5 coding

`coding` 用于在授权任务范围内完成代码或文档修改。

职责：

- 修改 C++、QML、CMake、文档或配置文件。
- 遵守 Huayan 项目代码风格和 Qt/QML/CMake 约定。
- 保持最小必要变更。
- 不扩大 Issue / PR 范围。
- 不引入不兼容许可证依赖。

边界：

- 不处理 Git 流程。
- 不处理 PR 生命周期。
- 不在 `main` 上编辑文件。
- 不删除日志、测试、断言或错误处理来掩盖失败。

### 3.6 validation

`validation` 用于验证任务结果并形成可追溯证据。

职责：

- 根据任务类型确定最低验证集。
- 执行构建、测试、编码检查、diff 检查、smoke 或 UI 验证。
- 记录命令、exit code、结果和失败分类。
- 对无法运行的验证记录 NOT-RUN 原因。
- 将验证证据回写到 GitHub Issue / PR。

失败分类：

- code-failure
- environment-failure
- ci-baseline-failure
- encoding-failure
- not-run

边界：

- 不伪造 PASS。
- 不跳过必须验证项。
- 不把 CI 结果当作本地验证的替代，除非任务明确允许。
- 不修改测试或脚本来掩盖失败。

### 3.7 github-pr-flow

`github-pr-flow` 用于管理 GitHub PR 交付流程。

职责：

- 创建或更新 PR。
- 维护 PR body。
- 关联 GitHub Issue。
- 写入变更摘要、验证证据、Owner Gate 状态、风险说明。
- 回写 Issue。
- 请求 review 或标记阻塞状态。

边界：

- 不自行合并 PR。
- 不自动关闭 Issue。
- 不绕过 review。
- 不创建无关联 Issue 的 PR。
- 不在验证缺失时声明 ready-for-review。

### 3.8 code-review

`code-review` 用于合并前复核 PR 范围内的变更。

职责：

- 检查变更是否符合 Issue 范围。
- 检查是否存在无关变更。
- 检查测试和验证证据是否充分。
- 检查安全风险、凭据泄露、路径泄露、配置泄露。
- 检查 Qt/QML/CMake 注册链路。
- 检查 CI workflow 权限、runner、secrets 和触发条件。

边界：

- 不修改代码。
- 不合并 PR。
- 不批准 Owner Gate。
- 不扩大 review 范围到无关历史问题。

### 3.9 qt-cmake-qml-debug

`qt-cmake-qml-debug` 用于 Huayan Qt / QML / CMake 专项问题定位。

职责：

- 分析 CMake 配置和构建错误。
- 检查 QML import path。
- 检查 `resources.qrc` 和 `qmldir` 注册。
- 检查 Runtime / Designer 启动链路。
- 分析 QML warning、白屏、rootObjects 为空、fallback page 未加载等问题。

边界：

- 不删除失败用例。
- 不忽略 QML warning。
- 不绕过 `resources.qrc` 或 `qmldir` 注册。
- 不用临时路径或硬编码掩盖加载问题。

### 3.10 context-pruning

`context-pruning` 用于控制 Agent 加载上下文的范围。

职责：

- 只加载当前任务必需的 Issue、PR、文件、规范和验证证据。
- 防止加载无关旧 Issue、旧 PR、归档材料或历史聊天。
- 保证 GitHub 事实源、验证证据、分支状态和 PR 状态不被裁剪掉。

边界：

- 不用压缩上下文作为跳过验证的理由。
- 不用历史聊天替代 GitHub 事实源。
- 不改变事实含义。

---

## 4. 按需辅助 Skills

按需辅助 Skills 不进入默认执行链，仅在 GitHub Issue / PR 明确需要时使用。

| Skill | 作用 | 触发条件 | 边界 |
|---|---|---|---|
| audit | 对交付结果、流程和风险进行审计。 | 需要后置审计或风险报告。 | 不裁决、不合并、不关闭。 |
| issue-gardener | 维护 Issue 元数据一致性。 | 需要 label、milestone、assignee 建议或授权修改。 | 默认只建议，不擅自修改。 |
| light-omo-workflow | 组织轻量 3O 工作流。 | 明确需要 OMO 协同组织。 | 不启用高自治，不自动合并。 |
| omo-review | 使用 OMO 角色进行受控复核。 | 明确需要多角色复核。 | 不替代 Owner Gate。 |
| release-executor | 执行发布检查清单。 | 发布任务。 | manual-only，不自动 tag / release。 |
| repo-cartographer | 梳理仓库结构和模块地图。 | 新 Agent 接手或架构梳理。 | 不覆盖架构事实源。 |
| spec-aligner | 对齐规格、Issue 和实现范围。 | 规格、Issue、实现存在偏差。 | 只输出对齐建议。 |
| docs-migration | 执行明确范围的文档迁移。 | 文档结构调整或链接迁移。 | 不改写规范事实含义。 |
| ui-ux-pro-max | 生成 Huayan 工业 UI/UX 设计输出。 | Qt/QML 工业 UI/UX 任务。 | 必须绑定素材授权和 Huayan 技术栈。 |
| evidence-capture | 采集截图、录屏和演示证据。 | UI、发布、复核、演示任务。 | 必须脱敏，不提交敏感信息。 |

---

## 5. 通用边界

所有 Skills 均必须遵守以下边界：

1. 不直接写 `main`。
2. 不自动合并 PR。
3. 不自动关闭 Issue。
4. 不伪造验证证据。
5. 不绕过 Owner Gate。
6. 不把聊天记录当作正式事实源。
7. 不把 `.omo` 过程输出当作长期事实源。
8. 不引入未经批准的外部依赖、MCP、webhook 或自动化链路。
9. 不删除日志、测试、断言或错误处理来掩盖失败。
10. 不扩大 Issue / PR 范围。

---

## 6. Skill 文档格式

每个 `SKILL.md` 必须包含以下章节：

```text
---
name: <skill-name>
description: <one sentence capability and boundary>
---

# <skill-name>

## Purpose
## When to use
## Inputs
## Outputs
## Steps
## Validation
## GitHub write-back
## Forbidden
## Stop conditions
## 3O alignment
## Examples / QA scenarios
```

章节要求：

- `Purpose`：说明 Skill 的目标和不负责事项。
- `When to use`：说明触发条件。
- `Inputs`：说明事实源和输入材料。
- `Outputs`：说明产出和证据位置。
- `Steps`：说明执行顺序。
- `Validation`：说明如何判断结果可信。
- `GitHub write-back`：说明哪些内容必须写回 Issue / PR。
- `Forbidden`：说明禁止行为。
- `Stop conditions`：说明必须停止并回写的条件。
- `3O alignment`：说明该 Skill 与 OpenSpec、OpenCode、OMO 的关系。
- `Examples / QA scenarios`：说明典型正确和错误场景。

---

## 7. 更新规则

1. 新增、删除、改名 Skill 时，必须同步更新本 Registry 和 `.agents/README.md`。
2. 修改默认执行链、按需辅助 Skills、风险边界或 Owner Gate 要求时，必须通过 PR。
3. 引入外部 Skill Pack 时，必须先完成安全、许可证、适配范围和 Owner Gate 审查。
4. Registry 与 `.agents/skills/` 目录不一致时，必须优先修正不一致。
5. Skills 的最终产出和验证证据必须能追溯到 GitHub Issue / PR。
