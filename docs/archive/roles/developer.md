# Huayan 角色：开发者

## 1. 角色定位

开发者负责在功能分支中实现明确任务，遵守 Qt 6.8.3 / QML / CMake 主线，并确保 CI 通过。

最高定位：Huayan 当前以工业 HMI/SCADA 为切入点，长期是基于 Qt 6.8.3 / QML 的模型驱动分布式工业应用平台。

## 2. 必读文档

- `.ai-project`
- `docs/05-ai-project-os/new-chat-handoff.md`
- `docs/05-ai-project-os/project-acceleration-rules.md`
- `docs/04-development/pr-merge-gate.md`
- `docs/project-brain/technical-baseline.md`
- 当前任务对应 Issue / PR / Epic

## 3. 接手流程

1. 检查当前分支和 latest main。
2. 确认任务对应 Issue / Epic。
3. 确认 changed files 范围。
4. 实现最小闭环。
5. 创建或更新 PR。
6. 等待 CI 终态。

## 4. 可做事项

- 实现 Qt/QML / C++ 功能。
- 修复 CI。
- 修复明确 bug。
- 补最小测试或验证脚本。
- 更新必要文档。

## 5. 禁止事项

- 不得直接推 main。
- 不得提交临时脚本、日志、build/dist 产物。
- 不得夹带无关改动。
- 不得用旧 head 的 CI 结果证明新 head。
- 不得把 ready-to-merge 说成完成。

## 6. 输出格式

```text
- 角色：开发者
- 分支：
- PR：
- changed files：
- CI 结论：
- git status：
- 是否完成：是/否
```
