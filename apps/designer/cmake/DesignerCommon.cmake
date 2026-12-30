# HuayanDesigner 构建公共定义（路径事实源 + 依赖清单 + 测试封装）
#
# 目的：让 apps/designer 下的每个 CMakeLists.txt 只描述"本目录构建什么"，
# 不再重复罗列跨目录 include 路径与链接库。
# 本文件只定义变量与函数，不产生任何 target 副作用。

include_guard(GLOBAL)

# B1 (P0-G): the release-authority EC verifier (ReleaseAuthorityCrypto.h) is
# header-only OpenSSL. Designer product and test targets compile the SAME
# Producer/Admission sources as the service, so they all need the OpenSSL include
# path + import library. Keep one fact source here instead of ad-hoc per-target
# flags; mirrors src/runtime/CMakeLists.txt.
if(NOT DEFINED OPENSSL_ROOT_DIR AND EXISTS "C:/Qt/Tools/OpenSSLv3/Win_x64")
    set(OPENSSL_ROOT_DIR "C:/Qt/Tools/OpenSSLv3/Win_x64" CACHE PATH "OpenSSL root (local DevTools)" FORCE)
endif()
find_package(OpenSSL REQUIRED)

# ── 目录事实源 ────────────────────────────────────────────────────────────
get_filename_component(HUAYAN_DESIGNER_DIR "${CMAKE_CURRENT_LIST_DIR}/.." ABSOLUTE)
set(HUAYAN_REPO_ROOT "${CMAKE_SOURCE_DIR}")

set(HUAYAN_DESIGNER_SRC_DIR   "${HUAYAN_DESIGNER_DIR}/src")
set(HUAYAN_DESIGNER_QML_DIR   "${HUAYAN_DESIGNER_DIR}/qml")
set(HUAYAN_DESIGNER_TESTS_DIR "${HUAYAN_DESIGNER_DIR}/tests")
set(HUAYAN_DESIGNER_TESTS_QML_DIR "${HUAYAN_DESIGNER_TESTS_DIR}/qml")

set(HUAYAN_SERVICES_PROJECT_SRC_DIR "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-project/src")
set(HUAYAN_SERVICES_ASSET_SRC_DIR   "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-asset/src")

# ── Designer 依赖的 canonical 工程/资产实现（产品与测试共用） ──────────────
set(HUAYAN_DESIGNER_CONTROLLER_SOURCES
    "${HUAYAN_DESIGNER_SRC_DIR}/projectdocumentcontroller.cpp"
    "${HUAYAN_DESIGNER_SRC_DIR}/projectdocumentcontroller.h"
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}/ProjectRepository.cpp"
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}/LegacyProjectConverter.cpp"

    "${HUAYAN_SERVICES_ASSET_SRC_DIR}/AssetRepository.cpp"
)

# 产品与测试都要嵌入的 QML 资源
set(HUAYAN_DESIGNER_QRC_RESOURCES
    "${HUAYAN_REPO_ROOT}/resources.qrc"
    "${HUAYAN_DESIGNER_QML_DIR}/shell/designer_shell.qrc"
)

# 产品目标需要额外编入的工程/资产服务实现（离线模式直接编译进二进制）
set(HUAYAN_DESIGNER_SERVICE_SOURCES
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}/ProjectServiceImpl.cpp"
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}/ProjectServiceImpl.h"
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}/ProjectRepository.cpp"
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}/LegacyProjectConverter.cpp"

    "${HUAYAN_SERVICES_ASSET_SRC_DIR}/AssetServiceImpl.cpp"
    "${HUAYAN_SERVICES_ASSET_SRC_DIR}/AssetServiceImpl.h"
    "${HUAYAN_SERVICES_ASSET_SRC_DIR}/AssetRepository.cpp"
)

