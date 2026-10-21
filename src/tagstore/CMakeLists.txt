# #1020 — Canonical in-memory Tag store (standard C++20, no Qt).
#
# Concrete owner of tag domain state, implementing the application ports in
# huayan::application::tag. Header-only interface libs (hy_domain + hy_application)
# are the only dependencies; no QObject/QString/QVariant.

add_library(hy_tagstore STATIC
    src/InMemoryTagStore.cpp
    src/MockTagStore.cpp
)

target_include_directories(hy_tagstore PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(hy_tagstore PUBLIC hy_application hy_domain)

target_compile_features(hy_tagstore PUBLIC cxx_std_20)
