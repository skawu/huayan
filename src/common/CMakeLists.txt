add_library(HuayanShared ${HUAYAN_LIB_TYPE}
    ../contracts/services/ibindingengine.h
    ../contracts/services/iactionexecutor.h
    ../contracts/services/iauthservice.h
    core/widgets/actionmodel.cpp
    core/widgets/actionmodel.h
    core/widgets/bindingmodel.cpp
    core/widgets/bindingmodel.h
    core/metadata/componentmetadata.cpp
    core/metadata/componentmetadata.h
    core/services/itagservice.cpp
    core/services/itagservice.h
    # #1020：legacy MockTagService/StaticTagService/TagServiceFactory 已随消费方
    # 全量迁移到 canonical TagServiceAdapter + hy_tagstore 而删除(源文件与构建
    # 条目一并移除);ITagService 的唯一实现即 TagServiceAdapter。
    core/services/runtimedatabridge.cpp
    core/services/runtimedatabridge.h
    core/services/TagServiceAdapter.cpp
    core/services/TagServiceAdapter.h
    ../contracts/services/ibindingengine.h
    ../contracts/services/iactionexecutor.h
    core/services/iprotocoladapter.cpp
    core/services/iprotocoladapter.h
    core/services/datasourcemanager.cpp
    core/services/datasourcemanager.h
    core/services/ialarmservice.h
    core/services/ihistoryservice.h
    core/services/iauthservice.h
    core/services/impl/bindingengine.cpp
    core/services/impl/bindingengine.h
    core/services/impl/mockprotocoladapter.cpp
    core/services/impl/mockprotocoladapter.h
    core/services/impl/alarmservice.cpp
    core/services/impl/alarmservice.h
    core/services/impl/memorytrendservice.cpp
    core/services/impl/memorytrendservice.h
    core/services/impl/historyservice.cpp
    core/services/impl/historyservice.h
    core/widgets/widgetinstancemodel.cpp
    core/widgets/widgetinstancemodel.h
    core/widgets/widgetmeta.cpp
    core/widgets/widgetmeta.h
    core/widgets/widgetmetaregistry.cpp
    core/widgets/widgetmetaregistry.h
    core/widgets/widgetfactory.cpp
    core/widgets/widgetfactory.h
    core/audit/RuntimeAuditLog.cpp
    core/audit/RuntimeAuditLog.h
)

include(GenerateExportHeader)
# AT1/AT3：生成导出宏头文件，供跨 DLL 边界消费的 QObject 类逐类标注
# （MSVC 下 WINDOWS_EXPORT_ALL_SYMBOLS 无法导出 QObject 的 staticMetaObject，
#  非 QObject 类仍由 WINDOWS_EXPORT_ALL_SYMBOLS 自动导出）。
generate_export_header(HuayanShared
    BASE_NAME huayanshared
    EXPORT_FILE_NAME huayanshared_export.h
)
target_sources(HuayanShared PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/huayanshared_export.h)
# CMake's WINDOWS_EXPORT_ALL_SYMBOLS is MS-compatible toolchain only.
# GNU ld disables its automatic export once any symbol has dllexport;
# retain the same DLL ABI for the unannotated C++ consumers under MinGW.
if(MINGW AND BUILD_SHARED_LIBS)
    target_link_options(HuayanShared PRIVATE "LINKER:--export-all-symbols")
endif()


# 共享库只暴露正式根目录，已退役的 components/models/themes/utils 目录不再保留。
target_include_directories(HuayanShared
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/..
    ${CMAKE_CURRENT_BINARY_DIR}
)

if(HUAYAN_BUILD_MODBUS)
    target_sources(HuayanShared
        PRIVATE
        core/services/impl/modbusadapter.cpp
        core/services/impl/modbusadapter.h
        core/services/impl/modbusclient.cpp
        core/services/impl/modbusclient.h
    )
    target_link_libraries(HuayanShared PUBLIC libmodbus)
    target_compile_definitions(HuayanShared PUBLIC HUAYAN_BUILD_MODBUS=1)
endif()

# ── spdlog (header-only structured logging) ─────────────────────
# 统一走集中解析器：默认消费 depends/spdlog 子模块（锁文件 v1.17.0），
# 不再无条件联网 FetchContent。解析器内部已做 Qt autogen 隔离，
# 因此在本目录（AUTOMOC=ON）调用不会污染 spdlog 目标。
include(${CMAKE_SOURCE_DIR}/cmake/dependencies/Spdlog.cmake)
huayan_resolve_spdlog()

target_link_libraries(HuayanShared
    PUBLIC
    Qt6::Core
    HuayanI18n
    spdlog::spdlog_header_only
    hy_infrastructure
    hy_domain
    hy_application
)

target_compile_definitions(HuayanShared PRIVATE SPDLOG_HEADER_ONLY)
