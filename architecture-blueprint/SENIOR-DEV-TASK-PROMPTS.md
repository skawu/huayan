# 高级开发工程师任务清单（P0~P2）与交付 SOP

> 本文件是 T1~T9 的任务基线，源自 2026-07-21 的架构评估（愿景/定位↔架构、服务划分、Designer↔Runtime 边界、风险矩阵、高级开发定位四问）。
> 用途：作为高级开发工程师（或 AI 编码 Agent 扮演的高级开发）领取原子任务的直接依据；GitHub 连上后，本文件内容将批量转为 Atomic Task Issue。

## 0. 治理约束速记（所有任务通用）

- **仅 Atomic Task 可直接领取开发**；Epic / Parent Task / `needs-splitting` 不可直接开发。
- **完整任务 / 计划 / 验证日志必须写回 GitHub Issue 或 PR**，聊天仅承载指针。
- **PR 不得自动合并**；合并须经 Owner / PO Proxy 裁决。
- **合并后必须删源分支**；无法删除立即建 branch-cleanup 任务。
- **中文主体**：Issue 标题/正文、PR 标题/正文、review 评论、commit message 自然语言说明必须中文（保留 `feat:`/`fix:`/`arch:` 等英文类型前缀）。
- **红线**：`src/foundation|domain|application`（及 services 非 UI 进程）不得依赖 Qt；跨 BC 契约必须走 `schemas/*`；不提交密钥/令牌/客户数据。
- **不扩大范围**：原子任务只做本任务内之事；改名/归位类先 `grep` 全量（`.cpp/.h/CMake/docs`），避免漏改导致构建破坏。

## 1. 交付 SOP（5 步）

1. **材料化**：本文件即任务基线；GitHub 连上后批量建 Atomic Task Issue（标题前缀如 `arch: T1 服务命名规范与空桩归并`）。
2. **排序领取**：P0 → P1 → P2。T1（命名/空桩）建议最先，因其界定其他任务的服务归属边界；T3/T6 为 Owner Gate 决策，高级开发备材料、Owner 签署。
3. **独立分支**：每任务一分支（如 `feature/t1-service-naming`），按约束实现，`structure_guard` 绿，中文提交。
4. **PR + 验证日志**：PR 正文附「退出标准核验清单」；T2/T8 等需构建验证的注明「沙箱无编译器、待 CI 复核」。
5. **Owner Gate 闭环**：Owner 裁决合并 → 删源分支 → 关 Issue。T3/T6 的「完成」= 拿到 Owner 裁决，非写代码。

## 2. 执行依赖（简化）

```
T1(命名/空桩) ──┐
T2(CI守卫)     ──┼─→ T4(Runtime装配) ─→ T5(协议下沉)
T3(ADR正式化) ──┘          T6(B组选型) ─→ T7/T8/T9(演进)
```

- T3/T6 是治理前提，不阻塞代码，但应尽早跑，给后续任务合法地基。
- T7/T8/T9 相互独立，可在 P2 阶段并行。

## 3. 任务提示词（T1~T9）

---

### 【T1 · P0】服务命名规范与空桩归并
- **角色**：高级开发工程师
- **背景**：`services/` 下 36 个 `hy-*` 服务存在三套命名体系（`hy-X-service` 扁平式 / `hy-service-runtime-*` / `hy-service-engineering-*`），且 `hy-tag-service`、`hy-alarm-service`、`hy-binding-service` 等为**空目录**（孤儿空桩），同领域真实实现在 `hy-service-runtime-*`。与 canonical 边界文档矛盾，造成所有权模糊。
- **任务**：① 制定统一命名规范（建议 `hy-service-{bounded-context}-{capability}`，明确 runtime/engineering/adapter/domain 四族）；② 对每个空桩决策——删除或并入 `hy-service-runtime-*`（alarm/binding/trend 已有真实实现）；③ 更新 `docs/architecture/boundary-index.md` 使其覆盖全部 36 服务且命名一致。
- **约束**：**切勿误删 `src/` 真实实现**（空桩背后真代码在 `src/domain`，删空桩 ≠ 删逻辑）；改动走 git、分支隔离；中文提交；不扩大范围。
- **退出标准**：`boundary-index.md` 列出全部 36 服务且命名一致；空桩已删或并入；`grep` 零悬空引用；`structure_guard` 通过。
- **关联**：R2 划分硬伤①②

