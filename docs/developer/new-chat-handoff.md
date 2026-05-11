# Huayan 新聊天接手手册

> 版本：V1.6
> 最后更新：2026-05-11

---

## 1. 一句话定位

Huayan 当前以工业 HMI/SCADA 为切入点，但长期定位不是普通 SCADA，而是：

**基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。**

## 2. 最高执行规则

任何 AI / 执行者不得将 Huayan 简化定义为：

- “SCADA 页面项目”
- “监控面板项目”
- “工业页面原型工程”

统一口径必须是：

**SCADA 是入口形态，模型驱动分布式工业应用平台是长期定位。**

## 3. GitHub 是事实源

当前项目执行系统要求：

- open PR 来自 GitHub
- open Issue 来自 GitHub
- latest main 来自 Git commit
- CI 状态来自 GitHub Actions
- remote branches 来自 GitHub branch 状态

AI 不应只依赖聊天历史。

## 4. AI Batch Governance

Huayan 默认采用：

```text
先审查、后方案、再集中确认、最后批量执行
```

规则：

- AI 默认先读取、分析、审查。
- GitHub 写操作必须先形成 Batch 清单。
- 用户一次性确认后，再集中执行。
- 禁止分析过程中零散创建 Issue / PR / comment。
- 执行完成后必须统一汇报结果。

## 5. AI Traceability Engineering

Huayan 已进入：

```text
AI Traceability Engineering
```

关键角色的：

- 对话
- 任务
- 裁决
- 回复
- PR 结果
- CI 结果
- 偏差修正

都可能进入：

```text
docs/records/
```

用于：

- 追溯项目跑偏原因
- 分析角色效率
- 分析 AI 协同质量
- 判断返工来源
- 保留长期项目记忆

禁止记录：

- 私人信息
- 宿主机环境
- 本地路径
- 无关截图
- Token / 密钥

## 6. 必读顺序

新聊天先读：

1. `docs/project-brain/project-constitution.md`
2. `docs/project-brain/vision.md`
3. `docs/project-brain/technical-baseline.md`
4. `docs/project-brain/current-state.md`
5. `docs/project-brain/governance.md`
6. `docs/developer/project-acceleration-rules.md`
7. `docs/developer/role-based-ai-onboarding.md`
8. `docs/developer/ai-engineering-automation.md`
9. `docs/developer/project-operating-system.md`
10. 当前任务关联的 `docs/epics/*.md`
11. 当前 open PR / open Issue / workflow 状态

## 7. 接手流程

收到任务后：

1. 读取 `current-state.md`
2. 检查 open PR
3. 检查 open Issue
4. 检查 latest main
5. 判断当前 Epic
6. 判断任务状态：drafted / reviewing / ready-to-merge / merged-main / closed
7. 检查是否触发 PR Batch Review
8. 建立执行计划

## 8. 完成定义

Huayan 只承认：

```text
merged-main = 完成
```

CI success、ready-to-merge、open PR 都不是完成。
