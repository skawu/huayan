# Designer 组件扩展规范

> 文档编码：HY-DEV-DES-001  
> 文档名称：Designer 组件扩展规范  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan Designer 页面组件、属性面板、绑定能力和组件资产扩展  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan Designer V1.0 组件扩展规则，确保新增组件能够被页面建模、绑定建模、资源存储、资产沉淀和运行端解释正确承载。

## 2. 组件扩展定位

Designer 组件扩展用于扩展 PageModel 和 BindingModel 的建模能力。组件不是后台微服务，不直接访问运行状态，不直接写工程模型，必须通过 Designer 建模流程生成 PageModel、BindingModel、ResourceRef 或 EngineeringAsset。

## 3. 组件类型

| 类型 | 说明 | 是否可沉淀为组件资产 |
|---|---|---:|
| 基础显示组件 | 文本、数值、状态灯、图标等 | 是 |
| 容器组件 | 分组、面板、卡片、布局容器 | 是 |
| 工业图元组件 | 设备图元、管线、阀门、仪表等 | 是 |
| 交互组件 | 按钮、开关、输入、选择器 | 是 |
| 图表组件 | 趋势、柱状、状态统计等 | 是 |
| 图像通道组件 | 图像窗口、通道状态、控制入口 | 是 |

## 4. 组件元数据

每个组件必须定义：

| 字段 | 说明 |
|---|---|
| `componentType` | 组件类型标识。 |
| `displayName` | 显示名称。 |
| `version` | 组件版本。 |
| `properties` | 设计期属性。 |
| `bindableProperties` | 可绑定属性。 |
| `events` | 组件事件。 |
| `actions` | 组件可触发动作。 |
| `resources` | 资源引用。 |
| `preview` | 设计期预览信息。 |

## 5. 绑定规则

组件可绑定属性必须声明数据类型和质量码显示策略。绑定源只能来自 TagModel、AlarmModel、RuleModel、EventModel、PermissionContext 或其它已登记模型对象。

## 6. 动作规则

组件触发动作必须生成 ActionModel 引用，不得直接访问 adapter 或 runtime-state。高风险动作必须要求确认策略、权限点和互锁引用。

## 7. 资产沉淀

组件可作为组件资产进入 EngineeringAsset。组件资产被页面使用后，以 PageModel、BindingModel 和 ResourceRef 的形式进入 ProjectModel 和 RuntimePackage。

## 8. 测试要求

1. 组件属性编辑测试；
2. 可绑定属性测试；
3. 资源引用测试；
4. 动作触发测试；
5. 页面模板实例化测试；
6. 运行端解释测试；
7. 模型校验测试。

## 9. 禁止事项

1. 组件不得直接写运行状态；
2. 组件不得直接调用 adapter 写入；
3. 组件不得绕过 ActionModel 触发控制动作；
4. 组件不得绕过 BindingModel 读取状态；
5. 组件不得将行业业务逻辑固化到通用组件中。

## 10. V1.0 不支持范围

1. 不支持任意脚本组件；
2. 不支持组件直接访问后台服务私有存储；
3. 不支持未登记组件类型进入 RuntimePackage；
4. 不支持绕过模型校验发布组件。

## 11. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
