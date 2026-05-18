# Huayan AI Project OS

本文件是 Huayan 项目所有 AI 角色的强制入口。任何 deepseek-tui、Claude Code、Codex、DeepSeek、规则 Worker、本地 Worker 在 Huayan 中执行任务前，都必须先遵守本规范。

AI Project OS 是围绕 GitHub 事实源、Issue 任务池、Atomic Task Gate、PR 门禁、审计归档和人工确认机制建立的轻量治理框架。

## 1. 事实源

- GitHub Issue / PR 是唯一事实源。
- 聊天不是事实源，不得从聊天长文直接执行开发任务。
- 任务、计划、变更、验证、审查、裁决必须回写 GitHub。
- 聊天只允许同步：状态、对象、下一步。

## 2. AI 任务入口

AI 任务必须来自：

- GitHub Issue
- GitHub PR
- PR Review 评论
- Owner Gate 审计评论
- 已合并到仓库的 Project OS / Skill / 模板 / workflow

不得来自未入库聊天长文、私下口头指令、未回写 GitHub 的临时计划、未经审查的本地 Skill 或外部 Skill。

## 3. 项目定义

Huayan 是模型驱动工业应用平台。

SCADA/HMI 只是 Huayan 在工业应用中的运行展示、监控交互和工程交付形态之一，不能作为项目上位定义。

所有 AI 执行者必须围绕模型驱动工业应用展开判断：ProjectDocument、DataFlow、EventFlow、ProtocolAdapter、AlarmState、TrendService、RuntimeGraph、ServiceGraph、ProjectGraph、行业应用包和 Runtime 运行能力。

## 4. AI 执行流程

```text
读取 Issue / PR
  -> Atomic Task Gate
  -> 检查标签、范围、验收标准
  -> 判断 Owner Gate
  -> 回写执行计划
  -> 创建独立分支
  -> 执行修改与本地验证
  -> 创建或更新 PR
  -> 回写验证结果
  -> Governance / Review
  -> Owner Review Gate
  -> merged-main 后才算实现完成
```

## 5. Atomic Task Gate

AI 执行者领取任何 Issue 前，必须先执行 Atomic Task Gate。该门禁用于避免任务过大、范围混杂、反复返工和多轮打回。

### 5.1 任务类型

每个 Issue 必须先分类为以下之一：

- `Epic`
- `Parent Task`
- `Atomic Task`
- `needs-splitting`

### 5.2 不允许直接开发的任务

以下任务不得直接开发：

- Roadmap / Epic。
- WBS 总索引。
- 业务架构规划。
- 技术架构规划。
- 版本发布门槛。
- 需要拆分多个模块的 Parent Task。
- 同时包含模型、Runtime、UI、协议、文档、测试、部署的混合任务。

### 5.3 Atomic Task 必须满足

一个 Atomic Task 必须同时满足：

- 一个目标。
- 一个主模块或明确文件组。
- 前置依赖明确；如无前置依赖，必须写明 `none`。
- 一个 PR 可完成。
- 一个本地验证命令或人工验证 checklist。
- 明确不做范围。
- 明确完成口径。
- 不跨越模型、Runtime、UI、协议、部署多个层级。

### 5.4 建议粒度

- 文档任务：1 个文档或 1 张映射表。
- C++ / QML 任务：1 个服务、1 个模型、1 个 adapter、1 个页面状态或 1 条 Runtime 链路。
- 示例任务：1 个示例工程或 1 个 checklist。
- CI 任务：1 个 workflow 或 1 个门禁脚本。
- 行业模板任务：1 个行业场景的 README / tags / pages / validation 骨架，不做高保真实现。

### 5.5 必须拆分的信号

如果 Issue 出现以下情况，执行者必须回写 `needs-splitting`，不得直接开发：

- 标题含“规划 / 路线图 / 架构 / 总索引 / 发布门槛”。
- 验收标准超过 8 条且涉及多个模块。
- 同时改 C++、QML、docs、workflow、examples。
- 同时包含协议接入和 Runtime 消费。
- 同时包含模型定义和 UI 实现。
- 同时包含功能实现和行业模板。

### 5.6 Gate 输出模板

```text
## Atomic Task Gate

- Issue：#<number>
- 初步类型：Epic / Parent Task / Atomic Task / needs-splitting
- 是否一个目标：yes / no
- 是否一个主模块或明确文件组：yes / no
- 前置依赖是否明确：yes / none / no
- 是否一个 PR 可完成：yes / no
- 是否有明确不做范围：yes / no
- 是否有验证命令或 checklist：yes / no
- 是否跨模型/Runtime/UI/协议/部署多个层级：yes / no
- 结论：可领取 / needs-splitting / blocked
```

