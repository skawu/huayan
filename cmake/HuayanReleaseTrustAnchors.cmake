# Huayan release-authority trust-anchor provisioning and build gate.
#
# Background (B1 / P0-G):
#   Runtime, Designer and the engineering-package service embed ONLY the PUBLIC
#   release-authority keys and can verify but never forge. The PRIVATE keys live
#   outside the repository and are loaded by the controlled signer at sign time.
#
# The problem this module solves:
#   The DEV public keys used by the automated tests are paired with DEV private
#   keys that are checked into the test source. Anybody with the repository could
#   therefore mint signatures that a binary built from that same repository would
#   accept. That is fine for an isolated TEST trust domain, but it must never be
#   the trust root of a shipped product.
#
# This module:
#   1. makes the trust domain explicit (HUAYAN_RELEASE_TRUST_DOMAIN = DEV|PRODUCTION);
#   2. generates a single header carrying the embedded PUBLIC anchors;
#   3. in PRODUCTION, REQUIRES externally provisioned public-key files and refuses
#      the built-in DEV anchors, private keys, or malformed key material;
#   4. refuses a Release/RelWithDebInfo/MinSizeRel build that would embed DEV keys
#      unless the caller explicitly opts in for internal test packaging.
#
# Outputs (consumed by src/runtime/runtime_native/ReleaseAuthorityCrypto.h):
#   ${HUAYAN_TRUST_ANCHOR_DIR}/HuayanReleaseTrustAnchors.h

set(HUAYAN_RELEASE_TRUST_DOMAIN "DEV" CACHE STRING
    "Release-authority trust domain: DEV (isolated test anchors) or PRODUCTION (externally provisioned public anchors)")
set_property(CACHE HUAYAN_RELEASE_TRUST_DOMAIN PROPERTY STRINGS DEV PRODUCTION)

string(TOUPPER "${HUAYAN_RELEASE_TRUST_DOMAIN}" _huayan_trust_domain)

