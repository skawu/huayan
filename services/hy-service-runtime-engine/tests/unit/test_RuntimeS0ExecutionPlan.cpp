#include "RuntimeS0ExecutionPlan.h"

#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

using namespace huayan::infrastructure::runtime;

static int passed = 0;
static int failed = 0;
#define CHECK(condition, message) do {                              \
    if (condition) ++passed;                                        \
    else { ++failed; std::cerr << "FAIL: " << message << '\n'; }    \
} while (false)

namespace {
ResolvedEnvironmentBindingSet approvedSite()
{
    ResolvedEnvironmentBindingSet site;
    site.bindingSetId = "site-reference-pump";
    site.revision = 3;
    site.runtimeProfileId = "local-runtime";
    site.nonSecretDigest = "approved-digest";
    ResolvedEnvironmentBinding binding;
    binding.requirement = {"pump-source", "mqtt", "huayan.mqtt/1"};
    binding.binding.requirementKey = "pump-source";
    binding.binding.kind = "mqtt";
    binding.binding.enabled = true;
    binding.binding.nonSecretValues.emplace("endpoint", "tcp://192.168.1.20:1883");
    site.bindings.push_back(binding);
    return site;
}

void replaceOnce(std::string& bytes,
                 const std::string& before,
                 const std::string& after)
{
    const auto position = bytes.find(before);
    if (position == std::string::npos)
        throw std::runtime_error("S0 fixture shape drifted: " + before);
    bytes.replace(position, before.size(), after);
}
} // namespace

int main()
{
    const std::filesystem::path fixture = HUAYAN_S0_REFERENCE_PACKAGE_DIR;
    const auto admitted = RuntimePackageAdmission{}.admit(fixture);
    CHECK(admitted.admitted && admitted.package.has_value(),
          "actual shipped reference-pump package passes independent admission");
    if (!admitted.admitted || !admitted.package) return 1;

    const AdmittedRuntimePackage original = *admitted.package;
    CHECK(original.packageId == "s0-reference-pump",
          "shipped package retains approved immutable identity");
    const auto site = approvedSite();
    const auto result = deriveS0ExecutionPlan(original, site, "local-runtime");
    CHECK(result.ready, "real admitted pump snapshot composes executable S0 plan");
    if (!result.ready) {
        std::cerr << "S0 plan diagnostic: " << result.diagnostic << '\n';
        return 1;
    }
    CHECK(result.plan.metrics.size() == 4, "all four metric routes are present");
    CHECK(result.plan.bindingRevision == site.revision,
          "site-local environment revision is preserved");
    CHECK(result.plan.bindingDigest == site.nonSecretDigest,
          "resolved environment provenance is retained");
    CHECK(result.plan.mqttEndpoint == "tcp://192.168.1.20:1883",
          "approved non-default site endpoint is passed to the session");
    CHECK(result.plan.packageDigest == original.packageDigest,
          "immutable package digest is not replaced by mutable source");
    const auto serialized = serializeS0ExecutionPlan(result.plan);
    CHECK(serialized.find("huayan.runtime-s0-execution-plan/1") != std::string::npos,
          "the plan has the expected versioned output contract");
    CHECK(serialized.find("huayan/v1/tags/pump.flow") != std::string::npos,
          "real pump flow route is materialized from snapshot");

    {
        auto bad = original;
        // Keep the JSON well formed: this must prove S0 object admission,
        // not merely that malformed JSON is rejected by the generic parser.
        rapidjson::Document snapshot;
        snapshot.Parse(bad.runtimeSnapshotJson.c_str());
        if (snapshot.HasParseError() || !snapshot.IsObject()
            || !snapshot.HasMember("objects") || !snapshot["objects"].IsArray())
            throw std::runtime_error("shipped S0 snapshot has invalid objects");
        snapshot["objects"].SetArray();
        rapidjson::StringBuffer bytes;
        rapidjson::Writer<rapidjson::StringBuffer> writer(bytes);
        snapshot.Accept(writer);
        bad.runtimeSnapshotJson.assign(bytes.GetString(), bytes.GetSize());
        CHECK(!deriveS0ExecutionPlan(bad, site, "local-runtime").ready,
              "well-formed snapshot without reference pump fails S0 admission");
    }
    {
        auto bad = original;
        replaceOnce(bad.runtimeSnapshotJson, "\"pump.flow\",\"dataType\":\"double\"",
                    "\"pump.flow\",\"dataType\":\"bool\"");
        CHECK(!deriveS0ExecutionPlan(bad, site, "local-runtime").ready,
              "mismatched tag type rejects instead of coercing values");
    }
    {
        auto bad = original;
        replaceOnce(bad.runtimeSnapshotJson,
                    "huayan/v1/tags/pump.pressure",
                    "huayan/v1/tags/pump.flow");
        CHECK(!deriveS0ExecutionPlan(bad, site, "local-runtime").ready,
              "cross-wired MQTT topic cannot be admitted as S0 reference pump");
    }
    {
        auto bad = original;
        replaceOnce(bad.runtimeSnapshotJson,
                    "\"requirementKey\":\"pump-source\",\"kind\":\"mqtt\"",
                    "\"requirementKey\":\"other-broker\",\"kind\":\"mqtt\"");
        CHECK(!deriveS0ExecutionPlan(bad, site, "local-runtime").ready,
              "unapproved data connection cannot be used implicitly");
    }
    {
        auto stale = site;
        stale.revision = 0;
        CHECK(!deriveS0ExecutionPlan(original, stale, "local-runtime").ready,
              "missing environment revision fails closed");
    }
    {
        auto wrongProfile = site;
        CHECK(!deriveS0ExecutionPlan(original, wrongProfile, "other-profile").ready,
              "a package cannot borrow an unrelated Runtime profile");
    }
    {
        auto secretSite = site;
        secretSite.bindings[0].binding.secretRef = "secret://unavailable";
        CHECK(!deriveS0ExecutionPlan(original, secretSite, "local-runtime").ready,
              "missing approved secret provider cannot silently activate");
    }
    {
        auto unapproved = site;
        unapproved.bindings[0].binding.nonSecretValues["endpoint"] = "tcp://localhost";
        CHECK(!deriveS0ExecutionPlan(original, unapproved, "local-runtime").ready,
              "incomplete broker endpoint has no localhost fallback");
    }
    {
        auto unapproved = site;
        unapproved.bindings[0].binding.enabled = false;
        CHECK(!deriveS0ExecutionPlan(original, unapproved, "local-runtime").ready,
              "a disabled site binding cannot create an S0 session");
    }

    {
        auto extraField = site;
        extraField.bindings[0].binding.nonSecretValues["anotherEndpoint"] =
            "tcp://not-approved:1883";
        CHECK(!deriveS0ExecutionPlan(original, extraField, "local-runtime").ready,
              "S0 refuses a second non-secret MQTT binding field");
    }
    {
        auto wrongKey = site;
        wrongKey.bindings[0].binding.requirementKey = "other-pump-source";
        CHECK(!deriveS0ExecutionPlan(original, wrongKey, "local-runtime").ready,
              "S0 rejects a binding whose identity disagrees with pump-source");
    }
    {
        auto wrongKind = site;
        wrongKind.bindings[0].binding.kind = "other-protocol";
        CHECK(!deriveS0ExecutionPlan(original, wrongKind, "local-runtime").ready,
              "S0 rejects a binding whose kind is not MQTT");
    }

    std::cout << "S0 execution plan: " << passed << " checks passed, "
              << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
