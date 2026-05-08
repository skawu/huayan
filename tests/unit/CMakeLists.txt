# ── Huayan Unit Tests (V1.1 Model-Driven) ─────────────────────
#
# 单元测试使用 Qt6::Test 框架，链接 HuayanShared 静态库。

# 查找 Qt Test 组件
find_package(Qt6 REQUIRED COMPONENTS Test)

# ── test_runtimedatabridge ────────────────────────────────────
add_executable(test_runtimedatabridge
    test_runtimedatabridge.cpp
)
target_link_libraries(test_runtimedatabridge
    PRIVATE
    HuayanShared
    Qt6::Test
)
target_include_directories(test_runtimedatabridge
    PRIVATE
    ${CMAKE_SOURCE_DIR}/shared
)
add_test(NAME test_runtimedatabridge
    COMMAND test_runtimedatabridge
)

# ── test_bindingengine ────────────────────────────────────────
add_executable(test_bindingengine
    test_bindingengine.cpp
)
target_link_libraries(test_bindingengine
    PRIVATE
    HuayanShared
    Qt6::Test
)
target_include_directories(test_bindingengine
    PRIVATE
    ${CMAKE_SOURCE_DIR}/shared
)
add_test(NAME test_bindingengine
    COMMAND test_bindingengine
)
