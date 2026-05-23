# Tag Service Backends

This document records the current service-backed tag access path.

本文档记录当前基于服务层的点位访问路径。

## Active Contract

- QML still consumes the tag object through the stable `tagManager` context property
- C++ ownership is now created through `TagServiceFactory`
- `ITagService` remains the single application-facing abstraction

## 当前合同

- QML 仍然通过稳定的 `tagManager` 上下文属性使用点位对象
- C++ 侧通过 `TagServiceFactory` 创建具体服务实例
- `ITagService` 仍然是唯一的应用侧抽象接口

## Supported Backends

### `mock`

- default backend for Designer and Runtime
- keeps timer-driven simulated values
- useful for UI development and offline demos

### `static`

- loads tag definitions from a JSON file
- does not generate timer-driven values
- supports manual runtime writes through existing `updateTagValue(...)`
- provides a deterministic tag set for project loading, binding, and action validation
- Runtime can also build the static backend directly from `ProjectModel.tags` when `--project` is provided and no explicit tag backend is requested
- Designer now exposes project-level tags through a structured inspector editor backed by `ProjectModel.tags`

## 支持的后端

### `mock`

- Designer 和 Runtime 的默认后端
- 保留基于定时器的模拟值
- 适合离线开发和界面联调

### `static`

- 从 JSON 文件加载点位定义
- 不再自动生成模拟值
- 继续支持通过 `updateTagValue(...)` 做运行时写值
- 为工程加载、绑定验证、动作验证提供确定性的点位集合
- 当 Runtime 提供 `--project` 且未显式指定点位后端时，也可以直接从 `ProjectModel.tags` 构建静态点位集合

## Command Line Surface

Designer and Runtime now accept:

- `--tag-backend mock`
- `--tag-backend static --tag-file <file>`

If the requested backend cannot be created, the application falls back to `mock` and logs the reason.
When Runtime loads a project containing `tags`, it prefers that project-defined static set before falling back to `mock`.

## 命令行接口

Designer 和 Runtime 现在都支持：

- `--tag-backend mock`
- `--tag-backend static --tag-file <file>`

如果请求的后端创建失败，应用会回退到 `mock`，并输出失败原因。
当 Runtime 加载的工程自带 `tags` 且没有显式指定后端时，会优先使用工程内定义的静态点位集合。

## Static JSON Shape

The static backend accepts either:

- a root object containing `tags`
- or a top-level array of tag objects

Each tag object supports:

- `name` required
- `dataType` optional, default `double`
- `value` optional
- `description` optional
- `isValid` optional, default `true`

## 静态 JSON 结构

静态后端接受两种 JSON 形式：

- 包含 `tags` 字段的根对象
- 或直接以数组作为根节点

每个点位对象支持以下字段：

- `name` 必填
- `dataType` 可选，默认 `double`
- `value` 可选
- `description` 可选
- `isValid` 可选，默认 `true`
