#include "RuntimeActivation.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

using huayan::infrastructure::runtime::ActivationCommitStatus;
using huayan::infrastructure::runtime::AdmittedRuntimePackage;
using huayan::infrastructure::runtime::CandidateBuildStatus;
using huayan::infrastructure::runtime::ResolvedEnvironmentBinding;
using huayan::infrastructure::runtime::ResolvedEnvironmentBindingSet;
using huayan::infrastructure::runtime::RuntimeActivationStore;
using huayan::infrastructure::runtime::RuntimeCandidate;
using huayan::infrastructure::runtime::RuntimeCandidateBuilder;
using huayan::infrastructure::runtime::RuntimeEnvironmentRequirement;
using huayan::infrastructure::storage::PhysicalCommitFault;
using huayan::infrastructure::storage::setPhysicalCommitFaultMask;

static int passed = 0, failed = 0;
#define CHECK(c, m) do { if(c)++passed; else{++failed;std::cerr<<"FAIL:"<<m<<std::endl;} } while(0)

namespace {

struct FaultReset {
    unsigned previous{0};
    explicit FaultReset(unsigned mask)
        : previous(setPhysicalCommitFaultMask(mask)) {}
    ~FaultReset() { setPhysicalCommitFaultMask(previous); }
};

AdmittedRuntimePackage admitted(const std::string& id,
                                const std::string& digest,
                                const std::string& marker,
                                bool requiresEnvironment = false)
{
    AdmittedRuntimePackage package;
    package.packageId = id;
    package.packageVersion = "0.0.0-poc.1";
    package.snapshotId = "snapshot-" + marker;
    package.packageDigest = digest;
    if (requiresEnvironment) {
        package.environmentRequirements.push_back(
            {"pump-source", "mqtt", "huayan.mqtt/1"});
    }
    package.runtimeSnapshotJson =
        "{\"contract\":\"huayan.runtime-snapshot/1\","
        "\"snapshotId\":\"snapshot-" + marker + "\","
        "\"source\":{\"projectId\":\"project-pump\",\"projectRevision\":1,"
        "\"releaseBaselineId\":\"baseline-" + marker + "\"},"
        "\"runtimeMarker\":\"" + marker + "\","
        "\"objects\":[],\"bindings\":[],\"dataConnections\":[],"
        "\"environmentRequirements\":[]}";
    return package;
}

RuntimeCandidate candidate(const std::string& id,
                           const std::string& digest,
                           const std::string& marker)
{
    RuntimeCandidate c;
    c.packageId = id;
    c.packageDigest = digest;
    c.snapshotId = "snapshot-" + marker;
    c.runtimeMarker = marker;
    return c;
}

ResolvedEnvironmentBindingSet resolvedEnvironment()
{
    ResolvedEnvironmentBindingSet set;
    set.bindingSetId = "local-trial";
    set.revision = 7;
    set.runtimeProfileId = "local-runtime";
    set.nonSecretDigest = std::string(64, 'e');
    ResolvedEnvironmentBinding binding;
    binding.requirement = RuntimeEnvironmentRequirement{
        "pump-source", "mqtt", "huayan.mqtt/1"};
    binding.binding.requirementKey = "pump-source";
    binding.binding.kind = "mqtt";
    binding.binding.enabled = true;
    binding.binding.nonSecretValues["endpoint"] = "tcp://localhost:1883";
    set.bindings.push_back(std::move(binding));
    return set;
}

} // namespace

