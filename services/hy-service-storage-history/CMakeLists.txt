set(HISTORY_SOURCES
    src/main.cpp
    src/HistoryRepository.cpp
    src/HistoryServiceImpl.cpp
)

add_executable(hy-service-storage-history ${HISTORY_SOURCES})
target_include_directories(hy-service-storage-history PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
target_compile_features(hy-service-storage-history PRIVATE cxx_std_20)
target_link_libraries(hy-service-storage-history PRIVATE hy_foundation)
install(TARGETS hy-service-storage-history RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-storage-history)

if(HUAYAN_BUILD_TESTS)
  add_executable(test_history_service tests/unit/test_HistoryService.cpp
      src/HistoryRepository.cpp src/HistoryServiceImpl.cpp)
  target_include_directories(test_history_service PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_history_service PRIVATE cxx_std_20)
  add_test(NAME test_history_service COMMAND test_history_service)
endif()
