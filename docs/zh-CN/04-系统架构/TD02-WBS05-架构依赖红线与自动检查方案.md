---
doc_id: TD02-WBS05-ARCHITECTURE-BOUNDARY-GATES
title: TD-02 WBS-05 架构依赖红线与自动检查方案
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
source_doc_id: TD02-WBS04-QT-STANDARD-CPP-BOUNDARY
supersedes: []
trace_links: ["#1340", "#2165", "ADR-HY-006", "ADR-HY-007", "ADR-HY-013", "ADR-HY-014", "TD02-WBS01-MODULE-COMPILATION-UNITS", "TD02-WBS02-MODULE-RESPONSIBILITY-DEPENDENCIES", "TD02-WBS03-IMPLEMENTATION-TYPE-RESPONSIBILITIES", "TD02-WBS04-QT-STANDARD-CPP-BOUNDARY"]
generated_from: TD02-WBS04-QT-STANDARD-CPP-BOUNDARY
---

# TD-02 WBS-05 架构依赖红线与自动检查方案

<!-- DOC-CONTROL:BEGIN -->
| 文档编号 | 修订版本 | 文档状态 | 适用基线 |
|---|---|---|---|
| TD02-WBS05-ARCHITECTURE-BOUNDARY-GATES | 0.1 | 评审中 | V0.0.0.0 |

| 内容责任人 | 批准人 | 生效日期 | 最近复审 |
|---|---|---|---|
| 架构负责人 |  | — | 2026-08-15 |
<!-- DOC-CONTROL:END -->

## 目的

把已冻结的 TD-02 WBS-05 设计落成正式文档：以机器事实（`tools/architecture/boundaries.json`、`validate_service_layout.py` 等）为唯一 enforcement snapshot，定义 12 条架构依赖红线（redlines）、三层门禁（local / PR / main）、依赖债 ratchet 与触发/阻断流程。

本文档**只表达方案与机器事实只读映射**，不实现、不修改任何 checker / CMake / workflow / 源码。所有 `frozen architecture mutation = 0`；任何需要改动冻结 Matrix、模块清单、部署单元、Qt category、新增 permanent exception 或改动 checker/CMake/workflow/source 的情况均属 Stop condition，本 AT 不处理。

上位 Authority：`#1340` comment 5301599893（冻结设计）。直接派生源：WBS-04（连续 lineage：WBS05←WBS04←WBS03←WBS02←WBS01）。

## 适用范围

- 适用对象：Huayan 模型驱动工业应用平台的架构依赖门禁方案、机器事实执行快照与 CI 触发策略。
- 适用层级：源码/进程边界（ADR-HY-006）、部署单元（ADR-HY-007）、架构内核与能力引擎边界（ADR-HY-013/014）、Qt 与标准 C++ 边界（WBS-04）。
- 适用阶段：本地 configure / verify，以及 PR / main 的 architecture-baseline 门禁。

## 目标读者

- 架构负责人、项目 Owner、CI/构建维护者、能力引擎与服务实现开发者、AI Agent（docs.formal route）。
- 阅读前置：WBS-01/02/03/04、ADR-HY-006/007/013/014、构建系统设计（HY-SWD-BUILD-001）。

## 约束与限制

- 本 AT 仅落地正式文档，不实现/修改任何 checker / CMake / workflow / source；执行器落地归 TD-19。
- 12 条红线中 AR-01/02/03/04/11 与 AR-06 部分当前为 GAP / PARTIAL，须如实记录，不得夸大覆盖。
- 不得新增 permanent architecture exception；不得把 existing debt 永久白名单化。
- `frozen architecture mutation = 0`：WBS-02 Matrix、17 模块、13 部署单元、WBS-04 Qt categories 均不可变更。

## 相关文档与追踪

- 上位 Authority：GitHub Issue #1340（comment 5301599893，冻结设计）。
- 本 Issue：#2165。
- 直接派生源：WBS-04（`TD02-WBS04-QT-STANDARD-CPP-BOUNDARY`）。
- 关联 WBS：WBS-01（模块与编译单元）、WBS-02（模块职责与依赖方向）、WBS-03（实现层类型职责）。
- 关联 ADR：ADR-HY-006（源码目录与进程边界）、ADR-HY-007（服务能力与成熟度目录）、ADR-HY-013（架构内核定义与边界）、ADR-HY-014（能力引擎体系与准入标准）。
- 关联构建：HY-SWD-BUILD-001（构建系统设计，`verify` 流水线含 `boundary` 阶段）。
- 执行器落地：TD-19（不在本 AT 范围）。

## 修订记录

