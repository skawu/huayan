#include "RuntimePackageAdmission.h"

#include <algorithm>
#include <sstream>
#include <tuple>

namespace huayan::infrastructure::runtime {

std::string RuntimePackageAdmission::canonicalIntegrityBytes(
    const RuntimePackageIntegrityFacts& facts)
{
    std::ostringstream os;
    os << "huayan.runtime-package-integrity/1\n";
    os << "package\t" << facts.packageId << '\t' << facts.packageVersion << '\n';
    os << "source\t" << facts.projectId << '\t' << facts.projectRevision
       << '\t' << facts.releaseBaselineId << '\n';
    os << "snapshot\t" << facts.snapshotId << '\n';
    os << "runtime\t" << facts.runtimeProduct << '\t' << facts.runtimeContract << '\n';

    auto entries = facts.entries;
    std::sort(entries.begin(), entries.end(), [](const auto& a, const auto& b) {
        return a.path < b.path;
    });
    for (const auto& e : entries) {
        os << "entry\t" << e.path << '\t' << e.size << '\t' << e.sha256 << '\n';
    }

    auto dependencies = facts.dependencies;
    std::sort(dependencies.begin(), dependencies.end(), [](const auto& a, const auto& b) {
        return std::tie(a.id, a.version, a.sha256) < std::tie(b.id, b.version, b.sha256);
    });
    for (const auto& d : dependencies) {
        os << "dependency\t" << d.id << '\t' << d.version << '\t' << d.sha256 << '\n';
    }

    auto adapters = facts.adapters;
    std::sort(adapters.begin(), adapters.end(), [](const auto& a, const auto& b) {
        return std::tie(a.capability, a.version) < std::tie(b.capability, b.version);
    });
    for (const auto& a : adapters) {
        os << "adapter\t" << a.capability << '\t' << a.version << '\n';
    }

    auto env = facts.environmentRequirements;
    std::sort(env.begin(), env.end(), [](const auto& a, const auto& b) {
        return std::tie(a.requirementKey, a.kind, a.contract)
             < std::tie(b.requirementKey, b.kind, b.contract);
    });
    for (const auto& requirement : env) {
        os << "environment\t" << requirement.requirementKey << '\t'
           << requirement.kind << '\t' << requirement.contract << '\n';
    }
    return os.str();
}

std::string RuntimePackageAdmission::packageDigestHex(
    const RuntimePackageIntegrityFacts& facts)
{
    return sha256Hex(canonicalIntegrityBytes(facts));
}

} // namespace huayan::infrastructure::runtime
