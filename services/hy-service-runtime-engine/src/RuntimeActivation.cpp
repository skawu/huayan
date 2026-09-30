#include "RuntimeActivation.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <algorithm>
#include <fstream>
#include <sstream>

#include <rapidjson/document.h>

namespace huayan::infrastructure::runtime {
namespace {

std::optional<std::string> stringMember(const rapidjson::Value& value, const char* name)
{
    const auto it = value.FindMember(name);
    if (it == value.MemberEnd() || !it->value.IsString()) return std::nullopt;
    return std::string(it->value.GetString(), it->value.GetStringLength());
}

std::optional<std::uint64_t> uintMember(const rapidjson::Value& value, const char* name)
{
    const auto it = value.FindMember(name);
    if (it == value.MemberEnd() || !it->value.IsUint64()) return std::nullopt;
    return it->value.GetUint64();
}

bool isLowerSha256(std::string_view value)
{
    return value.size() == 64
        && std::all_of(value.begin(), value.end(), [](unsigned char c) {
               return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f');
           });
}

std::string jsonEscape(std::string_view value)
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

void writeIdentity(std::ostringstream& out,
                   const char* name,
                   const std::optional<ActivePackageIdentity>& identity)
{
    out << '\"' << name << "\":";
    if (!identity) {
        out << "null";
        return;
    }
    out << "{\"packageId\":\"" << jsonEscape(identity->packageId)
        << "\",\"packageDigest\":\"" << jsonEscape(identity->packageDigest) << "\"}";
}

std::string serialize(const RuntimeActivationState& state)
{
    std::ostringstream out;
    out << "{\"contract\":\"huayan.runtime-activation-state/1\","
        << "\"profileId\":\"" << jsonEscape(state.profileId) << "\",";
    writeIdentity(out, "active", state.active);
    out << ',';
    writeIdentity(out, "previous", state.previous);
    out << ",\"generation\":" << state.generation
        << ",\"environmentBindingId\":\"" << jsonEscape(state.environmentBindingId)
        << "\"}";
    return out.str();
}

bool parseIdentity(const rapidjson::Value& parent,
                   const char* name,
                   std::optional<ActivePackageIdentity>& out)
{
    const auto it = parent.FindMember(name);
    if (it == parent.MemberEnd()) return false;
    if (it->value.IsNull()) {
        out.reset();
        return true;
    }
    if (!it->value.IsObject()) return false;
    const auto id = stringMember(it->value, "packageId");
    const auto digest = stringMember(it->value, "packageDigest");
    if (!id || id->empty() || !digest || !isLowerSha256(*digest)) return false;
    out = ActivePackageIdentity{*id, *digest};
    return true;
}

bool parseState(std::string_view bytes, RuntimeActivationState& state)
{
    rapidjson::Document doc;
    doc.Parse(bytes.data(), bytes.size());
    if (doc.HasParseError() || !doc.IsObject()) return false;

    const auto contract = stringMember(doc, "contract");
    const auto profile = stringMember(doc, "profileId");
    const auto generation = uintMember(doc, "generation");
    const auto environment = stringMember(doc, "environmentBindingId");
    if (!contract || *contract != "huayan.runtime-activation-state/1"
        || !profile || profile->empty() || !generation || *generation == 0
        || !environment) {
        return false;
    }

    RuntimeActivationState parsed;
    parsed.profileId = *profile;
    parsed.generation = *generation;
    parsed.environmentBindingId = *environment;
    if (!parseIdentity(doc, "active", parsed.active)
        || !parseIdentity(doc, "previous", parsed.previous)
        || !parsed.active) {
        return false;
    }
    state = std::move(parsed);
    return true;
}

std::string readAll(const std::filesystem::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) return {};
    return std::string(std::istreambuf_iterator<char>(in), {});
}

} // namespace

