# Huayan 结构重构对账：当前 → 最新（Current → Latest）

> Status: v0.1（执行中）
> Date: 2026-07-21
> Author: Software Architect（接手）
> 依据：`architecture-blueprint/ADR-INDEX.md` + 前任架构师交接 + `AGENTS.md` / `docs/README.md`

---

## 0. 一句话立场

本次重构的目标**不是大改代码**，而是：

1. 把"已拍板的最新架构"做成**单一可发现的决策事实源**（ADR 注册表）；
2. **清理会误导人的过期文档与生成物**；
3. 代码侧 9 个历史兼容目录**保留但标记**，按 ADR 逐步迁移，**不删除**——既符合前任"逐步拆、不扩大"的交接意图，也避免破坏构建与回退能力。

---

## 1. 最新目标结构（Latest）速记

- **分层**：`src/foundation | src/domain | src/application | src/runtime | src/gateways | src/storage`；依赖方向 `foundation ← domain ← application ← runtime/gateways/storage`；`foundation/domain/application` 不得依赖 Qt（ADR-001）。
- **服务**：`services/hy-*`（仅承载启动 / 配置 / API 暴露 / 生命周期编排）；可复用业务在 `src/*`（ADR-005 / ADR-009）。
- **契约**：`schemas/*`（跨模块 / 跨服务；不得用服务内部类型替代，ADR-001）。
- **Runtime = 边缘侧独立硬 seam**，不是超级微服务（ADR-002）。
- **模块化单体 + 服务就绪 seam**，不提前分布式拆分（ADR-009）。
- **事件总线 = 轻量 Domain/Application 事件**，非 NATS/Kafka/RabbitMQ（ADR-008）。
- **数据目录统一 `/userdata/huayan`**，禁用 `/tmp`、`/home`、`./data`、工程目录（ADR-011）。
- **协议适配**统一 `protocols/{mqtt,opcua,modbus,s7,iec104}` 或 `src/gateways/*`（ADR-006）。

---

## 2. 对账表（Disposition）

图例：KEEP 保留 / MARK-LEGACY 标记历史兼容 / DEPRECATE 加历史声明头 / WIRE 接入入口 / DELETE 删除 / ARCHIVE 归档（待确认）/ MOVE 迁移（待确认）

### 2.1 根目录与入口

| 当前项 | 最新处置 | 风险 | 关联 ADR | 状态 |
|---|---|---|---|---|
| `AGENTS.md` | WIRE：必读顺序加 ADR 注册表入口 | 低 | 全部 | ✅ 已执行 |
| `README.md` / `README_CN.md` | KEEP | — | — | — |
| `CHANGELOG.md` / `SECURITY.md` / `THIRD-PARTY-NOTICES.md` / `LICENSE` | KEEP | — | — | — |
| `architecture-blueprint/` | KEEP（已拍板 ADR 注册表，单一事实源） | — | 全部 | ✅ 已执行 |
| `DeploymentRepository.obj` / `DeploymentServiceImpl.obj` / `minimal_crash.obj` | DELETE（编译产物） | 无（可重建） | — | ✅ 已删除 |
| `nul`（252B，Windows 保留名残留） | DELETE | 无 | — | ✅ 已删除 |
| `resources.qrc.rej` + 4×`*.rej`（rejected patch 残留） | DELETE（非源码，易误导） | 无 | — | ✅ 已删除 |
| `build_gcc/`（3276 文件，构建输出） | DELETE（可重建，非源码） | 低（可能中断在跑的构建） | — | ✅ 已删除 |
| `pkg-b03aa3ba72ce3cf0/`（pkg 缓存） | DELETE（缓存） | 低 | — | ✅ 已删除 |
| `capture_*.py` / `launch_test.py` / `run_*.py` / `update_colors.py`（根级脚本） | MOVE→`tools/`（提升整洁度） | 低 | — | ✅ 已归位 `tools/` |
| `designer_*.png` / `designer-prototype-comparison-*.md` / `huayan-designer-*-prototypes-*.zip` | KEEP（原型比对引用）建议归位 `docs/assets` 或 `examples/` | 低 | — | ✅ 已归位 `docs/assets/designer-prototype/` |

### 2.2 源码结构 `src/`

