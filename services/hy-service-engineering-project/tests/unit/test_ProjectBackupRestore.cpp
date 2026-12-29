// ZT-Task-9: real saved .hy document backup and independent restore.
// Exercise ProjectRepository's production reader and shared physical committer;
// never substitute a test-only serializer or existence-check/copy path.

#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>

#include <atomic>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>
#ifdef _WIN32
#include <windows.h>
#include <aclapi.h>
#else
#include <cerrno>
#include <sys/wait.h>
#include <sys/stat.h>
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

#ifdef _WIN32
std::vector<BYTE> creatorIdentity()
{
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token))
        throw std::runtime_error("cannot open test creator token");
    DWORD needed = 0;
    GetTokenInformation(token, TokenUser, nullptr, 0, &needed);
    std::vector<BYTE> data(needed);
    const bool ok = needed != 0 && GetTokenInformation(token, TokenUser, data.data(), needed, &needed);
    CloseHandle(token);
    if (!ok) throw std::runtime_error("cannot read test creator SID");
    return data;
}

// Set an explicit fixture ACL to exercise inheritance from a shared-readable
// directory (synthetic test data only). Do not rely on the test runner's
// default user profile ACL.
void setFixtureAcl(const fs::path& path, bool sharedReadDirectory)
{
    auto token = creatorIdentity();
    const auto creator = reinterpret_cast<TOKEN_USER*>(token.data())->User.Sid;
    DWORD worldSize = SECURITY_MAX_SID_SIZE;
    std::vector<BYTE> world(worldSize);
    if (!CreateWellKnownSid(WinWorldSid, nullptr, world.data(), &worldSize))
        throw std::runtime_error("cannot construct test Everyone SID");
    const DWORD aceOverhead = sizeof(ACCESS_ALLOWED_ACE) - sizeof(DWORD);
    const DWORD size = sizeof(ACL) + aceOverhead + GetLengthSid(creator)
        + (sharedReadDirectory ? aceOverhead + worldSize : 0);
    std::vector<BYTE> bytes(size);
    auto acl = reinterpret_cast<PACL>(bytes.data());
    const DWORD inheritance = sharedReadDirectory ? CONTAINER_INHERIT_ACE | OBJECT_INHERIT_ACE : 0;
    if (!InitializeAcl(acl, size, ACL_REVISION)
        || !AddAccessAllowedAceEx(acl, ACL_REVISION, inheritance, FILE_ALL_ACCESS, creator)
        || (sharedReadDirectory && !AddAccessAllowedAceEx(acl, ACL_REVISION, inheritance,
               FILE_GENERIC_READ | FILE_GENERIC_EXECUTE, world.data())))
        throw std::runtime_error("cannot construct fixture ACL");
    auto name = path.wstring();
    if (SetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT,
            OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION | PROTECTED_DACL_SECURITY_INFORMATION,
            creator, nullptr, acl, nullptr) != ERROR_SUCCESS)
        throw std::runtime_error("cannot configure fixture ACL");
}

bool privateAcl(const fs::path& path)
{
    auto token = creatorIdentity();
    const auto creator = reinterpret_cast<TOKEN_USER*>(token.data())->User.Sid;
    auto name = path.wstring();
    PSECURITY_DESCRIPTOR descriptor = nullptr;
    PSID owner = nullptr;
    PACL acl = nullptr;
    const DWORD error = GetNamedSecurityInfoW(name.data(), SE_FILE_OBJECT,
        OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION, &owner, nullptr, &acl, nullptr, &descriptor);
    SECURITY_DESCRIPTOR_CONTROL control{};
    DWORD revision = 0;
    void* raw = nullptr;
    bool ok = error == ERROR_SUCCESS && owner && EqualSid(owner, creator)
        && acl && IsValidAcl(acl) && acl->AceCount == 1
        && GetSecurityDescriptorControl(descriptor, &control, &revision)
        && (control & SE_DACL_PROTECTED) && GetAce(acl, 0, &raw);
    if (ok) {
        const auto* ace = static_cast<const ACCESS_ALLOWED_ACE*>(raw);
        ok = ace->Header.AceType == ACCESS_ALLOWED_ACE_TYPE && ace->Header.AceFlags == 0
            && ace->Mask == FILE_ALL_ACCESS && EqualSid(const_cast<DWORD*>(&ace->SidStart), creator);
    }
    if (descriptor) LocalFree(descriptor);
    return ok;
}

#else
struct ScopedUmask {
    mode_t previous;
    explicit ScopedUmask(mode_t mask) : previous(::umask(mask)) {}
    ~ScopedUmask() { ::umask(previous); }
};
mode_t mode(const fs::path& path)
{
    struct stat info{};
    if (::stat(path.c_str(), &info) != 0) throw std::runtime_error("cannot stat test artifact");
    return info.st_mode & 0777;
}
#endif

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
#ifndef _WIN32
        // Reproduce the independent review's exact shared-readable setting.
        const ScopedUmask callerUmask(0022);
        if (::chmod(root.c_str(), 0755) != 0) throw std::runtime_error("cannot set test directory mode");
        check(mode(root) == 0755, "shared-readable creator-owned target directory");
#else
        setFixtureAcl(root, true);
#endif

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
#ifndef _WIN32
        if (::chmod(original.c_str(), 0600) != 0) throw std::runtime_error("cannot set private source mode");
        check(mode(original) == 0600, "private source under caller umask 022");
#else
        setFixtureAcl(original, false);
        check(privateAcl(original), "private Windows source in shared-readable directory");
