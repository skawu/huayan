# Qt / QML / CMake 规则

本规则适用于 Registry 的 `ui.qml` 和 `build.cmake` route。构建命令、Scope、Preset 和工具链要求以 `docs/zh-CN/07-开发指南/统一构建使用指南.md` 与当前 CMake 机器事实为准。

## QML 资源与启动链

- 修改或新增 `.qml` 文件后，检查对应 `resources.qrc` 和 `qmldir`。
- 新组件必须通过当前模块注册方式可达，不得依赖开发机偶然 import path。
- 修改启动链路后必须验证 QML import path、`rootObjects()`、故障回退页面和启动日志。
- QML 不得直接连接现场协议；必须通过项目批准的 Adapter、应用服务或模型边界。

## CMake

- 修改 `CMakeLists.txt` 必须说明受影响的 target、source、resource、dependency 和原因。
- 新增源文件、QML、资源、测试或安装项必须进入对应当前 target 和验证链。
- 不得新建平行构建入口、临时下载器或与当前 Scope/Preset 冲突的配置文件。

## 构建与验证

- 根 `build.cmd` 是唯一公开构建入口；Windows 使用 `build.cmd <command>`，Linux/macOS 使用同一文件 `./build.cmd <command>`。`doctor`、`dev`、`verify`、`release` 的命令与参数语义跨平台一致。
- 裸 `cmake`、`cmake --build`、`ctest` 只允许用于统一构建指南明确允许的 IDE 集成、定向诊断或复现，不得替代规范入口。
- 工具链缺失、Qt Kit 歧义或 ABI 不匹配时必须失败并列出诊断；不得静默切换编译器、Qt、生成器或技术栈。
- QML/UI 任务还必须执行当前 Issue 规定的启动、状态、视觉或人工验收。

## 禁止事项

- 不得因 UI 实现方便把领域逻辑降格为 QML 胶水。
- 不得让 `src/foundation`、`src/domain`、`src/application` 依赖 Qt。
- 不得绕过资源注册、启动错误处理或测试来掩盖运行问题。
- 不得引入 GPL-only 或 Commercial-only Qt 扩展或第三方依赖。
