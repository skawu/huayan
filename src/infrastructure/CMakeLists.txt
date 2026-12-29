add_library(hy_infrastructure INTERFACE)

target_include_directories(hy_infrastructure INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_infrastructure INTERFACE hy_foundation hy_domain)
target_compile_features(hy_infrastructure INTERFACE cxx_std_20)

# 真实库：物理原子提交原语（#2684 R1-R8）。原先被多个目标以绝对路径直接编入各自
# 二进制（services/engineering-project、apps/runtime、apps/designer），违背 DRY 且
# 路径硬编码导致 src/infrastructure 重组即断裂。收进本库后，调用方改为链接本 target。
# 设为 STATIC：内部实现细节，不单独产出 DLL、不进安装树，避免引入额外运行时依赖。
add_library(hy_infrastructure_storage STATIC
    src/storage/PhysicalFileCommit.cpp)
target_include_directories(hy_infrastructure_storage PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_infrastructure_storage PUBLIC
    hy_foundation hy_infrastructure)
target_compile_features(hy_infrastructure_storage PUBLIC cxx_std_20)

# Create-only private backup: Windows explicit creator DACL and readback.
if(WIN32)
    target_link_libraries(hy_infrastructure_storage PRIVATE advapi32)
endif()
