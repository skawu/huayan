#include "hyrootedphysicalreader.h"

#include <algorithm>
#include <array>
#include <openssl/evp.h>
#include <limits>
#include <map>
#include <set>
#include <sstream>
#include <vector>

#if defined(__linux__) && __has_include(<linux/openat2.h>) && __has_include(<linux/stat.h>) && __has_include(<linux/capability.h>)
#  include <cerrno>
#  include <dirent.h>
#  include <fcntl.h>
#  include <linux/capability.h>
#  include <linux/magic.h>
#  include <linux/openat2.h>
#  include <linux/stat.h>
#  include <sys/stat.h>
#  include <sys/statfs.h>
#  include <sys/statvfs.h>
#  include <sys/syscall.h>
#  include <unistd.h>
#  if defined(SYS_openat2) && defined(SYS_statx) && defined(SYS_faccessat2) && defined(SYS_capget) && defined(STATX_MNT_ID) && defined(AT_EMPTY_PATH) && defined(AT_EACCESS) && defined(ST_NODEV)
#    define HUAYAN_QUALIFIED_ROOTED_LINUX 1
#  endif
#endif

namespace huayan::service::engineeringasset {

namespace {
using E = RootedReadError;
constexpr std::uint64_t kManifestLimit = 256u * 1024u;
constexpr std::uint64_t kDefinitionLimit = 1024u * 1024u;
}

std::string_view rootedReadErrorCode(RootedReadError error) noexcept
{
    switch (error) {
    case E::None: return "NONE";
    case E::SourceUnverified: return "SOURCE_UNVERIFIED";
    case E::AccessDenied: return "ACCESS_DENIED";
    case E::PathUnsafe: return "PATH_UNSAFE";
    case E::ResourceMissing: return "RESOURCE_MISSING";
    case E::ResourceExtra: return "RESOURCE_EXTRA";
    case E::ResourceLimit: return "RESOURCE_LIMIT";
    case E::ContentMismatch: return "CONTENT_MISMATCH";
    case E::SnapshotChanged: return "SNAPSHOT_CHANGED";
    case E::IoFailure: return "IO_FAILURE";
    case E::DeadlineExceeded: return "DEADLINE_EXCEEDED";
    }
    return "SOURCE_UNVERIFIED";
}

PhysicalReadBudget::PhysicalReadBudget() noexcept
    : deadline_(std::chrono::steady_clock::now() + std::chrono::seconds(30)) {}

bool PhysicalReadBudget::expired() const noexcept
{
    return std::chrono::steady_clock::now() >= deadline_;
}

bool PhysicalReadBudget::reserveEdges(std::size_t count) noexcept
{
    if (expired() || count > edges_) return false;
    edges_ -= count;
    return true;
}

bool PhysicalReadBudget::reserveManifest(std::uint64_t bytes) noexcept
{
    if (expired() || !packages_ || bytes > kManifestLimit || bytes > bytes_) return false;
    --packages_;
    bytes_ -= bytes;
    return true;
}

bool PhysicalReadBudget::reserveTree(std::size_t entries, std::size_t resources,
                                     std::uint64_t bytes) noexcept
{
    if (expired() || resources > 512 || entries > entries_ ||
        resources > resources_ || bytes > bytes_) return false;
    entries_ -= entries;
    resources_ -= resources;
    bytes_ -= bytes;
    return true;
}

#ifdef HUAYAN_QUALIFIED_ROOTED_LINUX
namespace {

class Fd final {
public:
    Fd() = default;
    explicit Fd(int value) noexcept : value_(value) {}
    ~Fd() { reset(); }
    Fd(const Fd&) = delete;
    Fd& operator=(const Fd&) = delete;
    Fd(Fd&& other) noexcept : value_(other.release()) {}
    Fd& operator=(Fd&& other) noexcept {
        if (this != &other) { reset(); value_ = other.release(); }
        return *this;
    }
    explicit operator bool() const noexcept { return value_ >= 0; }
    int get() const noexcept { return value_; }
    int release() noexcept { return std::exchange(value_, -1); }
private:
    void reset() noexcept { if (value_ >= 0) ::close(std::exchange(value_, -1)); }
    int value_{-1};
};

E osError(int value) noexcept
{
    switch (value) {
    case EACCES: case EPERM: return E::AccessDenied;
    case ENOENT: return E::ResourceMissing;
    case ELOOP: case EXDEV: case ENOTDIR: return E::PathUnsafe;
    case ENOSYS: case EINVAL: case EOPNOTSUPP: return E::SourceUnverified;
    case EAGAIN: case ESTALE: return E::SnapshotChanged;
    case EMFILE: case ENFILE: return E::ResourceLimit;
    default: return E::IoFailure;
    }
}

E expiredOr(PhysicalReadBudget& budget, E error) noexcept
{
    return budget.expired() ? E::DeadlineExceeded : error;
}

std::pair<Fd,E> openRelative(int directory, std::string_view path,
                             int flags, PhysicalReadBudget& budget)
{
    if (budget.expired()) return {Fd{}, E::DeadlineExceeded};
    // Only call this for fixed or already validated relative paths (including
    // internal "." when obtaining an independent directory stream).
    std::string name(path);
    struct open_how how{};
    how.flags = static_cast<std::uint64_t>(flags | O_CLOEXEC | O_NOFOLLOW);
    how.resolve = RESOLVE_BENEATH | RESOLVE_NO_SYMLINKS |
                  RESOLVE_NO_MAGICLINKS | RESOLVE_NO_XDEV;
    int fd;
    do {
        fd = static_cast<int>(::syscall(SYS_openat2, directory, name.c_str(), &how, sizeof(how)));
    } while (fd < 0 && errno == EINTR && !budget.expired());
    if (fd < 0) return {Fd{}, expiredOr(budget, osError(errno))};
    Fd held(fd);
    if (budget.expired()) return {Fd{}, E::DeadlineExceeded};
    return {std::move(held), E::None};
}

constexpr int kReadFile = O_RDONLY | O_NONBLOCK | O_NOCTTY;
constexpr int kReadDirectory = kReadFile | O_DIRECTORY;
constexpr int kInspectFile = O_PATH;
constexpr int kInspectDirectory = kInspectFile | O_DIRECTORY;
constexpr std::string_view kManifestPath = "asset-package.manifest.json";

bool oneName(std::string_view name) noexcept
{
    return !name.empty() && name.size() <= 255 && name != "." && name != ".." &&
           name.find('/') == std::string_view::npos &&
           name.find('\0') == std::string_view::npos;
}

// Exclude atime: merely reading files/directories can change it. ctime catches
// permission/ownership/link changes and mtime covers ordinary content edits.
struct Metadata {
    std::uint64_t mount{};
    struct stat stat{};
};

bool sameMetadata(const Metadata& l, const Metadata& r) noexcept
{
    const auto& a=l.stat; const auto& b=r.stat;
    return l.mount == r.mount && a.st_dev == b.st_dev && a.st_ino == b.st_ino &&
           a.st_mode == b.st_mode && a.st_nlink == b.st_nlink &&
           a.st_uid == b.st_uid && a.st_gid == b.st_gid && a.st_size == b.st_size &&
           a.st_mtim.tv_sec == b.st_mtim.tv_sec && a.st_mtim.tv_nsec == b.st_mtim.tv_nsec &&
           a.st_ctim.tv_sec == b.st_ctim.tv_sec && a.st_ctim.tv_nsec == b.st_ctim.tv_nsec;
}

E metadata(int fd, Metadata& out, PhysicalReadBudget& budget)
{
    if (budget.expired()) return E::DeadlineExceeded;
    struct statx sx{};
    if (::fstat(fd, &out.stat) != 0) return expiredOr(budget, osError(errno));
    if (::syscall(SYS_statx, fd, "", AT_EMPTY_PATH | AT_SYMLINK_NOFOLLOW,
                  STATX_MNT_ID, &sx) != 0) return expiredOr(budget, osError(errno));
    if (!(sx.stx_mask & STATX_MNT_ID) || !sx.stx_mnt_id) return E::SourceUnverified;
    out.mount = sx.stx_mnt_id;
    return expiredOr(budget, E::None);
}

E currentAccess(int fd, bool directory, PhysicalReadBudget& budget)
{
    if (budget.expired()) return E::DeadlineExceeded;
    const auto uid=::geteuid(), gid=::getegid();
    if (!currentLinuxFilesystemIdentityMatches(uid,gid))
        return expiredOr(budget,E::AccessDenied);
    // Actual current VFS access for this inode under the effective subject,
    // including ACLs. A prior successful open/read is not authorization now.
    if (::syscall(SYS_faccessat2, fd, "", R_OK | (directory ? X_OK : 0),
                  AT_EMPTY_PATH | AT_EACCESS) != 0)
        return expiredOr(budget, osError(errno));
    if (!currentLinuxFilesystemIdentityMatches(uid,gid))
        return expiredOr(budget,E::AccessDenied);
    return expiredOr(budget, E::None);
}

bool validKind(const Metadata& value, bool directory) noexcept
{
    return directory ? S_ISDIR(value.stat.st_mode)
                     : S_ISREG(value.stat.st_mode) && value.stat.st_nlink == 1 &&
                       value.stat.st_size >= 0;
}

E sameHeld(int fd, const Metadata& initial, bool directory,
           PhysicalReadBudget& budget)
{
    Metadata now;
    E error=metadata(fd, now, budget);
    if (error != E::None) return error;
    if (!validKind(now, directory) || !sameMetadata(initial, now)) return E::SnapshotChanged;
    return currentAccess(fd, directory, budget);
}

// A fixed, actual kernel procfs entry only (never a source-controlled file).
// Limits avoid using potentially unbounded proc output as a qualification input.
std::pair<std::string,E> procText(const char* path, std::size_t limit,
                                  PhysicalReadBudget& budget)
{
    if (budget.expired()) return {{}, E::DeadlineExceeded};
    Fd file(::open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW | O_NONBLOCK | O_NOCTTY));
    if (!file) return {{}, expiredOr(budget, E::SourceUnverified)};
    struct statfs fs{};
    if (::fstatfs(file.get(), &fs) != 0 || fs.f_type != PROC_SUPER_MAGIC)
        return {{}, E::SourceUnverified};
    std::string value;
    char buffer[4096];
    for (;;) {
        if (budget.expired()) return {{}, E::DeadlineExceeded};
        auto n=::read(file.get(), buffer, sizeof(buffer));
        if (n < 0) {
            if (errno == EINTR) continue;
            return {{}, expiredOr(budget, E::SourceUnverified)};
        }
        if (n == 0) break;
        if (static_cast<std::size_t>(n) > limit-value.size()) return {{}, E::SourceUnverified};
        value.append(buffer, static_cast<std::size_t>(n));
    }
    if (budget.expired()) return {{}, E::DeadlineExceeded};
    return {std::move(value), E::None};
}

bool fullIdentityMap(std::string_view text)
{
    // The initial fully identity-mapped namespace is the explicitly qualified
    // DEV case. A partial/nonidentity mapping describes only the immediate
    // parent namespace, not a physical host uid; it supplies insufficient
    // evidence for this source profile and is not deemed inherently malicious.
    std::istringstream input{std::string(text)};
    std::uint64_t a{}, b{}, n{};
    std::string extra;
    return (input >> a >> b >> n) && a == 0 && b == 0 && n == 4294967295ull &&
           !(input >> extra);
}

struct Principal {
    uid_t uid{};
    gid_t gid{};
    std::vector<gid_t> groups;
    bool operator==(const Principal& other) const noexcept {
        return uid == other.uid && gid == other.gid && groups == other.groups;
    }
};

E principal(Principal& out, PhysicalReadBudget& budget, bool proveNamespace)
{
    if (budget.expired()) return E::DeadlineExceeded;
    uid_t ruid{}, euid{}, suid{};
    gid_t rgid{}, egid{}, sgid{};
    if (::getresuid(&ruid,&euid,&suid) != 0 || ::getresgid(&rgid,&egid,&sgid) != 0 ||
        !euid || ruid != euid || suid != euid || rgid != egid || sgid != egid)
        return E::SourceUnverified;
    struct __user_cap_header_struct hdr{};
    hdr.version = _LINUX_CAPABILITY_VERSION_3;
    struct __user_cap_data_struct caps[2]{};
    if (::syscall(SYS_capget, &hdr, caps) != 0 || hdr.version != _LINUX_CAPABILITY_VERSION_3)
        return E::SourceUnverified;
    for (const auto& cap : caps)
        if (cap.effective || cap.permitted || cap.inheritable) return E::SourceUnverified;
    const int count=::getgroups(0,nullptr);
    if (count < 0 || count > 65536) return E::SourceUnverified;
    std::vector<gid_t> groups(static_cast<std::size_t>(count));
    if (count && ::getgroups(count, groups.data()) != count) return E::SourceUnverified;
    std::sort(groups.begin(), groups.end());
    if (!currentLinuxFilesystemIdentityMatches(euid,egid))
        return expiredOr(budget,E::AccessDenied);
    out={euid,egid,std::move(groups)};
    if (proveNamespace) {
        auto [uids,ue]=procText("/proc/thread-self/uid_map",4096,budget);
        if (ue != E::None) return ue;
        auto [gids,ge]=procText("/proc/thread-self/gid_map",4096,budget);
        if (ge != E::None) return ge;
        if (!fullIdentityMap(uids) || !fullIdentityMap(gids)) return E::SourceUnverified;
    }
    return expiredOr(budget, E::None);
}

bool option(std::string_view options, std::string_view expected) noexcept
{
    while (!options.empty()) {
        const auto i=options.find(',');
        if (options.substr(0,i) == expected) return true;
        if (i == std::string_view::npos) break;
        options.remove_prefix(i+1);
    }
    return false;
}

E qualifiedFilesystem(int fd, std::uint64_t mountId, PhysicalReadBudget& budget)
{
    if (budget.expired()) return E::DeadlineExceeded;
    struct statfs fs{};
    struct statvfs vfs{};
    if (::fstatfs(fd,&fs) != 0 || ::fstatvfs(fd,&vfs) != 0 ||
        fs.f_type != EXT4_SUPER_MAGIC || !(vfs.f_flag & ST_NODEV)) return E::SourceUnverified;
    // The magic is shared with ext2/ext3. Bind kernel statx mount ID to the
    // actual mountinfo record, which must identify an ext4 mount with nodev.
    auto [mounts,error]=procText("/proc/thread-self/mountinfo",4u*1024u*1024u,budget);
    if (error != E::None) return error;
    std::istringstream lines(mounts);
    std::string line;
    unsigned matches=0;
    bool qualified=false;
    while (std::getline(lines,line)) {
        if (budget.expired()) return E::DeadlineExceeded;
        std::istringstream fields(line);
        std::uint64_t id{}, parent{};
        std::string dev,root,point,options,token,type,source,super;
        if (!(fields >> id >> parent >> dev >> root >> point >> options) || id != mountId) continue;
        ++matches;
        while (fields >> token && token != "-") {}
        if (token != "-" || !(fields >> type >> source >> super)) return E::SourceUnverified;
        qualified=type == "ext4" && option(options,"nodev");
    }
    return expiredOr(budget, matches == 1 && qualified ? E::None : E::SourceUnverified);
}

struct Held {
    Fd fd;
    Metadata initial;
    bool read{};
};

bool supportedDefinition(const PhysicalResource& r) noexcept
{
    return r.kind == "component" || r.kind == "kit" || r.kind == "template";
}

bool sameResource(const PhysicalResource& a, const PhysicalResource& b) noexcept
{
    return a.path == b.path && a.kind == b.kind && a.id == b.id &&
           a.version == b.version && a.usageType == b.usageType &&
           a.bytes == b.bytes && a.sha256 == b.sha256;
}

RootedBytesResult readExact(Held& file, std::uint64_t size, PhysicalReadBudget& budget)
{
    E error=sameHeld(file.fd.get(),file.initial,false,budget);
    if (error != E::None) return {error,{}};
    if (size != static_cast<std::uint64_t>(file.initial.stat.st_size)) return {E::ContentMismatch,{}};
    // Every caller has already reserved this bounded size before this allocation.
    std::string result(static_cast<std::size_t>(size),'\0');
    std::size_t offset=0;
    while (offset < result.size()) {
        if (budget.expired()) return {E::DeadlineExceeded,{}};
        auto n=::pread(file.fd.get(),result.data()+offset,
                       std::min<std::size_t>(65536,result.size()-offset),static_cast<off_t>(offset));
        if (n < 0) {
            if (errno == EINTR) continue;
            return {expiredOr(budget,osError(errno)),{}};
        }
        if (n == 0) return {E::ContentMismatch,{}};
        offset+=static_cast<std::size_t>(n);
    }
    char extra{};
    for (;;) {
        if (budget.expired()) return {E::DeadlineExceeded,{}};
        auto n=::pread(file.fd.get(),&extra,1,static_cast<off_t>(offset));
        if (n < 0) {
            if (errno == EINTR) continue;
            return {expiredOr(budget,osError(errno)),{}};
        }
        if (n != 0) return {E::ContentMismatch,{}};
        break;
    }
    error=sameHeld(file.fd.get(),file.initial,false,budget);
    if (error != E::None) return {error,{}};
    // Deadline checking is not a claim that a kernel I/O syscall is absolutely
    // cancellable. This profile admits only qualified local ext4.
    if (budget.expired()) return {E::DeadlineExceeded,{}};
    return {E::None,std::move(result)};
}

struct DirCloser {
    void operator()(DIR* directory) const noexcept { if (directory) ::closedir(directory); }
};

} // namespace

