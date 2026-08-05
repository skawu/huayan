# 已知既存缺陷（非回归，勿误判）

> 稳定已知缺陷与规避手段。所有条目均非本次回归，误判会浪费排查。最后更新：2026-08-05（07-25~08-05 日志整合补全）

- **HuayanRuntime 链接失败**：`apps/runtime/src/core/iec61499/IEC61499RuntimeManager.cpp` 未被任何 CMakeLists 纳入 → 3 个符号 LNK2019。origin/main 同样缺失。
- **services/realtime 缺失**：`services/realtime` 目录缺失但 `HUAYAN_BUILD_REALTIME` 默认 ON → 配置期失败。规避：`-DHUAYAN_BUILD_REALTIME=OFF`。
- **spdlog 离线源**：需 `-DFETCHCONTENT_SOURCE_DIR_SPDLOG=<repo>/dependence/spdlog`。
- **docs 安装规则失败**：`docs/user/sample-projects-v1.md` 缺失致 docs 安装规则失败。
- **编排器测试环境限制**：`test_orchestrator`(5) 与 `test_qt_kit` 的 gcc/clang 用例在本机（无 GCC/Clang）稳定失败，属环境限制非缺陷。
- **docs unittest 路径分隔符失败**：`test_additional_formal_doc_root_is_scanned`（docs unittest）因 `\` vs `/` 稳定失败，origin/main 同样失败，非回归。
- **台账 CSV CRLF 致 diff --check 恒为 2**：`migration-ledger*.csv` 为仓库既有 CRLF 形态，`git diff --check` 恒返回 2，origin/main 同源，非引入。
- **rapidjson vendored 旧版 GCC 15 报错**：`template-body` 警告在 GCC 15 升为错误，需 `-Wno-error=template-body`（非 MSVC 环境缺陷）。
