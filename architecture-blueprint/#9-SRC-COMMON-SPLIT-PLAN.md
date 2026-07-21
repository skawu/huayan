# #9 — `src/common` 拆分方案（Owner 已裁决）

> 状态：✅ **已裁决：选项 A + 硬约束（非界面进程禁用 Qt，使用标准 C++）**，重命名 `src/common` → `src/qt-shared` 已执行。
> 触发：迭代重构中 #9 为 STRUCTURE-RECONCILIATION §4 构建破坏性项，此前仅只读审计、未改动。
> 沙箱限制：本环境仅 `cmake`、无 `ninja/make/gcc/clang`，**任何 C++ 代码改动均无法编译验证**，须 Windows / CI 复核。
> 执行分支：`refactor/structure-migration-phase1`（未推送，遵循 AGENTS.md 红线）。

---

## 1. 现状审计（数据驱动）

### 1.1 规模与 Qt 耦合
- `src/common` 共 **76 文件**。
- **57 文件直接 `#include <Q… / <Qt… / Q_OBJECT`**（强 Qt 耦合）。
- **19 文件无直接 Qt include**，列为"候选纯逻辑"；进一步核查真实符号后见下表。

### 1.2 `HuayanShared` target 接线
```cmake
add_library(HuayanShared STATIC …)
target_link_libraries(HuayanShared
    PUBLIC libmodbus
    Qt6::Core Qt6::Quick Qt6::QuickControls2 Qt6::Network Qt6::Sql)
```
- 单一 STATIC 库把**全部 Qt 模块 + libmodbus** 以 `PUBLIC` 暴露给所有消费者。

### 1.3 消费者链路（8 处直接 link）
| 消费者 | 类型 |
|---|---|
| `apps/designer` | app |
| `apps/runtime` | app |
| `tests/benchmark` | test |
| `tests/iec61499` | test |
| `tests/runtime_e2e` | test |
| `tests/services_e2e` | test |
| `tests/smoke` | test |
| `tests/unit` | test |

### 1.4 19 候选文件的真实 Qt 符号（间接耦合核查）
| 文件 | 真实 Qt 符号 | 说明 |
|---|---|---|
| `core/metadata/componentmetadata.cpp` | `QString` | QtCore 值类型 |
| `core/project/actionmodel.cpp` | — | 零 Qt 符号 |
| `core/project/bindingmodel.cpp` | — | 零 Qt 符号 |
| `core/project/datasourcenode.cpp` | `QList` | QtCore 容器 |
| `core/project/deploymentprofile.cpp` | `QString` | QtCore 值类型 |
| `core/project/projectdocument.cpp` | — | 零 Qt 符号 |
| `core/services/contracts/iauthservice.h` | — | 接口（但被 Qt 实现消费） |
| `core/services/iactionexecutor.h` | — | 接口 |
| `core/services/iauthservice.h` | — | 接口 |
| `core/services/ibindingengine.h` | — | 接口 |
| `core/services/impl/modbusclient.cpp` | — | 但 `.h` 含 `QObject`，link libmodbus |
| `core/services/impl/modbusclient.h` | `QObject` | Qt 对象 |
| `core/services/itagservice.cpp` | `QObject QString QVariant` | QtCore + QObject |
| `core/services/tagservicefactory.cpp` | `QObject QString` | QtCore + QObject |
| `core/widgets/widgetmeta.cpp` | — | 但在 widgets 目录，UI 语义 |
| `core/widgets/widgetmetaregistry.cpp` | `QSizeF QString` | QtGui + QtCore |
| `include/huayan/logging.h` | — | 零 Qt 符号（但可能走 qDebug 宏） |

**结论**：真正零 Qt 符号的文件仅 ~8 个，且多为接口头与数据模型；其余均使用 `QString / QList / QVariant / QObject / QSizeF` 等 **Qt 生态基础类型**。

---

## 2. 核心死结

1. **红线冲突**：`AGENTS.md` 技术栈规则明确 `src/domain`、`src/application` **不得依赖 Qt**；`src/foundation` 亦为无 Qt 层。
2. **`src/common` 深度依赖 QtCore**：`QString / QList / QVariant` 是 Huayan 字符串/容器的实际"标准库"。文件即使未直接 `#include <Q>`，也通过基类、成员或传递头耦合 Qt。
3. **简单 `git mv` 不可行**：
   - 若把含 `QString` 的文件迁进 `src/domain` → **违反禁 Qt 红线**；
   - 若连同 Qt 一起迁 → 只是"换目录"，制造**假分层**，未达成"逐步拆"目标。
4. **真分层需重写**：把 `QString→std::string`、`QList→std::vector`、`QVariant→` 自定义/标准 variant，才能进 `src/domain`。这是**大规模语义改写**，超出"逐步拆、不扩大"的迭代原则，且沙箱无法验证。

---

## 3. 推荐决策（二选一，供 Owner 裁决）

