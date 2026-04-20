# 产品总设计 V1

## 1. 产品定位

Huayan V1 的定位不是若干高保真页面集合，而是面向工业监控与组态交付的桌面产品平台。

## 2. 产品愿景

建立一套可以持续扩展的工业组态平台，使 Designer、Runtime、工程模型、组件元数据、安装部署链围绕同一主线演进。

## 3. 当前阶段判断

当前项目已经从“页面主导”切到“平台主导”：

- 页面参考复刻仍保留价值，但不再是主线。
- 当前主线是工程模型、组件元数据、Designer/Runtime 闭环和发布链。
- 第一阶段组态 MVP 已启动，目标是形成最小可演示、可回归、可扩展的组态能力包。

## 4. 当前最小平台闭环

- Designer 负责：
  - 模板入口
  - Library
  - Inspector
  - 工程读写
  - 最小绑定/动作配置
- Runtime 负责：
  - 工程读取
  - 页面实例创建
  - `runtimeEntry` 解析
  - 结构化绑定/动作执行
- 工程模型负责：
  - `ProjectDocument`
  - `PageModel`
  - `WidgetInstanceModel`
  - `BindingModel`
  - `ActionModel`
- 元数据负责：
  - 组件分类
  - 可编辑字段
  - 可绑定字段
  - 动作描述
  - Runtime 渲染入口

## 5. 第一阶段组态 MVP 的定义

第一阶段 MVP 不是完整组态平台，而是最小可用能力包：

- Designer 可以插入实例并保存到 `ProjectDocument`
- Inspector 至少一部分字段可编辑
- Inspector 至少有最小 binding/action 可见入口
- Runtime 可以按 `ProjectDocument + runtimeEntry` 创建实例
- 结构化 `bindingModels / actionModels` 已进入第一批真实执行链
- 仓库内有可直接回归的最小工程样例

## 6. 下一阶段优先级

### P0

- 扩大闭环覆盖的组件范围
- 扩大 Inspector 的字段与分组支持
- 扩大 Runtime 的 binding/action 执行深度

### P1

- 继续拆分 `DesignerShell.qml`
- 继续拆分 `RuntimeProjectScene.qml`
- 继续推进正式 QML root 与工程结构收口

### P2

- 完整安装/部署/打包产品化
- 更完整模板资产体系
- 更系统的行业组件扩展能力
