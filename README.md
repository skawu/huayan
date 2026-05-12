# Huayan SCADA

Huayan SCADA 是一个开源、轻量、本地优先，面向工业 HMI/SCADA 与边缘运行场景的模型驱动工业应用平台。

它面向工业设备监控、边缘可视化、工程样例验证、教学学习和二次开发场景，提供从工程设计到运行展示的基础能力。

Huayan 的重点不是复制传统大型 SCADA 的全部功能，而是通过工程模型、数据流、事件流、运行时和工业组件体系，构建可扩展、可本地运行的工业应用基础。

## 主要能力

- **Designer**：用于创建和编辑 HMI/SCADA 工程。
- **Runtime**：用于加载工程并运行工业监控画面。
- **工程文件**：使用 `.hy` 文件保存工程结构。
- **工程模型**：以 ProjectDocument 描述页面、组件、数据绑定和动作等内容。
- **数据桥接**：通过 RuntimeDataBridge 将工程数据传递给 Runtime 画面。
- **组件与资源**：提供基础工业界面组件、共享 QML 组件和资源目录。
- **样例工程**：提供主样例和多个工业场景样例，便于快速体验。

## 适合的使用场景

- 工业 HMI/SCADA 原型验证。
- 中小型工业可视化项目的二次开发。
- 边缘设备或本地运行环境中的监控界面。
- 工业软件教学、培训和研究。
- 面向煤矿、泵站、输送线、仓储、视频联动等场景的早期验证。

## 当前边界

Huayan 仍在持续开发中。当前版本适合作为开源工业 HMI/SCADA 基础框架和体验版本使用。

当前不应将 Huayan 直接视为成熟商业 SCADA 的完整替代品，也不应直接用于未经验证的工业现场投产环境。

## 快速构建

项目使用 CMake 构建。默认构建目录为根目录下的 `build/`。

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cmake --install build --config Release
```

## 安装后运行

Windows：

```powershell
build\install\bin\SCADADesigner.exe
build\install\bin\SCADARuntime.exe --project examples\projects\v1\huayan-v1-baseline.hy
```

Linux：

```bash
build/install/bin/SCADADesigner
build/install/bin/SCADARuntime --project examples/projects/v1/huayan-v1-baseline.hy
```

## 示例工程

主样例：

```text
examples/projects/v1/huayan-v1-baseline.hy
```

工业场景样例：

```text
examples/projects/v1/scenarios/conveyor-line-monitoring.hy
examples/projects/v1/scenarios/pump-station-monitoring.hy
examples/projects/v1/scenarios/silo-storage-monitoring.hy
examples/projects/v1/scenarios/video-joint-monitoring.hy
examples/projects/v1/scenarios/power-environment-monitoring.hy
```

## 文档

用户文档：

- `docs/user/quick-start-from-package-v1.md`
- `docs/user/first-hour-experience-v1.md`
- `docs/user/sample-projects-v1.md`

开发者文档：

- `docs/developer/developer-quickstart.md`
- `docs/developer/cmake-build-and-install.md`
- `docs/developer/ci-workflow-guide.md`

产品与设计文档：

- `docs/product/product-roadmap.md`
- `docs/product/v1-feature-list.md`
- `docs/design/`

项目治理与研发过程文档位于：

- `docs/project-brain/`
- `docs/developer/`
- `docs/epics/`

这些文档主要服务于项目维护、版本规划和开发协作，不作为 README 的对外产品介绍内容。

## License

Huayan is released under the Apache License 2.0.
