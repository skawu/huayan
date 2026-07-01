# hy-service-engineering-project 实现规格包

> 文档编码：HY-ISP-ENG-PROJECT-001  
> 文档名称：hy-service-engineering-project 实现规格包  
> 版本号：V1.0  
> 修订内容：初次编写  
> 状态：正式发布  
> 适用范围：Coding Agent 开发工程模型服务  
> 更新日期：2026-07-01

## 1. 规格包目的

本文档汇总 Coding Agent 开发 `hy-service-engineering-project` 所需的服务设计、模型规范、接口契约、服务框架、部署规范和验收标准。

## 2. 输入文档

| 类型 | 文档 |
|---|---|
| 服务设计 | `docs/huayan/服务设计/V1.0/HY-SD-ENG-001-工程域服务设计说明书.md` |
| 模型规范 | `docs/huayan/模型与资产/V1.0/HY-MA-001-模型与资产设计说明书.md` |
| 接口契约 | `docs/huayan/接口与契约/V1.0/HY-IC-001-接口与数据契约规范.md` |
| 服务框架 | `docs/huayan/服务框架/V1.0/HY-SF-001-后台服务框架规范.md` |
| 交付部署 | `docs/huayan/交付部署/V1.0/HY-DD-001-交付部署规范.md` |

## 3. 代码实现范围

```text
services/hy-service-engineering-project/
├── CMakeLists.txt
├── README.md
├── include/
├── src/
│   ├── main.cpp
│   ├── application/
│   ├── domain/
│   ├── infrastructure/
│   ├── interfaces/
│   └── config/
└── tests/
```

## 4. 必须实现的方法

`CreateProject`、`ListProjects`、`GetProject`、`UpdateProjectModel`、`ValidateProject`、`AddAssetReference`、`RemoveAssetReference`、`GenerateProjectSnapshot`、`ArchiveProject`。

## 5. 必须实现的数据对象

`ProjectDocument`、`ProjectModel`、`ProjectRevision`、`ProjectSnapshot`、`ModelValidationResult`、`ProjectSummary`、`ProjectUpdateResult`、`AssetReferenceResult`。

## 6. 实现边界

1. 不依赖 Qt；
2. 不连接外部协议；
3. 不保存运行态实时值；
4. 不管理资产包主数据；
5. 不生成最终 RuntimePackage；
6. 不绕过权限和审计接口；
7. 不自行扩大接口契约。

## 7. 验收标准

| 验收项 | 要求 |
|---|---|
| 编译 | 服务可独立编译。 |
| 启动 | 服务可读取配置并进入 Ready 状态。 |
| 创建工程 | 可创建合法 ProjectDocument。 |
| 保存工程 | revision 正确递增。 |
| 并发控制 | 旧 revision 保存失败。 |
| 校验工程 | 返回 blocker、error、warning 结构。 |
| 快照生成 | 基于指定 revision 生成不可变快照。 |
| 归档工程 | 工程状态变为 archived。 |
| 测试 | 核心方法有单元测试。 |
| 文档 | README 说明实现范围、配置、启动和测试方式。 |

## 8. 修订记录

| 版本号 | 修订内容 | 日期 |
|---|---|---|
| V1.0 | 初次编写 | 2026-07-01 |
