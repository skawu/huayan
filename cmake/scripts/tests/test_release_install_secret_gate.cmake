# #1177 D1: exercise the real release install(CODE) security gate with CMake.
# Requires CMake >= 3.22. No VS/Qt toolchain needed; test runs on Windows/Linux.
cmake_minimum_required(VERSION 3.22)
if(NOT HUAYAN_ROOT)
    message(FATAL_ERROR "Set -DHUAYAN_ROOT=<repository root>")
endif()
# Windows callers pass a native path (F:\workspace\...). It is written into the
# generated fixture CMakeLists, where "\w" / "\t" are invalid CMake escapes, so
# normalise to forward slashes before interpolation.
file(TO_CMAKE_PATH "${HUAYAN_ROOT}" HUAYAN_ROOT)

set(_tmp "$ENV{TEMP}")
if(NOT _tmp)
    set(_tmp "$ENV{TMPDIR}")
endif()
if(NOT _tmp)
    set(_tmp "/tmp")
endif()
# Same escape hazard for the temp root: C:\Users\... would be parsed as "\U".
file(TO_CMAKE_PATH "${_tmp}" _tmp)
set(_tmp "${_tmp}/huayan_release_secret_gate_test")
set(_src "${_tmp}/source")
set(_build "${_tmp}/build")
set(_stage "${_tmp}/stage")
file(REMOVE_RECURSE "${_tmp}")
file(MAKE_DIRECTORY "${_src}")
file(WRITE "${_src}/safe.json" "{\"test\":\"public-only\"}\n")

# A minimal real CMake install graph: install a safe resource first, register
# the existing HuayanReleaseTrustAnchors module's scanner LAST, then validate
# that it scans the merged destination after regular file installation.
file(WRITE "${_src}/CMakeLists.txt"
"cmake_minimum_required(VERSION 3.22)\n"
"project(HuayanReleaseInstallSecretGate NONE)\n"
"set(HUAYAN_RELEASE_TRUST_DOMAIN DEV)\n"
"include(\"${HUAYAN_ROOT}/cmake/HuayanReleaseTrustAnchors.cmake\")\n"
"install(FILES \"${_src}/safe.json\" DESTINATION resources)\n"
"huayan_register_release_install_guard()\n")

execute_process(COMMAND "${CMAKE_COMMAND}" -S "${_src}" -B "${_build}"
                RESULT_VARIABLE _configured OUTPUT_VARIABLE _cout ERROR_VARIABLE _cerr)
if(NOT _configured EQUAL 0)
    message(FATAL_ERROR "Release install scanner cannot configure:\n${_cout}\n${_cerr}")
endif()

# Unchanged trust content must not invalidate dependent C++ objects on every configure.
set(_anchor_header "${_build}/generated/huayan/HuayanReleaseTrustAnchors.h")
set(_anchor_json "${_build}/generated/huayan/release-trust-anchors.json")
foreach(_kind header json)
    file(SHA256 "${_anchor_${_kind}}" _before_hash_${_kind})
    file(TIMESTAMP "${_anchor_${_kind}}" _before_time_${_kind} UTC)
endforeach()
execute_process(COMMAND "${CMAKE_COMMAND}" -E sleep 1.1)
execute_process(COMMAND "${CMAKE_COMMAND}" -S "${_src}" -B "${_build}"
                RESULT_VARIABLE _again OUTPUT_VARIABLE _cout ERROR_VARIABLE _cerr)
if(NOT _again EQUAL 0)
    message(FATAL_ERROR "Repeated configure failed:\n${_cout}\n${_cerr}")
endif()
foreach(_kind header json)
    file(SHA256 "${_anchor_${_kind}}" _after_hash)
    file(TIMESTAMP "${_anchor_${_kind}}" _after_time UTC)
    if(NOT _after_hash STREQUAL _before_hash_${_kind}
       OR NOT _after_time STREQUAL _before_time_${_kind})
        message(FATAL_ERROR "Unchanged trust ${_kind} was rewritten by configure")
    endif()
endforeach()

function(_expect_install label mustPass)
    execute_process(
        COMMAND "${CMAKE_COMMAND}" --install "${_build}" --prefix "${_stage}"
        RESULT_VARIABLE _rc OUTPUT_VARIABLE _stdout ERROR_VARIABLE _stderr)
    if(mustPass AND NOT _rc EQUAL 0)
        message(FATAL_ERROR "${label}: expected clean install PASS; rc=${_rc}\n${_stderr}")
    endif()
    if(NOT mustPass AND _rc EQUAL 0)
        message(FATAL_ERROR "${label}: private key was accepted (false-green)")
    endif()
    message(STATUS "${label}: rc=${_rc} as expected")
endfunction()

_expect_install("clean-install" TRUE)
if(NOT EXISTS "${_stage}/resources/safe.json")
    message(FATAL_ERROR "Safe install was not performed before scanner")