// No setfsuid/setfsgid probing: even a query-style call can have surprising
// mutation semantics. Read a real procfs thread status and verify the four
// identity columns against actual same-thread kernel IDs before and after.
bool currentLinuxFilesystemIdentityMatches(std::uint32_t uid,
                                          std::uint32_t gid) noexcept
{
    try {
        auto matchesKernel = [&] {
            uid_t r{},e{},sv{}; gid_t gr{},ge{},gs{};
            return uid && gid && uid != std::numeric_limits<std::uint32_t>::max() &&
                gid != std::numeric_limits<std::uint32_t>::max() &&
                ::getresuid(&r,&e,&sv)==0 && ::getresgid(&gr,&ge,&gs)==0 &&
                r==uid && e==uid && sv==uid && gr==gid && ge==gid && gs==gid;
        };
        if (!matchesKernel()) return false;
        PhysicalReadBudget readBudget;
        auto [status,error]=procText("/proc/thread-self/status",1024u*1024u,readBudget);
        if (error != E::None) return false;
        std::istringstream lines(status);
        std::string line;
        bool haveUid=false,haveGid=false;
        while (std::getline(lines,line)) {
            const bool isUid=line.starts_with("Uid:");
            const bool isGid=line.starts_with("Gid:");
            if (!isUid && !isGid) continue;
            bool& have=isUid ? haveUid : haveGid;
            if (have) return false;
            have=true;
            std::istringstream values(line.substr(4));
            std::uint64_t real{},effective{},saved{},filesystem{};
            std::string extra;
            const std::uint64_t expected=isUid ? uid : gid;
            if (!(values>>real>>effective>>saved>>filesystem) || (values>>extra) ||
                real!=expected || effective!=expected || saved!=expected ||
                filesystem!=expected) return false;
        }
        return haveUid && haveGid && !readBudget.expired() && matchesKernel();
    } catch (...) { return false; }
}

