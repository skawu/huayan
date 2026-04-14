# 组件元数据骨架

## 为什么需要组件元数据

如果只依赖单个 QML 文件，系统只能“能渲染”，但很难稳定支持：

- Designer 分类
- 属性面板
- 绑定能力
- 动作能力
- 模板装配
- 运行时统一创建

组件元数据的作用，是把“可组态组件”从单纯 QML 文件提升为可描述、可管理、可编辑、可运行的标准对象。

## 组件最小元信息

每个组件至少应包含以下元信息：

### type

- 组件唯一类型标识

### title

- 组件显示名称

### category

- 组件所属分类

### default properties

- 默认属性

### editable properties

- 在 Designer 中可编辑的属性

### bindable properties

- 支持绑定的属性

### actions

- 支持的动作集合

### designer panel group

- 在 Designer 面板中的分组归属

### runtime render entry

- Runtime 创建该组件时所需的渲染入口信息

## 现有 P0 组件如何逐步接入

- 先从活跃 P0 组件开始补元数据清单
- 先覆盖最常用组件：
  - 流程页核心组件
  - 总览页核心组件
  - 视频页核心组件
- 初期允许元数据与 QML 文件并存，不做大爆炸改造
- 已建立 `ComponentMetadata / ComponentMetadataRegistry` 代码入口
- 第一批活跃组件已经进入真实元数据注册
- 第二批活跃组件已接入，元数据开始进入 Inspector 和 Runtime

## 与工程模型的关系

- 组件元数据负责描述“组件能做什么”
- 工程模型负责描述“项目里放了哪些组件实例”
- Designer 未来需要同时读取工程模型与组件元数据
- Runtime 未来需要同时读取工程模型与组件元数据

## 下一步接入方式

1. 先为 P0 活跃组件建立最小元数据描述
2. 让 Designer 分类、插入项和属性面板逐步引用这些元数据
3. 让 Runtime 创建组件时逐步从元数据取渲染入口
4. 让元数据与 `ProjectDocument / WidgetInstanceModel` 对齐
5. 再从“页面样板”演进到“可组态组件体系”

## 阶段三补充

- Inspector 已开始接入字段级元数据，先覆盖 `title / label / statusText / subtitle / sectionTag / cardWidth / cardHeight / cardSpacing`
- Runtime 已在 `runtimeEntry` 之上继续接入 `defaultProperties`，让元数据开始影响运行时实例默认配置
- 第三批活跃组件已进入注册表，覆盖总览头部、KPI 带、总览主监控区和视频页头部/联合信息带

## 阶段四补充

- Runtime 已开始在 `registerBindings()` 中读取 `bindableProperties`
- Inspector 已在基础字段之外新增 `number / double / array` 的最小支持
- 第四批元数据已覆盖视频墙主区、运营侧栏、趋势面板和侧边状态面板

## 阶段五补充

- Runtime 已开始在 `registerActions()` 中读取元数据里的 `actions`
- Inspector 已开始支持 `choice` 类型，用于最小枚举/选项编辑
- 第五批元数据已补强视频块、总览侧栏、摘要带和告警表主路径组件

## 阶段六补充

- 元数据已不再只停留在 Library / Inspector / Runtime 的单点能力
- Designer 插入与字段编辑开始通过工程实例同步回 `ProjectDocument`
- Runtime 也开始优先消费 `ProjectDocument + runtimeEntry` 的实例链路
- 下一步重点是把绑定、动作和更多字段继续接到完整组态闭环
