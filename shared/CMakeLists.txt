# 共享库
add_library(HuayanShared STATIC
    core/project/actionmodel.cpp
    core/project/actionmodel.h
    core/project/bindingmodel.cpp
    core/project/bindingmodel.h
    core/metadata/componentmetadata.cpp
    core/metadata/componentmetadata.h
    core/services/itagservice.cpp
    core/services/itagservice.h
    core/services/mocktagservice.cpp
    core/services/mocktagservice.h
    core/services/statictagservice.cpp
    core/services/statictagservice.h
    core/services/tagservicefactory.cpp
    core/services/tagservicefactory.h
    core/services/ialarmservice.h
    core/services/ihistoryservice.h
    core/services/iauthservice.h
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
)

# 包含目录
target_include_directories(HuayanShared
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/components
    ${CMAKE_CURRENT_SOURCE_DIR}/models
    ${CMAKE_CURRENT_SOURCE_DIR}/themes
    ${CMAKE_CURRENT_SOURCE_DIR}/utils
)

# 链接Qt库
target_link_libraries(HuayanShared
    PUBLIC
    Qt6::Core
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Network
    Qt6::Sql
    Qt6::Charts
)
