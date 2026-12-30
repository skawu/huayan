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
  "contract":"huayan.environment-binding-set/1",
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
  "contract":"huayan.environment-binding-set/1",
  "bindingSetId": "prod-env-1",
  "revision": 7,
  "runtimeProfileId": "water-plant",
  "updatedAt": "2026-11-13T00:00:00Z",
  "bindings": []
})json";

const char* kWrongProfileSet = R"json({
  "contract":"huayan.environment-binding-set/1",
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
  "contract":"huayan.environment-binding-set/1",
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
  "contract":"huayan.environment-binding-set/1",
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
        check(!resolver.acceptsMqttEndpoint("mqtts://user@broker.huayan.local:8883"),
              "SR45: secure endpoint with inline credential rejected");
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

    // Formal producer emits mqtt / huayan.mqtt/1 (NOT mqttEndpoint/host/port).
    // These assertions call the EXACT predicate used by HuayanRuntime.main.
    {
        const char* formalSiteA = R"json({
          "contract":"huayan.environment-binding-set/1",
          "bindingSetId":"formal-site-a","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[
            {"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
             "nonSecretValues":{"endpoint":"tcp://broker.site-a.example:1883"}}
          ]
        })json";
        const auto path = writeTemp("formal-site-a.json", formalSiteA);
        const std::vector<RuntimeEnvironmentRequirement> reqs{
            {"huayan.mqtt", "mqtt", "huayan.mqtt/1"}};
        EnvironmentBindingResolver resolver;
        const auto result = resolver.resolveFile(reqs, path, "water-plant");
        check(result.resolved && result.bindingSet.has_value(),
              "B2 formal: producer mqtt/huayan.mqtt/1 resolves");
        if (result.resolved && result.bindingSet) {
            check(EnvironmentBindingResolver::authorizesSingleMqttBroker(
                      *result.bindingSet, "tcp://broker.site-a.example:1883"),
                  "B2 formal: exact bound broker is authorized");
            check(!EnvironmentBindingResolver::authorizesSingleMqttBroker(
                      *result.bindingSet, "tcp://broker.site-b.example:1883"),
                  "B2 formal: arbitrary --broker B cannot bypass site-A binding");
            check(!EnvironmentBindingResolver::authorizesSingleMqttBroker(
                      *result.bindingSet, ""),
                  "B2 formal: absent broker cannot activate MQTT");
        }

        const char* formalTwoSites = R"json({
          "contract":"huayan.environment-binding-set/1",
          "bindingSetId":"formal-two-sites","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[
            {"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
             "nonSecretValues":{"endpoint":"tcp://broker.site-a.example:1883"}},
            {"requirementKey":"huayan.mqtt.aux","kind":"mqtt","enabled":true,
             "nonSecretValues":{"endpoint":"tcp://broker.site-b.example:1883"}}
          ]
        })json";
        const auto twoPath = writeTemp("formal-two-sites.json", formalTwoSites);
        const std::vector<RuntimeEnvironmentRequirement> twoReqs{
            {"huayan.mqtt", "mqtt", "huayan.mqtt/1"},
            {"huayan.mqtt.aux", "mqtt", "huayan.mqtt/1"}};
        const auto two = resolver.resolveFile(twoReqs, twoPath, "water-plant");
        check(two.resolved && two.bindingSet && two.bindingSet->bindings.size() == 2,
              "B2 formal: both distinct MQTT requirements resolve");
        if (two.resolved && two.bindingSet) {
            check(!EnvironmentBindingResolver::authorizesSingleMqttBroker(
                      *two.bindingSet, "tcp://broker.site-a.example:1883"),
                  "B2 formal: A/B conflict rejected when connecting A");
            check(!EnvironmentBindingResolver::authorizesSingleMqttBroker(
                      *two.bindingSet, "tcp://broker.site-b.example:1883"),
                  "B2 formal: A/B conflict rejected when connecting B");
        }

        const char* missingEndpoint = R"json({
          "contract":"huayan.environment-binding-set/1",
          "bindingSetId":"broken","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[{"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
                       "nonSecretValues":{"host":"broker.site-a.example","port":"1883"}}]
        })json";
        const auto missingPath = writeTemp("formal-missing-endpoint.json", missingEndpoint);
        const auto missing = resolver.resolveFile(reqs, missingPath, "water-plant");
        check(!missing.resolved, "B2 formal: host/port-only incompatible contract is rejected");

        const char* invalidPort = R"json({
          "contract":"huayan.environment-binding-set/1",
          "bindingSetId":"broken-port","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[{"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
                       "nonSecretValues":{"endpoint":"tcp://broker.example:99999"}}]
        })json";
        const auto portPath = writeTemp("formal-invalid-port.json", invalidPort);
        check(!resolver.resolveFile(reqs, portPath, "water-plant").resolved,
              "B2 formal: out-of-range MQTT port rejected");

        const char* unresolvedSecret = R"json({
          "contract":"huayan.environment-binding-set/1",
          "bindingSetId":"broken-secret","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[{"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
                       "nonSecretValues":{"endpoint":"tcp://broker.example:1883"},
                       "secretRef":"vault://mqtt/prod"}]
        })json";
        const auto secretPath = writeTemp("formal-unresolved-secret.json", unresolvedSecret);
        const auto rejectedSecret = resolver.resolveFile(reqs, secretPath, "water-plant");
        check(!rejectedSecret.resolved && !rejectedSecret.diagnostics.empty()
                  && rejectedSecret.diagnostics.front().code == "MQTT_SECRET_UNRESOLVED",
              "SR45: missing secret provider has distinct failure reason");

        // Exact production resolver: secure mode and credentials must never
        // produce a binding or echo supplied input in diagnostics.
        const auto checkRejected = [&](const std::string& name, const std::string& values,
                                       const std::string& reason) {
            const auto json = std::string(R"json({"contract":"huayan.environment-binding-set/1",
                "bindingSetId":"rejected","revision":1,"runtimeProfileId":"water-plant",
                "updatedAt":"2026-11-13T00:00:00Z","bindings":[{"requirementKey":"huayan.mqtt",
                "kind":"mqtt","enabled":true,"nonSecretValues":)json") + values + "}]}";
            const auto path = writeTemp(name, json);
            const auto rejected = resolver.resolveFile(reqs, path, "water-plant");
            check(!rejected.resolved && !rejected.bindingSet && !rejected.diagnostics.empty()
                      && rejected.diagnostics.front().code == reason,
                  "SR45: production resolver rejects " + name);
            for (const auto& d : rejected.diagnostics) {
                check(d.message.find("TEST_SECRET_SENTINEL") == std::string::npos,
                      "SR45: diagnostic never echoes inline credential");
            }
        };
        checkRejected("secure.json", R"({"endpoint":"mqtts://broker.example:8883"})",
                      "MQTT_SECURITY_MODE_UNSUPPORTED");
        checkRejected("credential.json",
                      R"({"endpoint":"tcp://user:TEST_SECRET_SENTINEL@broker.example:1883"})",
                      "MQTT_INLINE_CREDENTIAL_REJECTED");
        checkRejected("security-option.json",
                      R"({"endpoint":"tcp://broker.example:1883","securityMode":"tls"})",
                      "MQTT_SECURITY_MODE_UNSUPPORTED");
        checkRejected("encoded-option.json",
                      R"({"endpoint":"tcp://user%40broker.example:1883"})",
                      "MQTT_ENDPOINT_INVALID");

        // Duplicate/unsupported top-level options cannot silently select a
        // first plaintext binding while ignoring a second policy.
        const char* badTopLevel[] = {
            R"json({"contract":"huayan.environment-binding-set/1","bindingSetId":"top-duplicate",
                "revision":1,"runtimeProfileId":"water-plant","bindings":[{"requirementKey":"huayan.mqtt",
                "kind":"mqtt","enabled":true,"nonSecretValues":{"endpoint":"tcp://broker.example:1883"}}],
                "bindings":[]})json",
            R"json({"contract":"huayan.environment-binding-set/1","bindingSetId":"top-security",
                "revision":1,"runtimeProfileId":"water-plant","securityMode":"tls",
                "bindings":[{"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
                "nonSecretValues":{"endpoint":"tcp://broker.example:1883"}}]})json"
        };
        for (const auto* json : badTopLevel) {
            const auto path = writeTemp("bad-top-level.json", json);
            const auto rejected = resolver.resolveFile(reqs, path, "water-plant");
            check(!rejected.resolved && !rejected.bindingSet && !rejected.diagnostics.empty()
                      && rejected.diagnostics.front().code == "BINDING_SET_INVALID",
                  "SR45: duplicate or unsupported top-level policy rejected");
        }

        // A hand-constructed resolved object must not bypass the second
        // production authorization gate (no network involved).
        huayan::infrastructure::runtime::ResolvedEnvironmentBindingSet malformed;
        huayan::infrastructure::runtime::EnvironmentBinding invalidBinding;
        invalidBinding.kind = "mqtt";
        invalidBinding.enabled = true;
        invalidBinding.nonSecretValues.emplace("endpoint", "mqtts://broker.example:8883");
        malformed.bindings.push_back({reqs.front(), invalidBinding});
        check(!EnvironmentBindingResolver::authorizesSingleMqttBroker(
                  malformed, "mqtts://broker.example:8883"),
              "SR45: authorization cannot accept unsupported secure scheme");
        malformed.bindings.front().binding.nonSecretValues["endpoint"] = "tcp://broker.example:1883";
        malformed.bindings.front().binding.secretRef = "vault://unresolved";
        check(!EnvironmentBindingResolver::authorizesSingleMqttBroker(
                  malformed, "tcp://broker.example:1883"),
              "SR45: authorization cannot bypass unresolved secret");
    }

    // Binding-set contract and identity cannot be silently interpreted.
    {
        const char* wrongContract = R"json({
          "contract":"huayan.environment-binding-set/unknown",
          "bindingSetId":"invalid-contract","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[{"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
                       "nonSecretValues":{"endpoint":"tcp://broker.example:1883"}}]
        })json";
        const auto path = writeTemp("formal-wrong-contract.json", wrongContract);
        const std::vector<RuntimeEnvironmentRequirement> reqs{
            {"huayan.mqtt", "mqtt", "huayan.mqtt/1"}};
        EnvironmentBindingResolver resolver;
        check(!resolver.resolveFile(reqs, path, "water-plant").resolved,
              "B2 formal: wrong machine contract refused");

        const char* duplicatedKey = R"json({
          "contract":"huayan.environment-binding-set/1",
          "bindingSetId":"duplicate","revision":1,
          "runtimeProfileId":"water-plant","updatedAt":"2026-11-13T00:00:00Z",
          "bindings":[
            {"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
             "nonSecretValues":{"endpoint":"tcp://broker.example:1883"}},
            {"requirementKey":"huayan.mqtt","kind":"mqtt","enabled":true,
             "nonSecretValues":{"endpoint":"tcp://other.example:1883"}}
          ]
        })json";
        const auto duplicatePath = writeTemp("formal-duplicate-key.json", duplicatedKey);
        check(!resolver.resolveFile(reqs, duplicatePath, "water-plant").resolved,
              "B2 formal: ambiguous duplicate requirement key refused");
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
