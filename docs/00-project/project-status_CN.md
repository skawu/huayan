# Huayan 当前项目状态

> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-15
> Issue: #668

本文面向第三方评审者、试用者和新贡献者，说明 Huayan 当前真实状态、可用范围、建设中能力和限制。若本文与最新 `main`、GitHub Issue / PR、CI 或发布记录不一致，以最新仓库事实为准。

---

## 1. 当前阶段

| 项 | 当前判断 |
|---|---|
| 项目定位 | 面向工业现场与工程交付的模型驱动工业应用平台。 |
| 当前成熟度 | 技术预览 / 基础框架阶段。 |
| 推荐用途 | 架构评审、技术预研、内部试用、二次开发验证、样板工程探索。 |
| 不推荐用途 | 未经验证直接用于生产现场或客户交付。 |
| 技术路线 | Qt 6 / QML / C++ / CMake，本地优先，Runtime First，模型驱动。 |
| 当前主线 | 打穿 ProjectDocument → DataFlow / EventFlow → Runtime 加载与验证闭环。 |

---

## 2. 当前已经形成的基础

| 能力 | 当前状态 | 说明 |
|---|---|---|
| 产品定位 | 已明确 | Huayan 不是传统 SCADA/HMI 替代品，而是模型驱动工业应用平台。 |
| 文档分区 | 已形成 | 已按项目、产品、路线图、架构、开发、AI 协作、设计、发布等目录分层。 |
| Designer / Runtime 边界 | 已形成基础 | Designer 创建工程模型，Runtime 加载并验证工程。 |
| ProjectDocument / ProjectModel | 已形成基础 | 作为工程事实源，承载页面、组件、绑定、动作等模型。 |
| Binding / Action 文档 | 已有架构材料 | 已有 Runtime 绑定和动作执行相关架构文档。 |
| 设计体系 | 已有基础 | 已有品牌、设计 token、工业视觉语义、资产规范等文档。 |
| 发布门槛意识 | 已形成 | `07-release/` 下已有 release gate、检查表和验收材料。 |
| 内部协作规范 | 较完整 | AI Project OS、Issue / PR、Owner Gate、Light OMO 等已有明确规则。 |

---

## 3. 当前建设中的能力

| 能力 | 当前判断 | 下一步 |
|---|---|---|
| DataFlow | 建设中 | 将 tag、BindingModel、RuntimeDataBridge 和 UI 属性形成可验证链路。 |
| EventFlow | 建设中 | 将 UI 信号、ActionModel、ActionExecutor 和 tag 写入形成可验证链路。 |
| ProtocolAdapter | 建设中 | 先以 Mock / Static / Modbus TCP / MQTT 等低风险路径验证接入边界。 |
| AlarmState / AlarmService | 规划 / 建设中 | 形成最小报警状态、确认和 Runtime 展示闭环。 |
| TrendService | 规划 / 建设中 | 形成最小趋势数据采样、缓存和展示闭环。 |
| Runtime 诊断 | 规划 / 建设中 | 提供工程加载、绑定错误、动作错误和数据质量诊断。 |
| 行业样板 | 规划 / 建设中 | 优先围绕煤矿或复杂工业场景建立可演示样板。 |

---

## 4. 当前限制

- 当前不应宣称生产可用。
- 当前不应宣称完整替代成熟商业 SCADA / HMI。
- 当前不应宣称完整 Historian、完整权限体系、完整审计追踪或完整插件市场已具备。
- 当前行业方案文档较多，但仍需要能力矩阵、样板工程和验证证据支撑。
- 当前内部协作文档较强，但第三方阅读路径仍需要持续简化。

---

## 5. 第三方评审建议路径

第三方评审 Huayan 时，建议按以下顺序判断：

1. 是否认可项目定位：`../README.md`、`project-positioning.md`。
2. 是否认可当前成熟度：本文档、`../01-product/capability-map_CN.md`。
3. 是否能运行示例：`../04-development/user-manual/` 与 `../07-release/`。
4. 是否理解架构：`../03-architecture/README_CN.md`、`../03-architecture/project-schema.md`、`../03-architecture/runtime-bindings.md`、`../03-architecture/runtime-actions.md`。
5. 是否能参与开发：`../04-development/README_CN.md`、`../04-development/developer-quickstart.md`、`../../tests/README.md`。

---

## 6. 当前最重要的下一步

```text
清理文档卫生
  -> 补齐项目状态与能力矩阵
  -> 聚焦一个 Runtime First 工业样板闭环
  -> 用示例、测试、截图和发布门槛证明能力
```

在此之前，不建议继续扩展新的治理概念或过多行业方向。
