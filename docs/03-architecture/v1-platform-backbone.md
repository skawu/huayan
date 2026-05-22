# V1 平台骨架

## 文档目的

V1 的目标不是继续堆“写死页面”，而是逐步收口成工业组态平台。本文件定义平台骨架的最小对象集合，以及 Designer / Runtime 后续应该围绕什么主线演进。

## V1 平台目标

- 支撑项目、页面、组件实例、属性、绑定、动作、资源引用、模板/预设的统一组织
- 让 P0 页面从“样板页”逐步收口到“平台可管理页面”
- 为后续 Designer / Runtime 共用元数据、组件注册、模板装配和发布链打基础

## 最小平台骨架

### Project

- 项目级容器
- 保存页面列表、入口页、设计分辨率、项目标签和全局设置

### Page

- 页面级容器
- 保存页面尺寸、模板类型、背景、组件实例列表

### Widget / Component Instance

- 页面中的实例对象
- 至少包含：
  - `id`
  - `type`
  - `x / y / width / height`
  - `properties`
  - `bindings`
  - `actions`

### Property Bag

- 组件实例的属性容器
- 用于保存显示、布局、风格和运行时配置

### Binding

- 属性到标签或数据源的映射
- 运行时负责解析，Designer 负责编辑与展示

### Action

- 实例交互后的动作描述
- 例如写标签、切页、设置属性

### Asset Reference

- 资源引用
- 指向图标、图片、SVG、模板或预设相关资产

### Template / Preset

- 模板负责页面级起版
- 预设负责局部骨架或局部装配

## Designer / Runtime 职责

### Designer

- 编辑 Project / Page / Instance 结构
- 管理模板入口、预设入口和属性面板
- 负责把可编辑结构保存成项目文档

### Runtime

- 加载 Project / Page
- 创建运行时实例
- 解析 Binding / Action
- 按模板和组件元数据渲染页面

## 当前已有雏形

- Project / Page 基础结构已经存在
- Widget / Component Instance 基础结构已经存在
- ProjectDocument / Binding / Action 第一版骨架已经进入 `shared/core/project/`
- 组件元数据入口已建立 `ComponentMetadata / ComponentMetadataRegistry`
- Runtime 已具备基础 Binding / Action 雏形
- 模板 / 预设体系已经有第一批落地
- install / deploy / package 已进入产品主线，不再只是开发辅助动作
- 产品总设计与平台主线任务分解文档已经建立

## 当前还缺的部分

- 统一的组件元数据骨架进入代码接入
- 更清晰的组件注册与运行时渲染入口
- 更完整的属性分组与可编辑属性定义
- 模板 / 预设 / 组件元数据三者的一致性
- 发布物目录、命名和平台差异配置
- Designer / Runtime 与工程模型的第一批真实接线

## 下一阶段优先顺序

1. 建立组件元数据骨架的代码接入点
2. 让 ProjectDocument 进入 Designer / Runtime 主读写链
3. 把活跃组件逐步接入统一元数据
4. 让 Designer 面板更多依赖元数据，而不是硬编码
5. 让 Runtime 渲染入口更多依赖元数据，而不是散落判断