| 修订版本 | 日期 | 说明 |
|---|---|---|
| 0.1 | 2026-08-15 | 初版：12 红线、三层门禁、coverage matrix、机器事实只读验证、debt ratchet、触发/阻断流；冻结设计落地，未实现执行器。 |
| 0.2 | 2026-08-15 | 整改 Coordinator Review R1~R7：R1 17 模块改为 WBS-01/WBS-02 正式 M-* ID；R2 deployment units Authority 改为 ADR-HY-007；R3 reverse_dependency_rules 方向与主体按 boundaries.json 修正；R4 fallback_directory_names 归位到 validate_boundaries.py 常量（非 JSON 字段）；R5 AR-06/Read-only 表修正 root configure-time 集成已存在、GAP 为覆盖不足；R6 test_validate_service_layout.py 实际存在；R7 AR-01 恢复 First-party Product Target Trace Completeness 正式语义。机器事实零改动。 |
| 0.3 | 2026-08-15 | 整改 Coordinator Review R8~R9：R8 删除 Read-only Verification 表中 `fallback_directory_names={common,shared,contracts}` 对 `boundaries.json` 的错误归属，拆为 `validate_boundaries.py:30` 常量证据；R9 将 `source_directory_governance` 机器读数由 12 条修正为 10 条（实际路径：src/common、src/contracts、src/iec61499、src/storage/rustfs、src/platform/common、src/model/project-model、src/messaging、src/tags、src/binding、src/uibridge）。机器事实零改动。 |

## 冻结事实（机器事实只读提取，不得修改）

以下数值来自仓库已生效机器事实，本 AT 仅读取引用，未改写：

- **WBS-02 Logical Dependency Matrix（Authority）**：17×17，SELF=17，ALLOW=28，ALLOW_CONTRACT_ONLY=56，FORBID=188，allowed edges=84，cycles=0。
- **17 逻辑模块（WBS-01/WBS-02 正式 Module ID，M-* 格式）**：`M-CORE-FOUND`、`M-CORE-DOMAIN`、`M-MODEL`、`M-ENG-RELEASE`、`M-RUNTIME-EXEC`、`M-ASSET-META`、`M-PLATFORM-COMMON`、`M-PLATFORM-INFRA`、`M-ADAPTER`、`M-UI-DESIGNER`、`M-UI-RUNTIME`、`M-DESIGNER-SHELL`、`M-RUNTIME-SHELL`、`M-SDK`、`M-EXT-AI`、`M-HISTORY`、`M-AUDIT`（以 WBS-01 Target Module Catalog / WBS-02 17-module Inheritance Gate 为准，非目录名）。
- **WBS-04 Qt target categories = 3**：`STANDARD_CPP`、`QT_ADAPTER`、`QT_APPLICATION`。
- **ADR-HY-007 deployment units = 13**（Authority 为 ADR-HY-007，非 WBS-01；WBS-01 是模块/编译单元基线）：`hy-service-engineering-project`、`hy-service-engineering-asset`、`hy-service-engineering-package`、`hy-service-engineering-deployment`、`hy-service-engineering-release`、`hy-service-governance-version`、`hy-service-runtime-engine`、`hy-service-runtime-binding`、`hy-service-runtime-monitor`、`hy-service-adapter-modbus`、`hy-service-adapter-mqtt`、`hy-service-adapter-opcua`、`hy-service-storage-history`。
- **`tools/architecture/boundaries.json`**：`reverse_dependency_rules`（**机器事实原文**：`from=src` 禁止引用 `apps`/`services`，即 `src → apps/services` 反向阻断；`from=services` 禁止引用 `apps`，即 `services → apps` 反向阻断；无 `apps → services` 条目）、`source_directory_governance`（**10 条** transition 目录：`src/common`、`src/contracts`、`src/iec61499`、`src/storage/rustfs`、`src/platform/common`、`src/model/project-model`、`src/messaging`、`src/tags`、`src/binding`、`src/uibridge`，每条含 path/owner/status/target_layers/allowed_dependencies/forbidden_dependencies/migration_issues/exit_condition）、`qt_legacy_exceptions`（3 个）、`qt_forbidden_roots`、`cxx_standard = 20`。
- **`tools/architecture/validate_boundaries.py` 常量**（非 boundaries.json 字段）：`FALLBACK_DIRECTORY_NAMES = {"common", "shared", "contracts"}`（行 30；用于 `source_directory_governance` 校验：未登记的兜底目录名报错）。
- **`validate_service_layout.py`**：13 个目标部署单元执行快照（`TARGET_SERVICE_UNITS`），与 ADR-HY-007 严格一致。
- **`validate_boundaries.py`**：C++20 基线、`qt_forbidden_roots` 头文件/链接扫描、`reverse_dependency_rules` 文本扫描、`source_directory_governance` 治理校验。

