# Page Schema

> Status: canonical
> Language: EN/CN
> Maintainer: Project Owner
> Last updated: 2026-05-27
> Moved from: docs/schema/page-schema.md

This document describes the first minimal page schema used by Huayan.

本文档描�?Huayan 当前第一版最小页�?schema�?

## Required Fields

- `id`
- `title`
- `width`
- `height`
- `background`
- `items`

## 必填字段

- `id`
- `title`
- `width`
- `height`
- `background`
- `items`

## Full Structure

```json
{
  "id": "page-001",
  "title": "总览",
  "width": 1920,
  "height": 1080,
  "background": "#1a1a2e",
  "items": [
    {
      "id": "item-001",
      "type": "IndustrialMetricCard",
      "x": 100,
      "y": 100,
      "width": 300,
      "height": 160,
      "properties": {
        "title": "主皮带速度",
        "value": "3.6",
        "unit": "m/s",
        "status": "normal",
        "trend": "stable"
      }
    }
  ]
}
```

## Fields Detail

### Page Level

| Field | Type | Required | Description |
|---|---|---|---|
| `id` | string | yes | Unique page identifier |
| `title` | string | yes | Page display title |
| `width` | number | yes | Canvas width in pixels |
| `height` | number | yes | Canvas height in pixels |
| `background` | string | yes | Background color (hex or named) |
| `items` | array | yes | List of widget instances on the page |

### Item Level

| Field | Type | Required | Description |
|---|---|---|---|
| `id` | string | yes | Unique item identifier within the page |
| `type` | string | yes | Widget type name |
| `x` | number | yes | X position on canvas |
| `y` | number | yes | Y position on canvas |
| `width` | number | yes | Widget width in pixels |
| `height` | number | yes | Widget height in pixels |
| `properties` | object | yes | Widget-specific property bag |

## Version History

- v1: Initial minimal schema with required fields only.
