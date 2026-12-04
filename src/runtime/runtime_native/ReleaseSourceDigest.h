#pragma once

#include "RuntimePackageAdmission.h"

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <string>
#include <string_view>

namespace huayan::infrastructure::runtime {

/// The release signer and the independent Runtime consumer must derive the same
/// sourceDigest from the exact canonical ProjectDocument bytes. The byte algorithm
/// is the frozen #3097 one: RapidJSON parse/serialize, strip revision
/// authoritySignature and root releaseApproval, then SHA-256.
[[nodiscard]] inline std::string canonicalSourceDigest(std::string_view canonicalSource)
{
    rapidjson::Document doc;
    doc.Parse(canonicalSource.data(), canonicalSource.size());
    if (doc.HasParseError() || !doc.IsObject()) {
        return {};
    }
    if (doc.HasMember("revision") && doc["revision"].IsObject()) {
        doc["revision"].RemoveMember("authoritySignature");
    }
    doc.RemoveMember("releaseApproval");

    rapidjson::StringBuffer buffer;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buffer);
    doc.Accept(writer);
    return RuntimePackageAdmission::sha256Hex(
        std::string(buffer.GetString(), buffer.GetSize()));
}

}  // namespace huayan::infrastructure::runtime
