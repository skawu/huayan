# Huayan Designer 用户建模流程说明书

> 文档编码：HY-DES-FLOW-001  
> 文档名称：Huayan Designer 用户建模流程说明书  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Huayan Designer 用户建模任务流、页面流、原型审查和用户使用路径设计  
> 更新日期：2026-07-01

## 1. 文档目的

本文档定义 Huayan Designer V1.0 的用户建模任务流，用于指导 Designer 原型、交互设计、页面状态、校验提示、发布引导和问题修复路径设计。

本文档回答：用户从业务目标进入 Designer 后，如何一步一步完成工程创建、对象建模、点位建模、接入映射、页面绑定、规则事件、告警趋势、资产沉淀、发布部署和诊断修复。

## 2. 用户建模总流程

```text
选择建模方式
→ 创建工程
→ 建立对象与关系
→ 建立点位与接入映射
→ 建立页面与绑定
→ 建立动作、规则、事件和闭环
→ 建立告警与趋势
→ 执行模型校验
→ 沉淀资产或复用资产
→ 生成发布包
→ 执行部署
→ 诊断与修复
```

## 3. 建模方式

| 建模方式 | 用户入口 | 适用场景 | 主要输出 |
|---|---|---|---|
| 空白工程建模 | 工程中心 / 新建空白工程 | 用户从零构建工程 | ProjectDocument、ProjectModel |
| 基于行业模板建模 | 工程中心 / 基于行业模板创建 | 用户快速创建行业应用工程 | ProjectDocument、ProjectModel、AssetReference |
| 基于设备套件建模 | 对象建模 / 加入设备套件 | 用户在已有工程中快速加入设备能力 | ObjectModel、TagModel、ActionModel、AlarmModel、TrendModel |
| 基于资产包建模 | 资产库 / 导入资产包 / 应用资产 | 用户复用跨项目资产 | AssetReference、实例化模型 |
| 模拟接入建模 | 接入映射 / 模拟接入 | 无现场设备时验证模型闭环 | AdapterMappingModel、State mock 输入 |

## 4. 空白工程建模流程

| 步骤 | 页面 | 用户操作 | 输出模型 | 校验点 |
|---|---|---|---|---|
| 1 | 工程中心 | 新建空白工程 | ProjectDocument | 工程名、工程 ID、初始版本 |
| 2 | 场景建模 | 创建工程态场景视图 | ScenarioView | 场景名称唯一 |
| 3 | 对象建模 | 新建对象和对象层级 | ObjectModel | objectId 唯一、类型合法 |
| 4 | 点位建模 | 为对象添加状态点和命令点 | TagModel | tagId 唯一、数据类型合法 |
| 5 | 接入映射 | 建立外部地址到 TagModel 的映射 | AdapterMappingModel | targetTag 可解析、adapterType 已登记 |
| 6 | 页面建模 | 新建页面并放置组件 | PageModel | pageId 唯一、组件结构合法 |
| 7 | 绑定建模 | 绑定组件属性与 Tag、Alarm、Rule | BindingModel | sourceRef 和 targetRef 可解析 |
| 8 | 动作建模 | 定义动作和路由 | ActionModel | 权限点、互锁和 route 合法 |
| 9 | 规则与事件 | 配置规则、事件和闭环 | RuleModel、EventModel | 不允许任意脚本，表达式合法 |
| 10 | 告警与趋势 | 配置告警和趋势采样 | AlarmModel、TrendModel | 条件和 tagRefs 可解析 |
| 11 | 模型校验中心 | 执行完整校验并修复问题 | ModelValidationResult | 不存在 blocker 和 error |
| 12 | 发布包中心 | 生成 ProjectSnapshot 和 RuntimePackage | RuntimePackage | 发布包版本兼容 |
| 13 | 部署中心 | 创建部署计划并执行部署 | DeploymentPlan、DeploymentRecord | 部署目标和回滚路径明确 |

## 5. 基于行业模板建模流程

| 步骤 | 页面 | 用户操作 | 输出模型 | 校验点 |
|---|---|---|---|---|
| 1 | 工程中心 | 选择行业模板创建工程 | ProjectDocument、AssetReference | 行业模板版本兼容 |
| 2 | 工程总览 | 查看模板实例化结果 | ProjectModel | 对象、页面、规则数量正确 |
| 3 | 场景建模 | 调整场景对象和闭环 | ScenarioView、ObjectModel、RuleModel | 引用完整 |
| 4 | 接入映射 | 替换实际协议连接和地址 | AdapterMappingModel | 连接配置完整 |
| 5 | 页面建模 | 调整页面模板实例 | PageModel、BindingModel | 绑定源可解析 |
| 6 | 模型校验中心 | 执行发布前校验 | ModelValidationResult | 不存在 blocker 和 error |
| 7 | 发布包中心 | 生成运行发布包 | RuntimePackage | 资产来源可追溯 |

## 6. 对象、点位和接入映射联动流程