CandidateBuildResult RuntimeCandidateBuilder::build(
    const AdmittedRuntimePackage& package) const
{
    CandidateBuildResult result;
    if (m_failForTest) {
        result.diagnostic = "fault-injected: candidate construction failure";
        return result;
    }

    if (package.packageId.empty() || !isLowerSha256(package.packageDigest)
        || package.snapshotId.empty()) {
        result.diagnostic = "admitted package identity is incomplete";
        return result;
    }

    rapidjson::Document doc;
    doc.Parse(package.runtimeSnapshotJson.data(), package.runtimeSnapshotJson.size());
    if (doc.HasParseError() || !doc.IsObject()) {
        result.diagnostic = "admitted runtime snapshot is not parseable";
        return result;
    }
    const auto marker = stringMember(doc, "runtimeMarker");
    if (!marker || marker->empty()) {
        result.diagnostic = "runtimeMarker missing from admitted snapshot";
        return result;
    }

    RuntimeCandidate candidate;
    candidate.packageId = package.packageId;
    candidate.packageDigest = package.packageDigest;
    candidate.snapshotId = package.snapshotId;
    candidate.runtimeMarker = *marker;
    result.status = CandidateBuildStatus::ReadyInactive;
    result.candidate = std::move(candidate);
    return result;
}

RuntimeActivationStore::RuntimeActivationStore(std::filesystem::path runtimeStoreRoot)
    : m_root(std::move(runtimeStoreRoot))
    , m_statePath(m_root / "activation-state.json")
{
    std::error_code ec;
    std::filesystem::create_directories(m_root, ec);
    if (ec) m_recoveryRequired = true;
}

bool RuntimeActivationStore::recover(std::string* diagnostic)
{
    std::error_code ec;
    if (!std::filesystem::exists(m_statePath, ec)) {
        if (ec) {
            m_recoveryRequired = true;
            if (diagnostic) *diagnostic = "cannot determine activation-state existence";
            return false;
        }
        if (m_recoveryRequired) {
            if (diagnostic) *diagnostic = "activation outcome was unknown and durable record is missing";
            return false;
        }
        m_state = RuntimeActivationState{};
        return true;
    }

    const std::string bytes = readAll(m_statePath);
    RuntimeActivationState recovered;
    if (bytes.empty() || !parseState(bytes, recovered)) {
        m_recoveryRequired = true;
        if (diagnostic) *diagnostic = "activation-state.json is malformed or incomplete";
        return false;
    }

    m_state = std::move(recovered);
    m_recoveryRequired = false;
    if (diagnostic) diagnostic->clear();
    return true;
}

ActivationCommitResult RuntimeActivationStore::activate(
    const RuntimeCandidate& candidate,
    const std::string& profileId,
    const std::string& environmentBindingId)
{
    ActivationCommitResult result;
    result.observedState = m_state;

    if (m_recoveryRequired) {
        result.status = ActivationCommitStatus::RecoveryRequired;
        result.diagnostic = "activation mutation blocked until durable state is recovered";
        return result;
    }
    if (candidate.packageId.empty() || !isLowerSha256(candidate.packageDigest)
        || profileId.empty()) {
        result.status = ActivationCommitStatus::PreCommitFailed;
        result.diagnostic = "candidate/profile identity is incomplete";
        return result;
    }

    RuntimeActivationState next;
    next.profileId = profileId;
    next.active = ActivePackageIdentity{candidate.packageId, candidate.packageDigest};
    next.previous = m_state.active;
    next.generation = m_state.generation + 1;
    next.environmentBindingId = environmentBindingId;

    const auto physical = huayan::infrastructure::storage::commitFileAtomically(
        m_statePath, serialize(next));
    using huayan::infrastructure::storage::PhysicalCommitStatus;
    switch (physical.status) {
    case PhysicalCommitStatus::Committed:
        m_state = next;
        result.status = ActivationCommitStatus::Committed;
        result.observedState = m_state;
        return result;
    case PhysicalCommitStatus::PreCommitFailure:
        result.status = ActivationCommitStatus::PreCommitFailed;
        result.diagnostic = physical.detail;
        return result;
    case PhysicalCommitStatus::OutcomeUnknownRecoveryRequired:
        m_recoveryRequired = true;
        result.status = ActivationCommitStatus::RecoveryRequired;
        result.diagnostic = physical.detail;
        return result;
    }

    result.status = ActivationCommitStatus::RecoveryRequired;
    result.diagnostic = "unknown physical commit status";
    m_recoveryRequired = true;
    return result;
}

} // namespace huayan::infrastructure::runtime
