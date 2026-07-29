# ── I18nManager: Thread-safe internationalization for Huayan ──────
# V0.6.1.0 — i18n framework

add_library(HuayanI18n ${HUAYAN_LIB_TYPE}
    I18nManager.h
    I18nManager.cpp
)

target_include_directories(HuayanI18n
    PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(HuayanI18n
    PUBLIC
    Qt6::Core
)

# Install language files alongside the binary
install(
    DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
    DESTINATION ${CMAKE_INSTALL_PREFIX}/share/huayan
    FILES_MATCHING PATTERN "*.json"
)
