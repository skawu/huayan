---
doc_id: TD02-WBS04-QT-STANDARD-CPP-BOUNDARY
title: TD-02 WBS-04 Qt 与纯 C++ 技术边界
locale: zh-CN
document_type: design-deliverable
source_role: canonical
normative_level: normative
generation_mode: manual
lifecycle_code: in-review
lifecycle: 评审中
implementation_scope: version-bound
document_revision: "0.1"
product_baseline: V0.0.0.0
product_stage: V0.0
owner: architecture-owner
author: 架构负责人
reviewers:
  - project-owner
approver:
approved_on:
effective_on:
last_reviewed: 2026-08-15
review_due: 2027-02-15
classification: internal
retention_class: product-lifecycle
source_doc_id: TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES
supersedes: []
trace_links: ["#1313", "#1339", "#2163", "TD02-WBS01-MODULE-COMPILATION-UNITS", "TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES", "TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES"]
generated_from: TD02-WBS01-MODULE-COMPILATION-UNITS 1.1
---

# TD-02 WBS-04 Qt 与纯 C++ 技术边界

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD02-WBS04-QT-STANDARD-CPP-BOUNDARY | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-15 |
<!-- DOC-CONTROL:END -->

## 目的

在 TD-02 WBS-01（模块与编译单元基线，revision 1.1）、WBS-02（模块职责与依赖方向基线，revision 1.0）与 WBS-03（实现层类型职责规范，revision 1.0）之上，冻结 Huayan 的 **Qt 与纯 C++ 技术边界**：

1. 定义 `QT_APPLICATION / QT_ADAPTER / STANDARD_CPP` 三类正式 target 分类及唯一依赖方向；
2. 对 WBS-01 已冻结的 17 个逻辑模块逐项给出技术边界分类（STANDARD_CPP = 13，Qt 应用/UI = 4）；
3. 冻结 STANDARD_CPP 硬规则、Qt Application 与 Qt Adapter 职责边界、Qt 依赖泄漏判定规则；
4. 建立 Legacy Exception Policy 与 **Current Existing Gap Ledger**，把现有 Qt 越界严格登记为 TRANSITIONAL DEBT，而非目标态许可；
5. 明确「目标边界（Target Boundary）」与「既存过渡债务（Existing Transitional Debt）」的严格分离表达。

本 WBS 只把 Parent #1339 已批准的架构设计落成正式文档，**不重新设计 Qt/C++ 架构，不重新拆分 WBS，不新增 / 删除 / 重命名任何逻辑模块，不修改任何源码 / CMake / 机器规则 / ADR / HY-OD-002**。

## 适用范围

本文档适用于 Huayan V0.0 主线全部 C++ / Qt 编译单元的技术边界判定，是以下事项的正式设计事实源：

- 判定一个 target 属于 `QT_APPLICATION`、`QT_ADAPTER` 还是 `STANDARD_CPP`；
- 判定某个模块 / 目录是否允许出现 Qt 依赖，以及以何种形态出现；
- 判定既存 Qt 越界属于哪一类过渡债务，及其退出条件；
- 为后续拆分与迁移 Atomic Task（TD-19 及其子任务）提供边界基线。

本文档 **不** 承担以下职责（分别由对应事实源所有）：

- 模块划分与编译单元映射：TD02-WBS01；
- 模块职责与依赖方向：TD02-WBS02；
- 实现层类型（Engine / Service / Manager / Repository / Adapter / Controller）职责：TD02-WBS03；
- 源码目录与进程边界、服务成熟度：ADR-HY-006 / ADR-HY-007；
- Qt 工具链与构建方法：`docs/zh-CN/05-软件设计/构建系统设计.md`（revision 1.2）；
- 具体 API / ABI 的重新设计：属于各下游迁移 Atomic Task，本 WBS 不决定具体新 API。

## 目标读者

- 架构负责人与项目负责人：审查并冻结 Qt/C++ 边界基线；
- 后续执行拆分 / 去 Qt 迁移的实现 Agent 与开发者：作为边界与债务退出条件的正式依据；
- 边界机械验证维护者：理解 `boundaries.json`、`validate_boundaries.py`、`HuayanQtPolicy.cmake`、`HuayanStandardCpp.cmake` 与本文档之间的对应关系；
- Coordinator / 独立复核者：核对 Mechanical Gate 与既存债务登记。

