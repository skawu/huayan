# Qt / CMake / QML 规则

- 修改任意 `.qml` 文件后，检查 `resources.qrc` 是否包含该文件。
- 新增 QML 组件后，确认已在 `resources.qrc` 或 `qmldir` 中注册。
- 资源文件缺失是 QML 运行时最常见的故障原因，位列第一。
- 修改启动链后验证：QML import 路径、`rootObjects()` 返回值、错误页面加载、启动日志。
- 每次修改 `CMakeLists.txt` 必须说明：修改了哪个目标、哪个源文件或资源，以及原因。
- 禁止引入 GPL-only 或 Commercial-only 依赖（除非 Owner Gate 明确授权）。
- 禁止 QML 直连协议——始终通过 ProtocolAdapter 链通信。