## 12 条架构依赖红线（Redlines）

每条标注当前机器覆盖状态（GAP / PARTIAL / COVERED），来源于 Issues 强制 Current Coverage Matrix。

### AR-01 First-party Product Target Trace Completeness

每个 first-party PRODUCT target 唯一映射一个 Primary Logical Module；不允许未归属、重复 Primary、隐式新增 target。

- 当前 `huayan_declare_target()` 只有定义、无实际仓库调用，记录为 **ENFORCEMENT_GAP**。

### AR-02 Logical Dependency Matrix Enforcement

WBS-02 17×17 Matrix 是唯一 Authority：

- SELF = 17
- ALLOW = 28
- ALLOW_CONTRACT_ONLY = 56
- FORBID = 188
- allowed edges = 84
- cycles = 0

实际 PRODUCT→PRODUCT target edge 映射后：FORBID → hard fail；ALLOW → allow；ALLOW_CONTRACT_ONLY → 仅稳定契约/port/interface target；SELF → 同模块内部。

当前目录文本型 reverse dependency scan 不等价于完整 target graph，记录 **GAP**。

### AR-03 Logical Dependency Cycle / Reverse Layer Gate

实际 target graph 投影的 logical-module graph 不得出现 Matrix 外新边或 SCC>1；下层 core 不得反向依赖 UI/App/service composition。

- 当前：**PARTIAL / GAP**（machine executor 未含完整 target graph SCC 检查）。

### AR-04 Qt Target Category Completeness

每个 first-party PRODUCT target exactly one：`STANDARD_CPP` / `QT_ADAPTER` / `QT_APPLICATION`（共 3 类）。

当前 `huayan_declare_target()` 未实际使用，记录 **GAP**。

### AR-05 STANDARD_CPP Qt-Free Closure

继承 WBS-04：source/header、direct/transitive link、AUTOMOC/AUTOUIC/AUTORCC、generated code、Qt include dirs、Qt compile definitions、public ABI 均不得泄漏 Qt。

当前：static validator = partial；CMake link closure = strongest current coverage；public ABI/include-dir/compile-definition/generated-code = partial gap → **PARTIAL**。

### AR-06 Qt Dependency Direction

唯一方向：`QT_APPLICATION → QT_ADAPTER → STANDARD_CPP`；反向全部禁止。

当前：`huayan_enforce_qt_boundary()` 已在仓库根 `CMakeLists.txt`（行 351）configure 阶段实际调用，`huayan_verify_scope_targets()` 亦已在根 `CMakeLists.txt`（行 350）调用；root configure-time integration **已存在**。当前 GAP 是**目标层覆盖不足**：target category declaration completeness（`huayan_declare_target()` 未实际使用）、module-edge enforcement、public ABI / include-dir / compile-definition / generated-code 的 Qt 泄漏扫描不足 → **PARTIAL / GAP**。

### AR-07 Source / Process Reverse Dependency

继承 ADR-HY-006，与 `boundaries.json` `reverse_dependency_rules` 机器事实一致：`src → apps/services` forbidden（from=src 禁止引用 apps/services）；`services → apps` forbidden（from=services 禁止引用 apps）；机器事实**无** `apps → services` 反向条目；composition/process shell 不得成为 core 反向 dependency。

当前 `reverse_dependency_rules` 仅为文本路径扫描 → **PARTIAL**。

### AR-08 Deployment-unit Set Gate

ADR-HY-007 13 个 deployment units exact：目录、同名 executable、serviceName、install entry 一致；未经 ADR 不得新增第 14 个。

当前 `validate_service_layout.py` + repository unit test = **COVERED**。

### AR-09 Scope/Product Target Truth

Scope 声明 product/target 必须真实存在；非本 Scope 已知 product target 不得被静默装入。

当前 `huayan_verify_scope_targets()` = **COVERED**。

### AR-10 Transitional Directory / Exception Governance

transition/legacy exception 必须具备：exact path、unique owner、migration issue、target layer、allowed/forbidden dependencies、exit condition。新增无 Owner `common/shared/contracts` fail。

当前 `source_directory_governance` validator = **COVERED**。

### AR-11 Existing Dependency Debt Ratchet

完整 target graph gate 首次启用时，如 current main 尚有 WBS-02 FORBID / contract-only concrete 违规，只允许精确登记：from_target、to_target、mapped module edge、owner、migration issue、exit condition、introduced_before_gate。

