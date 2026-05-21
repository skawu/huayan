# Huayan 文档治理标准

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/00-project/documentation-governance-standard_EN.md
> 关联：#387、#443

## 1. 目标

本文档定义 Huayan 文档体系的硬性治理标准。

本标准的目的不是继续给旧文档加说明，而是建立可长期维护的文档秩序：

- 当前事实源唯一；
- 文档目录结构稳定；
- 历史文档不误导贡献者和 worker；
- 文档按用户角色和文档类别双入口组织；
- 中文、英文成对维护，命名边界清晰；
- 文档变更可审计、可回滚、可验证；
- 新增文档必须归类，不能继续制造目录垃圾。

文档信息架构和双语命名规则以 `docs/00-project/documentation-information-architecture_CN.md` / `docs/00-project/documentation-information-architecture_EN.md` 为准。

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

每篇长期文档顶部必须有状态头。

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

长期文档状态头格式：

```markdown
> Status: canonical / active / draft / archived / superseded
> Language: CN / EN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: <paired CN/EN document path>
> Issue: #<number>（如适用）
```

## 5. 语言和命名规则

### 5.1 根目录 README 特例

根目录 `README.md` 是 GitHub 默认渲染入口，固定为英文版，豁免 `_EN` 后缀。

根目录中文入口固定为：

```text
README_CN.md
```

根目录不使用 `README_EN.md`，避免破坏 GitHub 默认阅读路径。

### 5.2 docs README 特例

`docs/README.md` 是 docs 目录在 GitHub 中的默认渲染入口，原则上使用英文，豁免 `_EN` 后缀。

`docs/README_CN.md` 是中文文档中心入口。

### 5.3 普通长期文档

除 README 特例外，长期文档必须使用 CN / EN 后缀区分语言：

```text
<topic>_CN.md
<topic>_EN.md
```

迁移期已有无后缀文档属于迁移债务，不得继续扩散；后续通过 Atomic Task 逐步重命名或补齐配对文档。

### 5.4 内容语言边界

- 中文文档正文使用中文；
- 英文文档正文使用英文；
- 类名、文件名、目录名、命令、协议名、API 名称、英文缩写允许保留英文；
- 不允许一篇中文文档中混入大段英文叙述；
- 不允许一篇英文文档中混入大段中文说明。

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
docs/08-records/
docs/09-archive/
docs/02-architecture/
docs/03-design/
docs/06-epics/
```

迁移期允许这些目录暂时存在，但只允许做迁移、归档或删除，不允许继续新增长期内容。

## 7. 文档类型边界

| 类型 | 应放目录 | 主要用户 | 说明 |
|---|---|---|---|
| 项目定义、文档治理、当前状态 | `00-project/` | Maintainer、PO、AI Agent | 项目级事实源和治理规则 |
| 产品定位、业务架构、产品基线 | `01-product/` | PO、评估者、业务负责人 | 产品与业务事实源 |
| roadmap、release gate、milestone | `02-roadmap/` | PO、Release Manager | 当前路线与里程碑 |
| 技术架构、Runtime、Designer、模型 | `03-architecture/` | 架构师、开发者 | 技术事实源 |
| 开发、安全、依赖、测试、CI | `04-development/` | 开发者、维护者 | 工程开发规则 |
| AI 协作、worker 规范、Batch | `05-ai-project-os/` | AI Worker、PO Agent | AI 项目操作系统 |
| UI/UX、设计系统、视觉资产 | `06-design/` | 设计师、产品、前端开发 | 设计事实源与参考 |
| release notes、发布检查 | `07-release/` | QA、Release Manager、试用者 | 发布记录和门禁 |
| 历史资料 | `archive/` | 维护者、审计追溯 | 只读追溯，不作为事实源 |

## 8. 用户入口规则

根 README 与 docs README 必须同时提供：

1. 按用户角色导航；
2. 按文档类别导航。

用户角色至少包括：

- Evaluator / 评估者；
- User / 试用者；
- Product / PO / 业务负责人；
- Architect / 技术负责人；
- Developer / 贡献者；
- Designer / UI/UX；
- QA / Release Manager；
- AI Worker / PO Agent；
- Maintainer / Governance。

## 9. 删除、归档、合并标准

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

## 10. 文档 PR 要求

每个文档 PR 必须写明：

1. 关联 Issue。
2. 文件清单。
3. 变更类型：新增 / 更新 / 迁移 / 归档 / 删除 / 翻译 / 重命名。
4. 事实源影响。
5. worker 接手影响。
6. broken link 检查结果。
7. 语言一致性检查结果。
8. CN / EN 配对影响。
9. 不做范围。
10. source branch cleanup 计划。

## 11. Atomic Task 要求

- 目录迁移任务必须单独 Issue、单独 PR。
- 删除任务必须单独 Issue、单独 PR，逐项列明删除原因。
- 翻译补齐任务必须单独 Issue 或同类文档小批次 PR。
- 不允许一个 PR 同时迁移多个不相关目录。
- 不允许文档目录重构和业务代码修改混在一起。
- 不允许 worker 自行扩大删除范围。

## 12. 防回归要求

后续应建立脚本或检查项：

- docs 目录白名单检查；
- broken link 检查；
- 文档状态头检查；
- CN / EN 配对检查；
- 中英文混写抽检；
- 禁止新增未编号长期目录；
- 禁止从 archive 文档创建 worker 执行任务。

## 13. 当前执行裁决

#387 是 Clean-room 重建任务。前一轮 #372 的 header 式治理只能作为历史过渡，不再作为最终文档治理方案。

#443 是 #387 的信息架构与双语规则重基线。后续所有 docs 清理必须以本文档、`documentation-information-architecture_CN.md`、`documentation-target-tree.md`、`documentation-migration-plan.md` 为准。