#endif
        const auto sourceDoc = ProjectRepository::readDocumentFromPathDiagnosed(original);
        check(sourceDoc.ok(), "real canonical original opens");

        auto r = ProjectRepository::copySavedDocumentToNewPath(original, backup);
        check(r.committed() && r.sourceStatus == ReadStatus::Ok, "backup creation commits");
        check(readFile(backup) == bytes && readFile(original) == bytes,
              "backup is byte-identical; source remains unchanged");
#ifndef _WIN32
        check(mode(backup) == 0600 && mode(original) == 0600,
              "backup remains creator-only in shared-readable directory; source mode unchanged");

        // Reject directories other identities can modify, including sticky
        // directories: a shared-readable directory remains admissible.
        for (auto permissions : {0775, 0777, 01777}) {
            const auto unsafe = root / ("unsafe-" + std::to_string(permissions));
            fs::create_directory(unsafe);
            if (::chmod(unsafe.c_str(), permissions) != 0)
                throw std::runtime_error("cannot set unsafe test directory mode");
            const auto target = unsafe / "not-created.hy";
            const auto refused = ProjectRepository::copySavedDocumentToNewPath(original, target);
            check(rejected(refused) && fs::is_empty(unsafe) && mode(original) == 0600
                      && readFile(original) == bytes,
                  "group/other-writable parent rejected before stage or target creation");
        }
        // Observe the real live stage namespace during a larger write.
        // No test-only production hook or elevated syscall tracing required.
        const auto observedTarget = root / "stage-observation.dat";
        const std::string observedPayload(32u << 20, 'z');
        std::atomic<bool> ready{false}, finished{false};
        bool sawStage = false, sawNonemptyStage = false, broadStage = false;
        std::thread observer([&] {
            ready.store(true);
            while (!finished.load()) {
                std::error_code ec;
                for (fs::directory_iterator it(root, ec), end; !ec && it != end; it.increment(ec)) {
                    const auto path = it->path();
                    if (path.filename().string().find("stage-observation.dat.stage-") != 0) continue;
                    struct stat info{};
                    if (::lstat(path.c_str(), &info) == 0) {
                        sawStage = true;
                        sawNonemptyStage |= info.st_size > 0;
                        broadStage |= (info.st_mode & 07777) != 0600;
                    }
                }
                std::this_thread::yield();
            }
        });
        while (!ready.load()) std::this_thread::yield();
        const auto observed = huayan::infrastructure::storage::commitNewFileAtomically(
            observedTarget, observedPayload);
        finished.store(true);
        observer.join();
        check(sawStage && sawNonemptyStage && !broadStage,
              "live nonempty stage is creator-only throughout observed samples");
        check(observed.committed() && mode(observedTarget) == 0600
                  && readFile(observedTarget) == observedPayload,
              "observed stage publishes same complete private bytes");

        const auto actualPrivate = root / "actual-parent";
        fs::create_directory(actualPrivate);
        const auto linkedParent = root / "linked-parent";
        fs::create_directory_symlink(actualPrivate, linkedParent);
        check(rejected(ProjectRepository::copySavedDocumentToNewPath(original, linkedParent / "copy.hy"))
                  && fs::is_empty(actualPrivate), "symbolic-link parent rejected before stage creation");
#else
        check(privateAcl(original) && privateAcl(backup),
              "backup ACL excludes inherited Everyone reader; source stays private");
#endif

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
#ifndef _WIN32
        check(mode(restored) == 0600 && mode(backup) == 0600 && mode(original) == 0600,
              "restored copy and private sources retain creator-only access");
#else
        check(privateAcl(restored) && privateAcl(backup) && privateAcl(original),
              "restored copy and Windows source ACLs remain protected creator-only");
#endif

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
#ifndef _WIN32
            check(mode(backup) == 0600, "pre-commit failure preserves source access restrictions");
            bool failedStageResidue = false;
            for (const auto& entry : fs::directory_iterator(root)) {
                if (entry.path().filename().string().find("not-created.hy.stage-") != std::string::npos)
                    failedStageResidue = true;
            }
            check(!failedStageResidue, "pre-commit fault retires only its private stage");
#else
            check(privateAcl(backup), "pre-commit failure preserves Windows source ACL");
#endif
        }
        const auto uncertain = root / "uncertain.hy";
        setPhysicalCommitFaultMask(static_cast<unsigned>(PhysicalCommitFault::PostCommitConfirmation));
        r = ProjectRepository::copySavedDocumentToNewPath(backup, uncertain);
        setPhysicalCommitFaultMask(0);
        check(r.outcome == ProjectWriteOutcome::OutcomeUnknownRecoveryRequired
                  && !r.committed() && fs::exists(uncertain),
              "post-commit uncertainty is not reported as an ordinary failure or success");
#ifndef _WIN32
        check(mode(uncertain) == 0600 && mode(backup) == 0600,
              "post-commit uncertain artifact remains private");
#else
        check(privateAcl(uncertain) && privateAcl(backup), "post-commit uncertain Windows artifact remains private");
#endif
        r = ProjectRepository::copySavedDocumentToNewPath(sourceB, uncertain);
        check(rejected(r) && readFile(uncertain) == bytes, "retry does not overwrite an uncertain result");

        concurrentCreate(backup, sourceB, root / "concurrent.hy");
#ifndef _WIN32
        check(mode(root / "concurrent.hy") == 0600,
              "concurrent winner has private mode independent of caller umask");
#else
        check(privateAcl(root / "concurrent.hy"), "Windows concurrent winner has protected creator-only ACL");
#endif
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
