# IEC 61499 功能块类型模型库
#
# 提供 IEC 61499 Level 1 类型定义、接口和基础引擎，
# 供 Runtime 和 Designer 共用。
#
# 依赖：
#   - Qt6::Core（QObject, QJsonObject, QVariant 等）

add_library(huayan_iec61499_model ${HUAYAN_LIB_TYPE}
    Connection.h
    DeviceModel.h
    ECCEngine.h
    FBTypeDefinition.h
    FBTypeDefinition.cpp
    CompositeFBTypeDefinition.h
    CompositeFBTypeDefinition.cpp
    ECCEngine.cpp
    FBTypeRegistry.h
    FBTypeRegistry.cpp
    FBNetworkOps.h
    FBNetworkOps.cpp
    FBPort.h
    FbTypes.h
    FunctionBlock.h
    FunctionBlock.cpp
    Serializer.h
    Serializer.cpp
    SIFBRegistry.h
    SIFBRegistry.cpp
    adapter/ProjectDocumentModelAdapter.h
    adapter/ProjectDocumentModelAdapter.cpp
    iec61499_types.cpp
    blocks/AIBlock.h
    blocks/AIBlock.cpp
    blocks/AOBlock.h
    blocks/AOBlock.cpp
    blocks/DIBlock.h
    blocks/DIBlock.cpp
    blocks/DOBlock.h
    blocks/DOBlock.cpp
    blocks/BlockRegistryInit.cpp
    blocks/PIDBlock.h
    blocks/PIDBlock.cpp
    validator/validation_result.h
    validator/IModelValidator.h
    validator/DefaultModelValidator.h
    validator/DefaultModelValidator.cpp
    validator/connection_type_check.h
    validator/connection_type_check.cpp
    validator/unconnected_input_check.h
    validator/unconnected_input_check.cpp
    validator/dangling_output_check.h
    validator/dangling_output_check.cpp
    validator/cycle_detection.h
    validator/cycle_detection.cpp
    validator/composite_port_check.h
    validator/composite_port_check.cpp
    validator/sifb_config_check.h
    validator/sifb_config_check.cpp
    validator/name_uniqueness_check.h
    validator/name_uniqueness_check.cpp
    validator/validator.h
    validator/validator.cpp
)

include(GenerateExportHeader)
# AT3：生成导出宏头，供跨 DLL 边界消费的 QObject 类（功能块/SIFB/Block 等）标注
generate_export_header(huayan_iec61499_model
    BASE_NAME huayan_iec61499_model
    EXPORT_FILE_NAME huayan_iec61499_model_export.h
)
target_sources(huayan_iec61499_model PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/huayan_iec61499_model_export.h)
# CMake's WINDOWS_EXPORT_ALL_SYMBOLS is MS-compatible toolchain only.
# GNU ld disables its automatic export once any symbol has dllexport;
# retain the same DLL ABI for the unannotated C++ consumers under MinGW.
if(MINGW AND BUILD_SHARED_LIBS)
    target_link_options(huayan_iec61499_model PRIVATE "LINKER:--export-all-symbols")
endif()


target_include_directories(huayan_iec61499_model
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}
    PRIVATE
    ${CMAKE_SOURCE_DIR}/src/common
)

target_link_libraries(huayan_iec61499_model
    PUBLIC
    Qt6::Core
    HuayanShared
)

# ── CLI 工具: huayan_model_validator ─────────────────────────

add_executable(huayan_model_validator
    validator/main.cpp
)

target_link_libraries(huayan_model_validator
    PRIVATE
    huayan_iec61499_model
)