---

### 【T2 · P0】"非 UI 禁 Qt"固化成 CI 守卫
- **角色**：高级开发工程师
- **背景**：此前 `hy-asset-service` 曾直接 `PRIVATE Qt6::Core` 违反红线，已修复（commit `8c794ad4`），但无机制防回归。
- **任务**：在 `tools/ci/structure_guard.py` 或新增检查中，对 `src/foundation|domain|application|services` 扫描 Qt 符号（`Q_OBJECT` / `find_package(Qt` / `Qt6::*` / `#include <Q`），命中即 fail。
- **约束**：不误伤 `apps/*` 与 `src/qt-shared`（显式 Qt 层）；例外须 Owner 裁决白名单；不修改业务源码。
- **退出标准**：守卫可本地运行并捕获故意注入的 Qt 符号；接入 CI；现有代码零误报。
- **关联**：红线规则

---

### 【T3 · P0】A 组 ADR 走 Owner Gate 正式化
- **角色**：高级开发工程师
- **背景**：ADR-001~006/011 实践已共识但状态仍「实践共识」，未经 Owner Gate 正式化，多人协作地基未固化。
- **任务**：为 7 条 ADR 准备正式化材料（现状证据 + 影响面），提交 Owner Gate 裁决，将状态置为 `Accepted` 并签署。
- **约束**：仅状态/证据更新，不重写已落地代码；中文；若 Owner 提修正则迭代。
- **退出标准**：7 条 ADR 状态=`Accepted` 且含签署记录；`ADR-INDEX` 同步。
- **关联**：U2

---

### 【T4 · P1】装配 `hy-runtime-service` 跑通硬 seam
- **角色**：高级开发工程师
- **背景**：IEC 61499 引擎已在 `src/runtime/iec61499` 实现（`ECCEngine`/`FunctionBlock`/`FBTypeRegistry`/`blocks/{AI,AO,DI,DO,PID}`/`validator`），但 `hy-runtime-service` 仅 `main.cpp`+config+README，未把引擎接成可运行进程——ADR-002 最高优先级红线「跑起来」未验证。
- **任务**：在 `hy-runtime-service` 装配引擎：加载 `.hy` 工程 → 构建 `RuntimeSession` → 驱动 FB 执行 → 暴露状态/告警接口；端到端跑通一个示例工程。
- **约束**：服务层只做装配，领域逻辑留在 `src/runtime`；不引新依赖；中文；可验证。
- **退出标准**：`HuayanRuntime --project <demo.hy>` 真实执行引擎并产生可观测运行态；有 e2e 测试；CI 通过。
- **关联**：R1 / ADR-002

---

### 【T5 · P1】协议层统一下沉 `src/protocols`
- **角色**：高级开发工程师
- **背景**：`src/protocols` 为空壳，MQTT/OPC UA/Modbus 实现散在 `services/hy-adapter-*`，与 ADR-006「协议统一落 `src/protocols/{mqtt,opcua,...}`」冲突，形成双体系。
- **任务**：将协议实现从 adapter 服务下沉到 `src/protocols/{mqtt,opcua,modbus,...}`（标准 C++、Qt-free）；`hy-adapter-*` 服务层仅保留进程装配与生命周期。是否保留 adapter 为独立进程边界需 Owner 裁决。
- **约束**：不破坏现有 adapter 服务运行；双体系消除后 `src/protocols` 非空；中文；可验证。
- **退出标准**：`src/protocols` 含真实实现；adapter 服务只做装配；`grep` 无协议实现残留于 services 业务层；单测通过。
- **关联**：R2 / ADR-006

