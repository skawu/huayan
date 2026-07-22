# hy-runtime-service

无界面（headless）Runtime 服务进程，是 Runtime First（ADR-002）与模块化单体 + 服务就绪 seam（ADR-009）的**硬 seam**装配点。

本进程直接装入工程 JSON 的 `deviceModel` 段，经 `HeadlessRuntimeManager`（`hy_iec61499_runtime`）启动 IEC 61499 运行时引擎（`huayan_iec61499_model`）。它与 `apps/runtime` **共用同一套引擎与同一套 headless 编排层**，仅部署面不同（UI 应用 vs 无界面服务）。

## 硬 seam 约束

- 仅依赖 `Qt6::Core`（HEADLESS）。**禁止**链接 `Qt6::Gui / Quick / Qml / Widgets`。
- 不依赖 `HuayanShared` / `qt-shared`（其经 `actionexecutor.cpp` 引入 `Qt6::Gui`）。
- 事件循环由 `QCoreApplication` 提供（驱动 `QTimer` 周期事件与 `QObject` 信号）。

## 运行

```bash
hy-runtime-service --project path/to/project.json [--cycle-ms 100] [--run-for-ms 0]
```

## 设计细节与裁决事项

详见实现计划文档：`architecture-blueprint/T4-runtime-service-hard-seam.md`
（含硬 seam 验证方式、依赖图、需 Owner Gate / Windows+CI 复核项、应用侧迁移后续步骤）。

本目录只负责进程启动、配置加载、API 暴露和生命周期装配。运行调度与业务行为归属 `src/runtime`、`src/application` 和 `src/domain`。
