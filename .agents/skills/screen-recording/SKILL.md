---
name: screen-recording
description: Record and produce technical screen recordings of Huayan Runtime and Designer for release evidence and product documentation.
---

## Purpose

为 Huayan 发布证据、产品演示、技术文档提供标准化的屏幕录制流程，确保录制内容合规、格式一致、可复现。

## When to use

- 发布证据需要运行时录屏。
- 新功能演示需要技能展示录像。
- 技术文档需要操作流程动图或视频。
- 回归测试需要对比录制。

## Inputs

- 录制目标：Runtime 或 Designer 窗口。
- 录制场景描述（功能流程、操作路径）。
- 预计录制时长（建议每段 ≤30 秒）。
- 输出文件命名约定（版本号_组件_描述）。

## Outputs

- 录制视频文件（MP4/H.264 格式），存放路径：
  - 调试/临时：`build/validation/visual/`（不提交）
  - 受控证据：仅当独立、已批准的任务明确指定治理目标路径和审核人时才可提交；本 Skill 不提供默认入库目录
- 录屏清单表（文件、组件、时长、大小、状态）。
- 默认证据路径：`build/validation/visual/<version>_<component>_<description>.mp4`（不提交）；永久路径必须由批准任务显式提供

## Steps

1. **准备环境**：关闭无关窗口、清理桌面、隐藏终端，确保只显示产品窗口内容。
2. **选择录制工具**：优先使用 `SCADARuntime --record <output.mp4>`；不可用时使用系统工具（Windows: OBS Studio/ShareX；Linux: OBS Studio/gnome-screen-recorder）。
3. **执行录制**：按预定操作路径执行，保持操作流畅稳定，每段 ≤30 秒。
4. **检查内容合规**：确认录制画面上无桌面背景、无 IDE、无终端命令、无个人信息、无本地路径。
5. **命名与存档**：按 `<version>_<component>_<description>.mp4` 命名，默认保存到 `build/validation/visual/` 或系统临时目录且不提交；只有批准任务可指定永久目标，单文件 ≤50MB。
6. **输出证据表**：生成录屏清单 Markdown 表格，标注每段录屏的状态。

## QA Scenarios

### Scenario: 录制文件包含终端窗口内容

- **Tool**: 视频播放器
- **Preconditions**: Runtime 录制时忘记隐藏终端窗口
- **Steps**:
  1. 回放录制文件，逐帧检查画面
  2. 发现终端窗口或命令行输出
  3. 关闭终端后重新录制同一操作流程
  4. 复查新录屏确认无终端内容
- **Expected Result**: 最终录屏仅含产品窗口内容
- **Evidence**: 合规录屏文件、录屏清单表

### Scenario: 录制时长超过 50MB 限制

- **Tool**: ffprobe 或文件属性
- **Preconditions**: 某段录屏 90 秒，文件大小 120MB
- **Steps**:
  1. 用 ffprobe 检查时长和码率
  2. 拆分为 2-3 段独立操作流程，每段 ≤30 秒
  3. 降低帧率至 15fps，重新编码为 H.264
  4. 逐段检查文件大小
- **Expected Result**: 每段 ≤30 秒，文件 ≤50MB
- **Evidence**: 各段录屏文件属性、录屏清单表
