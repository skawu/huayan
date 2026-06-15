# Huayan 产品能力成熟度矩阵

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Issue: #668

本文用于说明 Huayan 当前产品能力成熟度。它不是路线图承诺，而是第三方评审时的当前状态说明。若本文与最新 Issue、PR、代码、测试或发布记录不一致，以最新仓库事实为准。

---

## 1. 状态定义

| 状态 | 含义 |
|---|---|
| 已有基础 | 已有代码、文档或示例基础，但仍需补测试、补体验或补边界。 |
| 最小闭环 | 已能通过一条受限路径演示或验证。 |
| 建设中 | 已有设计或部分实现，但尚未形成稳定闭环。 |
| 规划中 | 有方向，但尚缺实现证据。 |
| 暂不纳入 | 当前阶段不作为主线目标。 |

---

## 2. 核心平台能力

| 能力项 | 当前状态 | 证据入口 | 下一步 |
|---|---|---|---|
| 产品定位 | 已有基础 | `docs/01-product/product-definition.md`、`docs/00-project/project-positioning.md` | 保持模型驱动工业应用平台口径。 |
| ProjectDocument / ProjectModel | 已有基础 | `docs/03-architecture/project-schema.md` | 补兼容策略、迁移规则和 Runtime 诊断。 |
| 页面 / 组件模型 | 已有基础 | `docs/03-architecture/page-schema.md` | 补更多组件模型示例和 schema 验证。 |
| Designer | 已有基础 | `docs/04-development/user-manual/designer-quickstart.md`、`docs/06-design/` | 聚焦模型编辑、绑定和动作配置。 |
| Runtime | 已有基础 | `docs/04-development/user-manual/runtime-quickstart.md`、`docs/03-architecture/` | 强化加载、诊断、错误显示和样板验证。 |
| Binding / DataFlow | 最小闭环 / 建设中 | `docs/03-architecture/runtime-bindings.md` | 扩组件覆盖、数据质量和异常诊断。 |
| Action / EventFlow | 建设中 | `docs/03-architecture/runtime-actions.md` | 打通 UI 信号到动作执行的最小链路。 |
| ProtocolAdapter | 建设中 | `docs/03-architecture/api-reference/` | 先验证 Mock / Static / Modbus TCP / MQTT 的受控接入边界。 |
| AlarmState / AlarmService | 规划 / 建设中 | `docs/04-development/user-manual/alarm-configuration.md` | 形成最小报警状态、确认和 Runtime 展示闭环。 |
| TrendService | 规划中 | `docs/02-roadmap/` | 形成最小趋势采样、缓存、展示和验证路径。 |
| Runtime 诊断 | 规划 / 建设中 | `docs/07-release/`、`docs/03-architecture/` | 补工程加载、绑定错误、动作错误和数据质量诊断。 |

---

## 3. 工程交付能力

| 能力项 | 当前状态 | 证据入口 | 下一步 |
|---|---|---|---|
| 本地构建 | 已有基础 | `docs/04-development/cmake-build-and-install.md`、`docs/04-development/local-build-test-baseline.md` | 保持 CMake / CTest 可执行。 |
| 测试与验证 | 已有基础 | `tests/README.md`、`docs/07-release/` | 把能力与测试、截图、示例工程绑定。 |
| CI / 门禁 | 已有基础 | `docs/04-development/ci-workflow-guide.md` | 补文档冲突标记检查、编码检查和 PR 模板检查。 |
| 依赖与许可证 | 已有基础 | `docs/DEPENDENCY_REVIEW.md`、`docs/SBOM_SPEC.md` | 持续规避不可控依赖。 |
| 发布门槛 | 已有基础 | `docs/07-release/release-gates-v1.md` | 增加当前发布状态页，把门槛和实际能力绑定。 |
| 行业样板交付 | 规划 / 建设中 | `docs/01-product/industry-plans/` | 优先选择一个复杂工业样板形成评审级闭环。 |

---

## 4. 当前最小可信闭环

当前阶段最应优先证明的产品闭环是：

```text
ProjectDocument
  -> 页面 / 组件模型
  -> Tag / DataFlow
  -> BindingModel
  -> RuntimeDataBridge
  -> Runtime 加载与显示
  -> Action / EventFlow
  -> Alarm / Trend 最小服务
  -> 一个工业样板工程
```

只有当上述链路能被示例、测试、截图和发布门槛证明时，Huayan 才能从“技术预览”进入“工程试用”。

---

## 5. 当前不应过早承诺的能力

- 完整生产级替代成熟商业工业软件。
- 完整 Historian。
- 完整权限、审计追踪和多租户体系。
- 完整插件市场或模板市场。
- IEC 61499 深度集成已完成。
- 视频融合能力已成为主线产品能力。
- 未经验证的生产环境部署能力。
