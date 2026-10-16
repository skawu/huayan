#include "EnvironmentBindingStore.h"
#include "RuntimePersistentStateRead.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <algorithm>
#include <cctype>
#include <fstream>
#include <sstream>
#include <string_view>

#include <rapidjson/document.h>

namespace huayan::infrastructure::runtime {
namespace {

bool safeIdentity(std::string_view value)
{
    return !value.empty()
        && std::all_of(value.begin(), value.end(), [](unsigned char c) {
               return std::isalnum(c) || c == '.' || c == '_' || c == '-';
           });
}

std::string escapeJson(std::string_view value)
{
    std::ostringstream out;
    for (const unsigned char c : value) {
        switch (c) {
        case '"': out << "\\\""; break;
        case '\\': out << "\\\\"; break;
        case '\b': out << "\\b"; break;
        case '\f': out << "\\f"; break;
        case '\n': out << "\\n"; break;
        case '\r': out << "\\r"; break;
        case '\t': out << "\\t"; break;
        default:
            if (c < 0x20) {
                static constexpr char hex[] = "0123456789abcdef";
                out << "\\u00" << hex[(c >> 4) & 0x0f] << hex[c & 0x0f];
            } else {
                out << static_cast<char>(c);
            }
        }
    }
    return out.str();
}

std::string serialize(const EnvironmentBindingSet& bindingSet)
{
    std::ostringstream out;
    out << "{\"contract\":\"huayan.environment-binding-set/1\","
        << "\"bindingSetId\":\"" << escapeJson(bindingSet.bindingSetId) << "\","
        << "\"revision\":" << bindingSet.revision << ','
        << "\"runtimeProfileId\":\"" << escapeJson(bindingSet.runtimeProfileId) << "\","
        << "\"bindings\":[";

    for (std::size_t i = 0; i < bindingSet.bindings.size(); ++i) {
        if (i) out << ',';
        const auto& binding = bindingSet.bindings[i];
        out << "{\"requirementKey\":\"" << escapeJson(binding.requirementKey)
            << "\",\"kind\":\"" << escapeJson(binding.kind)
            << "\",\"enabled\":" << (binding.enabled ? "true" : "false")
            << ",\"nonSecretValues\":{";
        std::size_t valueIndex = 0;
        for (const auto& [key, value] : binding.nonSecretValues) {
            if (valueIndex++) out << ',';
            out << '\"' << escapeJson(key) << "\":\"" << escapeJson(value) << '\"';
        }
        out << '}';
        if (binding.secretRef) {
            out << ",\"secretRef\":\"" << escapeJson(*binding.secretRef) << '\"';
        }
        out << '}';
    }

    out << "],\"updatedAt\":\"" << escapeJson(bindingSet.updatedAt) << "\"}";
    return out.str();
}

struct CurrentMetadata {
    std::string runtimeProfileId;
    std::uint64_t revision{0};
};

std::optional<CurrentMetadata> readMetadata(const std::filesystem::path& path)
{
    // Match EnvironmentBindingResolver's accepted 1 MiB input envelope.
    // A current() revision precheck must not allocate unbounded memory before
    // the same file is independently resolved for use by the Runtime engine.
    constexpr std::uintmax_t kMaxEnvironmentBindingBytes = 1024 * 1024;
    const auto bytes = readBoundedPersistentState(
        path, kMaxEnvironmentBindingBytes);
    if (!bytes) return std::nullopt;
    rapidjson::Document doc;
    doc.Parse(bytes->data(), bytes->size());
    if (doc.HasParseError() || !doc.IsObject()) return std::nullopt;

    const auto contractIt = doc.FindMember("contract");
    const auto profileIt = doc.FindMember("runtimeProfileId");
    const auto revisionIt = doc.FindMember("revision");
    if (contractIt == doc.MemberEnd() || !contractIt->value.IsString()
        || std::string_view(contractIt->value.GetString(), contractIt->value.GetStringLength())
            != "huayan.environment-binding-set/1"
        || profileIt == doc.MemberEnd() || !profileIt->value.IsString()
        || revisionIt == doc.MemberEnd() || !revisionIt->value.IsUint64()
        || revisionIt->value.GetUint64() == 0) {
        return std::nullopt;
    }

    CurrentMetadata metadata;
    metadata.runtimeProfileId = std::string(
        profileIt->value.GetString(), profileIt->value.GetStringLength());
    metadata.revision = revisionIt->value.GetUint64();
    return metadata;
}

bool persistable(const EnvironmentBindingSet& bindingSet)
{
    if (bindingSet.bindingSetId.empty() || bindingSet.revision == 0
        || !safeIdentity(bindingSet.runtimeProfileId)
        || bindingSet.updatedAt.empty()) {
        return false;
    }
    for (const auto& binding : bindingSet.bindings) {
        if (!safeIdentity(binding.requirementKey) || binding.kind.empty()) return false;
        for (const auto& [key, value] : binding.nonSecretValues) {
            if (key.empty()) return false;
            (void)value;
        }
        if (binding.secretRef && binding.secretRef->empty()) return false;
    }
    return true;
}

} // namespace

EnvironmentBindingStore::EnvironmentBindingStore(
    std::filesystem::path runtimeConfigRoot)
    : m_root(std::move(runtimeConfigRoot) / "environment")
{
}

std::filesystem::path EnvironmentBindingStore::pathForProfile(
    const std::string& runtimeProfileId) const
{
    if (!safeIdentity(runtimeProfileId)) return {};
    return m_root / (runtimeProfileId + ".json");
}

EnvironmentBindingStoreResult EnvironmentBindingStore::current(
    const std::string& runtimeProfileId) const
{
    EnvironmentBindingStoreResult result;
    result.path = pathForProfile(runtimeProfileId);
    if (result.path.empty()) {
        result.status = EnvironmentBindingStoreStatus::Invalid;
        result.diagnostic = "runtimeProfileId is not a safe local identity";
        return result;
    }

    std::error_code ec;
    // A dangling symlink is an existing, unsafe state record, not an absent
    // profile. Checking exists() alone would follow the broken link and
    // incorrectly allow the create-only commit path to replace its identity.
    const bool symlinked = std::filesystem::is_symlink(result.path, ec);
    if (symlinked || ec) {
        result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
        result.diagnostic = "EnvironmentBindingSet path is an unsafe symlink or unreadable";
        return result;
    }
    if (!std::filesystem::exists(result.path, ec)) {
        if (ec) {
            result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
            result.diagnostic = "cannot determine EnvironmentBindingSet existence";
        } else {
            result.status = EnvironmentBindingStoreStatus::NotFound;
        }
        return result;
    }
    if (!std::filesystem::is_regular_file(result.path, ec) || ec
        || std::filesystem::is_symlink(result.path, ec) || ec) {
        result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
        result.diagnostic = "EnvironmentBindingSet path is not a safe regular file";
        return result;
    }

    const auto metadata = readMetadata(result.path);
    if (!metadata || metadata->runtimeProfileId != runtimeProfileId) {
        result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
        result.diagnostic = "current EnvironmentBindingSet metadata is malformed or mismatched";
        return result;
    }
    result.status = EnvironmentBindingStoreStatus::Current;
    result.revision = metadata->revision;
    return result;
}

EnvironmentBindingStoreResult EnvironmentBindingStore::commit(
    const EnvironmentBindingSet& bindingSet,
    std::uint64_t expectedRevision)
{
    EnvironmentBindingStoreResult result;
    result.path = pathForProfile(bindingSet.runtimeProfileId);
    if (result.path.empty() || !persistable(bindingSet)
        || bindingSet.revision != expectedRevision + 1) {
        result.status = EnvironmentBindingStoreStatus::Invalid;
        result.diagnostic = "binding set identity/content/revision is not persistable";
        return result;
    }

    const auto existing = current(bindingSet.runtimeProfileId);
    if (existing.status == EnvironmentBindingStoreStatus::RecoveryRequired
        || existing.status == EnvironmentBindingStoreStatus::Invalid) {
        return existing;
    }
    if (expectedRevision == 0) {
        if (existing.status != EnvironmentBindingStoreStatus::NotFound) {
            result.status = EnvironmentBindingStoreStatus::RevisionConflict;
            result.revision = existing.revision;
            result.diagnostic = "create-only commit conflicts with an existing binding set";
            return result;
        }
    } else {
        if (existing.status != EnvironmentBindingStoreStatus::Current
            || existing.revision != expectedRevision) {
            result.status = EnvironmentBindingStoreStatus::RevisionConflict;
            result.revision = existing.revision;
            result.diagnostic = "expected EnvironmentBindingSet revision is stale";
            return result;
        }
    }

    std::error_code ec;
    std::filesystem::create_directories(result.path.parent_path(), ec);
    if (ec) {
        result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
        result.diagnostic = "cannot create Local Runtime environment configuration directory";
        return result;
    }

    const auto physical = huayan::infrastructure::storage::commitFileAtomically(
        result.path, serialize(bindingSet));
    using huayan::infrastructure::storage::PhysicalCommitStatus;
    switch (physical.status) {
    case PhysicalCommitStatus::Committed:
        result.status = EnvironmentBindingStoreStatus::Committed;
        result.revision = bindingSet.revision;
        return result;
    case PhysicalCommitStatus::PreCommitFailure:
        result.status = EnvironmentBindingStoreStatus::Invalid;
        result.diagnostic = physical.detail;
        return result;
    case PhysicalCommitStatus::OutcomeUnknownRecoveryRequired:
        result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
        result.diagnostic = physical.detail;
        return result;
    }

    result.status = EnvironmentBindingStoreStatus::RecoveryRequired;
    result.diagnostic = "unknown physical EnvironmentBindingSet commit status";
    return result;
}

} // namespace huayan::infrastructure::runtime