## 约束与限制

### C-1 工具链与依赖的严格区分

Huayan 使用**同一个宿主机 Qt Kit**，由该 Kit 推导出统一的 compiler / ABI / CMake / Ninja 工具链。但必须冻结如下一级规则：

> **Qt toolchain ≠ Qt library dependency。**

后台组件使用「Qt Kit 附带的编译器」进行编译，**不等于**该组件「依赖 Qt 库」。技术边界只按「是否依赖 Qt 库 / Qt 类型 / Qt 生成物」判定，不按「用哪个编译器编译」判定。

### C-2 三类正式 target 分类

所有 C++ / Qt target 必须且只能落入以下三类之一：

1. **QT_APPLICATION** —— Qt 应用 / UI 层，允许直接使用 Qt 库；
2. **QT_ADAPTER** —— 显式 Qt 适配层，允许在受限职责内使用 Qt，负责 Qt ↔ 纯 C++ 的转换与胶合；
3. **STANDARD_CPP** —— 纯 C++ 核心，禁止任何形态的 Qt 依赖。

### C-3 唯一依赖方向

依赖方向唯一且不可逆：

```text
Designer / Runtime (QT_APPLICATION)
            │
            ▼
Explicit Qt Adapter (QT_ADAPTER)
            │
            ▼
Standard C++ Core (STANDARD_CPP)
```

严格禁止反向依赖：

```text
Standard C++ Core  ─X→  Qt Adapter
Standard C++ Core  ─X→  Qt Application
Qt Adapter         ─X→  Qt Application
```

即：STANDARD_CPP 不得依赖任何 QT_ADAPTER / QT_APPLICATION 的 target 或 header；QT_ADAPTER 不得依赖 QT_APPLICATION。

### C-4 冻结基线不可变

本文档不得改变以下已生效事实；一旦发现落地设计需要改变其中任何一项，立即停止并回写 #2163 与 #1339，不得自行裁决：

- HY-OD-002 V2.1；
- ADR-HY-006 / ADR-HY-007 / ADR-HY-013 / ADR-HY-014；
- WBS-01 已冻结的 17 逻辑模块基线；
- Designer / Runtime 的上位职责；
- ProjectDocument 事实所有权；
- Qt target category 定义；
- 「不存在永久 Qt 核心 exception」这一结论。

### C-5 STANDARD_CPP 硬规则

被判定为 STANDARD_CPP 的 target，必须同时满足以下全部条件：

1. 任何 source / header 不得 `#include` 任何 Qt header；
2. PUBLIC / PRIVATE / INTERFACE 链接闭包（link closure）不得出现 `Qt6::*` 或 `Qt5::*`；
3. 不得启用 `AUTOMOC` / `AUTOUIC` / `AUTORCC`；
4. 不得依赖 Qt 生成代码（moc / uic / rcc 产物）；
5. 不得依赖 Qt include path 形成隐式 ABI；
6. 不得依赖 Qt compile definitions（如 `QT_*_LIB` 等）；
7. public API / ABI 不得出现任何 Qt 类型。

其中「public API / ABI 不得出现 Qt 类型」举例（**示例而非穷举**）——核心公开契约中禁止出现如下类型：

- `QObject`
- `QString`
- `QByteArray`
- `QVariant`
- `QJsonObject`
- `QJsonArray`
- `QDateTime`
- `QUrl`
- `QFile`
- `QDir`

核心应改用 std C++20、项目自有的 value / domain 类型，以及稳定的 ports / contracts。按实际适用可选用（**示例，不在本 WBS 决定具体 API**）：`std::string`、`std::string_view`、`std::vector`、`std::span`、`std::chrono`、`std::filesystem` 等。

### C-6 Qt 依赖泄漏判定规则

Qt 依赖判定**不只看 CMake 的直接 link**。以下任意一项出现，即构成 Qt 边界：

- Qt header；
- Qt public type；
- `QObject` 继承；
- signal / slot；
- Qt metatype；
- QML registration；
- `AUTOMOC` / `AUTOUIC` / `AUTORCC`；
- Qt 生成代码；
- Qt compile definition；
- Qt include path；
- direct Qt link；
- transitive Qt link；
- 最终动态 Qt dependency（运行时动态库闭包）。