std::optional<std::string> physicalRootRegistrationDigest(
    int parentFd, std::string_view name, int rootFd) noexcept
{
    try {
        if (!oneName(name) || parentFd < 0 || rootFd < 0) return std::nullopt;
        PhysicalReadBudget budget;
        Metadata parent, root, current, parentAfter, rootAfter;
        auto identityMatches=[](const Metadata& a,const Metadata& b) {
            return a.mount==b.mount && a.stat.st_dev==b.stat.st_dev &&
                   a.stat.st_ino==b.stat.st_ino && validKind(a,true) && validKind(b,true);
        };
        if (metadata(parentFd,parent,budget)!=E::None ||
            metadata(rootFd,root,budget)!=E::None ||
            !validKind(parent,true) || !validKind(root,true) ||
            parent.mount!=root.mount || parent.stat.st_dev!=root.stat.st_dev ||
            qualifiedFilesystem(rootFd,root.mount,budget)!=E::None) return std::nullopt;
        // Actual mount namespace identity, since mount IDs are namespace scoped.
        Fd ns(::open("/proc/thread-self/ns/mnt",O_RDONLY|O_CLOEXEC));
        struct stat nsStat{};
        struct statfs nsFs{};
        if (!ns || ::fstat(ns.get(),&nsStat)!=0 || ::fstatfs(ns.get(),&nsFs)!=0 ||
            nsFs.f_type!=NSFS_MAGIC) return std::nullopt;
        auto [named,error]=openRelative(parentFd,name,kInspectDirectory,budget);
        if (error!=E::None || metadata(named.get(),current,budget)!=E::None ||
            !identityMatches(root,current) ||
            metadata(parentFd,parentAfter,budget)!=E::None ||
            metadata(rootFd,rootAfter,budget)!=E::None ||
            !identityMatches(parent,parentAfter) || !identityMatches(root,rootAfter) ||
            budget.expired()) return std::nullopt;
        Fd nsAfter(::open("/proc/thread-self/ns/mnt",O_RDONLY|O_CLOEXEC));
        struct stat nsAfterStat{};
        struct statfs nsAfterFs{};
        if (!nsAfter || ::fstat(nsAfter.get(),&nsAfterStat)!=0 ||
            ::fstatfs(nsAfter.get(),&nsAfterFs)!=0 || nsAfterFs.f_type!=NSFS_MAGIC ||
            nsAfterStat.st_dev!=nsStat.st_dev || nsAfterStat.st_ino!=nsStat.st_ino)
            return std::nullopt;
        std::string canonical="HUAYAN-ASSET-DEV-ROOT-IDENTITY-V1";
        canonical.push_back('\0');
        auto number=[&](std::uint64_t n) {
            for (int shift=56;shift>=0;shift-=8)
                canonical.push_back(static_cast<char>((n>>shift)&0xff));
        };
        number(nsStat.st_dev); number(nsStat.st_ino);
        number(parent.mount); number(parent.stat.st_dev); number(parent.stat.st_ino);
        number(root.mount); number(root.stat.st_dev); number(root.stat.st_ino);
        number(name.size()); canonical.append(name);
        std::array<unsigned char,EVP_MAX_MD_SIZE> digest{};
        unsigned int size{};
        if (EVP_Digest(canonical.data(),canonical.size(),digest.data(),&size,
                       EVP_sha256(),nullptr)!=1 || size!=32 || budget.expired())
            return std::nullopt;
        constexpr char hex[]="0123456789abcdef";
        std::string result; result.reserve(64);
        for (unsigned i=0;i<size;++i) {
            result.push_back(hex[digest[i]>>4]);
            result.push_back(hex[digest[i]&15]);
        }
        return result;
    } catch (...) { return std::nullopt; }
}

