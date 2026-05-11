# Huayan 角色对话记录与追溯规则

## 1. 目标

Huayan 是 AI 工程项目。为了避免项目跑偏后无法追溯原因，并评估不同角色和执行者的效率，项目需要对关键角色对话、任务指令、回复结果和执行结论进行结构化记录。

本规则用于建立：

- 项目过程追溯
- 角色责任边界
- AI 执行质量评估
- 偏差来源分析
- 任务效率复盘
- 多 AI 协同审计

## 2. 基本原则

1. GitHub 仍是事实源，角色对话记录是过程审计材料。
2. 记录重点是决策、指令、回复、结果和偏差，不记录无关闲聊。
3. 记录必须中文为主。
4. 记录不得包含私人信息、宿主机环境、账号信息、本地路径、桌面截图或无关内容。
5. 记录不得替代 Issue / PR / CI / main 状态。
6. 记录应服务于复盘和纠偏，而不是制造额外流程负担。

## 3. 适用角色

需要记录的角色包括：

- Project Owner / 项目负责人
- Product Manager / 产品经理
- UI/UX Designer / UI/UX 设计师
- Architect / 架构师
- Developer / 开发者
- Reviewer / 评审者
- Release Manager / 发布负责人

## 4. 记录目录

统一目录：

```text
docs/records/
  project-owner/
  product-manager/
  uiux-designer/
  architect/
  developer/
  reviewer/
  release-manager/
```

建议按日期或主题创建记录文件：

```text
docs/records/<role>/YYYY-MM-DD-<topic>.md
```

示例：

```text
docs/records/project-owner/2026-05-11-dataflow-closeout.md
docs/records/uiux-designer/2026-05-11-runtime-visual-system.md
docs/records/developer/2026-05-11-eventflow-batch-b.md
```

## 5. 单条记录模板

```markdown
# <日期> <角色> <主题>

## 1. 基本信息

- 日期：YYYY-MM-DD
- 角色：
- 执行者 / AI：
- 关联 Epic：
- 关联 Issue：
- 关联 PR：
- 关联 commit：

## 2. 输入摘要

记录用户、负责人或上游角色给出的关键指令。

## 3. 输出摘要

记录该角色给出的关键回复、方案、任务单或执行结果。

## 4. 执行结果

- 是否产生 PR / Issue / commit：
- CI 状态：
- GUI 验收：
- 是否 merged-main：
- 是否仍有阻塞：

## 5. 偏差判断

- 是否偏离项目定位：是 / 否
- 是否偏离 Qt/QML 技术路线：是 / 否
- 是否违反 open PR ≤ 2：是 / 否
- 是否误报完成：是 / 否
- 是否产生分支/文件污染：是 / 否

## 6. 效率评价

- 响应是否完整：高 / 中 / 低
- 是否减少用户调度成本：是 / 否
- 是否需要返工：是 / 否
- 主要耗时点：

## 7. 复盘结论

记录本轮值得保留的经验、需要修正的问题和后续建议。
```

## 6. 必须记录的情况

以下情况必须记录：

1. 重大项目裁决。
2. Epic / Batch 启动或完成。
3. PR 被合并、打回、关闭或重建。
4. AI 或执行者明显跑偏。
5. 发生 CI、分支、Issue、GUI 验收重大问题。
6. 用户明确纠偏或修改项目规则。
7. 多角色协作结果对主线产生影响。

## 7. 可不记录的情况

以下情况可不单独记录：

1. 简单状态查询。
2. 无实际决策的闲聊。
3. 已在 PR 描述完整记录的小型变更。
4. 临时分析但未形成任务、PR 或决策的内容。

## 8. 禁止记录的内容

禁止写入：

- 用户私人信息。
- 执行者宿主机用户名、路径、桌面内容。
- 聊天平台账号信息。
- 密钥、Token、凭证。
- 与 Huayan 无关的截图或日志。
- 无授权的第三方信息。

## 9. 与 GitHub 事实源的关系

角色对话记录不是事实源。判断项目状态时优先级仍为：

```text
GitHub open PR / open Issue
origin/main 最新状态
current-state.md
new-chat-handoff.md
role conversation records
```

记录用于解释“为什么这么做”和“谁导致了偏差”，不用于覆盖 GitHub 事实。

## 10. 使用方式

每次重大 Batch 完成后，Project Owner 或对应角色应补充一条记录。若多个 AI 参与，可由 Project System Owner 汇总成一条跨角色记录。

记录文件本身应通过 PR 合并进入 main。未 merged-main 的记录不得视为正式项目记忆。
