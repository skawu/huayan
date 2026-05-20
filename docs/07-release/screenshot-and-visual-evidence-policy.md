# 华颜 V1.0.0.0 截图与视觉证据治理规则

## 1. 目的

规范项目中截图的生成、使用和提交行为，防止无关截图污染仓库，确保仅合格的视觉资产进入发布流程。

## 2. 可视化启动验收与截图验收的区别

### 2.1 可视化启动验收不是截图验收
- 可视化启动验收（`tools/validation/visual/Invoke-VisualStartupCheck.ps1`）的目的是验证 Designer 和 Runtime 能在真实桌面环境下启动并显示窗口。
- 验证依据是 **MainWindowHandle 非 0** 和 **stdout/stderr 无关键错误**，而不是截图。
- 可视化启动验收默认不截图。

### 2.2 截图验收为独立任务
- 截图属于 release 视觉资产验收任务，不在可视化启动验收中完成。
- 可视化启动验收即使通过，也不代表截图任务已完成。

## 3. 自动化测试截图规则

### 3.1 默认不生成截图
- 自动化 smoke 测试（`tools/validation/smoke/`）默认不生成截图。
- 自动化 regression 测试（`tools/validation/regression/`）默认不生成截图。
- 可视化启动验收（`tools/validation/visual/`）默认不生成截图。
- 任何自动化测试脚本不得在无显式参数的情况下生成截图。

### 3.2 截图参数控制
- 只有通过显式参数 `-CaptureScreenshot` 才允许生成截图。
- 脚本中截图功能必须默认关闭（`$false`）。

## 4. 截图内容规范

### 4.1 允许的截图
截图只允许在以下场景中生成：
- Release 视觉资产验收任务
- 产品功能演示文档
- 用户手册配图

### 4.2 截图内容要求
截图必须只包含产品窗口内容，不得包含：
- 桌面背景
- IDE 窗口
- 本机路径
- 用户名
- 终端命令
- 个人信息
- 无关窗口

### 4.3 不合格截图
不合格截图包括：
- 包含上述禁止内容的截图
- 模糊不清或无法辨认的截图
- 与当前任务无关的截图

## 5. 截图入库规则

### 5.1 入库前审核
- 所有截图入库前必须经过人工审核。
- 审核人确认截图符合内容规范后方可提交。

### 5.2 截图目录
- 正式截图存放目录：`docs/07-release/assets/screenshots/`
- 该目录只用于 release 合格资产。

### 5.3 临时截图
- 临时调试截图必须放在 `build/validation/visual/` 或系统临时目录。
- 临时截图不得提交到仓库。

## 6. 脚本截图行为检查

### 6.1 现有脚本
- `tools/validation/smoke/Invoke-DesignerSmoke.ps1` — 默认不截图。
- `tools/validation/smoke/Invoke-RuntimeSmoke.ps1` — 默认不截图。
- `tools/validation/regression/` 下所有脚本 — 默认不截图。
- `tools/validation/visual/Invoke-VisualStartupCheck.ps1` — 默认不截图，截图仅通过 `-CaptureScreenshot` 临时保存到 `build/validation/visual/`，不提交。

### 6.2 新增脚本
- 新增的自动化测试脚本不得默认生成截图。
- 如需截图功能，必须通过 `-CaptureScreenshot` 参数控制。

## 7. 截图不得自动入库
- 截图不得通过自动化流程自动入库。
- 每次入库必须经过人工审核。

## 8. 违规处理

- 不合格截图被提交到仓库，视为违规。
- 违规提交将被拒绝合并。
- 多次违规将触发代码审查流程。

## 9. 引用

本策略被以下文档引用：
- `docs/07-release/release-gates-v1.md` — 发布准入规则
