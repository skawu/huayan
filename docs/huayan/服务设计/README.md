> ⚠️ **本目录为历史提案，非当前架构事实来源。**
> 本目录假设每个能力都是独立进程（微服务），但项目已拍板 **ADR-009：模块化单体 + 服务就绪 seam，不提前分布式拆分**；结构独立（Skeleton）是部署选择，不是重写。
> 当前权威决策以 `architecture-blueprint/ADR-INDEX.md` 为准。

# Huayan 服务设计文档

> Status: draft  
> Scope: Huayan 后台微服务详细设计文档体系

## 1. 文档定位

本目录用于归档 Huayan 每一个后台微服务的详细设计说明书。

微服务架构文档定义后台服务地图，服务设计文档定义每个服务的职责、交互、数据、流程、依赖、配置、诊断、安全、治理、运行和兼容要求。

## 2. 文档关系

| 文档体系 | 职责 |
|---|---|
| `docs/huayan/微服务架构/` | 定义服务分类、命名、目标态清单和总体边界 |
| `docs/huayan/服务设计/` | 定义每个微服务的详细设计 |
| `docs/huayan/模型与资产/` | 定义工程模型、工程资产、资产包、发布包和版本兼容 |
| `docs/huayan/接口与契约/` | 定义 API、事件、消息、配置和 Schema 的字段级契约 |
| `docs/huayan/用户使用/` | 定义最终用户操作路径 |
| `docs/huayan/二次开发/` | 定义扩展开发方法 |
| `docs/huayan/交付部署/` | 定义部署、升级、回滚和交付检查 |

## 3. 文档结构

```text
docs/huayan/服务设计/
├── README.md
├── 00-服务设计文档模板.md
├── engineering/
├── runtime/
├── adapter/
├── storage/
├── security/
├── diagnostics/
├── governance/
└── intelligence/
```

## 4. 编写顺序建议

优先编写与模型与资产强相关、对整体架构牵引最大的服务：

1. `engineering/hy-service-engineering-project.md`
2. `engineering/hy-service-engineering-asset.md`
3. `engineering/hy-service-engineering-package.md`
4. `governance/hy-service-governance-version.md`
5. `runtime/hy-service-runtime-engine.md`
6. `runtime/hy-service-runtime-state.md`
7. `runtime/hy-service-runtime-rule.md`
8. `runtime/hy-service-runtime-binding.md`

## 5. 模板使用规则

所有服务设计文档统一基于：

```text
00-服务设计文档模板.md
```

章节填写级别：

| 服务类型 | 填写要求 |
|---|---|
| 核心链路服务 | 完整填写全部章节 |
| 普通后台服务 | 完整填写职责、交互、数据、依赖、配置、诊断、安全、测试等章节，其它章节可简写 |
| 实验性或候选服务 | 必须填写定位、职责、边界、交互、数据、待评审问题，其它章节可标记为“待补充” |

## 6. 设计原则

1. 服务设计必须与微服务架构文档中的服务类别、服务命名和数据归属保持一致。
2. 服务设计必须明确对外方法、请求数据、响应数据、事件数据、错误返回、权限要求、审计要求、幂等与并发要求。
3. 字段级 Schema 不在服务设计文档中展开，应归入接口与契约文档。
4. 服务设计必须明确服务拥有的数据、读取的数据、发布的数据和不得修改的数据。
5. 服务设计必须明确运行状态、健康检查、诊断事件、可观测指标和故障隔离策略。
6. 服务设计不得把具体行业、具体场景、具体业务对象或具体业务流程写入核心服务边界。
7. 后台服务不得依赖 Qt。