endif()

file(MAKE_DIRECTORY "${_stage}/secrets")
file(WRITE "${_stage}/secrets/secret.pem"
    "-----BEGIN EC PRIVATE KEY-----\nforbidden\n-----END EC PRIVATE KEY-----\n")
_expect_install("pem-injection" FALSE)
file(REMOVE "${_stage}/secrets/secret.pem")

file(WRITE "${_stage}/secrets/secret.key" "even an opaque key container is forbidden")
_expect_install("key-container-injection" FALSE)
file(REMOVE "${_stage}/secrets/secret.key")

file(WRITE "${_stage}/secrets/secret.p12" "opaque key store")
_expect_install("p12-container-injection" FALSE)
file(REMOVE "${_stage}/secrets/secret.p12")

file(WRITE "${_stage}/secrets/config.json"
    "{\"credential\":\"-----BEGIN PRIVATE KEY-----\"}\n")
_expect_install("hidden-private-key-in-json" FALSE)
file(REMOVE "${_stage}/secrets/config.json")

# Extension-independent scan: a key must not bypass the gate simply because
# its filename has no recognised extension or uses a container-like suffix.
file(WRITE "${_stage}/secrets/id_rsa"
    "-----BEGIN OPENSSH PRIVATE KEY-----\nforbidden\n-----END OPENSSH PRIVATE KEY-----\n")
_expect_install("no-extension-private-key" FALSE)
file(REMOVE "${_stage}/secrets/id_rsa")

file(WRITE "${_stage}/secrets/signing_key.bin"
    "-----BEGIN RSA PRIVATE KEY-----\nforbidden\n-----END RSA PRIVATE KEY-----\n")
_expect_install("bin-extension-private-key" FALSE)
file(REMOVE "${_stage}/secrets/signing_key.bin")

# Compressed secrets cannot be verified by a textual PEM scan; reject the
# archive container outright instead of silently treating it as safe.
file(WRITE "${_stage}/secrets/bundle.zip" "opaque archive")
_expect_install("archive-container-rejected" FALSE)
file(REMOVE "${_stage}/secrets/bundle.zip")

# Linux produces extensionless executables. Size is not a private key;
# the scanner must inspect the whole file with a bounded byte window.
string(REPEAT "A" 2200000 _safe_large)
file(WRITE "${_stage}/secrets/HuayanRuntime" "${_safe_large}")
_expect_install("large-extensionless-safe" TRUE)
string(REPEAT "A" 1048566 _prefix)
file(WRITE "${_stage}/secrets/HuayanRuntime"
    "${_prefix}-----BEGIN ENCRYPTED PRIVATE KEY-----${_safe_large}")
_expect_install("large-private-key-crosses-block" FALSE)
file(REMOVE "${_stage}/secrets/HuayanRuntime")
# The exact filename cannot turn a text key or boundary-spanning key into a
# trusted binary. Use its actual installed directory, not an unrelated path.
file(MAKE_DIRECTORY "${_stage}/lib")
file(WRITE "${_stage}/lib/libQt6Network.so.6"
    "-----BEGIN PRIVATE KEY-----\nforbidden\n-----END PRIVATE KEY-----\n")
_expect_install("versioned-qt-network-text-key-rejected" FALSE)
file(REMOVE "${_stage}/lib/libQt6Network.so.6")
file(WRITE "${_stage}/lib/libQt6Network.so.6.12.1"
    "${_prefix}-----BEGIN ENCRYPTED PRIVATE KEY-----${_safe_large}")
_expect_install("versioned-network-boundary-key-rejected" FALSE)
file(REMOVE "${_stage}/lib/libQt6Network.so.6.12.1")

# Optional real SDK witness for the exact archive member. Normal cross-platform
# CMake regression stays independent of Qt SDK availability.
if(HUAYAN_QT_NETWORK_FIXTURE)
    configure_file("${HUAYAN_QT_NETWORK_FIXTURE}" "${_stage}/lib/libQt6Network.so.6" COPYONLY)
    configure_file("${HUAYAN_QT_NETWORK_FIXTURE}" "${_stage}/lib/libQt6Network.so.6.12.1" COPYONLY)
    _expect_install("verified-qt-network-format-constants" TRUE)
    file(APPEND "${_stage}/lib/libQt6Network.so.6.12.1"
        "-----BEGIN PRIVATE KEY-----\nforbidden\n-----END PRIVATE KEY-----\n")
    _expect_install("qt-network-marker-plus-injected-pem-rejected" FALSE)
    file(REMOVE "${_stage}/lib/libQt6Network.so.6" "${_stage}/lib/libQt6Network.so.6.12.1")
endif()

_expect_install("clean-again" TRUE)
file(REMOVE_RECURSE "${_tmp}")
message(STATUS "HUAYAN-RELEASE-INSTALL-SECRET-GATE PASS")
