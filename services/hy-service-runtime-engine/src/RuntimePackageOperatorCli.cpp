#include "RuntimePackageOperatorCli.h"

#include "EnvironmentBindingResolver.h"
#include "EnvironmentBindingStore.h"
#include "RuntimePackageLifecycle.h"
#include "RuntimeRootOperationLock.h"
#include "RuntimePackageStore.h"
#include "RuntimeS0ExecutionPlan.h"

#include <chrono>
#include <ctime>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <map>
#include <optional>
#include <sstream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace huayan::service::runtimeengine {
namespace {
namespace runtime = huayan::infrastructure::runtime;
namespace fs = std::filesystem;

struct Request {
    std::string action;
    fs::path root;
    std::string profile;
    fs::path package;
    std::string endpoint;
    std::string id;
    std::string digest;
};

void usage()
{
    std::cerr
        << "Usage: hy-service-runtime-engine runtime-package <action> "
           "--root <runtime-directory> [options]\n"
        << "Actions:\n"
        << "  configure-mqtt --profile <profile> --endpoint tcp://host:port\n"
        << "  environment    --profile <profile>\n"
        << "  activate       --profile <profile> --package <package-directory>\n"
        << "  reactivate     --profile <profile> --id <package-id> --digest <sha256>\n"
        << "  recover\n"
        << "  run-plan --profile <profile>  (strict S0 selected-snapshot plan)\n"
        << "All operations use one explicit local Runtime root. Activation selects an\n"
        << "admitted immutable package; it does NOT claim live application execution.\n";
}

bool parse(int argc, char** argv, Request& req)
{
    if (argc < 5 || std::string_view(argv[1]) != "runtime-package") return false;
    req.action = argv[2];
    const std::map<std::string, bool> allowed{
        {"--root", true}, {"--profile", true}, {"--endpoint", true},
        {"--package", true}, {"--id", true}, {"--digest", true}
    };
    std::map<std::string, std::string> args;
    for (int i = 3; i < argc; i += 2) {
        if (i + 1 >= argc) return false;
        const std::string key = argv[i];
        if (!allowed.contains(key) || args.contains(key) || !argv[i + 1][0])
            return false;
        args.emplace(key, argv[i + 1]);
    }
    if (!args.contains("--root")) return false;
    req.root = fs::u8path(args["--root"]);
    if (req.root.empty()) return false;
    if (args.contains("--profile")) req.profile = args["--profile"];
    if (args.contains("--package")) req.package = fs::u8path(args["--package"]);
    if (args.contains("--endpoint")) req.endpoint = args["--endpoint"];
    if (args.contains("--id")) req.id = args["--id"];
    if (args.contains("--digest")) req.digest = args["--digest"];
    if (req.action == "configure-mqtt")
        return !req.profile.empty() && !req.endpoint.empty() && args.size() == 3;
    if (req.action == "environment")
        return !req.profile.empty() && args.size() == 2;
    if (req.action == "run-plan")
        return !req.profile.empty() && args.size() == 2;
    if (req.action == "activate")
        return !req.profile.empty() && !req.package.empty() && args.size() == 3;
    if (req.action == "reactivate")
        return !req.profile.empty() && !req.id.empty() && !req.digest.empty()
            && args.size() == 4;
    return req.action == "recover" && args.size() == 1;
}

std::string utcNow()
{
    const auto now = std::chrono::system_clock::to_time_t(
        std::chrono::system_clock::now());
    // This one-shot process calls no other gmtime user concurrently.
    const auto* utc = std::gmtime(&now);
    if (!utc) return {};
    std::ostringstream result;
    result << std::put_time(utc, "%Y-%m-%dT%H:%M:%SZ");
    return result.str();
}

std::optional<std::string> existingBindingId(const fs::path& path,
                                              const std::string& profile)
{
    // Preserve the existing binding identity only if the canonical resolver
    // fully validates the persisted environment. Checking the JSON keys by
    // hand would allow us to overwrite an unsupported file and silently drop
    // unrelated or future binding data.
    runtime::EnvironmentBindingResolver resolver;
    const std::vector<runtime::RuntimeEnvironmentRequirement> requirements{
        {"pump-source", "mqtt", "huayan.mqtt/1"}
    };
    const auto verified = resolver.resolveFile(requirements, path, profile);
    if (!verified.resolved || !verified.bindingSet
        || verified.bindingSet->bindings.size() != 1)
        return std::nullopt;

    const auto& value = verified.bindingSet->bindings.front().binding;
    if (value.requirementKey != "pump-source" || value.kind != "mqtt"
        || !value.enabled || value.secretRef
        || value.nonSecretValues.size() != 1
        || !value.nonSecretValues.contains("endpoint"))
        return std::nullopt;

    return verified.bindingSet->bindingSetId.empty()
        ? std::nullopt
        : std::optional<std::string>(verified.bindingSet->bindingSetId);
}

int configureMqtt(const Request& req)
{
    // #1404 supports both mqtt:// and tcp:// syntax; the real S0 adapter
    // currently connects via tcp://, so this operator entry stays strict.
    if (!std::string_view(req.endpoint).starts_with("tcp://")
        || !runtime::EnvironmentBindingResolver::acceptsMqttEndpoint(req.endpoint)) {
        std::cerr << "status=invalid_endpoint required=tcp://host:port\n";
        return 2;
    }
    runtime::EnvironmentBindingStore store(req.root);
    const auto current = store.current(req.profile);
    if (current.status != runtime::EnvironmentBindingStoreStatus::Current
        && current.status != runtime::EnvironmentBindingStoreStatus::NotFound) {
        std::cerr << "status=environment_recovery_required detail="
                  << current.diagnostic << '\n';
        return 1;
    }
    std::string id = "pump-source-" + req.profile;
    std::uint64_t revision = 0;
    if (current.status == runtime::EnvironmentBindingStoreStatus::Current) {
        const auto previousId = existingBindingId(current.path, req.profile);
        if (!previousId) {
            std::cerr << "status=environment_recovery_required "
                         "detail=existing_binding_has_unsupported_shape\n";
            return 1;
        }
        id = *previousId;
        revision = current.revision;
    }
    runtime::EnvironmentBindingSet environment;
    environment.bindingSetId = id;
    environment.revision = revision + 1;
    environment.runtimeProfileId = req.profile;
    environment.updatedAt = utcNow();
    if (environment.updatedAt.empty()) {
        std::cerr << "status=clock_unavailable\n";
        return 1;
    }
    runtime::EnvironmentBinding binding;
    binding.requirementKey = "pump-source";
    binding.kind = "mqtt";
    binding.enabled = true;
    binding.nonSecretValues.emplace("endpoint", req.endpoint);
    environment.bindings.push_back(std::move(binding));

    const auto saved = store.commit(environment, revision);
    if (saved.status != runtime::EnvironmentBindingStoreStatus::Committed) {
        std::cerr << "status=environment_save_rejected detail="
                  << saved.diagnostic << " actualRevision=" << saved.revision << '\n';
        return 1;
    }
    std::cout << "status=environment_saved profile=" << req.profile
              << " bindingSetId=" << id
              << " revision=" << saved.revision
              << " endpoint=" << req.endpoint
              << " activePackageUnchanged=true\n";
    return 0;
}

int showEnvironment(const Request& req)
{
    runtime::EnvironmentBindingStore store(req.root);
    const auto current = store.current(req.profile);
    if (current.status == runtime::EnvironmentBindingStoreStatus::NotFound) {
        std::cout << "status=no_environment profile=" << req.profile << '\n';
        return 0;
    }
    if (current.status != runtime::EnvironmentBindingStoreStatus::Current) {
        std::cerr << "status=environment_recovery_required detail="
                  << current.diagnostic << '\n';
        return 1;
    }
    // A syntactically existing JSON file is NOT proof of a runnable S0
    // environment. Resolve the approved requirement with the same independent
    // contract used by activation, including endpoint validation.
    runtime::EnvironmentBindingResolver resolver;
    const std::vector<runtime::RuntimeEnvironmentRequirement> required{
        {"pump-source", "mqtt", "huayan.mqtt/1"}
    };
    const auto resolved = resolver.resolveFile(required, current.path, req.profile);
    if (!resolved.resolved || !resolved.bindingSet
        || resolved.bindingSet->bindings.size() != 1) {
        std::cerr << "status=environment_rejected detail="
                  << std::quoted(resolved.diagnostics.empty()
                      ? "S0 pump-source environment cannot be resolved"
                      : resolved.diagnostics.front().message) << '\n';
        return 1;
    }
    const auto &binding = resolved.bindingSet->bindings[0].binding;
    const auto endpoint = binding.nonSecretValues.find("endpoint");
    if (endpoint == binding.nonSecretValues.end() || binding.secretRef
        || !binding.enabled || binding.requirementKey != "pump-source"
        || binding.kind != "mqtt" || binding.nonSecretValues.size() != 1
        || !std::string_view(endpoint->second).starts_with("tcp://")
        || !runtime::EnvironmentBindingResolver::acceptsMqttEndpoint(endpoint->second)) {
        // Do not show a site profile as S0-ready when the engine cannot use
        // its endpoint or when the binding contains unsupported extra data.
        std::cerr << "status=environment_rejected detail=unsupported_s0_binding\n";
        return 1;
    }
    std::cout << "status=environment_selected profile=" << req.profile
              << " revision=" << current.revision
              << " endpoint=" << endpoint->second
              << " path_kind=local_config"
              << " secretValuesDisplayed=false\n";
    // Endpoint is explicitly non-secret. No secretRef, password, token or
    // credential value is read or printed here.
    return 0;
}

const char* statusName(runtime::RuntimePackageLifecycleStatus status)
{
    using S = runtime::RuntimePackageLifecycleStatus;
    switch (status) {
    case S::Activated:            return "activated";
    case S::Rejected:             return "rejected";
    case S::EnvironmentRejected:  return "environment_rejected";
    case S::CandidateFailed:      return "candidate_failed";
    case S::StoreFailed:          return "store_failed";
    case S::PreCommitFailed:      return "pre_commit_failed";
    case S::RecoveryRequired:     return "recovery_required";
    case S::ActiveRecovered:      return "active_recovered";
    case S::NoActive:             return "no_active";
    }
    return "unknown";
}

int printS0Plan(const Request& req)
{
    // Activation and the exact EnvironmentBindingSet provenance MUST have
    // recovered first. No source checkout, mutable ProjectDocument or raw
    // candidate path is used to construct an executable plan.
    runtime::RuntimePackageLifecycle lifecycle(req.root);
    const auto recovered = lifecycle.recoverActive();
    if (recovered.status != runtime::RuntimePackageLifecycleStatus::ActiveRecovered
        || !recovered.environment
        || recovered.environment->runtimeProfileId != req.profile) {
        std::cerr << "status=run_plan_rejected detail="
                  << std::quoted(recovered.diagnostic.empty()
                      ? "no recoverable active package for the selected profile"
                      : recovered.diagnostic) << '\n';
        return 1;
    }

    runtime::RuntimePackageStore retained(req.root);
    const auto root = retained.resolve(recovered.packageId,
                                       recovered.packageDigest);
    if (!root) {
        std::cerr << "status=run_plan_rejected detail=immutable_package_missing\n";
        return 1;
    }
    runtime::RuntimePackageAdmission admission;
    const auto verified = admission.admit(*root);
    if (!verified.admitted || !verified.package) {
        std::cerr << "status=run_plan_rejected detail=immutable_package_re_admission_failed\n";
        return 1;
    }

    runtime::EnvironmentBindingStore bindings(req.root);
    const auto current = bindings.current(req.profile);
    if (current.status != runtime::EnvironmentBindingStoreStatus::Current) {
        std::cerr << "status=run_plan_rejected detail=environment_unavailable\n";
        return 1;
    }
    runtime::EnvironmentBindingResolver resolver;
    const auto resolved = resolver.resolveFile(
        verified.package->environmentRequirements, current.path, req.profile);
    if (!resolved.resolved || !resolved.bindingSet
        || resolved.bindingSet->bindingSetId != recovered.environment->bindingSetId
        || resolved.bindingSet->revision != recovered.environment->revision
        || resolved.bindingSet->nonSecretDigest != recovered.environment->nonSecretDigest) {
        std::cerr << "status=run_plan_rejected detail=environment_provenance_mismatch\n";
        return 1;
    }

    const auto plan = runtime::deriveS0ExecutionPlan(
        *verified.package, *resolved.bindingSet, req.profile);
    if (!plan.ready) {
        std::cerr << "status=run_plan_rejected detail="
                  << std::quoted(plan.diagnostic) << '\n';
        return 1;
    }
    std::cout << "status=plan_ready packageId=" << plan.plan.packageId
              << " packageDigest=" << plan.plan.packageDigest
              << " executionStarted=false\n"
              << "executionPlanJson="
              << runtime::serializeS0ExecutionPlan(plan.plan) << '\n';
    return 0;
}

int printResult(const runtime::RuntimePackageLifecycleResult& result)
{
    std::cout << "status=" << statusName(result.status)
              << " packageId=" << result.packageId
              << " packageDigest=" << result.packageDigest
              << " runtimeMarker=" << result.runtimeMarker
              << " applicationExecutionStarted=false";
    if (result.environment) {
        std::cout << " bindingSetId=" << result.environment->bindingSetId
                  << " bindingRevision=" << result.environment->revision;
    }
    if (!result.diagnostic.empty())
        std::cout << " detail=" << std::quoted(result.diagnostic);
    std::cout << '\n';
    using S = runtime::RuntimePackageLifecycleStatus;
    return result.status == S::Activated || result.status == S::ActiveRecovered
        || result.status == S::NoActive ? 0 : 1;
}

} // namespace

