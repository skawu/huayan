# memory 内部归属索引

> 本索引只用于 `.agents/memory/` 层内部去重，不是 Huayan 项目事实的 Single Source of Truth。  
> 产品、架构、实现、任务和验证仍由 `AGENTS.md` 规定的正式所有者承担。  
> 最后复审：2026-08-06。

## memory-owned 条目

以下为未被 Rule/正式文档完整承接的稳定协作偏好：

| memory_id | 唯一归属 | source_type | source_ref | reviewed_on | 内容 |
|---|---|---|---|---|---|
| `preference.pr-review-six-point-summary` | `topics/user-preferences.md` | Project Owner collaboration preference | #1242 审计冻结矩阵；既有长期协作约定 | 2026-08-04 | 面向用户的 PR 快速审核优先使用"关联、做了什么、改动面、红线自检、验证、建议"6 要点；完整 finding 仍写入 PR |
| `preference.workspace-cleanup-discipline` | `topics/user-preferences.md` | Project Owner collaboration preference | #1275 PO 复核后用户质询裁决（2026-08-06） | 2026-08-06 | 任务完成≠仅 commit+push；工作区收尾必须清理临时文件且 `git status` 干净；工作目录即当前仓库，本地临时内容用完即清（即使被 gitignore 忽略）；禁 `git add .`/`-A`/`clean` |

## 导航文件

以下文件只提供上位事实入口，不拥有独立项目事实：

| 文件 | source_type | source_ref | reviewed_on | 导航范围 |
|---|---|---|---|---|
| `topics/user-preferences.md` | Rules / Owner preference | `AGENTS.md`、active Rules、#1242 | 2026-08-04 | 制度指针与独有 PR 摘要偏好 |
| `topics/env-build.md` | Formal guide / machine facts | `docs/zh-CN/07-开发指南/统一构建使用指南.md`、`build.cmd`、`build.sh`、Registry profiles | 2026-08-04 | 构建入口与环境选择 |
| `topics/architecture.md` | Effective ADR / machine facts | ADR-HY-007、`services/CMakeLists.txt`、Schema/代码/CMake | 2026-08-04 | 服务目录与当前实现入口 |
| `topics/known-defects.md` | GitHub dynamic facts | 当前 Issue/PR；legacy realtime 决策 #1243 | 2026-08-04 | 缺陷登记和失效规则 |
| `topics/tooling-traps.md` | Adapter / Skill | `.agents/adapters/manifest.json`、Registry 条件 Skill、当前 Issue/PR | 2026-08-04 | 工具适配与诊断入口 |

## 使用规则

- 只有确实由 memory 拥有的独有稳定摘要进入"memory-owned 条目"；
- Rule、正式文档、Schema、代码、CMake、测试和 GitHub 已拥有的事实只建立导航，不复制正文；
- 动态任务、缺陷、CI、分支和一次性验证不得登记为 memory-owned；
- 新增条目必须包含 `source_type`、`source_ref`、`reviewed_on` 和唯一归属；
- 来源失效、Issue 关闭或上位事实变化时，应删除/修订本层摘要，而不是覆盖上位事实；
- Agent 按需读取单个导航文件，不批量加载全部 topics。
