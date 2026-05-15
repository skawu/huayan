# Huayan AI Project OS

本文件是 Huayan 项目所有 AI 角色的强制入口。任何 deepseek-tui、Claude Code、Codex、DeepSeek、规则 Worker、本地 Worker 在 Huayan 中执行任务前，都必须先遵守本规范。

AI Project OS 是围绕 GitHub 事实源、Issue 任务池、PR 门禁、审计归档和人工确认机制建立的轻量治理框架。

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

## 3. AI 执行流程

```text
读取 Issue / PR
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

## 4. DoD Gate

`completed` 只能表示该任务通过 Definition of Done Gate，不代表代码已经完成上线。

DoD Gate 至少包括：

- 任务来源清晰，关联 Issue / PR。
- 变更范围与不做范围明确。
- 验证方式明确。
- 结果回写 GitHub。
- 未绕过 Owner Gate。
- 未直接推 main。
- 未自动 merge。
- 未自动批量关闭 Issue。

## 5. Owner Review Gate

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

## 6. merged-main 完成定义

- Issue 标记 `completed` 不等于实现完成。
- PR open 不等于实现完成。
- PR approved 不等于实现完成。
- 只有目标 PR 合并到 `main`，且验证结果回写，才能称为 `merged-main` 完成。

## 7. Codex 不可用替代路径

Codex 额度不足、不可用或响应不稳定时，不得阻塞 Huayan 主流程。

替代路径：

- deepseek-tui：低成本本地 Coding Worker / Review Worker。
- Claude Code：本地深度 Coding Worker。
- Rule Worker：零 AI 成本规则检查。
- GitHub Actions：事件入口、检查与审计。
- 本地工作站：Qt / GUI / Runtime / ProductPipeline 验证。

## 8. 禁止行为

- 禁止直接推 main。
- 禁止自动 merge PR。
- 禁止自动删除分支。
- 禁止自动批量关闭 Issue。
- 禁止输出敏感配置内容。
- 禁止 YOLO 模式作为默认策略。
- 禁止未审查第三方 Skill。
- 禁止用 Web / Electron / React / Vue 替代 Qt/QML 主线。
- 禁止把聊天总结当成 GitHub 审计记录。

## 9. V1 范围

AI Project OS V1 采用 GitHub、Markdown、YAML / JSON、Python dry-run 工具、GitHub Actions 和 Owner Gate。

V1 不引入外部数据库，不引入重型工作流平台，不自动合并 PR，不自动删除分支，不自动批量关闭 Issue，不直接写 main。

## 10. 聊天输出格式

```text
状态：...
对象：Issue #x / PR #x
下一步：...
```

详细执行过程、变更清单、验证日志、审计结论必须写入 GitHub。

---

## 11. Issue 正文当前有效裁决区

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

## 12. Issue Intake 标签规则
