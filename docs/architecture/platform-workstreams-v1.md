# 平台主线任务分解 V1

## 1. 文档目的

本文件用于把平台主线拆成可执行工作流，避免项目再次退回“只做页面”的节奏。

## 2. 工程模型主线

### 当前状态

- `ProjectDocument / ProjectModel / PageModel / WidgetInstanceModel` 已落地
- `BindingModel / ActionModel` 已落地
- Designer / Runtime 已开始走结构化闭环

### 下一步

- 扩大结构化模型覆盖范围
- 继续把字段编辑、绑定、动作接到模型主链

## 3. 组件元数据主线

### 当前状态

- `ComponentMetadataRegistry` 已落地
- 第一批到第五批活跃组件已接元数据
- Library、Inspector、Runtime 已各接入一部分元数据链路

### 下一步

- 继续扩更多活跃组件
- 继续扩更多字段类型
- 继续扩更深 binding/action 执行链

## 4. Designer 编辑链主线

### 当前状态

- 模板入口、Library、Inspector、工程读写已可用
- Inspector 已具备最小分组字段编辑
- Inspector 已具备最小 binding/action 可见入口

### 下一步

- 继续减少硬编码入口
- 继续增强 binding/action 最小编辑能力
- 继续把更多编辑状态直接回写 `ProjectDocument`

## 5. Runtime 工程执行主线

### 当前状态

- Runtime 已优先读取 `ProjectDocument`
- Runtime 已开始按 `runtimeEntry` 创建实例
- 结构化 binding/action 已进入第一批真实执行链

### 下一步

- 继续扩 binding 执行深度
- 继续扩 action 执行深度
- 继续改善日志与调试可见性

## 6. 工程结构与 Qt 6 / CMake 主线

### 当前状态

- 正式入口与 smoke-test 路径已分离
- install / deploy / package 第一版骨架已建立
- `DesignerShell.qml` 与 `RuntimeProjectScene.qml` 已开始持续拆分

### 下一步

- 继续真实拆分 Shell 大文件
- 继续收口 QML root 迁移方向
- 继续收口目录与资源归属

## 7. 第一阶段组态 MVP 状态

### 当前状态

- 已进入“第一阶段组态 MVP 冲刺”
- 当前最小能力包包含：
  - 插入即写工程
  - Inspector 字段回写工程
  - Runtime 优先按工程实例渲染
  - 结构化 binding/action 最小执行
  - 最小工程样例回归

### 下一步

- 扩更多组件
- 扩更多字段
- 扩更深执行链

## 8. 优先级

### P0

- 闭环扩深
- 元数据扩深
- MVP 回归样例扩展

### P1

- 大文件继续拆分
- 安装/部署/打包继续产品化

### P2

- 页面模板资产体系继续整理
- 长尾工程结构治理继续推进
