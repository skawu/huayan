# Huayan 文档目标目录结构

> 状态：canonical-draft
> 维护者：Project Owner
> 更新时间：2026-05-20
> 关联：#387

## 1. 目标

本文档定义 Huayan `docs/` 的目标目录结构。

本轮重构不是在旧目录上继续修补，而是把文档体系收敛为一套稳定、可维护、可审计、可迁移的结构。

## 2. 最终目录结构

```text
docs/
  README.md
  00-project/
  01-product/
  02-roadmap/
  03-architecture/
  04-development/
  05-ai-project-os/
  06-design/
  07-release/
  archive/
```

除 `README.md` 和上述目录外，`docs/` 根目录不得继续新增长期文档或长期目录。

## 3. 目录职责

### 3.1 `docs/README.md`

文档中心入口。

职责：

- 指向当前事实源；
- 说明目标目录结构；
- 标识迁移期目录；
- 防止 worker 从历史文档领取任务。

### 3.2 `docs/00-project/`

项目级事实源与治理规则。

允许内容：

- 项目定位；
- 项目宪章；
- 当前状态；
- 文档治理标准；
- 文档目录与迁移计划；
- 文档审计记录；
- 项目级决策记录。

当前核心文件：

```text
project-positioning.md
project-constitution.md
current-state.md
documentation-index.md
documentation-cleanup-audit.md
documentation-governance-standard.md
documentation-target-tree.md
documentation-migration-plan.md
scada-naming-compatibility-review.md
```

### 3.3 `docs/01-product/`

产品定位、产品基线和业务架构。

允许内容：

- 产品重基线；
- 业务架构；
- 产品定义；
- 领域模型；
- 当前有效 PRD 索引；
- 产品边界说明。

当前核心文件：

```text
product-rebaseline.md
business-architecture.md
```

### 3.4 `docs/02-roadmap/`

当前 roadmap、release gate、milestone。

允许内容：

- 当前 roadmap；
- 当前 release gate；
- milestone 对应说明；
- 版本推进状态。

当前核心文件：

```text
v0.1-runtime-release-gate.md
```

### 3.5 `docs/03-architecture/`

技术架构事实源。

允许内容：

- 总体技术架构；
- Runtime 架构；
- Designer 架构；
- ProjectDocument 模型；
- 通信、数据、部署、可观测性架构；
- 架构决策记录。

当前核心文件：

```text
technical-architecture.md
runtime-frontend-backend-mqtt-architecture.md
project-document-model.md
```

### 3.6 `docs/04-development/`

工程开发、安全、依赖、测试、CI、发布前工程门禁。

允许内容：

- 构建说明；
- 测试说明；
- 依赖审查；
- 安全门禁；
- SBOM 规范；
- CI 成本与触发策略；
- agent profile 中与开发环境相关的内容。

### 3.7 `docs/05-ai-project-os/`

AI 协作操作系统。

允许内容：

- AGENTS 相关接手文档；
- worker 协作规范；
- Atomic Task Gate；
- Batch Pipeline；
- PO 转发协议；
- Token 成本控制；
- AI 执行审计机制。

### 3.8 `docs/06-design/`

设计系统、UI/UX、视觉资产。

允许内容：

- 品牌系统；
- 设计令牌；
- 视觉基线；
- UI/UX 设计规范；
- 高保真设计交接；
- 视觉资产体系。

旧 `docs/design/` 的当前有效内容应迁移到此目录；临时 handoff、过期设计稿应进入 `archive/design/` 或删除候选。

### 3.9 `docs/07-release/`

发布记录、发布检查、版本说明。

允许内容：

- release notes；
- release checklist；
- known limitations；
- final verification；
- 视觉证据规则；
- 发布后复盘。

旧 release 记录不得作为当前发布裁决事实源，应移动到 `archive/release/` 或保留在 `07-release/` 的历史子目录中，并明确状态。

### 3.10 `docs/archive/`

