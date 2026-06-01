# ProjectDocument Top-level Model Specification

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: docs/03-architecture/project-document-model.md

## 1. Current Implementation vs Target Model Boundary

Huayan's engineering fact source is ProjectDocument / ProjectModel. The current V0.1.0.0 persistent implementation uses `ProjectModel` as the primary model; the ProjectDocument described in `docs` is the upper-level target model, used to guide future schema evolution.

Current persisted fields supported by the code and `schemas/project.schema.json` must take priority over planned fields. This document divides fields into:

- **Current effective fields**: Already supported by `ProjectModel::fromJson/toJson` and `schemas/project.schema.json`.
- **Planned extension fields**: Needed from a product and architecture standpoint, but currently cannot be directly written into the existing project schema in V0.1.0.0, otherwise they may be rejected by schema validation or dropped by round-trip save.

## 2. Current V0.1 Top-level Structure

The current schema uses ProjectModel as the engineering JSON root object:

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Minimal Demo",
  "entryPageId": "page-main",
  "designResolution": { "width": 1920, "height": 1080 },
  "tags": [],
  "pages": [],
  "theme": {}
}
```

## 3. Target ProjectDocument Wrapper Structure

A future schema migration may introduce an outer ProjectDocument wrapper structure:

```json
{
  "documentVersion": "1.0.0",
  "documentType": "huayan-project",
  "storageFormat": "json",
  "project": { /* ProjectModel */ },
  "metadata": { /* DocumentMetadata */ }
}
```

This wrapper structure is the target model and should not be directly materialized in the existing V0.1.0.0 project schema.

## 4. Version Fields

| Field | Location | Current Status | Description | Example |
|-------|----------|----------------|-------------|---------|
| schemaVersion | project.schemaVersion / current root object | Current effective | Project schema version | `1.0.0` |
| documentVersion | Top-level ProjectDocument | Planned extension | Document format version | `1.0.0` |
| projectVersion | project.projectVersion | Planned extension | Project own version | `0.1.0.0` |
| appVersion | project.appVersion or metadata | Planned extension | Application version that created the project | `0.1.0.0` |

## 5. Current Effective ProjectModel Fields

| Field | Type | Required | Description | Designer | Runtime |
|-------|------|----------|-------------|----------|---------|
| schemaVersion | string | ✅ | Schema version | Create | Read |
| projectId | string | ✅ | Project unique identifier | Create | Read-only |
| name | string | ✅ | Project name | Read/Write | Read-only |
| entryPageId | string | ✅ | Entry page ID | Read/Write | Read |
| designResolution | object | ✅ | `{width, height}` | Read/Write | Read |
| tags | array | | Tag definition list | Read/Write | Read |
| pages | array | ✅ | Page list | Read/Write | Read |
| theme | object | ✅ | Theme configuration | Read/Write | Read |

## 6. Planned Extension Fields

The following fields belong to the target ProjectDocument / future schema migration direction and are not effective fields of the current V0.1 schema:

| Field | Suggested Location | Purpose | V0.1 Handling |
|-------|--------------------|---------|---------------|
| metadata | ProjectDocument top-level | Project metadata | Document as planned, do not write directly into current root schema |
| projectVersion | project | Project own version | Introduce in a future schema migration |
| appVersion | project or metadata | Application version that created/saved the project | Introduce in a future schema migration |
| dataSources | project | Data source configuration | V0.1 can be handled by runtime configuration / service layer, incorporate into schema later |
| alarms | project | Alarm rules | V0.1 can be empty or external, incorporate into schema later |
| trends | project | Trend configuration | V0.1 can be empty or external, incorporate into schema later |

Example of planned metadata:

```json
{
  "name": "Huayan V1 Baseline",
  "description": "Huayan main example project",
  "industry": "mining",
  "targetRuntime": "0.1.0.0",
  "author": "",
  "createdAt": "2026-05-16T00:00:00Z",
  "updatedAt": "2026-05-16T00:00:00Z",
  "tags": []
}
```

## 7. Model Relationships

```text
ProjectDocument (target wrapper structure)
  ├── metadata                 Planned extension: document metadata
  └── project / ProjectModel   Current project main model
        ├── schemaVersion / projectId / name / entryPageId
        ├── designResolution
        ├── theme
        ├── tags[]               Current effective: Tag definitions
        │     └── tag           name / dataType / value / quality
        ├── pages[]              Current effective: Page list
        │     └── page
        │           ├── id / title / width / height / background
        │           └── items[]
        │                 └── item
        │                       ├── id / type / x / y / width / height
        │                       ├── properties
        │                       ├── bindings        Weak structure binding
        │                       ├── bindingModels[]  Structured binding
        │                       ├── actions          Weak structure action
        │                       └── actionModels[]   Structured action
        ├── dataSources[]        Planned extension: Data source configuration
        ├── alarms[]             Planned extension: Alarm rules
        └── trends[]             Planned extension: Trend configuration
