# Huayan 文档治理标准

> 状态：canonical-draft
> 维护者：Project Owner
> 更新时间：2026-05-20
> 关联：#387

## 1. 目标

本文档定义 Huayan 文档体系的硬性治理标准。

本标准的目的不是继续给旧文档加说明，而是建立可长期维护的文档秩序：

- 当前事实源唯一；
- 文档目录结构稳定；
- 历史文档不误导贡献者和 worker；
- 中文、英文边界清晰；
- 文档变更可审计、可回滚、可验证；
- 新增文档必须归类，不能继续制造目录垃圾。

## 2. 上位原则

Huayan 的上位定位是：

> 面向工业现场与工程交付的模型驱动工业应用平台。

任何文档不得把 Huayan 重新定义为普通 SCADA、HMI 组态工具、纯 Qt 桌面程序、单体 Runtime 或 AI 控制系统。

旧文档如出现上述表述，必须归档、下架、合并或删除，不得留在当前事实源路径下继续误导。

## 3. 文档事实源层级

按优先级排序：

1. `main` 分支当前文件。
2. 开放 Issue / PR 中由 Project Owner 代理确认的最新裁决。
3. canonical 文档。
4. active 文档。
5. draft 文档。
6. scoped-reference 文档。
7. archived / superseded 文档。

冲突规则：

- archived / superseded 永远不能覆盖 canonical。
- scoped-reference 只能用于特定功能或设计参考，不能覆盖产品定位和技术架构。
- draft 不得作为发布、架构、路线图的最终裁决依据。
- worker 不得从历史文档直接领取任务。

## 4. 文档状态

每篇文档顶部必须有状态头。

允许状态：

| 状态 | 含义 | 是否可作为事实源 |
|---|---|---|
| canonical | 当前绑定事实源 | 是 |
| canonical-draft | 正在成为事实源的草案 | 有条件 |
| active | 当前有效工作文档 | 有条件 |
| draft | 草案 | 否 |
| scoped-reference | 特定功能或设计参考 | 否 |
| historical-reference | 历史参考 | 否 |
| superseded | 已被替代 | 否 |
| archived | 已归档 | 否 |
| delete-candidate | 删除候选 | 否 |

推荐状态头格式：

```markdown
> 状态：canonical
> 维护者：Project Owner
> 更新时间：YYYY-MM-DD
> 替代关系：如适用
> 关联：Issue / PR
```

## 5. 语言规则

默认规则：

- `README.md` 使用英文。
- `README_CN.md` 使用中文。
- `docs/` 下 canonical、governance、product、architecture、roadmap、release、AI 协作文档默认使用中文。
- 类名、文件名、目录名、命令、协议名、API 名称、英文缩写允许保留英文。
- 不允许一篇中文文档中混入大段英文叙述。
- 不允许一篇英文文档中混入大段中文说明。
- 未来如需英文镜像文档，统一放入 `docs/en/`，不得与中文 canonical 文档混排。

例外：

- 代码块、命令、路径、配置项可以保留原文。
- 标准英文名称如 MQTT、Qt、QML、CMake、Runtime、Designer、ProjectDocument 可保留。

## 6. 目录规则

新文档只能进入以下目标目录：

```text
docs/00-project/
docs/01-product/
docs/02-roadmap/
docs/03-architecture/
docs/04-development/
docs/05-ai-project-os/
docs/06-design/
docs/07-release/
docs/archive/
```

禁止新增以下未编号目录：

```text
docs/product/
docs/design/
docs/release/
docs/developer/
docs/architecture/
docs/project-brain/
docs/ai-governance/
docs/epics/
docs/records/
docs/roles/
docs/user/
docs/07-audits/
```

迁移期允许这些目录暂时存在，但只允许做迁移、归档或删除，不允许继续新增长期内容。

## 7. 文档类型边界

| 类型 | 应放目录 | 说明 |
|---|---|---|
| 项目定义、文档治理、当前状态 | `00-project/` | 项目级事实源和治理规则 |
| 产品定位、业务架构、产品基线 | `01-product/` | 产品与业务事实源 |
| roadmap、release gate、milestone | `02-roadmap/` | 当前路线与里程碑 |
| 技术架构、Runtime、Designer、模型 | `03-architecture/` | 技术事实源 |
| 开发、安全、依赖、测试、CI | `04-development/` | 工程开发规则 |
| AI 协作、worker 规范、Batch | `05-ai-project-os/` | AI 项目操作系统 |
| UI/UX、设计系统、视觉资产 | `06-design/` | 设计事实源与参考 |
| release notes、发布检查 | `07-release/` | 发布记录和门禁 |
| 历史资料 | `archive/` | 只读追溯，不作为事实源 |

## 8. 删除、归档、合并标准

### 必须归档

- 已完成的临时任务交接文档；
- 历史审计记录；
- 已被新 canonical 替代但仍有追溯价值的文档；
- 旧 release 记录；
- 旧 roadmap 记录。

### 必须删除候选

- 纯临时草稿，且内容已进入 Issue / PR / canonical；
- 重复文档；
- 无引用、无事实价值、无历史价值的文档；
- 明显错误且不值得归档的文档；
- 会误导 worker 直接领取历史任务的旧队列文档。

### 必须合并

- 多篇文档表达同一事实源；
- 分散在旧目录中的有效原则；
- 仍有效但目录错误的规范文档。

### 不得直接删除

- 许可证、安全、依赖、SBOM、发布审计、重要架构决策记录；
- 已在 README / AGENTS / Issue 中引用的文档；
- 删除后会破坏链接的文档。

## 9. 文档 PR 要求

每个文档 PR 必须写明：

1. 关联 Issue。
2. 文件清单。
3. 变更类型：新增 / 更新 / 迁移 / 归档 / 删除。
4. 事实源影响。
5. worker 接手影响。
6. broken link 检查结果。
7. 语言一致性检查结果。
8. 不做范围。
9. source branch cleanup 计划。

## 10. Atomic Task 要求

- 目录迁移任务必须单独 Issue、单独 PR。
- 删除任务必须单独 Issue、单独 PR，逐项列明删除原因。
- 不允许一个 PR 同时迁移多个不相关目录。
- 不允许文档目录重构和业务代码修改混在一起。
- 不允许 worker 自行扩大删除范围。

## 11. 防回归要求

后续应建立脚本或检查项：

- docs 目录白名单检查；
- broken link 检查；
- 文档状态头检查；
- 中英文混写抽检；
- 禁止新增未编号长期目录；
- 禁止从 archive 文档创建 worker 执行任务。

## 12. 当前执行裁决

#387 是 Clean-room 重建任务。前一轮 #372 的 header 式治理只能作为历史过渡，不再作为最终文档治理方案。

后续所有 docs 清理必须以本文档和 `documentation-target-tree.md`、`documentation-migration-plan.md` 为准。