set(HUAYAN_DESIGNER_INCLUDE_DIRS
    "${HUAYAN_DESIGNER_SRC_DIR}"
    "${HUAYAN_SERVICES_PROJECT_SRC_DIR}"
    "${HUAYAN_SERVICES_ASSET_SRC_DIR}"
    "${HUAYAN_REPO_ROOT}/src/application/include"
    "${HUAYAN_REPO_ROOT}/src/common"
    "${HUAYAN_REPO_ROOT}/src/domain/include"
    "${HUAYAN_REPO_ROOT}/src/foundation/include"
    "${HUAYAN_REPO_ROOT}/src/infrastructure/include"
    # LegacyProjectConverter（#960）经 RapidJSON DOM 解析 legacy 输入
    "${HUAYAN_REPO_ROOT}/depends/rapidjson/include"
    # B1 (P0-G): publishFormalPackage 直接编入 engineering-package 产物源，测试目标需同路径
    "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-package/src"
    "${CMAKE_BINARY_DIR}/src/common"
    "${CMAKE_BINARY_DIR}"
    # B1: header-only EC verifier + Producer/Admission sources need OpenSSL headers.
    "${OPENSSL_INCLUDE_DIR}"
)

set(HUAYAN_DESIGNER_QT_COMPONENTS
    Qt6::Core
    Qt6::Quick
    Qt6::Qml
    Qt6::QuickControls2
    Qt6::QuickLayouts
)

set(HUAYAN_DESIGNER_DOMAIN_LIBS
    HuayanShared
    hy_application hy_domain hy_infrastructure hy_foundation
    hy_infrastructure_storage
)

# B1 (P0-G): publishFormalPackage 直接编入 engineering-package 产物源，测试目标需编入
# 同一组源（服务以可执行文件形态发布，无独立链接库）。
set(HUAYAN_DESIGNER_ENGINEERING_PACKAGE_SOURCES
    "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-package/src/ReleaseAuthority.cpp"
    "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-package/src/FormalRuntimePackageProducer.cpp"
    "${HUAYAN_REPO_ROOT}/services/hy-service-engineering-package/src/ReleaseBaselineFreeze.cpp"
)

# ── 测试封装 ──────────────────────────────────────────────────────────────

# huayan_designer_test_common(<target>)
# 统一补齐 Designer 测试目标的 include / 链接 / C++20 / 源根定义。
function(huayan_designer_test_common target)
    target_include_directories(${target} PRIVATE ${HUAYAN_DESIGNER_INCLUDE_DIRS})
    target_link_libraries(${target} PRIVATE
        ${HUAYAN_DESIGNER_QT_COMPONENTS} ${HUAYAN_DESIGNER_DOMAIN_LIBS}
        hy_runtime_package_native
        OpenSSL::Crypto)
    target_compile_features(${target} PRIVATE cxx_std_20)
    target_compile_definitions(${target} PRIVATE
        HUAYAN_SOURCE_ROOT="${HUAYAN_REPO_ROOT}")
endfunction()

# Test-only object targets: compile and moc the shared engineering authority once
# per configuration/toolchain, but link the actual objects into every test exe.
# QRC is separate so pure-C++ tests do not gain the production QML resources.
function(huayan_designer_create_test_objects)
    add_library(HuayanDesignerTestAuthority OBJECT
        ${HUAYAN_DESIGNER_CONTROLLER_SOURCES}
        ${HUAYAN_DESIGNER_ENGINEERING_PACKAGE_SOURCES})
    huayan_designer_test_common(HuayanDesignerTestAuthority)
    add_library(HuayanDesignerTestQmlResources OBJECT
        ${HUAYAN_DESIGNER_QRC_RESOURCES})
    huayan_designer_test_common(HuayanDesignerTestQmlResources)
    target_link_libraries(HuayanDesignerTestQmlResources PRIVATE Qt6::Test)
endfunction()

# huayan_designer_add_qml_test(<Suffix> <main.cpp> [EXTRA_SOURCES...])
#
# 命名规则：target = HuayanDesigner<Suffix>，CTest = Designer.Shell.<Suffix>，
# 以 offscreen 平台运行（不抢真实桌面）。自动带上 canonical controller 源码
# 与产品 QML 资源，因此测试驱动的是真实持久化 Authority 与真实 QML。
function(huayan_designer_create_qml_test _suffix _main_src)
    set(_target "HuayanDesigner${_suffix}")
    add_executable(${_target}
        "${HUAYAN_DESIGNER_TESTS_QML_DIR}/${_main_src}"
        ${ARGN}
        $<TARGET_OBJECTS:HuayanDesignerTestAuthority>
        $<TARGET_OBJECTS:HuayanDesignerTestQmlResources>
    )
    huayan_designer_test_common(${_target})
    target_link_libraries(${_target} PRIVATE Qt6::Test)
