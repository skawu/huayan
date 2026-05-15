# Huayan 文档治理规则

> Status: canonical-draft  
> Target version: V1.1.0.0

## 1. 背景

Huayan 已进入全 AI 协作开发阶段。Project Brain、AI Project OS、审计制度、审计记录和执行规则不断增加，如果没有统一文档治理，新的 AI 执行者容易读取旧入口、误判项目定位或重复执行已完成任务。

本规则用于统一 `docs/` 目录职责、文档状态、迁移方式、归档策略和 AI 接手入口。

## 2. 文档状态

| 状态 | 含义 | 处理方式 |
| --- | --- | --- |
| canonical | 当前事实源和执行入口 | 必须优先读取，变更需 PR |
| active | 当前仍在使用 | 可维护，可按 Epic 更新 |
| reference | 参考资料 | 可引用，但不得作为唯一事实源 |
| superseded | 已被新文档替代 | 移入归档并指向替代文档 |
| historical | 历史记录或审计材料 | 保留追溯，不作为当前执行入口 |
| obsolete-candidate | 待确认废弃 | 进入审计清单，不直接删除 |

## 3. 目录结构

```text
docs/
  00-project/        项目定位、宪章、决策记录、文档治理
  01-product/        产品规划、PRD、用户材料
  02-architecture/   架构、模型、运行时和技术基线
  03-design/         工业设计系统、UI/UX、组件规范
  04-development/    开发规则、审计制度、构建验证
  05-ai-project-os/  AI Project OS、接手规则、治理自动化
  06-epics/          Epic 级任务入口
  07-audits/         审计报告和专项复盘
  08-records/        执行记录、批次记录、状态快照
  09-archive/        历史文档、被替代文档、归档材料
```

## 4. canonical 入口

新 AI 接手项目时，最小读取入口为：

1. `docs/00-project/project-positioning.md`
2. `docs/00-project/project-constitution.md`
3. `docs/05-ai-project-os/new-chat-handoff.md`
4. `docs/04-development/audit-system.md`
5. 当前任务关联的 `docs/06-epics/*.md`
6. GitHub latest main
7. GitHub open PR / merged PR / closed PR
8. GitHub open Issue / closed Issue
9. GitHub Actions CI 状态
10. GitHub remote branches

项目当前状态不再由手工状态文件维护。GitHub 实时状态是事实源。

## 5. 归档规则

重大审计、阶段复盘、执行偏差、分支生命周期审查、Issue/PR 治理审查必须进入 `docs/07-audits/` 或 `docs/08-records/`，不得只停留在聊天记录中。

被替代文档不得直接删除，应进入 `docs/09-archive/superseded/`，并说明替代文档路径。

## 6. 编码规则

所有 Markdown、YAML、JSON、Python、PowerShell 文本文件必须使用 UTF-8。任何文件不得包含中文被替换为连续问号乱码占位符的内容，不得包含 Unicode replacement char 或常见 mojibake 片段。

## 7. AI Project OS 原则

AI Project OS V1 采用 GitHub、Python、YAML/JSON、Markdown、GitHub Actions 的轻量方案。工具默认 dry-run，不自动合并 PR、不删除分支、不关闭 Issue、不直接写 main。真实写操作必须通过 Action Plan 和用户确认。

## 8. 不做事项

本治理规则不修改 Qt/QML/C++ 业务代码，不改变 Qt 6.8.3、QML、CMake、C++、Runtime First 和模型驱动主线。
