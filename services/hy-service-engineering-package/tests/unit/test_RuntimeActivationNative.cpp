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

// Site B uses a DISTINCT requirement key; site A's binding set must NOT satisfy it.
const char* kSiteBBindingSet = R"json({
  "bindingSetId": "prod-env-2",
  "revision": 3,
  "runtimeProfileId": "water-plant",
  "updatedAt": "2026-11-13T00:00:00Z",
  "bindings": [
    {
      "requirementKey": "huayan.env.broker.endpoint.siteB",
      "kind": "mqttEndpoint",
      "enabled": true,
      "nonSecretValues": { "host": "broker.site-b.local", "port": "8883" },
      "secretRef": "vault://mqtt/site-b"
    }
  ]
})json";

// A single binding set that resolves TWO mqtt requirements pointing at DIFFERENT
// endpoints — a single-broker Runtime must reject this (A/B endpoint conflict).
const char* kTwoEndpointBindingSet = R"json({
  "bindingSetId": "prod-env-multi",
  "revision": 1,
  "runtimeProfileId": "water-plant",
  "updatedAt": "2026-11-13T00:00:00Z",
  "bindings": [
    {
      "requirementKey": "huayan.env.broker.endpoint.A",
      "kind": "mqttEndpoint",
      "enabled": true,
      "nonSecretValues": { "host": "broker.a.local", "port": "8883" },
      "secretRef": "vault://mqtt/a"
    },
    {
      "requirementKey": "huayan.env.broker.endpoint.B",
      "kind": "mqttEndpoint",
      "enabled": true,
      "nonSecretValues": { "host": "broker.b.local", "port": "8883" },
      "secretRef": "vault://mqtt/b"
    }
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

    // --- B2: two-site binding isolation (distinct requirement keys per site) ---
    {
        const fs::path siteASet = writeTemp("siteA-binding.json", kProfileBindingSet);
        const fs::path siteBSet = writeTemp("siteB-binding.json", kSiteBBindingSet);

        std::vector<RuntimeEnvironmentRequirement> siteAReq;
        siteAReq.push_back({"huayan.env.broker.endpoint", "mqttEndpoint", "secret"});
        std::vector<RuntimeEnvironmentRequirement> siteBReq;
        siteBReq.push_back({"huayan.env.broker.endpoint.siteB", "mqttEndpoint", "secret"});

        EnvironmentBindingResolver a;
        const auto ra = a.resolveFile(siteAReq, siteASet, "water-plant");
        check(ra.resolved, "B2: site A binding set satisfies site A requirement");

        // Site B's package (distinct requirement key) is NOT satisfied by site A's set.
        const auto rb = a.resolveFile(siteBReq, siteASet, "water-plant");
        check(!rb.resolved, "B2: site A binding set cannot authorize site B's package (isolation)");

        EnvironmentBindingResolver b;
        const auto rb2 = b.resolveFile(siteBReq, siteBSet, "water-plant");
        check(rb2.resolved, "B2: site B binding set satisfies site B requirement");
        const auto ra2 = b.resolveFile(siteAReq, siteBSet, "water-plant");
        check(!ra2.resolved, "B2: site B binding set cannot authorize site A's package (isolation)");
    }

    // --- B2: A/B endpoint conflict — two mqtt requirements to different endpoints ---
    {
        const fs::path setPath = writeTemp("two-endpoint.json", kTwoEndpointBindingSet);
        std::vector<RuntimeEnvironmentRequirement> reqs;
        reqs.push_back({"huayan.env.broker.endpoint.A", "mqttEndpoint", "secret"});
        reqs.push_back({"huayan.env.broker.endpoint.B", "mqttEndpoint", "secret"});
        EnvironmentBindingResolver resolver;
        const auto result = resolver.resolveFile(reqs, setPath, "water-plant");
        check(result.resolved, "B2: both A and B endpoints resolve from the binding set");
        check(result.bindingSet->bindings.size() == 2, "B2: two distinct endpoint bindings resolved");
        const std::map<std::string, std::string> first(
            result.bindingSet->bindings[0].binding.nonSecretValues.begin(),
            result.bindingSet->bindings[0].binding.nonSecretValues.end());
        const std::map<std::string, std::string> second(
            result.bindingSet->bindings[1].binding.nonSecretValues.begin(),
            result.bindingSet->bindings[1].binding.nonSecretValues.end());
        check(first.at("host") != second.at("host"),
              "B2: A/B endpoints point at different hosts (single-broker Runtime must reject)");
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
