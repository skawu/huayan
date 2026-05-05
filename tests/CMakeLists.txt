qt_add_executable(HuayanTestProjectFileReader
    unit/test_projectfilereader.cpp
)

target_link_libraries(HuayanTestProjectFileReader PRIVATE
    Qt6::Core
    Qt6::Test
    HuayanShared
)

add_test(NAME HuayanTestProjectFileReader COMMAND HuayanTestProjectFileReader)
set_tests_properties(HuayanTestProjectFileReader PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(HuayanTestStaticTagService
    unit/test_statictagservice.cpp
)

target_link_libraries(HuayanTestStaticTagService PRIVATE
    Qt6::Core
    Qt6::Test
    HuayanShared
)

add_test(NAME HuayanTestStaticTagService COMMAND HuayanTestStaticTagService)
set_tests_properties(HuayanTestStaticTagService PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)

qt_add_executable(HuayanTestRuntimeDataBridge
    unit/test_runtimedatabridge.cpp
)

target_link_libraries(HuayanTestRuntimeDataBridge PRIVATE
    Qt6::Core
    Qt6::Test
    HuayanShared
)

add_test(NAME HuayanTestRuntimeDataBridge COMMAND HuayanTestRuntimeDataBridge)
set_tests_properties(HuayanTestRuntimeDataBridge PROPERTIES
    ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
)
