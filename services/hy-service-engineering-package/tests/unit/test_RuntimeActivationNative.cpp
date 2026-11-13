// Native (Qt-free) verification for B2: EnvironmentBindingResolver + RuntimeActivationStore.
// Builds and runs under the backend-local preset (no Qt), so the controlled-binding and
// fail-closed recovery logic is exercised without the full runtime GUI build.
#include "runtime_native/EnvironmentBindingResolver.h"
#include "runtime_native/RuntimeActivation.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

namespace fs = std::filesystem;

namespace {

int failed = 0;

void check(bool condition, const std::string& message)
{
    if (!condition) {
        std::cerr << "FAIL " << message << "\n";
        ++failed;
    } else {
        std::cout << "PASS " << message << "\n";
    }
}

fs::path writeTemp(const std::string& name, const std::string& content)
{
    const fs::path dir = fs::temp_directory_path() / "huayan-b2-tests";
    fs::create_directories(dir);
    const fs::path p = dir / name;
    std::ofstream out(p, std::ios::binary);
    out << content;
    return p;
}

const char* kProfileBindingSet = R"json({
  "bindingSetId": "prod-env-1",
  "revision": 7,
  "runtimeProfileId": "water-plant",
  "updatedAt": "2026-11-13T00:00:00Z",
  "bindings": [
    {
      "requirementKey": "huayan.env.broker.endpoint",
      "kind": "mqttEndpoint",
      "enabled": true,
      "nonSecretValues": { "host": "broker.huayan.local", "port": "8883" },
      "secretRef": "vault://mqtt/prod"
    }
  ]
})json";

const char* kMissingBindingSet = R"json({
  "bindingSetId": "prod-env-1",
  "revision": 7,
  "runtimeProfileId": "water-plant",
  "updatedAt": "2026-11-13T00:00:00Z",
  "bindings": []
})json";

const char* kWrongProfileSet = R"json({
  "bindingSetId": "prod-env-1",
  "revision": 7,
  "runtimeProfileId": "other-profile",
  "updatedAt": "2026-11-13T00:00:00Z",
  "bindings": [
    { "requirementKey": "huayan.env.broker.endpoint", "kind": "mqttEndpoint", "enabled": true }
  ]
})json";

using huayan::infrastructure::runtime::EnvironmentBindingResolver;
using huayan::infrastructure::runtime::RuntimeActivationStore;
using huayan::infrastructure::runtime::RuntimeCandidate;
using huayan::infrastructure::runtime::RuntimeEnvironmentSelection;
using huayan::infrastructure::runtime::RuntimeEnvironmentRequirement;

}  // namespace

