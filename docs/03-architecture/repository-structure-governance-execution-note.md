# 目录结构专项治理执行记录

> Status: audit-record
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Issue: #687

## 1. 记录目的

本文记录本轮目录结构专项治理的执行范围、偏差和后续修正要求。

## 2. 已完成事项

1. 建立目录治理总入口：#687。
2. 拆分子任务：#690、#691、#692、#693、#694、#695、#696、#697。
3. 新增目录结构治理基线文档：`docs/03-architecture/repository-structure-governance.md`。
4. 新增依赖入口与构建 Profile 治理文档：`docs/04-development/dependency-and-build-profile-governance.md`。
5. 新增 AI 与工具适配目录边界文档：`docs/05-ai-project-os/tool-directory-boundary.md`。
6. 更新 `docs/03-architecture/README.md`、`docs/03-architecture/README_CN.md`、`docs/04-development/README.md`、`docs/04-development/README_CN.md`。

## 3. 执行偏差

本轮执行中，`docs/03-architecture/repository-structure-governance.md` 首次创建时未显式指定分支，导致 GitHub Contents API 将该文件写入默认分支。

该行为不符合 Huayan “Issue -> branch -> PR -> validation -> review -> merge” 的常规治理习惯。

## 4. 修正措施

1. 已停止继续向默认分支直接写入。
2. 已从该提交创建专用分支：`docs/repository-structure-governance`。
3. 后续补充文档和索引更新均在专用分支上执行。
4. 本记录通过 PR 进入仓库，保留偏差透明记录。
5. 后续涉及代码迁移、target 重命名、构建默认行为变化、资源拆分或依赖入口调整时，必须单独 Issue / PR 执行。

## 5. 后续要求

1. 文档类治理任务也必须显式指定分支。
2. GitHub Contents API 创建文件时不得省略 `branch` 参数。
3. 总入口 Issue #687 应记录该偏差和修正措施。
4. 后续 Worker 应优先接手 #690、#691，并基于已落地文档继续完善，而不是重新开一套规范。
