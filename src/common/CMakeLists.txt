add_library(HuayanShared ${HUAYAN_LIB_TYPE}
    ../contracts/services/ibindingengine.h
    ../contracts/services/iactionexecutor.h
    ../contracts/services/iauthservice.h
    core/validation/ProjectValidator.cpp
    core/validation/ProjectValidator.h
    core/project/deploymentprofile.cpp
    core/project/deploymentprofile.h
    core/project/actionmodel.cpp
    core/project/actionmodel.h
    core/project/bindingmodel.cpp
    core/project/bindingmodel.h
    core/project/datasourcenode.cpp
    core/project/datasourcenode.h
    core/metadata/componentmetadata.cpp
    core/metadata/componentmetadata.h
    core/services/itagservice.cpp
    core/services/itagservice.h
    core/services/mocktagservice.cpp
    core/services/mocktagservice.h
    core/services/runtimedatabridge.cpp
    core/services/runtimedatabridge.h
    core/services/statictagservice.cpp
    core/services/statictagservice_runtime_state.cpp
    core/services/statictagservice.h
    core/services/tagservicefactory.cpp
    core/services/tagservicefactory.h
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
    core/project/projectmodel.cpp
    core/project/projectmodel.h
    core/project/projectdocument.cpp
    core/project/projectdocument.h
    core/project/projectfilereader.cpp
    core/project/projectfilereader.h
    core/project/pagemodel.cpp
    core/project/pagemodel.h
    core/project/projecttagmodel.cpp
    core/project/projecttagmodel.h
    core/project/widgetinstancemodel.cpp
    core/project/widgetinstancemodel.h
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
)

target_compile_definitions(HuayanShared PRIVATE SPDLOG_HEADER_ONLY)
