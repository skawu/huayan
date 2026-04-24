# 华颜 V1 二次开发指南（骨架）

## 1. 关键结构
1. ProjectDocument：工程文件主模型。
2. Metadata Registry：组件元数据注册。
3. RuntimeDataBridge：运行态 tags 统一读写。
4. Designer / Runtime：分别负责编辑与运行。

## 2. 新增组件的最小路径
1. 在正式 QML 目录新增组件文件（如 `runtime/qml/components/common/`）。
2. 更新 `qmldir` 与 `resources.qrc`。
3. 在 metadata 注册组件类型与 `runtimeEntry`。
4. 为组件声明默认属性、可编辑属性、可绑定属性、动作定义。

## 3. 工程模型关系
1. `ProjectDocument` 里包含 `pages / items / tags`。
2. 每个 item 可声明 `BindingModel` 与 `ActionModel`。
3. Runtime 优先消费结构化 `BindingModel / ActionModel`，并保持兼容回退。

## 4. RuntimeDataBridge 接入点
1. Runtime 读取 `tags` 后交给 bridge 管理。
2. 组件字段通过 `bindingModels.sourceRef/sourcePath` 从 bridge 取值。
3. 动作（如 `writeTag`）通过 bridge 更新 tag。

## 5. 样例接入
1. 主样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
2. 场景样例：`examples/projects/v1/scenarios/*.huayan.json`
3. 批量验证：`tools/validation/regression/Invoke-V1SampleProjects.ps1`

## 6. 本地构建与验证基线
1. 顶层 `build/` 执行 configure/build/install。
2. 执行 Designer/Runtime smoke。
3. 执行样例批量验证与编码检查。

## 7. 属性编辑与 ProjectDocument / Metadata 的关系

### 7.1 组件元数据（ComponentMetadata）

组件元数据定义了组件的属性、绑定和动作，它包括：

- **defaultProperties**：组件的默认属性值
- **editableProperties**：可在 Designer 中编辑的属性
- **bindableProperties**：可绑定到 tag 的属性
- **actions**：组件支持的动作

### 7.2 属性编辑流程

1. **选择组件**：在 Designer 中选择一个组件
2. **加载元数据**：根据组件类型加载对应的 ComponentMetadata
3. **显示属性**：在 Inspector 面板中显示可编辑的属性
4. **编辑属性**：用户修改属性值
5. **更新 ProjectDocument**：将修改后的属性写回 ProjectDocument
6. **保存工程**：将 ProjectDocument 保存为 .huayan.json 文件

### 7.3 属性编辑与运行时的关系

- **Designer 编辑**：修改组件的属性，这些属性会被保存在 ProjectDocument 中
- **Runtime 加载**：Runtime 从 ProjectDocument 加载组件属性，并使用这些属性初始化组件
- **数据绑定**：组件的某些属性可能会被绑定到 tag，RuntimeDataBridge 会实时更新这些属性值

### 7.4 示例：编辑 HyLabeledValue 的属性

1. **在 Designer 中选择 HyLabeledValue 组件**
2. **在 Inspector 面板中编辑以下属性**：
   - label：字段标签
   - value：字段值
   - unit：单位
   - status：状态（normal/warning/alarm）
3. **保存工程**：属性会被写回 ProjectDocument
4. **Runtime 加载**：组件会显示编辑后的属性值
5. **数据绑定**：如果 value 或 status 绑定到了 tag，RuntimeDataBridge 会实时更新这些值
