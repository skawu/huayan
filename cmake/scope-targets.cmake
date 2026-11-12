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
#   5. HUAYAN_SCOPE_REQUIRED_TEST_LABELS_<scope>
#   6. CMakePresets.json 中对应的 preset 组合

include_guard(GLOBAL)

set(HUAYAN_SCOPE_TARGETS_MANIFEST_VERSION 3)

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
# 注：仅纳入「始终随 HUAYAN_BUILD_SERVICE_SKELETONS 构建」的 10 个服务。
# 3 个协议适配器（modbus/mqtt/opcua）受各自协议开关门控，不在 backend-local 等
# Scope 默认构建图中，故不列入；若某 Scope 显式开启协议开关，它们会额外产出但
# 不在此事实源内（属可控例外，不改变门禁正确性）。
set(HUAYAN_PRODUCT_TARGETS_backend
    "hy-service-engineering-project;hy-service-engineering-asset;hy-service-engineering-package;hy-service-engineering-deployment;hy-service-engineering-release;hy-service-governance-version;hy-service-runtime-engine;hy-service-runtime-binding;hy-service-runtime-monitor;hy-service-storage-history")
set(HUAYAN_PRODUCT_TARGETS_gateway "hy_gateway;hy_gateway_core")

# ── 产品 → 已安装可执行文件（install-smoke 的依据）─────────────────────────
#
# 仅列出会通过 install(TARGETS ... RUNTIME) 进入 bin/ 的可执行文件。
set(HUAYAN_PRODUCT_EXECUTABLES_designer "HuayanDesigner")
set(HUAYAN_PRODUCT_EXECUTABLES_runtime "HuayanRuntime")
set(HUAYAN_PRODUCT_EXECUTABLES_backend
    "hy-service-engineering-project;hy-service-engineering-asset;hy-service-engineering-package;hy-service-engineering-deployment;hy-service-engineering-release;hy-service-governance-version;hy-service-runtime-engine;hy-service-runtime-binding;hy-service-runtime-monitor;hy-service-storage-history")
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

# ── Scope → 必需 CTest 标签（零测试守卫的依据）──────────────────────────────
#
# #1194 的实质缺陷是：旧编排器按 `ctest -L <label>` 分阶段跑测试，而仓库里没有
# 任何测试设过 LABELS，于是每个阶段都匹配 0 个用例并静默通过。补齐标签之后，
# 还必须有一道守卫禁止「匹配 0 个用例也算通过」，否则同类假绿会换个形式复发。
#
# 这里声明的是**每个 Scope 必须真实存在的层级**，由 huayan_stage_test_inventory()
# 在 configure 之后逐条核验；声明了却匹配 0 个用例，即判定构建图与事实源漂移。
#
# 声明依据（全部取自根 CMakeLists.txt 的实际门控与本地实测，不是估计值）：
#   - unit      tests/v0_2(3) + tests/assets(1) 受 HUAYAN_BUILD_PLATFORM_CORE 门控，
#               而 6 个 Scope 的特性清单**都**含 platform-core，故对所有 Scope 恒成立。
#   - boundary  huayan_register_source_gates() 在 HUAYAN_BUILD_TESTS 下无条件注册，
#               对所有 Scope 恒成立。
#   - contract  契约用例全部定义在 services/**，受 HUAYAN_BUILD_SERVICE_SKELETONS
#               门控，故仅 backend-local 与 full-platform 具备。
#   - integration tests/gateways 受 HUAYAN_BUILD_GATEWAYS 门控，故仅 gateway-dev
#               与 full-platform 具备。
#
# 两个反面教材，改动前请务必读懂：
#   1. 不得把 contract 无差别列为所有 Scope 的必需标签。runtime-minimal /
#      designer / desktop-core / gateway-dev 根本不构建 services/，
#      那样会把守卫变成误杀 18 个 CI cell 中 12 个的假门禁。
#   2. 不得改用「contract+integration+boundary+smoke 合计 > 0」这类聚合条件。
#      boundary 对每个 Scope 恒 >= 1，该合计永远为真，等于没有门禁。
#
# Qt Scope（runtime-minimal / designer / desktop-core）需要 Qt 才能配置，
# 其 integration / smoke 的实际注册数以 CI 实跑清点为准；在取得实测证据之前
# 只声明可证的 unit 与 boundary——宁可少声明，也不做无据断言。
set(HUAYAN_SCOPE_REQUIRED_TEST_LABELS_runtime-minimal "unit;boundary")
set(HUAYAN_SCOPE_REQUIRED_TEST_LABELS_designer "unit;boundary")
set(HUAYAN_SCOPE_REQUIRED_TEST_LABELS_desktop-core "unit;boundary")
set(HUAYAN_SCOPE_REQUIRED_TEST_LABELS_backend-local "unit;contract;boundary")
set(HUAYAN_SCOPE_REQUIRED_TEST_LABELS_gateway-dev "unit;integration;boundary")
set(HUAYAN_SCOPE_REQUIRED_TEST_LABELS_full-platform "unit;contract;integration;boundary")
