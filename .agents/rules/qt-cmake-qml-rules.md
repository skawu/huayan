# Qt / CMake / QML 规则

- 修改 `.qml` 文件后，检查 `resources.qrc` 中是否包含该条目。
- 添加新 QML 组件后，确认已在 `resources.qrc` 或 `qmldir` 中注册。
- 缺少 qrc 条目是 #1 最常见的运行时问题。
- 修改启动链后，验证：QML 导入路径、`rootObjects()`、故障回退页面、启动日志。
- 每次 `CMakeLists.txt` 变更必须说明修改的目标、源文件或资源及其原因。
- 禁止引入 GPL-only 或 Commercial-only 依赖，除非经 Owner Gate 明确授权。
- 禁止 QML 直连协议 — 始终使用 ProtocolAdapter 链。