```

## 8. DataFlow / EventFlow / RuntimeGraph Representation Boundaries

ProjectDocument is the project model fact source, but V0.1.0.0 does not require forming a standalone complete graph database or complex workflow engine.

| Model | Representation in ProjectDocument | Runtime Usage | V0.1 Boundary |
|-------|----------------------------------|---------------|---------------|
| DataFlow | Currently represented by `tags[]`, page `bindingModels[]`; `dataSources[]` is a planned extension | RuntimeDataBridge / BindingEngine reads and drives UI properties | Support minimal tag value / quality to Runtime pipeline |
| EventFlow | Represented by `actionModels[]` and component trigger events | ActionDispatcher consumes actions and writes tags or calls services | Support minimal UI event to action execution loop |
| RuntimeGraph | Runtime-generated runtime connection relationships after loading ProjectModel | Built internally by Runtime, not directly used as V0.1 persistence main model | V0.1 only requires derivability from the project model, not standalone storage |
| AlarmFlow | `alarms[]` planned extension | Runtime to consume later | V0.1 can be empty or external |
| TrendFlow | `trends[]` planned extension | Runtime to consume later | V0.1 can be empty or external |

## 9. ID / Reference Rules

- `projectId`: UUID v4 or slug (`huayan-v1-baseline`).
- `page.id`: `page-<n>` or `page-<slug>`.
- `item.id`: `<component-type>-<n>`.
- `actionModel.id`: `<item-id>-action-<trigger>`.
- `bindingModel.id`: `<item-id>-binding-<property>`.
- `tag.name`: Snake case (`temperature`, `motor_status`).
- Planned extension `dataSource.id`: `<type>-<n>`.
- Planned extension `alarm.id`: `alarm-<tag-or-domain>-<n>`.
- Planned extension `trend.id`: `trend-<tag-or-domain>-<n>`.

Reference rules:

- `bindingModel.sourceRef` references `tag.name` or data source output.
- `actionModel.targetRef` references `tag.name`, service ID, or component ID.
- Planned extension `dataSource.tagMappings[].tagName` must reference a defined tag, or be marked as pending by ProjectValidator on load.
- Planned extension `alarms[].sourceRef` and `trends[].sourceRef` preferentially reference `tag.name`.

## 10. Designer / Runtime Boundary

| Area | Designer | Runtime |
|------|----------|---------|
| project basic fields | Create, edit | Read-only load |
| pages structure | Create, edit | Read-only load |
| items layout | Create, edit | Read-only load |
| properties | Edit | Read + drive |
| bindings/bindingModels | Edit | Consume and execute |
| actions/actionModels | Edit | Consume and execute |
| tags | Edit | Read + update values |
| theme | Edit | Read |
| dataSources | Edit after future schema migration | V0.1 can be handled by service / runtime configuration |
| alarms | Edit after future schema migration | V0.1 can be ignored or read-only |
| trends | Edit after future schema migration | V0.1 can be ignored or read-only |

## 11. Minimum Project Example Acceptable by Current Schema

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Minimal Demo",
  "entryPageId": "page-main",
  "designResolution": { "width": 1920, "height": 1080 },
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5, "quality": 0 }
  ],
  "pages": [
    {
      "id": "page-main",
      "title": "Main",
      "width": 1920,
      "height": 1080,
      "items": [
        {
          "id": "card-temp",
          "type": "HyMetricCard",
          "x": 20,
          "y": 20,
          "width": 200,
          "height": 100,
          "properties": { "title": "Temperature" },
          "bindingModels": [
            {
              "id": "card-temp-binding-value",
              "sourceType": "tag",
              "sourceRef": "temperature",
              "sourcePath": "value",
              "targetProperty": "value"
            }
          ],
          "actionModels": []
        }
      ]
    }
  ],
  "theme": {}
}
```

## 12. Related Issues

- #247 WBS Master Index
- #260 Technical Architecture Planning
- #265 Product Definition
- #266 Release Gate
- #145 BindingModel Schema
- #148 ActionModel Schema
- #151 DataSourceNode
- #153 TagQuality
- #164 Project File Format Specification
