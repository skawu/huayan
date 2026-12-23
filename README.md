<div align="center">

<img src="assets/branding/huayan-software-horizontal.png" alt="Huayan（华颜）" width="380">

**开源 · 模型驱动工业应用平台**

以结构化工程模型为唯一事实核心，贯穿设计、运行、服务集成与工程交付。

[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)](#快速开始)
[![Qt source](https://img.shields.io/badge/Qt%20source-6.8.3-41CD52.svg)](#快速开始)
[![CMake](https://img.shields.io/badge/CMake-%E2%89%A5%203.22-064F8C.svg)](#快速开始)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-4C8CBF.svg)](#快速开始)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](.github/PULL_REQUEST_TEMPLATE.md)

简体中文 | [English](README_EN.md)

</div>

---

## 版本与获取

**Huayan 仍处于产品研发阶段。目前没有经正式产品发行验证的可下载安装包。** 以下为 2026-12-23 核对结果；实时状况以 [GitHub Releases](https://github.com/skawu/huayan/releases) 和对应版本说明为准。

| 版本/渠道 | 实际状态与获取方式 |
|---|---|
| [V0.1.0.0](https://github.com/skawu/huayan/releases/tag/v0.1.0.0) | 历史源码发行：Runtime 最小可信闭环，仅 mock 数据，未上传软件安装资产；可取得该版本源码，不适用于生产部署。 |
| [v0.3.0.0](https://github.com/skawu/huayan/tree/v0.3.0.0) | 历史 Git 标签，未建立对应 GitHub Release，不是正式安装版。 |
| [D1 DEV 代表性历史预发布记录（1460622e）](https://github.com/skawu/huayan/releases/tag/d1-candidate-1460622e) | Windows x64 Debug / Qt 6.8.3 历史试用快照；仅作历史事实记录，并非最新或完整的候选列表，也不是当前源码候选、正式签名或现场验收产品。不建议下载或实际部署任何旧候选资产；2026-12-23 已撤下五项历史评测签名套件附件，原预发布记录和其他附件保留；撤下附件不表示旧副本或信任锚风险已消除。历史评测套件以及仍信任旧评测锚的候选二进制均不得用于现场或生产。 |
| 当前源码研发 | 构建标识 V0.8.2.1 并非发行版本号；main/develop 使用 Qt 6.8.3 源码配置。Qt 6.12.1 为迁移目标并已有独立开发候选，尚未取得正式发行资格。使用下方源码构建入口。 |

- [全部标签](https://github.com/skawu/huayan/tags) · [版本说明与交付准入](docs/zh-CN/11-版本发布/README.md) · [历史研发变更](CHANGELOG.md)。
- 正式安装、升级、回退、兼容性与支持范围须随具体 Release 提供并验证。下面的能力说明反映产品设计及源码研发范围，并非上述历史版本的已交付能力清单。

## Huayan 是什么

Huayan（华颜）是**模型驱动的工业应用平台**。工业应用的建模、运行、服务集成与工程交付围绕工程模型形成一条可校验、可复现、可复用的链路。

| 维度 | Huayan 的做法 |
|---|---|
| 事实核心 | 结构化工程模型与机器可读契约（`schemas/`） |
| 交付物 | 可校验、可发布的运行制品（RuntimePackage） |
| 复用方式 | 模型与行业资产基线组合复用 |
| 扩展方式 | 明确层级边界 + 受控协议网关与服务 |

产品语义与能力口径以[产品定义](docs/zh-CN/02-产品定义/Huayan产品定义.md)、[产品边界与非目标](docs/zh-CN/02-产品定义/产品边界与非目标.md)和[产品能力地图](docs/zh-CN/02-产品定义/产品能力地图.md)为准。

## 核心能力

| 能力域 | 内容 |
|---|---|
| 工程建模（Designer） | 工程/资产建模、画面与资产编排、绑定、动作与告警、历史与趋势、校验与发布 |
| 运行执行（Runtime） | 运行制品装载与执行、状态订阅、动作闭环、告警趋势、诊断 |
| 平台服务 | 工程、资产、运行、协议适配、发布与治理的受控服务（`services/hy-*`） |
| 协议接入 | Modbus、OPC UA、MQTT 适配器与网关（CAN 为候选能力） |
| 机器契约 | `schemas/` 作为跨模块、跨进程与工程文件的唯一契约来源 |
| 工程治理 | 统一构建入口、分层测试、结构边界门禁、文档治理与 AI 协作规则 |

## 架构一览

```mermaid
flowchart LR
  S["schemas/<br/>机器契约"] --> C["src/<br/>领域 · 应用 · 运行 · 网关 · 存储"]
  C --> V["services/hy-*<br/>进程装配"]
  V --> A["apps/<br/>Designer · Runtime"]
  S -.->|契约束定| A
```

依赖方向由外向内，Qt 只出现在 `apps/` 或明确命名的适配层；分工、禁止事项与发布运行链的完整定义见[逻辑视图](docs/zh-CN/04-系统架构/逻辑视图.md)与[HY-OD-002 产品总体设计与系统架构](docs/zh-CN/04-系统架构/HY-OD-002/README.md)。

## 快速开始

| 项目 | 要求 |
|---|---|
| 编译器 | Windows：Visual Studio 2022 或 Qt 配套 MinGW；Linux：宿主机 GCC |
| Qt | main/develop 的源码配置为 **6.8.3**；Designer/Runtime 必需，后台与网关不需要 Qt。Qt 6.12.1 迁移候选按其独立精确源码及工具链要求构建，不等同正式支持。 |
| CMake | ≥ 3.22；Ninja 优先复用 Qt SDK 自带 |
| 依赖 | 通过 submodule 与离线制品受控准备，**默认不联网下载** |

构建链不需要 Python、PowerShell 或任何第三方包管理器。

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan

# Windows
build.cmd doctor
build.cmd dev --scope designer
build.cmd dev --scope runtime-minimal

# Linux
./build.cmd doctor
./build.cmd dev --scope designer
./build.cmd dev --scope runtime-minimal
```

Designer/Runtime 的实际产物目录取决于所选平台、配置与构建 preset；**不要假定固定 `build/bin` 路径**。以 `build.cmd` 本次输出和[统一构建使用指南](docs/zh-CN/07-开发指南/统一构建使用指南.md)中的受支持产物/运行说明为准。

> `HuayanRuntime --project` 是当前的开发/兼容入口；生产链路固定为 `Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation`，生产 Runtime 只装载已接纳的 RuntimePackage。

只改后台或网关时可用窄 Scope 缩短内环：`./build.cmd dev --scope backend-local`（可选值 `backend-local`、`gateway-dev`、`designer`、`runtime-minimal`、`desktop-core`、`full-platform`）。完整命令、选项与排错见[统一构建使用指南](docs/zh-CN/07-开发指南/统一构建使用指南.md)。

## 仓库结构

| 路径 | 作用 |
|---|---|
| `apps/` | 用户应用与 UI 适配层：`designer/`、`runtime/`、`common/` |
| `services/` | `hy-*` 服务进程入口与生命周期装配 |
| `src/` | 可复用平台源码：domain、application、runtime、gateways、storage 等 |
| `schemas/` | 跨模块、跨进程共享的机器可读契约 |
| `depends/` | 受控第三方源码与离线制品 |
| `deploy/` | 部署与交付资产（compose、k8s、k3s、charts、package） |
| `docs/` | 受控文档体系（`zh-CN` 为 canonical，另有 en-US、de-DE、ru-RU 入口） |
| `examples/` | 最小样例、能力演示与行业场景样例 |
| `tests/` | 单元、契约、集成、网关、端到端、基准与 smoke 测试 |
| `tools/` | 文档门禁、仓库治理与工程工具 |
| `assets/` | 共享资源与设计资产 |

## 文档导航

| 入口 | 内容 |
|---|---|
| [文档中心](docs/README.md) | 全部文档入口与事实源规则 |
| [中文正式文档体系](docs/zh-CN/README.md) | canonical 人类可读事实源（按角色阅读路径索引） |
| [产品定义](docs/zh-CN/02-产品定义/README.md) · [需求规格](docs/zh-CN/03-需求规格/README.md) | 定位、能力、边界与正式需求 |
| [系统架构](docs/zh-CN/04-系统架构/README.md) · [软件设计](docs/zh-CN/05-软件设计/README.md) | 架构视图、模型体系、分层设计 |
| [开发指南](docs/zh-CN/07-开发指南/README.md) | 快速开始、统一构建、边界速查 |
| [部署运维](docs/zh-CN/09-部署运维/README.md) | 安装、离线部署、配置、升级回滚、故障诊断 |
| [测试验收](docs/zh-CN/10-测试验收/README.md) · [用户文档](docs/zh-CN/12-用户文档/README.md) | 测试与验收口径、Designer/Runtime 操作指南 |
| [English documentation](docs/en-US/README.md) | English documentation entry |

## 项目状态与事实源

- 项目处于活跃开发中；实际发行状态以 [GitHub Releases](https://github.com/skawu/huayan/releases)、对应标签与制品证据为准。[CHANGELOG](CHANGELOG.md) 保留历史研发记录，不单独证明发行。
- 只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档具有正式效力。
- 字段级工程事实以 `schemas/`、代码、CMake 与测试为准；产品计划、需求、研发任务、进度和产品验收以禅道为权威，GitHub 保留工程技术协作及验证证据，不作为平行任务管理入口。

## 参与贡献

1. 先建 Issue（原子任务），再开独立分支与 PR。
2. 遵守架构边界与 [`.github/PULL_REQUEST_TEMPLATE.md`](.github/PULL_REQUEST_TEMPLATE.md)，不绕过门禁。
3. 按改动范围选择对应的受支持验证 route/profile/Scope，执行**最窄且充分**的验证；文档、治理或窄范围改动不以裸 `build.cmd verify` 作为一刀切最低要求，涉及产品/构建链时再按适用 Scope 执行 `build.cmd verify`。
4. 按改动范围补充契约、集成、QML 启动、安装树 smoke 等专项验证；本地结果只证明当前宿主环境。
5. 由 `.github/CODEOWNERS` 指定责任人评审，CI 必须通过。

AI 工具可以参与研发，但必须从根 [AGENTS.md](AGENTS.md) 进入，并遵守 `.agents/` 规则（该文件是唯一 AI Agent 根入口）。

## 安全

安全漏洞请勿通过公开 Issue 披露，处理流程见 [SECURITY.md](SECURITY.md)。

## 许可证与第三方

- Huayan 以 [Apache License 2.0](LICENSE) 发布。
- 第三方组件与许可证清单见 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)。
