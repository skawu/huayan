#include "EnvironmentBindingResolver.h"

#include <filesystem>
#include <fstream>
#include <iostream>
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

std::string bindingSetJson(std::string endpoint,
                           bool enabled = true,
                           std::string kind = "mqtt",
                           std::uint64_t revision = 1,
                           bool includeBinding = true,
                           bool includeSecretRef = false)
{
    std::string binding;
    if (includeBinding) {
        binding = "{\"requirementKey\":\"pump-source\",\"kind\":\"" + kind
            + "\",\"enabled\":" + (enabled ? "true" : "false")
            + ",\"nonSecretValues\":{\"endpoint\":\"" + endpoint + "\"}";
        if (includeSecretRef) binding += ",\"secretRef\":\"secret://mqtt\"";
        binding += "}";
    }
    return "{\"contract\":\"huayan.environment-binding-set/1\","
           "\"bindingSetId\":\"local-trial\","
           "\"revision\":" + std::to_string(revision) + ","
           "\"runtimeProfileId\":\"local-runtime\","
           "\"bindings\":[" + binding + "],"
           "\"updatedAt\":\"2026-09-30T08:30:00+08:00\"}";
}

bool hasCode(const EnvironmentBindingResolutionResult& result, const char* code)
{
    for (const auto& diagnostic : result.diagnostics) {
        if (diagnostic.code == code) return true;
    }
    return false;
}

} // namespace

int main()
{
    const auto root = std::filesystem::current_path() / "_poc1437_env";
    const auto path = root / "environment-binding-set.json";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);

    const std::vector<RuntimeEnvironmentRequirement> requirements{
        {"pump-source", "mqtt", "huayan.mqtt/1"}};
    EnvironmentBindingResolver resolver;

    {
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(!result.resolved, "missing binding set is rejected");
        CHECK(hasCode(result, "ENVIRONMENT_BINDING_SET_MISSING"), "missing binding-set diagnostic");
    }

    {
        writeFile(path, bindingSetJson("tcp://localhost:1883", true, "mqtt", 1, false));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(!result.resolved, "missing pump-source binding is rejected");
        CHECK(hasCode(result, "ENVIRONMENT_BINDING_MISSING"), "missing binding diagnostic");
    }

    {
        writeFile(path, bindingSetJson("tcp://localhost:1883", false));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(!result.resolved, "disabled binding is rejected");
        CHECK(hasCode(result, "ENVIRONMENT_BINDING_DISABLED"), "disabled diagnostic");
    }

    {
        writeFile(path, bindingSetJson("tcp://localhost:1883", true, "modbus"));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(!result.resolved, "wrong binding kind is rejected");
        CHECK(hasCode(result, "ENVIRONMENT_BINDING_KIND_MISMATCH"), "kind mismatch diagnostic");
    }

    {
        writeFile(path, bindingSetJson("localhost:1883"));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(!result.resolved, "implicit/no-scheme endpoint is rejected");
        CHECK(hasCode(result, "ENVIRONMENT_BINDING_INVALID"), "invalid endpoint diagnostic");
    }

    {
        writeFile(path, bindingSetJson("tcp://localhost:1883", true, "mqtt", 1, true, true));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(!result.resolved, "secretRef is rejected without approved secret provider");
        CHECK(hasCode(result, "ENVIRONMENT_SECRET_PROVIDER_UNAVAILABLE"), "secret-provider diagnostic");
    }

    std::string digest1;
    {
        writeFile(path, bindingSetJson("tcp://localhost:1883"));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(result.resolved, "explicit localhost MQTT binding is structurally valid");
        CHECK(result.bindingSet && result.bindingSet->bindings.size() == 1, "resolved binding retained");
        if (result.bindingSet) digest1 = result.bindingSet->nonSecretDigest;
    }

    {
        // Resolver performs structural admission only. It deliberately does not
        // probe reachability; runtime connectivity owns Connected/Disconnected/Error.
        writeFile(path, bindingSetJson("tcp://203.0.113.77:1883"));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(result.resolved, "structurally valid but potentially unreachable endpoint may activate");
    }

    {
        writeFile(path, bindingSetJson("tcp://localhost:1884", true, "mqtt", 2));
        const auto result = resolver.resolveFile(requirements, path, "local-runtime");
        CHECK(result.resolved, "updated binding revision resolves");
        CHECK(result.bindingSet && result.bindingSet->revision == 2, "updated revision is observable");
        CHECK(result.bindingSet && result.bindingSet->nonSecretDigest != digest1,
              "endpoint/revision change changes non-secret binding digest");
    }

    {
        writeFile(path, bindingSetJson("tcp://localhost:1883"));
        const auto result = resolver.resolveFile(requirements, path, "other-runtime");
        CHECK(!result.resolved, "binding set for wrong Runtime profile is rejected");
        CHECK(hasCode(result, "ENVIRONMENT_PROFILE_MISMATCH"), "profile mismatch diagnostic");
    }

    std::filesystem::remove_all(root);
    std::cout << "EnvironmentBindingResolver: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
