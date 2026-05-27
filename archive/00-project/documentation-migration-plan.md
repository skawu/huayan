# Huayan 文档迁移、归档与删除计划

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-05-21
> Pair: docs/00-project/documentation-migration-plan_EN.md
> 关联：#387、#443

## 1. 目标

本文档定义 Huayan `docs/` Clean-room 重构的迁移、归档、合并、删除、双语补齐和防回归计划。

本轮目标不是继续给旧文档加 header，而是把文档体系从混乱状态重建为：

- 目标目录清晰；
- 当前事实源集中；
- 用户入口清晰；
- 历史资料隔离；
- 垃圾文档下架；
- CN / EN 成对维护；
- worker 不再从旧文档误领任务；
- 新增文档不会继续污染目录结构。

## 2. 执行原则

1. 先建规则，再做迁移。
2. 先固化信息架构和用户入口，再批量迁移。
3. 先迁移当前事实源，再处理历史资料。
4. 先归档可追溯材料，再删除无价值材料。
5. 删除必须单独 Issue、单独 PR、逐项说明。
6. 翻译补齐必须单独 Issue 或同类文档小批次 PR。
7. 不允许把文档迁移和业务代码修改混在一起。
8. 不允许 worker 自行扩大范围。
9. 所有迁移 PR 必须更新引用链接。

## 3. 当前问题分类

### 3.1 结构问题

当前 `docs/` 同时存在编号目录、非编号目录和旧编号目录：

- 目标编号目录：`00-project/`、`01-product/`、`02-roadmap/`、`03-architecture/`、`04-development/`、`05-ai-project-os/`、`06-design/`、`07-release/`；
- 非编号目录：`product/`、`design/`、`release/`、`developer/`、`architecture/`、`project-brain/`、`ai-governance/`、`epics/`、`records/`、`roles/`、`user/`；
- 旧编号目录：`02-architecture/`、`03-design/`、`06-epics/`、`07-audits/`、`08-records/`、`09-archive/`。

问题：目录含义重复，事实源分散，历史文档和当前文档混在一起。

### 3.2 内容问题

存在：

- 旧 SCADA 定义；
- 旧 V1.0.0.0 release 文档；
- 旧 V1.1.0.0 PRD 和设计交接；
- 旧 project-brain；
- 旧 developer 文档与 AI Project OS 重叠；
- 旧 architecture 目录与 `03-architecture/` 并存；
- 旧审计、records、epics 目录编号与目标目录冲突。

### 3.3 语言问题

存在中文 canonical、英文标题、英文段落、中文说明混杂的情况。

重构后原则：

- 根 `README.md` 固定为英文 GitHub 默认入口，豁免 `_EN`；
- 根 `README_CN.md` 固定为中文入口；
- `docs/README.md` 固定为英文文档中心入口，豁免 `_EN`；
- `docs/README_CN.md` 固定为中文文档中心入口；
- 普通长期文档使用 `<topic>_CN.md` / `<topic>_EN.md` 成对命名；
- 专有名词和路径保留英文。

## 4. 目标目录迁移矩阵

