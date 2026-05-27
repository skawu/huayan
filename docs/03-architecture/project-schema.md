# Project Schema

> Status: canonical
> Language: EN/CN
> Maintainer: Project Owner
> Last updated: 2026-05-27
> Moved from: docs/schema/project-schema.md

This document describes the first minimal project schema used by Huayan.

本文档描�?Huayan 当前第一版最小工�?schema�?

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

## Full Structure

```json
{
  "schemaVersion": "1.0",
  "projectId": "proj-001",
  "name": "煤矿皮带集控",
  "entryPageId": "page-overview",
  "designResolution": {
    "width": 1920,
    "height": 1080
  },
  "tags": [
    {
      "id": "tag-speed-01",
      "name": "belt_speed_01",
      "source": "simulator",
      "dataType": "float"
    }
  ],
  "pages": [
    {
      "$ref": "page-schema.md"
    }
  ],
  "theme": {
    "primaryColor": "#1890ff",
    "backgroundColor": "#1a1a2e",
    "fontFamily": "sans-serif"
  }
}
```

## Fields Detail

| Field | Type | Required | Description |
|---|---|---|---|
| `schemaVersion` | string | yes | Schema version identifier |
| `projectId` | string | yes | Unique project identifier |
| `name` | string | yes | Project display name |
| `entryPageId` | string | yes | ID of the first page loaded by Runtime |
| `designResolution` | object | yes | Canvas size for Designer editing |
| `tags` | array | yes | List of runtime data tags |
| `pages` | array | yes | List of page objects |
| `theme` | object | no | Visual theme overrides |

## Version History

- v1: Initial minimal schema with project identity, tags, pages, and theme.
