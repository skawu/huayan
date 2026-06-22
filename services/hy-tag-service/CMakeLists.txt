find_package(Qt6 QUIET COMPONENTS HttpServer WebSockets)

if(NOT Qt6_FOUND OR NOT Qt6HttpServer_FOUND OR NOT Qt6WebSockets_FOUND)
    message(STATUS "Skipping hy-tag-service because Qt6::HttpServer or Qt6::WebSockets is not available")
    return()
endif()

add_executable(hy-tag-service
    main.cpp
)

target_link_libraries(hy-tag-service PRIVATE
    hy_tags
    hy_common
    hy_messaging
    Qt6::HttpServer
    Qt6::WebSockets
)

target_compile_features(hy-tag-service PRIVATE cxx_std_20)
target_include_directories(hy-tag-service PRIVATE ${CMAKE_SOURCE_DIR}/src)

install(TARGETS hy-tag-service RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
