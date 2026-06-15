# Huayan 文档中心

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Pair: docs/README.md
> Issue: #443、#387、#619、#622、#624、#668

本文是 Huayan 文档体系的中文总入口，面向评审者、试用者、开发者、产品负责人、维护者和自动化执行者。

Huayan 是面向工业现场与工程交付的模型驱动工业应用平台。文档阅读应优先围绕“产品定位、当前状态、快速运行、能力成熟度、架构、开发贡献、发布门槛”展开；内部协作规范应作为维护者路径，而不是普通第三方读者的第一入口。

[English](README.md)

---

## 1. 按读者查找

| 读者 | 建议先读 | 目的 |
|---|---|---|
| 评审人 / 负责人 | `../README.md`、`00-project/project-status_CN.md`、`01-product/capability-map_CN.md` | 判断项目定位、成熟度和可评审范围。 |
| 试用者 / 用户 | `04-development/user-manual/designer-quickstart.md`、`04-development/user-manual/runtime-quickstart.md`、`07-release/` | 了解如何运行示例和当前限制。 |
| 产品 / 业务负责人 | `01-product/`、`02-roadmap/`、`00-project/project-positioning.md` | 理解产品边界、路线图和行业方向。 |
| 架构师 | `03-architecture/README_CN.md`、`03-architecture/project-schema.md`、`03-architecture/runtime-bindings.md`、`03-architecture/runtime-actions.md` | 理解模型、运行时、绑定、动作和协议边界。 |
| 开发者 / 贡献者 | `04-development/README_CN.md`、`04-development/developer-quickstart.md`、`04-development/cmake-build-and-install.md`、`../tests/README.md` | 构建、测试、依赖、编码和 PR 流程。 |
| UI/UX 设计者 | `06-design/README_CN.md`、`06-design/product-design-system-v1.md` | 理解工业设计系统和资源规范。 |
| QA / 发布负责人 | `07-release/README_CN.md`、`07-release/release-gates-v1.md` | 判断发布门槛和验证证据。 |
| 维护者 / 协作执行者 | `../AGENTS.md`、`05-ai-project-os/README_CN.md` | 按项目规则接手任务和回写结果。 |

---

## 2. 按文档类型查找

| 类型 | 目录 | 当前职责 |
|---|---|---|
| 项目与治理 | `00-project/` | 项目定位、当前状态、文档治理、项目宪章、文档索引。 |
| 产品与业务 | `01-product/` | 产品定义、业务架构、能力矩阵、行业方案和竞品材料。 |
| 路线图 | `02-roadmap/` | 版本路线图、阶段目标、发布门槛。 |
| 架构与模型 | `03-architecture/` | ProjectDocument、Runtime、Designer、绑定、动作、协议和部署架构。 |
| 开发工程 | `04-development/` | 构建、测试、依赖、安全、CI、贡献流程和用户手册。 |
| 内部协作 | `05-ai-project-os/` | 任务接手、工具适配、审查门禁和执行回写。 |
| 设计体系 | `06-design/` | 工业视觉、设计 Token、组件视觉、资源和资产规范。 |
| 发布与 QA | `07-release/` | 发布门槛、验收清单、截图证据、发布裁决。 |
| 历史归档 | `archive/` | 历史材料和审计记录，只作追溯，不覆盖当前事实源。 |

---

## 3. 推荐阅读组合

### 快速判断项目是否值得继续评估

1. `../README.md`
2. `00-project/project-positioning.md`
3. `00-project/project-status_CN.md`
4. `01-product/product-definition.md`
5. `01-product/capability-map_CN.md`

### 快速理解技术主线

1. `03-architecture/README_CN.md`
2. `03-architecture/project-schema.md`
3. `03-architecture/page-schema.md`
4. `03-architecture/runtime-bindings.md`
5. `03-architecture/runtime-actions.md`

### 快速进入开发

1. `04-development/README_CN.md`
2. `04-development/developer-quickstart.md`
3. `04-development/cmake-build-and-install.md`
4. `04-development/local-build-test-baseline.md`
5. `../tests/README.md`

---

## 4. 当前事实源优先级

当文档之间出现冲突时，按以下顺序判断：

```text
最新 main 代码与测试结果
  > 当前 GitHub Issue / PR
  > 根 README / AGENTS.md
  > canonical / canonical-draft 文档
  > support 文档
  > archive 历史材料
  > 聊天记录
```

聊天记录不能替代仓库中的 Issue、PR、代码、测试和文档。

---

## 5. 文档健康规则

- `README.md` / `README_CN.md` 面向第三方读者，不承载过多内部流程细节。
- `05-ai-project-os/` 面向维护者和自动化执行者，不应成为普通读者第一入口。
- `archive/` 只作历史追溯，不覆盖当前文档。
- 新增重要文档必须声明 Status、Language、Maintainer、Issue。
- 重要产品、架构、发布文档应尽量指向对应 Issue / PR / 示例 / 测试证据。
- 不允许将 Git 冲突标记、乱码占位或未验证内容合入 main。
