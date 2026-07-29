set(HISTORY_SOURCES
    src/main.cpp
    src/schema_wiring.cpp
    src/HistoryRepository.cpp
    src/HistoryServiceImpl.cpp
)

add_executable(hy-service-storage-history ${HISTORY_SOURCES})
target_include_directories(hy-service-storage-history PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
target_compile_features(hy-service-storage-history PRIVATE cxx_std_20)
target_link_libraries(hy-service-storage-history PRIVATE hy_foundation)
install(TARGETS hy-service-storage-history RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-storage-history)
endif()

if(HUAYAN_BUILD_TESTS)
  add_executable(test_history_service tests/unit/test_HistoryService.cpp
      src/HistoryRepository.cpp src/HistoryServiceImpl.cpp)
  target_include_directories(test_history_service PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_history_service PRIVATE cxx_std_20)
  add_test(NAME test_history_service COMMAND test_history_service)
endif()

# ── schema 接线自检（T6-4）─────────────────────────────
if(HUAYAN_BUILD_TESTS)
    add_executable(test_storage_history_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_storage_history_schema_wiring PRIVATE src)
    target_link_libraries(test_storage_history_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_storage_history_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_storage_history_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_storage_history_schema_wiring
        COMMAND test_storage_history_schema_wiring
    )
endif()