| 用户意图 | 推荐入口 | 系统行为 | 生成模型 |
|---|---|---|---|
| 先定义业务对象 | 对象建模 | 创建对象后引导用户添加点位和动作 | ObjectModel、TagModel、ActionModel |
| 先接入外部数据 | 接入映射建模 | 读取外部点表或字段后引导生成点位 | AdapterMappingModel、TagModel |
| 从设备套件生成 | 对象建模 / 资产库 | 实例化设备套件内对象、点位、页面、规则和接入模板 | ObjectModel、TagModel、PageModel、RuleModel、AdapterMappingModel |
| 修复映射错误 | 模型校验中心 | 从校验问题跳转到接入映射或点位详情 | 更新 AdapterMappingModel 或 TagModel |

## 7. 页面、绑定和运行展示流程

| 步骤 | 页面 | 用户操作 | 输出模型 |
|---|---|---|---|
| 1 | 页面建模 | 创建页面或选择页面模板 | PageModel |
| 2 | 页面建模 | 放置组件或组件资产 | PageModel、ResourceRef |
| 3 | 绑定建模 | 选择绑定源和目标属性 | BindingModel |
| 4 | 绑定建模 | 配置表达式和质量码显示 | BindingModel |
| 5 | 模型校验中心 | 校验绑定源、目标和类型 | ModelValidationResult |
| 6 | 发布包中心 | 发布页面结构和绑定定义 | RuntimePackage |

## 8. 规则、事件和闭环流程

V1.0 使用图形化条件树和参数化规则模板表达规则，不支持任意脚本进入核心运行链路。

| 步骤 | 页面 | 用户操作 | 输出模型 |
|---|---|---|---|
| 1 | 规则与事件建模 | 选择规则模板或新建条件树 | RuleModel |
| 2 | 规则与事件建模 | 配置触发条件和输入点位 | RuleModel、EventModel |
| 3 | 动作建模 | 选择动作和动作参数 | ActionModel |
| 4 | 规则与事件建模 | 配置互锁、联动和反馈 | RuleModel、EventModel、ActionModel 引用 |
| 5 | 告警与趋势建模 | 绑定告警或趋势结果 | AlarmModel、TrendModel |
| 6 | 模型校验中心 | 校验闭环完整性 | ModelValidationResult |

## 9. 资产沉淀流程

| 步骤 | 页面 | 用户操作 | 输出 |
|---|---|---|---|
| 1 | 对象建模 / 页面建模 / 规则建模 | 选择可复用内容 | 候选资产内容 |
| 2 | 资产库 / 模板库 | 设置资产类型、名称、版本和兼容信息 | EngineeringAsset |
| 3 | 资产库 / 模板库 | 将多个资产组合为设备套件或行业模板 | AssetPackage |
| 4 | 资产库 / 模板库 | 导出资产包 | AssetPackage 文件和 Manifest |
| 5 | 其它工程 | 导入并实例化资产包 | AssetReference、实例化模型 |

## 10. 发布部署流程

| 步骤 | 页面 | 用户操作 | 输出 |
|---|---|---|---|
| 1 | 模型校验中心 | 执行完整校验 | ModelValidationResult |
| 2 | 发布包中心 | 冻结工程版本 | ProjectSnapshot |
| 3 | 发布包中心 | 构建运行发布包 | RuntimePackage |
| 4 | 部署中心 | 选择目标节点和服务实例 | DeploymentProfile、DeploymentPlan |
| 5 | 部署中心 | 执行部署 | DeploymentRecord |
| 6 | 诊断中心 | 查看部署和运行健康状态 | ServiceHealth、DiagnosticEvent |

## 11. 校验与修复流程

| 问题类型 | 展示位置 | 跳转修复入口 |
|---|---|---|
| 对象引用缺失 | 模型校验中心 | 对象建模 / 关系建模 |
| 点位类型不匹配 | 模型校验中心 | 点位建模 / 绑定建模 |
| 接入映射无效 | 模型校验中心 | 接入映射建模 |
| 规则条件非法 | 模型校验中心 | 规则与事件建模 |
| 动作缺少权限或互锁 | 模型校验中心 | 动作建模 / 规则与事件建模 |
| 页面绑定缺失 | 模型校验中心 | 页面建模 / 绑定建模 |
| 资产版本不兼容 | 模型校验中心 | 资产库 / 模板库 |
| 发布包不兼容 | 发布包中心 | 模型校验中心 / 版本治理结果 |

## 12. 用户友好性要求

1. 每个空页面必须提供下一步建模建议；
2. 每个建模页面必须显示当前模型对象数量和校验状态；
3. 每个错误必须提供跳转修复入口；
4. 每个发布动作必须展示校验结果、版本信息和影响范围；
5. 资产应用必须展示实例化内容和可回退路径；
6. 用户无需理解底层微服务即可完成建模，但页面必须能追溯到模型对象。

## 13. V1.0 不支持范围

1. 不支持多人实时协同编辑；
2. 不支持绕过模型校验直接发布；
3. 不支持任意脚本进入规则运行链路；
4. 不支持所有 adapter 同时作为最小闭环必选实现；
5. 不支持不经用户确认的智能辅助自动写入工程事实源。

## 14. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
