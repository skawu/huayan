# RustFS 角色定义

## 定位

RustFS 是 Huayan 的**对象存储抽象层**，提供类似 S3 的 key-value 二进制存储接口。

## 存储内容

| 类型 | 说明 | 示例 |
|---|---|---|
| 模型资产图像 | 设备/组件在 Designer 中使用的图标、缩略图 | `assets/plc-icon.png` |
| SVG 组件文件 | Designer 组件库中的矢量图形 | `components/valve.svg` |
| 预编译 FB 库包 | 功能块库的预编译二进制包 | `fblibs/modbus-rtu-v2.hys` |

## 不存储

- 工程文件 (`.hy`) — 保留现有 ProjectDocument 存储方式
- 数据库数据 — 走 SQLite/其他 DB 层
- 日志 — 走日志系统

## 架构演进

```
V0.2.x ──────────────────────────────────→ V0.4+
  LocalFileSystemRustFS（本地文件系统实现）    RustFS 服务（Rust 实现）
  └─ 存储到 .rustfs/ 目录                     └─ 分布式对象存储
```

- **V0.2.1.0**: 定义抽象接口 `RustFSClient` + 本地文件系统默认实现
- **V0.4+**: 对接 Rust 实现的 RustFS 服务（独立进程/容器），提供分布式对象存储能力
- 上层代码仅依赖 `RustFSClient` 抽象接口，后端可无缝切换

## 设计原则

1. **纯资产存储** — 仅存储二进制大对象（BLOB），不存储结构化数据
2. **Key-value 模型** — 类 S3 的扁平命名空间，key 即路径
3. **接口稳定** — `RustFSClient` 抽象接口一经定义不再轻易修改
4. **零外部依赖** — V0.2.x 仅依赖 Qt6::Core