int runRuntimePackageOperator(int argc, char** argv)
{
    Request request;
    if (!parse(argc, argv, request)) {
        usage();
        return 2;
    }
    try {
        // Human-approved S0 root single-writer policy. The same exclusive
        // root fence covers read-only CLI queries too, so a query cannot
        // observe an activation halfway between package import and commit.
        // Held across the ENTIRE command, released on process exit/crash.
        std::string lockError;
        auto rootLock = runtime::RuntimeRootOperationLock::tryAcquire(
            request.root, lockError);
        if (!rootLock) {
            std::cerr << "status=" << lockError
                      << " detail=runtime_root_exclusive_operation_unavailable\\n";
            return 1;
        }
        if (request.action == "run-plan") return printS0Plan(request);
        if (request.action == "configure-mqtt") return configureMqtt(request);
        if (request.action == "environment") return showEnvironment(request);
        runtime::RuntimePackageLifecycle lifecycle(request.root);
        if (request.action == "activate")
            return printResult(lifecycle.admitAndActivate(
                request.package, request.profile));
        if (request.action == "reactivate")
            return printResult(lifecycle.activateStored(
                request.id, request.digest, request.profile));
        if (request.action == "recover")
            return printResult(lifecycle.recoverActive());
    } catch (const std::exception& e) {
        std::cerr << "status=operator_failed detail=" << std::quoted(e.what()) << '\n';
        return 1;
    }
    usage();
    return 2;
}

} // namespace huayan::service::runtimeengine
