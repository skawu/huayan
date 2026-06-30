# Huayan 文档目录

本目录用于沉淀 Huayan 项目的正式文档。

## 目录结构

```text
docs/huayan/
  scenario/
    scenario-architecture.md
  business/
    business-architecture.md
    applications/
      underground-coal-main-transport-control.md
      fully-mechanized-mining-face-control.md
  technical/
    technical-architecture.md
  contracts/
    service-interface-contract-spec.md
```

## 文档说明

| 目录 | 文档类型 | 定位 |
|---|---|---|
| `scenario/` | 场景架构文档 | 定义 Huayan 支持的行业门类、行业细类、应用场景和优先级 |
| `business/` | 业务架构文档 | 定义应用场景的统一业务抽象方式，包括业务对象、业务能力、业务关系、业务规则和业务闭环 |
| `business/applications/` | 应用场景业务说明书 | 定义单个应用场景的业务对象、业务能力、业务关系、业务规则、业务闭环和技术输入 |
| `technical/` | 技术架构文档 | 定义 Huayan 模型驱动工业应用平台的分层架构、运行架构、服务架构和契约边界 |
| `contracts/` | 接口契约规范 | 定义服务开发前需要明确的数据接口、事件接口、数据结构、错误码和版本规则 |