尤其：一个 target 没有直接写 `target_link_libraries(<t> Qt6::...)`，**并不代表它是纯 C++**——必须检查其完整 dependency closure（含传递依赖）。

## 相关文档与追踪

### 一、Target 分类正式定义

#### 1. QT_APPLICATION

Qt 应用 / UI 层。允许直接使用：Qt Core、Qt GUI、Qt Quick、QML、event loop、model/view、平台 UI 集成。

典型目标：`HuayanDesigner`、`HuayanRuntime`、`HuayanI18n`、原型 UI（prototype UI）。

#### 2. QT_ADAPTER

显式 Qt 适配层。**允许**承担：

- QObject / QML 胶合；
- Qt event loop 胶合；
- signal/slot → command/event port 的转换；
- Qt model/view → application projection 的转换；
- `QString` / `QVariant` / `QJson*` ↔ std / domain 类型的转换；
- QQuick 对象 / 对象树操作。

**不允许**承担：

- 成为 ProjectDocument 事实源；
- 成为模型语义事实源；
- 拥有 Runtime 执行事实；
- 拥有 History；
- 拥有 Audit；
- 承担核心业务规则；
- 承担核心状态机；
- 让任何 STANDARD_CPP target 依赖 adapter 的 target / header（依赖方向不可逆）。

#### 3. STANDARD_CPP

纯 C++ 核心，遵循约束 C-5 全部硬规则；只依赖 std C++20 与项目自有类型 / 契约，不得以任何形态依赖 Qt。

### 二、17 个逻辑模块技术边界分类

下表对 WBS-01 已冻结的 17 个逻辑模块逐项分类。**本表不新增、不删除、不重命名任何模块**，只标注技术边界。

| # | 模块 ID | 技术边界分类 | 说明 |
|---|---|---|---|
| 1 | M-CORE-FOUND | STANDARD_CPP | 核心基础设施，纯 C++ |
| 2 | M-CORE-DOMAIN | STANDARD_CPP | 核心领域，纯 C++ |
| 3 | M-MODEL | STANDARD_CPP | 模型语义事实源，目标态必须纯 C++ |
| 4 | M-ENG-RELEASE | STANDARD_CPP | 工程聚合与发布，纯 C++ |
| 5 | M-RUNTIME-EXEC | STANDARD_CPP | 运行时执行核心，纯 C++ |
| 6 | M-ASSET-META | STANDARD_CPP | 资产与元数据核心，纯 C++ |
| 7 | M-PLATFORM-COMMON | STANDARD_CPP | 平台通用能力，纯 C++ |
| 8 | M-PLATFORM-INFRA | STANDARD_CPP | 平台基础设施（含存储接口），目标态纯 C++ |
| 9 | M-ADAPTER | STANDARD_CPP | 协议核心、设备/网关适配核心为纯 C++（详见下条说明） |
| 10 | M-SDK | STANDARD_CPP | SDK 核心，纯 C++ |
| 11 | M-EXT-AI | STANDARD_CPP | AI 扩展核心，纯 C++ |
| 12 | M-HISTORY | STANDARD_CPP | 历史，纯 C++ |
| 13 | M-AUDIT | STANDARD_CPP | 审计，纯 C++ |
| 14 | M-UI-DESIGNER | QT 应用/UI | Designer UI，允许 Qt |
| 15 | M-UI-RUNTIME | QT 应用/UI | Runtime UI，允许 Qt |
| 16 | M-DESIGNER-SHELL | QT 应用/UI | Designer 外壳应用，允许 Qt |
| 17 | M-RUNTIME-SHELL | QT 应用/UI | Runtime 外壳应用，允许 Qt |

**M-ADAPTER 含义澄清**：协议核心、设备 / 网关适配核心属于 STANDARD_CPP。若确有 Qt 专属 adapter（Qt-specific adapter），只能存在于**显式 Qt Adapter 边界**（目标态目录形态例如 `src/adapters/qt/**`），不得因此把整个 M-ADAPTER 变成 Qt 模块。

**机械分类结果**：

- 模块分类 = 17 / 17；
- STANDARD_CPP = 13；
- Qt 应用/UI = 4；
- 永久核心 Qt exception = 0。

