---
name: screenshot-capture
description: Capture precise screenshots of Huayan application UI for release evidence, product documentation, and visual acceptance.
---

## Purpose

为 Huayan 发布证据、产品文档和可视化验收提供标准化的截图采集流程，确保截图内容合规、格式一致、元数据完整。

## When to use

- 发布证据需要 Runtime 或 Designer 运行截图。
- 产品文档或 README 需要 UI 插图。
- 可视化验收需要指定场景截图。
- PR 中需要附加 UI 变更的前后对比截图。

## Inputs

- 截图目标窗口（Runtime 或 Designer）。
- 截图场景描述（页面名称、操作状态）。
- 工具选择：`Invoke-VisualStartupCheck.ps1 -CaptureScreenshot` 或系统截图工具。
- 输出目录（默认 `build/validation/visual/` 或系统临时目录；永久目标必须由独立批准任务显式指定）。

## Outputs

- 截图文件（PNG 格式），单文件 ≤2MB，存放路径：
  - 调试/临时：`build/validation/visual/`（不提交）
  - 受控证据：仅当独立、已批准的任务明确指定治理目标路径和审核人时才可提交；本 Skill 不提供默认入库目录
- 截图清单表（文件、组件、内容描述、状态）。
- 默认证据路径：`build/validation/visual/<version>_<component>_<description>.png`（不提交）；永久路径必须由批准任务显式提供

## Steps

1. **准备截图环境**：启动目标应用，导航到目标页面或状态，关闭所有无关窗口。
2. **执行截图**：使用自动化工具（`Invoke-VisualStartupCheck.ps1 -CaptureScreenshot`）或系统截图工具（Windows: Snipping Tool/ShareX；Linux: gnome-screenshot/flameshot）截取**仅含产品窗口内容**的画面。
3. **检查内容合规**：确认截图中无桌面背景、无 IDE 窗口、无本地文件路径、无用户名、无终端命令、无个人信息。
4. **命名与存档**：按 `<version>_<component>_<description>.png` 命名，默认保存到 `build/validation/visual/` 或系统临时目录且不提交；只有批准任务可指定永久目标。
5. **人工审查**：提交前人工确认内容合规且可公开。
6. **输出证据表**：生成截图清单 Markdown 表格。

## QA Scenarios

### Scenario: 截图包含桌面背景和任务栏

- **Tool**: Snipping Tool
- **Preconditions**: 截图时使用全屏截取，包含了桌面背景和任务栏
- **Steps**:
  1. 审查截图发现背景/任务栏内容
  2. 改为窗口模式截取（仅 Runtime 窗口区域）
  3. 重新截取并检查
- **Expected Result**: 截图仅含产品窗口，无桌面环境信息
- **Evidence**: 合规截图文件、截图清单表

### Scenario: 截图文件超过 2MB 限制

- **Tool**: PNG 压缩工具
- **Preconditions**: 4K 分辨率截图 PNG 文件 5MB
- **Steps**:
  1. 检查文件属性确认大小
  2. 降低截图分辨率至 1920×1080
  3. 使用 PNG 无损压缩减少文件体积
  4. 复查文件大小 ≤2MB
- **Expected Result**: 截图 ≤2MB，画面清晰可读
- **Evidence**: 压缩后截图文件属性
