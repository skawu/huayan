// ZT-Task-9: real saved .hy document backup and independent restore.
// Exercise ProjectRepository's production reader and shared physical committer;
// never substitute a test-only serializer or existence-check/copy path.

#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#ifndef _WIN32
#include <cerrno>
#include <sys/wait.h>
#include <unistd.h>
#endif

namespace fs = std::filesystem;
using huayan::application::engineering::ProjectWriteOutcome;
using huayan::infrastructure::engineering::ProjectRepository;
using huayan::infrastructure::storage::PhysicalCommitFault;
using huayan::infrastructure::storage::setPhysicalCommitFaultMask;
using ReadStatus = ProjectRepository::ProjectDocumentReadStatus;

namespace {

int cases = 0;
int failures = 0;

void check(bool condition, const char* text)
{
    ++cases;
    if (!condition) ++failures;
    (condition ? std::cout : std::cerr)
        << (condition ? "[PASS] " : "[FAIL] ") << text << '\n';
}

std::string readFile(const fs::path& path)
{
    std::ifstream in(path, std::ios::binary);
    if (!in) throw std::runtime_error("cannot open fixture/result file");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void writeFile(const fs::path& path, const std::string& bytes)
{
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    if (!out) throw std::runtime_error("cannot write .hy test input");
}

bool rejected(const ProjectRepository::ProjectDocumentCopyResult& result)
{
    return result.outcome == ProjectWriteOutcome::PreCommitFailure
        && !result.committed() && !result.detail.empty();
}

struct ScopedDirectory {
    fs::path path;
    ~ScopedDirectory()
    {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

int workerResult(const fs::path& source, const fs::path& target)
{
    const auto result = ProjectRepository::copySavedDocumentToNewPath(source, target);
    if (result.committed() && result.sourceStatus == ReadStatus::Ok) return 0;
    if (rejected(result) && result.sourceStatus == ReadStatus::Ok) return 1;
    return 2;
}

void concurrentCreate(const fs::path& sourceA, const fs::path& sourceB,
                      const fs::path& target)
{
    constexpr int workerCount = 8;
    std::vector<int> results;
#ifdef _WIN32
    // Thread-level regression on Windows; POSIX build also exercises
    // separate processes below (no shared locks or stage counters).
    std::vector<std::thread> workers;
    results.resize(workerCount, 2);
    for (int i = 0; i < workerCount; ++i) {
        workers.emplace_back([&, i] {
            results[i] = workerResult(i % 2 == 0 ? sourceA : sourceB, target);
        });
    }
    for (auto& worker : workers) worker.join();
#else
    int gate[2];
    if (::pipe(gate) != 0) throw std::runtime_error("cannot create process test gate");
    std::vector<pid_t> children;
    for (int i = 0; i < workerCount; ++i) {
        const auto pid = ::fork();
        if (pid == 0) {
            ::close(gate[1]);
            char token;
            ssize_t n;
            do { n = ::read(gate[0], &token, 1); } while (n < 0 && errno == EINTR);
            ::close(gate[0]);
            if (n != 1) ::_exit(2);
            try {
                ::_exit(workerResult(i % 2 == 0 ? sourceA : sourceB, target));
            } catch (...) {
                ::_exit(2);
            }
        }
        if (pid < 0) break;
        children.push_back(pid);
    }
    ::close(gate[0]);
    for (std::size_t i = 0; i < children.size(); ++i) {
        char token = 'x';
        ssize_t n;
        do { n = ::write(gate[1], &token, 1); } while (n < 0 && errno == EINTR);
        if (n != 1) break;
    }
    ::close(gate[1]);
    for (auto pid : children) {
        int status = 0;
        pid_t waited;
        do { waited = ::waitpid(pid, &status, 0); } while (waited < 0 && errno == EINTR);
        results.push_back(waited == pid && WIFEXITED(status) ? WEXITSTATUS(status) : 2);
    }
#endif
    int winners = 0;
    int conflicts = 0;
    for (const auto result : results) {
        winners += result == 0;
        conflicts += result == 1;
    }
    check(results.size() == workerCount, "all concurrent writers exercised");
    check(winners == 1 && conflicts == workerCount - 1,
          "same destination: exactly one commit, all others fail closed");
    const auto actual = readFile(target);
    check(actual == readFile(sourceA) || actual == readFile(sourceB),
          "concurrent target contains a complete original snapshot");
}

} // namespace

int main()
{
    try {
        const auto stamp = std::to_string(
            std::chrono::steady_clock::now().time_since_epoch().count());
        const auto root = fs::temp_directory_path() / ("huayan-project-copy-" + stamp);
        if (!fs::create_directory(root)) throw std::runtime_error("test directory already exists");
        const ScopedDirectory cleanup{root};

        const auto fixtures = fs::path(FIXTURE_DIR);
        const auto original = root / "original.hy";
        const auto backup = root / "backup.hy";
        const auto restored = root / "restored.hy";
        const auto sourceB = root / "other-project.hy";
        // Include whitespace and opaque vendor fields, not a normalized
        // serialize/deserialize roundtrip, so exact byte preservation matters.
        const auto bytes = " \r\n" + readFile(fixtures / "valid" / "opaque-extension.json") + "\r\n ";
        const auto bytesB = readFile(fixtures / "valid" / "all-domains.json");
        writeFile(original, bytes);
        writeFile(sourceB, bytesB);
        const auto sourceDoc = ProjectRepository::readDocumentFromPathDiagnosed(original);
        check(sourceDoc.ok(), "real canonical original opens");

        auto r = ProjectRepository::copySavedDocumentToNewPath(original, backup);
        check(r.committed() && r.sourceStatus == ReadStatus::Ok, "backup creation commits");
        check(readFile(backup) == bytes && readFile(original) == bytes,
              "backup is byte-identical; source remains unchanged");

        // Updating the original afterward must not affect the backup.
        writeFile(original, bytesB);
        r = ProjectRepository::copySavedDocumentToNewPath(backup, restored);
        check(r.committed(), "independent restore commits to new target");
        const auto restoredDoc = ProjectRepository::readDocumentFromPathDiagnosed(restored);
        check(restoredDoc.ok()
                  && restoredDoc.document.metadata.id.value == sourceDoc.document.metadata.id.value
                  && restoredDoc.document.revision.revisionId.value == sourceDoc.document.revision.revisionId.value
                  && restoredDoc.document.revision.sequence == sourceDoc.document.revision.sequence,
              "restored canonical project retains identity and revision");
        check(readFile(restored) == bytes && readFile(backup) == bytes
                  && readFile(original) == bytesB,
              "restore preserves opaque extensions and snapshot bytes without altering either source");

        // Use the same ordinary save seam used by Designer on an independent
        // project, then prove the backup retains the earlier real revision.
        const auto authored = root / "authored.hy";
        const auto authoredBackup = root / "authored-backup.hy";
        const auto authoredRestore = root / "authored-restore.hy";
        auto edited = sourceDoc.document;
        check(ProjectRepository::commitDocumentToPath(edited, authored)
                  == ProjectWriteOutcome::Committed, "ordinary production save creates .hy");
        const auto saved = ProjectRepository::readDocumentFromPathDiagnosed(authored);
        const auto savedBytes = readFile(authored);
        check(saved.ok() && ProjectRepository::copySavedDocumentToNewPath(authored, authoredBackup).committed(),
              "backup creation from production saved revision");
        edited = saved.document;
        edited.metadata.name = "Changed independently after backup";
        check(ProjectRepository::commitDocumentToPath(edited, authored)
                  == ProjectWriteOutcome::Committed, "ordinary save advances authored project");
        const auto current = ProjectRepository::readDocumentFromPathDiagnosed(authored);
        const auto currentBytes = readFile(authored);
        check(current.ok() && current.document.revision.sequence == saved.document.revision.sequence + 1
                  && current.document.revision.revisionId.value != saved.document.revision.revisionId.value,
              "authored revision advanced independently of backup");
        check(ProjectRepository::copySavedDocumentToNewPath(authoredBackup, authoredRestore).committed(),
              "independent restore of earlier production saved revision");
        const auto earlier = ProjectRepository::readDocumentFromPathDiagnosed(authoredRestore);
        check(earlier.ok() && earlier.document.metadata.id.value == saved.document.metadata.id.value
                  && earlier.document.revision.revisionId.value == saved.document.revision.revisionId.value
                  && earlier.document.revision.sequence == saved.document.revision.sequence
                  && earlier.document.metadata.name == saved.document.metadata.name
                  && readFile(authoredRestore) == savedBytes && readFile(authoredBackup) == savedBytes
                  && readFile(authored) == currentBytes,
              "restore recovers exact earlier revision and leaves newer original intact");

        // A destination is not a normal overwrite/save. Reject every existing
        // directory entry even when it has the same identity or is the source.
        for (const auto& target : {original, backup, restored, root / "." / "backup.hy"}) {
            const auto before = readFile(target);
            r = ProjectRepository::copySavedDocumentToNewPath(backup, target);
            check(rejected(r) && r.sourceStatus == ReadStatus::Ok && readFile(target) == before,
                  "existing destination/alias: no overwrite");
        }
        const auto occupied = root / "not-a-project.hy";
        writeFile(occupied, "KEEP INVALID EXISTING FILE");
        r = ProjectRepository::copySavedDocumentToNewPath(backup, occupied);
        check(rejected(r) && readFile(occupied) == "KEEP INVALID EXISTING FILE",
              "existing corrupt target remains unchanged");
        const auto dirTarget = root / "directory.hy";
        fs::create_directory(dirTarget);
        r = ProjectRepository::copySavedDocumentToNewPath(backup, dirTarget);
        check(rejected(r) && fs::is_directory(dirTarget), "existing directory remains unchanged");

        // Both a live link and a dangling link occupy the final name.
        for (int dangling = 0; dangling < 2; ++dangling) {
            const auto referent = dangling ? root / "absent-referent.hy" : original;
            const auto symlink = root / (dangling ? "dangling.hy" : "link.hy");
            std::error_code ec;
            fs::create_symlink(referent, symlink, ec);
            if (ec) {
#ifdef _WIN32
                std::cout << "[SKIP] Windows symbolic link unavailable: " << ec.message() << '\n';
                continue;
#else
                check(false, "POSIX test symbolic link creation");
                continue;
#endif
            }
            r = ProjectRepository::copySavedDocumentToNewPath(backup, symlink);
            check(rejected(r) && fs::is_symlink(symlink)
                      && fs::read_symlink(symlink) == referent,
                  "symbolic link destination not followed or replaced");
            check(dangling ? !fs::exists(referent) : readFile(referent) == bytesB,
                  "symbolic link referent not created or modified");
        }

        const auto bad = root / "bad.hy";
        const auto noOutput = root / "not-created.hy";
        writeFile(bad, "{\"schemaVersion\":\"1.0.0\",\"metadata\":");
        r = ProjectRepository::copySavedDocumentToNewPath(bad, noOutput);
        check(rejected(r) && r.sourceStatus == ReadStatus::InvalidOrCorrupt && !fs::exists(noOutput),
              "damaged source rejected without target publication");
        r = ProjectRepository::copySavedDocumentToNewPath(bad, original);
        check(rejected(r) && readFile(original) == bytesB, "damaged source does not alter existing project");

        // Unsupported version/legacy must remain distinguishable.
        for (const auto& sample : {fixtures / "invalid" / "invalid-schema-version.json",
                                   fixtures / "legacy" / "precanonical-minimal.json"}) {
            const auto status = ProjectRepository::readDocumentFromPathDiagnosed(sample).status;
            r = ProjectRepository::copySavedDocumentToNewPath(sample, noOutput);
            check(status != ReadStatus::Ok && rejected(r) && r.sourceStatus == status
                      && !fs::exists(noOutput), "unsupported/legacy source retains reader diagnosis");
        }
        r = ProjectRepository::copySavedDocumentToNewPath(root / "missing.hy", noOutput);
        check(rejected(r) && r.sourceStatus == ReadStatus::FileUnavailable && !fs::exists(noOutput),
              "missing source cannot create a copy");
        r = ProjectRepository::copySavedDocumentToNewPath(backup, root / "missing-parent" / "copy.hy");
        check(rejected(r) && !fs::exists(root / "missing-parent"), "missing target parent is not created");

        // Preserve the existing physical three-state contract for create-only.
        for (const auto fault : {PhysicalCommitFault::StageWrite, PhysicalCommitFault::StageDurability,
                                 PhysicalCommitFault::Replace}) {
            setPhysicalCommitFaultMask(static_cast<unsigned>(fault));
            r = ProjectRepository::copySavedDocumentToNewPath(backup, noOutput);
            setPhysicalCommitFaultMask(0);
            check(rejected(r) && !fs::exists(noOutput) && readFile(backup) == bytes,
                  "pre-commit injected failure publishes nothing and preserves source");
        }
        const auto uncertain = root / "uncertain.hy";
        setPhysicalCommitFaultMask(static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        r = ProjectRepository::copySavedDocumentToNewPath(backup, uncertain);
        setPhysicalCommitFaultMask(0);
        check(r.outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired
                  && !r.committed() && fs::exists(uncertain),
              "post-commit uncertainty is not reported as an ordinary failure or success");
        r = ProjectRepository::copySavedDocumentToNewPath(sourceB, uncertain);
        check(rejected(r) && readFile(uncertain) == bytes, "retry does not overwrite an uncertain result");

        concurrentCreate(backup, sourceB, root / "concurrent.hy");
        check(readFile(backup) == bytes && readFile(sourceB) == bytesB,
              "all concurrent source files remain unchanged");
        bool residue = false;
        for (const auto& entry : fs::directory_iterator(root)) {
            if (entry.path().filename().string().find(".stage-") != std::string::npos) residue = true;
        }
        check(!residue, "no stage residue after success or expected failure");

        std::cout << (cases - failures) << '/' << cases << " project backup/restore checks passed\n";
        return failures == 0 ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n';
        return 1;
    }
}
