# 平台主线任务分解 V1

## 1. 文档目的

本文件用于把平台主线拆成可执行工作流，避免项目退回到只做页面的节奏。

## 2. 工程模型主线

### 当前状态

- `ProjectDocument / ProjectModel / PageModel / WidgetInstanceModel` 已落地
- `BindingModel / ActionModel` 已进入闭环主链
- Designer / Runtime 已开始优先按结构化模型工作

### 下一步

- 扩更多组件到结构化闭环
- 扩字段编辑、binding、action 的真实执行深度

## 3. 组件元数据主线

### 当前状态

- `ComponentMetadataRegistry` 已建立
- 多批活跃组件已接入元数据
- Library、Inspector、Runtime 已各自接入一部分元数据链

### 下一步

- 扩更多活跃组件
- 扩字段类型、分组和动作描述
- 让 Runtime 更深层消费元数据

## 4. Designer 编辑链主线

### 当前状态

- 模板入口、Library、Inspector、工程读写已可用
- Inspector 已具备最小分组化字段编辑
- Inspector 已具备最小可见 binding/action 配置链

### 下一步

- 继续减少硬编码入口
- 继续增强可见 binding/action 编辑能力
- 继续把编辑状态直接回写 `ProjectDocument`

## 5. Runtime 工程执行主线

### 当前状态

- Runtime 已优先读取 `ProjectDocument`
- Runtime 已按 `runtimeEntry` 创建实例
- 结构化 binding/action 已进入第一阶段 MVP 执行链

### 下一步

- 扩 binding 执行深度
- 扩 action 执行深度
- 改善日志与调试可见性

## 6. 工程结构与 Qt 6 / CMake 主线

### 当前状态

- 正式入口与 smoke-test 路径已区分
- install / deploy / package 第一版骨架已建立
- `DesignerShell.qml` 与 `RuntimeProjectScene.qml` 已开始持续拆分
- `tools/validation/` 已成为正式验证脚本目录
- `DesignerBottomPanel` 从 `DesignerShell.qml` 提取为独立组件

### 下一步

- 继续拆大文件
- 继续收口 QML root 迁移方向
- 继续收口目录与资源归属

## 7. 安装 / 部署 / 打包主线

### 当前状态

- 默认 install 前缀已收口
- install 后目录已作为 Runtime 有效验证路径
- deploy 脚本已接入 CMake

### 下一步

- 固化 install 后验证脚本
- 扩 Windows / Linux 打包策略
- 把交付链进一步纳入回归

## 8. 第一阶段组态 MVP 状态

### 当前状态

- 项目已进入第一阶段组态 MVP 冲刺
- 当前 MVP 已覆盖：
  - 插入即写工程
  - Inspector 字段回写工程
  - Runtime 优先按工程实例渲染
  - 结构化 binding/action 最小可用执行链
  - 正式样例工程和统一验证脚本

### 下一步

- 扩更多组件
- 扩更多字段
- 扩更深执行链

## 9. 设计令牌与组件库主线

### 当前状态

- `HyDesignTokens`（Runtime）和 `HySharedDesignTokens`（共享映射层）已建立
- Phase 1 基础组件 5 个已落地
- Phase 2 新增 6 个基础组件（Section Header、Summary Rail Item、Bottom Summary Band、Alarm Table Row、Toolbar Strip、Data Field）
- 共享令牌映射层支持 Designer 与 Runtime 共用

### 下一步

- 继续扩大 Designer 活跃区块接入共享令牌
- 继续扩大 Runtime 活跃区块接入新令牌体系
- Phase 3 组件继续扩充

## 10. IEC 61499 / eclipse 4diac 集成主线（预埋）

### 当前状态

- 已建立 `docs/architecture/iec61499-4diac-integration-roadmap-v1.md` 路线图
- 明确了三阶段集成路线（架构预埋 → 数据映射层 → 运行态集成）
- 当前阶段严格不影响主线推进

### 下一步

- 继续按"架构预埋"阶段推进，不接入 4diac 功能
- 等待工程模型稳定后进入第二阶段
- 不在当前阶段做 OPC UA 通信通道或 FORTE 运行时接入
