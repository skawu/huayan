# Repository Implementation Map

> Status: canonical
> Maintainer: Project Owner
> Last updated: 2026-05-21
> 关联：#410、#424、#426-#429、#453

## 1. 概述

本文档将 Huayan 仓库的目录结构与 #410 架构基线对齐，明确每个目录/模块在 V0.1 中的职责、可交付物和后续演进方向。

架构定义：

| 组件 | 描述 |
|------|------|
| Designer | 工业应用工程 IDE（模型编辑、页面布局、协议配置、部署编排） |
| Runtime | V0.1 single-process embedded backend（Frontend + Backend 同一进程） |
| Shared | Designer 和 Runtime 共享的核心模块（模型、服务、协议接口） |

## 2. 目录映射

| 目录 | 架构角色 | V0.1 状态 | 说明 |
|------|----------|-----------|------|
| `shared/core/` | 核心模型与服务 | ✅ 可用 | ProjectModel, TagService, BindingEngine, ActionExecutor, RuntimeDataBridge, ProtocolAdapter 接口 |
| `runtime/` | Runtime | ✅ 可用 | 单进程 embedded backend。Runtime 入口 + QML UI，加载 ProjectDocument 运行 |
| `designer/` | Designer IDE | ✅ 可用 | 工程编辑 IDE。QML 界面 + C++ 核心通过 ProjectDocumentController 组织 |
| `tests/unit/` | 单元测试 | ✅ 可用 | 8 个测试程序，覆盖 core 模块各服务 |
| `tests/smoke/` | 冒烟测试 | ✅ 可用 | 最小 smoke 测试（#426），验证 Runtime 加载 + tag metadata |
| `docs/` | 文档 | ✅ 可用 | 分层文档体系（见 docs/README.md） |
| `examples/` | 示例工程 | ⏳ 规划 | 行业模板和示例工程（#246 系列任务） |
| `assets/` | 素材资源 | ⏳ 规划 | 工业 UI 素材、图片、字体 |
| `schemas/` | JSON Schema | ✅ 可用 | ProjectDocument、TagService 等 schema 定义 |
| `tools/` | 工具脚本 | ✅ 可用 | 治理检查、编码检查、验证脚本 |
| `third_party/` | 第三方依赖 | ✅ 可用 | libmodbus v3.1.12 子模组 |
| `scripts/` | 辅助脚本 | ✅ 可用 | AI 辅助脚本、WeCom 通知等 |

## 3. 构建目标映射

| 构建目标 | 源目录 | 架构角色 |
|----------|--------|----------|
| `HuayanShared` (lib) | `shared/core/` | 核心库。链接到 Runtime 和 Designer |
| `SCADARuntime` (exe) | `runtime/` | Runtime 单进程入口 |
| `SCADADesigner` (exe) | `designer/` | Designer IDE 入口 |
| `test_*` (exe) | `tests/unit/`、`tests/smoke/` | 测试程序，8 unit + 1 smoke |

构建基线：#424。验证命令：`cmake --build build --parallel && ctest --test-dir build --output-on-failure`

## 4. 部署模式映射

| 模式 | V0.1 | 目标架构 | 实现状态 |
|------|------|----------|----------|
| 单机 | ✅ Runtime single-process | 兼容 | 当前实现，Frontend + Backend 同一进程 |
| 分离 | ❌ 不做 | 目标部署模式 | Frontend (QML) ↔ MQTT ↔ Backend Services（容器化） |
| K3S | ❌ 不做 | 目标部署模式 | Backend Services 集群化，多 Frontend 接入 |

详见 `docs/03-architecture/technical-architecture.md` §15 Deployment Architecture。

## 5. 数据流映射

```
外部数据 → ProtocolAdapter → TagService → RuntimeDataBridge → BindingEngine → UI Property

                                                                   → QML getTagInfo()
                                                                   → QML snapshot()
```

质量信号：`tagQualityReceived` (#244) → `RuntimeDataBridge` (#245) → `TagService.quality` (#153)。
当前质量路径已可在 unit test 中验证，UI 质量入口见 #454。

## 6. 事件流映射

```
UI 操作 → ActionModel → ActionExecutor → writeTag / switchPage / log
```

已实现：ActionModel (#148)、ActionExecutor (#150)。
当前 EventFlow 仅为骨架，Batch B 扩展见 docs/03-architecture/ 规划。

## 7. 近期不做范围

- K3S 集群部署
- MQTT Broker 集成
- Runtime Frontend / Backend 分离
- 多用户/权限系统
- 完整体积/重量监控（仅 quality 状态已建立）
- 行业示例工程（#246 系列，规划中）
- 工业 UI 组件库完善（#416，规划中）

## 8. 后续演进方向

| 阶段 | 内容 | 依赖 |
|------|------|------|
| V0.1 收尾 | 质量状态 UI 显示 | #454 |
| | 模拟数据源框架 | #274 |
| | 工程文件格式收敛 | project.schema.json |
| V0.2 | EventFlow Batch B（完整动作执行） | — |
| | 分离部署模式（Frontend/Backend） | — |
| | ProtocolAdapter 扩展（Modbus RTU） | — |
| V0.3 | K3S 集群部署 | — |
| | 行业模板工程 | #246 |
| | 告警/趋势/历史系统 | — |