struct RootedPhysicalReader::Impl {
    PhysicalReadBudget* budget{};
    Fd parent, root;
    Metadata parentMeta, rootMeta;
    Principal initialPrincipal;
    std::string rootName;
    Held manifest;
    std::map<std::string,PhysicalResource> expected;
    std::set<std::string> directories;
    std::map<std::string,Held> directoryHandles, resourceHandles;
    E failure{E::None};
    bool verified{};

    E reject(E error) noexcept {
        if (failure == E::None) failure=error;
        return failure;
    }
    E verifyBudget(PhysicalReadBudget& supplied) noexcept {
        if (failure != E::None) return failure;
        if (&supplied != budget) return reject(E::SourceUnverified);
        if (supplied.expired()) return reject(E::DeadlineExceeded);
        return E::None;
    }

    E checkRegistration(bool final) {
        Principal now;
        E error=principal(now,*budget,final);
        if (error != E::None) return error;
        if (!(now == initialPrincipal)) return E::AccessDenied;
        error=sameHeld(parent.get(),parentMeta,true,*budget);
        if (error != E::None) return error;
        error=sameHeld(root.get(),rootMeta,true,*budget);
        if (error != E::None) return error;
        auto [current,opened]=openRelative(parent.get(),rootName,kInspectDirectory,*budget);
        if (opened != E::None) return opened == E::ResourceMissing ? E::SnapshotChanged : opened;
        error=sameHeld(current.get(),rootMeta,true,*budget);
        if (error != E::None) return error;
        if (final) return qualifiedFilesystem(current.get(),rootMeta.mount,*budget);
        return expiredOr(*budget,E::None);
    }

