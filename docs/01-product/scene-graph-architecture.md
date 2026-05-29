# SceneGraph 架构设计

> 版本：v0.1 | 最后更新：2026-05-29 | 状态：草稿
> 本架构定义 Huayan 平台的 SceneGraph 场景生成机制，对应三层场景框架之平台能力层的"场景定义与运行时管理"。

---

## 1. 概述

SceneGraph 是 Huayan 平台的工业场景运行时管理机制，负责将场景定义（SceneType）实例化为可交互的 QML 界面。核心理念是"场景即模型"——每个工业场景是 SceneNode 组成的层次化图形，通过数据绑定与 .hy 工程文件中的 DataFlow 关联。

### 1.1 设计目标
- **声明式场景定义**：用 JSON/YAML schema 描述场景包含的组件、布局、数据绑定
- **运行时实例化**：从 schema 动态加载组件树，不硬编码页面布局
- **数据驱动**：场景状态自动反映底层数据变化
- **模板复用**：相同类型的场景（如排水泵房）可复用 SceneTemplate

### 1.2 与三层框架的关系
`
平台能力层 ── SceneGraph 运行时
    ├── SceneTemplate 加载器 (src/SceneGraph/)
    ├── SceneInstance 管理器
    ├── SceneDataBinder 数据绑定引擎
    └── SceneRenderer 渲染管道
         │
         依赖
         ▼
行业层 ──── Industrial Components (src/IndustrialComponents/)
         └── Industrial Design System (src/IndustrialDesignSystem/)
`

---

## 2. 核心概念

### 2.1 SceneNode（场景节点）

场景图的基本单元，代表一个可渲染的图形节点。

`json
{
  "type": "SceneNode",
  "id": "motor-001",
  "component": "HyMotor",
  "position": { "x": 100, "y": 200 },
  "size": { "width": 80, "height": 80 },
  "rotation": 0,
  "visible": true,
  "opacity": 1.0,
  "zIndex": 1,
  "bindings": {
    "current": "tag://scada/motor_01/current",
    "temperature": "tag://scada/motor_01/temp",
    "isRunning": "tag://scada/motor_01/status"
  },
  "children": []
}
`

属性说明：
| 属性 | 类型 | 说明 |
|------|------|------|
| type | string | 节点类型标识 |
| id | string | 唯一节点ID |
| component | string | 引用的QML组件名（HyXxx） |
| position | {x,y} | 场景坐标（逻辑坐标，渲染时映射到屏幕） |
| size | {w,h} | 节点尺寸 |
| rotation | int | 旋转角度 |
| visible | bool | 可见性 |
| opacity | float | 透明度 |
| zIndex | int | 层级顺序 |
| bindings | object | 属性→数据源映射 |
| children | array | 子节点列表 |

### 2.2 SceneTemplate（场景模板）

预定义的场景蓝图，描述一类工业场景的标准布局和组件组合。

`json
{
  "type": "SceneTemplate",
  "id": "belt-conveyor-template",
  "name": "主运皮带监控模板",
  "version": "1.0",
  "description": "煤矿主运皮带的标准监控场景模板",
  "schema": "1.0",
  "sceneType": "CM-03",
  "layout": "three-column",
  "defaultBindings": {
    "beltConveyor": { "deviceType": "BeltConveyor", "tags": ["speed", "current", "deviation", "tear"] },
    "motor": { "deviceType": "Motor", "tags": ["current", "temp", "status"] },
    "camera": { "deviceType": "Camera", "tags": ["videoUrl", "ptz"] }
  },
  "nodes": [
    { "id": "belt-view", "component": "HyBelt", "position": {"x":50,"y":100}, "size": {"w":300,"h":120}, "bindings": {"speed":"tag://belt01/speed","deviation":"tag://belt01/deviation","isRunning":"tag://belt01/status"} },
    { "id": "motor-panel", "component": "HyPanel", "position": {"x":400,"y":100}, "size": {"w":200,"h":200}, "children": [
      { "id": "motor-gauge", "component": "HyMotor", "position": {"x":10,"y":30}, "size": {"w":80,"h":80} }
    ]},
    { "id": "metric-strip", "component": "HySummaryStrip", "position": {"x":50,"y":20}, "size": {"w":600,"h":40} }
  ]
}
`

### 2.3 SceneInstance（运行时实例）

SceneGraph 运行时的核心——加载 SceneTemplate，绑定数据源，管理实例生命周期。

`
SceneInstance 生命周期：
  创建实例 → 加载模板 → 解析 JSON → 组件实例化
     → 数据绑定注册 → 状态初始化 → 渲染到 View
     → [运行中：数据更新 → 组件状态刷新]
     → 卸载 → 释放资源
`

### 2.4 数据绑定映射

`
Tag Path                      QML Property
───────────────────────────────────────────
tag://scada/belt01/speed   → HyBelt.speed
tag://scada/belt01/current → HyMotor.current
tag://scada/belt01/status  → HyMotor.isRunning
tag://scada/belt01/tear    → HyBelt.isTearDetected
`

绑定引擎（SceneDataBinder）负责：
1. 注册所有 tag→property 映射关系
2. 监听数据源变化事件
3. 将数据变化转换为 QML 属性更新
4. 处理数据类型转换（原始值→显示值、单位换算）

---

## 3. 渲染管道设计

### 3.1 管道流程图