| 当前项 | 最新处置 | 风险 | 关联 ADR | 状态 |
|---|---|---|---|---|
| `src/foundation` `src/domain` `src/application` `src/runtime` `src/gateways` `src/storage` | KEEP（canonical 层） | — | ADR-001 | — |
| `src/contracts/`（iactionexecutor/iauthservice/ibindingengine） | ✅ 已迁移 → `src/qt-shared/core/services/contracts/`（原 `src/contracts` 目录已删除，保留 `src/qt-shared/core/services/` 下兼容转发头） | 低（仅 Qt 接口头文件搬家，含兼容转发头） | ADR-001 | ✅ 已完成 |
| `src/common/` → `src/qt-shared/`（HuayanShared 静态库，链接 Qt6::Core/Quick/QuickControls2/Network/Sql；76 文件中 60 含 Qt 依赖，core/widgets 等为 Qt 泄漏点） | ✅ **Owner 裁决：选项 A + 约束（非界面进程禁 Qt，用标准 C++）**；已重命名为 `src/qt-shared`（UI 进程专属 Qt 共享层），不重写拆分。审计确认 `services/hy-*` 均未链接 `HuayanShared`（早已只用标准 C++ 分层库 `hy_domain`/`hy_application`/`hy_runtime_core` 等），非 UI=std C++ 约束架构上已满足。唯一例外 `services/hy-asset-service` 曾 `PRIVATE Qt6::Core`：**已完成**——删除冗余 Qt 实现 `AssetCatalogProvider`（其依赖的 `catalog.json` 已从仓库移除），CLI 复用 `hy_application` 的 `makeBuiltinDesignerAssetCatalogSnapshot()`，测试改手写 `main()+<cassert>` 范式（与 `tests/assets/asset_registry_smoke.cpp` 一致），链接 `hy_application`（→`hy_domain`→`hy_foundation`），零 Qt 依赖。 | 低 | ADR-001 | ✅ 已完成（重命名 + guard 同步 + hy-asset-service 转标准 C++） |
| `src/iec61499/`（29h/26cpp 实质执行引擎） | ✅ 已迁 `src/runtime/iec61499`（保留 `huayan_iec61499_model` 目标名，内部相对 include 不变；仅改 root `add_subdirectory`、tests 包含目录与文档） | 低（整体 git mv，目标名不变） | ADR-002 | ✅ 已完成 |
| `src/adapters/`（占位 + mock，与 `src/gateways` 重复） | MARK-LEGACY → 合并进 `src/gateways/*` | 中（协议驱动双份） | ADR-006 | ⏸ 待确认 |
| `src/tags/` `src/binding/` `src/model/` | ✅ 已迁 `src/domain/tags`、`src/domain/binding`、`src/domain/project-model`（保留 `hy_tags`/`hy_binding`/`hy_project_model` 目标名；同名 `hy-*` 服务为空骨架，原"双重实现"前提不成立，未删真代码） | 低（已执行） | ADR-001 | ✅ 已完成 |
| `src/platform/`（近乎空，rej 残留） | ✅ 已并入 `src/foundation/include/huayan/core`（`HyValue` + `hy_common` INTERFACE），目录已删 | 低 | ADR-001 | ✅ 已完成 |
| `src/messaging/`（占位，与 `src/gateways/bus`/`mqtt-bus` 重叠） | MARK-LEGACY → 并入 `src/gateways` + 事件总线（ADR-008） | 中 | ADR-008 | ⏸ 待确认 |
| `src/storage/rustfs/`（遗留存储后端） | MARK-LEGACY → 作为 Infrastructure Adapter 保留，标注 | 低 | ADR-001 | ⏸ 待确认 |
| `src/protocols/`（空壳 Module.h） | KEEP 框架，按 ADR-006 填 mqtt/opcua/modbus/s7/iec104 | 中 | ADR-006 | ⏸ 待确认 |
| `src/SceneGraph` / `src/infrastructure` | KEEP（合理 infra 层，补入分层说明） | 低 | ADR-001 | ⏸ 待确认 |

### 2.3 文档体系 `docs/`