int main()
{
    // --- EnvironmentBindingResolver: a valid binding set satisfies the requirement ---
    {
        const fs::path setPath = writeTemp("prod-binding.json", kProfileBindingSet);
        std::vector<RuntimeEnvironmentRequirement> reqs;
        reqs.push_back({"huayan.env.broker.endpoint", "mqttEndpoint", "secret"});
        EnvironmentBindingResolver resolver;
        const auto result = resolver.resolveFile(reqs, setPath, "water-plant");
        check(result.resolved, "B2: binding set satisfies package environment requirement");
        check(result.bindingSet.has_value(), "B2: resolved binding set populated");
        check(result.bindingSet->bindingSetId == "prod-env-1", "B2: resolved bindingSetId=prod-env-1");
        check(result.bindingSet->revision == 7, "B2: resolved revision=7");
        check(result.bindingSet->runtimeProfileId == "water-plant", "B2: resolved profile=water-plant");
        check(!result.bindingSet->nonSecretDigest.empty(), "B2: non-secret digest computed");
        const std::string digest = result.bindingSet->nonSecretDigest;
        const auto again = resolver.resolveFile(reqs, setPath, "water-plant");
        check(again.bindingSet->nonSecretDigest == digest, "B2: non-secret digest is stable");
    }

    // --- Missing binding -> resolution fails closed ---
    {
        const fs::path setPath = writeTemp("missing-binding.json", kMissingBindingSet);
        std::vector<RuntimeEnvironmentRequirement> reqs;
        reqs.push_back({"huayan.env.broker.endpoint", "mqttEndpoint", "secret"});
        EnvironmentBindingResolver resolver;
        const auto result = resolver.resolveFile(reqs, setPath, "water-plant");
        check(!result.resolved, "B2: missing binding -> resolution fails closed");
        check(!result.diagnostics.empty(), "B2: failure carries diagnostics");
    }

    // --- Profile mismatch -> resolution fails closed ---
    {
        const fs::path setPath = writeTemp("wrong-profile.json", kWrongProfileSet);
        std::vector<RuntimeEnvironmentRequirement> reqs;
        reqs.push_back({"huayan.env.broker.endpoint", "mqttEndpoint", "secret"});
        EnvironmentBindingResolver resolver;
        const auto result = resolver.resolveFile(reqs, setPath, "water-plant");
        check(!result.resolved, "B2: profile mismatch -> resolution fails closed");
    }

    // --- acceptsMqttEndpoint only allows explicit external endpoints ---
    {
        EnvironmentBindingResolver resolver;
        check(resolver.acceptsMqttEndpoint("mqtts://user@broker.huayan.local:8883"),
              "B2: secure external mqtt accepted");
        check(resolver.acceptsMqttEndpoint("mqtt://broker.huayan.local:1883"),
              "B2: plain external mqtt accepted");
        check(!resolver.acceptsMqttEndpoint("mqtt://localhost:1883"),
              "B2: localhost mqtt rejected");
        check(!resolver.acceptsMqttEndpoint("tcp://localhost:1883"),
              "B2: non-mqtt scheme rejected");
    }

    // --- RuntimeActivationStore: activate -> recover round-trip with digest/binding ---
    {
        const fs::path storeRoot = fs::temp_directory_path() / "huayan-b2-store";
        fs::remove_all(storeRoot);
        fs::create_directories(storeRoot);

        RuntimeActivationStore store(storeRoot);
        const bool recoveredEmpty = store.recover();
        check(recoveredEmpty, "B2: empty store recovers ok");
        check(!store.state().active.has_value(), "B2: empty store has no active package");

        RuntimeCandidate candidate;
        candidate.packageId = "pkg-abc";
        candidate.packageDigest = "deadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeef";
        candidate.runtimeMarker = "huayan.runtime-package/1";
        RuntimeEnvironmentSelection sel;
        sel.bindingSetId = "prod-env-1";
        sel.revision = 7;
        sel.runtimeProfileId = "water-plant";
        sel.nonSecretDigest = "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef";
        candidate.environment = sel;

        const auto committed = store.activate(candidate, "water-plant");
        check(committed.status == huayan::infrastructure::runtime::ActivationCommitStatus::Committed,
              "B2: activation commits");
        check(committed.observedState.active.has_value(), "B2: committed state has active package");
        check(committed.observedState.active->packageId == "pkg-abc", "B2: committed packageId matches");

        RuntimeActivationStore reopened(storeRoot);
        const bool recovered = reopened.recover();
        check(recovered, "B2: reopened store recovers ok");
        const auto state = reopened.state();
        check(state.active.has_value(), "B2: reopened store has active package");
        check(state.active->packageId == "pkg-abc", "B2: recovered packageId matches");
        check(state.active->packageDigest
                  == "deadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeefdeadbeef",
              "B2: recovered digest matches");
        check(state.environment.has_value(), "B2: recovered binding selection present");
        check(state.environment->bindingSetId == "prod-env-1", "B2: recovered bindingSetId matches");
        check(state.environment->revision == 7, "B2: recovered revision matches");
        check(state.environment->runtimeProfileId == "water-plant", "B2: recovered profile matches");

        fs::remove_all(storeRoot);
    }

    if (failed == 0) {
        std::cout << "RUNTIME-ACTIVATION-NATIVE PASS\n";
        return 0;
    }
    std::cout << "RUNTIME-ACTIVATION-NATIVE FAIL (" << failed << ")\n";
    return 1;
}
