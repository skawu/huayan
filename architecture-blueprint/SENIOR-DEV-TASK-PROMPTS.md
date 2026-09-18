---
Status: archive
Language: CN
Maintainer: Project Owner
Last updated: 2026-07-28
---

# 架构重置 T1–T9 高级开发任务基线（Senior-Dev Task Prompts）

> 本文件是架构重置系列任务 #869–#877 的历史任务包，仅用于保留可追溯的任务背景与退出标准。它不是当前架构、产品或执行 Authority；不得据此创建新任务、派发新实现或覆盖当前 Issue/PR、ADR 与仓库机器事实。
> 关联 Epic：#933（Alpha-1 真实工程端到端运行闭环与架构收敛）。

本文件汇总 T1–T9 的任务口径、约束与退出标准，供高级开发工程师 Agent 在对应 Atomic Task 中直接对齐。具体执行仍以各 Issue 最新裁决与 canonical 文档为准。

## T1 服务命名规范与空桩归并（#869, P0）

- **背景**：`services/` 下 36 个 `hy-*` 服务存在三套命名体系，且 `hy-tag-service`、`hy-alarm-service`、`hy-binding-service` 等为**空目录**孤儿空桩，真实实现在 `src/domain` 与 `hy-service-runtime-*`。
- **任务**：① 统一命名规范 `hy-service-{bounded-context}-{capability}`（runtime/engineering/adapter/domain 四族）；② 每个空桩决策删除或并入 `hy-service-runtime-*`；③ 以 `docs/zh-CN/04-系统架构/ADR/ADR-HY-007-服务能力与成熟度目录.md` 为唯一人工目录，核对 13 个目标部署单元与 `services/CMakeLists.txt` 一致。
- **约束**：切勿误删 `src/` 真实实现；分支隔离；中文提交；不扩大范围。
- **退出标准**：`boundary-index.md` 列出全部 36 服务且命名一致；空桩已删或并入；`grep` 零悬空引用；`structure_guard` 通过。

## T2 非 UI 禁 Qt 固化 CI 守卫（#870, P0）

- **背景**：`hy-asset-service` 曾直接 `PRIVATE Qt6::Core` 违反「非 UI 禁 Qt」红线（已修复 commit `8c794ad4`），但无防回归机制。
- **任务**：在 `tools/ci/structure_guard.py` 或新增检查中，对 `src/foundation|domain|application|services` 扫描 Qt 符号（`Q_OBJECT`/`find_package(Qt`/`Qt6::*`/`#include <Q`），命中即 fail。
- **约束**：不误伤 `apps/*` 与 `src/qt-shared`；例外须 Owner 裁决白名单；不修改业务源码。
- **退出标准**：守卫可本地运行并捕获故意注入的 Qt 符号；接入 CI；现有代码零误报。

## T3 A 组 ADR 走 Owner Gate 正式化（#871, P0）

- **背景**：ADR-001~006/011 已实践共识但状态仍「实践共识」，未经 Owner Gate 正式化。
- **任务**：为 7 条 ADR 准备正式化材料（现状证据 + 影响面），提交 Owner Gate 裁决，状态置为 `Accepted` 并签署。
- **约束**：仅状态/证据更新，不重写已落地代码；中文；若 Owner 提修正则迭代。
- **退出标准**：7 条 ADR 状态=`Accepted` 且含签署记录；`ADR-INDEX` 同步。

## T4 装配 hy-runtime-service 跑通硬 seam（#872, P1）

- **背景**：IEC 61499 引擎已在 `src/runtime/iec61499` 实现，但 `hy-runtime-service` 仅 `main.cpp`+config+README，未接成可运行进程。
- **任务**：在 `hy-runtime-service` 装配引擎：加载 `.hy` → 构建 `RuntimeSession` → 驱动 FB 执行 → 暴露状态/告警接口；端到端跑通示例工程。
- **约束**：服务层只做装配，领域逻辑留 `src/runtime`；不引新依赖；中文；可验证。
- **退出标准**：`HuayanRuntime --project <demo.hy>` 真实执行引擎并产生可观测运行态；有 e2e 测试；CI 通过。

