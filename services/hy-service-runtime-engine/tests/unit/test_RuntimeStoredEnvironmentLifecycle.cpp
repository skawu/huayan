#include "EnvironmentBindingStore.h"
#include "RuntimePackageLifecycle.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using namespace huayan::infrastructure::runtime;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if (c) ++passed; else { ++failed; std::cerr << "FAIL: " << m << '\n'; } } while (0)

namespace {

void writeFile(const std::filesystem::path& path, const std::string& bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw std::runtime_error("write failed");
}

std::filesystem::path makePumpPackage(const std::filesystem::path& root)
{
    const std::string snapshot =
        "{\"contract\":\"huayan.runtime-snapshot/1\","
        "\"snapshotId\":\"snapshot-pump\","
        "\"source\":{\"projectId\":\"reference-pump\",\"projectRevision\":1,"
        "\"releaseBaselineId\":\"baseline-pump\"},"
        "\"runtimeMarker\":\"PUMP\","
        "\"objects\":[],\"bindings\":[],\"dataConnections\":[],"
        "\"environmentRequirements\":[{\"requirementKey\":\"pump-source\","
        "\"kind\":\"mqtt\",\"contract\":\"huayan.mqtt/1\"}]}";

    RuntimePackageIntegrityFacts facts;
    facts.packageId = "reference-pump-package";
    facts.packageVersion = "0.1.0-poc.1";
    facts.projectId = "reference-pump";
    facts.projectRevision = 1;
    facts.releaseBaselineId = "baseline-pump";
    facts.snapshotId = "snapshot-pump";
    facts.environmentRequirements.push_back(
        {"pump-source", "mqtt", "huayan.mqtt/1"});
    facts.entries.push_back({
        "runtime-snapshot.json",
        static_cast<std::uint64_t>(snapshot.size()),
        RuntimePackageAdmission::sha256Hex(snapshot)});
    const std::string digest = RuntimePackageAdmission::packageDigestHex(facts);

    std::ostringstream manifest;
    manifest << "{\"contract\":\"huayan.runtime-package-manifest/1\","
             << "\"package\":{\"id\":\"reference-pump-package\",\"version\":\"0.1.0-poc.1\"},"
             << "\"source\":{\"projectId\":\"reference-pump\",\"projectRevision\":1,"
             << "\"releaseBaselineId\":\"baseline-pump\"},"
             << "\"runtime\":{\"product\":\"Huayan Runtime\",\"contract\":\"huayan.runtime/1\"},"
             << "\"snapshot\":{\"snapshotId\":\"snapshot-pump\","
             << "\"path\":\"runtime-snapshot.json\",\"size\":" << snapshot.size()
             << ",\"sha256\":\"" << facts.entries.front().sha256 << "\"},"
             << "\"integrity\":{\"algorithm\":\"SHA-256\","
             << "\"contract\":\"huayan.runtime-package-integrity/1\","
             << "\"packageDigest\":\"" << digest << "\"},"
             << "\"dependencies\":[],\"resources\":[],\"adapters\":[],"
             << "\"environmentRequirements\":[{\"requirementKey\":\"pump-source\","
             << "\"kind\":\"mqtt\",\"contract\":\"huayan.mqtt/1\"}]}";

    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);
    writeFile(root / "manifest.json", manifest.str());
    writeFile(root / "runtime-snapshot.json", snapshot);
    return root;
}

EnvironmentBindingSet bindingSet(std::uint64_t revision, const std::string& endpoint)
{
    EnvironmentBindingSet set;
    set.bindingSetId = "local-reference-pump";
    set.revision = revision;
    set.runtimeProfileId = "local-runtime";
    set.updatedAt = "2026-09-30T09:15:00+08:00";
    EnvironmentBinding binding;
    binding.requirementKey = "pump-source";
    binding.kind = "mqtt";
    binding.enabled = true;
    binding.nonSecretValues["endpoint"] = endpoint;
    set.bindings.push_back(std::move(binding));
    return set;
}

} // namespace

int main()
{
    const auto root = std::filesystem::current_path() / "_poc1437_stored_env_lifecycle";
    const auto packageRoot = makePumpPackage(root / "source-package");
    const auto runtimeRoot = root / "runtime";

    RuntimePackageLifecycle lifecycle(runtimeRoot);

    const auto beforeConfig = lifecycle.admitAndActivate(
        packageRoot, "local-runtime");
    CHECK(beforeConfig.status == RuntimePackageLifecycleStatus::EnvironmentRejected,
          "Pump cannot activate before Local Runtime environment is configured");

    EnvironmentBindingStore environmentStore(runtimeRoot);
    const auto saved = environmentStore.commit(
        bindingSet(1, "tcp://localhost:1883"), 0);
    CHECK(saved.status == EnvironmentBindingStoreStatus::Committed,
          "site operator configuration is atomically persisted");

    const auto activated = lifecycle.admitAndActivate(
        packageRoot, "local-runtime");
    CHECK(activated.status == RuntimePackageLifecycleStatus::Activated,
          "saved profile environment is consumed without hidden file-path input");
    CHECK(activated.runtimeMarker == "PUMP", "Reference Pump candidate becomes active");
    CHECK(activated.environment && activated.environment->revision == 1,
          "active Runtime records saved environment revision 1");

    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered,
              "restart automatically reuses stored profile environment");
        CHECK(recovered.runtimeMarker == "PUMP", "Pump marker survives restart");
        CHECK(recovered.environment && recovered.environment->revision == 1,
              "restart proves exact stored environment provenance");
    }

    const auto saved2 = environmentStore.commit(
        bindingSet(2, "tcp://localhost:1884"), 1);
    CHECK(saved2.status == EnvironmentBindingStoreStatus::Committed,
          "operator may save explicit environment revision 2");

    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto drift = restarted.recoverActive();
        CHECK(drift.status == RuntimePackageLifecycleStatus::RecoveryRequired,
              "saved environment change never silently mutates already-active context");
    }

    const auto reactivated = lifecycle.activateStored(
        activated.packageId, activated.packageDigest, "local-runtime");
    CHECK(reactivated.status == RuntimePackageLifecycleStatus::Activated,
          "explicit reactivation accepts newly saved environment revision");
    CHECK(reactivated.environment && reactivated.environment->revision == 2,
          "reactivated Runtime records revision 2");

    std::filesystem::remove_all(root);
    std::cout << "RuntimeStoredEnvironmentLifecycle: " << passed
              << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
