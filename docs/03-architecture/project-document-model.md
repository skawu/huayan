# ProjectDocument 顶层模型规范（已替代）

> Status: superseded
> Maintainer: Architecture Owner
> Last updated: 2026-07-29
> Superseded by: ADR-HY-008 and schemas/project-document.schema.json

本页原先混合了当前实现、目标模型、规划字段和具体工程实例，已失去规范效力。

## 现行结论

- ProjectDocument 是 Designer 持续编辑、保存和版本迁移的工程事实载体。
- `schemas/project-document.schema.json` 是唯一目标持久化格式机器事实源。
- `schemas/project.schema.json` 只承担旧 Runtime / 旧工程兼容角色。
- `schemas/project/project.schema.json` 是待裁决的元数据兼容候选，不得作为第二套根 Schema。
- 正式文档只描述字段、类型、约束、版本和兼容规则，不得包含完整或局部工程实例。
- RuntimeModelSnapshot 与 RuntimePackage 是派生运行产物，不替代 ProjectDocument。

## 使用限制

本页仅作为旧链接兼容指针。字段级定义、必填性、引用关系和兼容规则必须读取目标 Schema；架构语义必须读取 ADR-HY-008。旧内容可通过 Git 历史追踪，不在文档树中复制。
