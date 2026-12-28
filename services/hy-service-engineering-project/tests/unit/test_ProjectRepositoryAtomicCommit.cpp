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
#include <fstream>
#include <iterator>
#include <string_view>
#include <vector>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <string>

namespace fs = std::filesystem;

#if defined(HUAYAN_TEST_LINUX_CRASH_RECOVERY)
#include "Sha256.h"
#include <cerrno>
#include <csignal>
#include <sys/wait.h>
#include <unistd.h>

// Linux test link hook only: do not modify production commit/fault semantics.
// Stop the process immediately AFTER the actual stage fsync succeeds, before
// the production atomic replacement. The parent must observe SIGKILL and the
// completed candidate bytes; an ordinary returned pre-commit failure is not
// acceptable evidence. No hook is armed in the main or restart process.
static bool g_killAfterStageBarrier = false;
extern "C" int __real_fsync(int fd);
extern "C" int __wrap_fsync(int fd)
{
    const int result = __real_fsync(fd);
    if (g_killAfterStageBarrier && result == 0) {
        const auto link = "/proc/self/fd/" + std::to_string(fd);
        char path[4096];
        const auto size = ::readlink(link.c_str(), path, sizeof(path));
        if (size > 0
            && std::string_view(path, static_cast<std::size_t>(size))
                       .find("/project.json.stage-") != std::string_view::npos) {
            ::kill(::getpid(), SIGKILL);
            ::_exit(98); // fail distinctively if SIGKILL unexpectedly returns
        }
    }
    return result;
}
#endif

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

