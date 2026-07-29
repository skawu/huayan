# Project Schema（已替代）

> Status: superseded
> Language: EN/CN
> Maintainer: Architecture Owner
> Last updated: 2026-07-29
> Superseded by: ADR-HY-008 and schemas/project-document.schema.json

本文档原先描述早期最小工程结构，现已由统一 ProjectDocument 持久化契约替代，不再作为字段事实源，也不再承载任何工程实例。

## 现行事实源

- 架构决策：`docs/zh-CN/04-系统架构/ADR/ADR-HY-008-ProjectDocument持久化契约.md`
- 唯一目标机器事实源：`schemas/project-document.schema.json`
- 旧 Runtime 工程兼容契约：`schemas/project.schema.json`
- 元数据兼容候选：`schemas/project/project.schema.json`

## 原字段范围

| 字段 | 类型 | 原必需性 | 迁移说明 |
|---|---|---:|---|
| `schemaVersion` | string | 是 | 以目标 Schema 的版本约束为准 |
| `projectId` | string | 是 | 以目标 Schema 的标识约束为准 |
| `name` | string | 是 | 以目标 Schema 的字段定义为准 |
| `entryPageId` | string | 是 | 以目标 Schema 的引用约束为准 |
| `designResolution` | object | 是 | 以目标 Schema 的尺寸约束为准 |
| `tags` | array | 原文为是 | 等待迁移映射确认 |
| `pages` | array | 是 | 以目标 Schema 的页面集合约束为准 |
| `theme` | object | 否 | 以目标 Schema 的主题定义为准 |

## 使用限制

本页只用于旧链接兼容和迁移追踪。不得据此新增字段、生成工程文件或判断 Runtime 兼容性。
