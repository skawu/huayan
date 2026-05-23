# Huayan 项目推进加速规则

## 1. 目标

解决 Huayan 当前推进缓慢的核心问题：

- 写入分支被误认为完成。
- PR 长期悬挂。
- 分支长期残留。
- 新概念不断扩散，主线开发恢复慢。
- 英文逐步反客为主。
- AI 回复“已完成”但实际没有进入 main。
- 任务粒度过碎，导致单文件、单按钮、单 rebase 反复占用调度成本。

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

硬规则：

- 只有 `merged-main` 才能称为完成。
- PR open、CI success、ready-to-merge 都只能称为“待合并”。
- 禁止把 `drafted`、`reviewing`、`ready-to-merge` 说成“完成”。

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

## 4. PR WIP 限制

为了避免项目继续发散：

- 同时 open PR 建议不超过 2 个。
- 同一 Epic 同时 active PR 不超过 1 个。
- open PR 超过 2 个时，默认暂停新功能开发，先做 PR Batch Review。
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
| behind main 超过 48 小时 | Owner 自行 rebase 或关闭 |
| open 超过 7 天无更新 | 标记 stale-review |
| open 超过 14 天无更新 | 关闭或拆分 |

## 6. Rebase 责任

分支落后 main 时：

- Owner 必须自行 rebase 或执行等效的基于最新 main 重建分支。
- 不允许把“等待负责人处理 rebase”作为阻塞理由。
- rebase 后必须重新等待 CI 终态。
- rebase 后必须确认 changed files 未扩大。

## 7. CI 责任

执行者必须自行等待 CI 终态。

不允许：

- 把 queued 作为完成结果。
- 把 in_progress 作为完成结果。
- 把 skipped 伪装成 success。
- 用旧 head 的 CI success 证明新 head 完成。

允许报告：

- CI queued。
- CI in_progress。
- CI success。
- CI failure。

但只有 CI success 且合并 main 后，任务才可能称为完成。

## 8. 分支生命周期

规则：

- PR merged 后必须删除对应远程分支。
- 无 open PR 的 `feature/`、`fix/`、`docs/`、`test/` 分支必须进入 stale branch review。
- 长期 release 分支不作为默认策略，优先使用 tag。
- `main` 永久保留。

删除前必须确认：

- 无 open PR。
- 无未合并提交。
- 无活跃用途。

## 9. 任务粒度

禁止继续拆成：

- 单文件任务。
- 单按钮任务。
- 单 rebase 任务。
- 单注释任务。
- 单状态查询任务。

默认以以下单位交付：

- Epic。
- Batch。
- Milestone。
- 可合并 PR。
- 可验收闭环。

## 10. 新概念冻结规则

当前阶段禁止继续引入新的战略概念。

只围绕已确定主线推进：

- DataFlow。
- EventFlow。
- RuntimeGraph。
- Industrial Design System。
- ProtocolAdapter。
- AlarmState。
- TrendService。

在以下事项完成前，不再扩散新的项目治理概念：

1. 当前 open PR 收敛。
2. stale branch review 清理完成。
3. README 中文主入口修正。
4. V1.1.0.0 DataFlow / EventFlow / Industrial UI 主线恢复。

## 11. 中文第一执行规则

中文第一不是建议，是项目规则。

必须：

- Issue 中文为主。
- PR 中文为主。
- 文档中文为主。
- 汇报中文为主。
- README 中文主入口优先。
- Project Brain 中文优先。
- 任务交付中文优先。

允许英文用于：

- 代码标识符。
- API。
- 命令。
- 文件名。
- 模型术语。
- 技术术语。
- 国际化补充。

## 12. GUI 证据规则

允许提交：

- 纯 Huayan 界面截图。
- 不包含私人信息的 Designer / Runtime 截图。
- 不包含宿主机隐私信息的验收图。

禁止提交包含以下内容的截图：

- 宿主机桌面。
- 私人信息。
- 本地路径。
- 浏览器标签。
- 聊天窗口。
- 账号信息。
- 与 Huayan 无关的应用窗口。

GUI 证据应只服务验收，不作为设计资产滥用。

## 13. 正式视觉资产入库规则

Huayan 不再笼统禁止图片资源。正式工业视觉资产允许入库，宿主机环境污染禁止入库。

允许入库：SVG 图标、工业状态图、HUD 叠加元素、告警状态视觉、高保真组件图、煤矿综采场景视觉元素、Runtime 状态表达资产、必要 PNG 正式 UI 资源。

禁止入库：宿主机环境截图、个人敏感信息、桌面 / 任务栏 / 浏览器标签、本机路径 / 用户名、无关图片、临时测试截图、风格混乱且无明确用途的生成图片。

正式资产建议目录：

- `assets/ui/industrial/`
- `assets/ui/icons/`
- `assets/ui/status/`
- `assets/ui/hud/`
- `assets/ui/device/`

格式规则：优先 SVG；PNG 仅用于特殊纹理、背景、HUD 特效或不适合矢量化内容。

任何视觉资产 PR 必须说明：资产用途、资产目录、是否含敏感信息：否、是否含宿主机环境：否、QML 接入建议。

## 14. 恢复开发条件

恢复 V1.1.0.0 新功能开发前必须满足：

1. #76 合并 main。
2. open PR ≤ 2。
3. branch review 清理完成。
4. `current-state.md` 与 GitHub 状态一致。

满足后，V1.1.0.0 产品开发优先顺序：

1. DataFlow。
2. EventFlow。
3. Industrial UI。
4. ProtocolAdapter。
5. AlarmState。
6. TrendService。

## 15. AI 执行回复规则

AI 回复必须区分：

```text
已写入分支
已创建 PR
CI success
已合并 main
已删除分支
```

不得把任何中间状态说成完成。

## 16. PR Batch Review 固定格式

当 open PR 超过 2 个，必须先输出 PR Batch Review：

```text
- PR:
- Branch:
- Compare main: ahead <n> / behind <n>
- CI conclusion:
- GUI host verification:
- Changed files:
- Epic:
- Task status: drafted / reviewing / ready-to-merge / merged-main / closed
- Branch lifecycle:
- Decision: merge / rebase / close / split / request changes
- Reason:
```
