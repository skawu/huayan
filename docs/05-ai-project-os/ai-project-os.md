# Huayan AI Project OS

本文件是 Huayan 项目所有 AI 角色的强制入口。任何 deepseek-tui、Claude Code、Codex、DeepSeek、规则 Worker、本地 Worker 在 Huayan 中执行任务前，都必须先遵守本规范。

AI Project OS 是围绕 GitHub 事实源、Issue 任务池、PR 门禁、审计归档、本地验证、源分支清理和人工确认机制建立的轻量治理框架。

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

## 3. 强制补充规范

以下规范是本文件的强制组成部分：

- `docs/05-ai-project-os/atomic-task-local-validation-branch-cleanup.md`

该规范明确：

- Huayan 是模型驱动工业应用平台，不是 SCADA/HMI 平台。
- 只有 Atomic Task 可以直接开发。
- 在项目未定版开源前，GitHub Actions 不作为唯一硬门禁。
- PR 必须优先提供本地构建、CTest、smoke 或人工 checklist 结果。
- Actions 失败必须分类为 `quota-limited`、`ci-baseline-failure`、`environment-failure` 或 `code-failure`。
- PR merged-main 后源分支必须删除；缺少源分支删除，不得 completed。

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
  -> 回写本地验证结果
  -> Review / Owner Gate
  -> merged-main
  -> source branch deleted
  -> completed
```

## 5. DoD Gate

`completed` 只能表示该任务通过 Definition of Done Gate，不代表代码已经完成上线。

DoD Gate 至少包括：

- 任务来源清晰，关联 Issue / PR。
- 通过 Atomic Task Gate 或已被 Project Owner / Project Owner 代理明确授权。
- 变更范围与不做范围明确。
- 本地验证方式明确，结果已回写。
- Actions 失败已分类；不得把额度失败等同代码失败。
- 结果回写 GitHub。
- 未绕过 Owner Gate。
- 未直接推 main。
- 未自动 merge。
- 未自动批量关闭 Issue。
- PR merged-main 后源分支已删除。

## 6. Owner Review Gate

以下情况必须进入 Owner Review Gate：

- 产品方向变化。
- 关键技术路线变化。
- Runtime / Designer 主路径高风险变更。
- workflow 权限变化。
- 凭据、Webhook 或敏感配置相关变更。
- 删除未合并分支或批量删除分支。
- 批量关闭 Issue。
- 修改 milestone 或版本计划。
- AI 预算超限。
- 发布阻塞。
- 最终验收。

## 7. merged-main 完成定义

- Issue 标记 `completed` 不等于实现完成。
- PR open 不等于实现完成。
- PR approved 不等于实现完成。
- PR merged-main 也不单独等于 completed。
- 只有目标 PR 合并到 `main`、验证结果回写、源分支删除后，才能称为 completed。

## 8. Codex 不可用替代路径

Codex 额度不足、不可用或响应不稳定时，不得阻塞 Huayan 主流程。

替代路径：

- deepseek-tui：低成本本地 Coding Worker / Review Worker。
- Claude Code：本地深度 Coding Worker。
- Rule Worker：零 AI 成本规则检查。
- 本地工作站：Qt / GUI / Runtime / ProductPipeline 验证。
- GitHub Actions：可作为辅助信号，但当前私有仓库额度受限，不是唯一硬门禁。

## 9. 禁止行为

- 禁止直接推 main。
- 禁止自动 merge PR。
- 禁止自动删除未合并分支。
- 禁止合并后遗留源分支且不创建清理任务。
- 禁止自动批量关闭 Issue。
- 禁止输出敏感配置内容。
- 禁止 YOLO 模式作为默认策略。
- 禁止未审查第三方 Skill。
- 禁止用 Web / Electron / React / Vue 替代 Qt/QML 主线。
- 禁止把聊天总结当成 GitHub 审计记录。
- 禁止把 Huayan 定义为 SCADA/HMI 平台。

## 10. V1 范围

AI Project OS V1 采用 GitHub、Markdown、YAML / JSON、Python dry-run 工具、本地验证、GitHub Actions 辅助信号和 Owner Gate。

V1 不引入外部数据库，不引入重型工作流平台，不自动合并 PR，不自动删除未合并分支，不自动批量关闭 Issue，不直接写 main。

## 11. 聊天输出格式

```text
状态：...
对象：Issue #x / PR #x
下一步：...
```

详细执行过程、变更清单、验证日志、审计结论必须写入 GitHub。

---

## 12. Issue 正文当前有效裁决区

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

## 13. Issue Intake 标签规则

Issue 领取前必须检查以下标签。未满足则不可领取，需在 Issue 中回写阻断原因。

| 规则 | 说明 | 阶段 |
|------|------|------|
| 必须 open | Issue 非 open 不可领取 | 硬性 |
| 必须具有 priority 标签 | P0/P1/P2/P3 | 硬性 |
| 必须具有 area 标签 | 标明所属领域 | 硬性 |
| 必须具有 type 标签 | feature/fix/docs/governance 等 | 硬性 |
| 必须具有 target 标签 | 对应版本体系 | 硬性 |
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

## 14. 治理类任务替代执行流程

不修改仓库文件、只修改 GitHub Issue 元数据（如标题修复、标签补齐、评论更新）的治理任务，不强制创建代码 PR。

替代执行流程：

```text
Intake → Atomic Task Gate 或治理授权 → 执行计划（需回写 Issue）→ 操作清单（需审批）→ 执行 → 结果回写 + 抽检清单 + PO 代理复核
```

不可混入代码修改；如需代码修改，必须走标准 PR 流程。

---

## 15. Project Owner 复核后下一步规则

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

---

## 16. Owner Gate 企业微信通知规则

企业微信是 Huayan Owner Gate 的正式通知通道。所有需要负责人协调、裁决、授权、验收的事项，都必须进入企业微信通知链路。

通知内容不得包含 Secret、Token 或私密配置。企业微信 Webhook 地址必须通过 GitHub Actions Secret 传入，不得写入仓库代码。
