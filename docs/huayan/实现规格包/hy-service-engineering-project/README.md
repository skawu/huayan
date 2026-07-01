# hy-service-engineering-project 实现规格包

> Status: review-draft  
> Target: Coding Agent 可执行开发输入包  
> Date: 2026-07-01

## 1. 规格包目的

本目录用于汇总 Coding Agent 开发 `hy-service-engineering-project` 所需的服务设计、模型 Schema、接口契约、配置契约、服务框架、部署要求和验收标准。

## 2. 开发目标

第一阶段目标是开发可运行、可测试、可审核的工程模型服务实现。实现必须严格遵守服务边界，不得自行扩展为资产服务、运行状态服务、协议接入服务或发布包服务。

## 3. 输入文档

| 类型 | 路径 |
|---|---|
| 服务设计 | `docs/huayan/服务设计/engineering/hy-service-engineering-project.md` |
| ProjectDocument Schema | `docs/huayan/模型与资产/schema/project-document.schema.json` |
| ProjectModel Schema | `docs/huayan/模型与资产/schema/project-model.schema.json` |
| API 契约 | `docs/huayan/接口与契约/engineering/project/openapi.yaml` |
| 事件契约 | `docs/huayan/接口与契约/engineering/project/project-events.yaml` |
| 配置契约 | `docs/huayan/接口与契约/config/engineering/project-config-schema.yaml` |
| 服务框架 | `docs/huayan/服务框架/README.md` |
| 交付部署 | `docs/huayan/交付部署/README.md` |

## 4. 代码实现范围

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

必须实现：

1. `CreateProject`；
2. `ListProjects`；
3. `GetProject`；
4. `UpdateProjectModel`；
5. `ValidateProject`；
6. `GenerateProjectSnapshot`；
7. `ArchiveProject`。

## 5. 必须遵守的边界

1. 不依赖 Qt；
2. 不连接外部协议；
3. 不保存运行态实时值；
4. 不管理资产包主数据；
5. 不生成最终 RuntimePackage；
6. 不绕过权限和审计接口；
7. 不自行发明字段级契约；
8. 未定义内容必须标注 TODO 和待评审说明。

## 6. 最小验收标准

| 验收项 | 要求 |
|---|---|
| 编译 | 服务可独立编译 |
| 启动 | 服务可读取配置并进入 Ready 状态 |
| 创建工程 | 可创建合法 ProjectDocument |
| 保存工程 | revision 正确递增 |
| 并发控制 | 旧 revision 保存必须失败 |
| 校验工程 | 返回 blocker/error/warning 结构 |
| 快照生成 | 基于指定 revision 生成不可变快照 |
| 归档工程 | 工程状态变为 archived |
| 测试 | 核心方法有单元测试 |
| 文档 | README 说明实现范围和未实现项 |

## 7. 审核清单

1. 目录结构是否符合服务框架规范；
2. 领域模型是否符合 Schema；
3. API 名称是否符合接口契约；
4. 错误返回是否统一；
5. Repository 是否抽象；
6. 下游依赖是否接口化；
7. 是否存在越界实现；
8. 是否具备健康检查；
9. 是否具备单元测试；
10. 是否保留待评审项。
