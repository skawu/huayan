# RuntimeDataBridge sourcePath Rules

This document defines the current V1.1 RuntimeDataBridge data access contract.

## Runtime Data Path

Runtime data flows through one official path:

```text
ProjectDocument
-> BindingModel
-> BindingEngine
-> RuntimeDataBridge
-> StaticTagService
-> UI property
```

QML components should not read protocol or host data sources directly. Runtime reads project tags into an `ITagService`, exposes them through `RuntimeDataBridge`, and then applies binding values to component properties.

## Tag Format

Each runtime tag is identified by a stable tag name. In project JSON this is usually stored in `BindingModel.sourceRef`.

Valid tag examples:

```text
temperature
pump_01.pressure
overview_header_payload
video_alarm_rows
```

Dots may be part of the tag name. They do not imply nested object lookup. Nested lookup is controlled only by `sourcePath`.

## sourcePath Format

`sourcePath` is a dot-separated path resolved inside the tag info returned by `RuntimeDataBridge`.

Rules:

1. Empty `sourcePath` resolves as `value`.
2. `value` returns the tag value directly.
3. `value.title` reads the `title` field from an object tag value.
4. `value.0.state` reads index `0`, then field `state`, from an array tag value.
5. A missing segment returns the binding fallback when one is provided.
6. Invalid array indexes return the fallback.

Examples:

```text
sourceRef: overview_header_payload
sourcePath: value.title
result: tag.value.title

sourceRef: video_alarm_rows
sourcePath: value.0.state
result: tag.value[0].state

sourceRef: camera_tile_visible
sourcePath: value
result: tag.value
```

## BindingModel Example

```json
{
  "id": "binding-overview-title",
  "sourceRef": "overview_header_payload",
  "sourcePath": "value.title",
  "targetItemId": "overview-title",
  "targetProperty": "text",
  "enabled": true,
  "options": {
    "fallback": "Overview",
    "valueType": "string"
  }
}
```

Runtime resolves this as:

```text
RuntimeDataBridge.readTagValue("overview_header_payload", "value.title", "Overview")
```

The resolved value is converted by the Runtime QML binding layer and written to the target component property.

## RuntimeDataBridge Lifecycle

1. Runtime creates an `ITagService`.
2. If the project contains tags, Runtime loads them into `StaticTagService`.
3. Runtime creates `RuntimeDataBridge` with the selected `ITagService`.
4. RuntimeDataBridge caches all current tag info.
5. RuntimeDataBridge subscribes to `tagValueChanged`, `tagAdded`, and `tagRemoved`.
6. `BindingEngine` or Runtime QML reads values through `readTagValue`.
7. When a tag changes, RuntimeDataBridge refreshes its cache and emits `tagValueChanged`.
8. Runtime binding code updates the real UI property.

The bridge is the runtime data boundary for this batch. Protocol adapters must update tags through the service/bridge boundary instead of writing QML properties directly.
