# ADR-HY-004: OPC UA 语义对齐策略

- 状态：已采纳（2026-07-25）

## 背景

开发计划 G3 指出 `kit.schema.json` 仅建模 tag（components/tagTemplates/alarmRules/trendConfigs），无法表达 `objectTypes` / `methods` / `stateMachines`；而工业互操作目标要求与 OPC UA 伴随规范对齐。

## 决策

- 扩展 `schemas/assets/kit.schema.json`，新增可选 `objectTypes` / `methods` / `stateMachines` 字段（见 Step 3 实现与样例）。
- 锚定 OPC UA 伴随规范：
  - 9 个对齐：Pumps(40223)、PLCopen(30000)、PADIM(30081)、CompressedAir(40250-1)、Mining(40560) 等；
  - 12 个自建：Huayan 行业扩展对象类型。
- `objectTypes.baseType` 记录所继承的 OPC UA 对象类型标识，`stateMachineRef` 关联 `stateMachines[].id`。
- 先做"结构对齐"（字段可表达），再做"语义对齐"（具体变量/方法映射），不阻塞 P0 模板生产。

## 后果

- 套件可表达领域对象语义，为后续运行时语义绑定、跨系统互操作奠基。
- 与 ADR-HY-001 协同：扩展后的 kit JSON 仍由同一加载链路消费；kit 级语义当前由工具/校验层使用，不影响组件渲染。
