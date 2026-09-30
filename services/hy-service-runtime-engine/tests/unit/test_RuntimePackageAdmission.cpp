#include "RuntimePackageAdmission.h"

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

using huayan::infrastructure::runtime::RuntimeAdmissionTarget;
using huayan::infrastructure::runtime::RuntimePackageAdapterFact;
using huayan::infrastructure::runtime::RuntimePackageAdmission;
using huayan::infrastructure::runtime::RuntimePackageDependencyFact;
using huayan::infrastructure::runtime::RuntimePackageIntegrityEntry;
using huayan::infrastructure::runtime::RuntimePackageIntegrityFacts;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if(c)++passed; else{++failed;std::cerr<<"FAIL:"<<m<<std::endl;} } while(0)

namespace {

void writeFile(const std::filesystem::path& path, const std::string& bytes)
{
    std::filesystem::create_directories(path.parent_path());
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    if (!out) throw std::runtime_error("failed to write test file");
}

std::string snapshotJson(std::string marker = "A", std::uint64_t revision = 1,
                         std::string snapshotId = "snapshot-A")
{
    std::ostringstream os;
    os << "{"
       << "\"contract\":\"huayan.runtime-snapshot/1\","
       << "\"snapshotId\":\"" << snapshotId << "\","
       << "\"source\":{\"projectId\":\"project-pump\",\"projectRevision\":" << revision
       << ",\"releaseBaselineId\":\"baseline-A\"},"
       << "\"runtimeMarker\":\"" << marker << "\","
       << "\"objects\":[],\"bindings\":[],\"dataConnections\":[],"
       << "\"environmentRequirements\":[]"
       << "}";
    return os.str();
}

RuntimePackageIntegrityFacts factsFor(const std::string& snapshot)
{
    RuntimePackageIntegrityFacts facts;
    facts.packageId = "pkg-pump-A";
    facts.packageVersion = "0.0.0-poc.1";
    facts.projectId = "project-pump";
    facts.projectRevision = 1;
    facts.releaseBaselineId = "baseline-A";
    facts.snapshotId = "snapshot-A";
    facts.entries.push_back(RuntimePackageIntegrityEntry{
        "runtime-snapshot.json",
        static_cast<std::uint64_t>(snapshot.size()),
        RuntimePackageAdmission::sha256Hex(snapshot)});
    return facts;
}

std::string manifestJson(const RuntimePackageIntegrityFacts& facts,
                         std::string integrityContract = "huayan.runtime-package-integrity/1")
{
    const auto& snapshot = facts.entries.front();
    std::ostringstream os;
    os << "{"
       << "\"contract\":\"huayan.runtime-package-manifest/1\","
       << "\"package\":{\"id\":\"" << facts.packageId << "\",\"version\":\""
       << facts.packageVersion << "\"},"
       << "\"source\":{\"projectId\":\"" << facts.projectId
       << "\",\"projectRevision\":" << facts.projectRevision
       << ",\"releaseBaselineId\":\"" << facts.releaseBaselineId << "\"},"
       << "\"runtime\":{\"product\":\"" << facts.runtimeProduct
       << "\",\"contract\":\"" << facts.runtimeContract << "\"},"
       << "\"snapshot\":{\"snapshotId\":\"" << facts.snapshotId
       << "\",\"path\":\"runtime-snapshot.json\",\"size\":" << snapshot.size
       << ",\"sha256\":\"" << snapshot.sha256 << "\"},"
       << "\"integrity\":{\"algorithm\":\"SHA-256\",\"contract\":\""
       << integrityContract << "\",\"packageDigest\":\""
       << RuntimePackageAdmission::packageDigestHex(facts) << "\"},"
       << "\"dependencies\":[";
    for (std::size_t i = 0; i < facts.dependencies.size(); ++i) {
        if (i) os << ',';
        const auto& d = facts.dependencies[i];
        os << "{\"id\":\"" << d.id << "\",\"version\":\"" << d.version
           << "\",\"sha256\":\"" << d.sha256 << "\"}";
    }
    os << "],\"resources\":[],\"adapters\":[";
    for (std::size_t i = 0; i < facts.adapters.size(); ++i) {
        if (i) os << ',';
        const auto& a = facts.adapters[i];
        os << "{\"capability\":\"" << a.capability << "\",\"version\":\""
           << a.version << "\"}";
    }
    os << "],\"environmentRequirements\":[]}";
    return os.str();
}

struct PackageFixture {
    std::filesystem::path root;
    std::string snapshot;
    RuntimePackageIntegrityFacts facts;

    explicit PackageFixture(const std::string& suffix)
    {
        root = std::filesystem::current_path() / ("_poc1437_" + suffix);
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);
        snapshot = snapshotJson();
        facts = factsFor(snapshot);
        rewrite();
    }

    void rewrite()
    {
        writeFile(root / "runtime-snapshot.json", snapshot);
        writeFile(root / "manifest.json", manifestJson(facts));
    }

    ~PackageFixture() { std::filesystem::remove_all(root); }
};

bool hasCode(const huayan::infrastructure::runtime::RuntimePackageAdmissionResult& result,
             const std::string& code)
{
    for (const auto& diagnostic : result.diagnostics) {
        if (diagnostic.code == code) return true;
    }
    return false;
}

} // namespace

