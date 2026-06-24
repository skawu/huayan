# Runtime 界面命名清理后续项

## 背景

Huayan Designer 和 Huayan Runtime 是 Huayan 用户界面的两个形态：设计器界面和运行时界面。

界面层不再使用旧的 SCADA 概念描述。

## 已完成

- Designer 顶层窗口标题已调整为 `Huayan Designer`。
- Runtime 顶层 QML 标题和欢迎页已调整为 `Huayan Runtime`。
- 中英文应用名已去除旧命名。

## 待处理

`apps/runtime/src/main.cpp` 中仍有少量旧字符串和历史乱码注释，需要使用本地 patch 清理：

- `Huayan SCADA Runtime` 改为 `Huayan Runtime`。
- `Huayan SCADA Datasource CLI` 改为 `Huayan Runtime Datasource CLI`。
- `Huayan SCADA --datasource headless mode` 改为 `Huayan Runtime --datasource headless mode`。
- `Huayan.SCADA` QML module 注册名改为 `Huayan.Runtime` 或兼容迁移方案。
- 文件头部历史乱码注释重写为 Runtime 用户界面入口说明。

## 验收

- `apps/designer` 与 `apps/runtime` 可见界面、应用名和注释不再使用旧命名。
- 如保留兼容 module，需要在代码注释中说明兼容原因。
- 不修改业务逻辑。
