add_library(hy_runtime_core INTERFACE)

target_include_directories(hy_runtime_core INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(hy_runtime_core
    INTERFACE
        hy_application
        hy_infrastructure
        hy_protocols
)
target_compile_features(hy_runtime_core INTERFACE cxx_std_20)

# P0-E4: the ONE reusable home of the #2966 native package authority (admission +
# integrity). Previously vendored and recompiled independently in the package
# service, two service tests, and the runtime vertical test; now a single STATIC
# library linked by all of them, so it cannot drift into two copies. STATIC keeps
# it an internal implementation detail (no extra DLL, not installed).
add_library(hy_runtime_package_native STATIC
    runtime_native/RuntimePackageAdmission.cpp
    runtime_native/RuntimePackageIntegrity.cpp
    # G2: reused Draft (#2966) lifecycle store + candidate builder, compiled into the
    # SAME single boundary (no third fork). Resolver/Store full wiring is incremental.
    runtime_native/RuntimeActivation.cpp
    runtime_native/EnvironmentBindingResolver.cpp
    # WP05: stable retained-package store + single-writer root lock. Both reuse the
    # SAME native admission/activation authority above; no second state root.
    runtime_native/RuntimePackageRetention.cpp
    runtime_native/RuntimeStoreLock.cpp
    # Atomic commits use huayan::infrastructure::storage::PhysicalFileCommit
    # (linked via hy_infrastructure_storage). The former runtime-local copy defined
    # the SAME namespace/signatures without fsync/OutcomeUnknown and created an
    # ODR hazard; it is intentionally not built.
)
target_include_directories(hy_runtime_package_native
    PRIVATE
        ${CMAKE_SOURCE_DIR}/src/messaging/include
    PUBLIC
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_SOURCE_DIR}/src/infrastructure/include
        ${CMAKE_SOURCE_DIR}/depends/rapidjson/include
        # Generated at configure time by cmake/HuayanReleaseTrustAnchors.cmake:
        # carries the embedded PUBLIC anchors + trust-domain identity.
        ${HUAYAN_TRUST_ANCHOR_DIR}
)
# RuntimeActivation uses huayan::infrastructure::storage::PhysicalFileCommit for the
# durable activation-state.json commit. The implementation lives in the real
# hy_infrastructure_storage target (hy_infrastructure itself is INTERFACE-only),
# so consumers inherit the symbol through this PUBLIC link.
# B1 (P0-G): release-authority verification uses asymmetric (ECDSA P-256) crypto so the
# verifier (Runtime/Designer/Producer) can NEVER forge — it embeds only the PUBLIC key.
# The PRIVATE signing key is held only by the controlled signer (out-of-process).
if(NOT DEFINED OPENSSL_ROOT_DIR AND EXISTS "C:/Qt/Tools/OpenSSLv3/Win_x64")
    # Local DevTools OpenSSL for this Draft; CI should provide OpenSSL or set OPENSSL_ROOT_DIR.
    set(OPENSSL_ROOT_DIR "C:/Qt/Tools/OpenSSLv3/Win_x64" CACHE PATH "OpenSSL root (local DevTools)" FORCE)
endif()
find_package(OpenSSL REQUIRED)
target_link_libraries(hy_runtime_package_native PUBLIC hy_infrastructure_storage OpenSSL::Crypto)
target_compile_features(hy_runtime_package_native PUBLIC cxx_std_20)