int main()
{
    CHECK(RuntimePackageAdmission::sha256Hex("") ==
              "e3b0c44298fc1c149afbf4c8996fb92427ae41e4649b934ca495991b7852b855",
          "SHA-256 empty vector");
    CHECK(RuntimePackageAdmission::sha256Hex("abc") ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "SHA-256 abc vector");

    RuntimePackageAdmission admission;

    {
        PackageFixture f("valid");
        const auto result = admission.admit(f.root);
        CHECK(result.admitted, "valid canonical package is admitted");
        CHECK(result.package.has_value(), "admitted package handle exists");
        if (result.package) {
            CHECK(result.package->packageId == "pkg-pump-A", "package identity preserved");
            CHECK(result.package->snapshotId == "snapshot-A", "snapshot identity preserved");
        }
    }

    {
        PackageFixture f("tamper");
        writeFile(f.root / "runtime-snapshot.json", f.snapshot + " ");
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "one-byte mutation is rejected");
        CHECK(hasCode(result, "PACKAGE_INTEGRITY_MISMATCH"), "tamper diagnostic is integrity mismatch");
    }

    {
        PackageFixture f("integrity-contract");
        writeFile(f.root / "manifest.json",
                  manifestJson(f.facts, "huayan.runtime-package-integrity/999"));
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "unsupported integrity contract is rejected");
        CHECK(hasCode(result, "PACKAGE_FORMAT_UNSUPPORTED"), "unsupported integrity diagnostic");
    }

    {
        PackageFixture f("runtime-contract");
        f.facts.runtimeContract = "huayan.runtime/999";
        f.rewrite();
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "unsupported Runtime contract is rejected");
        CHECK(hasCode(result, "RUNTIME_CONTRACT_UNSUPPORTED"), "Runtime contract diagnostic");
    }

    {
        PackageFixture f("extra-resource");
        writeFile(f.root / "resources" / "unexpected.bin", "not-listed");
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "unexpected integrity-covered resource is rejected");
        CHECK(hasCode(result, "PACKAGE_INTEGRITY_MISMATCH"), "extra resource diagnostic");
    }

    {
        PackageFixture f("source-mismatch");
        f.snapshot = snapshotJson("A", 2);
        f.facts = factsFor(f.snapshot);
        f.facts.projectRevision = 1;
        f.rewrite();
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "snapshot source identity mismatch is rejected");
        CHECK(hasCode(result, "RUNTIME_SNAPSHOT_REFERENCE_UNRESOLVED"), "source mismatch diagnostic");
    }

    {
        PackageFixture f("snapshot-id-mismatch");
        f.snapshot = snapshotJson("A", 1, "snapshot-other");
        f.facts = factsFor(f.snapshot);
        f.facts.snapshotId = "snapshot-A";
        f.rewrite();
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "snapshot identity mismatch is rejected after integrity");
        CHECK(hasCode(result, "RUNTIME_SNAPSHOT_REFERENCE_UNRESOLVED"), "snapshot id mismatch diagnostic");
    }

    const RuntimePackageDependencyFact requiredDep{
        "runtime-lib", "1.2.3", std::string(64, 'd')};

    {
        PackageFixture f("dep-missing");
        f.facts.dependencies.push_back(requiredDep);
        f.rewrite();
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "missing exact dependency is rejected");
        CHECK(hasCode(result, "PACKAGE_DEPENDENCY_MISSING"), "missing dependency diagnostic");
    }

    {
        PackageFixture f("dep-version");
        f.facts.dependencies.push_back(requiredDep);
        f.rewrite();
        RuntimeAdmissionTarget target;
        target.installedDependencies.push_back({"runtime-lib", "1.2.4", requiredDep.sha256});
        const auto result = RuntimePackageAdmission(target).admit(f.root);
        CHECK(!result.admitted, "wrong dependency version is rejected");
        CHECK(hasCode(result, "PACKAGE_DEPENDENCY_VERSION_MISMATCH"), "dependency version diagnostic");
    }

    {
        PackageFixture f("dep-digest");
        f.facts.dependencies.push_back(requiredDep);
        f.rewrite();
        RuntimeAdmissionTarget target;
        target.installedDependencies.push_back({"runtime-lib", "1.2.3", std::string(64, 'e')});
        const auto result = RuntimePackageAdmission(target).admit(f.root);
        CHECK(!result.admitted, "wrong dependency digest is rejected");
        CHECK(hasCode(result, "PACKAGE_DEPENDENCY_DIGEST_MISMATCH"), "dependency digest diagnostic");
    }

    {
        PackageFixture f("dep-success");
        f.facts.dependencies.push_back(requiredDep);
        f.facts.adapters.push_back(RuntimePackageAdapterFact{"mqtt", "1"});
        f.rewrite();
        RuntimeAdmissionTarget target;
        target.installedDependencies.push_back(requiredDep);
        target.supportedAdapters.push_back({"mqtt", "1"});
        const auto result = RuntimePackageAdmission(target).admit(f.root);
        CHECK(result.admitted, "exact dependency and Adapter facts admit package");
        CHECK(result.package && result.package->resolvedDependencies.size() == 1,
              "resolved dependency is retained in admitted handle");
    }

    {
        PackageFixture f("adapter-missing");
        f.facts.adapters.push_back(RuntimePackageAdapterFact{"mqtt", "1"});
        f.rewrite();
        const auto result = admission.admit(f.root);
        CHECK(!result.admitted, "unsupported Adapter capability is rejected");
        CHECK(hasCode(result, "RUNTIME_CONTRACT_UNSUPPORTED"), "Adapter capability diagnostic");
    }

    std::cout << "RuntimePackageAdmission: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
