#include "RuntimePackageAdmission.h"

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

std::string snapshotJson()
{
    return "{\"contract\":\"huayan.runtime-snapshot/1\","
           "\"snapshotId\":\"snapshot-A\","
           "\"source\":{\"projectId\":\"project-pump\",\"projectRevision\":1,"
           "\"releaseBaselineId\":\"baseline-A\"},"
           "\"runtimeMarker\":\"A\","
           "\"objects\":[],\"bindings\":[],\"dataConnections\":[],"
           "\"environmentRequirements\":[]}";
}

RuntimePackageIntegrityFacts baseFacts(const std::string& snapshot)
{
    RuntimePackageIntegrityFacts f;
    f.packageId = "pkg-A";
    f.packageVersion = "0.0.0-poc.1";
    f.projectId = "project-pump";
    f.projectRevision = 1;
    f.releaseBaselineId = "baseline-A";
    f.snapshotId = "snapshot-A";
    f.entries.push_back({"runtime-snapshot.json",
                         static_cast<std::uint64_t>(snapshot.size()),
                         RuntimePackageAdmission::sha256Hex(snapshot)});
    return f;
}

std::string manifestJson(const RuntimePackageIntegrityFacts& f,
                         std::string dependencyVersion = {})
{
    const auto& s = f.entries.front();
    std::ostringstream out;
    out << "{\"contract\":\"huayan.runtime-package-manifest/1\","
        << "\"package\":{\"id\":\"" << f.packageId << "\",\"version\":\"" << f.packageVersion << "\"},"
        << "\"source\":{\"projectId\":\"" << f.projectId << "\",\"projectRevision\":" << f.projectRevision
        << ",\"releaseBaselineId\":\"" << f.releaseBaselineId << "\"},"
        << "\"runtime\":{\"product\":\"" << f.runtimeProduct
        << "\",\"contract\":\"" << f.runtimeContract << "\"},"
        << "\"snapshot\":{\"snapshotId\":\"" << f.snapshotId
        << "\",\"path\":\"runtime-snapshot.json\",\"size\":" << s.size
        << ",\"sha256\":\"" << s.sha256 << "\"},"
        << "\"integrity\":{\"algorithm\":\"SHA-256\","
        << "\"contract\":\"huayan.runtime-package-integrity/1\","
        << "\"packageDigest\":\"" << RuntimePackageAdmission::packageDigestHex(f) << "\"},"
        << "\"dependencies\":[";
    for (std::size_t i = 0; i < f.dependencies.size(); ++i) {
        if (i) out << ',';
        const auto& d = f.dependencies[i];
        const std::string version = dependencyVersion.empty() ? d.version : dependencyVersion;
        out << "{\"id\":\"" << d.id << "\",\"version\":\"" << version
            << "\",\"sha256\":\"" << d.sha256 << "\"}";
    }
    out << "],\"resources\":[],\"adapters\":[";
    for (std::size_t i = 0; i < f.adapters.size(); ++i) {
        if (i) out << ',';
        const auto& a = f.adapters[i];
        out << "{\"capability\":\"" << a.capability << "\",\"version\":\"" << a.version << "\"}";
    }
    out << "],\"environmentRequirements\":[]}";
    return out.str();
}

struct Fixture {
    std::filesystem::path root;
    std::string snapshot{snapshotJson()};
    RuntimePackageIntegrityFacts facts{baseFacts(snapshot)};

    explicit Fixture(const char* suffix)
        : root(std::filesystem::current_path() / (std::string("_poc1437_target_") + suffix))
    {
        std::filesystem::remove_all(root);
        std::filesystem::create_directories(root);
        writeFile(root / "runtime-snapshot.json", snapshot);
    }
    ~Fixture() { std::filesystem::remove_all(root); }
};

bool hasCode(const RuntimePackageAdmissionResult& r, const char* code)
{
    for (const auto& d : r.diagnostics) if (d.code == code) return true;
    return false;
}

RuntimeAdmissionTarget targetWith(const std::vector<RuntimePackageDependencyFact>& deps,
                                  const std::vector<RuntimePackageAdapterFact>& adapters = {})
{
    RuntimeAdmissionTarget target;
    target.installedDependencies = deps;
    target.supportedAdapters = adapters;
    return target;
}

} // namespace