    E inspectPath(const std::string& path, const Held& object, bool directory) {
        E error=sameHeld(object.fd.get(),object.initial,directory,*budget);
        if (error != E::None) return error;
        auto [current,opened]=openRelative(root.get(),path,
                                          directory ? kInspectDirectory : kInspectFile,*budget);
        if (opened != E::None) return opened == E::ResourceMissing ? E::SnapshotChanged : opened;
        return sameHeld(current.get(),object.initial,directory,*budget);
    }

    E inspectAncestors(const std::string& path) {
        for (std::size_t i=path.find('/'); i != std::string::npos; i=path.find('/',i+1)) {
            auto found=directoryHandles.find(path.substr(0,i));
            if (found == directoryHandles.end()) return E::SourceUnverified;
            E error=inspectPath(found->first,found->second,true);
            if (error != E::None) return error;
        }
        return E::None;
    }

    E capture(std::string_view path, bool directory, Held& object, std::optional<std::uint64_t> size={}) {
        auto [held,error]=openRelative(root.get(),path,directory?kReadDirectory:kReadFile,*budget);
        if (error != E::None) return error;
        Metadata initial;
        error=metadata(held.get(),initial,*budget);
        if (error != E::None) return error;
        if (!validKind(initial,directory) || initial.mount != rootMeta.mount ||
            initial.stat.st_dev != rootMeta.stat.st_dev) return E::PathUnsafe;
        if (size && static_cast<std::uint64_t>(initial.stat.st_size) != *size)
            return E::ContentMismatch;
        error=currentAccess(held.get(),directory,*budget);
        if (error != E::None) return error;
        object=Held{std::move(held),initial,false};
        return expiredOr(*budget,E::None);
    }