int main()
{
    const std::string digestA(64, 'a');
    const std::string digestB(64, 'b');

    RuntimeCandidateBuilder builder;
    const auto builtA = builder.build(admitted("pkg-A", digestA, "A"));
    CHECK(builtA.status == CandidateBuildStatus::ReadyInactive,
          "candidate A reaches ReadyInactive");
    CHECK(builtA.candidate.has_value() && builtA.candidate->runtimeMarker == "A",
          "candidate A preserves runtime marker");

    const auto envPackage = admitted("pkg-env", digestA, "ENV", true);
    const auto missingEnvironment = builder.build(envPackage);
    CHECK(missingEnvironment.status == CandidateBuildStatus::Failed,
          "environment-requiring package cannot become ReadyInactive without binding resolution");
    const auto environment = resolvedEnvironment();
    const auto boundEnvironment = builder.build(envPackage, environment);
    CHECK(boundEnvironment.status == CandidateBuildStatus::ReadyInactive,
          "exact resolved environment permits CandidateReadyInactive");
    CHECK(boundEnvironment.candidate && boundEnvironment.candidate->environment
              && boundEnvironment.candidate->environment->revision == 7,
          "candidate captures exact binding revision");

    builder.setFailForTest(true);
    const auto failedB = builder.build(admitted("pkg-B", digestB, "B"));
    CHECK(failedB.status == CandidateBuildStatus::Failed && !failedB.candidate,
          "P5 injected candidate build failure produces no candidate");
    builder.setFailForTest(false);

    const auto root = std::filesystem::current_path() / "_poc1437_activation";
    std::filesystem::remove_all(root);
    std::filesystem::create_directories(root);

    RuntimeActivationStore store(root);
    std::string recoveryDetail;
    CHECK(store.recover(&recoveryDetail), "empty store has clean no-active recovery");
    CHECK(!store.state().active.has_value(), "empty store starts without active package");

    const auto activateA = store.activate(
        candidate("pkg-A", digestA, "A"), "local-runtime");
    CHECK(activateA.status == ActivationCommitStatus::Committed,
          "P2 package A activation commits");
    CHECK(store.state().active && store.state().active->packageId == "pkg-A",
          "P2 A becomes active");
    CHECK(store.state().generation == 1, "P2 generation is one");
    CHECK(!store.state().environment, "package without environment requirements records no binding selection");

    CHECK(store.state().active && store.state().active->packageId == "pkg-A",
          "P5 candidate failure leaves A active");

    {
        FaultReset fault(static_cast<unsigned>(PhysicalCommitFault::Replace));
        const auto result = store.activate(
            candidate("pkg-B", digestB, "B"), "local-runtime");
        CHECK(result.status == ActivationCommitStatus::PreCommitFailed,
              "P6 replace failure is known precommit failure");
        CHECK(store.state().active && store.state().active->packageId == "pkg-A",
              "P6 precommit failure leaves A active in memory");
        CHECK(!store.recoveryRequired(), "P6 known precommit failure does not require recovery");
    }

    {
        RuntimeActivationStore restarted(root);
        CHECK(restarted.recover(&recoveryDetail), "restart after P6 reads durable A");
        CHECK(restarted.state().active && restarted.state().active->packageId == "pkg-A",
              "P6 durable selection stayed A");
    }

    {
        FaultReset fault(static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        const auto result = store.activate(
            candidate("pkg-B", digestB, "B"), "local-runtime");
        CHECK(result.status == ActivationCommitStatus::RecoveryRequired,
              "P7 postcommit ambiguity is RecoveryRequired");
        CHECK(store.recoveryRequired(), "P7 store locks activation mutation");
        CHECK(store.state().active && store.state().active->packageId == "pkg-A",
              "P7 current process does not guess-publish B");
    }

    const auto blocked = store.activate(
        candidate("pkg-A", digestA, "A"), "local-runtime");
    CHECK(blocked.status == ActivationCommitStatus::RecoveryRequired,
          "P7 further mutation blocked before recovery");

    CHECK(store.recover(&recoveryDetail), "P7 explicit readback reconciles durable record");
    CHECK(!store.recoveryRequired(), "P7 successful recovery clears lock");
    CHECK(store.state().active && store.state().active->packageId == "pkg-B",
          "P7 readback observes B because commit point was crossed");
    CHECK(store.state().previous && store.state().previous->packageId == "pkg-A",
          "P7 durable B retains A as previous");

    {
        RuntimeActivationStore restarted(root);
        CHECK(restarted.recover(&recoveryDetail), "P8 restart recovers activation state");
        CHECK(restarted.state().active && restarted.state().active->packageId == "pkg-B",
              "P8 restart keeps B active");
        CHECK(restarted.state().generation == 2, "P8 generation persisted");
    }

    const auto rollback = store.activate(
        candidate("pkg-A", digestA, "A"), "local-runtime");
    CHECK(rollback.status == ActivationCommitStatus::Committed,
          "P9 rollback uses same activation protocol");
    CHECK(store.state().active && store.state().active->packageId == "pkg-A",
          "P9 A active after rollback");
    CHECK(store.state().previous && store.state().previous->packageId == "pkg-B",
          "P9 B retained as previous immutable identity");
    CHECK(store.state().generation == 3, "P9 generation advances monotonically");

    {
        RuntimeActivationStore restarted(root);
        CHECK(restarted.recover(&recoveryDetail), "stop/start preserves durable selection");
        CHECK(restarted.state().active && restarted.state().active->packageId == "pkg-A",
              "stop/start returns to selected A without latest scan");
    }

    // A new Runtime process may activate an already-retained package before a
    // caller explicitly invokes recover(). It must not reset the durable
    // generation or lose the previously active selection (P8/P9 restart path).
    {
        RuntimeActivationStore freshProcess(root);
        const auto directB = freshProcess.activate(
            candidate("pkg-B", digestB, "B"), "local-runtime");
        CHECK(directB.status == ActivationCommitStatus::Committed,
              "cold-start activation reads previous durable state automatically");
        CHECK(freshProcess.state().generation == 4,
              "cold-start activation increments durable generation instead of resetting it");
        CHECK(freshProcess.state().previous
                  && freshProcess.state().previous->packageId == "pkg-A",
              "cold-start activation retains the previously active package");
        RuntimeActivationStore verified(root);
        CHECK(verified.recover(&recoveryDetail),
              "cold-start activation remains readable after another restart");
        CHECK(verified.state().generation == 4
                  && verified.state().active
                  && verified.state().active->packageId == "pkg-B",
              "cold-start activation persists the expected fourth generation");
    }

    // A malformed durable selection must never be replaced by an apparently
    // new generation-1 activation from a newly constructed store.
    const auto corruptRoot = std::filesystem::current_path() / "_poc1437_activation_corrupt";
    std::filesystem::remove_all(corruptRoot);
    std::filesystem::create_directories(corruptRoot);
    {
        std::ofstream out(corruptRoot / "activation-state.json", std::ios::binary);
        out << "{not-valid-json";
    }
    RuntimeActivationStore corrupted(corruptRoot);
    CHECK(corrupted.recoveryRequired(),
          "malformed durable state locks a fresh activation store");
    CHECK(corrupted.activate(candidate("pkg-A", digestA, "A"), "local-runtime").status
              == ActivationCommitStatus::RecoveryRequired,
          "malformed durable state cannot be overwritten by a fresh activation");
    std::filesystem::remove_all(corruptRoot);

    // Persisted state is not an arbitrary-length input. A former process may
    // leave an oversized or unreadable activation record, but a fresh process
    // must never silently reset it to generation 1 and overwrite the record.
    const auto oversizeRoot =
        std::filesystem::current_path() / "_poc1437_activation_oversize";
    std::filesystem::remove_all(oversizeRoot);
    std::filesystem::create_directories(oversizeRoot);
    {
        std::ofstream out(oversizeRoot / "activation-state.json",
                          std::ios::binary | std::ios::trunc);
        out << std::string(1024 * 1024 + 1, 'x');
    }
    RuntimeActivationStore oversized(oversizeRoot);
    CHECK(oversized.recoveryRequired(),
          "oversized durable activation state requires recovery");
    CHECK(!oversized.recover(&recoveryDetail),
          "oversized durable activation is rejected on explicit recovery");
    CHECK(oversized.activate(candidate("pkg-A", digestA, "A"), "local-runtime").status
              == ActivationCommitStatus::RecoveryRequired,
          "oversized durable activation blocks a replacement commit");
    CHECK(std::filesystem::file_size(oversizeRoot / "activation-state.json")
              == 1024 * 1024 + 1,
          "oversized activation record stays untouched after rejected mutation");
    std::filesystem::remove_all(oversizeRoot);

    // Portable conditional oracle: Windows without symlink privilege cannot
    // create the fixture; when available, a dangling link may NOT be read as
    // fresh/no-active and overwritten by a new activation.
    const auto linkRoot =
        std::filesystem::current_path() / "_poc1437_activation_dangling_link";
    std::filesystem::remove_all(linkRoot);
    std::filesystem::create_directories(linkRoot);
    std::error_code linkError;
    std::filesystem::create_symlink(linkRoot / "missing-activation.json",
                                    linkRoot / "activation-state.json", linkError);
    if (!linkError) {
        RuntimeActivationStore linked(linkRoot);
        CHECK(linked.recoveryRequired(),
              "dangling activation link enters recovery-required at startup");
        CHECK(!linked.recover(&recoveryDetail),
              "dangling activation link cannot be treated as clean no-active");
        CHECK(linked.activate(candidate("pkg-A", digestA, "A"), "local-runtime").status
                  == ActivationCommitStatus::RecoveryRequired,
              "dangling activation link blocks a new generation-1 write");
        CHECK(std::filesystem::is_symlink(linkRoot / "activation-state.json"),
              "rejected link remains untouched by activation");
    }
    std::filesystem::remove_all(linkRoot);

    const auto envRoot = std::filesystem::current_path() / "_poc1437_activation_env";
    std::filesystem::remove_all(envRoot);
    RuntimeActivationStore envStore(envRoot);
    CHECK(envStore.recover(&recoveryDetail), "environment activation store starts clean");
    CHECK(boundEnvironment.candidate.has_value(), "bound environment candidate exists");
    if (boundEnvironment.candidate) {
        const auto envCommit = envStore.activate(*boundEnvironment.candidate, "local-runtime");
        CHECK(envCommit.status == ActivationCommitStatus::Committed,
              "environment-bound candidate activation commits");
        CHECK(envStore.state().environment
                  && envStore.state().environment->bindingSetId == "local-trial"
                  && envStore.state().environment->revision == 7,
              "activation state records binding-set identity and revision");
        RuntimeActivationStore envRestarted(envRoot);
        CHECK(envRestarted.recover(&recoveryDetail), "environment activation state restarts");
        CHECK(envRestarted.state().environment
                  && envRestarted.state().environment->nonSecretDigest == std::string(64, 'e'),
              "restart preserves non-secret binding digest evidence");
    }

    std::filesystem::remove_all(root);
    std::filesystem::remove_all(envRoot);
    std::cout << "RuntimeActivation: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