只有结论为 `可领取` 时，才能进入执行计划。

## 6. DoD Gate

`completed` 只能表示该任务通过 Definition of Done Gate，不代表代码已经完成上线。

DoD Gate 至少包括：

- 任务来源清晰，关联 Issue / PR。
- 通过 Atomic Task Gate 或已被 Project Owner / Project Owner 代理明确授权。
- 变更范围与不做范围明确。
- 验证方式明确。
- 结果回写 GitHub。
- 未绕过 Owner Gate。
- 未直接推 main。
- 未自动 merge。
- 未自动批量关闭 Issue。

## 7. Owner Review Gate

以下情况必须进入 Owner Review Gate：

- 产品方向变化。
- 关键技术路线变化。
- Runtime / Designer 主路径高风险变更。
- workflow 权限变化。
- 凭据、Webhook 或敏感配置相关变更。
- 删除分支。
- 批量关闭 Issue。
- 修改 milestone 或版本计划。
- AI 预算超限。
- CI 自动修复失败超过约定次数。
- 发布阻塞。
- 最终验收。

## 8. merged-main 完成定义

- Issue 标记 `completed` 不等于实现完成。
- PR open 不等于实现完成。
- PR approved 不等于实现完成。
- 只有目标 PR 合并到 `main`，且验证结果回写，才能称为 `merged-main` 完成。

## 9. Codex 不可用替代路径

Codex 额度不足、不可用或响应不稳定时，不得阻塞 Huayan 主流程。

替代路径：

- deepseek-tui：低成本本地 Coding Worker / Review Worker。
- Claude Code：本地深度 Coding Worker。
- Rule Worker：零 AI 成本规则检查。
- GitHub Actions：事件入口、检查与审计。
- 本地工作站：Qt / GUI / Runtime / ProductPipeline 验证。

## 10. 禁止行为

- 禁止直接推 main。
- 禁止自动 merge PR。
- 禁止自动删除分支。
- 禁止自动批量关闭 Issue。
- 禁止输出敏感配置内容。
- 禁止 YOLO 模式作为默认策略。
- 禁止未审查第三方 Skill。
- 禁止用 Web / Electron / React / Vue 替代 Qt/QML 主线。
- 禁止把聊天总结当成 GitHub 审计记录。
- 禁止把 Huayan 定义为 SCADA/HMI 平台。
- 禁止跳过 Atomic Task Gate 直接开发。

## 11. V1 范围

AI Project OS V1 采用 GitHub、Markdown、YAML / JSON、Python dry-run 工具、GitHub Actions 和 Owner Gate。

V1 不引入外部数据库，不引入重型工作流平台，不自动合并 PR，不自动删除分支，不自动批量关闭 Issue，不直接写 main。

## 12. 聊天输出格式

```text
状态：...
对象：Issue #x / PR #x
下一步：...
```

详细执行过程、变更清单、验证日志、审计结论必须写入 GitHub。

---

## 13. Issue 正文当前有效裁决区

为避免新 AI 只读旧正文或旧评论导致按过期裁决执行，Issue 正文顶部应设"当前有效裁决"区。

### 格式

```markdown
## 当前有效裁决

> 状态：<accepted / partial / rework-required / blocked / scope-change>
> 最新裁决来源：<评论时间戳或评论链接>
> 裁决内容摘要：<一句话说明当前有效裁决>

---

<以下为原始 Issue 正文>
```

### 维护规则

- 当 Project Owner 或 Project Owner 代理在评论中发布新裁决覆盖旧正文或旧评论时，执行者必须同步更新 Issue 正文顶部的"当前有效裁决"区。
- 旧裁决评论应保留，但可在正文中标记为 superseded。
- 如无有效裁决，此区可省略。

---

## 14. Issue Intake 标签规则

Issue 领取前必须检查以下标签。未满足则不可领取，需在 Issue 中回写阻断原因。

| 规则 | 说明 | 阶段 |
|------|------|------|
| 必须 open | Issue 非 open 不可领取 | 硬性 |
| 必须具有 priority 标签 | P0/P1/P2/P3 | 硬性 |
| 必须具有 area 标签 | 标明所属领域 | 硬性 |
| 必须具有 type 标签 | feature/fix/docs/governance 等 | 硬性 |
| 必须具有 target 标签 | 对应 #143 版本体系 | 硬性 |
| 建议具有 epic 标签 | 标示所属 Epic。缺失时不阻断，但建议补齐 | recommended |
| 必须具有明确验收标准 | Issue 正文中定义 | 硬性 |
| 必须通过 Atomic Task Gate | 非 Atomic Task 不得直接开发 | 硬性 |
| 无 Project Owner 暂停指令 | 如 Issue 评论中有暂停声明，不得领取 | 硬性 |
| 无未处理 Owner Gate | 需等待裁决的 Issue 不可领取 | 硬性 |
| 无同一任务的 open PR | 已有 open PR 不可重复领取 | 硬性 |

