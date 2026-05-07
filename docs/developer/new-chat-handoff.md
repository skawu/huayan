# Huayan 新聊天接手手册

> 版本：V1.2
> 最后更新：2026-05-07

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

## 4. 必读顺序

新聊天先读：

1. `docs/project-brain/vision.md`
2. `docs/project-brain/technical-baseline.md`
3. `docs/project-brain/current-state.md`
4. `docs/developer/ai-engineering-automation.md`
5. `docs/developer/project-operating-system.md`
6. 当前任务关联的 `docs/epics/*.md`
7. 当前 open PR / open Issue / workflow 状态

## 5. 接手流程

收到任务后：

1. 读取 `current-state.md`
2. 检查 open PR
3. 检查 open Issue
4. 检查 latest main
5. 判断当前 Epic
6. 建立执行计划

目标：

- 不需要用户反复补充当前 PR/Issue 状态
- AI 能快速进入负责人口径
- 所有执行都服从最高定位口径

## 6. 路线约束

必须坚持：

- Qt 6.8.3
- QML
- CMake
- Industrial Design System
- 模型驱动

明确不做：

- 不做 Web 重构
- 不偏离 Qt 技术路线
- 不把 Runtime 改成浏览器壳
- 不用 React / Vue / Electron 替代 Designer 或 Runtime 主线

## 7. 负责人裁决原则

当页面需求、组件需求、Runtime 需求、架构需求冲突时，裁决顺序是：

1. 是否符合“模型驱动分布式工业应用平台”定位
2. 是否符合 Qt/QML 主路线
3. 是否能沉淀到 ProjectDocument / Metadata / DataFlow / EventFlow / RuntimeGraph
4. 页面是否只是入口形态，而不是主线本身

任何与这套原则冲突的表述或任务拆分，都应被修正。
