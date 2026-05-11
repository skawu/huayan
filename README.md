# Huayan SCADA

Huayan 是一个开源、轻量、本地优先的工业 HMI/SCADA 基础平台。

当前项目以工业 HMI/SCADA 为切入点，长期定位为模型驱动的分布式工业应用平台。技术路线为 Qt 6.8.3 / QML / CMake / C++，属于架构与开发约束，不作为对外产品定位句。

## 当前阶段

Huayan 当前不是完整工业现场 SCADA，也不是 WinCC、力控、亚控等成熟平台的直接替代品。

当前真实阶段是：

```text
V1.0.0.0 基础框架与体验版
→ V1.1.0.0 模型驱动最小闭环建设中
```

已进入主线的关键能力：

- Designer / Runtime 基础闭环。
- `.hy` 工程文件。
- ProjectDocument 工程模型。
- RuntimeDataBridge 数据桥。
- StaticTagService 静态 / 模拟数据链。
- 共享 QML 组件与资源体系。
- V1 主样例与 5 个工业场景样例。
- install 后 Designer / Runtime 可运行的基础部署链。
- DataFlow 真闭环：`ProjectDocument → BindingModel → BindingEngine → RuntimeDataBridge → StaticTagService → UI Property`。

仍在 V1.1.0.0 建设中的能力：

- Designer Bindings Tab。
- Designer Actions Tab。
- EventFlow 编辑与运行闭环。
- ProtocolAdapter：Modbus TCP / MQTT 最小接入。
- AlarmState 最小状态机。
- TrendService 最小采样与查询。
- CTest / CI / install 验证继续补强。

## 不承诺范围

当前阶段不承诺：

- 完整工业现场投产能力。
- 大型 SCADA 的冗余、权限审计、报表和企业级 Historian。
- 完整真实协议生态。
- Web 重构或浏览器壳 Runtime。
- 以 IEC 61499 作为当前产品卖点。

## 核心概念

| 概念 | 说明 |
|---|---|
| Designer | 工程设计端，负责页面、组件、绑定、动作等模型编辑。 |
| Runtime | 工程运行端，负责加载 ProjectDocument 并驱动画面运行。 |
| ProjectDocument | Huayan 的工程模型核心，不只是 UI 快照。 |
| RuntimeDataBridge | Runtime 的统一数据入口，用于连接 Tag / DataFlow 与 QML 属性。 |
| DataFlow | 数据源到组件属性的数据流定义。 |
| EventFlow | UI 事件到动作执行链的事件流定义。 |
| ProtocolAdapter | Modbus TCP、MQTT 等真实设备接入的统一适配层。 |
| AlarmState | 规则驱动的告警状态机。 |
| TrendService | 面向时间序列数据的趋势服务。 |
| Industrial Data Assets | Tag、设备状态、报警事件、趋势历史、操作记录、视频索引、通信状态、场景模型等可复用工业数据资产。 |

## 快速构建

项目只允许使用根目录下的 `build/` 作为构建目录。

```bash
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel
cmake --install build --config Release
```

允许删除 `build/` 后重新构建。

禁止创建或提交：

```text
build-*
build-windows
build-linux
build-debug
build-release
install
dist
cache
log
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

V1 主样例：

```text
examples/projects/v1/huayan-v1-baseline.hy
```

5 个工业场景样例：

```text
examples/projects/v1/scenarios/conveyor-line-monitoring.hy
examples/projects/v1/scenarios/pump-station-monitoring.hy
examples/projects/v1/scenarios/silo-storage-monitoring.hy
examples/projects/v1/scenarios/video-joint-monitoring.hy
examples/projects/v1/scenarios/power-environment-monitoring.hy
```

## 适合谁使用

- 想学习现代 HMI/SCADA 工程模型的开发者。
- 需要轻量本地 Runtime 的工业软件原型项目。
- 需要二次开发能力的设备厂商或系统集成商。
- 工业教学、演示和小型工程验证场景。
- 面向煤矿井下工作面、边缘设备、视频 / 语音 / 传感融合监控的早期验证。

## 不适合谁使用

- 立即要求完整工业现场投产的项目。
- 需要成熟商业 SCADA 全协议、全报表、全权限、全冗余能力的项目。
- 需要纯 Web / H5 Runtime 的项目。
- 不接受 Qt/QML 本地 Runtime 技术路线的项目。

## 文档导航

用户文档：

- `docs/user/quick-start-from-package-v1.md`
- `docs/user/first-hour-experience-v1.md`
- `docs/user/sample-projects-v1.md`

开发者文档：

- `docs/developer/developer-quickstart.md`
- `docs/developer/cmake-build-and-install.md`
- `docs/developer/ci-workflow-guide.md`
- `docs/developer/new-chat-handoff.md`

项目脑 / 长期记忆：

- `docs/project-brain/project-constitution.md`
- `docs/project-brain/current-state.md`
- `docs/project-brain/product-philosophy.md`
- `docs/project-brain/industrial-data-assets.md`
- `docs/project-brain/project-audit-cadence.md`

产品与路线：

- `docs/product/product-roadmap.md`
- `docs/product/v1-feature-list.md`
- `docs/epics/`

## 开发规则

- GitHub 当前状态是事实源。
- 只有 `merged-main` 才能称为完成。
- PR open、CI success、ready-to-merge 都只能称为待合并。
- 中文优先，英文用于代码标识符、命令、API 和必要技术术语。
- 不直接推 main。
- 不引入 Web / Electron / React / Vue 作为 Designer 或 Runtime 主线。

## License

Huayan is released under the Apache License 2.0.
