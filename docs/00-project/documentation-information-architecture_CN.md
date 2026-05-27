# Huayan 文档信息架构与双语规�?

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/00-project/documentation-information-architecture_EN.md
> 关联�?443�?387

## 1. 目标

本文定义 Huayan 文档体系的分类、目标用户、入口、目录边界、内容组织和中英文成对维护规则�?

本规则优先解决以下问题：

- 文档到底分几类；
- 每类文档服务谁；
- 用户从根 README 能否快速找到入口；
- 每类目录是否清晰、是否耦合�?
- 文档内容是否系统、连贯；
- 长期文档是否具备 CN / EN 成对版本和清晰命名�?

## 2. 文档用户角色

Huayan 文档必须按用户角色提供入口，而不是只按内部目录堆叠�?

| 用户角色 | 主要诉求 | 首选入�?|
|---|---|---|
| Evaluator / 评估�?| 快速理�?Huayan 是什么、能做什么、当前成熟度 | �?`README.md` / `README_CN.md` |
| User / 试用�?| 安装、运行示例、理解限�?| �?README、`docs/07-release/`、`examples/` |
| Product / PO / 业务负责�?| 产品定位、业务架构、版本边�?| `docs/01-product/`、`docs/02-roadmap/` |
| Architect / 技术负责人 | 技术架构、模型、Runtime/Designer 边界 | `docs/03-architecture/` |
| Developer / 贡献�?| 构建、测试、依赖、安全、贡献流�?| `docs/04-development/` |
| Designer / UI/UX | 设计系统、交互规范、视觉资�?| `docs/06-design/` |
| QA / Release Manager | 发布门禁、验证、已知限�?| `docs/07-release/`、`docs/02-roadmap/` |
| AI Worker / PO Agent | 接手、任务执行、Batch、聊天规�?| `AGENTS.md`、`docs/05-ai-project-os/` |
| Maintainer / Governance | 文档治理、决策记录、归档规�?| `docs/00-project/` |

## 3. 文档分类

| 类别 | 目录 | 用户 | 内容边界 |
|---|---|---|---|
| Project / Governance | `docs/00-project/` | Maintainer、PO、AI Agent | 项目事实源、文档治理、决策记录、当前状�?|
| Product / Business | `docs/01-product/` | PO、评估者、业务负责人 | 产品定位、业务架构、产品边界、PRD |
| Roadmap / Planning | `docs/02-roadmap/` | PO、Release Manager、评估�?| Roadmap、milestone、release gate |
| Architecture / Model | `docs/03-architecture/` | 架构师、开发者、AI Agent | 技术架构、ProjectDocument、Runtime、Designer、协�?数据/事件模型 |
| Development / Engineering | `docs/04-development/` | 开发者、维护�?| 构建、测试、依赖、安全、CI、贡献规�?|
| AI Project OS | `docs/05-ai-project-os/` | AI Worker、PO Agent、维护�?| AI 接手、worker 协作、Batch、PO 代理规则 |
| Design / UX / Assets | `docs/06-design/` | UI/UX、产品、前端开�?| 设计系统、UI/UX、视觉资产、高保真交接 |
| Release / QA | `docs/07-release/` | QA、Release Manager、试用�?| 发布说明、发布检查、验证报告、已知限�?|
| Archive / Historical | `docs/archive/` | 维护者、审计追�?| 历史资料、过期文档、过程记录，只读追溯 |

## 4. 根入口规�?

根目�?`README.md` �?GitHub 默认渲染入口，固定为英文版，豁免 `_EN` 后缀�?

根目录中文入口固定为�?

```text
README_CN.md
```

�?README 必须提供两类导航�?

1. 按用户角色导航；
2. 按文档类别导航�?

�?README 不应只列内部文件清单，而应帮助不同用户�?1-2 次点击内进入所需文档�?

## 5. docs 入口规则

`docs/README.md` �?docs 目录�?GitHub 中的默认渲染入口，原则上使用英文，豁�?`_EN` 后缀�?

`docs/README_CN.md` 是中文文档中心入口�?

两个入口必须内容结构一致，至少包含�?

- 文档分类入口�?
- 用户角色入口�?
- 当前 canonical 文档入口�?
- 迁移期旧目录提示�?
- archive 不作为当前事实源的提醒�?

## 6. 普通长期文档命名规�?

�?README 特例外，长期文档必须使用 CN / EN 后缀区分语言�?

```text
<topic>_CN.md
<topic>_EN.md
```

示例�?

```text
documentation-governance-standard_CN.md
documentation-governance-standard_EN.md
technical-architecture_CN.md
technical-architecture_EN.md
```

迁移期已有无后缀文档不得继续扩散；后续通过 Atomic Task 逐步重命名或生成成对文档�?

## 7. 文档状态头规则

长期文档必须包含�?

```markdown
> Status: canonical / active / draft / archived / superseded
> Language: CN / EN
> Maintainer: Project Owner
> Last updated: YYYY-MM-DD
> Pair: <paired CN/EN document path>
```

README 特例也必须注明语言和配对入口，根目�?`README.md` �?`Pair` 应指�?`README_CN.md`�?

## 8. 内容组织规则

每类文档应形成从入口到细节的层级�?

```text
README / category entry
  �?overview / baseline
  �?detailed specs
  �?checklists / templates
  �?archive references
```

禁止�?

- 把产品、架构、开发、AI 协作规则混在同一目录�?
- 让旧 roadmap、旧 release、旧 handoff 继续作为当前入口�?
- �?archive 文档覆盖 canonical 文档�?
- 一个目录同时承担当前事实源和历史资料两种角色�?

## 9. 耦合处理规则

出现跨类内容时，以主要用户和主要决策类型确定目录�?

- 产品决策优先进入 `01-product/`�?
- 版本节奏进入 `02-roadmap/`�?
- 技术结构进�?`03-architecture/`�?
- 构建测试安全进入 `04-development/`�?
- AI 执行流程进入 `05-ai-project-os/`�?
- UI/UX 和视觉资产进�?`06-design/`�?
- 发布证据进入 `07-release/`�?
- 历史过程进入 `archive/`�?

跨目录引用允许，跨目录混放不允许�?

## 10. 重构执行顺序

1. 先固化本文规则；
2. 更新�?README / docs README 的用户入口；
3. 盘点现有文档分类�?CN/EN 缺失�?
4. 逐类迁移和重命名�?
5. 逐类补齐 CN/EN�?
6. 下架旧目录；
7. 增加防回归检查�?

## 11. 完成判定

docs 重构完成必须满足�?

- �?README 可按用户角色快速跳转；
- docs README 可按用户角色和文档类别快速跳转；
- 每类目录职责单一�?
- 每类文档有入口、基线、细节和归档边界�?
- 长期文档�?CN/EN 成对版本或明确缺失清单；
- 中文文档�?`_CN`，英文文档带 `_EN`�?
- README.md 特例仅用�?GitHub 默认英文入口�?
- 旧目录全部迁移、归档或删除�?
- archive 不再�?worker 误读为当前事实源�?