    // Enumerate only the known expected tree; unknown entries fail before an
    // open. All actual resource descriptors originate from root-relative
    // openat2, not a directory that may have moved outside the pinned root.
    E walk(const std::string& prefix, int pinnedDir, const Metadata& initial,
           bool first, std::set<std::string>& seen) {
        E error=sameHeld(pinnedDir,initial,true,*budget);
        if (error != E::None) return error;
        // A new file description per read prevents shared readdir offsets.
        auto [stream,opened]=openRelative(pinnedDir,".",kReadDirectory,*budget);
        if (opened != E::None) return opened;
        error=sameHeld(stream.get(),initial,true,*budget);
        if (error != E::None) return error;
        std::unique_ptr<DIR,DirCloser> dir(::fdopendir(stream.get()));
        if (!dir) return expiredOr(*budget,osError(errno));
        (void)stream.release();
        for (;;) {
            if (budget->expired()) return E::DeadlineExceeded;
            errno=0;
            const auto* item=::readdir(dir.get());
            if (!item) {
                if (errno) return expiredOr(*budget,osError(errno));
                break;
            }
            const std::string_view name(item->d_name);
            if (name == "." || name == "..") continue;
            if (name.empty() || name.size() > 64 ||
                prefix.size() + (prefix.empty()?0u:1u) + name.size() > 240)
                return first ? E::ResourceExtra : E::SnapshotChanged;
            std::string path=prefix.empty()?std::string(name):prefix+"/"+std::string(name);
            if (seen.size() >= directories.size()+expected.size()+1 || !seen.insert(path).second)
                return first ? E::ResourceExtra : E::SnapshotChanged;
            if (path == kManifestPath) {
                error=inspectPath(path,manifest,false);
            } else if (directories.contains(path)) {
                if (first) {
                    Held object;
                    error=capture(path,true,object);
                    if (error != E::None) return error;
                    directoryHandles.emplace(path,std::move(object));
                }
                const auto found=directoryHandles.find(path);
                if (found == directoryHandles.end()) return E::SourceUnverified;
                error=inspectPath(path,found->second,true);
                if (error != E::None) return error;
                error=walk(path,found->second.fd.get(),found->second.initial,first,seen);
            } else if (auto found=expected.find(path); found != expected.end()) {
                if (first) {
                    Held object;
                    error=capture(path,false,object,found->second.bytes);
                    if (error != E::None) return error;
                    resourceHandles.emplace(path,std::move(object));
                } else {
                    auto resource=resourceHandles.find(path);
                    if (resource == resourceHandles.end()) return E::SourceUnverified;
                    error=inspectPath(path,resource->second,false);
                }
            } else return first ? E::ResourceExtra : E::SnapshotChanged;
            if (error != E::None) return error;
        }
        error=sameHeld(::dirfd(dir.get()),initial,true,*budget);
        if (error != E::None) return error;
        return sameHeld(pinnedDir,initial,true,*budget);
    }

    E enumerate(bool first) {
        std::set<std::string> seen;
        E error=walk("",root.get(),rootMeta,first,seen);
        if (error != E::None) return error;
        if (seen.size() != directories.size()+expected.size()+1)
            return first ? E::ResourceMissing : E::SnapshotChanged;
        return expiredOr(*budget,E::None);
    }
};

