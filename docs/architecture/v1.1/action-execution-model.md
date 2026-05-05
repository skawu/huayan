# V1.1 Action 执行模型（触发 → 执行）

> **文档状态**: 架构边界定义  
> **目标版本**: V1.1  
> **核心原则**: 只定义执行链路边界，不涉及具体实现细节

---

## 1. 文档目的

本文档定义 V1.1 中 Action 从用户交互触发到 Runtime 执行的全链路模型，明确：

- Action 的触发源与执行链路
- Designer 侧与 Runtime 侧的职责边界
- 三种 Action 类型（writeTag / setProperty / switchPage）的执行契约
- V1.1 扩展范围与 V1.0 的兼容关系

---

## 2. 全链路执行概览

```
┌─────────────────────────────────────────────────────────────────┐
│                        Designer 侧                               │
│                                                                  │
│  Inspector Panel          ProjectDocument                        │
│  ┌──────────────┐        ┌──────────────────────┐               │
│  │ Action Tab   │───────▶│ WidgetInstanceModel   │               │
│  │ 用户配置      │        │  .actionModels[]      │               │
│  │ trigger +     │        │  ActionModel{         │               │
│  │ action type   │        │    id, type, title,   │               │
│  │ + parameters  │        │    trigger, enabled,  │               │
│  └──────────────┘        │    parameters         │               │
│                           │  }                    │               │
│                           └──────────┬───────────┘               │
│                                      │                           │
│                              保存为 .hy 文件                      │
└──────────────────────────────────────┼───────────────────────────┘
                                       │
                                       ▼
┌─────────────────────────────────────────────────────────────────┐
│                        Runtime 侧                                │
│                                                                  │
│  .hy 文件加载          ActionEngine           Widget 信号        │
│  ┌──────────┐         ┌────────────────┐     ┌──────────────┐   │
│  │ProjectDoc│────────▶│ ActionEngine   │◄────│ Widget       │   │
│  │.pages[]  │         │ 注册动作        │     │ .clicked     │   │
│  │.items[]  │         │ 连接信号        │     │ .valueChanged│   │
│  │.action   │         │ 执行动作        │     │ .toggled     │   │
│  │Models[]  │         └────┬───────┬───┘     └──────────────┘   │
│  └──────────┘              │       │                             │
│                            ▼       ▼                             │
│                     ┌──────────┐  ┌──────────────┐              │
│                     │writeTag  │  │ setProperty  │              │
│                     │→ ITag    │  │ → Widget     │              │
│                     │  Service │  │   .property  │              │
│                     └──────────┘  └──────────────┘              │
│                     ┌──────────┐                                │
│                     │switchPage│                                │
│                     │→ Page    │                                │
│                     │  Loader  │                                │
│                     └──────────┘                                │
└─────────────────────────────────────────────────────────────────┘
```

---

## 3. 执行链路阶段分解

### 3.1 Designer 配置阶段

| 步骤 | 操作 | 数据载体 |
|------|------|----------|
| 1 | 用户在 Inspector Action Tab 中选择触发信号 | 控件支持的信号列表 |
| 2 | 用户选择 Action 类型（writeTag / setProperty / switchPage） | ActionModel.type |
| 3 | 用户配置参数（tag 名称、属性值、目标页面等） | ActionModel.parameters |
| 4 | 生成 ActionModel 并写入 WidgetInstanceModel.actionModels[] | ActionModel 结构化对象 |
| 5 | 保存工程时序列化为 .hy 文件 | ProjectDocument JSON |

**Designer 侧边界**:
- Designer 不执行动作，只负责配置和持久化
- Designer 不维护运行时状态
- Designer 不验证信号名称在运行时的有效性

### 3.2 Runtime 执行阶段

| 步骤 | 操作 | 数据载体 |
|------|------|----------|
| 1 | Runtime 加载 .hy 文件，解析 ProjectDocument | ProjectFileReader |
| 2 | 创建控件时遍历 WidgetInstanceModel.actionModels[] | ActionModel[] |
| 3 | ActionEngine 注册动作，连接控件信号 | QObject::connect(signal, slot) |
| 4 | 用户交互触发控件信号 | Widget.clicked() |
| 5 | ActionEngine 接收信号，解析 ActionModel | ActionModel.type + parameters |
| 6 | 根据 type 分发到对应执行器 | writeTag / setProperty / switchPage |
| 7 | 执行器完成具体操作 | 见下方各类型执行细节 |

**Runtime 侧边界**:
- Runtime 不修改 ActionModel 结构
- Runtime 不持久化动作执行结果
- Runtime 不保证动作执行成功（如 writeTag 到无效 tag）

---

## 4. 三种 Action 类型执行契约

### 4.1 writeTag

