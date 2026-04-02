# Project Schema

This document describes the first minimal project schema used by Huayan.

本文档描述 Huayan 当前第一版最小工程 schema。

## Required Top-Level Fields

- `schemaVersion`
- `projectId`
- `name`
- `entryPageId`
- `designResolution`
- `pages`
- `theme`

## 顶层必填字段

- `schemaVersion`
- `projectId`
- `name`
- `entryPageId`
- `designResolution`
- `pages`
- `theme`

## Shape

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "demo-project",
  "name": "Demo Project",
  "entryPageId": "main",
  "designResolution": {
    "width": 1920,
    "height": 1080
  },
  "pages": [],
  "theme": {}
}
```

## Notes

- `schemaVersion` is a data contract version, not the application version.
- `entryPageId` should reference one page in `pages`.
- `designResolution` describes the design-time reference size for the project.
- `theme` is intentionally open-ended in this phase.

## 说明

- `schemaVersion` 表示数据契约版本，不等于应用版本。
- `entryPageId` 应引用 `pages` 中的某个页面。
- `designResolution` 表示工程的设计参考分辨率。
- 当前阶段的 `theme` 保持开放结构。

## Implementation

Current C++ model:

- [`projectmodel.h`](/f:/workspace/scada/huayan/shared/core/project/projectmodel.h)
- [`projectmodel.cpp`](/f:/workspace/scada/huayan/shared/core/project/projectmodel.cpp)

Current JSON schema:

- [`project.schema.json`](/f:/workspace/scada/huayan/schemas/project.schema.json)

