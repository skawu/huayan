#include "RuntimeActivation.h"

#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <filesystem>
#include <iostream>
#include <string>

using huayan::infrastructure::runtime::ActivationCommitStatus;
using huayan::infrastructure::runtime::AdmittedRuntimePackage;
using huayan::infrastructure::runtime::CandidateBuildStatus;
using huayan::infrastructure::runtime::RuntimeActivationStore;
using huayan::infrastructure::runtime::RuntimeCandidate;
using huayan::infrastructure::runtime::RuntimeCandidateBuilder;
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
                                const std::string& marker)
{
    AdmittedRuntimePackage package;
    package.packageId = id;
    package.packageVersion = "0.0.0-poc.1";
    package.snapshotId = "snapshot-" + marker;
    package.packageDigest = digest;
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

} // namespace

int main()
{
    const std::string digestA(64, 'a');
    const std::string digestB(64, 'b');

    // Candidate is built inactive from already-admitted immutable package facts.
    RuntimeCandidateBuilder builder;
    const auto builtA = builder.build(admitted("pkg-A", digestA, "A"));
    CHECK(builtA.status == CandidateBuildStatus::ReadyInactive,
          "candidate A reaches ReadyInactive");
    CHECK(builtA.candidate.has_value() && builtA.candidate->runtimeMarker == "A",
          "candidate A preserves runtime marker");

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

    // P2: definite A activation.
    const auto activateA = store.activate(candidate("pkg-A", digestA, "A"),
                                          "local-runtime", "env-local");
    CHECK(activateA.status == ActivationCommitStatus::Committed,
          "P2 package A activation commits");
    CHECK(store.state().active && store.state().active->packageId == "pkg-A",
          "P2 A becomes active");
    CHECK(store.state().generation == 1, "P2 generation is one");

    // P5: candidate-build failure happened before activate(), so A remains untouched.
    CHECK(store.state().active && store.state().active->packageId == "pkg-A",
          "P5 candidate failure leaves A active");

    // P6: known precommit physical replace failure => A remains authoritative.
    {
        FaultReset fault(static_cast<unsigned>(PhysicalCommitFault::Replace));
        const auto result = store.activate(candidate("pkg-B", digestB, "B"),
                                           "local-runtime", "env-local");
        CHECK(result.status == ActivationCommitStatus::PreCommitFailed,
              "P6 replace failure is known precommit failure");
        CHECK(store.state().active && store.state().active->packageId == "pkg-A",
              "P6 precommit failure leaves A active in memory");
        CHECK(!store.recoveryRequired(), "P6 known precommit failure does not require recovery");
    }

    // A new store must read A from disk after the failed B precommit attempt.
    {
        RuntimeActivationStore restarted(root);
        CHECK(restarted.recover(&recoveryDetail), "restart after P6 reads durable A");
        CHECK(restarted.state().active && restarted.state().active->packageId == "pkg-A",
              "P6 durable selection stayed A");
    }

    // P7: publish crossed, postcommit confirmation becomes ambiguous.
    // Current-process memory must NOT guess B; mutation is blocked until readback.
    {
        FaultReset fault(static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        const auto result = store.activate(candidate("pkg-B", digestB, "B"),
                                           "local-runtime", "env-local");
        CHECK(result.status == ActivationCommitStatus::RecoveryRequired,
              "P7 postcommit ambiguity is RecoveryRequired");
        CHECK(store.recoveryRequired(), "P7 store locks activation mutation");
        CHECK(store.state().active && store.state().active->packageId == "pkg-A",
              "P7 current process does not guess-publish B");
    }

    const auto blocked = store.activate(candidate("pkg-A", digestA, "A"),
                                        "local-runtime", "env-local");
    CHECK(blocked.status == ActivationCommitStatus::RecoveryRequired,
          "P7 further mutation blocked before recovery");

    CHECK(store.recover(&recoveryDetail), "P7 explicit readback reconciles durable record");
    CHECK(!store.recoveryRequired(), "P7 successful recovery clears lock");
    CHECK(store.state().active && store.state().active->packageId == "pkg-B",
          "P7 readback observes B because commit point was crossed");
    CHECK(store.state().previous && store.state().previous->packageId == "pkg-A",
          "P7 durable B retains A as previous");

    // P8: full reconstruction from same durable store keeps B active.
    {
        RuntimeActivationStore restarted(root);
        CHECK(restarted.recover(&recoveryDetail), "P8 restart recovers activation state");
        CHECK(restarted.state().active && restarted.state().active->packageId == "pkg-B",
              "P8 restart keeps B active");
        CHECK(restarted.state().generation == 2, "P8 generation persisted");
    }

    // P9: rollback is normal activation of retained A, not file restoration.
    const auto rollback = store.activate(candidate("pkg-A", digestA, "A"),
                                         "local-runtime", "env-local");
    CHECK(rollback.status == ActivationCommitStatus::Committed,
          "P9 rollback uses same activation protocol");
    CHECK(store.state().active && store.state().active->packageId == "pkg-A",
          "P9 A active after rollback");
    CHECK(store.state().previous && store.state().previous->packageId == "pkg-B",
          "P9 B retained as previous immutable identity");
    CHECK(store.state().generation == 3, "P9 generation advances monotonically");

    // Stop/start is modeled by destroying process-local store and reading durable selection.
    {
        RuntimeActivationStore restarted(root);
        CHECK(restarted.recover(&recoveryDetail), "stop/start preserves durable selection");
        CHECK(restarted.state().active && restarted.state().active->packageId == "pkg-A",
              "stop/start returns to selected A without latest scan");
    }

    std::filesystem::remove_all(root);
    std::cout << "RuntimeActivation: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
