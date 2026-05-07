# Huayan 项目推进加速规则

## 1. 目标

解决 Huayan 当前推进缓慢的核心问题：

- 写入分支被误认为完成。
- PR 长期悬挂。
- 分支长期残留。
- 新概念不断扩散，主线开发恢复慢。
- 英文逐步反客为主。
- AI 回复“已完成”但实际没有进入 main。

本规则从 V1.1.0.0 起适用。

## 2. 完成定义

任何任务只能使用以下状态：

| 状态 | 定义 | 是否完成 |
|---|---|---|
| drafted | 已写本地或分支，未创建 PR | 否 |
| reviewing | 已创建 PR，等待 CI 或审查 | 否 |
| ready-to-merge | CI success、behind 0、可合并 | 否 |
| merged-main | 已合并 main | 是 |
| closed | 关闭不做或被替代 | 是，但必须说明原因 |

禁止把 `drafted`、`reviewing`、`ready-to-merge` 说成“完成”。

## 3. Main-only 完成规则

Huayan 只承认：

```text
merged-main = 完成
```

不承认：

- 聊天中说完成。
- 分支中写完。
- PR 已创建。
- CI 已 success 但未合并。
- 文档在 feature branch 中存在。

## 4. WIP 限制

为了避免项目继续发散：

- 同时 open PR 建议不超过 2 个。
- 同一 Epic 同时 active PR 不超过 1 个。
- docs / governance PR 合并前，不启动新的 docs / governance PR。
- 自动化系统稳定前，不启动 V2/V3 自动化实现。

## 5. PR 生命周期

每个 PR 必须在描述中写明：

```text
状态：drafted / reviewing / ready-to-merge / merged-main / closed
目标版本：Vx.x.x.x
Epic：
是否修改 Qt/QML：yes/no
是否需要 GUI 宿主机验收：yes/no
合并后下一步：
```

PR 长期未推进时：

| 条件 | 处理 |
|---|---|
| CI failure 超过 24 小时 | 修复或关闭 |
| behind main 超过 48 小时 | rebase 或关闭 |
| open 超过 7 天无更新 | 标记 stale-review |
| open 超过 14 天无更新 | 关闭或拆分 |

## 6. 分支生命周期

规则：

- PR 合并后删除对应远程分支。
- 无 open PR 的 `feature/`、`fix/`、`docs/`、`test/` 分支应清理。
- 长期 release 分支不作为默认策略，优先使用 tag。
- `main` 永久保留。

删除前必须确认：

- 无 open PR。
- 无未合并提交。
- 无活跃用途。

## 7. 中文第一执行规则

中文第一不是建议，是项目规则。

必须：

- PR 标题中文优先。
- Issue 标题中文优先。
- README 中文主入口优先。
- Project Brain 中文优先。
- 任务交付中文优先。

允许英文用于：

- 代码符号。
- API 名称。
- 模型术语。
- 文件名。
- 国际化补充。

## 8. 新概念冻结规则

在以下事项完成前，不再扩散新的项目治理概念：

1. 当前 open PR 收敛。
2. stale branch 清理。
3. README 中文主入口修正。
4. V1.1.0.0 DataFlow / EventFlow / Industrial UI 主线恢复。

## 9. AI 执行回复规则

AI 回复必须区分：

```text
已写入分支
已创建 PR
CI success
已合并 main
已删除分支
```

不得把任何中间状态说成完成。

## 10. 下一步优先级

当前优先级：

1. 清理 PR 和分支。
2. 修正 README 中文主入口。
3. 审查 #70 是否符合 Doctrine Layer。
4. 恢复 V1.1.0.0 产品开发。

V1.1.0.0 产品开发优先顺序：

1. DataFlow。
2. EventFlow。
3. Industrial UI。
4. ProtocolAdapter。
5. AlarmState。
6. TrendService。