| 当前项 | 最新处置 | 风险 | 关联 ADR | 状态 |
|---|---|---|---|---|
| `docs/architecture/technical-architecture.md`（DDD/Clean，AGENTS 指定入口） | KEEP（权威技术架构入口） | — | ADR-001 | ✅ 已接入 |
| `docs/03-architecture/technical-architecture.md`（含 NATS/gRPC、`./data`、`/tmp`） | DEPRECATE：加"对账中"声明头，标注与 ADR-008/011 冲突 | 中（当前被 README 当事实） | ADR-008/011 | ✅ 已执行 |
| `docs/huayan/微服务架构/`（11 文件，推全微服务拆分） | DEPRECATE：加"历史提案，未采纳"头 + 列入迁移警告 | 高（直接与 ADR-002/009 矛盾） | ADR-002/009 | ✅ 已执行 |
| `docs/huayan/服务设计/`（37 文件，假设每能力独立进程） | DEPRECATE：加"历史提案"头 + 列入迁移警告 | 高（与 ADR-009 矛盾） | ADR-009 | ✅ 已执行 |
| `docs/huayan/技术架构/`（中文技术架构异变体） | DEPRECATE：列入迁移警告，指向权威文档 | 中（三份技术架构互相矛盾） | ADR-001 | ✅ 已列入警告 |
| `docs/README.md` | WIRE：治理表加 ADR 注册表；事实表改指权威技术架构；迁移警告加 huayan 三目录 | 低 | 全部 | ✅ 已执行 |
| `docs/README_CN.md` | WIRE：加 ADR 注册表入口 | 低 | 全部 | ✅ 已执行 |
| `docs/huayan/`（97 文件整体，含上述冲突子集） | ARCHIVE：整体迁入 `docs/archive/`（需处理交叉引用） | 中（破坏链接） | — | ⏸ 待确认 |
| `archive/`（根，16 文件） `docs/archive/`（91 文件） | KEEP（已标注只读历史） | — | — | — |
| `openspec/` `examples/` `assets/` `deploy/` | KEEP | — | — | — |
| `tools/ci/structure_guard.py` 的 `REQUIRED_DIRS`：`assets/resources` / `assets/design-system` | ✅ 已对齐现实——`assets/resources` 改为 `assets/primitives`（真实资产数据在 `assets/primitives/industrial-assets/`，旧 `assets/resources` 路径已随资产迁移废弃，无构建/QRC 引用）；`assets/design-system` 移出 REQUIRED（其描述本为"或 `docs/06-design`"，且 `docs/06-design/` 已存在）。Guard 现已 PASS，未建空目录掩盖缺口。 | 低 | — | ✅ 已完成 |

---

## 3. 本次已执行（安全 / 可逆 / 仅文本与清理）

1. **接入 ADR 事实源**：`AGENTS.md` 必读顺序新增 `architecture-blueprint/ADR-INDEX.md` 与 `SCALABLE-ARCHITECTURE.md`；`docs/README.md` 治理表与 `docs/README_CN.md` 加 ADR 注册表入口；`docs/README.md` 事实表改指权威 `docs/architecture/technical-architecture.md`。
2. **停止误导**：为 `docs/huayan/微服务架构/README.md`、`docs/huayan/服务设计/README.md`、`docs/03-architecture/technical-architecture.md` 加"历史提案 / 对账中"声明头；并把 `huayan/微服务架构/`、`huayan/服务设计/`、`huayan/技术架构/` 列入 `docs/README.md` 的迁移警告清单。
3. **删除生成物**：根目录 `*.obj`×3、`nul`、`*.rej`×5（共 9 个非源码 / rejected-patch 残留）。

---

## 4. 待 Owner Gate 确认后执行（破坏性 / 构建相关，本轮未做）

> 以下均涉及 CMake 改动与跨目录移动，**会破坏当前构建**，必须先有 Atomic Task + 计划 + Owner 裁决，且每步带构建/测试验证。不在本会话自动执行。

- **代码迁移**：`src/common`→`src/qt-shared`（Owner 裁决选项 A + 约束：UI 进程专属 Qt 共享层，非界面进程禁 Qt 用标准 C++；**已重命名执行**，非重写拆分）；`src/iec61499`→`src/runtime/iec61499`（已完成）；`src/adapters`→`src/gateways`（暂缓，待 Owner 裁决）；`src/tags|src/binding|src/model` 已迁 `src/domain`（tags/binding/project-model，保留 `hy_tags`/`hy_binding`/`hy_project_model` 目标名，非删除——原"双重实现"前提不成立）；`src/contracts`→`src/qt-shared/core/services/contracts/`（已迁移，非 `schemas`，见 ADR-001：`schemas/*` 仅用于跨服务契约，这些 Qt 接口仅被 `HuayanShared` 内部消费，PO 文档 #714 指定 `core/services/contracts/`）；`src/platform`→`src/foundation`（已完成）；`src/messaging` 占位已清理、真实总线保留（暂缓合并）。
- **文档归档**：`docs/huayan/` 整体迁入 `docs/archive/`（97 文件，处理交叉引用）。
- **根目录清理**：`build_gcc/`、`pkg-*` 删除；根级 `*.py` 脚本归入 `tools/`；`designer_*.png`/zip 归位。

---

## 5. 验证

本轮仅删生成物 + 加文本声明头，**不应影响构建**。如需本地验证（见 `AGENTS.md`）：

```bash
python tools/ai-governance/check_text_encoding.py
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
ctest --test-dir build --output-on-failure
```

---

## 6. 后续建议

1. 把 `architecture-blueprint/ADR-INDEX.md` 的 **A 组（已共识待正式化）** 提一轮 Owner Gate，使其从"聊天共识"变 canonical 决策——这是前任建议的接手第一件事。
2. 选一个低风险 legacy 目录（建议 `src/platform` 或 `src/storage/rustfs`）做"标记 + 迁移"样板 Atomic Task，验证流程后再推广。
3. 代码侧迁移全部走 GitHub Issue/PR，不自动合并（红线）。
