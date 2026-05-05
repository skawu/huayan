# V1.1 Binding 数据流模型（UI → Runtime）

> **文档状态**: 架构边界定义  
> **目标版本**: V1.1  
> **核心原则**: 只定义数据流边界，不涉及具体实现细节

---

## 1. 文档目的

本文档定义 V1.1 中 Binding 从 Designer 配置到 Runtime 执行的全链路数据流模型，明确：

- Binding 数据的来源与流向
- Designer 侧与 Runtime 侧的职责边界
- 数据格式契约（结构化模型）
- V1.1 扩展范围与 V1.0 的兼容关系

---

## 2. 全链路数据流概览

```
┌─────────────────────────────────────────────────────────────────┐
│                        Designer 侧                               │
│                                                                  │
│  Inspector Panel          ProjectDocument                        │
│  ┌──────────────┐        ┌──────────────────────┐               │
│  │ Binding Tab  │───────▶│ WidgetInstanceModel   │               │
│  │ 用户配置      │        │  .bindingModels[]     │               │
│  │ tag + property│        │  BindingModel{        │               │
│  │ valueType     │        │    id, sourceType,    │               │
│  │ fallback      │        │    sourceRef,         │               │
│  └──────────────┘        │    targetProperty,    │               │
│                           │    transformExpression,│              │
│                           │    enabled, options   │               │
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
│  .hy 文件加载          RuntimeDataBridge       Widget 渲染       │
│  ┌──────────┐         ┌────────────────┐     ┌──────────────┐   │
│  │ProjectDoc│────────▶│ BindingEngine   │────▶│ Widget       │   │
│  │.pages[]  │         │ 注册绑定        │     │ .property =  │   │
│  │.items[]  │         │ 监听tag变化     │     │   tagValue   │   │
│  │.binding  │         │ 更新属性        │     └──────────────┘   │
│  │Models[]  │         └────────────────┘                        │
│  └──────────┘                                                   │
│                                                                  │
│  Tag 数据来源:                                                   │
│  ┌────────────┐    ┌──────────────────┐                         │
│  │ MockTag    │    │ StaticTagService  │                         │
│  │ Service    │    │ (JSON 文件加载)    │                         │
│  └────────────┘    └──────────────────┘                         │
│         ↓                      ↓                                │
│    ┌─────────────────────────────────┐                          │
│    │       ITagService 接口          │                          │
│    │  getTagValue(name) → value      │                          │
│    │  onTagValueChanged → signal     │                          │
│    └─────────────────────────────────┘                          │
└─────────────────────────────────────────────────────────────────┘
```

---

## 3. 数据流阶段分解

### 3.1 Designer 配置阶段

| 步骤 | 操作 | 数据载体 |
|------|------|----------|
| 1 | 用户在 Inspector Binding Tab 中选择控件属性 | WidgetInstanceModel.properties |
| 2 | 用户选择要绑定的 tag | 从 ProjectModel.tags 列表选取 |
| 3 | 用户配置 valueType / fallback 等选项 | BindingModel.options |
| 4 | 生成 BindingModel 并写入 WidgetInstanceModel.bindingModels[] | BindingModel 结构化对象 |
| 5 | 保存工程时序列化为 .hy 文件 | ProjectDocument JSON |

**Designer 侧边界**:
- Designer 不执行绑定，只负责配置和持久化
- Designer 不维护运行时的 tag 值状态
- Designer 不验证 tag 名称在运行时的有效性（仅做存在性提示）

### 3.2 Runtime 加载阶段

| 步骤 | 操作 | 数据载体 |
|------|------|----------|
| 1 | Runtime 加载 .hy 文件，解析 ProjectDocument | ProjectFileReader |
| 2 | 创建页面时遍历 WidgetInstanceModel.bindingModels[] | BindingModel[] |
| 3 | 为每个 BindingModel 注册绑定到 BindingEngine | BindingEngine |
| 4 | BindingEngine 从 ITagService 获取初始 tag 值 | ITagService::getTagValue() |
| 5 | 将初始值写入控件属性 | Widget.property = value |
| 6 | 监听 ITagService.tagValueChanged 信号 | signal → callback |
| 7 | tag 值变化时更新控件属性 | Widget.property = newValue |

**Runtime 侧边界**:
- Runtime 不修改 BindingModel 结构
- Runtime 不持久化绑定状态
- Runtime 不负责 tag 数据来源（由 ITagService 提供）

---

## 4. 结构化模型契约

### 4.1 BindingModel（V1.1 完整字段）

```typescript
interface BindingModel {
  id: string;                    // 唯一标识
  sourceType: "tag";             // V1.1 仅支持 tag 来源
  sourceRef: string;             // tag 名称，如 "temperature_sensor_01"
  sourcePath?: string;           // 路径读取，如 "value.title"（可选）
  targetProperty: string;        // 目标控件属性名，如 "text", "value"
  transformExpression?: string;  // 转换表达式（V1.1 预留，暂不实现）
  enabled: boolean;              // 是否启用
  options?: {                    // 扩展选项
    valueType?: "string" | "number" | "boolean";  // 值类型
    fallback?: any;              // 当 tag 无效时的默认值
    pollingIntervalMs?: number;  // 轮询间隔（V1.1 预留）
  };
}
```

### 4.2 V1.1 支持的绑定形式

**形式一：简单字符串绑定（兼容 V1.0）**

```json
{
  "text": "temperature_sensor_01"
}
```

