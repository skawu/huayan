#include "FormalRuntimePackageProducer.h"
#include "runtime_native/RuntimePackageAdmission.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>

namespace eng = huayan::service::engineeringpackage;
namespace rt = huayan::infrastructure::runtime;

namespace {

std::filesystem::path examplesDir() {
#ifdef HUAYAN_EXAMPLES_DIR
    return HUAYAN_EXAMPLES_DIR;
#else
    return "examples/projects";
#endif
}

std::filesystem::path tmpDir() {
#ifdef HUAYAN_TMP_DIR
    return HUAYAN_TMP_DIR;
#else
    return std::filesystem::temp_directory_path();
#endif
}

bool hasCode(const std::vector<rt::RuntimePackageDiagnostic>& diags, const std::string& code) {
    return std::any_of(diags.begin(), diags.end(),
                       [&](const rt::RuntimePackageDiagnostic& d) { return d.code == code; });
}

std::string readAll(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void writeAll(const std::filesystem::path& p, const std::string& s) {
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out << s;
}

}  // namespace

int main() {
    std::cout << std::unitbuf;
    int failed = 0;

    const auto base = tmpDir() / "formal-pkg-p0d";
    std::error_code ec;
    std::filesystem::remove_all(base, ec);
    std::filesystem::create_directories(base, ec);

    eng::FormalRuntimePackageProducer producer;

    // -------------------------------------------------------------------------
    // A.2 / C: native admit() ACCEPTS the produced package (pump)
    // -------------------------------------------------------------------------
    {
        auto out = base / "pump";
        auto r = producer.produce(examplesDir() / "pump-station-monitoring-canonical.hy", out, "p0d-test");
        if (!r.ok) {
            std::cerr << "FAIL produce(pump): " << r.error << "\n";
            ++failed;
        } else {
            auto res = rt::RuntimePackageAdmission().admit(out);
            if (!res.admitted) {
                std::cerr << "FAIL admit(pump): ";
                for (auto& d : res.diagnostics) std::cerr << "[" << d.code << "] " << d.message << " ";
                std::cerr << "\n";
                ++failed;
            } else {
                std::cout << "PASS admit(pump) pkg=" << res.package->packageId
                          << " digest=" << res.package->packageDigest.substr(0, 12) << "\n";
            }
        }
    }

    // -------------------------------------------------------------------------
    // C: native admit() ACCEPTS the produced package (tank, non-pump generality)
    // -------------------------------------------------------------------------
    {
        auto out = base / "tank";
        auto r = producer.produce(examplesDir() / "tank-level-monitoring-canonical.hy", out, "p0d-test");
        if (!r.ok) {
            std::cerr << "FAIL produce(tank): " << r.error << "\n";
            ++failed;
        } else {
            auto res = rt::RuntimePackageAdmission().admit(out);
            if (!res.admitted) {
                std::cerr << "FAIL admit(tank): ";
                for (auto& d : res.diagnostics) std::cerr << "[" << d.code << "] " << d.message << " ";
                std::cerr << "\n";
                ++failed;
            } else {
                std::cout << "PASS admit(tank) pkg=" << res.package->packageId << "\n";
            }
        }
    }

    // -------------------------------------------------------------------------
    // C: tamper snapshot content -> PACKAGE_INTEGRITY_MISMATCH (fail-closed)
    // -------------------------------------------------------------------------
    {
        auto out = base / "tamper";
        producer.produce(examplesDir() / "pump-station-monitoring-canonical.hy", out, "p0d-test");
        auto snapPath = out / "runtime-snapshot.json";
        std::string s = readAll(snapPath);
        if (!s.empty()) {
            s[1] = (s[1] == 'x') ? 'y' : 'x';
            writeAll(snapPath, s);
        }
        auto res = rt::RuntimePackageAdmission().admit(out);
        if (res.admitted || !hasCode(res.diagnostics, "PACKAGE_INTEGRITY_MISMATCH")) {
            std::cerr << "FAIL negative(tamper): ";
            for (auto& d : res.diagnostics) std::cerr << "[" << d.code << "] " << d.message << " ";
            std::cerr << "\n";
            ++failed;
        } else {
            std::cout << "PASS negative(tamper) -> PACKAGE_INTEGRITY_MISMATCH\n";
        }
    }

    // -------------------------------------------------------------------------
    // C: missing snapshot file -> RUNTIME_SNAPSHOT_INVALID (fail-closed)
    // -------------------------------------------------------------------------
    {
        auto out = base / "missing";
        producer.produce(examplesDir() / "pump-station-monitoring-canonical.hy", out, "p0d-test");
        std::filesystem::remove(out / "runtime-snapshot.json", ec);
        auto res = rt::RuntimePackageAdmission().admit(out);
        if (res.admitted || !hasCode(res.diagnostics, "RUNTIME_SNAPSHOT_INVALID")) {
            std::cerr << "FAIL negative(missing): ";
            for (auto& d : res.diagnostics) std::cerr << "[" << d.code << "] " << d.message << " ";
            std::cerr << "\n";
            ++failed;
        } else {
            std::cout << "PASS negative(missing) -> RUNTIME_SNAPSHOT_INVALID\n";
        }
    }

    // -------------------------------------------------------------------------
    // C: malformed manifest JSON -> PACKAGE_MANIFEST_INVALID (fail-closed)
    // -------------------------------------------------------------------------
    {
        auto out = base / "broken";
        std::filesystem::create_directories(out, ec);
        writeAll(out / "manifest.json", "{ this is not valid json ");
        writeAll(out / "runtime-snapshot.json", "{}");
        auto res = rt::RuntimePackageAdmission().admit(out);
        if (res.admitted || !hasCode(res.diagnostics, "PACKAGE_MANIFEST_INVALID")) {
            std::cerr << "FAIL negative(broken): ";
            for (auto& d : res.diagnostics) std::cerr << "[" << d.code << "] " << d.message << " ";
            std::cerr << "\n";
            ++failed;
        } else {
            std::cout << "PASS negative(broken) -> PACKAGE_MANIFEST_INVALID\n";
        }
    }

    // -------------------------------------------------------------------------
    // C / A.2: the PRE-FIX (legacy) product is deterministically REJECTED by the
    // native admission (wrong contract + missing required members), proving the
    // old self-built Producer + self-built verifier was not an independent check.
    // -------------------------------------------------------------------------
    {
        auto out = base / "legacy";
        std::filesystem::create_directories(out, ec);
        std::string legacy =
            R"({"contract":"runtime-package-manifest/1","package":{"id":"x","version":"1.0.0"},)"
            R"("source":{"projectId":"p","projectRevision":"1","releaseBaselineId":"b"},)"
            R"("runtime":{"product":"huayan-runtime","contract":"runtime-package-manifest/1"},)"
            R"("snapshot":{"snapshotId":"s","path":"runtime-snapshot.json","size":0,)"
            R"("sha256":"0000000000000000000000000000000000000000000000000000000000000000"},)"
            R"("integrity":{"algorithm":"SHA-256","contract":"runtime-package-integrity/1",)"
            R"("packageDigest":"0000000000000000000000000000000000000000000000000000000000000000"},)"
            R"("environmentRequirements":[]})";
        writeAll(out / "manifest.json", legacy);
        writeAll(out / "runtime-snapshot.json", "{}");
        auto res = rt::RuntimePackageAdmission().admit(out);
        if (res.admitted) {
            std::cerr << "FAIL negative(legacy): legacy product was incorrectly accepted\n";
            ++failed;
        } else {
            std::cout << "PASS negative(legacy) rejected: ";
            for (auto& d : res.diagnostics) std::cout << d.code << " ";
            std::cout << "\n";
        }
    }

    std::cout << (failed == 0 ? "FORMAL-RUNTIME-PACKAGE PASS\n" : "FORMAL-RUNTIME-PACKAGE FAIL\n");
    return failed == 0 ? 0 : 1;
}