严格规则：wildcard forbidden；new edge cannot enter allowlist；removed edge cannot reappear；exception count may stay or decrease, never increase；exception does not alter Matrix verdict；cleanup removes exact debt record。不得把 existing debt 永久白名单化。

当前：ratchet 规则已定义，但 machine executor（debt ledger）尚未启用 → **GAP**。

### AR-12 Enforcement Coverage / No-Silent-Bypass

所有架构相关变更必须触发门禁，不得 0-test/path omission/checker omission 假绿。必须记录当前真实 gap：

- `.github/workflows/architecture-baseline.yml` 当前未监听 `sdk/**`，而 WBS-04 已规定 M-SDK=STANDARD_CPP，因此这是 **CI_TRIGGER_GAP**。
- Architecture Authority → enforcement snapshot 同步触发缺口：WBS-01/02/04 等 Authority 变化应触发 alignment validation（当前无自动同步触发）。

当前：**PARTIAL**（已记录 gap，未修复；修复属 Stop condition 范围外）。

## Current Coverage Matrix（机械列出，不得夸大）

| Redline | 当前覆盖 |
|---|---|
| AR-01 | GAP |
| AR-02 | GAP |
| AR-03 | PARTIAL / GAP |
| AR-04 | GAP |
| AR-05 | PARTIAL |
| AR-06 | PARTIAL / GAP |
| AR-07 | PARTIAL |
| AR-08 | COVERED |
| AR-09 | COVERED |
| AR-10 | COVERED |
| AR-11 | GAP |
| AR-12 | PARTIAL |

## 三层门禁

### Local

- configure：target graph hard fail（待 TD-19 machine executor 接入）。
- verify：boundary / static gate（`huayan_enforce_qt_boundary`、`validate_boundaries.py`、`validate_service_layout.py`）。
- failed validation exit != 0，不得进入 delivery evidence。

### PR / main

architecture gate target-state 至少监听：

- `CMakeLists.txt`
- `**/CMakeLists.txt`
- `**/*.cmake`
- `src/**`
- `apps/**`
- `services/**`
- `sdk/**`
- `tools/architecture/**`
- 与 architecture enforcement snapshot 有直接关系的 Authority 文档路径

必须说明：只有真实执行的 target-graph / configure gate 才能证明 AR-01/02/03/04/05/06/09；只跑 grep / static Python 不得宣称 full PASS。

### 触发 / 阻断流（Trigger / Block Flow）

- Local：configure 阶段 target graph 冲突即 hard fail；verify 阶段 boundary/static gate 失败 exit != 0。
- PR/main：architecture-baseline workflow 按上方 path filters 触发；任一阶段 `FATAL_ERROR` / 非 0 退出即阻断合并。
- 禁止 Python 与 CMake 各自实现一套独立 target graph 权威算法（唯一 Authority = CMake target properties + `LINK_LIBRARIES` closure）。

## Machine Tool Selection

正式方案约束：

- 不新增平行 architecture manifest。
- 优先扩展 `tools/architecture/boundaries.json` 作为 enforcement snapshot。
- snapshot 必须携带上位 source doc / revision trace。
- target graph 以 CMake target properties + 真实 `LINK_LIBRARIES` closure 为准。
- Python / static validator 只负责无需 configure 的 source/directory fast-fail。
- 禁止 Python 与 CMake 各自实现一套独立 target graph 权威算法。

目标 target metadata 至少表达：Product target identity、Primary Logical Module、Qt category、enforcement role（contract/implementation/shell/adapter 等检查角色；不得覆盖 WBS-03 Type Authority）。

实现 API 名称可由 TD-19 决定；本 WBS 不修改 `huayan_declare_target()`。

## Existing Dependency Debt Ratchet（明细规则）

- 仅在完整 target graph gate 首次启用时登记 current main 既有违规。
- 每条记录字段：from_target、to_target、mapped module edge、owner、migration issue、exit condition、introduced_before_gate。
- wildcard = forbidden；new edge cannot enter allowlist；removed edge cannot reappear。
- exception count may stay or decrease, never increase。
- exception does not alter Matrix verdict。
- cleanup removes exact debt record；不得把 existing debt 永久白名单化。
- 本 AT 仅定义规则，未启用 debt ledger（machine executor 待 TD-19）。

## Existing-machine Read-only Verification（证据，未修改机器事实）

以下复核于 `a3dc0945`（origin/main）执行，只读：

