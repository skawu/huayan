# Huayan 工程数据 / 契约门禁（Release-Readiness Checklist）

> 目标：把「**可保存 / 可恢复 / 可验证**」收敛为一个可重复门禁，证明现有代码确实形成了
> 一个用户能使用、能保存、能恢复、能验证的工业应用工程闭环。

## 四支柱与把关点

| 支柱 | 由谁把关 | 验证内容 |
|------|----------|----------|
| **VERIFY**（可验证） | `tools/validation/validate_v1_0_0.py`（label `validate`） | 全部 `.hy` 合法 JSON；canonical 例**严格**通过 `schemas/project-document.schema.json`（契约 1.0.0，`additionalProperties:false`）；legacy 例结构完整（`project.pages/items/bindingModels/actionModels/tags`） |
| **SAVE**（能保存） | C++ 单元测试（`contract` 阶段） | `test_engineering_project_atomic_commit` / `physical_commit`：唯一 `ProjectRepository` seam 的原子提交 |
| **RESTORE**（能恢复） | C++ 单元测试 + `Designer.Persistence.*` | `test_engineering_project_reader`（canonical 读取/ingestion）、`test_engineering_project_legacy_converter`（legacy 迁移）、`tst_persistence_state`（save→load 往返） |
| **USE**（能使用） | C++ 单元测试 + offscreen 冒烟 | `Designer.Shell.*` / `Runtime canonical load/startup`；传入 `--build-dir` 时对 Designer/Runtime 作 offscreen 启动/加载冒烟 |
| **SAVE/USE（产品层 headless）** | `huayan.validate-designer-automation`（label `validate`） | Designer `--automation-open X --automation-save Y` 在 offscreen 下**确实落盘**且产物为合法 canonical 文档（`schemaVersion`/`metadata`/`content`）；纯 CMake 实现，**无 Python 依赖**，未构建 Designer 的 Scope 自动 SKIP |

## 如何运行

```bash
# 1) 数据/契约层（VERIFY）—— 构建无关，最快
python tools/validation/validate_v1_0_0.py

# 2) 作为 CTest 门禁运行（label: validate）—— CI / 本地均可
ctest -L validate

# 3) 含 offscreen 恢复/使用冒烟（RESTORE/USE）—— 需先 build
python tools/validation/validate_v1_0_0.py --build-dir build/win-msvc-debug-desktop-core
```

## 治理边界（D11）

- canonical 严格 schema 校验依赖 `jsonschema`（Python），故该门禁是**构建体系外、由 CI /
  `ctest -L validate` 显式执行**的校验脚本，与 D11 既定的 Python 校验脚本同源。
- `huayan.validate-projects` 刻意使用 label **`validate`**，**不参与** `build.cmd verify` 的
  `unit/contract/integration/boundary` 阶段，从而保持 CMake 原生 verify 链不依赖 Python。
- `huayan.validate-designer-automation` 同样 label `validate`，但为**纯 CMake 实现**
  （`file(READ)` + `string(FIND)` 校验 canonical 标记 + 自行检索 Qt 运行时加入 `PATH`），
  **不依赖 Python、不调用治理侧资产**，无需在 `_GI_ALLOW` 登记例外。
- Python 依赖（仅 `huayan.validate-projects`）已在 `cmake/scripts/HuayanGateInventory.cmake`
  的 `_GI_ALLOW` 例外登记中披露，由 `huayan.gate-inventory` 门禁持续自证（构建体系门禁 = 8，
  无未登记 Python 依赖）。

## 现状基线（最近一次 run）

- 29 个 `.hy` 工业工程：1 个 canonical（严格 schema 通过）+ 28 个 legacy（结构完整），
  覆盖 `industry / regression / v1` 三组示例。
- `ctest -L validate` 含 2 个门禁：`huayan.validate-projects`（纯数据/契约，跨 Scope 运行）、
  `huayan.validate-designer-automation`（产品层 headless 落盘冒烟，仅 desktop Scope 实跑，其余 SKIP）。
