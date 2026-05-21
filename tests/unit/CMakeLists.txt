# Huayan Unit Tests
#
# Tests use Qt6::Test and link against the shared Huayan core library.

find_package(Qt6 REQUIRED COMPONENTS Test)

function(huayan_add_unit_test target source)
    add_executable(${target}
        ${source}
    )
    target_link_libraries(${target}
        PRIVATE
        HuayanShared
        Qt6::Test
    )
    target_include_directories(${target}
        PRIVATE
        ${CMAKE_SOURCE_DIR}/shared
    )
    add_test(NAME ${target}
        COMMAND ${target}
    )
    set_tests_properties(${target}
        PROPERTIES
        ENVIRONMENT "QT_QPA_PLATFORM=offscreen"
    )
endfunction()

huayan_add_unit_test(test_runtimedatabridge test_runtimedatabridge.cpp)
huayan_add_unit_test(test_bindingengine test_bindingengine.cpp)
set(TEST_PROJECTFILEREADER_MOC test_projectfilereader.moc)
qt6_generate_moc(test_projectfilereader.cpp ${TEST_PROJECTFILEREADER_MOC})
set_source_files_properties(test_projectfilereader.cpp PROPERTIES SKIP_AUTOMOC ON)
huayan_add_unit_test(test_projectfilereader test_projectfilereader.cpp ${TEST_PROJECTFILEREADER_MOC})
huayan_add_unit_test(test_statictagservice test_statictagservice.cpp)
huayan_add_unit_test(test_actionexecutor test_actionexecutor.cpp)
huayan_add_unit_test(test_datasourcenode test_datasourcenode.cpp)
huayan_add_unit_test(test_tagquality test_tagquality.cpp)
huayan_add_unit_test(test_modbusadapter test_modbusadapter.cpp)
