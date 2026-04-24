# 华颜 V1 系统架构（简版）

## 1. 顶层结构
1. Designer：工程编辑与保存。
2. Runtime：工程加载与页面运行。
3. ProjectDocument：工程文件统一模型。
4. Component Metadata：组件描述、属性、绑定、动作元数据。
5. RuntimeDataBridge：运行时数据桥接层，统一 `tags` 读写入口。

## 2. 数据链路边界
1. QML 不直接连接设备或协议。
2. QML 只读取 Runtime 暴露的统一接口（如 RuntimeDataBridge）。
3. 未来设备协议层放在 RuntimeDataBridge 下游，通过 bridge 向上提供点位值。

## 3. 工程闭环主链
1. Designer 打开工程（ProjectDocument）。
2. Designer 保存工程（含 pages/items/tags/bindingModels/actionModels）。
3. Runtime 通过 `--project` 加载同一工程。
4. Runtime 结合 metadata + RuntimeDataBridge 驱动组件字段与动作。

## 4. V1 样例链路
1. 主样例：`examples/projects/v1/huayan-v1-baseline.huayan.json`
2. 场景样例：`examples/projects/v1/scenarios/*.huayan.json`
3. 批量验证：`tools/validation/regression/Invoke-V1SampleProjects.ps1`