### 三、目标边界（Target Boundary）与既存过渡债务（Existing Transitional Debt）严格分离

本文档严格区分「目标态许可」与「当前登记的过渡违规」。**禁止**把当前的 legacy exception 表述为目标态许可。示例（正确表达）：

- 错误表达：「`src/iec61499` 允许 Qt」。
- 正确表达：
  - Current：`src/iec61499` 是登记的 legacy exception（TRANSITIONAL DEBT）；
  - Target：M-MODEL / IEC61499 core 必须 STANDARD_CPP，Qt 只允许在 explicit adapter。

同理 `src/storage/rustfs`、`src/common` 的当前 exception 都不得写成目标态许可。

### 四、Legacy Exception Policy

现有 Qt 越界只能定义为 **TRANSITIONAL DEBT**，不得表述为 supported architecture / permanent exception / accepted core Qt dependency。

每一个 legacy exception 必须登记：path、current target、owner、target layer、migration issue、forbidden dependency、exit condition。

对 legacy exception 的**新增 / 永久化 / 扩大范围**，必须经过 Owner Gate。任一 exception 完成迁移后，必须从机器规则中删除对应登记。

### 五、Current Existing Gap Ledger（既存过渡债务台账）

以下六类均以当前 `main` 的机器事实为依据登记；其中前四类是可执行 target，后两类是分类与传递债务说明。

#### Gap-1 HuayanShared / `src/common`

- Verdict：**TRANSITIONAL_VIOLATION + SPLIT_REQUIRED**
- current target：`HuayanShared`
- 当前机器事实：`HuayanShared` links `Qt6::Core` 与 `HuayanI18n`，且同一 Qt-bearing target 同时混装 ProjectDocument、project model、services、binding、metadata、audit、UI 相关契约。
- 核心问题：不是「`Qt6::Core` 本身非法」，而是同一 target 同时承载 M-UI-DESIGNER、M-ENG-RELEASE、M-MODEL、M-AUDIT 等不同责任。
- owner：architecture-owner
- target layer / 拆分目标：UI → M-UI-DESIGNER / explicit Qt adapter；Engineering aggregate → M-ENG-RELEASE；Model semantics → M-MODEL；Audit → M-AUDIT；其余 Core parts → STANDARD_CPP。
- forbidden dependency：目标态核心部分不得依赖 Qt；不得让 STANDARD_CPP 依赖本 target。
- migration issue / downstream：TD-19、#973、#1020、#1021、#1022、#1023、#1024、#1025、#975。
- exit condition：完成责任拆分后，各纯 C++ 核心部分不再 link Qt，`HuayanShared` 作为 Qt-bearing 混装 target 从机器规则登记中移除。
- 备注：本 Atomic Task **不拆源码**。

#### Gap-2 huayan_iec61499_model / `src/iec61499`

- Verdict：**TRANSITIONAL_VIOLATION**
- current target：`huayan_iec61499_model`
- 当前机器事实：links `Qt6::Core`、links `HuayanShared`；当前源码 include Qt 类型（如 `QObject`、`QJson*`、`QVariant` 等）。
- WBS-01 映射：M-MODEL，因此目标态必须纯 C++。
- owner：architecture-owner
- target layer / 目标分层：`src/domain/iec61499`、`src/application/iec61499`、`src/runtime/iec61499`；Qt wrapper → `src/adapters/qt/iec61499`。
- forbidden dependency：M-MODEL 核心不得依赖 Qt；public API / ABI 不得出现 Qt 类型。
- migration issue / downstream：#976、#977、#978、TD-19。
- exit condition：IEC61499 core 全部落入 STANDARD_CPP 分层且不 link Qt，Qt 仅存在于 explicit adapter；随后从机器规则删除该 exception。

#### Gap-3 huayan_rustfs_interface / `src/storage/rustfs`

- Verdict：**TRANSITIONAL_VIOLATION**
- current target：`huayan_rustfs_interface`
- 当前机器事实：links `Qt6::Core`，使用 `QFile`、`QDir`、`QByteArray`、`QStringList` 等 Qt 类型。
- WBS-01 映射：M-PLATFORM-INFRA，目标态 STANDARD_CPP。
- owner：architecture-owner
- target layer：STANDARD_CPP；Qt 类型不得成为 storage public contract。设计层可举例采用 `std::filesystem`、`std::string`、`std::vector` / `std::span`、项目自有 byte / value 类型（**示例，不在本 AT 决定具体新 API**）。
- forbidden dependency：storage public contract 不得出现 Qt 类型；不得 link Qt。
- migration issue / downstream：#959、TD-19。
- exit condition：storage 接口去 Qt 后不再 link Qt，从机器规则删除该 exception。