## T5 协议层统一下沉 src/protocols（#873, P1）

- **背景**：`src/protocols` 为空壳，MQTT/OPC UA/Modbus 实现散在 `services/hy-adapter-*`，与 ADR-006 冲突，形成双体系。
- **任务**：将协议实现从 adapter 服务下沉到 `src/protocols/{mqtt,opcua,modbus,...}`（标准 C++、Qt-free）；`hy-adapter-*` 仅保留进程装配与生命周期。
- **约束**：不破坏现有 adapter 服务运行；双体系消除后 `src/protocols` 非空；中文；可验证。是否保留 adapter 为独立进程边界需 Owner 裁决。
- **退出标准**：`src/protocols` 含真实实现；adapter 服务只做装配；`grep` 无协议实现残留于 services 业务层；单测通过。

## T6 B 组 ADR 选型定稿（#874, P2）

- **背景**：ADR-007 插件(ABI/Plugin/Factory)、008 事件总线、009 模块化单体+seam、010 CQRS-lite、012 跨 seam 可观测均为 `Proposed`，选型细节未定。
- **任务**：为每条 B 组 ADR 产出选型方案 + 退出标准（至少 2 个选项 + 权衡），提交 Owner Gate 裁决。
- **约束**：不提前实现；先定稿再启动 Phase1；中文。
- **退出标准**：5 条 ADR 有选型文档 + 退出标准，状态升级（`Accepted` 或明确路线）。

## T7 Designer/Runtime prototype 屏收口（#875, P2）

- **背景**：`apps/designer/qml` 与 `apps/runtime/qml` 均含 `prototype/` 目录，可能两边各维护一份。
- **任务**：审计两边 `prototype/` 内容，确定单一来源（建议收口到 `apps/common` 或指定一处），另一边改为引用/转发。
- **约束**：不改 QML 视觉语义；中文；不扩大。
- **退出标准**：`prototype` 屏仅在一处定义；另一边零重复定义；`grep`/构建验证。

## T8 历史目录深层归位（#876, P2）

- **背景**：`src/adapters` 与 `src/messaging` 仍游离，深层合并进 `gateways/runtime` 属构建破坏性，前已暂缓待 Owner 裁决。
- **任务**：经 Owner 裁决后，小步将 `src/adapters`→`src/gateways`、`src/messaging`→`src/runtime`，每步带构建 + 测试验证。
- **约束**：构建破坏性，必须 Atomic Task + 构建验证（Windows/CI）；不扩大；中文；沙箱无编译器需标注「待 CI 复核」。
- **退出标准**：历史目录归位，依赖方向符合 ADR-001；`structure_guard` 通过；构建/测试绿。

## T9 onboarding 注明结构独立≠已分布式（#877, P2）

- **背景**：36 个 `hy-*` 目录是服务就绪 seam 骨架，非运行态微服务；易误读为「已是分布式」。
- **任务**：在架构/onboarding 文档明确——目录结构独立 ≠ 已分布式；何时才进程化（ADR-009 按需）；当前真跑的进程清单。
- **约束**：仅文档；中文；不扩大。
- **退出标准**：onboarding/架构文档含该警示与真跑进程清单；新人可据此判断。

---

## 与 Alpha-1 的映射

| T 任务 | Alpha-1 阶段 | 备注 |
|---|---|---|
| T1 #869 | Phase A (#935) | 命名/空桩，P0 起步 |
| T2 #870 | 跨阶段 CI 守卫 | 守护「非 UI 禁 Qt」 |
| T3 #871 | 跨阶段 ADR 正式化 | Owner Gate |
| T4 #872 | Phase B (#936) | Runtime 硬 seam |
| T5 #873 | Phase C (#937) | 协议下沉 |
| T6 #874 | 跨阶段 ADR 选型 | Owner Gate |
| T7 #875 | Phase A/C | prototype 收口 |
| T8 #876 | 跨阶段目录归位 | Owner Gate |
| T9 #877 | 跨阶段 onboarding | 文档警示 |
