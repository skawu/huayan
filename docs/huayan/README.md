# Huayan 文档目录

本目录用于沉淀 Huayan 项目的正式结果型文档，不存放过程文档、工作流说明和临时模板。

## 目录结构

```text
docs/huayan/
  scenario/
    scenario-architecture.md
  business/
    business-architecture.md
  contracts/
    service-interface-contract-spec.md
```

## 文档定位

| 目录 | 文档类型 | 定位 |
|---|---|---|
| `scenario/` | 场景架构文档 | 定义 Huayan 支持的行业门类、行业细类、应用场景和优先级 |
| `business/` | 业务架构文档 | 定义应用场景的统一业务抽象方式，包括业务对象、能力、关系、规则和闭环 |
| `contracts/` | 接口契约规范 | 定义服务开发前必须明确的数据接口、事件接口、数据结构、错误码和版本规则 |

## 当前未放入的文档

技术架构文档暂不在本次提交中创建。技术架构需要基于现有 Huayan 项目实现完成评估后，再形成最终结果文档。

以下内容不作为项目正式文档放入本目录：

- 文档编写过程说明；
- 技术架构设计流程文档；
- 临时模板文档；
- 尚未基于现有项目评估形成结论的技术架构草案。
