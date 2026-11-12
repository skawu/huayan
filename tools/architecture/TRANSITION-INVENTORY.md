# Huayan 新旧架构 Transition Inventory（证据盘点）

> 关联 issue：**#970**（ARCH-CONVERGENCE，P0 Parent）。本文件为**证据盘点（audit only）**，不含代码迁移，不修改 `tools/architecture/boundaries.json`。
> 数据来源：`tools/architecture/boundaries.json` 的 `source_directory_governance` + 仓库代码扫描（`*.h/*.cpp/*.cc/*.cxx` 中 Qt 类型命中：`QString|QObject|QSharedPointer|QVector<|QMap<|QList<|signals:|Q_SIGNALS|Qt::`）+ GitHub issue 状态 + CMake 消费者引用核查。生成/修订日期：2026-10-20。

## 1. 总览

- 受治理的过渡目录：**10 个**（含 `transition-specialized` ×2、`transition-qt-adapter` ×1）。
- 已 **CLOSED** 且与过渡收敛直接相关的 issue：**#973**（工程与元数据模型标准 C++ 化，覆盖 `src/model/project-model` 与 `src/common` 元数据模型）、**#962**（过渡目录目标归属裁决）、**#869**（13 个服务目录收敛）。
- 仍 **OPEN** 的 migration issue（过渡收敛阻塞项）：**#975、#974(Parent)、#1020–#1025、#976、#977、#978、#959、#1033、#1034、#1036**。
- 结论：核心元数据迁移（#973）已完成；5 个目录已无 Qt 依赖（Qt 命中 0），但**Qt-free ≠ 功能已迁出**——它们仍是被 `HuayanRuntime`/测试真实消费的活跃库，退役需做真实迁移；其余目录仍含显著 Qt 耦合需迁移。

## 2. 逐目录证据盘点

| 过渡目录 | 声明状态 | Owner | migration issue（状态） | 现存 | cxx 文件 | Qt 命中 | 证据判定 |
|---|---|---|---|---|---|---|---|
| src/common | transition | architecture-owner | #973(CLOSED)、#1020–#1025(OPEN)、#975(OPEN) | 是 | 50 | 1556 | **残留重（Qt 热点）** — #973 完成元数据模型，但 HuayanShared 退役(#975)与运行时能力归位(#1020–#1025)均 OPEN |
| src/contracts | transition | application-architecture-owner | #1021(OPEN)、#975(OPEN)、#1036(OPEN) | 是 | 3 | 27 | 残留轻量 Qt；Binding/Action/认证接口迁移未启动 |
| src/iec61499 | transition-specialized | iec61499-owner | #976/#977/#978(OPEN) | 是 | 55 | 901 | **残留重**；#977 为 Owner 已定性低频项（不在活跃序列），收敛实质受阻；ADR-HY-010 已裁定 IEC61499 退出核心主线 |
| src/storage/rustfs | transition-specialized | storage-owner | #959(OPEN) | 是 | 3 | 42 | 残留 Qt（legacy exception 允许）；标准 C++ 存储端口未合入 |
| src/platform/common | transition | foundation-owner | #1033(OPEN) | 是 | 1 | 0 | **无 Qt 依赖**；但仍是活跃库 `hy_common`，退役=真实迁移（已由 PR #2970 承接） |
| src/model/project-model | transition | engineering-model-owner | #973(CLOSED) | 是 | 4 | 0 | **无 Qt 依赖**；但仍是活跃库 `hy_project_model`，被 `hy_binding` 直接 include+调用、被 `HuayanRuntime`/测试链接；退出条件未满足，退役=真实迁移 |
| src/messaging | transition | runtime-architecture-owner | #1034(OPEN) | 是 | 4 | 0 | **无 Qt 依赖**；仍是活跃库 `hy_messaging`，被 `hy_tags`/`HuayanRuntime` 消费；消息端口 / EmbeddedBus 归位未启动 |
| src/tags | transition | runtime-data-owner | #1020(OPEN) | 是 | 3 | 0 | **无 Qt 依赖**；仍是活跃库 `hy_tags`，被 `hy_binding`/`HuayanRuntime` 消费；Tag 能力归位(#1020)未关闭 |
| src/binding | transition | runtime-binding-owner | #1021(OPEN) | 是 | 3 | 0 | **无 Qt 依赖**；仍是活跃库 `hy_binding`，被 `HuayanRuntime` 消费；Binding 归位(#1021)未关闭 |
| src/uibridge | transition-qt-adapter | qt-adapter-owner | #975(OPEN) | 是 | 4 | 128 | Qt Adapter 层（保留 Qt 属预期）；核心规则移出与 HuayanShared 解耦(#975)未关闭 |

