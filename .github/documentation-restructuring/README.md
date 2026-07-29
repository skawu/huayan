# Huayan 文档重构迁移控制

本目录保存文档体系重构的仓库级控制数据，不是产品正式文档，也不替代 `docs/manifest.yaml`、GitHub Issue/PR 或领域事实源。

## 文件

- `migration-ledger-index.csv`：分片索引、行数和内容摘要。
- `migration-ledger/ledger-*.csv`：按来源区域分片的逐项迁移台账，逻辑上组成一份全量台账。
- `p0-coverage.yaml`：V7.1 第 12 章 P0 必备文档覆盖矩阵。

## 台账字段

| 字段 | 用途 |
|---|---|
| `source_path` | 基线中的稳定来源路径 |
| `file_type`、`size_bytes`、`sha256` | 盘点证据与内容指纹 |
| `source_zone` | 目标体系、译文、旧体系、AI 治理或代码旁文档区域 |
| `authority_state` | 当前权威角色；旧目录一律为迁移输入 |
| `disposition` | 保留复核、迁移复核、合并、重写、外置、归档或删除等处置 |
| `target_category`、`target_path` | 目标十三类及最终路径 |
| `canonical_topic` | 与 `docs/manifest.yaml` 对应的唯一事实主题 |
| `conflict_group`、`merge_sources` | 冲突裁决和多源合并关系 |
| `content_owner`、`approver` | 内容责任人与批准人 |
| `tracking_issue`、`migration_pr` | 执行追踪 |
| `validation_state` | 盘点、事实核验、格式校验、链接校验等验证状态 |
| `decision_state` | `pending`、`decided`、`migrated`、`closed` |
| `reason` | 处置依据 |

## 更新规则

1. 每个迁移 PR 必须更新其涉及行，不允许只搬文件而不更新台账。
2. `source_path` 保留迁移前路径用于历史追踪；迁移后填写 `target_path`。
3. 只有经过事实核验的条目才能把 `decision_state` 改为 `decided`。
4. 只有目标文档、替代关系、链接和门禁全部验证后才能改为 `migrated` 或 `closed`。
5. 旧目录条目不得因登记在台账中取得 canonical 地位。
6. 动态进度写入 Issue/PR；台账只保存稳定裁决和证据指针。
7. 客户资料、凭据、生产配置和现场专有拓扑不得进入台账或仓库。

## 自动检查

`python tools/docs/inventory.py --check-ledger` 必须确认当前全部文档资产已被台账登记，并校验分片索引行数、SHA-256、必填字段、状态码以及 P0 矩阵完整性和中文可见状态。台账自身和本目录控制文件不参与自指纹盘点。分片只是为降低评审和更新冲突，不改变统一字段、统一状态和全量覆盖要求。

阶段 F 完成条件是所有条目的 `decision_state` 不再为 `pending`，且严格旧目录门禁通过。