**用途**: 用户交互时向指定 tag 写入值

**参数契约**:

```typescript
interface WriteTagParameters {
  tagName: string;           // 目标 tag 名称，必填
  value: any;                // 固定值，与 useSignalValue 互斥
  useSignalValue?: boolean;  // 是否使用信号传递的值
  valueType?: "string" | "number" | "boolean";  // 值类型
}
```

**执行逻辑**:

```
1. 解析参数：获取 tagName 和 value
2. 若 useSignalValue === true，使用信号传递的值覆盖 value
3. 调用 ITagService::setTagValue(tagName, value)
4. 触发 ITagService::tagValueChanged 信号
5. 所有绑定到该 tag 的控件自动更新
```

**边界条件**:
- tagName 不存在时：静默失败（ITagService 内部处理）
- value 类型不匹配时：ITagService 尝试类型转换
- useSignalValue 与 value 同时提供时：优先 useSignalValue

### 4.2 setProperty

**用途**: 用户交互时修改指定控件的属性值

**参数契约**:

```typescript
interface SetPropertyParameters {
  targetWidgetId: string;    // 目标控件 id，必填
  propertyName: string;      // 属性名，必填
  value: any;                // 属性值，必填
}
```

**执行逻辑**:

```
1. 解析参数：获取 targetWidgetId, propertyName, value
2. 在当前页面中查找 targetWidgetId 对应的控件实例
3. 调用 widget.setProperty(propertyName, value)
4. 控件属性更新，UI 自动刷新
```

**边界条件**:
- targetWidgetId 不存在时：静默失败，日志警告
- propertyName 不存在时：静默失败，日志警告
- 只能操作当前页面内的控件
- 不能跨页面操作控件

### 4.3 switchPage

**用途**: 用户交互时切换到指定页面

**参数契约**:

```typescript
interface SwitchPageParameters {
  targetPageId: string;      // 目标页面 id，必填
  transition?: "none" | "fade" | "slide";  // 过渡效果（预留）
}
```

**执行逻辑**:

```
1. 解析参数：获取 targetPageId
2. 在 ProjectModel.pages[] 中查找目标页面
3. 通知 PageLoader 切换到目标页面
4. 当前页面卸载，目标页面加载
```

**边界条件**:
- targetPageId 不存在时：静默失败，日志警告
- 不能切换到当前已激活的页面（无操作）
- 切换前应触发当前页面的卸载生命周期

---

## 5. 结构化模型契约

### 5.1 ActionModel（V1.1 完整字段）

```typescript
interface ActionModel {
  id: string;                    // 唯一标识
  type: "writeTag" | "setProperty" | "switchPage";  // 动作类型
  title: string;                 // 显示名称
  trigger: string;               // 触发信号名，如 "clicked", "toggled"
  enabled: boolean;              // 是否启用
  parameters: {                  // 类型相关参数
    // writeTag 参数
    tagName?: string;
    value?: any;
    useSignalValue?: boolean;
    valueType?: string;

    // setProperty 参数
    targetWidgetId?: string;
    propertyName?: string;

    // switchPage 参数
    targetPageId?: string;
    transition?: string;
  };
  delay?: number;                // 延迟执行（毫秒，V1.1 预留）
  condition?: string;            // 执行条件表达式（V1.1 预留）
}
```

### 5.2 V1.1 支持的 Action 配置形式

**形式一：弱结构 actions（兼容 V1.0）**

```json
{
  "actions": {
    "clicked": {
      "type": "writeTag",
      "tagName": "button_01",
      "value": 1
    }
  }
}
```

**形式二：ActionModel 结构化（V1.1 推荐）**

```json
{
  "actionModels": [
    {
      "id": "act-001",
      "type": "writeTag",
      "title": "写入温度",
      "trigger": "clicked",
      "enabled": true,
      "parameters": {
        "tagName": "temperature_setpoint",
        "value": 100,
        "valueType": "number"
      }
    }
  ]
}
```

---

## 6. V1.1 扩展范围

### 6.1 新增能力

| 能力 | 说明 | 优先级 |
|------|------|--------|
| ActionModel 结构化模型落地 | Designer 保存/读取完整 ActionModel | P0 |
| Runtime 消费 ActionModel | Runtime 优先使用 actionModels[] | P0 |
| 兼容旧 actions 回退 | 旧工程仍可使用 actions 弱结构 | P0 |
| 多 Action 链式执行 | 同一信号触发多个 Action | P1 |
| useSignalValue 支持 | 使用信号传递的值写入 tag | P1 |
| setProperty 跨控件 | 修改同页面其他控件属性 | P1 |

### 6.2 明确不纳入 V1.1

