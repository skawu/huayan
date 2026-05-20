# Huayan 文档迁移、归档与删除计划

> 状态：canonical-draft
> 维护者：Project Owner
> 更新时间：2026-05-20
> 关联：#387

## 1. 目标

本文档定义 Huayan `docs/` Clean-room 重构的迁移、归档、合并和删除计划。

本轮目标不是继续给旧文档加 header，而是把文档体系从混乱状态重建为：

- 目标目录清晰；
- 当前事实源集中；
- 历史资料隔离；
- 垃圾文档下架；
- worker 不再从旧文档误领任务；
- 新增文档不会继续污染目录结构。

## 2. 执行原则

1. 先建规则，再做迁移。
2. 先迁移当前事实源，再处理历史资料。
3. 先归档可追溯材料，再删除无价值材料。
4. 删除必须单独 Issue、单独 PR、逐项说明。
5. 不允许把文档迁移和业务代码修改混在一起。
6. 不允许 worker 自行扩大范围。
7. 所有迁移 PR 必须更新引用链接。

## 3. 当前问题分类

### 3.1 结构问题

当前 `docs/` 同时存在编号目录和非编号目录：

- 编号目录：`00-project/`、`01-product/`、`02-roadmap/`、`03-architecture/`、`04-development/`、`05-ai-project-os/`、`07-audits/`；
- 非编号目录：`product/`、`design/`、`release/`、`developer/`、`architecture/`、`project-brain/`、`ai-governance/`、`epics/`、`records/`、`roles/`、`user/`。

问题：目录含义重复，事实源分散，历史文档和当前文档混在一起。

### 3.2 内容问题

存在：

- 旧 SCADA 定义；
- 旧 V1.0.0.0 release 文档；
- 旧 V1.1.0.0 PRD 和设计交接；
- 旧 project-brain；
- 旧 developer 文档与 AI Project OS 重叠；
- 旧 architecture 目录与 `03-architecture/` 并存；
- 旧审计目录编号与目标 release 目录冲突。

### 3.3 语言问题

存在中文 canonical、英文标题、英文段落、中文说明混杂的情况。

迁移后原则：

- 中文 canonical 文档使用中文正文；
- 英文入口只保留 `README.md`；
- 未来英文镜像统一放 `docs/en/`；
- 专有名词和路径保留英文。

## 4. 目标目录迁移矩阵

| 当前路径 | 目标路径 | 动作 | 优先级 | 说明 |
|---|---|---|---|---|
| `docs/README.md` | 保持 | keep | P0 | 新文档中心入口 |
| `docs/00-project/` | 保持 | keep/update | P0 | 项目级事实源与治理规则 |
| `docs/01-product/` | 保持 | keep/update | P0 | 产品事实源 |
| `docs/02-roadmap/` | 保持 | keep/update | P0 | 当前路线与 release gate |
| `docs/03-architecture/` | 保持 | keep/update | P0 | 技术架构事实源 |
| `docs/04-development/` | 保持 | keep/update | P0 | 开发、安全、依赖、测试、CI |
| `docs/05-ai-project-os/` | 保持 | keep/update | P0 | AI 协作操作系统 |
| `docs/product/` | `01-product/`、`02-roadmap/`、`07-release/`、`archive/product/` | split/move/archive/delete | P0 | 混杂最严重，优先清理 |
| `docs/design/` | `06-design/`、`archive/design/` | split/move/archive/delete | P1 | 设计系统与旧 handoff 分离 |
| `docs/release/` | `07-release/`、`archive/release/` | split/move/archive | P1 | 历史 release 与当前 release 分离 |
| `docs/developer/` | `04-development/`、`05-ai-project-os/`、`archive/developer/` | split/move/archive/delete | P1 | 开发规范与 AI 规范分离 |
| `docs/architecture/` | `03-architecture/`、`archive/architecture/` | merge/archive/delete | P1 | 旧架构目录下架 |
| `docs/project-brain/` | `00-project/`、`05-ai-project-os/`、`archive/project-brain/` | merge/archive/delete | P2 | 旧项目大脑不再作为入口 |
| `docs/ai-governance/` | `05-ai-project-os/`、`archive/ai-governance/` | merge/archive/delete | P2 | 与 AI Project OS 合并 |
| `docs/epics/` | `02-roadmap/`、`archive/epics/` | archive/delete | P2 | 旧 epic 不能作为当前队列 |
| `docs/records/` | `archive/records/` | archive/delete | P2 | 过程记录归档 |
| `docs/roles/` | `05-ai-project-os/`、`archive/roles/` | merge/archive/delete | P2 | 角色文档与 AI OS 合并 |
| `docs/user/` | `04-development/`、`07-release/`、未来用户手册目录 | review/move/archive | P2 | 先评估，不直接保留旧目录 |
| `docs/07-audits/` | `archive/audits/` 或 `04-development/` | archive/move | P2 | 旧审计目录编号冲突 |

## 5. Canonical 文档保留清单

以下文档必须保留并优先修正引用：

```text
docs/README.md
docs/00-project/project-positioning.md
docs/00-project/project-constitution.md
docs/00-project/current-state.md
docs/00-project/documentation-governance-standard.md
docs/00-project/documentation-target-tree.md
docs/00-project/documentation-migration-plan.md
docs/01-product/product-rebaseline.md
docs/01-product/business-architecture.md
docs/02-roadmap/v0.1-runtime-release-gate.md
docs/03-architecture/technical-architecture.md
docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md
docs/03-architecture/project-document-model.md
docs/05-ai-project-os/agent-handoff-index.md
docs/05-ai-project-os/huayan-agent-context-pack.md
docs/05-ai-project-os/ai-development-standard.md
```

