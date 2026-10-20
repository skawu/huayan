# Huayan 新旧架构 Transition Inventory（证据盘点）

> 关联 issue：**#970**（ARCH-CONVERGENCE，P0 Parent）。本文件为**证据盘点（audit only）**，不含代码迁移，不修改 `tools/architecture/boundaries.json`。
> 数据来源：`tools/architecture/boundaries.json` 的 `source_directory_governance` + 仓库代码扫描（`*.h/*.cpp/*.cc/*.cxx` 中 Qt 类型命中：`QString|QObject|QSharedPointer|QVector<|QMap<|QList<|signals:|Q_SIGNALS|Qt::`）+ GitHub issue 状态。生成日期：2026-10-20。

## 1. 总览

- 受治理的过渡目录：**10 个**（含 `transition-specialized` ×2、`transition-qt-adapter` ×1）。
- 已 **CLOSED** 且与过渡收敛直接相关的 issue：**#973**（工程与元数据模型标准 C++ 化，覆盖 `src/model/project-model` 与 `src/common` 元数据模型）、**#962**（过渡目录目标归属裁决）、**#869**（13 个服务目录收敛）。
- 仍 **OPEN** 的 migration issue（过渡收敛阻塞项）：**#975、#974(Parent)、#1020–#1025、#976、#977、#978、#959、#1033、#1034、#1036**。
- 结论：核心元数据迁移（#973）已完成；其余过渡目录多为「代码已 Qt-free 但目录未退役」，或「仍含显著 Qt 耦合需迁移」。

## 2. 逐目录证据盘点

| 过渡目录 | 声明状态 | Owner | migration issue（状态） | 现存 | cxx 文件 | Qt 命中 | 证据判定 |
|---|---|---|---|---|---|---|---|
| src/common | transition | architecture-owner | #973(CLOSED)、#1020–#1025(OPEN)、#975(OPEN) | 是 | 50 | 1556 | **残留重（Qt 热点）** — #973 完成元数据模型，但 HuayanShared 退役(#975)与运行时能力归位(#1020–#1025)均 OPEN |
| src/contracts | transition | application-architecture-owner | #1021(OPEN)、#975(OPEN)、#1036(OPEN) | 是 | 3 | 27 | 残留轻量 Qt；Binding/Action/认证接口迁移未启动 |
| src/iec61499 | transition-specialized | iec61499-owner | #976/#977/#978(OPEN) | 是 | 55 | 901 | **残留重**；#977 为 Owner 已定性低频项（不在活跃序列），收敛实质受阻；ADR-HY-010 已裁定 IEC61499 退出核心主线 |
| src/storage/rustfs | transition-specialized | storage-owner | #959(OPEN) | 是 | 3 | 42 | 残留 Qt（legacy exception 允许）；标准 C++ 存储端口未合入 |
| src/platform/common | transition | foundation-owner | #1033(OPEN) | 是 | 1 | 0 | **代码已 Qt-free**；仅剩目录退役与 hy_common 删除 |
| src/model/project-model | transition | engineering-model-owner | #973(CLOSED) | 是 | 4 | 0 | **代码已 Qt-free，#973 已 CLOSED**；退出条件要求删除 hy_project_model 与旧目录，目录仍在，退役步骤待办 |
| src/messaging | transition | runtime-architecture-owner | #1034(OPEN) | 是 | 4 | 0 | 代码已 Qt-free；消息端口 / EmbeddedBus 归位未启动 |
| src/tags | transition | runtime-data-owner | #1020(OPEN) | 是 | 3 | 0 | 代码已 Qt-free；Tag 能力归位(#1020)未关闭 |
| src/binding | transition | runtime-binding-owner | #1021(OPEN) | 是 | 3 | 0 | 代码已 Qt-free；Binding 归位(#1021)未关闭 |
| src/uibridge | transition-qt-adapter | qt-adapter-owner | #975(OPEN) | 是 | 4 | 128 | Qt Adapter 层（保留 Qt 属预期）；核心规则移出与 HuayanShared 解耦(#975)未关闭 |

## 3. 收敛阶段判定

- **已完成代码收敛（0 Qt 命中）但目录未退役**：`src/platform/common`、`src/messaging`、`src/tags`、`src/binding`、`src/model/project-model`。这是最廉价的「收口」候选——代码事实已达标，仅剩 issue 关闭 + 目录删除的账实核对。
- **仍含显著 Qt 耦合（真实迁移工作）**：`src/common`(1556)、`src/iec61499`(901)、`src/uibridge`(128,*预期保留 Qt*)、`src/storage/rustfs`(42)、`src/contracts`(27)。对应 #975、#976/#977/#978、#959、#1021/#1036。
- **阻塞 / 低频**：`src/iec61499` 收敛卡在 #977（Owner 已定性低频，不主动驱动）；ADR-HY-010 已裁定 IEC61499 退出核心主线，故其高 Qt 命中不直接阻塞产品主线。

## 4. 建议的下一步 bounded 切片（供 Owner 裁决）

1. **账实核对收口（低风险）**：对 5 个已 Qt-free 目录（`src/platform/common`、`src/messaging`、`src/tags`、`src/binding`、`src/model/project-model`），核对是否可关闭对应 issue 并删除目录——这是 #970 收敛最快的增量。
2. **#975（HuayanShared 退役）**：解锁 `src/common` / `src/contracts` / `src/uibridge` 的主收敛，是后续所有 `src/common` 下游（#1020–#1025）的前置。
3. **#959（`src/storage/rustfs` 标准 C++ 化）**：移除最后一个存储侧 Qt legacy exception。
4. **IEC61499（#976/#978）**：在 #977 低频定性下，仅做 #976/#978 的必要收口，不触发 #977 重写。

> 本盘点为快照；后续每次相关 PR 合并后应 rebase 并复核本表。若 Owner 确认事实，可将 `boundaries.json` 中各目录 `status` 按本证据更新（需经机器门禁校验）。
