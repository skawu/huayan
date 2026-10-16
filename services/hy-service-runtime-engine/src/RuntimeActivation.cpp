#include "RuntimeActivation.h"
#include "RuntimePersistentStateRead.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <algorithm>
#include <fstream>
#include <set>
#include <sstream>
#include <tuple>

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

void writeEnvironment(std::ostringstream& out,
                      const std::optional<RuntimeEnvironmentSelection>& environment)
{
    out << "\"environment\":";
    if (!environment) {
        out << "null";
        return;
    }
    out << "{\"bindingSetId\":\"" << jsonEscape(environment->bindingSetId)
        << "\",\"revision\":" << environment->revision
        << ",\"runtimeProfileId\":\"" << jsonEscape(environment->runtimeProfileId)
        << "\",\"nonSecretDigest\":\"" << jsonEscape(environment->nonSecretDigest)
        << "\"}";
}

std::string serialize(const RuntimeActivationState& state)
{
    std::ostringstream out;
    out << "{\"contract\":\"huayan.runtime-activation-state/1\","
        << "\"profileId\":\"" << jsonEscape(state.profileId) << "\",";
    writeIdentity(out, "active", state.active);
    out << ',';
    writeIdentity(out, "previous", state.previous);
    out << ",\"generation\":" << state.generation << ',';
    writeEnvironment(out, state.environment);
    out << '}';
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
    if (!it->value.IsObject() || it->value.MemberCount() != 2) return false;
    const auto id = stringMember(it->value, "packageId");
    const auto digest = stringMember(it->value, "packageDigest");
    if (!id || id->empty() || !digest || !isLowerSha256(*digest)) return false;
    out = ActivePackageIdentity{*id, *digest};
    return true;
}

bool parseEnvironment(const rapidjson::Value& parent,
                      std::optional<RuntimeEnvironmentSelection>& out)
{
    const auto it = parent.FindMember("environment");
    if (it == parent.MemberEnd()) return false;
    if (it->value.IsNull()) {
        out.reset();
        return true;
    }
    if (!it->value.IsObject() || it->value.MemberCount() != 4) return false;
    const auto id = stringMember(it->value, "bindingSetId");
    const auto revision = uintMember(it->value, "revision");
    const auto profile = stringMember(it->value, "runtimeProfileId");
    const auto digest = stringMember(it->value, "nonSecretDigest");
    if (!id || id->empty() || !revision || *revision == 0
        || !profile || profile->empty() || !digest || !isLowerSha256(*digest)) {
        return false;
    }
    out = RuntimeEnvironmentSelection{*id, *revision, *profile, *digest};
    return true;
}

bool parseState(std::string_view bytes, RuntimeActivationState& state)
{
    rapidjson::Document doc;
    doc.Parse(bytes.data(), bytes.size());
    if (doc.HasParseError() || !doc.IsObject() || doc.MemberCount() != 6) return false;

    const auto contract = stringMember(doc, "contract");
    const auto profile = stringMember(doc, "profileId");
    const auto generation = uintMember(doc, "generation");
    if (!contract || *contract != "huayan.runtime-activation-state/1"
        || !profile || profile->empty() || !generation || *generation == 0) {
        return false;
    }

    RuntimeActivationState parsed;
    parsed.profileId = *profile;
    parsed.generation = *generation;
    if (!parseIdentity(doc, "active", parsed.active)
        || !parseIdentity(doc, "previous", parsed.previous)
        || !parseEnvironment(doc, parsed.environment)
        || !parsed.active) {
        return false;
    }
    if (parsed.environment
        && parsed.environment->runtimeProfileId != parsed.profileId) {
        return false;
    }
    state = std::move(parsed);
    return true;
}

bool sameRequirements(
    std::vector<RuntimeEnvironmentRequirement> expected,
    const ResolvedEnvironmentBindingSet& environment)
{
    std::vector<RuntimeEnvironmentRequirement> actual;
    actual.reserve(environment.bindings.size());
    for (const auto& binding : environment.bindings) actual.push_back(binding.requirement);
    auto less=[](const auto& a,const auto& b){
        return std::tie(a.requirementKey,a.kind,a.contract)
             < std::tie(b.requirementKey,b.kind,b.contract);
    };
    std::sort(expected.begin(), expected.end(), less);
    std::sort(actual.begin(), actual.end(), less);
    return expected == actual;
}

} // namespace

CandidateBuildResult RuntimeCandidateBuilder::build(
    const AdmittedRuntimePackage& package,
    const std::optional<ResolvedEnvironmentBindingSet>& environment) const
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

    if (!package.environmentRequirements.empty()) {
        if (!environment || environment->bindingSetId.empty()
            || environment->revision == 0 || environment->runtimeProfileId.empty()
            || !isLowerSha256(environment->nonSecretDigest)
            || !sameRequirements(package.environmentRequirements, *environment)) {
            result.diagnostic = "required environment bindings are not resolved exactly";
            return result;
        }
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
    if (!package.environmentRequirements.empty()) {
        candidate.environment = RuntimeEnvironmentSelection{
            environment->bindingSetId,
            environment->revision,
            environment->runtimeProfileId,
            environment->nonSecretDigest};
    }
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
    if (ec) {
        m_recoveryRequired = true;
    } else {
        // A fresh process must restore the durable selection before its first
        // activate() call. Otherwise generation/previous start from empty state
        // and can silently overwrite an already-active package on disk.
        // Corrupt or ambiguous state remains fail-closed in recover().
        const bool recovered = recover();
        (void)recovered;
    }
}

bool RuntimeActivationStore::recover(std::string* diagnostic)
{
    std::error_code ec;
    // A dangling symlink is NOT a fresh installation with no activation
    // record: do not silently allow generation-1 overwrite at this path.
    const bool symlinked = std::filesystem::is_symlink(m_statePath, ec);
    if (symlinked || ec) {
        m_recoveryRequired = true;
        if (diagnostic) *diagnostic =
            "activation-state.json is an unsafe symlink or unreadable";
        return false;
    }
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

    // Durable activation is a small identity record, not an arbitrary data
    // source. Oversized/unreadable/symlinked state requires recovery and must
    // never be interpreted as a fresh empty Runtime state.
    constexpr std::uintmax_t kMaxActivationStateBytes = 1024 * 1024;
    const auto bytes = readBoundedPersistentState(
        m_statePath, kMaxActivationStateBytes);
    RuntimeActivationState recovered;
    if (!bytes || bytes->empty() || !parseState(*bytes, recovered)) {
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
    const std::string& profileId)
{
    ActivationCommitResult result;
    result.observedState = m_state;

    if (m_recoveryRequired) {
        result.status = ActivationCommitStatus::RecoveryRequired;
        result.diagnostic = "activation mutation blocked until durable state is recovered";
        return result;
    }
    if (candidate.packageId.empty() || !isLowerSha256(candidate.packageDigest)
        || profileId.empty()
        || (candidate.environment
            && candidate.environment->runtimeProfileId != profileId)) {
        result.status = ActivationCommitStatus::PreCommitFailed;
        result.diagnostic = "candidate/profile/environment identity is incomplete or inconsistent";
        return result;
    }

    RuntimeActivationState next;
    next.profileId = profileId;
    next.active = ActivePackageIdentity{candidate.packageId, candidate.packageDigest};
    next.previous = m_state.active;
    next.generation = m_state.generation + 1;
    next.environment = candidate.environment;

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
