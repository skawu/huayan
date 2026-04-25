# 华颜 SCADA

华颜是基于 Qt 6 的开源工业 SCADA（监控与数据采集）/ 组态平台。

## 项目目标（V1.0.0.0）

- **开箱可用**：最小化设置即可使用的功能
- **样例可运行**：所有样例项目均可加载和运行
- **基础编辑闭环**：完整的 Designer 编辑 → 保存 → Runtime 加载工作流
- **工程加载**：Runtime 可加载和显示工程

## 核心能力

- **Designer**：用于创建和编辑 SCADA 工程的可视化编辑器
- **Runtime**：用于执行和显示 SCADA 工程的运行时引擎
- **ProjectDocument**：核心工程数据结构和序列化
- **RuntimeDataBridge**：统一的运行时标签管理数据桥
- **Shared 组件库**：可重用的工业 UI QML 组件
- **Shared 资源库**：统一的图标、图片和视觉资产
- **V1 主样例**：全面的基线样例工程
- **5 个工业场景样例**：真实工业监控场景

## 快速开始

### 推荐：VSCode + CMake Tools
1. 安装 VSCode 和 CMake Tools 扩展
2. 按 `Ctrl+Shift+P` 运行：
   - `CMake: 清理`
   - `CMake: 配置`
   - `CMake: 生成`
   - `CMake: 安装`

### 替代方案：命令行
```powershell
# 统一构建入口（推荐）
powershell -ExecutionPolicy Bypass -File tools/product/Invoke-V1Build.ps1

# 产品流水线（用于验证和打包）
powershell -ExecutionPolicy Bypass -File tools/product/Invoke-ProductPipeline.ps1 -BuildDir build -ProjectPath examples/projects/v1/huayan-v1-baseline.huayan.json
```

## 禁止的构建命令

- ❌ `cmake ..`
- ❌ `make`
- ❌ `nmake`
- ❌ Visual Studio 生成器探测
- ❌ 子构建目录

## 样例工程

- **V1 主样例**：`examples/projects/v1/huayan-v1-baseline.huayan.json`
- **场景样例**：
  - `examples/projects/v1/scenarios/conveyor-line-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/pump-station-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/silo-storage-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/video-joint-monitoring.huayan.json`
  - `examples/projects/v1/scenarios/power-environment-monitoring.huayan.json`

## 从发布包启动

解压发布包后：

1. **启动 Designer**：
   ```
   bin/SCADADesigner.exe
   ```

2. **启动 Runtime 并加载主样例**：
   ```
   bin/SCADARuntime.exe --project examples/projects/v1/huayan-v1-baseline.huayan.json
   ```

## 文档导航

- **用户文档**：
  - 发布包快速开始：`docs/user/quick-start-from-package-v1.md`
  - 第一小时体验：`docs/user/first-hour-experience-v1.md`
  - 样例项目：`docs/user/sample-projects-v1.md`

- **开发者文档**：
  - 开发者快速上手：`docs/developer/developer-quickstart.md`
  - 模型执行规则：`docs/developer/model-execution-rules.md`
  - 分支与 PR 工作流：`docs/developer/branch-and-pr-workflow.md`

- **产品文档**：
  - 产品路线图：`docs/product/product-roadmap.md`
  - V1 功能清单：`docs/product/v1-feature-list.md`

- **设计文档**：
  - 资源系统：`docs/design/resource-system-v1.md`
  - 图标与资产规范：`docs/design/icon-and-asset-guidelines-v1.md`

## 开发

### 环境要求
- Qt 6.8.3（MinGW 13.1.0 套件）
- CMake 3.25+
- Ninja 1.11+
- MinGW 13.1.0

### 构建说明
详细构建说明见 `docs/developer/developer-quickstart.md`。

### 模型执行规则
所有模型执行者必须遵循 `docs/developer/model-execution-rules.md` 中的规则。

## Issue 和路线图管理

- **Issues**：使用 GitHub Issues 提交 bug 报告、功能请求和问题
- **路线图**：项目路线图见 `docs/product/product-roadmap.md`
- **V1 功能清单**：V1.0.0.0 功能范围见 `docs/product/v1-feature-list.md`

## 参与开发

欢迎贡献！请：
1. Fork 仓库
2. 创建功能分支
3. 进行更改
4. 提交拉取请求

## 许可证

华颜以 Apache License 2.0 发布。
