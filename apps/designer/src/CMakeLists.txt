# HuayanDesigner 产品可执行目标
#
# 只描述本目录（含直接复用 services/ 实现）的构建内容；跨目录路径与依赖清单
# 由 cmake/DesignerCommon.cmake 统一提供。

# ── HuayanDesigner（工程 IDE 主程序） ──
qt_add_executable(HuayanDesigner
    main.cpp
    hydesignerappearance.h
    projectdocumentcontroller.cpp
    projectdocumentcontroller.h
    hylocaldiagnosticmodel.h
    # P0-F1：正式发布复用唯一原生权威 + 正式 Producer（与 service/CLI 同源，不分叉）。
    ../../../src/runtime/runtime_native/RuntimePackageAdmission.cpp
    ../../../src/runtime/runtime_native/RuntimePackageIntegrity.cpp
    ../../../services/hy-service-engineering-package/src/FormalRuntimePackageProducer.cpp
    ../../../services/hy-service-engineering-package/src/ReleaseBaselineFreeze.cpp
    ../../../services/hy-service-engineering-package/src/ReleaseAuthority.cpp
    editor/DeviceModelEditorController.cpp
    editor/DeviceModelEditorController.h
    canvas/CanvasController.cpp
    canvas/CanvasController.h
    online/MqttConnectionManager.cpp
    online/MqttConnectionManager.h
    online/OnlineConfigManager.cpp
    online/OnlineConfigManager.h
    ${HUAYAN_DESIGNER_SERVICE_SOURCES}
    ${HUAYAN_DESIGNER_QRC_RESOURCES}
    "${HUAYAN_DESIGNER_DIR}/app_icon.rc"
)

# Limited R4 A0 engineering candidate. Never replace the default product entry.
option(HUAYAN_DESIGNER_CANVAS_A0 "Build the limited canvas-centered A0 candidate" OFF)
if(HUAYAN_DESIGNER_CANVAS_A0)
    target_sources(HuayanDesigner PRIVATE
        "${HUAYAN_DESIGNER_QML_DIR}/shell/canvas_a0.qrc")
    target_compile_definitions(HuayanDesigner PRIVATE HUAYAN_DESIGNER_CANVAS_A0=1)
endif()

target_include_directories(HuayanDesigner PRIVATE
    ${HUAYAN_DESIGNER_INCLUDE_DIRS}
    ${CMAKE_SOURCE_DIR}/src/runtime
    ${CMAKE_SOURCE_DIR}/services/hy-service-engineering-package/src
    # Generated at configure time by cmake/HuayanReleaseTrustAnchors.cmake. Designer
    # compiles runtime_native/RuntimePackageAdmission.cpp directly (verify-only), so
    # it needs the embedded PUBLIC anchors + trust-domain identity too.
    ${HUAYAN_TRUST_ANCHOR_DIR})
# G1.1: ship a bundled canonical schema so a normal user can publish without manually
# setting HUAYAN_SCHEMA_DIR (the producer's freeze reads it via SchemaRegistry default).
target_compile_definitions(HuayanDesigner PRIVATE
    HUAYAN_DEFAULT_SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")

set_target_properties(HuayanDesigner PROPERTIES
    WIN32_EXECUTABLE TRUE
)

target_compile_definitions(HuayanDesigner PRIVATE
    HUAYAN_PRODUCT_VERSION=\"${HUAYAN_PRODUCT_VERSION}\")

target_link_libraries(HuayanDesigner PRIVATE
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::QuickTemplates2
    Qt6::QuickLayouts
    Qt6::QuickDialogs2
    Qt6::Network
    HuayanShared
    huayan_iec61499_model
    # #1020：Designer tag 后端经 canonical store + TagServiceAdapter(src/common)
    hy_tagstore
    # 物理原子提交原语已收进 hy_infrastructure_storage 真实库（见 src/infrastructure/CMakeLists.txt）。
    hy_infrastructure_storage
    # B1 (P0-G): EC release-authority verification (verify-only, PUBLIC key embedded).
    OpenSSL::Crypto
)

install(TARGETS HuayanDesigner
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    BUNDLE DESTINATION .
)

# B1 (P0-G): OpenSSL is dynamically linked for EC release-authority verification.
# Ship libcrypto next to the Designer exe so the verify-only publish publish path loads.
if(OpenSSL_FOUND AND EXISTS "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll")
    add_custom_command(TARGET HuayanDesigner POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
                "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
                "$<TARGET_FILE_DIR:HuayanDesigner>/libcrypto-3-x64.dll"
        COMMENT "Copying OpenSSL libcrypto DLL next to HuayanDesigner")
    install(FILES "${OPENSSL_ROOT_DIR}/bin/libcrypto-3-x64.dll"
            DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()

# ── HuayanPrototypeReview（原型评审专用入口） ──
# 仍需产品 QML 依赖（HyPrototypeReviewApp.qml 导入 ../components 与 runtime/qml/app），
# 因此同时链接产品 resources.qrc 与原型专用 qml/prototype_review.qrc。
if(HUAYAN_PROTOTYPE_REVIEW)
    qt_add_executable(HuayanPrototypeReview
        prototype_review_main.cpp
        "${HUAYAN_REPO_ROOT}/resources.qrc"
        "${HUAYAN_DESIGNER_QML_DIR}/prototype_review.qrc"
        "${HUAYAN_DESIGNER_DIR}/app_icon.rc"
    )
    target_include_directories(HuayanPrototypeReview PRIVATE
        ${HUAYAN_DESIGNER_SRC_DIR}
    )
    target_link_libraries(HuayanPrototypeReview PRIVATE
        Qt6::Core
        Qt6::Quick
        Qt6::QuickControls2
        Qt6::QuickTemplates2
        Qt6::QuickLayouts
    )
    # #2825 ②：版本唯一权威（构建期 HUAYAN_PRODUCT_VERSION），与 HuayanDesigner/HuayanRuntime
    # 一致，不得在该入口内硬编码版本字面量。
    target_compile_definitions(HuayanPrototypeReview PRIVATE
        HUAYAN_PRODUCT_VERSION=\"${HUAYAN_PRODUCT_VERSION}\")
    set_target_properties(HuayanPrototypeReview PROPERTIES
        WIN32_EXECUTABLE TRUE
    )
    install(TARGETS HuayanPrototypeReview
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
        BUNDLE DESTINATION .
    )
endif()