#else
bool currentLinuxFilesystemIdentityMatches(std::uint32_t, std::uint32_t) noexcept
{
    return false;
}
std::optional<std::string> physicalRootRegistrationDigest(
    int, std::string_view, int) noexcept
{
    return std::nullopt;
}
struct RootedPhysicalReader::Impl {};
#endif

RootedPhysicalReader::RootedPhysicalReader(std::unique_ptr<Impl> impl) noexcept
    : impl_(std::move(impl)) {}
RootedPhysicalReader::~RootedPhysicalReader() = default;
RootedPhysicalReader::RootedPhysicalReader(RootedPhysicalReader&&) noexcept = default;
RootedPhysicalReader& RootedPhysicalReader::operator=(RootedPhysicalReader&&) noexcept = default;

std::pair<std::unique_ptr<RootedPhysicalReader>, RootedReadError>
RootedPhysicalReader::open(int trustedParentFd,std::string_view registeredRootName,
                           int pinnedRootFd,PhysicalReadBudget& budget)
{
#ifdef HUAYAN_QUALIFIED_ROOTED_LINUX
    if (budget.expired()) return {nullptr,E::DeadlineExceeded};
    if (!oneName(registeredRootName) || trustedParentFd < 0 || pinnedRootFd < 0)
        return {nullptr,E::SourceUnverified};
    auto impl=std::make_unique<Impl>();
    impl->budget=&budget;
    E error=principal(impl->initialPrincipal,budget,true);
    if (error != E::None) return {nullptr,error};
    impl->parent=Fd(::fcntl(trustedParentFd,F_DUPFD_CLOEXEC,3));
    Fd pinned(::fcntl(pinnedRootFd,F_DUPFD_CLOEXEC,3));
    if (!impl->parent || !pinned) return {nullptr,E::SourceUnverified};
    error=metadata(impl->parent.get(),impl->parentMeta,budget);
    if (error != E::None) return {nullptr,error};
    error=metadata(pinned.get(),impl->rootMeta,budget);
    if (error != E::None) return {nullptr,error};
    if (!validKind(impl->parentMeta,true) || !validKind(impl->rootMeta,true) ||
        impl->parentMeta.mount != impl->rootMeta.mount ||
        impl->parentMeta.stat.st_dev != impl->rootMeta.stat.st_dev)
        return {nullptr,E::SourceUnverified};
    error=qualifiedFilesystem(pinned.get(),impl->rootMeta.mount,budget);
    if (error != E::None) return {nullptr,error};
    error=currentAccess(impl->parent.get(),true,budget);
    if (error != E::None) return {nullptr,error};
    error=currentAccess(pinned.get(),true,budget);
    if (error != E::None) return {nullptr,error};
    auto [registered,opened]=openRelative(impl->parent.get(),registeredRootName,kReadDirectory,budget);
    if (opened != E::None) return {nullptr,opened};
    error=sameHeld(registered.get(),impl->rootMeta,true,budget);
    if (error != E::None) return {nullptr,error};
    impl->root=std::move(registered);
    impl->rootName=registeredRootName;
    error=impl->checkRegistration(false);
    if (error != E::None) return {nullptr,error};
    return {std::unique_ptr<RootedPhysicalReader>(new RootedPhysicalReader(std::move(impl))),E::None};
#else
    (void)trustedParentFd; (void)registeredRootName; (void)pinnedRootFd;
    return {nullptr,budget.expired()?E::DeadlineExceeded:E::SourceUnverified};
#endif
}

RootedBytesResult RootedPhysicalReader::readManifest(PhysicalReadBudget& budget)
{
#ifdef HUAYAN_QUALIFIED_ROOTED_LINUX
    if (!impl_) return {E::SourceUnverified,{}};
    auto& p=*impl_;
    E error=p.verifyBudget(budget);
    if (error != E::None) return {error,{}};
    if (p.manifest.fd) return {p.reject(E::SourceUnverified),{}};
    error=p.checkRegistration(false);
    if (error != E::None) return {p.reject(error),{}};
    error=p.capture(kManifestPath,false,p.manifest);
    if (error != E::None) return {p.reject(error),{}};
    auto bytes=static_cast<std::uint64_t>(p.manifest.initial.stat.st_size);
    if (!budget.reserveManifest(bytes)) return {p.reject(expiredOr(budget,E::ResourceLimit)),{}};
    auto result=readExact(p.manifest,bytes,budget);
    if (result.error != E::None) return {p.reject(result.error),{}};
    error=p.inspectPath(std::string(kManifestPath),p.manifest,false);
    if (error != E::None) return {p.reject(error),{}};
    error=p.checkRegistration(false);
    if (error != E::None) return {p.reject(error),{}};
    p.manifest.read=true;
    return result;
#else
    return {budget.expired()?E::DeadlineExceeded:E::SourceUnverified,{}};
#endif
}

