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

struct PackageSource {
    std::filesystem::path root;
    std::string packageId;
    std::string marker;
    std::string snapshot;
    std::string digest;
};

std::string environmentRequirementsJson(bool requiresEnvironment)
{
    return requiresEnvironment
        ? "[{\"requirementKey\":\"pump-source\",\"kind\":\"mqtt\",\"contract\":\"huayan.mqtt/1\"}]"
        : "[]";
}

PackageSource makePackage(const std::filesystem::path& parent,
                          const std::string& suffix,
                          std::uint64_t revision,
                          bool requiresEnvironment = false)
{
    PackageSource p;
    p.root = parent / ("package-" + suffix);
    p.packageId = "pkg-" + suffix;
    p.marker = suffix;
    const std::string snapshotId = "snapshot-" + suffix;
    const std::string baselineId = "baseline-" + suffix;
    const std::string env = environmentRequirementsJson(requiresEnvironment);

    std::ostringstream snap;
    snap << "{\"contract\":\"huayan.runtime-snapshot/1\","
         << "\"snapshotId\":\"" << snapshotId << "\","
         << "\"source\":{\"projectId\":\"project-pump\",\"projectRevision\":" << revision
         << ",\"releaseBaselineId\":\"" << baselineId << "\"},"
         << "\"runtimeMarker\":\"" << suffix << "\","
         << "\"objects\":[],\"bindings\":[],\"dataConnections\":[],"
         << "\"environmentRequirements\":" << env << "}";
    p.snapshot = snap.str();

    RuntimePackageIntegrityFacts facts;
    facts.packageId = p.packageId;
    facts.packageVersion = "0.0.0-poc.1";
    facts.projectId = "project-pump";
    facts.projectRevision = revision;
    facts.releaseBaselineId = baselineId;
    facts.snapshotId = snapshotId;
    if (requiresEnvironment) {
        facts.environmentRequirements.push_back(
            {"pump-source", "mqtt", "huayan.mqtt/1"});
    }
    facts.entries.push_back({"runtime-snapshot.json",
                             static_cast<std::uint64_t>(p.snapshot.size()),
                             RuntimePackageAdmission::sha256Hex(p.snapshot)});
    p.digest = RuntimePackageAdmission::packageDigestHex(facts);

    std::ostringstream manifest;
    manifest << "{\"contract\":\"huayan.runtime-package-manifest/1\","
             << "\"package\":{\"id\":\"" << p.packageId << "\",\"version\":\"0.0.0-poc.1\"},"
             << "\"source\":{\"projectId\":\"project-pump\",\"projectRevision\":" << revision
             << ",\"releaseBaselineId\":\"" << baselineId << "\"},"
             << "\"runtime\":{\"product\":\"" << facts.runtimeProduct
             << "\",\"contract\":\"" << facts.runtimeContract << "\"},"
             << "\"snapshot\":{\"snapshotId\":\"" << snapshotId
             << "\",\"path\":\"runtime-snapshot.json\",\"size\":" << p.snapshot.size()
             << ",\"sha256\":\"" << facts.entries.front().sha256 << "\"},"
             << "\"integrity\":{\"algorithm\":\"SHA-256\","
             << "\"contract\":\"huayan.runtime-package-integrity/1\","
             << "\"packageDigest\":\"" << p.digest << "\"},"
             << "\"dependencies\":[],\"resources\":[],\"adapters\":[],"
             << "\"environmentRequirements\":" << env << "}";

    std::filesystem::remove_all(p.root);
    std::filesystem::create_directories(p.root);
    writeFile(p.root / "runtime-snapshot.json", p.snapshot);
    writeFile(p.root / "manifest.json", manifest.str());
    return p;
}

std::string bindingSetJson(std::uint64_t revision, const std::string& endpoint)
{
    return "{\"contract\":\"huayan.environment-binding-set/1\","
           "\"bindingSetId\":\"local-trial\","
           "\"revision\":" + std::to_string(revision) + ","
           "\"runtimeProfileId\":\"local-runtime\","
           "\"bindings\":[{\"requirementKey\":\"pump-source\","
           "\"kind\":\"mqtt\",\"enabled\":true,"
           "\"nonSecretValues\":{\"endpoint\":\"" + endpoint + "\"}}],"
           "\"updatedAt\":\"2026-09-30T08:30:00+08:00\"}";
}

} // namespace

