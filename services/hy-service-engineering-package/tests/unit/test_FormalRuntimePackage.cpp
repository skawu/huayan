#include "FormalRuntimePackageProducer.h"
#include "FormalRuntimePackageAdmission.h"

#include <rapidjson/document.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>

#ifndef HUAYAN_EXAMPLES_DIR
#define HUAYAN_EXAMPLES_DIR "."
#endif
#ifndef HUAYAN_TMP_DIR
#define HUAYAN_TMP_DIR "."
#endif

namespace fs = std::filesystem;

static int failures = 0;
#define CHECK(cond, msg)                                                            \
    do {                                                                            \
        if (!(cond)) {                                                              \
            std::cerr << "FAIL: " << (msg) << "\n";                                \
            ++failures;                                                             \
        } else {                                                                    \
            std::cout << "PASS: " << (msg) << "\n";                                \
        }                                                                           \
    } while (0)

static std::string readFile(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    if (!in) return {};
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

static void writeFile(const fs::path& p, const std::string& c) {
    std::ofstream out(p, std::ios::binary);
    out << c;
}

static std::string manifestEnvReqKey(const fs::path& manifestPath) {
    const std::string j = readFile(manifestPath);
    rapidjson::Document m;
    m.Parse(j.c_str());
    if (!m.HasMember("environmentRequirements") || !m["environmentRequirements"].IsArray()) return "";
    for (const auto& r : m["environmentRequirements"].GetArray()) {
        if (r.HasMember("requirementKey")) return r["requirementKey"].GetString();
    }
    return "";
}

int main() {
    std::cout << std::unitbuf;  // flush each line so a crash shows progress
    const fs::path examples = HUAYAN_EXAMPLES_DIR;
    const fs::path tmp = HUAYAN_TMP_DIR;
    const fs::path outRoot = tmp / "formal-package-test";
    std::error_code ec;
    fs::create_directories(outRoot, ec);

    huayan::service::engineeringpackage::FormalRuntimePackageProducer producer;
    huayan::service::engineeringpackage::FormalRuntimePackageAdmission admission;

    // ---------- 1. Produce from a REAL pump Designer project ----------
    const fs::path pumpProj = examples / "pump-station-monitoring-canonical.hy";
    const fs::path pumpOut = outRoot / "pump";
    auto pump = producer.produce(pumpProj, pumpOut, "unit-test");
    CHECK(pump.ok, "produce(pump) ok: " + pump.error);
    if (!pump.ok) return failures;

    // ---------- 2. Integrity verification (SHA-256) ----------
    auto verify = admission.verifyPackage(pump.manifestPath, pump.snapshotPath);
    CHECK(verify.ok, "verify(pump) integrity ok: " + verify.error);
    CHECK(verify.snapshotSha256 == pump.snapshotSha256, "verify snapshot sha256 matches producer");
    CHECK(verify.packageDigest == pump.packageDigest, "verify packageDigest matches producer");
    CHECK(verify.projectId == "f47ac10b-58cc-4372-a567-0e02b2c3d479", "verify projectId");

    // ---------- 3. Tamper rejection ----------
    const std::string snap = readFile(pump.snapshotPath);
    std::string tampered = snap;
    if (tampered.size() > 20) tampered[20] = (tampered[20] == '0' ? '1' : '0');
    writeFile(pump.snapshotPath, tampered);
    auto verifyTampered = admission.verifyPackage(pump.manifestPath, pump.snapshotPath);
    CHECK(!verifyTampered.ok, "tampered snapshot rejected: " + verifyTampered.error);
    // restore
    writeFile(pump.snapshotPath, snap);

    // ---------- 4. Environment resolution (site binding set) ----------
    const fs::path bindingMqtt = outRoot / "binding-set-mqtt.json";
    writeFile(bindingMqtt,
        R"({"contract":"environment-binding-set/1","bindingSetId":"site-a","revision":1,)"
        R"("runtimeProfileId":"profile-default","updatedAt":"2026-11-13T00:00:00Z",)"
        R"("bindings":[{"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,)"
        R"("nonSecretValues":{"brokerUrl":"tcp://localhost:1883"}}]})");
    auto env = admission.resolveEnvironment(pump.manifestPath, bindingMqtt, "profile-default");
    CHECK(env.ok, "resolveEnvironment(pump, mqtt) ok: " + env.error);
    CHECK(!env.nonSecretDigest.empty(), "resolveEnvironment returns nonSecretDigest");

    // ---------- 5. Activation (durable commit) ----------
    const fs::path activation = outRoot / "activation.json";
    auto act = admission.activate(pump.manifestPath, env, activation, "profile-default");
    CHECK(act == huayan::service::engineeringpackage::AdmissionState::ActivationCommitted,
          "activate -> ActivationCommitted");

    // ---------- 6. Restart recovery (provenance match) ----------
    auto rec = admission.recover(pump.manifestPath, pump.snapshotPath, bindingMqtt, activation,
                                 "profile-default");
    CHECK(rec == huayan::service::engineeringpackage::AdmissionState::RecoverySucceeded,
          "recover (same binding) -> RecoverySucceeded");

    // ---------- 7. Restart recovery (binding mismatch -> RecoveryRequired) ----------
    const fs::path bindingMissing = outRoot / "binding-set-missing.json";
    writeFile(bindingMissing,
        R"({"contract":"environment-binding-set/1","bindingSetId":"site-b","revision":1,)"
        R"("runtimeProfileId":"profile-default","updatedAt":"2026-11-13T00:00:00Z",)"
        R"("bindings":[{"requirementKey":"other","kind":"file","enabled":true,)"
        R"("nonSecretValues":{}}]})");
    auto recMiss = admission.recover(pump.manifestPath, pump.snapshotPath, bindingMissing, activation,
                                     "profile-default");
    CHECK(recMiss == huayan::service::engineeringpackage::AdmissionState::RecoveryRequired,
          "recover (mismatched binding) -> RecoveryRequired");

    // ---------- 8. Generality: a NON-pump (tank) project produces a general package ----------
    const fs::path tankProj = examples / "tank-level-monitoring-canonical.hy";
    const fs::path tankOut = outRoot / "tank";
    auto tank = producer.produce(tankProj, tankOut, "unit-test");
    CHECK(tank.ok, "produce(tank) ok: " + tank.error);
    if (tank.ok) {
        auto verifyTank = admission.verifyPackage(tank.manifestPath, tank.snapshotPath);
        CHECK(verifyTank.ok, "verify(tank) integrity ok");
        CHECK(manifestEnvReqKey(tank.manifestPath) == "huayan.mqtt",
              "tank package declares general huayan.mqtt requirement (not S0-specific)");
        CHECK(tank.packageId != pump.packageId, "tank packageId differs from pump");
    }

    if (failures == 0)
        std::cout << "FORMAL-RUNTIME-PACKAGE PASS\n";
    else
        std::cerr << "FORMAL-RUNTIME-PACKAGE FAIL (" << failures << ")\n";
    return failures;
}