### 选项 A（已采纳，符合"不扩大"）—— 定位澄清 + 接口最小化 + 显式 Qt 边界
- **保留为显式 Qt 耦合共享层**，不强行拆进 `domain/application`（避免违反禁 Qt 红线或制造假分层）。
- **已执行重命名**：`src/common` → `src/qt-shared`（顶层、名字直白，不与标准 C++ 层 `src/infrastructure` 混淆），定位 = **UI 进程（designer / runtime app）专属 Qt 共享库**；非界面进程（services/hy-*）不得链接。
- 配套动作（低风险、可逆）：确认 `core/services/contracts/*`（Qt 接口）仅被 Qt 层消费；校验 `HuayanShared` 的 `PUBLIC` Qt 链接未泄漏到非 UI 消费者。
- 配套动作（低风险、可逆）：
  - 确认 `core/services/contracts/*`（Qt 接口）仅被 Qt 层消费，不与禁 Qt 层建立依赖；
  - 校验 `HuayanShared` 的 `PUBLIC` Qt 链接未泄漏到本应无 Qt 的消费者（目前 8 个消费者均合理需要 Qt，无违规）。
- **收益**：消除"伪待办"、架构图与代码一致、零构建风险。
- **成本**：`src/common` 仍是单体 Qt 库（技术债显性化但被接受）。

### 选项 B（重写）—— 值类型替换 + 真分层
- 将 QtCore 值类型替换为标准类型：`QString→std::string`、`QList→std::vector`、`QVariant→` 自研 `HuVariant` 或 `std::variant`。
- 纯逻辑（`projectdocument / actionmodel / bindingmodel / datasourcenode / deploymentprofile / componentmetadata`）→ `src/domain`；
- `widgets/*`、`modbusclient*`、Qt 实现 → `src/infrastructure/qt` 或 `src/gateways`；
- 接口（`iactionexecutor / iauthservice / ibindingengine / itagservice`）→ `src/application` 或 `src/domain/services`。
- **收益**：达成 ADR-001 真分层，domain/application 彻底无 Qt。
- **成本**：大改写，跨 8 消费者接线改造，需**独立 Atomic Task 分支 + Windows/CI 全量构建/测试验证**，超出当前迭代预算与沙箱能力。

---

## 4. Owner 裁决与执行记录（2026-07-21）

### 4.1 裁决
**选项 A + 硬约束**：`src/common` 不重写拆分；重命名为 `src/qt-shared` 作为 UI 进程专属 Qt 共享层；**非界面进程（services/hy-*）禁用 Qt，必须使用标准 C++**。

### 4.2 关键审计发现（推翻原"需拆分"前提）
- `HuayanShared` 的 8 个消费者 = **仅 2 个 UI app（designer / runtime）+ 6 个测试**；**`services/hy-*` 一个都没链接 `HuayanShared`**。
- 非界面进程早已只链接标准 C++ 分层库：`hy_runtime_core` / `hy_application` / `hy_domain` / `hy_storage_core` / `hy_gateway_core` 等 → **"非 UI = 标准 C++"约束在架构上已满足**。
- 因此 #9 的"拆分"实际只需**定位澄清 + 边界显式化 + 重命名**，无需重写（符合"不扩大"）。

### 4.3 已执行（本轮，git 工作树，待提交分支）
1. `git mv src/common src/qt-shared`（整树迁移，内部相对 include `../`、`core/` 不变；`huayan/` 前缀经包含路径不变；库名 `HuayanShared` 不变 → 消费者零改）。
2. 同步 9 处字面 `src/common` 引用：根 `CMakeLists.txt:155` 的 `add_subdirectory`；`tests/{benchmark,iec61499,runtime_e2e,smoke,unit}` 与 `src/runtime/iec61499` 的 `${CMAKE_SOURCE_DIR}/src/common` 包含目录；`tools/ci/structure_guard.py` 的 `REQUIRED_DIRS`；`docs/architecture/technical-architecture.md`。
3. 顺手修正 `structure_guard.py` 遗留 bug：`src/iec61499` → `src/runtime/iec61499`（Task #7 迁移后遗留，原会让 guard 直接失败）。
4. 验证：grep 零 `src/common` 残留（仅 memory 日志历史）；`src/qt-shared/CMakeLists.txt` 与 `include/huayan/logging.h` 结构完整；guard 在 #9 范围内已正确（仍报 `assets/resources`、`assets/design-system` 缺失——属独立预存缺口，非本次引入）。

### 4.4 唯一违反约束点（超出 #9 范围，需独立跟进）
- `services/hy-asset-service/CMakeLists.txt` 直接 `target_link_libraries(hy-asset-service PRIVATE Qt6::Core)` —— **非 UI 进程用了 QtCore**，违反新约束。
- 建议：另开 Atomic Task `refactor/hy-asset-service-std-cpp`，将 `QString/QFile/...` 改为标准 C++（std::string / std::filesystem），在 Windows/CI 下验证。不纳入 #9（不同库、构建破坏性）。

### 4.5 后续
- 选 **B** 仍可选（真分层到 domain/infrastructure），但需独立 Atomic Task + Windows/CI 全量验证，本次迭代不做。
- 所有改动停留 `refactor/structure-migration-phase1` 工作树/提交，**不自动合并/推送**（AGENTS.md 红线）。
