# scope-targets.cmake — Scope 唯一事实源（纯数据，可在 CMake Script Mode 中安全 include）。
#
# 本文件是 Huayan 构建 Scope 的**唯一事实源**：Scope 列表、每个 Scope 的产品清单、
# Qt 用途策略与特性清单全部在此定义。
#
#   - cmake/HuayanOptions.cmake     读取本表把 Scope 翻译成 HUAYAN_BUILD_* 选项
#   - cmake/HuayanTargets.cmake     读取本表校验 Scope 声明的 target 真实存在
#   - cmake/scripts/HuayanDoctor.cmake  读取本表决定 Qt 是否为必需
#   - CMakePresets.json             为每个 Scope 提供 -DHUAYAN_SCOPE 组合
#
# 本文件只允许出现 set()，不得出现 option() / set(CACHE) / find_package()，
# 以保证 `cmake -P` 脚本模式可以直接 include。
#
# 新增或调整 Scope 时，必须同时更新：
#   1. HUAYAN_SCOPE_LIST
#   2. HUAYAN_SCOPE_PRODUCTS_<scope>
#   3. HUAYAN_SCOPE_QT_USAGE_<scope>
#   4. HUAYAN_SCOPE_FEATURES_<scope>
#   5. CMakePresets.json 中对应的 preset 组合

include_guard(GLOBAL)

set(HUAYAN_SCOPE_TARGETS_MANIFEST_VERSION 2)

set(HUAYAN_SCOPE_LIST
    runtime-minimal
    designer
    desktop-core
    backend-local
    gateway-dev
    full-platform)

# ── Scope → 产品清单 ────────────────────────────────────────────────────────
set(HUAYAN_SCOPE_PRODUCTS_runtime-minimal "runtime")
set(HUAYAN_SCOPE_PRODUCTS_designer "designer")
set(HUAYAN_SCOPE_PRODUCTS_desktop-core "designer;runtime")
set(HUAYAN_SCOPE_PRODUCTS_backend-local "backend")
set(HUAYAN_SCOPE_PRODUCTS_gateway-dev "gateway")
set(HUAYAN_SCOPE_PRODUCTS_full-platform "designer;runtime;backend;gateway")

# ── Scope → Qt 用途策略（required | forbidden | mixed）──────────────────────
set(HUAYAN_SCOPE_QT_USAGE_runtime-minimal "required")
set(HUAYAN_SCOPE_QT_USAGE_designer "required")
set(HUAYAN_SCOPE_QT_USAGE_desktop-core "required")
set(HUAYAN_SCOPE_QT_USAGE_backend-local "forbidden")
set(HUAYAN_SCOPE_QT_USAGE_gateway-dev "forbidden")
set(HUAYAN_SCOPE_QT_USAGE_full-platform "mixed")

# ── 产品 → CMake target（target truth：配置期存在性校验的依据）─────────────
#
# huayan_verify_scope_targets() 在 add_subdirectory() 全部完成后，逐个校验这些
# target 真实存在。任一缺失即判定 Scope 与实际构建图不一致并直接失败，
# 从而保证「Scope 声明什么，构建图就必须产出什么」。
set(HUAYAN_PRODUCT_TARGETS_designer "HuayanDesigner")
set(HUAYAN_PRODUCT_TARGETS_runtime "HuayanRuntime")
set(HUAYAN_PRODUCT_TARGETS_backend
    "hy-service-engineering-project;hy-service-runtime-engine;hy-service-storage-history")
set(HUAYAN_PRODUCT_TARGETS_gateway "hy_gateway;hy_gateway_core")

# ── 产品 → 已安装可执行文件（install-smoke 的依据）─────────────────────────
#
# 仅列出会通过 install(TARGETS ... RUNTIME) 进入 bin/ 的可执行文件。
set(HUAYAN_PRODUCT_EXECUTABLES_designer "HuayanDesigner")
set(HUAYAN_PRODUCT_EXECUTABLES_runtime "HuayanRuntime")
set(HUAYAN_PRODUCT_EXECUTABLES_backend
    "hy-service-engineering-project;hy-service-runtime-engine;hy-service-storage-history")
set(HUAYAN_PRODUCT_EXECUTABLES_gateway "")

# ── 产品 → 已安装库文件（install-smoke 的依据）─────────────────────────────
#
# 仅列出真正产出库文件（SHARED / STATIC）并进入安装树的 target。
# INTERFACE 库（如 hy_gateway_core）只提供头文件与链接传递，不产出任何文件，
# 故不在此列——否则 install-smoke 会去安装树里找一个根本不存在的产物。
#
# 纯库产品必须在这里声明，否则「Scope 声明的产物是否真的进了安装树」无从校验：
# gateway-dev 此前正是因为安装规则被 Qt 门槛挡住，构建出 libhy_gateway.so
# 却只安装了 examples/，而旧 install-smoke 只检查「至少有一个可执行」，
# 对纯库 Scope 直接失去判断力。
set(HUAYAN_PRODUCT_LIBRARIES_designer "")
set(HUAYAN_PRODUCT_LIBRARIES_runtime "")
set(HUAYAN_PRODUCT_LIBRARIES_backend "")
set(HUAYAN_PRODUCT_LIBRARIES_gateway "hy_gateway")

# ── Scope → 特性清单（诊断与报告用）────────────────────────────────────────
set(HUAYAN_SCOPE_FEATURES_runtime-minimal "platform-core;runtime-core")
set(HUAYAN_SCOPE_FEATURES_designer "platform-core;designer-core")
set(HUAYAN_SCOPE_FEATURES_desktop-core "platform-core;designer-core;runtime-core")
set(HUAYAN_SCOPE_FEATURES_backend-local "platform-core;service-skeletons")
set(HUAYAN_SCOPE_FEATURES_gateway-dev "platform-core;gateways")
set(HUAYAN_SCOPE_FEATURES_full-platform
    "platform-core;designer-core;runtime-core;service-skeletons;gateways")