| 能力 | 原因 | 规划版本 |
|------|------|----------|
| 条件执行（condition） | 需要表达式解析引擎 | V1.2+ |
| 延迟执行（delay） | 需要定时器管理 | V1.2+ |
| 循环/定时触发 | 需要调度引擎 | V1.2+ |
| 脚本动作（JavaScript） | 需要脚本引擎 | V2.0+ |
| 异步动作（HTTP 请求） | 需要网络层 | V2.0+ |
| 动作执行历史/日志 | 需要持久化 | V2.0+ |

---

## 7. 兼容策略

### 7.1 读取优先级

```
Runtime 读取动作配置时：
1. 优先检查 WidgetInstanceModel.actionModels[]（结构化）
2. 若不存在，回退到 WidgetInstanceModel.actions（弱结构）
3. 若两者都不存在，跳过动作注册
```

### 7.2 保存策略

```
Designer 保存工程时：
1. 新配置的动作写入 actionModels[]
2. 旧 actions 保留不动（不删除）
3. 下次编辑时自动迁移到 actionModels[]
```

---

## 8. 关键接口边界

### 8.1 ActionEngine（V1.1 新增概念）

```cpp
class ActionEngine {
  // 注册动作
  void registerActions(const QList<ActionModel> &actions, QObject *sourceWidget);

  // 注销动作
  void unregisterActions(const QString &widgetId);

  // 核心机制
  // - 遍历 actionModels[]，按 trigger 信号名分组
  // - 连接 sourceWidget 的信号到 ActionEngine 的槽函数
  // - 信号触发时，按顺序执行该信号下的所有 Action
  // - 根据 ActionModel.type 分发到具体执行器
};
```

### 8.2 Action Executor（V1.1 新增概念）

```cpp
class ActionExecutor {
  // writeTag 执行器
  static void executeWriteTag(WriteTagParameters params, ITagService *tagService);

  // setProperty 执行器
  static void executeSetProperty(SetPropertyParameters params, QObject *rootWidget);

  // switchPage 执行器
  static void executeSwitchPage(SwitchPageParameters params, PageLoader *pageLoader);
};
```

---

## 9. 执行示例

### 场景：按钮点击写入 tag

```
1. Designer 配置：
   - 控件：ButtonWidget (id: "btn-start")
   - 信号：clicked
   - Action 类型：writeTag
   - 参数：tagName = "machine_start", value = true

2. 生成的 ActionModel：
   {
     "id": "act-start-001",
     "type": "writeTag",
     "title": "启动设备",
     "trigger": "clicked",
     "enabled": true,
     "parameters": {
       "tagName": "machine_start",
       "value": true,
       "valueType": "boolean"
     }
   }

3. Runtime 执行：
   - 加载工程 → 解析 actionModels[]
   - ActionEngine 注册动作
   - 连接 btn-start.clicked → ActionEngine
   - 用户点击按钮 → clicked 信号触发
   - ActionEngine 执行 writeTag("machine_start", true)
   - ITagService::setTagValue("machine_start", true)
   - tagValueChanged 信号触发
   - 所有绑定 machine_start 的控件自动更新
```

### 场景：多 Action 链式执行

```
1. Designer 配置（同一 clicked 信号触发两个 Action）：
   Action 1: writeTag → tagName = "status", value = "running"
   Action 2: setProperty → targetWidgetId = "led-indicator", propertyName = "color", value = "green"

2. Runtime 执行：
   - 用户点击按钮 → clicked 信号触发
   - ActionEngine 按顺序执行：
     Step 1: writeTag("status", "running")
     Step 2: setProperty("led-indicator", "color", "green")
```

---

## 10. 与 V1.0 的差异总结

| 维度 | V1.0 | V1.1 |
|------|------|------|
| 动作模型 | 弱结构 actions (信号名 → 对象) | 结构化 actionModels[] |
| 多 Action 支持 | 单信号 → 单 Action | 单信号 → 多 Action 数组 |
| useSignalValue | 支持 | 支持（增强） |
| setProperty 跨控件 | 不支持 | 支持 |
| Designer 配置 | 手动编辑 JSON | Inspector Action Tab |
| Runtime 消费 | 直接解析 actions | 优先 actionModels |
| 兼容策略 | - | 双轨并行，逐步迁移 |

---

## 11. 相关文档

- [Runtime Actions (V1.0)](../runtime-actions.md) — V1.0 动作最小实现
- [Project Model V1](../project-model-v1.md) — 工程模型定义
- [V1.1 Binding/Action 高保真设计](../../design/v1.1-binding-action-hifi-handoff.md) — UI 设计稿
- [Tag Service Backends](../tag-service-backends.md) — Tag 服务后端
- [Core Services](../core-services.md) — 核心服务层