int main()
{
    const auto root = std::filesystem::current_path() / "_poc1437_lifecycle";
    const auto sourceRoot = root / "source";
    const auto runtimeRoot = root / "runtime";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(sourceRoot);

    auto packageA = makePackage(sourceRoot, "A", 1);
    auto packageB = makePackage(sourceRoot, "B", 2);

    RuntimePackageLifecycle lifecycle(runtimeRoot);

    const auto activeA = lifecycle.admitAndActivate(packageA.root, "local-runtime");
    CHECK(activeA.status == RuntimePackageLifecycleStatus::Activated, "A activates");
    CHECK(activeA.runtimeMarker == "A", "A runtime marker is observable");
    CHECK(activeA.packageDigest == packageA.digest, "A digest preserved");

    // A persisted marker is a durable commit boundary. Existing-but-corrupt
    // marker bytes may not be mistaken for "no marker", then remove_all() the
    // previously stored immutable artifact on a new import attempt.
    {
        RuntimePackageStore retained(runtimeRoot);
        const auto markerPath = runtimeRoot / "packages" / activeA.packageDigest
                              / "committed.marker";
        const auto storedManifest = runtimeRoot / "packages" / activeA.packageDigest
                                  / "artifact" / "manifest.json";
        const std::string goodMarker =
            activeA.packageId + "\n" + activeA.packageDigest + "\n";
        const auto admission = RuntimePackageAdmission{}.admit(packageA.root);
        CHECK(admission.admitted && admission.package,
              "untampered source A admits before marker-recovery test");
        writeFile(markerPath, std::string(1024 * 1024 + 129, 'x'));
        CHECK(!retained.resolve(activeA.packageId, activeA.packageDigest),
              "oversized committed.marker is not a resolvable package");
        if (admission.package) {
            const auto attempt = retained.commit(*admission.package);
            CHECK(!attempt.committed,
                  "oversized existing marker cannot become successful import");
        }
        CHECK(std::filesystem::exists(storedManifest),
              "rejected oversized marker never deletes committed artifact");
        CHECK(std::filesystem::file_size(markerPath) == 1024 * 1024 + 129,
              "marker remains untouched after rejected import");

        writeFile(markerPath, "broken-marker");
        if (admission.package) {
            const auto attempt = retained.commit(*admission.package);
            CHECK(!attempt.committed,
                  "malformed existing marker cannot be treated as absent");
        }
        CHECK(std::filesystem::exists(storedManifest),
              "short invalid marker also preserves committed artifact");

        writeFile(markerPath, goodMarker);
        CHECK(retained.resolve(activeA.packageId, activeA.packageDigest).has_value(),
              "restored valid marker resolves the retained package");
    }

    writeFile(packageA.root / "runtime-snapshot.json", packageA.snapshot + " tampered-after-capture");
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered,
              "restart reconstructs active package from retained bytes");
        CHECK(recovered.runtimeMarker == "A", "restart recovers A marker without source package");
    }

    writeFile(packageB.root / "runtime-snapshot.json", packageB.snapshot + " x");
    const auto rejectedB = lifecycle.admitAndActivate(packageB.root, "local-runtime");
    CHECK(rejectedB.status == RuntimePackageLifecycleStatus::Rejected, "tampered B is rejected");
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.runtimeMarker == "A", "rejected B leaves A authoritative");
    }

    packageB = makePackage(sourceRoot, "B", 2);
    const auto activeB = lifecycle.admitAndActivate(packageB.root, "local-runtime");
    CHECK(activeB.status == RuntimePackageLifecycleStatus::Activated, "valid B activates");
    CHECK(activeB.runtimeMarker == "B", "B marker becomes active");

    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered, "B restart recovers");
        CHECK(recovered.runtimeMarker == "B", "B marker survives restart");
    }

    const auto rollback = lifecycle.activateStored(
        activeA.packageId, activeA.packageDigest, "local-runtime");
    CHECK(rollback.status == RuntimePackageLifecycleStatus::Activated, "retained A rollback activates");
    CHECK(rollback.runtimeMarker == "A", "rollback marker returns to A");
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.runtimeMarker == "A", "rollback A survives restart");
    }

    // A brand-new lifecycle instance must be able to activate a retained B
    // without first calling recoverActive(): previous=A and generation=4 must
    // be read from disk, not recreated from an empty in-memory selection.
    {
        RuntimePackageLifecycle freshProcess(runtimeRoot);
        const auto activatedB = freshProcess.activateStored(
            activeB.packageId, activeB.packageDigest, "local-runtime");
        CHECK(activatedB.status == RuntimePackageLifecycleStatus::Activated,
              "fresh lifecycle reactivates retained B without an explicit recoverActive call");
        RuntimeActivationStore durable(runtimeRoot);
        CHECK(durable.recover(), "direct restart activation is durably readable");
        CHECK(durable.state().generation == 4,
              "fresh lifecycle activation preserves and increments the durable generation");
        CHECK(durable.state().previous
                  && durable.state().previous->packageId == activeA.packageId,
              "fresh lifecycle activation retains previously active A");
    }

    // #1404 / S0 environment-bound lifecycle.
    const auto envRuntimeRoot = root / "runtime-env";
    const auto envBindingPath = root / "environment-binding-set.json";
    auto pumpPackage = makePackage(sourceRoot, "PUMP", 3, true);
    RuntimePackageLifecycle envLifecycle(envRuntimeRoot);

    const auto missingBinding = envLifecycle.admitAndActivate(
        pumpPackage.root, "local-runtime", envBindingPath);
    CHECK(missingBinding.status == RuntimePackageLifecycleStatus::EnvironmentRejected,
          "package requiring pump-source cannot activate without binding set");
    {
        RuntimePackageLifecycle restarted(envRuntimeRoot);
        const auto recovered = restarted.recoverActive(envBindingPath);
        CHECK(recovered.status == RuntimePackageLifecycleStatus::NoActive,
              "missing binding creates no active selection");
    }

    writeFile(envBindingPath, bindingSetJson(1, "tcp://localhost:1883"));
    const auto pumpActive = envLifecycle.admitAndActivate(
        pumpPackage.root, "local-runtime", envBindingPath);
    CHECK(pumpActive.status == RuntimePackageLifecycleStatus::Activated,
          "explicit localhost MQTT binding permits activation");
    CHECK(pumpActive.environment && pumpActive.environment->revision == 1,
          "activation exposes binding revision 1");
    const auto digestV1 = pumpActive.environment
        ? pumpActive.environment->nonSecretDigest : std::string{};

    {
        RuntimePackageLifecycle restarted(envRuntimeRoot);
        const auto recovered = restarted.recoverActive(envBindingPath);
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered,
              "restart with unchanged binding revision recovers Pump");
        CHECK(recovered.environment && recovered.environment->revision == 1,
              "restart preserves binding revision 1");
    }

    writeFile(envBindingPath, bindingSetJson(2, "tcp://localhost:1884"));
    {
        RuntimePackageLifecycle restarted(envRuntimeRoot);
        const auto recovered = restarted.recoverActive(envBindingPath);
        CHECK(recovered.status == RuntimePackageLifecycleStatus::RecoveryRequired,
              "changed site binding does not silently alter active context on restart");
        CHECK(recovered.environment && recovered.environment->revision == 2,
              "changed binding revision is visible in recovery diagnostic result");
    }

    const auto reactivated = envLifecycle.activateStored(
        pumpActive.packageId, pumpActive.packageDigest,
        "local-runtime", envBindingPath);
    CHECK(reactivated.status == RuntimePackageLifecycleStatus::Activated,
          "explicit reactivation consumes binding revision 2");
    CHECK(reactivated.environment && reactivated.environment->revision == 2,
          "reactivation records binding revision 2");
    CHECK(reactivated.environment
              && reactivated.environment->nonSecretDigest != digestV1,
          "endpoint/revision change produces different binding digest while package digest is unchanged");
    CHECK(reactivated.packageDigest == pumpActive.packageDigest,
          "site endpoint change does not rebuild/change RuntimePackage digest");

    {
        RuntimePackageLifecycle restarted(envRuntimeRoot);
        const auto recovered = restarted.recoverActive(envBindingPath);
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered,
              "restart after explicit reactivation accepts revision 2");
        CHECK(recovered.environment && recovered.environment->revision == 2,
              "revision 2 remains durable activation provenance");
    }

    std::filesystem::remove_all(root);
    std::cout << "RuntimePackageLifecycle: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
