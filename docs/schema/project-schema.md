# Project Schema

This document describes the first minimal project schema used by Huayan.

本文档描述 Huayan 当前第一版最小工程 schema。

## Top-Level Fields

- `schemaVersion`
- `projectId`
- `name`
- `entryPageId`
- `designResolution`
- `tags`
- `pages`
- `theme`

## 顶层字段

- `schemaVersion`
- `projectId`
- `name`
- `entryPageId`
- `designResolution`
- `tags`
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
  "tags": [],
  "pages": [],
  "theme": {}
}
```

## Notes

- `schemaVersion` is a data contract version, not the application version.
- `entryPageId` should reference one page in `pages`.
- `designResolution` describes the design-time reference size for the project.
- `tags` is optional for backward compatibility and defines the project-level tag manifest used by the static tag backend when present.
- `theme` is intentionally open-ended in this phase.

## 说明

- `schemaVersion` 表示数据契约版本，不等于应用版本。
- `entryPageId` 应引用 `pages` 中的某个页面。
- `designResolution` 表示工程的设计参考分辨率。
- `tags` 当前为兼容旧工程而保持可选；当该字段存在时，可作为工程级点位清单供静态点位后端直接使用。
- 当前阶段的 `theme` 保持开放结构。

## Implementation

Current C++ model:

- [`projectmodel.h`](/f:/workspace/scada/huayan/shared/core/project/projectmodel.h)
- [`projectmodel.cpp`](/f:/workspace/scada/huayan/shared/core/project/projectmodel.cpp)

Current JSON schema:

- [`project.schema.json`](/f:/workspace/scada/huayan/schemas/project.schema.json)