## 3. 收敛阶段判定

- **已无 Qt 依赖（Qt 命中 0）但功能仍驻留（活跃库）**：`src/platform/common`、`src/messaging`、`src/tags`、`src/binding`、`src/model/project-model`。⚠️ **修正**：`0 Qt 命中 ≠ 可安全删除`。这 5 个目录各自仍定义一个 CMake 库 target（`hy_common`/`hy_messaging`/`hy_tags`/`hy_binding`/`hy_project_model`），且被 `HuayanRuntime` 与测试真实链接消费；`hy_project_model` 还被 `src/binding/hy_binding_service.h` 直接 `#include` 并调用 `HyProjectModelEngine::buildRuntimeSnapshot`。退役它们 = **真实迁移**（把功能迁到 canonical 层 + 重指消费者 include/链接 + 删旧 target），正是各自 OPEN issue（#1033/#1034/#1020/#1021，及 project-model 未满足的退出条件）的工作，不是「关闭 issue + 删目录」式清理。
- **仍含显著 Qt 耦合（真实迁移工作）**：`src/common`(1556)、`src/iec61499`(901)、`src/uibridge`(128,*预期保留 Qt*)、`src/storage/rustfs`(42)、`src/contracts`(27)。对应 #975、#976/#977/#978、#959、#1021/#1036。
- **阻塞 / 低频**：`src/iec61499` 收敛卡在 #977（Owner 已定性低频，不主动驱动）；ADR-HY-010 已裁定 IEC61499 退出核心主线，故其高 Qt 命中不直接阻塞产品主线。

## 4. 建议的下一步 bounded 切片（供 Owner 裁决）

1. **（已证伪）"账实核对收口"不成立**：原以为 5 个 Qt-free 目录可低风险删除；引用核查表明它们是活跃库，退役 = 真实迁移。实际可领取的 bounded 切片即各自 OPEN issue：**#1034**(src/messaging)、**#1020**(src/tags)、**#1021**(src/binding)；`src/platform/common`(#1033) 已由 PR #2970 承接；`src/model/project-model` 退出条件未满足，需单独迁移 `HyProjectModelEngine`/`HyRuntimeModelSnapshot`。
2. **#975（HuayanShared 退役）**：解锁 `src/common` / `src/contracts` / `src/uibridge` 的主收敛，是后续所有 `src/common` 下游（#1020–#1025）的前置。
3. **#959（`src/storage/rustfs` 标准 C++ 化）**：移除最后一个存储侧 Qt legacy exception。
4. **IEC61499（#976/#978）**：在 #977 低频定性下，仅做 #976/#978 的必要收口，不触发 #977 重写。

## 5. 当前活跃阶段状态（2026-10-20 实测，回答"先原型还是先功能"）

- **里程碑/路线图机制当前未用于活跃规划**：仓库仅 4 个里程碑（V1.0 GA 已 24 closed，V0.7/V0.8/V0.9 全 0），全部 0 open；300 个开放 issue 全部 NO-MILESTONE。即没有生效的"阶段门"在驱动当前工作序列。
- **活跃开发流（开放 PR，均在 `develop`）呈并行混合模式**：

  | PR | 类型 | 说明 | 对应收敛/功能 |
  |---|---|---|---|
  | #2982 | docs(Draft) | 本盘点文档 | #970 审计 |
  | #2970 | refactor(foundation) | HyValue 迁入 foundation 并删除 hy_common | #1033（= 本表 src/platform/common，已有人承接） |
  | #2976 | feat(runtime) | 参考泵真实 MQTT 监测、重连与状态质量 | #2917 功能 |
  | #2966 | feat(runtime) | 独立 RuntimePackage 准入 PoC | #1437 功能原型(PoC) |

- **结论**：当前既非单一"先原型"也非单一"先功能"，而是**地基收敛与功能开发并行**——`develop` 上同时推进 #970/#1033 收敛与 #2917/#1437 功能（#2966 明确是 PoC 原型验证）。"原型(PoC)"在本项目是**功能落地前的验证手段**，而非独立的"先原型后功能"阶段。
- **对 #970 盘点的修正（引用核查后）**：`src/platform/common` 已由 PR #2970(#1033) 承接；但原「5 个可低风险删除」判断**不成立**——`src/messaging`(#1034)/`src/tags`(#1020)/`src/binding`(#1021)/`src/model/project-model` 均为活跃库，退役需真实迁移（见 §3），对应各自 OPEN issue，非「关闭即删」。

> 本盘点为快照；后续每次相关 PR 合并后应 rebase 并复核本表。若 Owner 确认事实，可将 `boundaries.json` 中各目录 `status` 按本证据更新（需经机器门禁校验）。