int main()
{
    const RuntimePackageDependencyFact dep{"component.pump", "1.2.3", std::string(64, 'a')};
    const RuntimePackageAdapterFact mqtt{"mqtt", "1.0.0"};

    {
        Fixture f("exact");
        f.facts.dependencies.push_back(dep);
        f.facts.adapters.push_back(mqtt);
        writeFile(f.root / "manifest.json", manifestJson(f.facts));
        const auto r = RuntimePackageAdmission(targetWith({dep}, {mqtt})).admit(f.root);
        CHECK(r.admitted, "exact dependency and adapter facts admit package");
        CHECK(r.package && r.package->resolvedDependencies.size() == 1,
              "resolved dependency set is carried by admitted handle");
    }

    {
        Fixture f("missing");
        f.facts.dependencies.push_back(dep);
        writeFile(f.root / "manifest.json", manifestJson(f.facts));
        const auto r = RuntimePackageAdmission({}).admit(f.root);
        CHECK(!r.admitted, "missing dependency rejects package");
        CHECK(hasCode(r, "PACKAGE_DEPENDENCY_MISSING"), "missing dependency diagnostic is stable");
    }

    {
        Fixture f("version");
        f.facts.dependencies.push_back(dep);
        writeFile(f.root / "manifest.json", manifestJson(f.facts));
        const auto r = RuntimePackageAdmission(
            targetWith({{"component.pump", "1.2.4", dep.sha256}})).admit(f.root);
        CHECK(!r.admitted, "wrong dependency version rejects package");
        CHECK(hasCode(r, "PACKAGE_DEPENDENCY_VERSION_MISMATCH"), "version diagnostic is stable");
    }

    {
        Fixture f("digest");
        f.facts.dependencies.push_back(dep);
        writeFile(f.root / "manifest.json", manifestJson(f.facts));
        const auto r = RuntimePackageAdmission(
            targetWith({{"component.pump", "1.2.3", std::string(64, 'b')}})).admit(f.root);
        CHECK(!r.admitted, "wrong dependency digest rejects package");
        CHECK(hasCode(r, "PACKAGE_DEPENDENCY_DIGEST_MISMATCH"), "digest diagnostic is stable");
    }

    {
        Fixture f("adapter");
        f.facts.adapters.push_back(mqtt);
        writeFile(f.root / "manifest.json", manifestJson(f.facts));
        const auto r = RuntimePackageAdmission({}).admit(f.root);
        CHECK(!r.admitted, "missing Adapter capability rejects package");
        CHECK(hasCode(r, "RUNTIME_CONTRACT_UNSUPPORTED"), "adapter diagnostic is stable");
    }

    {
        Fixture f("latest");
        f.facts.dependencies.push_back(dep);
        writeFile(f.root / "manifest.json", manifestJson(f.facts, "latest"));
        const auto r = RuntimePackageAdmission(targetWith({dep})).admit(f.root);
        CHECK(!r.admitted, "latest selector rejects before dependency resolution");
        CHECK(hasCode(r, "PACKAGE_MANIFEST_INVALID"), "latest selector is a manifest contract failure");
    }

    {
        Fixture f("runtime-contract");
        f.facts.runtimeContract = "huayan.runtime/999";
        writeFile(f.root / "manifest.json", manifestJson(f.facts));
        const auto r = RuntimePackageAdmission({}).admit(f.root);
        CHECK(!r.admitted, "unsupported Runtime contract rejects package");
        CHECK(hasCode(r, "RUNTIME_CONTRACT_UNSUPPORTED"), "Runtime target diagnostic is stable");
    }

    // Pipeline-order regression: syntactically valid dependency declaration is
    // changed without recomputing packageDigest. Integrity must reject first;
    // target lookup must never turn this into PACKAGE_DEPENDENCY_MISSING.
    {
        Fixture f("integrity-before-dependency");
        f.facts.dependencies.push_back(dep);
        std::string manifest = manifestJson(f.facts);
        const auto pos = manifest.find("component.pump");
        CHECK(pos != std::string::npos, "fixture contains dependency identity");
        if (pos != std::string::npos) manifest.replace(pos, std::string("component.pump").size(), "component.fake");
        writeFile(f.root / "manifest.json", manifest);
        const auto r = RuntimePackageAdmission({}).admit(f.root);
        CHECK(!r.admitted, "tampered dependency declaration is rejected");
        CHECK(hasCode(r, "PACKAGE_INTEGRITY_MISMATCH"), "integrity fails before target dependency resolution");
        CHECK(!hasCode(r, "PACKAGE_DEPENDENCY_MISSING"), "dependency resolution is not reached after integrity failure");
    }

    std::cout << "RuntimePackageAdmissionTarget: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