## 6. 第一批必须下架或归档的文档组

### 6.1 旧产品与 roadmap 文档

处理策略：

- 当前仍有效内容合并到 `01-product/` 或 `02-roadmap/`；
- 旧版本规划和旧 SCADA 定义归档到 `archive/product/`；
- 重复草稿进入 delete-candidate。

目标目录：

```text
docs/01-product/
docs/02-roadmap/
docs/archive/product/
```

### 6.2 旧 release 文档

处理策略：

- 当前 release gate 留在 `02-roadmap/`；
- 历史 release notes、known limitations、final verification 迁移到 `archive/release/v1.0.0.0/`；
- 后续正式 release 文档进入 `07-release/`。

### 6.3 旧设计文档

处理策略：

- 设计系统、设计令牌、视觉资产规范迁移到 `06-design/`；
- 旧任务型 handoff 迁移到 `archive/design/`；
- 重复设计草稿进入 delete-candidate。

### 6.4 旧 developer 文档

处理策略：

- 构建、测试、CI、安全、依赖迁移到 `04-development/`；
- AI 执行、worker、handoff 迁移到 `05-ai-project-os/`；
- 已被新规范替代的旧文档归档或删除。

### 6.5 旧 project-brain 文档

处理策略：

- 仍有效的项目原则合并到 `00-project/`；
- AI 执行规则合并到 `05-ai-project-os/`；
- 原目录整体迁移到 `archive/project-brain/` 后删除原目录。

## 7. 删除候选规则

删除候选必须满足至少一个条件：

1. 内容已完全进入 canonical 文档；
2. 内容是一次性任务过程，Issue / PR 已保留完整历史；
3. 内容与当前定位冲突且无追溯价值；
4. 重复文件，且没有额外有效信息；
5. 文件会误导 worker 直接执行历史任务；
6. 文件长期无人引用且不属于审计、合规、安全、发布证据。

删除 PR 必须包含：

- 删除文件列表；
- 每个文件删除原因；
- 替代文档或 GitHub Issue/PR；
- 链接检查结果；
- 回滚方式。

## 8. 执行 Batch 拆分

### Batch A：入口与事实源修正

目标：让 docs 有唯一入口，README / AGENTS 不再误导。

Atomic Tasks：

1. 更新 `README.md`、`README_CN.md`、`AGENTS.md`、`agent-handoff-index.md` 指向 `docs/README.md` 和新治理标准。
2. 更新 `documentation-index.md`，改为与 `docs/README.md` 一致的中文入口。
3. 检查 canonical 链接是否存在。

### Batch B：产品与 roadmap 目录清理

目标：清理 `docs/product/`。

Atomic Tasks：

1. 迁移有效产品定义到 `01-product/`。
2. 迁移当前 roadmap 到 `02-roadmap/`。
3. 归档旧 SCADA 定义与旧版本规划。
4. 提交 delete-candidate 清单。

### Batch C：设计目录清理

目标：清理 `docs/design/`。

Atomic Tasks：

1. 迁移设计系统到 `06-design/`。
2. 归档旧 handoff 到 `archive/design/`。
3. 删除重复草稿候选。

### Batch D：release 目录清理

目标：清理 `docs/release/`。

Atomic Tasks：

1. 迁移历史 release 到 `archive/release/`。
2. 建立 `07-release/README.md`。
3. 保留未来发布模板。

### Batch E：developer / architecture / project-brain 清理

目标：清理旧开发、架构、项目大脑目录。

Atomic Tasks：

1. `docs/developer/` 拆分到 `04-development/` 和 `05-ai-project-os/`。
2. `docs/architecture/` 合并到 `03-architecture/` 或 archive。
3. `docs/project-brain/` 合并后归档。

### Batch F：剩余旧目录下架

目标：清理 `ai-governance/`、`epics/`、`records/`、`roles/`、`user/`、`07-audits/`。

Atomic Tasks：

1. 合并有效 AI 规范。
2. 归档 records / audits。
3. 下架旧 roles / epics / user。
4. 删除空目录和无价值文件。

### Batch G：防回归机制

目标：防止 docs 再次失控。

Atomic Tasks：

1. 增加 docs 目录白名单检查。
2. 增加 Markdown 链接检查。
3. 增加文档状态头检查。
4. 增加文档语言一致性抽检说明。

## 9. 验证标准

每个 Batch 完成后必须验证：

```bash
git diff --check
```

并进行人工检查：

- 目标目录是否正确；
- 链接是否有效；
- 是否存在旧目录新增；
- 是否有中英文无规则混写；
- 是否误删合规、安全、发布证据；
- 是否存在 worker 可误读的历史任务入口。

## 10. 完成口径

#387 完成必须满足：

1. Phase 0 三份治理文档 merged-main；
2. `docs/README.md` merged-main；
3. Batch A-G 全部拆分为 Atomic Tasks；
4. 旧目录完成迁移、归档或删除；
5. README / README_CN / AGENTS / docs/README 链接一致；
6. 文档目录白名单和链接检查进入工程流程；
7. 所有源分支删除；
8. #236 回写 batch completed。
