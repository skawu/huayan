# 华颜软件

> Huayan — 开源、轻量、本地优先的模型驱动工业应用平台

[![License](https://img.shields.io/badge/license-Apache%202.0-blue)](LICENSE)

[English](README.md) | 简体中文

---

## 目录

- [什么是 Huayan](#什么是-huayan)
- [为什么选择 Huayan](#为什么选择-huayan)
- [设计原则](#设计原则)
- [架构](#架构)
- [ProjectDocument 模型](#projectdocument-模型)
- [快速开始](#快速开始)
- [示例](#示例)
- [当前验证状态](#当前验证状态)
- [当前版本不包含](#当前版本不包含)
- [路线图](#路线图)
- [文档](#文档)
- [许可证](#许可证)

---

## 什么是 Huayan

Huayan 是一个开源、轻量、本地优先的**模型驱动工业应用平台**。

它提供构建、运行和交付工业应用的基础能力——从设备监控和边缘可视化到工程验证和教学。

Huayan **不是**传统 SCADA/HMI 平台，不是 Web 后台，不是 Electron 应用。SCADA/HMI 只是 Huayan 内部的运行展示和交付形态之一，不是其顶层定义。

### 当前版本状态

Huayan 处于活跃开发阶段。当前版本适合作为开源模型驱动工业应用平台的基础框架和体验版本使用，不应直接用于未经验证的生产环境。

---

## 为什么选择 Huayan

- **模型驱动，而非 UI 优先** — 工程模型（ProjectDocument）是唯一事实源，而非可视化设计文件。
- **本地优先** — 无云依赖，Designer 和 Runtime 均在本地运行。
- **协议无关** — 数据源通过 ProtocolAdapter 接口连接，非硬编码驱动。
- **QML/C++ 原生** — Qt 6 / QML / C++ / CMake 栈提供原生性能和跨平台支持。
- **工业就绪的 schema** — Tags、绑定、动作、数据源和页面均在结构化 JSON 模型中定义。
- **包含 SCADA 用例** — Huayan 可用于 SCADA/HMI 可视化，但那是其中一种应用形态，不是平台定义。

---

## 设计原则

1. **模型驱动，而非 UI 优先** — 工程模型（ProjectDocument）是唯一事实源，UI 从模型导出而非相反。
2. **本地优先** — 无云依赖，Designer 和 Runtime 均在本地运行，完整功能离线可用。
3. **Runtime First** — Runtime 是产品价值的最终载体。Designer 是模型编辑器，而非主要交付载体。
4. **协议隔离** — 数据源通过 ProtocolAdapter 接口连接，QML 不直接连接设备。
5. **DataFlow + EventFlow** — Runtime 围绕两个正交流构建：数据流（tag → 绑定 → UI）和事件流（UI 动作 → 执行器）。
6. **工业组件模型** — UI 组件通过元数据驱动、类型系统注册和跨工程复用。

---

## 架构

```
┌──────────────────────────────────────────────────────────┐
│                     Designer                              │
│         创建和编辑 .hy 工程文件                             │
└──────────────────────┬───────────────────────────────────┘
                       │ .hy (ProjectDocument JSON)
                       ▼
┌──────────────────────────────────────────────────────────┐
│                     Runtime                                │
│                                                           │
│  ┌──────────────┐    ┌────────────────────────────────┐   │
│  │  Page Engine  │    │        数据源                    │   │
│  │  (QML 场景)   │    │  ┌──────────┐ ┌────────────┐  │   │
│  │               │    │  │ Modbus   │ │ Mock       │  │   │
│  │  绑定 ────────┼────┼──┤ Adapter  │ │ TagService │  │   │
│  │  动作 ────────┼────┼──┤          │ │            │  │   │
│  │               │    │  └──────────┘ └────────────┘  │   │
│  └───────────────┘    └──────────┬─────────────────────┘   │
│                                  │                          │
│  ┌───────────────────────────────▼──────────────────────┐   │
│  │              RuntimeDataBridge                        │   │
│  │        tag 值 + quality 路由到消费者                    │   │
│  └───────────────────────┬──────────────────────────────┘   │
│                          │                                  │
│  ┌───────────────────────▼──────────────────────────────┐   │
│  │              TagService                               │   │
│  │       存储和管理 tag 值 + quality                      │   │
│  └───────────────────────┬──────────────────────────────┘   │
│                          │                                  │
│  ┌───────────────────────▼──────────────────────────────┐   │
│  │              BindingEngine                            │   │
│  │       tag 值 → UI 属性同步                             │   │
│  └───────────────────────────────────────────────────────┘   │
│                                                           │
│  ┌──────────────────────────────────────────────────────┐   │
│  │              ActionExecutor                           │   │
│  │      执行 setValue / navigate / emitEvent              │   │
│  └───────────────────────────────────────────────────────┘   │
└──────────────────────────────────────────────────────────────┘
```

> 注：上图为 V0.1 本地最小闭环架构示意。长期目标架构以 `docs/01-product/business-architecture.md`、`docs/03-architecture/technical-architecture.md` 和 `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` 三份 canonical 架构文档为准。

### 数据流

```
Tag / Protocol Adapter → tagValueReceived
    → RuntimeDataBridge → TagService (tag + quality)
    → BindingEngine → UI 属性 (DataFlow)

UI 事件 (click / change) → ActionModel → ActionExecutor
    → writeTag / switchPage / 结构化日志 (EventFlow)
```

---

## ProjectDocument 模型

Huayan 工程使用 `.hy` 文件（JSON 格式）。ProjectDocument 是描述 tags、页面、绑定和动作的唯一事实源。

最小示例（当前 V0.1 schema）：

```json
{
  "schemaVersion": "1.0.0",
  "projectId": "minimal-demo",
  "name": "Runtime Minimal Demo",
  "tags": [
    { "name": "temperature", "dataType": "double", "value": 23.5 },
    { "name": "motor_status", "dataType": "string", "value": "停止" }
  ],
  "pages": [
    {
      "id": "page-main",
      "items": [
        {
          "id": "card-temp",
          "type": "IndustrialMetricCard",
          "properties": { "title": "温度", "value": "23.5" },
          "bindingModels": [
            { "id": "bind-temp", "sourceType": "tag",
              "sourceRef": "temperature", "targetProperty": "value" }
          ]
        }
      ]
    }
  ]
}
```

完整规范：`docs/03-architecture/project-document-model.md`

---

## 快速开始

### 体验者（预构建二进制）

```bash
# Linux（需要 Qt 6.8+）
./build/install/bin/SCADADesigner
./build/install/bin/SCADARuntime --project examples/projects/v1/huayan-v1-baseline.hy
```

> 说明：当前尚未分发预构建二进制，请按开发者路径从源码构建。

### 开发者

**前置条件：**
- CMake 3.22+
- Qt 6.8.3（Linux）或 Qt 6.8+（Windows）
- C/C++ 编译器（gcc / Clang / MSVC）
- libmodbus v3.1.12（作为 git submodule 管理）

**构建：**
```bash
git clone --recursive https://github.com/skawu/huayan.git
cd huayan
cmake -B build -DCMAKE_PREFIX_PATH=/opt/Qt/6.8.3/gcc_64 -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
```

**运行测试：**
```bash
ctest --test-dir build --output-on-failure
```

**运行 Runtime 加载演示工程：**
```bash
./build/bin/SCADARuntime --project examples/runtime-minimal/minimal-demo.hy
```

详细构建说明：`docs/developer/cmake-build-and-install.md`

---

## 示例

| 目录 | 说明 |
|------|------|
| `examples/projects/v1/` | V1 基线工程（完整功能演示） |
| `examples/runtime-minimal/` | 最小 Runtime 演示（V0.1 schema） |
| `examples/projects/industry/` | 行业场景模板（规划阶段） |

规划中的行业场景：煤矿、电力、能源、油气、安防、工厂、钢铁、化工、水务、交通。

---

## 当前验证状态

**本地验证是主要验证方式。** GitHub Actions 额度当前有限。

| 检查项 | 状态 | 方式 |
|--------|------|------|
| 构建（cmake --build） | ✅ 通过（Linux, Qt 6.8.3） | 本地 |
| CTest | ✅ 7/7 测试程序通过 | `ctest --output-on-failure` |
| 文本编码检查 | ✅ 通过 | `check_text_encoding.py` |
| CI（GitHub Actions） | ⚠️ 额度有限 | 仅关键 PR |
| 预构建二进制分发 | ❌ 尚未 | — |

当前 CTest 程序：
- **test_bindingengine** — 绑定注册/刷新/诊断/回退
- **test_statictagservice** — tag CRUD/类型校验/quality
- **test_runtimedatabridge** — tag 读写/快照/quality 同步
- **test_datasourcenode** — 序列化/错误处理
- **test_tagquality** — 枚举映射/信号/状态转移
- **test_actionexecutor** — writeTag/setProperty/switchPage
- **test_projectfilereader** — 文档读写/格式兼容

---

## 当前版本不包含

- **真实协议连接** — ModbusAdapter 代码已存在但未经真实设备测试。
- **事件总线** — EventFlow（emitEvent）当前输出结构化日志。
- **Designer 绑定/动作编辑 UI** — 当前直接在 .hy JSON 中编辑。
- **高保真工业 UI 组件** — 基础组件已存在，完整模板库在规划中。
- **Web/Electron/React 前端** — 原生 Qt/QML 为主，暂无 Web Runtime 计划。
- **生产级告警/趋势/历史服务** — AlarmState/TrendService 仅定义接口。
- **跨平台 CI/CD** — Linux 构建已验证，Windows/macOS 未纳入 CI。

---

## 路线图

- **V0.1.0.0**（当前）：Runtime First 最小闭环 — ProjectDocument → DataFlow → EventFlow → ProtocolAdapter → 诊断
- **V0.2.0.0**：Designer 绑定/动作 UI、告警服务、趋势服务
- **V0.3.0.0**：行业模板库、高级数据源
- **V1.0.0.0**：生产发布 — 部署、审计、角色管理

详细路线图：`docs/02-roadmap/v0.1-runtime-release-gate.md`

---

## 文档

| 读者 | 文档 |
|------|------|
| 全部 | `README.md`（本文件） |
| 体验者 | `docs/user/quick-start-from-package-v1.md` |
| 开发者 | `docs/developer/developer-quickstart.md` |
| 架构 | `docs/03-architecture/project-document-model.md` |
| 构建 | `docs/developer/cmake-build-and-install.md` |
| 测试 | `tests/README.md` |
| CI | `docs/04-development/ci-cost-and-trigger-strategy.md` |
| 架构（canonical） | `docs/01-product/business-architecture.md` |
| | `docs/03-architecture/technical-architecture.md` |
| | `docs/03-architecture/runtime-frontend-backend-mqtt-architecture.md` |
| 文档索引 | `docs/00-project/documentation-index.md` |
| 文档审计 | `docs/00-project/documentation-cleanup-audit.md` |
| AI 开发 | `AGENTS.md`, `docs/05-ai-project-os/` |

---

## 许可证

Huayan 以 [Apache License 2.0](LICENSE) 发布。

维护者/AI 工作流入口：`AGENTS.md`
