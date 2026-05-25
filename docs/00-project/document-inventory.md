# Huayan 文档盘点清单

> Status: active  
> Scope: document governance migration V1

本文档记录 Huayan 文档治理迁移阶段的主要文档状态、建议去向和处理方式。

## 文档状态

- `canonical`：当前事实源和执行入口。
- `active`：当前仍在使用。
- `reference`：参考资料，可引用但不是唯一事实源。
- `superseded`：已被新文档替代。
- `historical`：历史记录或审计材料。
- `obsolete-candidate`：待确认废弃。

## 迁移原则

1. `README.md` 保持仓库首页入口。
2. `docs/project-brain/vision.md` 的核心内容由 `docs/00-project/project-positioning.md` 承接。
3. `docs/project-brain/project-constitution.md` 的核心内容由 `docs/00-project/project-constitution.md` 承接。
4. `docs/project-brain/current-state.md` 的核心内容由 `docs/00-project/current-state.md` 承接。
5. 技术基线、产品策略、设计策略和历史审计材料后续分批迁移到新的分类目录。
6. 新 AI 接手入口迁移到 `docs/05-ai-project-os/new-chat-handoff.md`。
7. PR 门禁和开发规则迁移到 `docs/04-development/`。
8. Epic 文档迁移到 `docs/06-epics/`。
9. 审计报告迁移到 `docs/archive/audits/`。
10. 执行记录和状态快照迁移到 `docs/archive/records/`。
11. 被替代或历史文档迁移到 `docs/09-archive/`。

## 重要约束

迁移过程应采用“复制、校验、标记、归档”的方式，不应直接移除旧文档。GitHub 当前状态、open PR、open Issue 和 CI 状态始终优先于聊天记录。
