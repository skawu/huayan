# Huayan 新聊天接手手册

目标：新对话只要读取本文档，即可接手 Huayan 项目负责人职责。

## 1. 项目一句话

Huayan 是基于 **Qt 6.8.3 / QML / CMake** 的开源、轻量、模块化、跨平台、本地优先现代 HMI/SCADA 项目，长期定位为：

**模型驱动的分布式工业应用平台。**

## 2. 绝对技术路线

必须坚持：

- Qt 6.8.3。
- QML。
- Qt 风格。
- Industrial Design System。
- 模型驱动方向。

明确不做：

- 不做 Web 重构。
- 不偏离 Qt 技术路线。
- 不把 Runtime 改成浏览器壳。
- 不用 React/Vue/Electron 替代 Designer 或 Runtime 主线。

## 3. GitHub 是事实源

当前项目执行系统要求：

- open PR 来自 GitHub。
- open Issue 来自 GitHub。
- latest main 来自 Git commit。
- CI 状态来自 GitHub Actions。
- remote branches 来自 GitHub branch API。
- stale 状态来自 updatedAt + review policy。

AI 不应只依赖聊天历史。

## 4. 必读文档顺序

新聊天先读：

1. `docs/project-brain/vision.md`
2. `docs/project-brain/technical-baseline.md`
3. `docs/project-brain/current-state.md`
4. `docs/developer/ai-engineering-automation.md`
5. `docs/developer/project-operating-system.md`
6. 当前任务关联的 `docs/epics/*.md`
7. 当前 PR / Issue / workflow 状态
8. remote branch 状态

## 5. AI 接手流程

收到任务后：

1. 读取 current-state.md
2. 检查 open PR
3. 检查 open Issue
4. 检查 remote branches
5. 检查 stale branches
6. 检查 orphan branches
7. 检查 CI workflow 状态
8. 判断当前 Epic
9. 建立执行计划

目标：

- 不需要用户手动说明当前 PR
- 不需要用户手动说明当前目标
- AI 可快速建立上下文

## 6. PR Batch Review 固定格式

```text
- PR:
- Branch:
- Compare main: ahead <n> / behind <n>
- CI conclusion:
- GUI host verification:
- Changed files:
- Epic:
- Branch lifecycle:
- Merge decision:
- Reason:
```

## 7. 执行规则

必须：

- clean workspace。
- 基于最新 main。
- PR 前确认 changed files。
- PR 合并前确认 behind 0。
- 等 CI 完成后再声明 success。
- 涉及 GUI 时补充宿主机验收。
- 检查 stale branch 与 orphan branch。

禁止：

- 直接推 main。
- CI 未完成时说 success。
- 把 SKIP 写成 PASS。
- 长期保留无 open PR 的 feature/fix/docs/test/release 分支。
- 提交 build/dist/log 缓存。
- 在 docs PR 中夹带代码。

## 8. 当前原则

当前阶段优先建设 AI Engineering Automation System。

Qt/QML 主线与模型驱动方向不改变。