#### Gap-4 HuayanUiBridge / `src/uibridge`

- Verdict：**ALLOWED_QT_ADAPTER_WITH_TRANSITIONAL_COUPLING**
- current target：`HuayanUiBridge`
- 当前机器事实：links `Qt6::Core`、`Qt6::Gui`、`Qt6::Quick`、`Qt6::QuickControls2`——这些 Qt 依赖本身**合法**（属于 QT_ADAPTER 允许范围）。
- 当前问题：依赖 `HuayanShared`，形成过渡耦合（transitional coupling）。
- owner：architecture-owner
- target layer：QT_ADAPTER；核心 Action / Flow rule 应归 application / runtime，Qt object / QML 树操作留在 explicit Qt adapter。
- forbidden dependency：不得成为核心业务规则 / 状态机的事实源；需解除对 `HuayanShared` 的耦合。
- migration issue / downstream：#975、TD-19。
- exit condition：解除 `HuayanShared` 耦合、核心规则外移后，`HuayanUiBridge` 作为纯粹 QT_ADAPTER 稳定存在（保留合法 Qt 依赖，不再是 violation）。

#### Gap-5 HuayanI18n / Designer / Runtime

- Verdict：**ALLOWED_QT**
- 说明：`HuayanI18n`、`HuayanDesigner`、`HuayanRuntime` 属于 QT_APPLICATION，合法使用 Qt，**不登记为 violation**。
- 红线：禁止为了「所有 C++ 都纯 C++」而错误地要求 Designer / Runtime 去 Qt。

#### Gap-6 huayan_model_validator

- Verdict：**INHERITED_TRANSITION_DEBT**
- 说明：`huayan_model_validator` 因传递依赖 `huayan_iec61499_model` 而间接拥有 Qt 依赖。这是工具的**传递债务**，不是保留 M-MODEL Qt 依赖的理由。
- exit condition：M-MODEL 去 Qt 后，validator 的该传递依赖自然消除。

### 六、机器规则关系（必须准确表述）

#### 6.1 `tools/architecture/boundaries.json`

- `qt_legacy_exceptions` 登记：`src/common`、`src/iec61499`、`src/storage/rustfs`，数量 = **3**。
- `validate_boundaries.py` 会主动**跳过** `qt_legacy_exceptions`。
- 因此必须明确：

> **boundary validator PASS ≠ 三个 legacy exception 已合规。**

validator 通过只能证明：除已登记 exception 外，`qt_forbidden_roots` 未检测到**新的**违规。它不对三个已登记 exception 的内部 Qt 使用作合规背书。

#### 6.2 `cmake/HuayanStandardCpp.cmake`

- `HUAYAN_STDCPP_ROOT_EXCEPTIONS` 当前只列：`src/storage/rustfs`。
- 这与 `boundaries.json` 的 3 项 exception **不冲突**。原因：`src/common` 与 `src/iec61499` 根本不在 `HUAYAN_STDCPP_ROOTS` 之内，因此无需作为 root exception 再排除。
- 红线：**不得**为了「两份列表看起来一致」而修改任何 CMake 机器规则。

### 七、修订记录

见「## 修订记录」章节。

## 修订记录

| 修订版本 | 日期 | 变更摘要 | 责任人 | 状态 |
|---|---|---|---|---|
| 0.1 | 2026-08-15 | 首次落地 TD-02 WBS-04 Qt/C++ 技术边界：三类 target 分类与唯一依赖方向、17 模块逐项分类（STANDARD_CPP 13 / Qt 应用UI 4）、STANDARD_CPP 硬规则、Qt Adapter 与泄漏判定规则、Legacy Exception Policy 与 Current Existing Gap Ledger、机器规则关系澄清。仅编码 #1339 已批准设计，无源码/CMake/机器规则改动。 | 架构负责人 | 评审中 |
