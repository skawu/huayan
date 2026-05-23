# Huayan Project Brain：技术基线

> 版本：V1.1
> 最后更新：2026-05-07

---

## 1. 固定技术栈

| 层 | 技术 | 版本 / 约束 |
|---|---|---|
| UI 框架 | Qt | 6.8.3 |
| UI 语言 | QML | Qt 6.8.3 |
| 构建系统 | CMake + Ninja | CMake 3.25+ / Ninja 1.11+ |
| 后端语言 | C++ | C++17 |
| CI/CD | GitHub Actions | Ubuntu + Windows |
| 设计系统 | Huayan Industrial Design System | Qt/QML 原生实现 |

## 2. 绝对技术路线

必须坚持：

- Qt 6.8.3。
- QML。
- CMake。
- Qt 风格。
- Industrial Design System。
- 本地优先。
- 模型驱动。

明确不做：

- 不做 Web 重构。
- 不把 Designer 改成 Web 应用。
- 不把 Runtime 改成浏览器壳。
- 不用 React / Vue / Electron 替代 Designer 或 Runtime 主线。
- 不为短期展示引入与 Qt/QML 冲突的 UI 技术栈。

## 3. 核心结构

```text
huayan/
├── designer/          # Qt/QML Designer
├── runtime/           # Qt/QML Runtime
├── shared/            # C++ core + shared QML components
├── schemas/           # ProjectDocument / .hy schema
├── examples/          # 示例工程
├── tests/             # 测试
├── tools/             # 产品和验证脚本
└── docs/              # 项目、产品、设计、开发、发布文档
```

## 4. 模型驱动架构基线

```text
ProjectDocument (.hy)
  → RuntimeGraph
      → DataSourceNode
      → DataFlow
      → EventFlow
      → ProtocolAdapter
      → AlarmState
      → TrendService
      → QML View Binding
```

### 4.1 DataFlow

数据源节点到组件属性的数据流。

```text
DataSourceNode / Tag / sourcePath → Transform / Fallback → ComponentProperty
```

### 4.2 EventFlow

触发事件到 Runtime 分发和反馈的事件链。

```text
TriggerEvent → ActionModel → RuntimeDispatcher → Result / Log / State Feedback
```

### 4.3 ProtocolAdapter

外部协议进入 RuntimeDataBridge 的数据源节点。

```text
ExternalDevice / Broker → ProtocolAdapter → DataSourceNode → RuntimeDataBridge
```

### 4.4 AlarmState

由规则驱动的告警状态机。

```text
RuleDefinition + TagValue → AlarmStateMachine → active / acknowledged / cleared
```

### 4.5 TrendService

对 DataFlow / TagValue 进行采样、缓存和查询的时间序列服务。

```text
DataFlow / TagValue → SamplingPolicy → TimeSeriesBuffer → TrendView
```

## 5. RuntimeGraph 最小要求

V1.1.0.0 允许 RuntimeGraph 先作为轻量诊断结构落地，不要求完整图编辑器。

最小 RuntimeGraph 应包含：

- project id / version。
- dataSources。
- tags。
- bindingModels / DataFlow。
- actionModels / EventFlow。
- alarmRules / AlarmState。
- trend sampling nodes。
- QML root view。
- load errors / diagnostics。

## 6. 构建约束

- 优先使用项目定义的产品构建入口。
- 不允许执行者随意切换生成器。
- 不允许混用 make / nmake / Ninja。
- 不允许提交本地 build/dist/log 产物。
- docs-only PR 不应触发完整 Qt build。
- GUI 相关 PR 必须补宿主机验收。

## 7. GUI 验收基线

涉及以下内容时，CI 不能替代宿主机验收：

- Designer 首屏或 Inspector。
- Binding UI / Action UI。
- Runtime 无参数启动。
- Runtime `--project` 启动。
- install/package 解压运行。
- QML import / resources / platform plugin。
- 工业样例可视化加载。