**形式二：结构化对象绑定（V1.1 推荐）**

```json
{
  "text": {
    "tag": "temperature_sensor_01",
    "valueType": "number",
    "fallback": 0
  }
}
```

**形式三：BindingModel 结构化绑定（V1.1 完整）**

```json
{
  "id": "bind-001",
  "sourceType": "tag",
  "sourceRef": "temperature_sensor_01",
  "targetProperty": "text",
  "enabled": true,
  "options": {
    "valueType": "number",
    "fallback": 0
  }
}
```

---

## 5. V1.1 扩展范围

### 5.1 新增能力

| 能力 | 说明 | 优先级 |
|------|------|--------|
| BindingModel 结构化模型落地 | Designer 保存/读取完整 BindingModel | P0 |
| Runtime 消费 BindingModel | Runtime 优先使用 bindingModels[] | P0 |
| 兼容旧 bindings 回退 | 旧工程仍可使用 bindings 弱结构 | P0 |
| valueType 显式声明 | 支持 string/number/boolean 类型声明 | P1 |
| fallback 默认值 | tag 无效时使用 fallback 值 | P1 |
| sourcePath 路径读取 | 支持嵌套字段读取如 "value.title" | P1 |

### 5.2 明确不纳入 V1.1

| 能力 | 原因 | 规划版本 |
|------|------|----------|
| 表达式支持（transformExpression） | 需要表达式解析引擎 | V1.2+ |
| 多源绑定（多个 tag → 一个属性） | 需要合并逻辑 | V1.2+ |
| 回写 tag（UI → tag） | 属于 Action 范畴 | V1.1 Action |
| 协议层 tag 接入 | 属于设备接入层 | V1.2+ |
| 绑定条件/可见性绑定 | 需要条件表达式 | V1.2+ |
| 动画/过渡绑定 | 需要动画引擎 | V2.0+ |

---

## 6. 兼容策略

### 6.1 读取优先级

```
Runtime 读取绑定配置时：
1. 优先检查 WidgetInstanceModel.bindingModels[]（结构化）
2. 若不存在，回退到 WidgetInstanceModel.bindings（弱结构）
3. 若两者都不存在，跳过绑定
```

### 6.2 保存策略

```
Designer 保存工程时：
1. 新配置的绑定写入 bindingModels[]
2. 旧 bindings 保留不动（不删除）
3. 下次编辑时自动迁移到 bindingModels[]
```

---

## 7. 关键接口边界

### 7.1 ITagService（已落地）

```cpp
class ITagService {
  // 核心接口
  virtual QVariant getTagValue(const QString &tagName) = 0;
  virtual void setTagValue(const QString &tagName, const QVariant &value) = 0;
  virtual bool isValid(const QString &tagName) = 0;

  // 信号
  signal tagValueChanged(const QString &tagName, const QVariant &value);
};
```

### 7.2 BindingEngine（V1.1 新增概念）

```cpp
class BindingEngine {
  // 注册绑定
  void registerBinding(BindingModel binding, QObject *targetWidget);

  // 注销绑定
  void unregisterBinding(const QString &bindingId);

  // 手动触发更新
  void refreshBinding(const QString &bindingId);

  // 内部机制
  // - 监听 ITagService::tagValueChanged
  // - 根据 sourceRef 匹配绑定
  // - 执行值转换（valueType, fallback, sourcePath）
  // - 写入 targetWidget.targetProperty
};
```

---

## 8. 数据流示例

### 场景：温度显示控件

```
1. Designer 配置：
   - 控件：TextWidget (id: "temp-display")
   - 属性：text
   - 绑定 tag：temperature_sensor_01
   - valueType: number
   - fallback: "--"

2. 生成的 BindingModel：
   {
     "id": "bind-temp-001",
     "sourceType": "tag",
     "sourceRef": "temperature_sensor_01",
     "targetProperty": "text",
     "enabled": true,
     "options": {
       "valueType": "number",
       "fallback": "--"
     }
   }

3. Runtime 执行：
   - 加载工程 → 解析 bindingModels[]
   - BindingEngine 注册绑定
   - 初始值：ITagService.getTagValue("temperature_sensor_01") → 25.5
   - 写入：temp-display.text = "25.5"
   - tag 变化：temperature_sensor_01 → 26.3
   - 更新：temp-display.text = "26.3"
   - tag 无效：fallback → temp-display.text = "--"
```

---

## 9. 与 V1.0 的差异总结

| 维度 | V1.0 | V1.1 |
|------|------|------|
| 绑定模型 | 弱结构 bindings (JSON 对象) | 结构化 bindingModels[] |
| 值类型 | 隐式推断 | 显式 valueType 声明 |
| fallback | 不支持 | 支持 |
| sourcePath | 不支持 | 支持 |
| Designer 配置 | 手动编辑 JSON | Inspector Binding Tab |
| Runtime 消费 | 直接解析 bindings | 优先 bindingModels |
| 兼容策略 | - | 双轨并行，逐步迁移 |

---

## 10. 相关文档

- [Runtime Bindings (V1.0)](../runtime-bindings.md) — V1.0 绑定最小实现
- [Project Model V1](../project-model-v1.md) — 工程模型定义
- [V1.1 Binding/Action 高保真设计](../../design/v1.1-binding-action-hifi-handoff.md) — UI 设计稿
- [Tag Service Backends](../tag-service-backends.md) — Tag 服务后端
- [Core Services](../core-services.md) — 核心服务层
