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
