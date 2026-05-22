# EventFlow Batch B 技术方案与接口收口

> 目标版本：V0.1.0.0  
> 关联 Epic：`docs/epics/epic-v1.1-eventflow.md`  
> 前置依赖：Batch A DataFlow 闭环（feature/v1.1-model-driven-batch-a）  
> 状态：技术方案已确认，待实现

---

## 1. Batch B 目标

在 Batch A DataFlow 闭环基础上，建立 EventFlow 最小闭环：

```text
TriggerEvent → ActionModel → RuntimeDispatcher → Result / Log / State Feedback
```

## 2. 当前实现基线

### 2.1 已存在的代码与模型

| 组件 | 文件 | 状态 |
|------|------|------|
| IActionExecutor 接口 | `shared/core/services/iactionexecutor.h` | ✅ 已定稿 |
| ActionExecutor 实现 | `shared/core/services/impl/actionexecutor.h/.cpp` | ✅ 支持 writeTag/setProperty/switchPage |
| [新增] toggleVisible | `shared/core/services/impl/actionexecutor.h/.cpp` | ✅ Batch B 新增 |
| FlowRuntime 编排器 | `shared/core/services/impl/flowruntime.h/.cpp` | ✅ 连接 BindingEngine + ActionExecutor + RuntimeDataBridge |
| HyRuntimeScene 事件注册 | `runtime/qml/app/HyRuntimeScene.qml` | ✅ actionMapFromModels + registerActions |
| actionModels schema | `schemas/page.schema.json` | ✅ Batch B 新增定义 |
| baseline 示例 | `examples/projects/v1/huayan-v1-baseline.hy` | ✅ 已含 actionModels 示例 |

### 2.2 支持的 EventFlow 类型

| 类型 | QML executeAction | C++ ActionExecutor | Schema 定义 |
|------|:---:|:---:|:---:|
| writeTag | ✅ | ✅ | ✅ |
| setProperty | ✅ | ✅ | ✅ |
| switchPage | ✅ | ✅ | ✅ |
| toggleVisible | ✅ | ✅ [新增] | ✅ [新增] |

## 3. 新增内容（Batch B 完成项）

### 3.1 Schema 定义补齐

`schemas/page.schema.json` 已新增：
- `bindingModels` — 结构化 DataFlow 模型（可选，数组）
- `actionModels` — 结构化 EventFlow 模型（可选，数组）
  - 必填字段：`id`, `type`, `trigger`
  - 可选字段：`title`, `enabled`, `parameters`
  - 支持 type 枚举：`writeTag`, `setProperty`, `switchPage`, `toggleVisible`

### 3.2 C++ ActionExecutor 扩展

`toggleVisible` 类型实现：
- 查找目标：`targetId` → `targetName` → source fallback
- 可见性判定：`signalValue` → params.value → 当前状态取反
- 支持字符串规范化判断（`"false"`/`"0"`/`"off"`/`"hidden"`）
- 日志输出与 actionExecuted/actionFailed 信号

### 3.3 EventFlow 数据流

```
ProjectDocument (.hy)
  └── page.items[].actionModels[]
       └── id: "action-overview-open-video"
           type: "switchPage"
           trigger: "openSummary"          ← QML signal name
           enabled: true
           parameters:
             pageId: "page-video"

Runtime 加载:
  HyRuntimeScene.registerActions(target, itemData, componentMeta)
    ├── actionMapFromModels(itemData)     ← 解析 actionModels → actionMap
    ├── target[signalName].connect(...)   ← 连接 QML signal
    └── → executeAction(spec, value, target)

C++ ActionExecutor (可选路径):
  registerActions(actions, source)
  executeAction(actionId, signalValue)
    ├── writeTag → RuntimeDataBridge.updateTagValue()
    ├── setProperty → QObject::setProperty()
    ├── switchPage → sceneRoot.selectPage()
    └── toggleVisible → target.visible = !visible
```

## 4. Runtime 执行路径（双轨制）

EventFlow 在 Runtime 中有两种执行路径：

### 4.1 QML 直通路径（默认）

```
QML signal → HyRuntimeScene.executeAction() 
           → tagServiceRef / widgetById / selectPage 直接操作
```

用途：运行时高性能路径，不绕道 C++。

### 4.2 C++ ActionExecutor 路径

```
QML signal → C++ ActionExecutor.executeAction()
           → RuntimeDataBridge / QObject::setProperty / sceneRoot.selectPage
```

用途：需要暂停/恢复控制、权限审计、结构化日志时使用。

### 4.3 选择策略

- 默认使用 QML 直通路径（性能优先）
- 当 `flowRuntime` 和 `actionExecutorRef` 可用时，注册到 C++ 层
- V0.1.0.0 以 QML 路径为主，C++ 路径为结构化扩展

## 5. Batch B 不纳入范围

明确推迟到 V0.2.0.0+：

| 功能 | 原因 |
|------|------|
| condition（条件执行） | 需要在 ActionModel 增加 condition 字段 |
| delay（延迟执行） | 需要异步调度器 |
| 循环/定时触发 | 超出 EventFlow 最小闭环 |
| 结果反馈 UI | 需 ActionFeedback 组件 |
| 权限审计 | 需身份系统 |
| 危险动作标识 | 需安全模型 |

## 6. 验收标准

- [ ] 至少 1 条 EventFlow 在 `huayan-v1-baseline.hy` 中生效
- [ ] 保存后 `.hy` 包含 trigger/type/parameters
- [ ] Runtime 触发后 UI 产生可观察变化（页面切换/写回生效/可见性变化）
- [ ] Action UI 不把行为写死在按钮 QML 内（使用 actionModels）
- [ ] CI success（编译通过 + 测试通过）
- [ ] GUI 宿主机验收通过

## 7. 文件变更清单

| 文件 | 变更类型 |
|------|---------|
| `schemas/page.schema.json` | 新增 bindingModels + actionModels 定义 |
| `shared/core/services/impl/actionexecutor.h` | 新增 doToggleVisible 声明 |
| `shared/core/services/impl/actionexecutor.cpp` | 新增 doToggleVisible 实现 + executeAction 分支 |
| `docs/archive/developer/eventflow-batch-b-technical-plan.md` | **本文档** |

## 8. 与 Batch A 的关系

```
Batch A (DataFlow 闭环)
  ├── BindingEngine + RuntimeDataBridge + sourcePath
  ├── schema: bindingModels
  └── Runtime: tag → UI property

Batch B (EventFlow 闭环)
  ├── ActionExecutor + toggleVisible
  ├── schema: actionModels
  └── Runtime: UI signal → tag/property/page
```

两个 Batch 合并后形成 DataFlow + EventFlow 双层闭环，满足 V0.1.0.0 最小模型驱动需求。