历史资料，只读追溯。

允许内容：

- 历史过程记录；
- 已关闭任务的过程材料；
- 已被 canonical 替代但仍有追溯价值的文档；
- 旧版本 release 记录；
- 历史 audit 报告。

禁止：

- worker 从 archive 文档直接领取任务；
- archive 文档覆盖 current canonical；
- 在 archive 中继续维护当前规范。

## 4. 必须迁出的旧目录

以下目录不属于目标结构，必须迁移、归档或删除：

| 当前目录 | 目标处理 | 说明 |
|---|---|---|
| `docs/product/` | 迁移到 `01-product/`、`02-roadmap/`、`07-release/` 或 `archive/product/` | 产品文档混杂 roadmap、PRD、旧 SCADA 定义 |
| `docs/design/` | 迁移到 `06-design/` 或 `archive/design/` | 设计系统与旧 handoff 混杂 |
| `docs/release/` | 迁移到 `07-release/` 或 `archive/release/` | 当前 release 和历史 release 混杂 |
| `docs/developer/` | 迁移到 `04-development/` 或 `05-ai-project-os/` | 开发规范与 AI 规范混杂 |
| `docs/architecture/` | 迁移到 `03-architecture/` 或 `archive/architecture/` | 旧架构目录与新架构目录并存 |
| `docs/project-brain/` | 合并到 `00-project/`、`05-ai-project-os/` 或 `archive/project-brain/` | 旧项目大脑目录已不应作为入口 |
| `docs/ai-governance/` | 迁移到 `05-ai-project-os/` 或 `archive/ai-governance/` | 与 AI Project OS 重叠 |
| `docs/epics/` | 归档或迁移到 `02-roadmap/` | 旧 epic 文档不能作为当前队列 |
| `docs/records/` | 归档到 `archive/records/` | 过程记录 |
| `docs/roles/` | 合并到 `05-ai-project-os/` 或归档 | AI 角色说明重复 |
| `docs/user/` | 迁移到 `04-development/`、`07-release/` 或未来用户文档目录 | 用户快速开始文档需重新定位 |
| `docs/07-audits/` | 迁移到 `archive/audits/` 或 `04-development/` | 审计报告与目标目录编号冲突 |

## 5. 当前目录保留规则

迁移完成后，除 `archive/` 外，非目标目录应被删除。

如果某个旧目录仍需过渡保留，必须在该目录新增 `README.md`，写明：

- `Status: superseded-directory`；
- 替代目录；
- 禁止新增内容；
- 预计删除条件。

## 6. 文档命名规则

- 文件名使用 kebab-case。
- 中文文档文件名仍使用英文路径。
- 禁止使用空格、中文文件名、日期堆叠型临时文件名作为长期文档名。
- 版本型文档必须带明确版本或 milestone，如 `v0.1-runtime-release-gate.md`。
- 临时任务交接文件不得放在 canonical 目录根部。

## 7. 迁移优先级

### P0：事实源与入口

- `docs/README.md`
- `docs/00-project/*`
- `docs/01-product/*`
- `docs/03-architecture/*`
- `docs/05-ai-project-os/*`
- README / AGENTS 链接修正

### P1：旧目录拆分

- `docs/product/`
- `docs/design/`
- `docs/release/`
- `docs/developer/`
- `docs/architecture/`

### P2：历史资料归档

- `docs/project-brain/`
- `docs/ai-governance/`
- `docs/epics/`
- `docs/records/`
- `docs/roles/`
- `docs/user/`
- `docs/07-audits/`

## 8. 完成判定

目录重构完成必须满足：

1. `docs/README.md` 是唯一文档中心入口。
2. 目标目录存在且职责清晰。
3. 旧目录全部迁移、归档或删除。
4. README、README_CN、AGENTS、agent handoff 不再指向旧目录作为事实源。
5. 无 broken links。
6. 无未归类 docs 文件。
7. archive 文档不能被误读为当前事实源。
