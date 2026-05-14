# Huayan AI Project OS 设计基线

AI Project OS 是 Huayan 面向全 AI 协作开发的项目治理系统。它不是新的业务功能，也不是 Web 后台，而是围绕 GitHub 事实源、Issue 任务池、PR 门禁、审计归档和人工确认机制建立的轻量治理框架。

## V1 范围

AI Project OS V1 采用：

- GitHub 作为事实源
- Markdown 作为治理文档载体
- YAML / JSON 作为结构化数据格式
- Python 脚本作为 dry-run 工具
- GitHub Actions 作为检查入口
- Action Plan 作为写操作前的人工确认材料

## 不做事项

V1 不引入外部数据库，不引入重型工作流平台，不自动合并 PR，不自动删除分支，不自动关闭 Issue，不直接写 main。

## 核心原则

1. 所有任务先进入 GitHub Issue 任务池。
2. 所有执行围绕 Issue、PR、CI 和 latest main。
3. 所有写操作先形成 Action Plan，经用户确认后再执行。
4. 所有重大审计进入 `docs/07-audits/`。
5. merged-main 才能称为完成。
