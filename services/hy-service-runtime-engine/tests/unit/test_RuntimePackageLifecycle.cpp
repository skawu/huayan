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

PackageSource makePackage(const std::filesystem::path& parent,
                          const std::string& suffix,
                          std::uint64_t revision)
{
    PackageSource p;
    p.root = parent / ("package-" + suffix);
    p.packageId = "pkg-" + suffix;
    p.marker = suffix;
    const std::string snapshotId = "snapshot-" + suffix;
    const std::string baselineId = "baseline-" + suffix;

    std::ostringstream snap;
    snap << "{\"contract\":\"huayan.runtime-snapshot/1\","
         << "\"snapshotId\":\"" << snapshotId << "\","
         << "\"source\":{\"projectId\":\"project-pump\",\"projectRevision\":" << revision
         << ",\"releaseBaselineId\":\"" << baselineId << "\"},"
         << "\"runtimeMarker\":\"" << suffix << "\","
         << "\"objects\":[],\"bindings\":[],\"dataConnections\":[],"
         << "\"environmentRequirements\":[]}";
    p.snapshot = snap.str();

    RuntimePackageIntegrityFacts facts;
    facts.packageId = p.packageId;
    facts.packageVersion = "0.0.0-poc.1";
    facts.projectId = "project-pump";
    facts.projectRevision = revision;
    facts.releaseBaselineId = baselineId;
    facts.snapshotId = snapshotId;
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
             << "\"environmentRequirements\":[]}";

    std::filesystem::remove_all(p.root);
    std::filesystem::create_directories(p.root);
    writeFile(p.root / "runtime-snapshot.json", p.snapshot);
    writeFile(p.root / "manifest.json", manifest.str());
    return p;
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

    const auto activeA = lifecycle.admitAndActivate(packageA.root, "local-runtime", "env-local");
    CHECK(activeA.status == RuntimePackageLifecycleStatus::Activated, "A activates");
    CHECK(activeA.runtimeMarker == "A", "A runtime marker is observable");
    CHECK(activeA.packageDigest == packageA.digest, "A digest preserved");

    // P1/P2: mutate mutable/export source after capture. Restart must resolve the
    // retained immutable package, not the original source tree/ProjectDocument.
    writeFile(packageA.root / "runtime-snapshot.json", packageA.snapshot + " tampered-after-capture");
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered,
              "restart reconstructs active package from retained bytes");
        CHECK(recovered.runtimeMarker == "A", "restart recovers A marker without source package");
    }

    // P3: tampered B is rejected before candidate/activation; A remains active.
    writeFile(packageB.root / "runtime-snapshot.json", packageB.snapshot + " x");
    const auto rejectedB = lifecycle.admitAndActivate(packageB.root, "local-runtime", "env-local");
    CHECK(rejectedB.status == RuntimePackageLifecycleStatus::Rejected, "tampered B is rejected");
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.runtimeMarker == "A", "rejected B leaves A authoritative");
    }

    packageB = makePackage(sourceRoot, "B", 2);
    const auto activeB = lifecycle.admitAndActivate(packageB.root, "local-runtime", "env-local");
    CHECK(activeB.status == RuntimePackageLifecycleStatus::Activated, "valid B activates");
    CHECK(activeB.runtimeMarker == "B", "B marker becomes active");

    // P8: full reconstruction from retained immutable bytes returns B marker.
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.status == RuntimePackageLifecycleStatus::ActiveRecovered, "B restart recovers");
        CHECK(recovered.runtimeMarker == "B", "B marker survives restart");
    }

    // P9: rollback reactivates retained A through the exact same protocol.
    const auto rollback = lifecycle.activateStored(
        activeA.packageId, activeA.packageDigest, "local-runtime", "env-local");
    CHECK(rollback.status == RuntimePackageLifecycleStatus::Activated, "retained A rollback activates");
    CHECK(rollback.runtimeMarker == "A", "rollback marker returns to A");
    {
        RuntimePackageLifecycle restarted(runtimeRoot);
        const auto recovered = restarted.recoverActive();
        CHECK(recovered.runtimeMarker == "A", "rollback A survives restart");
    }

    std::filesystem::remove_all(root);
    std::cout << "RuntimePackageLifecycle: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
