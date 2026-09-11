// #2684 R6 (Round-2 blocker 1/2): repository-level memory-ordering regression.
//
// Proves the authoritative in-memory state (getProject) only advances AFTER a
// Committed physical commit, and that a pre-commit / outcome-unknown failure
// preserves the last-good committed document A. Deterministic via the
// infrastructure-local fault-injection seam. ASCII-only (encoding-safe).

#include <huayan/domain/engineering/CanonicalId.h>
#include <huayan/domain/engineering/ProjectDocument.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <chrono>
#include <filesystem>
#include <iostream>
#include <optional>
#include <string>

namespace fs = std::filesystem;

namespace {

using huayan::application::engineering::ProjectWriteOutcome;
using huayan::domain::engineering::ProjectDocument;
using huayan::infrastructure::engineering::ProjectRepository;
using huayan::infrastructure::storage::PhysicalCommitFault;
using huayan::infrastructure::storage::setPhysicalCommitFaultMask;

int g_tests = 0;
int g_pass = 0;

void check(bool condition, const char* name)
{
    ++g_tests;
    if (condition) {
        ++g_pass;
        std::cout << "  [PASS] " << name << '\n';
    } else {
        std::cout << "  [FAIL] " << name << '\n';
    }
}

ProjectDocument makeDoc(const std::string& id, const std::string& name)
{
    ProjectDocument doc;
    doc.schemaVersion = "1.0.0";
    doc.metadata.id.value = id;
    doc.metadata.name = name;
    doc.revision.revisionId = huayan::domain::engineering::generateCanonicalId();
    doc.revision.sequence = 0;
    doc.revision.committedAt = "1000";
    doc.revision.committedBy = "tester";
    doc.revision.changeSummary = "create";
    doc.content.presentation = "{}";
    doc.content.data = "{}";
    doc.content.monitoring = "{}";
    doc.content.provenance = "{}";
    return doc;
}

}  // namespace

int main()
{
    std::cout << "=== test_ProjectRepositoryAtomicCommit (#2684 R6) ===\n\n";

    const auto root = fs::temp_directory_path()
        / ("huayan-repo-" + std::to_string(
               std::chrono::steady_clock::now().time_since_epoch().count()));
    fs::create_directories(root);

    const std::string pid = "3f8a1b4c-7d2e-4f9a-b1c3-9d8e7f6a5b4c";
    ProjectWriteOutcome outcome;

    {
        ProjectRepository repo(root);
        // create A (disk-before-memory)
        repo.createProject(makeDoc(pid, "A"));
        outcome = repo.saveProjectDocumentStable(makeDoc(pid, "B"));
        check(outcome == ProjectWriteOutcome::Committed,
              "create+save A/B Committed baseline");
    }

    // success path advances memory to B
    {
        ProjectRepository repo(root);
        auto a = repo.getProject(pid);
        check(a.has_value() && a->metadata.name == "B",
              "reopened memory is B after Committed");
    }

    // fail path: replace fault => PreCommitFailure, memory stays last committed B
    {
        ProjectRepository repo(root);
        const auto before = repo.getProject(pid);
        setPhysicalCommitFaultMask(static_cast<unsigned>(PhysicalCommitFault::Replace));
        outcome = repo.saveProjectDocumentStable(makeDoc(pid, "C-SHOULD-NOT-LAND"));
        setPhysicalCommitFaultMask(0);
        check(outcome == ProjectWriteOutcome::PreCommitFailure,
              "pre-commit fault => PreCommitFailure");
        const auto after = repo.getProject(pid);
        check(before.has_value() && after.has_value()
                  && after->metadata.name == before->metadata.name,
              "memory unchanged (A/last-good) after pre-commit failure");
    }

    // unknown path: post-commit ambiguity => OutcomeUnknownRecoveryRequired
    {
        ProjectRepository repo(root);
        const auto before = repo.getProject(pid);
        setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        outcome = repo.saveProjectDocumentStable(makeDoc(pid, "D-UNKNOWN"));
        setPhysicalCommitFaultMask(0);
        check(outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired,
              "post-commit ambiguity => OutcomeUnknownRecoveryRequired");
        const auto after = repo.getProject(pid);
        check(before.has_value() && after.has_value()
                  && after->metadata.name == before->metadata.name,
              "memory not advanced on OutcomeUnknown");
    }

    // success advances memory again
    {
        ProjectRepository repo(root);
        outcome = repo.saveProjectDocumentStable(makeDoc(pid, "E"));
        check(outcome == ProjectWriteOutcome::Committed, "later success Committed");
        auto e = repo.getProject(pid);
        check(e.has_value() && e->metadata.name == "E", "memory advances to E on success");
    }

    // R5/R6 legacy façade (Round-3 blocker 2): OutcomeUnknown must NOT be
    // flattened to false / -1 / not-found; it must surface as the typed
    // recovery-required error.
    {
        ProjectRepository repo(root);
        setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        bool threwTyped = false;
        bool returnedFalse = false;
        try {
            const bool ok = repo.saveProjectDocument(makeDoc(pid, "F-UNKNOWN"));
            returnedFalse = !ok;
        } catch (const huayan::application::engineering::ProjectRecoveryRequiredError&) {
            threwTyped = true;
        } catch (...) {
        }
        setPhysicalCommitFaultMask(0);
        check(threwTyped && !returnedFalse,
              "legacy saveProjectDocument: OutcomeUnknown => typed recovery, not false");
    }

    // createProject (Round-3 blocker 1): OutcomeUnknown must NOT downgrade to a
    // generic creation failure; it must be the typed recovery-required error.
    {
        ProjectRepository repo(root);
        const std::string otherId = "1c9d5e2a-6b7f-4c8d-9e0a-2b3c4d5e6f70";
        setPhysicalCommitFaultMask(
            static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        bool typed = false;
        bool generic = false;
        try {
            repo.createProject(makeDoc(otherId, "NEW-UNKNOWN"));
        } catch (const huayan::application::engineering::ProjectRecoveryRequiredError&) {
            typed = true;
        } catch (const std::exception&) {
            generic = true;
        }
        setPhysicalCommitFaultMask(0);
        check(typed && !generic,
              "createProject: OutcomeUnknown => typed recovery, not generic failure");
    }

    // createProject pre-commit failure: deterministic non-committed failure,
    // not the typed recovery error.
    {
        ProjectRepository repo(root);
        const std::string otherId = "2d0e6f3b-7c8a-4d9e-bf1c-3d4e5f6a7b8c";
        setPhysicalCommitFaultMask(static_cast<unsigned>(PhysicalCommitFault::Replace));
        bool typed = false;
        try {
            repo.createProject(makeDoc(otherId, "NEW-PRECOMMIT"));
        } catch (const huayan::application::engineering::ProjectRecoveryRequiredError&) {
            typed = true;
        } catch (const std::exception&) {
        }
        setPhysicalCommitFaultMask(0);
        check(!typed, "createProject pre-commit failure is not recovery-typed");
        check(!repo.getProject(otherId).has_value(),
              "createProject pre-commit failure does not enter memory");
    }

    std::error_code ec;
    fs::remove_all(root, ec);

    std::cout << "\n=== " << g_pass << "/" << g_tests << " passed ===\n";
    return g_pass == g_tests ? 0 : 1;
}
