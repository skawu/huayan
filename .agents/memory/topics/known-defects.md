# 已知既存缺陷（非回归，勿误判）

> 稳定已知缺陷与规避手段。所有条目均非本次回归，误判会浪费排查。最后更新：2026-08-04（自 `.codebuddy/memory/MEMORY.md` 迁入）

- **HuayanRuntime 链接失败**：`apps/runtime/src/core/iec61499/IEC61499RuntimeManager.cpp` 未被任何 CMakeLists 纳入 → 3 个符号 LNK2019。origin/main 同样缺失。
- **services/realtime 缺失**：`services/realtime` 目录缺失但 `HUAYAN_BUILD_REALTIME` 默认 ON → 配置期失败。规避：`-DHUAYAN_BUILD_REALTIME=OFF`。
- **spdlog 离线源**：需 `-DFETCHCONTENT_SOURCE_DIR_SPDLOG=<repo>/dependence/spdlog`。
- **docs 安装规则失败**：`docs/user/sample-projects-v1.md` 缺失致 docs 安装规则失败。
- **编排器测试环境限制**：`test_orchestrator`(5) 与 `test_qt_kit` 的 gcc/clang 用例在本机（无 GCC/Clang）稳定失败，属环境限制非缺陷。