# Built-in DEV anchors. These are PUBLIC keys only and are paired with DEV private
# keys that exist solely inside the automated test source. They are the isolated
# TEST trust domain and MUST NOT be used as a production trust root.
set(_huayan_dev_release_public
"-----BEGIN PUBLIC KEY-----
MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAEgDM4a5eflLGql83eTeQgOtT73+vn
xUBwLlYbulsYhi5RPMJ6dmPxOTCaZbRGJnHf3rHqSrM7ZFURNAQ3Wu5SDA==
-----END PUBLIC KEY-----
")
set(_huayan_dev_approver_public
"-----BEGIN PUBLIC KEY-----
MFkwEwYHKoZIzj0CAQYIKoZIzj0DAQcDQgAE+0+dAkHnJoyPjZihAuX/TMv6lcVj
YM8nlI84EMlMM+wX6Bb/DP236p+78xvk9Oqj/F6XL1Oaufc4BdE9du2bug==
-----END PUBLIC KEY-----
")

function(_huayan_normalize_pem out_var pem)
    string(REPLACE "\r\n" "\n" _pem "${pem}")
    string(STRIP "${_pem}" _pem)
    string(APPEND _pem "\n")
    set(${out_var} "${_pem}" PARENT_SCOPE)
endfunction()

function(_huayan_read_public_key out_var label path)
    if(NOT path)
        message(FATAL_ERROR
            "HUAYAN_RELEASE_TRUST_DOMAIN=PRODUCTION requires ${label} to point at an "
            "externally provisioned PEM public key (outside this repository).")
    endif()
    if(NOT EXISTS "${path}")
        message(FATAL_ERROR "${label} does not exist: ${path}")
    endif()
    file(READ "${path}" _content)
    _huayan_normalize_pem(_content "${_content}")
    if(_content MATCHES "PRIVATE KEY")
        message(FATAL_ERROR
            "${label} looks like a PRIVATE key (${path}). Private keys must never be "
            "passed to the build; only the PUBLIC verification anchor may be embedded.")
    endif()
    if(NOT _content MATCHES "-----BEGIN PUBLIC KEY-----")
        message(FATAL_ERROR "${label} is not a PEM PUBLIC KEY: ${path}")
    endif()
    if(_content STREQUAL "${_huayan_dev_release_public}"
       OR _content STREQUAL "${_huayan_dev_approver_public}")
        message(FATAL_ERROR
            "${label} is the built-in DEV test anchor. A PRODUCTION build must be "
            "provisioned with an independent, non-test public key.")
    endif()
    set(${out_var} "${_content}" PARENT_SCOPE)
endfunction()

if(_huayan_trust_domain STREQUAL "DEV")
    set(_huayan_release_public "${_huayan_dev_release_public}")
    set(_huayan_approver_public "${_huayan_dev_approver_public}")
    set(_huayan_is_production 0)

    # Build gate: a shipping configuration must not silently embed the DEV anchors.
    if(CMAKE_BUILD_TYPE MATCHES "^(Release|RelWithDebInfo|MinSizeRel)$"
       AND NOT HUAYAN_ALLOW_DEV_TRUST_IN_RELEASE)
        message(FATAL_ERROR
            "Refusing to build a ${CMAKE_BUILD_TYPE} product with the DEV release "
            "trust root.\n"
            "Configure with -DHUAYAN_RELEASE_TRUST_DOMAIN=PRODUCTION "
            "-DHUAYAN_RELEASE_AUTHORITY_PUBLIC_KEY_FILE=<release.pub.pem> "
            "-DHUAYAN_APPROVER_PUBLIC_KEY_FILE=<approver.pub.pem>\n"
            "For an internal test package only, pass -DHUAYAN_ALLOW_DEV_TRUST_IN_RELEASE=ON.")
    endif()
elseif(_huayan_trust_domain STREQUAL "PRODUCTION")
    _huayan_read_public_key(_huayan_release_public "HUAYAN_RELEASE_AUTHORITY_PUBLIC_KEY_FILE"
                            "${HUAYAN_RELEASE_AUTHORITY_PUBLIC_KEY_FILE}")
    _huayan_read_public_key(_huayan_approver_public "HUAYAN_APPROVER_PUBLIC_KEY_FILE"
                            "${HUAYAN_APPROVER_PUBLIC_KEY_FILE}")
    set(_huayan_is_production 1)
    message(STATUS "Huayan release trust domain: PRODUCTION (externally provisioned anchors)")
else()
    message(FATAL_ERROR
        "Unknown HUAYAN_RELEASE_TRUST_DOMAIN='${HUAYAN_RELEASE_TRUST_DOMAIN}'. Use DEV or PRODUCTION.")
endif()

string(REPLACE "\n" "\\n" _huayan_release_public_esc "${_huayan_release_public}")
string(REPLACE "\n" "\\n" _huayan_approver_public_esc "${_huayan_approver_public}")

set(HUAYAN_TRUST_ANCHOR_DIR "${CMAKE_BINARY_DIR}/generated/huayan")
file(MAKE_DIRECTORY "${HUAYAN_TRUST_ANCHOR_DIR}")
set(_huayan_header "${HUAYAN_TRUST_ANCHOR_DIR}/HuayanReleaseTrustAnchors.h")
file(CONFIGURE OUTPUT "${_huayan_header}" CONTENT
"// GENERATED by cmake/HuayanReleaseTrustAnchors.cmake — DO NOT EDIT.
// PUBLIC verification anchors only; no private key material is present here.
#pragma once

#define HUAYAN_TRUST_DOMAIN_STRING \"${_huayan_trust_domain}\"
#define HUAYAN_TRUST_DOMAIN_IS_PRODUCTION ${_huayan_is_production}

#define HUAYAN_RELEASE_AUTHORITY_PUBLIC_KEY_PEM \"${_huayan_release_public_esc}\"
#define HUAYAN_APPROVER_PUBLIC_KEY_PEM \"${_huayan_approver_public_esc}\"
" @ONLY)

# Audit record for the delivery evidence (domain + anchor fingerprints, no secrets).
string(SHA256 _huayan_release_fp "${_huayan_release_public}")
string(SHA256 _huayan_approver_fp "${_huayan_approver_public}")
file(CONFIGURE OUTPUT "${HUAYAN_TRUST_ANCHOR_DIR}/release-trust-anchors.json" CONTENT
"{
  \"contract\": \"huayan.release-trust-anchors/1\",
  \"domain\": \"${_huayan_trust_domain}\",
  \"releaseAuthorityPublicKeySha256\": \"${_huayan_release_fp}\",
  \"approverPublicKeySha256\": \"${_huayan_approver_fp}\"
}
" @ONLY)

# Install-tree gate: no private key material may ever be packaged.
# Deferred install-time scanner. A bracket argument preserves the *runtime*
# CMAKE_INSTALL_PREFIX expression in install(CODE), avoiding configure-time
# expansion and quoting errors.
# Fail closed on secret containers by extension, and inspect the CONTENT of
# every shipped file regardless of extension: a private key renamed to
# "id_rsa" or embedded in a ".bin" sidecar must not bypass the gate. Archives
# also fail closed because a compressed PEM cannot be inspected reliably here.
# Other explicitly classified binary payloads retain the existing exemption;
# every remaining file (including extensionless executables) is inspected in
# bounded overlapping byte windows, so size alone never hides a PEM marker.
set(_huayan_install_scan [=[
file(GLOB_RECURSE _huayan_delivery_files LIST_DIRECTORIES FALSE "${CMAKE_INSTALL_PREFIX}/*")
foreach(_p IN LISTS _huayan_delivery_files)
  get_filename_component(_ext "${_p}" EXT)
  string(TOLOWER "${_ext}" _ext)
  if(_ext MATCHES "^(\\.key|\\.p12|\\.pfx|\\.jks|\\.keystore|\\.zip|\\.7z|\\.gz)$")
    message(FATAL_ERROR "Refusing to package private-key or opaque container: ${_p}")
  endif()
  # Retain the existing explicitly classified binary/image exemptions;
  # never exempt an unknown extension (that was the bypass).
  if(_ext MATCHES "^(\\.dll|\\.exe|\\.pdb|\\.lib|\\.obj|\\.o|\\.a|\\.so|\\.dylib|\\.png|\\.jpg|\\.jpeg|\\.gif|\\.bmp|\\.ico|\\.ttf|\\.otf|\\.woff|\\.woff2|\\.qmlc|\\.wasm)$")
    continue()
  endif()
  # Qt 6.12.1 Linux x64 official qtbase (RHEL 9.6 / GCC) Network library
  # contains NUL-terminated PEM format strings, not PEM key bodies. Restrict
  # this handling to the exact installed paths and independently verified
  # vendor archive member (archive SHA256:
  # 4d788ab11c38af56f0d6fead23cf6e133e5fb9c8c31ffe41bfc1df2a21c1dc39).
  # Neither a filename nor a forged ELF header suffices. Unknown/modified
  # binaries retain the original scan. Even for this exact member, inspect
  # every marker occurrence and require its immediate next byte to be NUL.
  set(_qt_network_marker_constants FALSE)
  file(RELATIVE_PATH _delivery_path "${CMAKE_INSTALL_PREFIX}" "${_p}")
  if(_delivery_path STREQUAL "lib/libQt6Network.so.6" OR
     _delivery_path STREQUAL "lib/libQt6Network.so.6.12.1")
    file(SHA256 "${_p}" _qt_network_sha)
    if(_qt_network_sha STREQUAL "fb0df8691ba381c46ede98d0721d1a7b63716e11194f48dd6aac46e0abe9b739")
      set(_qt_network_marker_constants TRUE)
    endif()
  endif()
  # Binary-safe scan: inspect every byte outside the existing explicit binary
  # exemptions. 64-byte overlap is longer than all accepted PEM BEGIN markers
  # (max 37 bytes). Bounded memory even for extensionless ELF executables.
  file(SIZE "${_p}" _sz)
  set(_offset 0)
  set(_block 1048576)
  set(_overlap 64)
  while(_offset LESS _sz)
    math(EXPR _remaining "${_sz} - ${_offset}")
    math(EXPR _length "${_block} + ${_overlap}")
    if(_remaining LESS _length)
      set(_length "${_remaining}")
    endif()
    file(READ "${_p}" _hex OFFSET ${_offset} LIMIT ${_length} HEX)
    string(LENGTH "${_hex}" _hex_len)
    math(EXPR _want "${_length} * 2")
    if(NOT _hex_len EQUAL _want)
      message(FATAL_ERROR "Security scan could not inspect complete asset: ${_p}")
    endif()
    foreach(_kind IN ITEMS "" "EC " "RSA " "DSA " "OPENSSH " "ENCRYPTED ")
      string(HEX "-----BEGIN ${_kind}PRIVATE KEY-----" _marker)
      string(FIND "${_hex}" "${_marker}" _found)
      if(NOT _found EQUAL -1)
        if(NOT _qt_network_marker_constants)
          message(FATAL_ERROR "Refusing to package private-key PEM material: ${_p}")
        endif()
        string(LENGTH "${_marker}" _marker_len)
        set(_search_offset 0)
        set(_remainder_hex "${_hex}")
        while(NOT _found EQUAL -1)
          math(EXPR _match "${_search_offset} + ${_found}")
          math(EXPR _nibble "${_match} % 2")
          math(EXPR _next_byte "${_offset} + (${_match} + ${_marker_len}) / 2")
          if(NOT _nibble EQUAL 0 OR _next_byte GREATER_EQUAL _sz)
            message(FATAL_ERROR "Refusing to package private-key PEM material: ${_p}")
          endif()
          file(READ "${_p}" _terminator OFFSET ${_next_byte} LIMIT 1 HEX)
          if(NOT _terminator STREQUAL "00")
            message(FATAL_ERROR "Refusing to package private-key PEM material: ${_p}")
          endif()
          # Continue through all occurrences, including a match across a scan
          # boundary. Never accept a file from its first benign marker.
          math(EXPR _search_offset "${_match} + ${_marker_len}")
          string(SUBSTRING "${_hex}" ${_search_offset} -1 _remainder_hex)
          string(FIND "${_remainder_hex}" "${_marker}" _found)
        endwhile()
      endif()
    endforeach()
    math(EXPR _offset "${_offset} + ${_block}")
  endwhile()
endforeach()
]=])

# Register this AFTER every target/asset install rule, not here at configure
# time. Early registration executes before child cmake_install.cmake files and
# can scan an empty staging tree, falsely reporting the delivery as safe.
function(huayan_register_release_install_guard)
    install(CODE "${_huayan_install_scan}")
endfunction()

message(STATUS "Huayan trust anchors -> ${_huayan_header} (domain=${_huayan_trust_domain})")
