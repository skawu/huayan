---
name: retrospective-bot
description: Facilitate Huayan project retrospectives with structured root cause analysis, action items, and governance improvement proposals.
---

## Purpose

提供结构化项目复盘流程，对生产事件、重大 Bug、流程阻塞或发布故障进行根因分析，产出可执行的改进行动项，并评估是否需要更新 AGENTS.md、Skills 或其他治理资产。

## When to use

- 发生生产级事件或严重 Bug 后。
- 发布延迟或被阻塞需要复盘。
- 流程瓶颈反复出现（如 PR Review 积压、CI 配额耗尽）。
- Issue 或 PR 中明确要求事后复盘。

## Inputs

- 事件描述或触发 Issue 编号。
- 相关 PR、构建日志、测试失败日志。
- 受影响组件/模块清单。
- 时间线（发生时间、发现时间、修复时间）。

## Outputs

- 结构化复盘报告（Markdown 格式），包含：
  - 事件摘要
  - 根因分析
  - 修复过程
  - 验证结果
  - 预防措施
  - 是否需要更新 AGENTS.md / Skills（若是，指明具体文件）
- 改进行动项清单（每项指定负责人、截止日期、关联 Issue）。
- 复盘报告证据路径：写入对应 Issue/PR 评论；需要版本化交付时使用 GitHub Release 或正式受控文档。

## Steps

1. **收集事实**：从 Issue、PR、日志、时间线中提取事件全貌，不依赖记忆。
2. **写摘要**：用 3-5 句话描述发生了什么、影响范围、持续时间。
3. **根因分析**：使用 5-Whys 或鱼骨图方法找出直接原因与系统原因。
4. **复盘修复**：描述修复方案、修复验证过程、回归测试结果。
5. **制定预防措施**：针对根因提出可执行的长期改进措施。
6. **评估治理更新**：检查是否需要更新 AGENTS.md、Skills、cmake 规则、或 CI 配置。
7. **回写结果**：将完整复盘报告写入关联 Issue 或指定归档路径。

## QA Scenarios

### Scenario: 某次提交导致 CI 构建失败但未被及时发现

- **Tool**: git log, GitHub Actions logs
- **Preconditions**: 提交 abc123 后 CI 失败，3 天后才被发现
- **Steps**:
  1. 提取 git log 中 abc123 到发现期间的提交
  2. 分析 CI 日志确认失败原因
  3. 用 5-Whys 分析为何 CI 失败未被及时感知
  4. 提出预防措施（如增加本地预检查步骤、CI 通知规则）
  5. 回写复盘结果到 Issue
- **Expected Result**: 根因明确，预防措施可执行，相关 AGENTS.md 或 Skill 更新建议已记录
- **Evidence**: 复盘报告 Markdown、改进项 Issue 链接

### Scenario: 发布前发现关键验收项遗漏

- **Tool**: 发布门禁文档对比
- **Preconditions**: 发布门禁文档中缺少 Runtime smoke test 验收项
- **Steps**:
  1. 对比发布门禁文档与实际验证步骤
  2. 分析遗漏的原因
  3. 更新发布门禁文档添加缺失项
  4. 评估是否需要更新 release-executor skill
- **Expected Result**: 发布门禁文档已补全，Skill 更新建议已记录
- **Evidence**: 发布门禁文档 diff、复盘报告