---

### 【T6 · P2】B 组 ADR 选型定稿
- **角色**：高级开发工程师
- **背景**：ADR-007 插件(ABI/Plugin/Factory)、008 事件总线、009 模块化单体+seam、010 CQRS-lite、012 跨 seam 可观测均为 `Proposed`，选型细节（ABI 形态、沙箱、事件 schema 治理）未定。
- **任务**：为每条 B 组 ADR 产出选型方案 + 退出标准（至少 2 个选项 + 权衡），提交 Owner Gate 裁决。
- **约束**：不提前实现；先定稿再启动 Phase1；中文。
- **退出标准**：5 条 ADR 有选型文档 + 退出标准，状态升级（`Accepted` 或明确路线）。
- **关联**：U3

---

### 【T7 · P2】Designer/Runtime `prototype/` 屏收口
- **角色**：高级开发工程师
- **背景**：`apps/designer/qml` 与 `apps/runtime/qml` 均含 `prototype/` 目录，原型屏可能两边各维护一份，演化成重复。
- **任务**：审计两边 `prototype/` 内容，确定单一来源（建议收口到 `apps/common` 或指定一处），另一边改为引用/转发，消除重复。
- **约束**：不改 QML 视觉语义；中文；不扩大。
- **退出标准**：`prototype` 屏仅在一处定义；另一边零重复定义；`grep`/构建验证。
- **关联**：边界重复风险

---

### 【T8 · P2】历史目录深层归位
- **角色**：高级开发工程师
- **背景**：`src/adapters` 与 `src/messaging` 仍游离，深层合并进 `gateways/runtime` 属构建破坏性，前已暂缓待 Owner 裁决。
- **任务**：经 Owner 裁决后，小步将 `src/adapters`→`src/gateways`、`src/messaging`→`src/runtime`（或按既定方案），每步带构建 + 测试验证。
- **约束**：构建破坏性，必须 Atomic Task + 构建验证（Windows/CI）；不扩大；中文；沙箱无编译器需标注「待 CI 复核」。
- **退出标准**：历史目录归位，依赖方向符合 ADR-001；`structure_guard` 通过；构建/测试绿。
- **关联**：R3

---

### 【T9 · P2】onboarding 注明「结构独立 ≠ 已分布式」
- **角色**：高级开发工程师
- **背景**：36 个 `hy-*` 目录是服务就绪 seam 骨架，非运行态微服务；易误读为「已是分布式」，触发提前服务化（R4）。
- **任务**：在架构/onboarding 文档明确——目录结构独立 ≠ 已分布式；何时才进程化（ADR-009 按需）；当前真跑的进程清单。
- **约束**：仅文档；中文；不扩大。
- **退出标准**：onboarding/架构文档含该警示与真跑进程清单；新人可据此判断。
- **关联**：R4 / ADR-009

## 4. 当前状态

- **GitHub Issue 已建（2026-07-21，经 `gh` CLI + PAT，仓库 `skawu/huayan`）**：
  - T1 → #869 ｜ T2 → #870 ｜ T3 → #871 ｜ T4 → #872 ｜ T5 → #873
  - T6 → #874 ｜ T7 → #875 ｜ T8 → #876 ｜ T9 → #877
  - 标题前缀 `arch: Tn …`，正文含角色/优先级/关联/背景/任务/约束/退出标准，并引用本文件为完整基线。
- **领取方式**：高级开发（或 AI 编码 Agent）直接 Claim 对应 Issue 作为 Atomic Task；按 AGENTS.md 走「分支 → 实现 → PR(带验证日志) → Owner Gate 合并 → 删源分支」。
- 本基线文件仅落地，未 `git add`/commit；由 Owner 审后决定是否入库。

---

_生成依据：2026-07-21 架构评估（C4 现状图、风险矩阵、愿景↔架构对齐、服务划分评价、Designer↔Runtime 边界、高级开发定位四问）。_