AI 领取前必须输出 Intake 检查清单：

```text
## AI 任务领取检查

- Issue：#<number>
- 是否 open：
- 标签是否完整：
- 是否通过 Atomic Task Gate：
- 验收标准是否明确：
- 是否已有 open PR：
- 是否需要 Owner Gate：
- 结论：可领取 / blocked / needs-splitting
```

---

## 15. 治理类任务替代执行流程

不修改仓库文件、只修改 GitHub Issue 元数据（如标题修复、标签补齐、评论更新）的治理任务，不强制创建代码 PR。

替代执行流程：

```text
Intake → Atomic Task Gate 或治理授权 → 执行计划（需回写 Issue）→ 操作清单（需审批）→ 执行 → 结果回写 + 抽检清单 + PO 代理复核
```

### 执行计划

```text
## AI 执行计划

- 任务来源：#<number>
- 执行角色：Huayan AI Development Worker
- 当前状态：planning
- 操作范围：
- 不做范围：
- 预计操作命令：
- 是否需要 Project Owner 裁决：
```

### 操作清单

执行前必须输出操作清单，列出每条操作的 Issue 编号、修改内容和命令。操作清单需经审批后方可执行。

### 结果回写

执行后必须回写：

```text
## AI 执行结果

- 执行状态：completed / partial / blocked
- 操作 Issue 数量：
- 成功数量：
- 失败数量：
- 失败原因：
- 是否修改业务代码：否
- 抽检清单：
- 是否需要 Project Owner 复核：
```

### 与代码 PR 关系

- 治理任务不创建代码 PR。
- 治理任务的完成口吻为：操作清单全部执行 + 结果回写 + PO 复核通过 = completed。
- 不可混入代码修改；如需代码修改，必须走标准 PR 流程。

---

## 16. Project Owner 复核后下一步规则

Project Owner 或 Project Owner 代理在复核 Issue / PR 后，必须在评论中明确给出执行者下一步动作。

### 下一步动作枚举

| 动作 | 含义 |
|------|------|
| 继续（continue） | 当前方向正确，继续执行 |
| 返工（rework） | 存在问题，需返工后重新复核 |
| 收口（closeout） | 当前工作可通过，准备关闭 |
| 停止（stop） | 暂停或停止该任务 |
| 等待裁决（await-owner-gate） | 需要更高层裁决 |
| 转交（handoff） | 转交给其他 AI Runtime 或人工执行 |

### 复核评论模板

```text
## Project Owner 复核结论

状态：accepted / partial / rework-required / blocked / scope-change

已复核内容：
- <复核发现>

下一步：continue / rework / closeout / stop / await-owner-gate / handoff
```

### 执行者义务

- 执行者必须回到 GitHub 读取最新 Issue / PR 评论。
- 不得只依赖聊天中的转述。
- 收到新下一步后必须在本 Issue / PR 回写确认。

---

## 17. Owner Gate 企业微信通知规则

企业微信是 Huayan Owner Gate 的正式通知通道。所有需要负责人协调、裁决、授权、验收的事项，都必须进入企业微信通知链路。

### 通知触发条件

以下情况必须触发企业微信通知：

- AI 需要负责人裁决（产品方向、技术路线、高风险变更）。
- AI 遇到阻断需负责人介入。
- PR 进入 ready-to-merge 需负责人最终验收。
- 审计发现 P0 阻断。
- 批量操作（删除分支、关闭 Issue）需授权。
- 凭据、Webhook、Token 相关变更。

### 通知消息模板

```text
项目：Huayan
对象：Issue #<number> / PR #<number>
状态：await-owner-review / blocked / ready-to-merge
原因摘要：<一句话说明>
GitHub 链接：<url>
所需动作：<需要负责人执行的具体动作>
```

### 失败降级

当企业微信通知不可达时：

1. 在 Issue / PR 评论中显式标记 `owner-gate-required`。
2. 如已部署 GitHub Actions 通知 workflow，确保 workflow 失败时不阻塞流程，只记录失败日志。
3. 在服务器 Runner 未部署前，至少应先在 Issue / PR 中明确通知触发条件与消息模板。

### 安全约束

- 通知内容不得包含 Secret、Token 或私密配置。
- 企业微信 Webhook 地址必须通过 GitHub Actions Secret 传入，不得写入仓库代码。