`
Scene JSON 定义
     │
     ▼
SceneTemplate 加载器
     │  读取 JSON → 验证 schema → 解析节点树
     ▼
组件实例化引擎
     │  Qt.createComponent() → IncubatorObject → 递归处理子节点
     ▼
数据绑定注册器
     │  遍历所有节点 bindings → 注册 tag 监听
     ▼
状态初始化器
     │  初始化组件状态 → 应用默认状态
     ▼
渲染器（SceneRenderer）
     │  将 SceneInstance 渲染到 QML View → 交互事件路由
     ▼
用户交互 → 操作指令 → 数据回写
`

### 3.2 组件实例化流程

`qml
// SceneTemplate 加载核心逻辑（伪代码）
function loadScene(jsonPath) {
    // 1. 读取 JSON
    let sceneDef = loadJson(jsonPath);

    // 2. 验证 schema
    validateSchema(sceneDef);

    // 3. 递归实例化节点树
    function instantiateNode(nodeDef, parentItem) {
        let component = Qt.createComponent("src/IndustrialDesignSystem/" + nodeDef.component + ".qml");
        if (component.status === Component.Ready) {
            let instance = component.createObject(parentItem, {
                x: nodeDef.position.x,
                y: nodeDef.position.y,
                width: nodeDef.size.width,
                height: nodeDef.size.height
            });
            // 注册数据绑定
            registerBindings(instance, nodeDef.bindings);
            // 递归子节点
            nodeDef.children.forEach(child => instantiateNode(child, instance));
        }
    }

    instantiateNode(sceneDef, sceneContainer);
}
`

### 3.3 数据绑定监听机制

`qml
// SceneDataBinder 数据绑定核心逻辑（伪代码）
function registerBindings(component, bindings) {
    for (let prop in bindings) {
        let tagPath = bindings[prop];
        // 注册 tag 监听
        dataEngine.subscribe(tagPath, function(newValue) {
            // 更新 QML 属性
            component[prop] = transformValue(tagPath, newValue);
        });
    }
}
`

---

## 4. Scene Definition Schema

### 4.1 JSON Schema

`json
{
  "": "https://json-schema.org/draft-07/schema#",
  "type": "object",
  "required": ["id", "sceneType", "version", "nodes"],
  "properties": {
    "type": { "const": "SceneTemplate" },
    "id": { "type": "string", "pattern": "^[a-z0-9-]+$" },
    "name": { "type": "string" },
    "version": { "type": "string", "pattern": "^\\d+\\.\\d+$" },
    "sceneType": { "type": "string", "pattern": "^[A-Z]{2}-\\d{2}$" },
    "layout": { "type": "string", "enum": ["single", "two-column", "three-column", "custom"] },
    "nodes": {
      "type": "array",
      "items": { "": "#/definitions/SceneNode" }
    }
  },
  "definitions": {
    "SceneNode": {
      "type": "object",
      "required": ["id", "component", "position"],
      "properties": {
        "id": { "type": "string" },
        "component": { "type": "string" },
        "position": {
          "type": "object",
          "properties": {
            "x": { "type": "number" },
            "y": { "type": "number" }
          }
        },
        "size": {
          "type": "object",
          "properties": {
            "width": { "type": "number" },
            "height": { "type": "number" }
          }
        },
        "rotation": { "type": "number" },
        "visible": { "type": "boolean" },
        "opacity": { "type": "number", "minimum": 0, "maximum": 1 },
        "bindings": {
          "type": "object",
          "additionalProperties": { "type": "string" }
        },
        "children": {
          "type": "array",
          "items": { "": "#/definitions/SceneNode" }
        }
      }
    }
  }
}
`

---

## 5. 与 .hy 工程的集成

场景数据流：

`
.hy ProjectDocument
    ├── DataFlow（数据流定义）
    │   └── Tag 点表（测点定义、数据类型、采集周期）
    ├── EventFlow（事件流定义）
    │   └── 告警规则、触发条件、联动动作
    └── Scene 引用 ──→ SceneGraph 运行时
                        ├── SceneTemplate（场景模板 JSON）
                        └── SceneInstance（运行时实例）
                             └── 数据绑定 → DataFlow tag
`

### 5.1 集成接口

`qml
// SceneRenderer 组件接口
Item {
    property string sceneJsonPath: ""        // 场景 JSON 文件路径
    property var dataSource: null            // 数据源对象
    property bool isActive: false            // 场景激活状态
    property var activeInstance: null        // 当前活跃场景实例

    signal sceneLoaded(string sceneId)       // 场景加载完成
    signal sceneError(string message)        // 场景加载失败
    signal bindingUpdated(tagPath, value)    // 绑定数据更新
}
`

---

## 6. 安全与约束

- **组件白名单**：SceneGraph 只能实例化在 src/IndustrialDesignSystem/ 和 src/IndustrialComponents/ 中注册的组件
- **Schema 验证**：所有场景 JSON 定义必须先通过 schema 验证，拒绝无效定义
- **资源隔离**：场景实例卸载时必须完全释放 QML 组件资源，防止内存泄漏
- **错误容错**：单个组件加载失败不影响场景其他组件，错误组件显示占位符
- **无代码注入**：场景 JSON 中不能包含可执行代码

---

## 7. 后续扩展（V1.1+）

- 嵌套/复合场景模板：一个场景作为另一个场景的子节点
- 场景切换动画：过渡动效（淡入淡出、滑动）
- 场景历史状态：场景快照保存与回放
- 多用户场景协同：多人同时操作同一场景的不同组件
- 场景导出：将运行时场景导出为独立 QML 文件
- AlarmState 集成：场景节点状态与告警引擎联动
- TrendService 集成：数据绑定自动关联历史趋势