| 复核项 | 读数 | 证据位置 |
|---|---|---|
| `huayan_declare_target` 定义/调用 | 已定义（`cmake/HuayanQtPolicy.cmake:27`），仓库无实际调用 | grep `cmake/`：12 匹配，调用点缺失 → 与 AR-01/AR-04 GAP 一致 |
| `huayan_enforce_qt_boundary` root 调用 | 已定义（`cmake/HuayanQtPolicy.cmake:115`），且已在根 `CMakeLists.txt:351` configure 阶段实际调用（同文件 `huayan_verify_scope_targets()` 在 `CMakeLists.txt:350` 调用） | root configure-time integration 已存在；当前 GAP 为 target category declaration / module-edge / ABI-include-compile-def 覆盖不足 → 与 AR-06 PARTIAL/GAP 一致 |
| `huayan_verify_scope_targets` root 调用 | 已定义（`cmake/HuayanTargets.cmake:57`） | `cmake/scope-targets.cmake:52` 描述 → 与 AR-09 COVERED 一致 |
| `validate_service_layout` repository test | 文件 `tools/architecture/test_validate_service_layout.py` 存在，含 `ServiceLayoutValidationTests`（6 例）与 `RepositoryServiceLayoutTests.test_repository_layout_matches_adr_hy_007`（断言仓库布局与 ADR-HY-007 13 部署单元一致） | 与 AR-08 COVERED 一致 |
| architecture workflow path filters 是否含 `sdk/**` | 不含；当前仅 `CMakeLists.txt / **/*.cmake / apps/** / services/** / src/** / schemas/** / tools/architecture/**` | `.github/workflows/architecture-baseline.yml:5-27` → 与 AR-12 CI_TRIGGER_GAP 一致 |
| `boundaries.json` reverse dependency rules & transition governance | `reverse_dependency_rules`（文本路径扫描）、`source_directory_governance`（**10 条** transition 目录：src/common、src/contracts、src/iec61499、src/storage/rustfs、src/platform/common、src/model/project-model、src/messaging、src/tags、src/binding、src/uibridge，每条含 owner/status/target/allowed/forbidden/issues/exit_condition）、`qt_legacy_exceptions`（3） | `tools/architecture/boundaries.json` → 与 AR-07/AR-10 PARTIAL/COVERED 一致 |
| `validate_boundaries.py` 常量（非 boundaries.json 字段） | `FALLBACK_DIRECTORY_NAMES = {"common", "shared", "contracts"}`（行 30；用于 `source_directory_governance` 校验） | `tools/architecture/validate_boundaries.py:30` → 与 AR-10 COVERED 一致 |
| WBS-02 Matrix counts | 289 / SELF 17 / ALLOW 28 / CONTRACT_ONLY 56 / FORBID 188 / allowed 84 / cycles 0 | WBS-02 章节 → 与冻结事实一致 |
| WBS-04 Qt category counts | 3（`STANDARD_CPP` / `QT_ADAPTER` / `QT_APPLICATION`） | WBS-04 章节 → 与冻结事实一致 |

未修改任何机器事实来使读数符合预期；`frozen architecture mutation = 0`。

## Mechanical Acceptance 自核对

- redlines = 12/12 ✓
- target-state machine executor defined = 12/12（方案定义，执行器待 TD-19）✓
- current coverage classified = 12/12 ✓
- WBS-02 matrix preserved: 289 / ALLOW 28 / CONTRACT_ONLY 56 / FORBID 188 / allowed edges 84 / cycles 0 ✓
- target Qt categories = 3 ✓
- deployment units = 13 ✓
- new permanent architecture exception = 0 ✓
- transitional dependency wildcard = 0 ✓
- debt ratchet permits growth = false ✓
- known CI trigger gap `sdk/**` = recorded ✓
- frozen architecture mutation = 0 ✓

## 范围与停止条件

本 AT 仅创建本正式文档。以下任一情况 STOP（本 AT 不处理）：

- 改变 WBS-02 Matrix 任一 cell；
- 改变 17 模块 / 13 deployment units / WBS-04 Qt categories；
- 增加 permanent architecture exception；
- 把 current debt 改写为 target allow；
- 修改 checker / CMake / workflow / source；
- 发现上位 effective fact 与 #1340 candidate 直接冲突；
- 同范围 open PR 冲突。

经核对，本 AT 未触发任何 Stop condition；`frozen architecture mutation = 0`。

## 追踪关系

- Parent：#1340（冻结设计 Authority，comment 5301599893）
- 本 Issue：#2165
- 直接派生源：WBS-04
- 相关 ADR：ADR-HY-006 / ADR-HY-007 / ADR-HY-013 / ADR-HY-014
- 执行器落地：TD-19（不在本 AT 范围）
- Parent #1340 Final Gate 不由此文档关闭，仅做精简 handoff。
