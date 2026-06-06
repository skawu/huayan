# Huayan SDK examples
enable_language(CXX)

add_executable(example-basic-read basic_read.cpp)
target_link_libraries(example-basic-read PRIVATE huayan-sdk)
set_target_properties(example-basic-read PROPERTIES
    EXCLUDE_FROM_ALL TRUE EXCLUDE_FROM_DEFAULT_BUILD TRUE)

add_executable(example-write-control write_control.cpp)
target_link_libraries(example-write-control PRIVATE huayan-sdk)
set_target_properties(example-write-control PROPERTIES
    EXCLUDE_FROM_ALL TRUE EXCLUDE_FROM_DEFAULT_BUILD TRUE)