endfunction()

# Register the same executable more than once without duplicating resources or
# changing its real Qt/OpenSSL environment. ARGN is the per-test command line.
function(huayan_designer_register_qml_test _suffix _target)
    add_test(NAME Designer.Shell.${_suffix}
        COMMAND ${_target} ${ARGN}
        WORKING_DIRECTORY "${HUAYAN_DESIGNER_TESTS_QML_DIR}")
    # QML tests that load the production Shell (HyDesignerApp.qml) need the Qt
    # SDK's QML import tree (QtQuick.Controls/Layouts/Shapes/Dialogs). The test
    # exe lives in build/.../bin, which has no sibling qml/, so offscreen runs
    # failed to resolve those modules. Point QML2_IMPORT_PATH at the Qt kit's
    # qml/ dir derived from Qt6::Core's location — no hardcoded drive/path.
    # Qt6Test.dll / platform plugins live in the Qt kit's bin dir; make the ctest
    # environment self-contained so real-event QTest runs don't depend on the
    # caller's PATH (0xC0000135 otherwise).
    set_tests_properties(Designer.Shell.${_suffix} PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QML2_IMPORT_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../qml;QML_IMPORT_PATH=$<TARGET_FILE_DIR:Qt6::Core>/../qml")
    # Prepend the selected Qt kit instead of replacing PATH: OpenSSL and the
    # compiler runtime also need their existing loader search paths.
    if(WIN32)
        set_property(TEST Designer.Shell.${_suffix} APPEND PROPERTY
            ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>")
        if(OPENSSL_ROOT_DIR AND EXISTS "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll")
            # Expose only the exact runtime DLL, not the whole OpenSSL toolchain
            # bin directory: MSYS2 UCRT64 also ships competing MinGW C++ runtime
            # DLLs which must not shadow the compiler runtime selected by Qt.
            set(_crypto_dir "${CMAKE_BINARY_DIR}/designer-test-openssl")
            file(MAKE_DIRECTORY "${_crypto_dir}")
            configure_file("${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                           "${_crypto_dir}/libcrypto-3-x64.dll" COPYONLY)
            set_property(TEST Designer.Shell.${_suffix} APPEND PROPERTY
                ENVIRONMENT_MODIFICATION "PATH=path_list_prepend:${_crypto_dir}")
        endif()
    endif()
endfunction()

function(huayan_designer_add_qml_test _suffix _main_src)
    huayan_designer_create_qml_test(${_suffix} ${_main_src} ${ARGN})
    huayan_designer_register_qml_test(${_suffix} HuayanDesigner${_suffix})
endfunction()

# huayan_designer_add_unit_test(<Suffix> <main.cpp> [TIMEOUT <sec>])
#
# 纯 C++ 单元/契约测试：不加载 QML，不需要 offscreen 平台。
# target = HuayanDesigner<Suffix>，CTest = Designer.Persistence.<Suffix>。
function(huayan_designer_add_unit_test _suffix _main_src)
    cmake_parse_arguments(_arg "" "TIMEOUT" "" ${ARGN})
    set(_target "HuayanDesigner${_suffix}")
    add_executable(${_target}
        "${HUAYAN_DESIGNER_TESTS_DIR}/${_main_src}"
        $<TARGET_OBJECTS:HuayanDesignerTestAuthority>
    )
    huayan_designer_test_common(${_target})
    # 与 QML 测试宏一致暴露源码根：纯 C++ 测试可读取随仓库提供的 canonical 样例做实证。
    target_compile_definitions(${_target} PRIVATE HUAYAN_SOURCE_ROOT="${HUAYAN_REPO_ROOT}")
    add_test(NAME Designer.Persistence.${_suffix} COMMAND ${_target})
    if(_arg_TIMEOUT)
        set_tests_properties(Designer.Persistence.${_suffix} PROPERTIES
            TIMEOUT ${_arg_TIMEOUT})
    endif()
endfunction()
