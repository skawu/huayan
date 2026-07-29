---
Status: canonical-draft
Language: CN
Maintainer: Project Owner
Last updated: 2026-07-28
---

# Alpha-1 新旧架构依赖及迁移矩阵

> P0 交付物（#933 Phase P0）。本文汇总新旧架构依赖方向、能力迁移矩阵、当前基线记录与 P1 Atomic Task 依赖。
> 治理基线：`AGENTS.md`、`.agents/rules/`、`docs/05-ai-project-os/*`、`docs/architecture/technical-architecture.md`、`docs/architecture/boundary-index.md`、`docs/05-ai-project-os/standard-cpp-backend-architecture.md`。

## 1. 新旧架构对照

| 维度 | 旧 / 兼容态 | 新 / 目标态（Alpha-1） | 依据 |
|---|---|---|---|
| 服务入口 | `services/hy-*` 含业务装配、空桩、双体系 | `services/hy-*` 仅进程装配、配置、API 暴露、生命周期（模块化单体） | 决策 #1、#5 |
| 后台业务 | 散落 `src/common`、`shared/core/services`、QML/JS | 落在 `src/domain`→`src/application`→`src/runtime`/`src/gateways`/`src/storage` | standard-cpp-backend-architecture |
| 资产事实源 | `DesignerAssetCatalog.js` 硬编码 `builtinXxx()` | C++ `AssetRepository` 离线优先，契约进 `schemas/*` | 决策 #3、#911 |
| Runtime 产物 | `hy-runtime-service.exe`（stub：main+config） | 默认构建生成 `HuayanRuntime`，装配 IEC 61499 引擎 | 决策 #4、#872 |
| 协议实现 | 散在 `services/hy-adapter-{modbus,mqtt,opcua}` | 统一下沉 `src/protocols/{mqtt,opcua,modbus}`（Qt-free） | 决策 #5、#873 |
| 工程事实源 | 多套工程格式/深拷贝 | 单一 `ProjectDocument`；与 `RuntimeModelSnapshot`、`RuntimePackage` 三者区分 | 决策 #2 |
| 数据链路 | 直连/私有实时规范 | Runtime Core 不依赖 MQTT/Modbus；经 ProtocolAdapter/DataSourceNode 进入领域 | 决策 #4、#744 |

## 2. 依赖方向矩阵（目标态，禁止反向）

```text
apps / services (装配)
   ↓
application / runtime / gateways / storage
   ↓
domain / protocols
   ↓
foundation / infrastructure
```

- 禁止：`domain` 反向依赖 QML；`ProtocolAdapter` 反向依赖 QML；`Infrastructure` 反向拥有业务规则；Runtime 核心状态被 QML 直接写入。
- `services/hy-*` 只做装配；可复用逻辑必须在 `src/*`；跨服务契约在 `schemas/*`。
- 见 `docs/architecture/technical-architecture.md` 与 `docs/05-ai-project-os/standard-cpp-backend-architecture.md`。

## 3. 能力迁移矩阵

