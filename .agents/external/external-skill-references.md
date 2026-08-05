# 外部 Skill / Plugin 评估快照

> canonical: `false`  
> snapshot_reviewed_on: `2026-05-27`  
> current_revalidation: `required-before-any-adoption`  
> 维护人：Project Owner

## 使用边界

本文件只保存历史评估对象、来源线索、当时采用方式和 Owner 决策快照。它不是当前许可证、遥测、维护状态、版本或安全能力的权威来源。

本次 V2 收敛没有联网重新核验外部仓库，因此以下所有动态事实均标记为 `snapshot-unverified` 或 `not-verified`。任何安装、更新、启用、vendor、Plugin/MCP/hook 接入、云服务、遥测、凭据或代码上下文外发都必须重新核验具体 source ref，并经过当前 Owner Gate；历史“允许方法论参考”不等于允许安装。

## 评估字段

| 字段 | 含义 |
|---|---|
| external_id / repository | 外部对象和来源仓库线索 |
| snapshot_reviewed_on | 历史评估日期 |
| source_ref | 当时核验的 tag/commit/release；未知为 `not-verified` |
| license_evidence | 具体 source ref 下的 LICENSE/SPDX 证据；未核验不得猜测 |
| adoption_mode | `none` / `method-reference` / `adapted-local` / `vendored` / `plugin` |
| data_network | 仅记录已核验证据；本快照未复核项标记 `snapshot-unverified` |
| historical_gate | 历史 Owner 决策，不自动续期 |
| revalidation | 未来采用前的当前要求 |
| local_asset | 仓库内相关资产及是否改写 |

## 历史评估对象

### superpowers

| 字段 | 快照 |
|---|---|
| external_id / repository | `superpowers` / `obra/superpowers` |
| snapshot_reviewed_on | `2026-05-27` |
| source_ref | `not-verified` |
| license_evidence | `snapshot-unverified`；历史记录曾标注 MIT，但本次未核验具体 ref |
| adoption_mode | `method-reference` |
| data_network | `snapshot-unverified` |
| historical_gate | 历史允许仅作方法论参考，不代表安装授权 |
| revalidation | 安装、复制或启用前重新核验 source ref、许可证、执行能力和数据流，并走 Owner Gate |
| local_asset | 无外部原文 vendor 资产登记 |

### systematic

| 字段 | 快照 |
|---|---|
| external_id / repository | `@fro.bot/systematic` / `marcusrbrown/systematic` |
| snapshot_reviewed_on | `2026-05-27` |
| source_ref | `not-verified` |
| license_evidence | `snapshot-unverified`；历史记录曾标注 MIT，但本次未核验具体 ref |
| adoption_mode | `none`（历史仅试点评估） |
| data_network | `snapshot-unverified` |
| historical_gate | 未加入默认配置 |
| revalidation | 任何试点或安装前重新核验 Plugin 注入、供应链、许可证和数据流，并走 Owner Gate |
| local_asset | 无 |

### UI/UX Pro Max Skill

| 字段 | 快照 |
|---|---|
| external_id / repository | `ui-ux-pro-max-skill` / `nextlevelbuilder/ui-ux-pro-max-skill` |
| snapshot_reviewed_on | `2026-05-27` |
| source_ref | `not-verified` |
| license_evidence | `snapshot-unverified`；历史记录曾标注 MIT，但本次未核验具体 ref |
| adoption_mode | `adapted-local` |
| data_network | `snapshot-unverified` |
| historical_gate | 历史方法参考；不构成外部 CLI、包或仓库启用授权 |
| revalidation | 任何外部安装/vendor 前重新核验 source ref 与许可证，并走 Owner Gate |
| local_asset | `.agents/skills/huayan-ui-ux/SKILL.md`；Huayan 项目本地维护的 Qt/QML 工业 UI/UX 重写，不是外部原文、不是 vendored exact copy。旧 ID `.agents/skills/ui-ux-pro-max/SKILL.md` 仅为 redirect |

### OpenCode Dynamic Context Pruning

| 字段 | 快照 |
|---|---|
| external_id / repository | `@tarquinen/opencode-dcp` / `Opencode-DCP/opencode-dynamic-context-pruning` |
| snapshot_reviewed_on | `2026-05-27` |
| source_ref | `not-verified` |
| license_evidence | `snapshot-unverified`；历史记录曾标注 AGPL-3.0，但本次未核验具体 ref |
| adoption_mode | `none` |
| data_network | `snapshot-unverified` |
| historical_gate | 历史阻断，要求许可证/法务审查 |
| revalidation | 重新核验许可证、上下文访问和执行行为；Owner/Legal Gate 必需 |
| local_asset | 无 |

### OpenCode Supermemory

| 字段 | 快照 |
|---|---|
| external_id / repository | `opencode-supermemory` / `supermemoryai/opencode-supermemory` |
| snapshot_reviewed_on | `2026-05-27` |
| source_ref | `not-verified` |
| license_evidence | `not-verified`；历史记录曾标注未声明许可证，但本次未核验具体 ref |
| adoption_mode | `none` |
| data_network | `snapshot-unverified`；历史评估关注 API key、云端数据流风险 |
| historical_gate | 历史拒绝/阻断，不允许默认接入 |
| revalidation | 许可证、数据处理、隐私、云端传输和凭据全部重新核验；Owner/Legal/Security Gate 必需 |
| local_asset | 无 |

### Oh My OpenAgent

| 字段 | 快照 |
|---|---|
| external_id / repository | `oh-my-openagent` / `code-yeongyu/oh-my-openagent` |
| snapshot_reviewed_on | `2026-05-27` |
| source_ref | `not-verified` |
| license_evidence | `not-verified`；历史记录曾标注无标准许可证，本次未核验具体 ref |
| adoption_mode | `none` |
| data_network | `snapshot-unverified`；历史评估关注多 Agent 与遥测风险 |
| historical_gate | 历史阻断，不进入默认配置 |
| revalidation | 许可证、遥测、子 Agent、网络、权限和数据流重新核验；Owner/Legal/Security Gate 必需 |
| local_asset | `.omo/` 仅为 Registry 中 non-canonical tool target，不表示插件已安装或启用 |

## 当前结论

- 本仓库不因上述快照而默认安装、启用、更新或信任任何外部能力；
- 唯一已登记的本地 UI Skill 是 Huayan 自主维护的 `huayan-ui-ux`；
- 未来重新评估必须建立新的 GitHub Issue/Owner Gate，记录具体 source ref、LICENSE 证据、数据流、权限和采用方式；
- 本文件不得写 stars、流行度、模糊“当前最新”或无法追溯的动态结论。
