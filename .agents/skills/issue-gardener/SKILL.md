# issue-gardener（Issue 梳理）

## 描述

将模糊的需求整理为清晰的、可执行的 GitHub Issue，包含范围、验收标准和 Atomic Task Gate 分类。

## 输入

- 原始需求或讨论记录
- 现有 Issue 列表以检测重叠

## 处理步骤

1. 需求去歧义：识别模糊点，拆解为明确目标。
2. Atomic Task Gate 分类：
   - Epic — 仅描述方向，不直接开发
   - Parent Task — 承接链路
   - Atomic Task — 一个 PR 可完成
   - needs-splitting — 需要拆解
3. 填写范围、不做范围、验收标准、Token Budget。
4. 检测与现有 Issue 的重叠或冲突。

## 输出

格式化的 GitHub Issue body。

## 约束

- 不创建重复 Issue。
- 不修改现有 Issue 范围。
- 不涉及实现细节。
- 不添加 Owner 未授权的标签。
