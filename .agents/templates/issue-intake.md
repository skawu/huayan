# Issue Intake 回写模板

> 用途：接手 GitHub Issue 后，先完成事实源读取和可领取性判断。

## Issue 信息

- Issue：#<编号>
- 标题：<标题>
- 当前标签：<labels>
- 当前状态：open / blocked / in-progress

## 事实源确认

- 已读取 Issue body：是 / 否
- 已读取 Issue comments：是 / 否
- 已检查开放 PR 冲突：是 / 否
- 聊天内容是否仅作为指针：是 / 否

## 范围摘要

- 目标：<一句话说明>
- 主要范围：<文件或模块>
- 不做范围：<明确排除项>

## Atomic Task Gate 初判

- 判定：atomic-task / needs-splitting / parent / epic / blocked
- 理由：<简述>

## Owner Gate 初判

- 状态：not-required / required / pending / blocked
- 触发项：<如安全、架构、许可证、发布、外部访问>

## 下一步

- claimable：回写执行计划并创建独立分支
- blocked：回写阻断原因，等待 Owner 或 PO 裁决
- needs-splitting：回写拆分建议，不进入开发
