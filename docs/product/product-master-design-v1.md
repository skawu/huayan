# 产品总设计 V1

## 1. 产品定位

Huayan V1 的定位不是若干高保真页面集合，而是面向工业监控与组态交付的桌面产品平台。

## 2. 产品愿景

建立一套可以持续扩展的工业组态平台，使 Designer、Runtime、工程模型、组件元数据、安装部署链围绕同一主线演进。

## 3. 当前阶段判断

- 页面复刻仍有价值，但不再是主线
- 当前主线是工程模型、组件元数据、Designer/Runtime 闭环和交付链
- 项目已进入第一阶段组态 MVP 冲刺

## 4. 当前最小平台闭环

### Designer

- 模板入口
- Library
- Inspector
- 工程读写
- 最小可见 binding/action 配置

### Runtime

- 工程读取
- 页面实例创建
- `runtimeEntry` 解析
- 结构化 binding/action 执行

### 工程模型

- `ProjectDocument`
- `PageModel`
- `WidgetInstanceModel`
- `BindingModel`
- `ActionModel`

### 元数据

- 组件分类
- 可编辑字段
- 可绑定字段
- 动作描述
- Runtime 渲染入口

## 5. 第一阶段组态 MVP 的定义

第一阶段 MVP 不是完整组态平台，而是最小可用能力包：

- Designer 可插入实例并保存到 `ProjectDocument`
- Inspector 至少一部分字段可编辑
- Inspector 至少有最小 binding/action 可见入口
- Runtime 可按 `ProjectDocument + runtimeEntry` 创建实例
- `bindingModels / actionModels` 已进入第一阶段执行链
- 仓库内有正式样例工程和统一验证脚本

## 6. 下一阶段优先级

### P0

- 扩闭环覆盖的组件范围
- 扩 Inspector 可见编辑链
- 扩 Runtime binding/action 执行深度
- 固化 install 后验证与回归

### P1

- 继续拆分 `DesignerShell.qml`
- 继续拆分 `RuntimeProjectScene.qml`
- 继续收口 QML root 与工程结构

### P2

- 安装、部署、打包进一步产品化
- 模板与资产体系继续收口
