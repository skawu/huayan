> Status: canonical-draft
> Language: CN
> Maintainer: Project Owner
> Last updated: 2026-06-06
> Pair: docs/04-development/user-manual/designer-quickstart_EN.md
> History: 2026-06-06 created for V0.8.1.0 documentation supplementation

# Huayan Designer 快速入门

## 前置要求

- 已按照项目快速入门指南完成源码构建
- 可执行文件位于 `./build/bin/SCADADesigner`
- Qt 6.8.3 运行时库已安装并在 `LD_LIBRARY_PATH` 中

## 启动 Designer

```bash
./build/bin/SCADADesigner
```

Designer 启动后主窗口打开。标题栏显示 "SCADA Designer"。在 V0.1 版本中，Designer 默认显示离线（Offline）状态，无需连接远程后端服务。

## 创建和打开 .hy 项目

### 创建新项目

1. 在 Designer 主菜单中选择 "文件 → 新建项目"
2. 输入项目名称和描述信息
3. 选择项目保存路径
4. 点击"确定"创建 `.hy` 文件

### 打开现有项目

1. 选择 "文件 → 打开项目"
2. 浏览文件系统，选择 `.hy` 文件
3. 点击"打开"，Designer 加载项目并显示在编辑器中

`.hy` 文件是 Huayan 的项目文档格式（ProjectDocument），包含 tags、pages、components、bindingModels、actionModels 等结构化定义。

## 页面编辑器基础

Designer 的页面编辑器提供可视化页面布局功能：

- **左侧导航**: DesignSideNavPanel 提供页面列表，点击切换编辑页面
- **中央工作区**: DesignerWorkspacePane 显示当前编辑页面的画布
- **右侧属性面板**: 显示选中组件的属性，支持实时编辑

### 页面管理

- 在页面列表中右键可以添加、重命名、删除页面
- 拖拽页面条目可调整页面顺序
- 每个页面有独立的画布和组件集合

## 组件面板与放置

组件面板（Component Palette）位于界面左侧，按类别组织可用组件：

- **显示组件**: HyGauge（仪表盘）、HyTrend（趋势图）、标签、指示灯
- **控制组件**: HyButton（按钮）、开关、滑块
- **布局组件**: 容器、面板、分割器

### 放置组件

1. 从组件面板中选择想要的组件
2. 拖拽到中央画布的目标位置
3. 松开鼠标完成放置
4. 在右侧属性面板调整组件的位置、大小和样式

## Tag 绑定到 UI 组件

Tag 绑定将 tag 值映射到 UI 组件的属性，实现实时数据显示。

### 绑定步骤

1. 选中画布上的组件
2. 在属性面板中找到 "绑定"（Binding）配置区域
3. 从项目 tag 列表中选择目标 tag
4. 选择绑定模式（如 `value`、`quality`、`label`）
5. 确认后，组件将实时显示 tag 的最新值

绑定引擎（BindingEngine）在 Runtime 加载时自动将 tag 数据源连接到 UI 组件属性。

## 动作配置

动作（Action）将 UI 事件（如按钮点击）映射到具体操作。

### 按钮动作配置

1. 选中已放置的 HyButton 组件
2. 在属性面板找到 "动作"（Action）配置区域
3. 选择动作类型：
   - **Toggle（切换）**: 在两个值之间切换
   - **Ramp（斜坡）**: 按固定速率增加/减少
   - **Pulse（脉冲）**: 输出一个固定宽度的脉冲
   - **Setpoint（设定点）**: 直接写入一个设定值
4. 选择目标 tag（按钮控制哪个 tag）
5. 设置动作参数（目标值、变化率等）

### 导航动作

- 选择动作类型为 "Navigate（导航）"
- 选择目标页面
- 按钮点击时将跳转到指定页面

动作执行器（ActionExecutor）在 Runtime 中通过 MQTT 将控制命令写入 `huayan/v1/action/{area}/{device}/{tag}` 主题。

## 设备模型编辑

Designer 支持 IEC 61499 设备模型编辑：

- DeviceTreePanel: 三层次树形结构（Device → Resource → FBNetwork），支持添加/删除节点
- FBPropertyPanel: 标签页式属性编辑器，包含 Data Inputs 和 Data Outputs
- ValidationErrorPanel: 提供"运行验证"按钮和严重级别过滤器（error/warning/info）

## 项目保存与导出

### 保存项目

- 快捷键 `Ctrl+S` 保存当前项目
- 选择 "文件 → 保存" 或 "另存为"
- 保存时 Designer 将项目序列化为 `.hy` 文件（JSON 格式）

### 导出

- 选择 "文件 → 导出" 可导出为不同格式
- 导出的 `.hy` 文件可直接用 Runtime 加载运行

## 常见问题

| 现象 | 可能原因 |
|------|----------|
| Designer 启动后白屏 | GPU/驱动不支持 Qt Quick，检查显卡驱动 |
| 无法创建新项目 | 保存路径无写入权限，更换路径 |
| 组件无法拖拽到画布 | 组件面板未正确初始化，重启 Designer |
| 绑定后组件不显示值 | 绑定路径错误或 tag 名称不匹配，检查 tag 列表 |