RootedReadError RootedPhysicalReader::verifyTree(const ParsedPhysicalManifest& manifest,
                                                 PhysicalReadBudget& budget)
{
#ifdef HUAYAN_QUALIFIED_ROOTED_LINUX
    if (!impl_) return E::SourceUnverified;
    auto& p=*impl_;
    E error=p.verifyBudget(budget);
    if (error != E::None) return error;
    if (!p.manifest.read || p.verified) return p.reject(E::SourceUnverified);
    if (manifest.resources.empty() || manifest.resources.size() > 512) return p.reject(E::ResourceLimit);
    std::uint64_t bytes=0;
    for (const auto& r : manifest.resources) {
        if (budget.expired()) return p.reject(E::DeadlineExceeded);
        if (!isPhysicalResourcePath(r.path)) return p.reject(E::PathUnsafe);
        if (!supportedDefinition(r) || r.usageType != "definition") return p.reject(E::SourceUnverified);
        if (r.bytes > kDefinitionLimit || r.bytes > 64u*1024u*1024u-bytes)
            return p.reject(E::ResourceLimit);
        bytes+=r.bytes;
        if (!p.expected.emplace(r.path,r).second) return p.reject(E::PathUnsafe);
        for (std::size_t i=r.path.find('/');i != std::string::npos;i=r.path.find('/',i+1)) {
            p.directories.insert(r.path.substr(0,i));
            // Both these container sizes are bounded before any descriptor open.
            if (p.directories.size()+p.expected.size()+1 > 2048) return p.reject(E::ResourceLimit);
        }
    }
    for (const auto& directory:p.directories)
        if (directory == kManifestPath || p.expected.contains(directory)) return p.reject(E::PathUnsafe);
    if (!budget.reserveTree(p.directories.size()+p.expected.size()+1,p.expected.size(),bytes))
        return p.reject(expiredOr(budget,E::ResourceLimit));
    error=p.checkRegistration(false);
    if (error != E::None) return p.reject(error);
    error=p.enumerate(true);
    if (error != E::None) return p.reject(error);
    error=p.checkRegistration(false);
    if (error != E::None) return p.reject(error);
    p.verified=true;
    return E::None;
#else
    (void)manifest;
    return budget.expired()?E::DeadlineExceeded:E::SourceUnverified;
#endif
}

RootedBytesResult RootedPhysicalReader::readResource(const PhysicalResource& resource,
                                                     PhysicalReadBudget& budget)
{
#ifdef HUAYAN_QUALIFIED_ROOTED_LINUX
    if (!impl_) return {E::SourceUnverified,{}};
    auto& p=*impl_;
    E error=p.verifyBudget(budget);
    if (error != E::None) return {error,{}};
    if (!p.verified) return {p.reject(E::SourceUnverified),{}};
    auto expected=p.expected.find(resource.path);
    auto held=p.resourceHandles.find(resource.path);
    if (expected == p.expected.end() || held == p.resourceHandles.end() ||
        !sameResource(expected->second,resource) || held->second.read)
        return {p.reject(E::SourceUnverified),{}};
    error=p.checkRegistration(false);
    if (error != E::None) return {p.reject(error),{}};
    error=p.inspectAncestors(resource.path);
    if (error != E::None) return {p.reject(error),{}};
    error=p.inspectPath(resource.path,held->second,false);
    if (error != E::None) return {p.reject(error),{}};
    auto result=readExact(held->second,resource.bytes,budget);
    if (result.error != E::None) return {p.reject(result.error),{}};
    const auto verified=verifyPhysicalResourceBytes(resource,result.bytes);
    if (verified != PhysicalManifestError::None)
        return {p.reject(verified==PhysicalManifestError::ContentMismatch?E::ContentMismatch:E::IoFailure),{}};
    error=p.inspectPath(resource.path,held->second,false);
    if (error != E::None) return {p.reject(error),{}};
    error=p.inspectAncestors(resource.path);
    if (error != E::None) return {p.reject(error),{}};
    error=p.checkRegistration(false);
    if (error != E::None) return {p.reject(error),{}};
    held->second.read=true;
    return result;
#else
    (void)resource;
    return {budget.expired()?E::DeadlineExceeded:E::SourceUnverified,{}};
#endif
}

RootedReadError RootedPhysicalReader::recheck(PhysicalReadBudget& budget)
{
#ifdef HUAYAN_QUALIFIED_ROOTED_LINUX
    if (!impl_) return E::SourceUnverified;
    auto& p=*impl_;
    E error=p.verifyBudget(budget);
    if (error != E::None) return error;
    if (!p.verified || std::any_of(p.resourceHandles.begin(),p.resourceHandles.end(),
                                  [](const auto& pair){return !pair.second.read;}))
        return p.reject(E::SourceUnverified);
    error=p.checkRegistration(true);
    if (error != E::None) return p.reject(error);
    error=p.enumerate(false);
    if (error != E::None) return p.reject(error);
    error=p.checkRegistration(true);
    if (error != E::None) return p.reject(error);
    return E::None;
#else
    return budget.expired()?E::DeadlineExceeded:E::SourceUnverified;
#endif
}

} // namespace huayan::service::engineeringasset