| 当前路径 | 目标路径 | 动作 | 优先级 | 说明 |
|---|---|---|---|---|
| `README.md` | 保持 | update | P0 | 英文 GitHub 默认入口，按用户角色导航 |
| `README_CN.md` | 保持 | update | P0 | 中文根入口，按用户角色导航 |
| `docs/README.md` | 保持 | update | P0 | 英文文档中心入口 |
| `docs/README_CN.md` | 新增 | create | P0 | 中文文档中心入口 |
| `docs/00-project/` | 保持 | keep/update | P0 | 项目级事实源与治理规则 |
| `docs/01-product/` | 保持 | keep/update | P0 | 产品事实源 |
| `docs/02-roadmap/` | 保持 | keep/update | P0 | 当前路线与 release gate |
| `docs/03-architecture/` | 保持 | keep/update | P0 | 技术架构事实源 |
| `docs/04-development/` | 保持 | keep/update | P0 | 开发、安全、依赖、测试、CI |
| `docs/05-ai-project-os/` | 保持 | keep/update | P0 | AI 协作操作系统 |
| `docs/06-design/` | 保持 | keep/update | P0 | 设计系统与视觉资产 |
| `docs/07-release/` | 保持 | keep/update | P0 | 发布记录与发布检查 |
| `docs/archive/` | 保持 | keep/update | P0 | 历史资料，只读追溯 |
| `docs/product/` | `01-product/`、`02-roadmap/`、`07-release/`、`archive/product/` | split/move/archive/delete | P1 | 混杂最严重，优先清理 |
| `docs/design/` | `06-design/`、`archive/design/` | split/move/archive/delete | P1 | 设计系统与旧 handoff 分离 |
| `docs/release/` | `07-release/`、`archive/release/` | split/move/archive | P1 | 历史 release 与当前 release 分离 |
| `docs/developer/` | `04-development/`、`05-ai-project-os/`、`archive/developer/` | split/move/archive/delete | P1 | 开发规范与 AI 规范分离 |
| `docs/architecture/` | `03-architecture/`、`archive/architecture/` | merge/archive/delete | P1 | 旧架构目录下架 |
| `docs/project-brain/` | `00-project/`、`05-ai-project-os/`、`archive/project-brain/` | merge/archive/delete | P2 | 旧项目大脑不再作为入口 |
| `docs/ai-governance/` | `05-ai-project-os/`、`archive/ai-governance/` | merge/archive/delete | P2 | 与 AI Project OS 合并 |
| `docs/epics/`、`docs/06-epics/` | `02-roadmap/`、`archive/epics/` | archive/delete | P2 | 旧 epic 不能作为当前队列 |
| `docs/records/`、`docs/08-records/` | `archive/records/` | archive/delete | P2 | 过程记录归档 |
| `docs/roles/` | `05-ai-project-os/`、`archive/roles/` | merge/archive/delete | P2 | 角色文档与 AI OS 合并 |
| `docs/user/` | `04-development/`、`07-release/`、未来用户文档目录 | review/move/archive | P2 | 用户快速开始文档需重新定位 |
| `docs/07-audits/` | `archive/audits/` 或 `04-development/` | archive/move | P2 | 旧审计目录编号冲突 |
| `docs/09-archive/` | `docs/archive/` | migrate/archive | P2 | archive 目录命名不一致 |
| `docs/02-architecture/` | `03-architecture/` 或 `archive/architecture/` | migrate/archive | P2 | 与目标编号冲突 |
| `docs/03-design/` | `06-design/` 或 `archive/design/` | migrate/archive | P2 | 与目标编号冲突 |

## 5. Phase A：信息架构与入口重基线

PO 代理先完成：

1. 新增 `documentation-information-architecture_CN.md` / `documentation-information-architecture_EN.md`；
2. 更新 `documentation-governance-standard.md`；
3. 更新 `documentation-target-tree.md`；
4. 更新本文档；
5. 更新 `docs/README.md` 为英文文档中心入口；
6. 新增 `docs/README_CN.md`；
7. 更新 `documentation-index.md` 指向新信息架构；
8. 回写 #387 / #236 后续 worker Batch。

## 6. Phase B：worker 盘点

worker 不直接迁移，先盘点：

1. 当前所有 docs 文件所属文档类别；
2. 当前所有 docs 文件目标用户；
3. 是否为当前事实源；
4. 是否已有 CN/EN 成对版本；
5. 是否缺失 `_CN` / `_EN`；
6. 是否位于目标目录；
7. 是否应迁移、归档、删除或翻译补齐。

输出为 inventory 文档，不直接批量改名。

## 7. Phase C：按类别迁移

按以下顺序拆 Atomic Task：

1. Project / Governance；
2. Product / Business；
3. Roadmap / Planning；
4. Architecture / Model；
5. Development / Engineering；
6. AI Project OS；
7. Design / UX / Assets；
8. Release / QA；
9. Archive / Historical。

## 8. Phase D：CN/EN 补齐

按类别建立翻译和配对任务：

- 先补入口文档；
- 再补 canonical 文档；
- 再补 active 文档；
- archive 文档默认不强制翻译，除非仍有对外参考价值。

## 9. Phase E：旧目录下架

旧目录完成迁移、归档或删除后，删除原目录或保留 superseded-directory README。

## 10. 删除候选规则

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

## 11. 验证标准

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
- 是否存在 worker 可误读的历史任务入口；
- 是否更新 CN/EN Pair 信息。

## 12. 完成口径

#387 完成必须满足：

1. #443 Phase A merged-main；
2. `docs/README.md` / `docs/README_CN.md` 成为文档中心入口；
3. Batch 盘点完成；
4. 旧目录完成迁移、归档或删除；
5. README / README_CN / AGENTS / docs/README 链接一致；
6. 文档目录白名单、链接检查、CN/EN Pair 检查进入工程流程；
7. 所有源分支删除；
8. #236 回写 batch completed。