| 能力 | 旧位置（待迁移/废弃） | 新位置（目标） | 目标阶段 / Atomic | 状态 |
|---|---|---|---|---|
| 服务命名与空桩 | `services/hy-*` 三套体系 + 空目录 | `hy-service-{bounded-context}-{capability}` + 删/并入 | Phase A / A1 (#869) | OPEN |
| 设计器资产 | `apps/designer/qml/.../DesignerAssetCatalog.js` 硬编码 | `src/domain`+`schemas/*`+`AssetRepository` | Phase A / A2 (#911) | OPEN，需 Owner Gate |
| 工程模型 | `src/common`、`shared/core/services` | `src/domain`(project) + `ProjectDocument` | Phase A / A3 (#741/#692) | OPEN |
| Runtime 装配 | `hy-runtime-service` stub | `HuayanRuntime` 装配引擎 | Phase B / B1(#872)+B2 | OPEN，命名需 Owner Gate |
| RuntimeModelSnapshot | 无 | `src/runtime` 装配层 | Phase B / B3 (#742) | OPEN |
| 协议实现 | `services/hy-adapter-*` | `src/protocols/{mqtt,opcua,modbus}` | Phase C / C1 (#873) | OPEN，需 Owner Gate |
| 点位接入 | adapter 内联 | `ProtocolAdapter`/`DataSourceNode`→Tag Service | Phase C / C2 | OPEN |
| Binding 驱动 UI | QML 内联计算 | `Binding Service`→Runtime Frontend 属性 | Phase C / C3 (#742) | OPEN |
| 动作闭环 | 无 | `Action Executor` + 事件 | Phase D / D1 | OPEN |
| 告警闭环 | `src/domain/.../alarm` 雏形 | `Alarm Service` 状态机 | Phase D / D2 | OPEN |
| 历史闭环 | `src/storage` 雏形 | `History/Trend Service` | Phase D / D3 | OPEN |
| RuntimePackage | 无 | 运行态打包产物（≠ProjectDocument） | Phase D / D4 (#744) | OPEN |
| 打包安装 | `deploy/*` 24 yaml 未收敛 | 统一编排/Charts + 安装验证 | Phase E / E1 | OPEN |
| 现场验证 | 无 | 连续运行验证 | Phase E / E2 | OPEN |
| 非 UI 禁 Qt | 已修复 `hy-asset-service` 但无守卫 | `tools/ci/structure_guard.py` | 跨阶段 (#870) | OPEN |
| ADR 正式化 | ADR-001~006/011 实践共识 | `Accepted` + 签署 | 跨阶段 (#871) | OPEN，Owner Gate |

## 4. P0 基线记录（2026-07-28 当前仓库状态）

> 验证命令见 `docs/04-development/local-build-test-baseline.md`；本地运行须将 `C:\Qt\6.8.3\msvc2022_64\bin` 加入 PATH。

| 项 | 结果 | 说明 |
|---|---|---|
| 默认构建 | `build/bin` 存在 `HuayanDesigner` 相关产物 | 测试可执行文件缺失（仅 `.ilk`/`.pdb` 残留），需完整重建 |
| 完整构建 | 目标齐全（ctest 注册 67） | `build/bin` 下测试 `.exe` 未生成 |
| 测试 | `ctest --test-dir build -N` → Total Tests: **67**；运行时 **0 可执行** | `ctest` 当前无法运行任何用例，须先重建 |
| Runtime 产物 | 当前 `hy-runtime-service.exe`（stub） | **尚无 `HuayanRuntime` target**，违反决策 #4 |
| 安装 | `deploy/*` 含 24 个 yaml 编排/Charts | 安装链路待 Phase E 收敛验证 |
| 构建系统坑 | ninja 增量缓存可能不重建变更源（已发生 `DeploymentRepository.cpp` 不重编） | 需重建验证/`structure_guard` |
| 工作树注记 | 含上一轮调试遗留（test 死锁修复+诊断标记、根目录散落 `out.txt`/`err.txt`/`DeploymentRepository.cpp` 副本等） | 与 Alpha-1 无关，须先隔离清理后再做干净基线 |

**结论**：当前仓库**未处于可绿构建/测试状态**，是 Alpha-1 起步必须解决的前置缺口；Phase A 首项即应恢复默认构建与 ctest 全绿（含清理工作树遗留）。

## 5. P1 Atomic Task 列表与依赖关系

依赖主线（强序）：`A* → B* → C* → D* → E*`。同阶段内 A1/A2/B1/C1 可并行起步。

| Atomic | 标题 | 既有 Issue | 依赖 | 阶段 |
|---|---|---|---|---|
| A1 | 统一服务命名与空桩归并 | #869 | — | A |
| A2 | 设计器资产沉淀 C++ AssetRepository | #911 | A1(可选); 需 Owner Gate | A |
| A3 | 稳定 ProjectDocument 序列化与 schema 对齐 | #741/#692 | A2 | A |
| A4 | 工程创建→保存 e2e 验证 | — | A3 | A |
| B1 | 装配 hy-runtime-service 跑通硬 seam | #872 | A3 | B |
| B2 | 默认构建产出 HuayanRuntime（命名/装配收敛） | — | B1; 需 Owner Gate | B |
| B3 | RuntimeModelSnapshot 装配与最小渲染 | #742 | B1 | B |
| C1 | 协议层下沉 src/protocols | #873 | B1; 需 Owner Gate | C |
| C2 | Modbus/MQTT 实际点位接入 | — | C1 | C |
| C3 | Binding 驱动 UI 刷新 | #742 | C2,B3 | C |
| D1 | 动作闭环 | — | C3 | D |
| D2 | 告警闭环 | — | C3 | D |
| D3 | 历史闭环 | — | C3 | D |
| D4 | RuntimePackage 生成 | #744 | D1,D2,D3 | D |
| E1 | 打包安装（deploy/* 收敛） | — | D4 | E |
| E2 | 现场连续运行验证 | — | E1 | E |

每个 Atomic Task 独立分支 + 独立 PR；前一阶段人工合并后方可开始下一阶段。

## 6. 风险与 Owner Gate 触发点

- 资产契约是否进入 `schemas/*`（#911）。
- Runtime 默认产物命名 `HuayanRuntime` vs `hy-runtime-service`（决策 #4）。
- 协议 adapter 是否保留为独立进程边界（#873）。
- 新依赖、外部服务、凭据、现场控制风险一律停手申请 Owner Gate。
- ADR-001~006/011 正式化与 B 组 ADR 选型（#871/#874）。

## 7. 完成定义

Issue completed = PR merged-main + 源分支删除 + 结果回写。本 P0 批次完成后提交 PR 与验证证据，等待人工确认，不得自动进入 P1。
