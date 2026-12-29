// Linux-only fault boundary: actual canonical backup and linkat publication.
// The test wrapper never changes the production target/library.
#include <huayan/infrastructure/engineering/ProjectRepository.h>
#include <cerrno>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

namespace fs = std::filesystem;
using Repo = huayan::infrastructure::engineering::ProjectRepository;
using Outcome = huayan::application::engineering::ProjectWriteOutcome;

namespace {
enum class Fault { None, BeforeEio, AfterEio, RealConflict };
Fault fault = Fault::None;
int calls = 0;
bool reachedReal = false;
int realResult = -2;
int realError = 0;
int checks = 0, passed = 0;
constexpr char competitor[] = "independent-existing-target";

void check(bool value, const char* label)
{
    ++checks;
    if (value) ++passed;
    std::cout << (value ? "[PASS] " : "[FAIL] ") << label << '\n';
}

void reset(Fault selected)
{
    fault = selected; calls = 0; reachedReal = false; realResult = -2; realError = 0;
}

std::string read(const fs::path& p)
{
    std::ifstream in(p, std::ios::binary);
    if (!in) throw std::runtime_error("cannot read fixture");
    return {std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
}

void write(const fs::path& p, const std::string& bytes)
{
    std::ofstream out(p, std::ios::binary | std::ios::trunc);
    out.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
    out.close();
    if (!out) throw std::runtime_error("cannot write fixture");
}

std::vector<fs::path> stages(const fs::path& target)
{
    std::vector<fs::path> result;
    const auto prefix = target.filename().string() + ".stage-";
    for (const auto& entry : fs::directory_iterator(target.parent_path()))
        if (entry.path().filename().string().starts_with(prefix)) result.push_back(entry.path());
    return result;
}

bool statFile(const fs::path& p, struct stat& value)
{
    return ::lstat(p.c_str(), &value) == 0 && S_ISREG(value.st_mode);
}
bool privateFile(const fs::path& p, unsigned links)
{
    struct stat value{};
    return statFile(p, value) && value.st_uid == ::geteuid()
        && (value.st_mode & 07777) == 0600 && value.st_nlink == links;
}
bool sameFile(const fs::path& a, const fs::path& b)
{
    struct stat left{}, right{};
    return statFile(a,left) && statFile(b,right) && left.st_dev == right.st_dev
        && left.st_ino == right.st_ino;
}

struct Cleanup {
    fs::path root;
    ~Cleanup() { std::error_code ec; fs::remove_all(root, ec); }
};

void concurrency(const fs::path& source, const fs::path& target)
{
    constexpr int n = 8;
    int gate[2];
    if (::pipe(gate) != 0) throw std::runtime_error("pipe failed");
    std::vector<pid_t> children;
    for (int i = 0; i < n; ++i) {
        const pid_t pid = ::fork();
        if (pid == 0) {
            ::close(gate[1]);
            char token;
            ssize_t len;
            do { len = ::read(gate[0], &token, 1); } while (len < 0 && errno == EINTR);
            ::close(gate[0]);
            if (len != 1) ::_exit(3);
            auto result = Repo::copySavedDocumentToNewPath(source, target);
            ::_exit(result.committed() ? 0 : result.outcome == Outcome::PreCommitFailure ? 1 : 2);
        }
        if (pid < 0) break;
        children.push_back(pid);
    }
    ::close(gate[0]);
    for (std::size_t i = 0; i < children.size(); ++i) {
        const char token = 's';
        if (::write(gate[1], &token, 1) != 1) break;
    }
    ::close(gate[1]);
    int winners = 0, conflicts = 0;
    for (auto pid : children) {
        int result = 0;
        pid_t got;
        do { got = ::waitpid(pid, &result, 0); } while (got < 0 && errno == EINTR);
        if (got == pid && WIFEXITED(result)) {
            winners += WEXITSTATUS(result) == 0;
            conflicts += WEXITSTATUS(result) == 1;
        }
    }
    check(children.size() == n && winners == 1 && conflicts == n - 1,
          "eight real processes: one committed, seven definite local conflicts");
}
} // namespace

extern "C" int __real_linkat(int, const char*, int, const char*, int);
extern "C" int __wrap_linkat(int from, const char* oldName, int to, const char* newName, int flags)
{
    ++calls;
    const auto selected = fault;
    fault = Fault::None;
    if (selected == Fault::BeforeEio) { errno = EIO; return -1; }
    if (selected == Fault::RealConflict) {
        // Materialize an independent winner immediately before the actual
        // kernel link. This is a real EEXIST, not a fabricated errno.
        int fd = ::openat(to, newName, O_CREAT | O_EXCL | O_WRONLY | O_CLOEXEC, 0600);
        if (fd < 0) return -1;
        const auto bytes = ::write(fd, competitor, sizeof(competitor)-1);
        const auto closed = ::close(fd);
        if (bytes != static_cast<ssize_t>(sizeof(competitor)-1) || closed != 0) {
            errno = EIO; return -1;
        }
    }
    reachedReal = true;
    realResult = __real_linkat(from, oldName, to, newName, flags);
    realError = realResult == 0 ? 0 : errno;
    if (selected == Fault::AfterEio && realResult == 0) { errno = EIO; return -1; }
    if (realResult != 0) errno = realError;
    return realResult;
}

int main()
{
    try {
        const auto root = fs::temp_directory_path() / ("huayan-backup-ack-" + std::to_string(::getpid()));
        if (!fs::create_directory(root)) throw std::runtime_error("fixture root exists");
        Cleanup cleanup{root};
        if (::chmod(root.c_str(), 0755) != 0) throw std::runtime_error("cannot set shared-readable root");
        const auto source = root / "original.hy";
        const auto bytes = " \r\n" + read(fs::path(FIXTURE_DIR)/"valid"/"opaque-extension.json") + "\r\n ";
        write(source, bytes);
        if (::chmod(source.c_str(), 0600) != 0) throw std::runtime_error("cannot set private source");
        check(Repo::readDocumentFromPathDiagnosed(source).ok(), "actual canonical source valid");

        const auto existing = root / "existing.hy";
        write(existing, competitor);
        reset(Fault::BeforeEio);
        auto result = Repo::copySavedDocumentToNewPath(source, existing);
        check(result.outcome == Outcome::PreCommitFailure && calls == 0,
              "existing target rejected before publication attempt");
        check(read(existing) == competitor && stages(existing).empty(), "existing target untouched, no stage");

        const auto acknowledgedUnknown = root / "ack-lost.hy";
        reset(Fault::AfterEio);
        result = Repo::copySavedDocumentToNewPath(source, acknowledgedUnknown);
        const auto ackStages = stages(acknowledgedUnknown);
        check(calls == 1 && reachedReal && realResult == 0, "real link succeeded then ACK EIO injected");
        check(result.outcome == Outcome::OutcomeUnknownRecoveryRequired && !result.committed(),
              "successful publication with lost ACK is UNKNOWN, not safe retry");
        check(ackStages.size() == 1 && fs::exists(acknowledgedUnknown)
            && read(acknowledgedUnknown) == bytes && read(ackStages.front()) == bytes
            && privateFile(acknowledgedUnknown,2) && privateFile(ackStages.front(),2)
            && sameFile(acknowledgedUnknown,ackStages.front()),
              "actual target and exact private stage retained, identical inode and bytes");

        const auto unknownBefore = root / "unknown-before.hy";
        reset(Fault::BeforeEio);
        result = Repo::copySavedDocumentToNewPath(source, unknownBefore);
        const auto beforeStages = stages(unknownBefore);
        check(calls == 1 && !reachedReal, "EIO injected with actual link not executed");
        check(result.outcome == Outcome::OutcomeUnknownRecoveryRequired && !result.committed(),
              "unproven publication returns UNKNOWN even when test knows it did not run");
        check(!fs::exists(unknownBefore) && beforeStages.size() == 1
            && privateFile(beforeStages.front(),1) && read(beforeStages.front()) == bytes,
              "absent target and original private stage preserved");

        const auto collision = root / "actual-conflict.hy";
        reset(Fault::RealConflict);
        result = Repo::copySavedDocumentToNewPath(source, collision);
        check(calls == 1 && reachedReal && realResult == -1 && realError == EEXIST, "actual kernel EEXIST race");
        check(result.outcome == Outcome::PreCommitFailure && read(collision) == competitor
            && stages(collision).empty(), "definite local distinct-target conflict safely rejects and retires only own stage");

        const auto concurrent = root / "concurrent.hy";
        reset(Fault::None);
        concurrency(source, concurrent);
        check(privateFile(concurrent,1) && read(concurrent) == bytes && stages(concurrent).empty(),
              "actual winner complete private data and no residue for definite conflicts");
        check(read(source) == bytes && privateFile(source,1), "all outcomes preserve original source bytes and permissions");
        std::cout << passed << '/' << checks << " create-only publication outcome checks passed\n";
        return passed == checks ? 0 : 1;
    } catch (const std::exception& e) {
        std::cerr << e.what() << '\n'; return 1;
    }
}