#if defined(HUAYAN_TEST_LINUX_CRASH_RECOVERY)
std::string readBytes(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read " + path.string());
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

bool sameHead(const ProjectDocument& a, const ProjectDocument& b)
{
    return a.metadata.id.value == b.metadata.id.value
        && a.metadata.name == b.metadata.name
        && a.revision.revisionId.value == b.revision.revisionId.value
        && a.revision.sequence == b.revision.sequence
        && a.content.data == b.content.data
        && a.content.presentation == b.content.presentation;
}

std::string sha256(const std::string& bytes)
{
    huayan::tests::assets::Sha256 hash;
    hash.update(bytes);
    return hash.hexDigest();
}

int runRecoveryChild(const char* mode, const fs::path& root, const fs::path& fixture)
{
    const auto started = std::chrono::steady_clock::now();
    const auto child = ::fork();
    if (child == 0) {
        // A freshly executed process is necessary: no inherited repository
        // cache or in-memory state may serve as recovery evidence.
        ::execl("/proc/self/exe", "huayan-recovery-child", mode,
                root.c_str(), fixture.c_str(), static_cast<char*>(nullptr));
        ::_exit(97);
    }
    if (child < 0) return -1;
    int status = 0;
    pid_t result;
    do {
        result = ::waitpid(child, &status, 0);
    } while (result < 0 && errno == EINTR);
    const auto elapsed = std::chrono::duration<double, std::milli>(
        std::chrono::steady_clock::now() - started).count();
    std::cout << "  [EVIDENCE] " << mode << " child=" << child
              << " waitStatus=" << status << " elapsedMs=" << elapsed << '\n';
    return result == child ? status : -1;
}

int recoveryChild(std::string_view mode, const fs::path& root,
                  const fs::path& fixture)
{
    const auto source = ProjectRepository::readDocumentFromPath(fixture);
    if (!source) return 81;
    const auto pid = source->metadata.id.value;
    ProjectRepository repo(root);
    const auto head = repo.getProject(pid);
    if (!head || !sameHead(*head, *source)) return 82;

    if (mode == "--zt75-restart") return 0;
    if (mode != "--zt75-abort") return 83;

    auto candidate = *head;
    candidate.metadata.name += "-UNCOMMITTED-ZT75";
    candidate.revision.parentRevision = head->revision.revisionId;
    candidate.revision.revisionId = huayan::domain::engineering::generateCanonicalId();
    candidate.revision.sequence++;
    candidate.revisionNumber = candidate.revision.sequence;
    g_killAfterStageBarrier = true;
    // This is the actual repository writer, reaching the sole physical commit
    // primitive; the test wrapper kills only after its real stage fsync.
    (void)repo.saveProjectDocumentStable(candidate);
    return 84; // normal return or a simulated failure is NOT a crash
}

void testProcessRecovery(const fs::path& root)
{
    const fs::path fixture = HUAYAN_ZT75_FIXTURE;
    const auto source = ProjectRepository::readDocumentFromPath(fixture);
    check(source.has_value(), "ZT75 real canonical dual-pump fixture decoded");
    if (!source) return;

    const auto isolated = root / "zt75-recovery";
    const auto projectDir = isolated / source->metadata.id.value;
    const auto target = projectDir / "project.json";
    fs::create_directories(projectDir);
    fs::copy_file(fixture, target);
    const auto original = readBytes(fixture);
    check(readBytes(target) == original, "ZT75 baseline is byte-identical canonical fixture");
    auto status = runRecoveryChild("--zt75-abort", isolated, fixture);
    check(status >= 0 && WIFSIGNALED(status) && WTERMSIG(status) == SIGKILL,
          "001 actual separate process SIGKILL after durable stage barrier");

    std::cout << "  [EVIDENCE] base SHA256=" << sha256(original) << '\n';
    std::vector<fs::path> stages;
    for (const auto& entry : fs::directory_iterator(projectDir)) {
        if (entry.is_regular_file()
            && entry.path().filename().string().starts_with("project.json.stage-"))
            stages.push_back(entry.path());
    }
    check(stages.size() == 1, "001 sole actual orphan stage retained after crash");
    if (stages.size() != 1) return;
    const auto stage = stages.front();
    const auto staged = ProjectRepository::readDocumentFromPath(stage);
    check(staged && staged->metadata.id.value == source->metadata.id.value
              && staged->metadata.name == source->metadata.name + "-UNCOMMITTED-ZT75"
              && staged->revision.parentRevision.value == source->revision.revisionId.value
              && staged->revision.revisionId.value != source->revision.revisionId.value
              && staged->revision.sequence == source->revision.sequence + 1
              && staged->content.data == source->content.data
              && staged->content.presentation == source->content.presentation,
          "001 durable stage contains distinct valid candidate revision with real data");
    check(readBytes(target) == original, "001 committed file unchanged after abrupt process death");

    const auto stagedBytes = readBytes(stage);
    std::cout << "  [EVIDENCE] candidate SHA256=" << sha256(stagedBytes)
              << " revision=" << (staged ? staged->revision.revisionId.value : "<invalid>")
              << " baseAfterCrash SHA256=" << sha256(readBytes(target)) << '\n';
    status = runRecoveryChild("--zt75-restart", isolated, fixture);
    check(status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0,
          "001 fresh process begins from the committed identity/revision/data");
    check(readBytes(target) == original, "001 restart leaves original canonical bytes unchanged");
    std::cout << "  [EVIDENCE] baseAfter001Restart SHA256="
              << sha256(readBytes(target)) << '\n';

    // No commit evidence exists. A newer, valid candidate stage and a stale
    // temp name must not be mistaken for the authoritative project.json.
    const auto temp = projectDir / "project.json.tmp";
    fs::copy_file(stage, temp);
    fs::last_write_time(stage, fs::last_write_time(target) + std::chrono::hours(1));
    fs::last_write_time(temp, fs::last_write_time(target) + std::chrono::hours(2));
    check(fs::last_write_time(stage) > fs::last_write_time(target)
              && fs::last_write_time(temp) > fs::last_write_time(target),
          "006 both candidate names have newer timestamps than committed base");
    status = runRecoveryChild("--zt75-restart", isolated, fixture);
    check(status >= 0 && WIFEXITED(status) && WEXITSTATUS(status) == 0,
          "006 separate restart selects base, not newer stage/temp");
    check(readBytes(target) == original && readBytes(stage) == stagedBytes
              && readBytes(temp) == stagedBytes && readBytes(fixture) == original,
          "006 no promotion, overwrite or alteration of source/isolated files");
    std::cout << "  [EVIDENCE] baseAfter006Restart SHA256="
              << sha256(readBytes(target)) << " stage SHA256="
              << sha256(readBytes(stage)) << " temp SHA256="
              << sha256(readBytes(temp)) << " source SHA256="
              << sha256(readBytes(fixture)) << '\n';
    std::cout << "  [SCOPE] orphan cleanup/commit-evidence oracles 002-005 NOT VERIFIED; "
                 "Linux process boundary only, no power-loss/Windows claim\n";
}
#endif

}  // namespace

int main(int argc, char** argv)
{
#if defined(HUAYAN_TEST_LINUX_CRASH_RECOVERY)
    if (argc == 4) return recoveryChild(argv[1], argv[2], argv[3]);
#else
    (void)argc;
    (void)argv;
#endif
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

#if defined(HUAYAN_TEST_LINUX_CRASH_RECOVERY)
    testProcessRecovery(root);
#else
    std::cout << "  [SCOPE] ZT75 real process crash/restart NOT RUN (Linux link hook required)\n";
#endif

    std::error_code ec;
    fs::remove_all(root, ec);

    std::cout << "\n=== " << g_pass << "/" << g_tests << " passed ===\n";
    return g_pass == g_tests ? 0 : 1;
}
