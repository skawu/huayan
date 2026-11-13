#pragma once

#include <string>

namespace huayan::service::engineeringpackage {

// Dependency-free SHA-256 (FIPS 180-4). Used for formal RuntimePackage integrity
// (manifest snapshot sha256 + package digest) so the engine-side admission can be
// reproduced without Qt/OpenSSL. Deterministic and side-effect free.
std::string sha256Hex(const std::string& input);

}  // namespace huayan::service::engineeringpackage
