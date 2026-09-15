<div align="center">

<img src="logo/huayan-software-horizontal.png" alt="Huayan（华颜）" width="380">

**开源 · 模型驱动工业应用平台**

面向工业现场与工程交付：一次建模，可校验、可发布、可复用。

[![License](https://img.shields.io/badge/license-Apache--2.0-blue.svg)](LICENSE)
[![C++20](https://img.shields.io/badge/C%2B%2B-20-00599C.svg)](#从源码构建)
[![Qt](https://img.shields.io/badge/Qt-6.8.3-41CD52.svg)](#从源码构建)
[![CMake](https://img.shields.io/badge/CMake-%E2%89%A5%203.22-064F8C.svg)](#从源码构建)
[![Platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-4C8CBF.svg)](#构建矩阵)
[![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen.svg)](.github/PULL_REQUEST_TEMPLATE.md)

简体中文 | [English](README_EN.md)

</div>

---

## 目录

- [Huayan 是什么](#huayan-是什么)
- [核心能力](#核心能力)
- [架构一览](#架构一览)
- [快速开始](#快速开始)
- [构建矩阵](#构建矩阵)
- [仓库结构](#仓库结构)
- [示例与行业场景](#示例与行业场景)
- [文档](#文档)
- [部署与交付](#部署与交付)
- [项目状态与事实源](#项目状态与事实源)
- [参与贡献](#参与贡献)
- [安全](#安全)
- [许可证与第三方](#许可证与第三方)

## Huayan 是什么

Huayan（华颜）是**模型驱动的工业应用平台**。它以结构化工程模型为唯一事实核心，把工业应用的设计、运行、服务集成和工程交付串成一条可校验、可复现、可复用的链路——而不是再做一套把所有逻辑写在画面和脚本里的传统 SCADA/HMI。

| | 传统组态/SCADA 思路 | Huayan |
|---|---|---|
| 事实核心 | 画面文件、脚本、点表各自为政 | 结构化工程模型与机器可读契约（`schemas/`） |
| 交付物 | 现场逐台调试出来的工程副本 | 可校验、可发布的运行制品（RuntimePackage） |
| 复用方式 | 复制工程再改 | 模型 + 行业资产基线组合复用 |
| 扩展方式 | 私有插件隐式耦合 | 明确层级边界 + 受控协议网关与服务 |

**不是什么**：不是 PLC/DCS/安全仪表系统的替代品，不是通用图形组态工具，也不是"把 Qt 界面包装成工业软件"。产品语义、边界与非目标以[产品定义](docs/zh-CN/02-产品定义/Huayan产品定义.md)、[产品边界与非目标](docs/zh-CN/02-产品定义/产品边界与非目标.md)和[产品能力地图](docs/zh-CN/02-产品定义/产品能力地图.md)为准。

## 核心能力

| 能力域 | 内容 |
|---|---|
| 工程建模（Designer） | 工业应用工程 IDE：工程/资产建模、画面与资产编排、数据绑定、动作与告警、历史与趋势、校验与发布 |
| 运行执行（Runtime） | 装载并执行运行制品：状态订阅、动作闭环、告警趋势、诊断与现场运行能力 |
| 平台服务 | 围绕工程、资产、运行、协议适配、发布与治理提供受控服务能力（`services/hy-*`） |
| 协议接入 | Modbus、OPC UA、MQTT、CAN 网关与适配器，可独立于 Qt 以标准 C++ 构建 |
| 机器契约 | `schemas/` 提供跨模块、跨进程和工程文件的唯一机器可读契约来源 |
| 行业基线 | 面向流程与离散行业的可复制交付样例与行业资产基线 |
| 工程治理 | 统一构建入口、分层测试、结构边界门禁、文档治理与 AI 协作规则 |

## 架构一览

```text
                    ┌──────────────────────────────┐
                    │  schemas/  机器可读契约唯一来源 │
                    └──────────────┬───────────────┘
                                   │
        src/domain  →  src/application  →  src/runtime │ src/gateways │ src/storage
                                   │
                    services/hy-*   进程装配（不含领域行为）
                                   │
                    apps/designer  ·  apps/runtime（Qt/QML 只允许出现在此层）
```

平台边界方向固定为：

```text
schemas/* → src/domain → src/application → src/runtime | src/gateways | src/storage
          → services/hy-* → apps/*
```

不可突破的几条硬边界：

- `services/hy-*` 只做进程装配，不放领域行为；可复用逻辑必须进入 `src` 的明确层级。
- 跨模块、跨服务契约进入 `schemas/`，不得用内部类型代替契约。
- Qt 代码只能位于 `apps/*` 或明确命名的 Qt 适配层；Qt 类型不得进入 `src/foundation`、`src/domain`、`src/application`。
- `backend-local` 与 `gateway-dev` 两个 Scope 完全不链接 Qt 库。

细节见[源码目录边界](src/README.md)、[服务目录](services/README.md)与[系统架构](docs/zh-CN/04-系统架构/README.md)。

## 快速开始

### 环境要求

| 项目 | 要求 |
|---|---|
| 编译器 | Windows：Visual Studio 2022（MSVC x64）或 Qt 配套 MinGW；Linux：宿主机 GCC |
| Qt | **6.8.3**（Designer/Runtime 必需；`backend-local`、`gateway-dev` 不需要 Qt 库） |
| CMake | ≥ 3.22（最低兼容基线 Ubuntu 22.04 LTS；Qt SDK 自带 `Tools/CMake` 会被优先复用） |
| Ninja | Qt SDK 自带 `Tools/Ninja` 优先，缺失时回退系统 PATH |
| Git | 宿主机提供；`ccache` 可选，缺失不阻断构建 |
| 第三方依赖 | 通过 submodule / 离线制品按仓库受控方式准备，**默认不联网下载** |

构建链**不需要 Python、PowerShell 或任何第三方包管理器**。

### 1. 获取源码

```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
```

### 2. 环境体检

```bash
# Windows
build.cmd doctor

# Linux / macOS（同一个 build.cmd 的 POSIX 分支）
./build.cmd doctor
```

`doctor` 会体检 Qt SDK Root、Qt Kit、CMake、Ninja、编译器、Git、ccache、Preset 与依赖锁，并列出当前 Scope 声明的产品与产物。

### 3. 构建并跑单元测试

```bash
# Windows
build.cmd dev

# Linux / macOS
./build.cmd dev
```

只改后台服务或网关时，用窄 Scope 显著缩短内环：

```bash
./build.cmd dev --scope backend-local
./build.cmd dev --scope gateway-dev
```

### 4. 提交前验证

```bash
# Windows
build.cmd verify

# Linux / macOS
./build.cmd verify
```

`verify` 是 `dev` 的超集：额外做依赖严格校验（submodule 必须停在 `dependence/dependencies.lock.json` 锁定的提交）与 contract / integration / boundary 分层测试。

### 5. 运行

```bash
./build/bin/HuayanDesigner
./build/bin/HuayanRuntime --project examples/runtime-minimal/minimal-demo.hy
```

> `HuayanRuntime --project <project-file.hy>` 是当前代码存在的**开发/兼容入口**，用于实现验证与迁移，不代表生产 Runtime 获准直接装载 ProjectDocument。目标生产链固定为 `Release Baseline → RuntimeSnapshot → RuntimePackage → Admission / Activation`，生产 Runtime 只装载已接纳的 RuntimePackage。

完整路径与故障处理见[开发者快速开始](docs/zh-CN/07-开发指南/开发者快速开始.md)、[统一构建使用指南](docs/zh-CN/07-开发指南/统一构建使用指南.md)与[故障诊断指南](docs/zh-CN/09-部署运维/故障诊断指南.md)。

## 构建矩阵

唯一公开构建入口是根 `build.cmd`，同一个文件同时支持 Windows Batch 与 POSIX Shell，统一转交 `CMake Script Mode → CMakePresets → CMake/CTest/CPack`。

```bash
build.cmd <doctor|dev|verify|release|clean|help> [options]

  --scope     backend-local | designer | runtime-minimal | desktop-core | gateway-dev | full-platform
  --config    Debug | Release
  --platform  win-msvc | win-mingw | linux-gcc
  --preset    直接指定 CMakePresets 名称
  --qt-prefix Qt 6.8.3 Kit 前缀目录
  --jobs N    并行编译任务数
```

| Scope | 构建内容 | Qt 依赖 | 典型用途 |
|---|---|---|---|
| `backend-local` | 标准 C++ 后台服务骨架 | 禁止 | 服务与领域开发 |
| `gateway-dev` | 标准 C++ 协议网关 | 禁止 | 协议适配开发 |
| `designer` | Designer 工程 IDE | 必需 | 建模与组态开发 |
| `runtime-minimal` | 仅 Runtime 产品 | 必需 | 现场运行与 Runtime 开发 |
| `desktop-core` | Designer + Runtime | 必需 | 桌面产品联调 |
| `full-platform` | Designer + Runtime + 服务 + 网关 | 混合 | 全平台构建与发布 |

`CMakePresets.json`（schema v3）的 configure/build/test preset 是公开的，可直接用于 IDE 集成与问题定位；裸 `cmake -B ...` 仅保留为受控兼容与底层诊断手段，不应作为新的开发或发布入口。

| 动作 | 语义 |
|---|---|
| `doctor` | 环境与工具链体检（Qt SDK / Qt Kit / 编译器 / CMake / Ninja / 依赖锁） |
| `dev` | configure + build + 单元测试 |
| `verify` | `dev` + 边界/契约/集成测试 + install + install-smoke |
| `release` | `verify` + package + 干净目录 smoke + manifest/SBOM/license/SHA-256 |
| `clean` | 清理构建与安装目录 |

## 仓库结构

| 路径 | 作用 |
|---|---|
| `apps/` | 用户应用与 UI 适配层：`designer/`、`runtime/`、`common/` |
| `services/` | `hy-*` 服务进程入口、启动配置、API 暴露与生命周期装配 |
| `src/` | 可复用平台源码：domain、application、runtime、gateways、storage、messaging、model、platform、uibridge 等 |
| `schemas/` | 跨模块、跨服务、跨进程共享的机器可读契约 |
| `dependence/` | 受控第三方源码与离线制品（libmodbus、open62541、paho.mqtt.c、rapidjson、spdlog） |
| `deploy/` | 部署与工程交付资产：`charts/`、`compose/`、`k3s/`、`k8s/`、`package/` |
| `docs/` | 受控生命周期文档与多语言入口（`zh-CN` 为 canonical，另有 `en-US`、`de-DE`、`ru-RU`） |
| `examples/` | 示例工程、行业方案与最小运行样例 |
| `tests/` | 单元、契约、集成、网关、IEC 61499、端到端、基准与 smoke 测试 |
| `tools/` | 仓库治理、文档门禁、CI 与工程工具 |
| `assets/` | 共享资源与设计资产 |

## 示例与行业场景

| 示例 | 说明 |
|---|---|
| [`examples/runtime-minimal/minimal-demo.hy`](examples/runtime-minimal/minimal-demo.hy) | 最小可运行工程，配合 `HuayanRuntime --project` |
| [`examples/v0.2/`](examples/v0.2/) | 告警规则、趋势配置、MQTT 数据源等能力演示工程 |
| [`examples/projects/industry/`](examples/projects/industry/) | 石油、化工、电力、钢铁、水泥、有色、煤矿、制药、食品饮料、离散制造、水务、交通运输等行业场景样例 |
| [`examples/projects/`](examples/projects/) | 可复制交付工程与实验性样例 |

## 文档

| 入口 | 内容 |
|---|---|
| [文档中心](docs/README.md) | 全部文档入口与事实源规则 |
| [中文正式文档体系](docs/zh-CN/README.md) | canonical 人类可读事实源（按角色阅读路径索引） |
| [产品定义](docs/zh-CN/02-产品定义/README.md) | 产品定位、能力地图、边界与非目标 |
| [需求规格](docs/zh-CN/03-需求规格/README.md) | 正式需求 |
| [系统架构](docs/zh-CN/04-系统架构/README.md) | 总体设计（HY-OD-002）、模型体系、ADR |
| [软件设计](docs/zh-CN/05-软件设计/README.md) | 分层与模块设计 |
| [开发指南](docs/zh-CN/07-开发指南/README.md) | 快速开始、统一构建、边界速查 |
| [部署运维](docs/zh-CN/09-部署运维/README.md) | 安装、离线部署、配置、升级回滚、故障诊断 |
| [测试验收](docs/zh-CN/10-测试验收/README.md) | 测试策略与验收口径 |
| [用户文档](docs/zh-CN/12-用户文档/README.md) | Designer 用户指南、Runtime 操作指南 |
| [English documentation](docs/en-US/README.md) | English documentation entry |

## 部署与交付

`deploy/` 提供容器与集群交付资产（Docker Compose、Kubernetes、K3s、Helm charts）以及发布打包脚本；发布动作由统一入口的 `release` 负责，产出包含 manifest、SBOM、license 与 SHA-256 校验信息。详见[部署目录说明](deploy/README.md)与[部署运维总览](docs/zh-CN/09-部署运维/部署运维总览.md)。

## 项目状态与事实源

- 项目处于**活跃开发中**：接口、模型与工程格式仍可能演进；发布内容以 [CHANGELOG](CHANGELOG.md) 与 Release 说明为准。
- 中文正式文档体系是当前唯一的 canonical 人类可读事实源；只有 `lifecycle_code: effective` 且 `source_role: canonical` 的文档具有正式效力。
- **字段级事实优先级**：`schemas/`、代码、CMake 配置与测试 > 文档描述。文档不得反向定义产品语义。
- 动态任务、进度、交接与验证证据进入 GitHub Issue / Pull Request，不写入文档正文。

完整语义见[产品定义](docs/zh-CN/02-产品定义/Huayan产品定义.md)与[产品边界与非目标](docs/zh-CN/02-产品定义/产品边界与非目标.md)。

## 参与贡献

1. **先建任务**：任何改动都对应一个 GitHub Issue（原子任务）+ 独立分支 + 独立 PR。
2. **守边界**：遵守[架构边界](#架构一览)与 [`.github/PULL_REQUEST_TEMPLATE.md`](.github/PULL_REQUEST_TEMPLATE.md) 要求，禁止绕过 `scripts`/门禁直接改基线。
3. **本地自检**：提交前至少跑通 `build.cmd verify`（或 `./build.cmd verify`）；本地结果只证明当前宿主环境。
4. **按改动范围补验证**：契约测试、集成测试、QML 启动检查、安装树 smoke、文档门禁可能由任务、组件 README、CMake 或 CI 额外要求。
5. **评审与合并**：变更由 `.github/CODEOWNERS` 指定的责任人评审；CI（构建测试、文档质量、结构边界、文本编码、发布）必须通过。

### AI Agent 参与

AI 工具可以参与研发，但**必须从根 [AGENTS.md](AGENTS.md) 进入**，并遵守 `.agents/` 规则、架构边界、验证要求与文档主体语言要求。`AGENTS.md` 是仓库唯一的 AI Agent 根入口，不存在第二入口。

## 安全

安全漏洞请勿以公开 Issue 形式披露，处理流程见 [SECURITY.md](SECURITY.md)。Runtime 的工程/资源加载、Designer 生成工程文件、协议网关解析路径等均属安全敏感区域。

## 许可证与第三方

- Huayan 以 [Apache License 2.0](LICENSE) 发布。
- 第三方组件及其许可证清单见 [THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md)；仓库内受控依赖位于 `dependence/`。
