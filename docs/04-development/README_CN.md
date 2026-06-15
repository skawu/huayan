# Huayan 开发目录

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: docs/04-development/README.md
> Issue: #451, #694, #696

本目录是 Huayan 当前构建、测试、依赖、安全、CI 和工程验证规则的统一入口。

## 服务对象

- 需要本地构建与测试规则的开发者和贡献者。
- 需要读取安全、依赖和发布前工程门禁的维护者与 QA。
- 在创建或更新 PR 前必须完成本地验证的 AI worker。

## 目录职责

- 保存构建、测试、CI 成本、依赖审查、构建 Profile 和工程验证基线。
- 记录直接影响实现工作的开发环境与安全门禁规则。
- 将工程工作流规则与 AI 协调规则、架构决策分离。

## 推荐阅读入口

| 文档 | 作用 |
|---|---|
| `local-build-test-baseline.md` | 最小本地构建与验证基线。 |
| `ci-cost-and-trigger-strategy.md` | CI 配额策略与触发纪律。 |
| `dependency-and-build-profile-governance.md` | 依赖入口、供应链目录与 CMake 构建 Profile 治理。 |
| `audit-system.md` | 审计层级、发布前工程门禁与证据要求。 |
| `data-components-security-baseline.md` | 数据相关组件的安全边界。 |

## 不应放入本目录的内容

- 产品定位、路线图优先级或业务架构内容。
- 应属于 `../05-ai-project-os/` 的 AI 协调策略。
- 历史流程报告，这类内容后续应进入 `../archive/process/`。

## 与旧目录的迁移关系

- `docs/04-development/` 是当前开发与工程规则的目标目录。
- `docs/developer/`、`docs/user/` 等旧目录仍属于迁移债务，不能继续作为当前默认入口。
- 本任务只补齐 README 入口，不迁移工程文档正文。

## Archive 提醒

- 历史验证报告和 superseded 的工程流程材料应进入 `../archive/`，而不是继续与当前工程基线并列。
- Archive 内容可以用于追溯，但不能覆盖本目录中的当前开发规则。
