# 外部资产许可证证据方法

> canonical: `false`  
> 用途：规定外部 Skill、Plugin、MCP、Agent、库或工具在采用前如何记录许可证证据。  
> 具体对象的历史快照见 `.agents/external/external-skill-references.md`；本文件不维护第二张结论表。

## 核心原则

1. 许可证判断必须绑定**具体 source ref**：commit、tag、release 或不可变制品摘要。
2. 证据必须指向该 source ref 下的 LICENSE、COPYING、NOTICE、package metadata 或 SPDX 声明。
3. `NOASSERTION`、`not-verified`、仓库首页文字或历史记忆只表示“当前没有充分证据”，不自动等于允许、拒绝或法律结论。
4. stars、流行度、维护活跃度和历史口碑不是许可证证据。
5. 实际安装、更新、vendor、Plugin/MCP/hook 启用或生产使用前必须重新核验；旧快照不能自动续期。
6. Worker/Agent 不得自行给出最终法律结论。存在不确定性时必须停止并触发 Owner/Legal Gate。

## 最小证据字段

| 字段 | 要求 |
|---|---|
| external_id / repository | 明确包、仓库或制品身份 |
| reviewed_on | 核验日期 |
| source_ref | commit/tag/release/digest；未知写 `not-verified` |
| license_document | LICENSE/COPYING/NOTICE 路径或 package metadata |
| evidence_hash / link | 可复核指针；联网来源需记录不可变 ref |
| declared_license / SPDX | 仅按证据原文记录，不推断 |
| adoption_mode | none / method-reference / adapted-local / vendored / plugin |
| modifications | 是否改写、裁剪或组合其他内容 |
| distribution / deployment | 是否分发、网络服务、内部使用或嵌入产品 |
| data_network_permissions | 数据流、遥测、凭据和权限证据 |
| gate_status | Owner/Legal/Security 裁决和 GitHub 指针 |

## 必须触发 Gate 的情形

- AGPL、GPL-only、SSPL、商业/源可用限制或其他兼容性不明确许可证；
- 无 LICENSE、冲突许可证、许可证仅存在于未固定网页或 source ref 不明；
- vendor、复制、修改、再分发或把外部代码纳入交付物；
- Plugin/MCP/hook/Agent 可执行 shell、读写仓库、访问网络或注入系统提示；
- 需要 API key、云服务、遥测、代码/对话上下文外发或客户数据；
- 法律、专利、商标、NOTICE、出口或第三方再许可要求不清。

## adapted-local 与外部原文

- `adapted-local` 必须明确本地维护责任、改写程度和是否包含可版权识别的外部原文；
- 仅借鉴通用方法、重新编写项目规则时，不得声称为外部原文 exact copy；
- vendored exact copy 必须保存具体 source ref、许可证与 NOTICE，并经 Owner/Legal Gate；
- Huayan 当前 `huayan-ui-ux` 是项目本地重写 Skill，外部快照不得将其描述为未改写 vendor 副本。

## 复核流程

1. 建立独立 GitHub Issue，明确对象、采用目的和 adoption mode；
2. 固定 source ref，并取得许可证、数据流、权限和依赖证据；
3. 记录不确定性，不用搜索摘要或历史表格填补证据；
4. 触发所需 Owner/Legal/Security Gate；
5. 只有裁决明确后，才能另建 Atomic Task 实施安装、vendor 或启用；
6. 外部版本或采用方式变化时重新复核。

## Forbidden

- 把 `NOASSERTION` 当作兼容或不兼容结论；
- 仅依据包名、仓库默认分支或历史聊天声明许可证；
- 在没有 source ref 时写“当前最新”“已确认兼容”；
- 用 stars、社区规模或下载量替代供应链和许可证证据；
- 未经 Gate 安装、启用、vendor、配置凭据、遥测或网络访问；
- 在本文件维护具体外部对象的重复结论表、待办监控或未来承诺。
