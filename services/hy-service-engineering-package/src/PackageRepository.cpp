#include <huayan/infrastructure/engineering/PackageRepository.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <system_error>

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#elif defined(__linux__)
#include <cerrno>
#include <fcntl.h>
#include <sys/syscall.h>
#include <unistd.h>
#endif

namespace huayan::infrastructure::engineering {

namespace {

std::filesystem::path pathFromUtf8(std::string_view value)
{
    if (value.empty()) return {};
    const auto* begin = reinterpret_cast<const char8_t*>(value.data());
    return std::filesystem::path(std::u8string(begin, begin + value.size()));
}

std::error_code renameDirectoryNoReplace(const std::filesystem::path& from,
                                         const std::filesystem::path& to)
{
#ifdef _WIN32
    if (::MoveFileExW(from.c_str(), to.c_str(), 0)) return {};
    return {static_cast<int>(::GetLastError()), std::system_category()};
#elif defined(__linux__) && defined(SYS_renameat2)
    constexpr unsigned int noReplace = 1;
    if (::syscall(SYS_renameat2, AT_FDCWD, from.c_str(), AT_FDCWD, to.c_str(), noReplace) == 0)
        return {};
    return {errno, std::generic_category()};
#else
    return std::make_error_code(std::errc::operation_not_supported);
#endif
}

std::filesystem::path resolveRelativeExportTarget(const std::filesystem::path& root,
                                                  const std::filesystem::path& relative)
{
    if (relative.empty() || relative.has_root_path() || relative.filename().empty()
        || relative.filename() == "." || relative.filename() == "..") {
        throw std::runtime_error("PACKAGE_EXPORT_FAILED: invalid relative path");
    }
    for (const auto& part : relative) {
        if (part == "..") throw std::runtime_error("PACKAGE_EXPORT_FAILED: path traversal");
    }
    std::error_code ec;
    const auto base = std::filesystem::canonical(root, ec);
    if (ec || !std::filesystem::is_directory(base)) {
        throw std::runtime_error("PACKAGE_EXPORT_FAILED: export root unavailable");
    }
    const auto parent = std::filesystem::canonical(base / relative.parent_path(), ec);
    if (ec || !std::filesystem::is_directory(parent)) {
        throw std::runtime_error("PACKAGE_EXPORT_FAILED: export parent unavailable");
    }
    for (auto p = parent;; p = p.parent_path()) {
        const bool equal = std::filesystem::equivalent(base, p, ec);
        if (ec) throw std::runtime_error("PACKAGE_EXPORT_FAILED: export parent identity unavailable");
        if (equal) return parent / relative.filename();
        if (p == p.parent_path() || p.empty()) break;
    }
    throw std::runtime_error("PACKAGE_EXPORT_FAILED: export parent outside root");
}

class OwnedStage final {
public:
    explicit OwnedStage(std::filesystem::path path)
        : m_path(std::move(path))
    {
        std::error_code ec;
        m_owned = std::filesystem::create_directory(m_path, ec);
        if (!m_owned || ec) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: staging path unavailable");
        }
    }
    ~OwnedStage() noexcept
    {
        if (m_owned) {
            std::error_code ignored;
            std::filesystem::remove_all(m_path, ignored);
        }
    }
    OwnedStage(const OwnedStage&) = delete;
    OwnedStage& operator=(const OwnedStage&) = delete;

    void release() noexcept { m_owned = false; }
    [[nodiscard]] const std::filesystem::path& path() const noexcept { return m_path; }

private:
    std::filesystem::path m_path;
    bool m_owned{false};
};

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(input)),
                        std::istreambuf_iterator<char>());
}

std::string quote(const std::string& value)
{
    return "\"" + PackageRepository::escapeJson(value) + "\"";
}

void skipWs(const std::string& s, size_t& pos)
{
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
        ++pos;
}

std::string parseString(const std::string& s, size_t& pos)
{
    if (pos >= s.size() || s[pos] != '"') return {};
    ++pos;
    std::string out;
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < s.size()) {
            char e = s[pos++];
            switch (e) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            default: out += e; break;
            }
        } else {
            out += c;
        }
    }
    return out;
}

std::int64_t parseInt(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    bool neg = false;
    if (pos < s.size() && s[pos] == '-') { neg = true; ++pos; }
    std::int64_t val = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
        val = val * 10 + (s[pos] - '0');
        ++pos;
    }
    return neg ? -val : val;
}

void skipValue(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size()) return;
    char c = s[pos];
    if (c == '"') {
        ++pos;
        while (pos < s.size()) {
            char c2 = s[pos++];
            if (c2 == '"') break;
            if (c2 == '\\' && pos < s.size()) ++pos;
        }
    } else if (c == '{' || c == '[') {
        int depth = 1;
        char close = (c == '{') ? '}' : ']';
        ++pos;
        while (pos < s.size() && depth > 0) {
            char c2 = s[pos++];
            if (c2 == close) --depth;
            else if (c2 == c) ++depth;
            else if (c2 == '"') {
                while (pos < s.size()) {
                    char c3 = s[pos++];
                    if (c3 == '"') break;
                    if (c3 == '\\' && pos < s.size()) ++pos;
                }
            }
        }
    } else {
        while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']'
               && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
            ++pos;
    }
}

std::string findString(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {};
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) {
            if (pos < json.size() && json[pos] == '"')
                return parseString(json, pos);
            return {};
        }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return {};
}

std::int64_t findInt(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return 0;
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) return parseInt(json, pos);
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return 0;
}

std::string findRawJson(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {};
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) {
            size_t start = pos;
            skipValue(json, pos);
            return json.substr(start, pos - start);
        }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return {};
}

std::vector<std::string> parseObjectArray(const std::string& json)
{
    std::vector<std::string> items;
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items;
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] == '{') {
            size_t start = pos;
            int depth = 1; ++pos;
            while (pos < json.size() && depth > 0) {
                char c = json[pos++];
                if (c == '{') ++depth;
                else if (c == '}') --depth;
                else if (c == '"') {
                    while (pos < json.size()) {
                        char c2 = json[pos++];
                        if (c2 == '"') break;
                        if (c2 == '\\' && pos < json.size()) ++pos;
                    }
                }
            }
            items.push_back(json.substr(start, pos - start));
        } else { ++pos; }
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return items;
}

std::vector<std::string> parseStringArray(const std::string& json)
{
    std::vector<std::string> items;
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items;
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] == '"') items.push_back(parseString(json, pos));
        else ++pos;
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return items;
}

// ── 序列化: PackageAssetVersionRef ──────────────────────

std::string serializeAssetRef(const huayan::domain::engineering::PackageAssetVersionRef& ref)
{
    std::ostringstream oss;
    oss << "{\"assetId\":" << quote(ref.assetId)
        << ",\"assetVersion\":" << quote(ref.assetVersion)
        << ",\"assetType\":" << quote(ref.assetType)
        << ",\"status\":" << quote(ref.status) << "}";
    return oss.str();
}

huayan::domain::engineering::PackageAssetVersionRef deserializeAssetRef(const std::string& json)
{
    huayan::domain::engineering::PackageAssetVersionRef ref;
    ref.assetId = findString(json, "assetId");
    ref.assetVersion = findString(json, "assetVersion");
    ref.assetType = findString(json, "assetType");
    ref.status = findString(json, "status");
    return ref;
}

std::string serializeAssetRefs(const std::vector<huayan::domain::engineering::PackageAssetVersionRef>& refs)
{
    std::ostringstream oss;
    oss << '[';
    for (size_t i = 0; i < refs.size(); ++i) {
        if (i) oss << ',';
        oss << serializeAssetRef(refs[i]);
    }
    oss << ']';
    return oss.str();
}

std::vector<huayan::domain::engineering::PackageAssetVersionRef> deserializeAssetRefs(const std::string& json)
{
    std::vector<huayan::domain::engineering::PackageAssetVersionRef> refs;
    for (const auto& obj : parseObjectArray(json))
        refs.push_back(deserializeAssetRef(obj));
    return refs;
}

// ── 序列化: ResourceManifestEntry ───────────────────────

std::string serializeResource(const huayan::domain::engineering::ResourceManifestEntry& r)
{
    std::ostringstream oss;
    oss << "{\"resourceId\":" << quote(r.resourceId)
        << ",\"resourceVersion\":" << quote(r.resourceVersion)
        << ",\"usageType\":" << quote(r.usageType)
        << ",\"filePath\":" << quote(r.filePath)
        << ",\"fileSize\":" << r.fileSize
        << ",\"contentHash\":" << quote(r.contentHash) << "}";
    return oss.str();
}

huayan::domain::engineering::ResourceManifestEntry deserializeResource(const std::string& json)
{
    huayan::domain::engineering::ResourceManifestEntry r;
    r.resourceId = findString(json, "resourceId");
    r.resourceVersion = findString(json, "resourceVersion");
    r.usageType = findString(json, "usageType");
    r.filePath = findString(json, "filePath");
    r.fileSize = findInt(json, "fileSize");
    r.contentHash = findString(json, "contentHash");
    return r;
}

std::string serializeResources(const std::vector<huayan::domain::engineering::ResourceManifestEntry>& resources)
{
    std::ostringstream oss;
    oss << '[';
    for (size_t i = 0; i < resources.size(); ++i) {
        if (i) oss << ',';
        oss << serializeResource(resources[i]);
    }
    oss << ']';
    return oss.str();
}

std::vector<huayan::domain::engineering::ResourceManifestEntry> deserializeResources(const std::string& json)
{
    std::vector<huayan::domain::engineering::ResourceManifestEntry> resources;
    for (const auto& obj : parseObjectArray(json))
        resources.push_back(deserializeResource(obj));
    return resources;
}

}  // anonymous namespace

// ═══════════════════════════════════════════════════════════════════

std::string PackageRepository::escapeJson(const std::string& value)
{
    std::string out;
    out.reserve(value.size() + 4);
    for (char c : value) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default: out += c; break;
        }
    }
    return out;
}

std::string PackageRepository::unescapeJson(const std::string& value)
{
    std::string out;
    out.reserve(value.size());
    bool esc = false;
    for (char c : value) {
        if (esc) {
            switch (c) {
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            default: out += c; break;
            }
            esc = false;
        } else if (c == '\\') {
            esc = true;
        } else {
            out += c;
        }
    }
    return out;
}

// ═══════════════════════════════════════════════════════════════════

PackageRepository::PackageRepository(std::filesystem::path storageRoot,
                                       std::filesystem::path exportRoot)
    : m_storageRoot(std::move(storageRoot))
    , m_exportRoot(std::move(exportRoot))
{
    std::filesystem::create_directories(m_storageRoot);
    std::filesystem::create_directories(m_exportRoot);
    loadFromDisk();
}

void PackageRepository::loadFromDisk()
{
    m_packages.clear();
    m_buildRecords.clear();

    if (!std::filesystem::exists(m_storageRoot)) return;

    for (const auto& entry : std::filesystem::directory_iterator(m_storageRoot)) {
        if (!entry.is_directory()) continue;

        const auto pkgPath = entry.path() / "package.json";
        if (!std::filesystem::exists(pkgPath)) continue;

        auto content = readFile(pkgPath);
        if (content.empty()) continue;
        auto pkg = deserializePackage(content);
        if (!pkg.packageId.empty()) {
            // 加载附属文件
            const auto maniPath = entry.path() / "manifest.json";
            if (std::filesystem::exists(maniPath)) {
                pkg.manifestJson = readFile(maniPath);
            }
            const auto bundlePath = entry.path() / "model-bundle.json";
            if (std::filesystem::exists(bundlePath)) {
                pkg.modelBundleJson = readFile(bundlePath);
            }
            const auto resPath = entry.path() / "resource-manifest.json";
            if (std::filesystem::exists(resPath)) {
                pkg.resources = deserializeResources(readFile(resPath));
            }

            m_packages[pkg.packageId] = std::move(pkg);
        }

        const auto recPath = entry.path() / "build-record.json";
        if (std::filesystem::exists(recPath)) {
            auto recContent = readFile(recPath);
            if (!recContent.empty()) {
                auto rec = deserializeBuildRecord(recContent);
                if (!rec.buildId.empty()) {
                    m_buildRecords[rec.buildId] = std::move(rec);
                }
            }
        }
    }
}

void PackageRepository::atomicWrite(const std::filesystem::path& path,
                                     const std::string& content) const
{
    std::filesystem::create_directories(path.parent_path());
    const auto tmp = path.string() + ".tmp";
    {
        std::ofstream ofs(tmp, std::ios::trunc);
        if (!ofs.is_open())
            throw std::runtime_error("PACKAGE_STORAGE_ERROR: write failed");
        ofs << content;
    }
    std::filesystem::rename(tmp, path);
}

std::filesystem::path PackageRepository::packageDir(std::string_view packageId) const
{
    return m_storageRoot / std::string(packageId);
}

std::filesystem::path PackageRepository::packageJsonPath(std::string_view packageId) const
{
    return packageDir(packageId) / "package.json";
}

std::filesystem::path PackageRepository::manifestJsonPath(std::string_view packageId) const
{
    return packageDir(packageId) / "manifest.json";
}

std::filesystem::path PackageRepository::modelBundlePath(std::string_view packageId) const
{
    return packageDir(packageId) / "model-bundle.json";
}

std::filesystem::path PackageRepository::resourceManifestPath(std::string_view packageId) const
{
    return packageDir(packageId) / "resource-manifest.json";
}

std::filesystem::path PackageRepository::buildRecordPath(std::string_view packageId) const
{
    return packageDir(packageId) / "build-record.json";
}

std::filesystem::path PackageRepository::buildRecordIndexPath() const
{
    return m_storageRoot / "build-records-index.json";
}

void PackageRepository::flushPackage(const domain::engineering::RuntimePackage& pkg) const
{
    atomicWrite(packageJsonPath(pkg.packageId), serializePackage(pkg));
    atomicWrite(manifestJsonPath(pkg.packageId), pkg.manifestJson);
    atomicWrite(modelBundlePath(pkg.packageId), pkg.modelBundleJson);
    atomicWrite(resourceManifestPath(pkg.packageId),
                serializeResources(pkg.resources));
}

void PackageRepository::flushBuildRecord(
    const domain::engineering::PackageBuildRecord& record) const
{
    atomicWrite(buildRecordPath(record.packageId), serializeBuildRecord(record));
}

// ── 序列化 ──────────────────────────────────────────────

std::string PackageRepository::serializePackage(
    const domain::engineering::RuntimePackage& pkg)
{
    std::ostringstream oss;
    oss << "{"
        << "\"packageId\":" << quote(pkg.packageId) << ","
        << "\"packageVersion\":" << quote(pkg.packageVersion) << ","
        << "\"status\":" << quote(pkg.status) << ","
        << "\"projectId\":" << quote(pkg.projectId) << ","
        << "\"projectRevision\":" << pkg.projectRevision << ","
        << "\"snapshotId\":" << quote(pkg.snapshotId) << ","
        << "\"idempotencyKey\":" << quote(pkg.idempotencyKey) << ","
        << "\"contentHash\":" << quote(pkg.contentHash) << ","
        << "\"assetRefs\":" << serializeAssetRefs(pkg.assetRefs) << ","
        << "\"createdBy\":" << quote(pkg.createdBy) << ","
        << "\"createdAt\":" << pkg.createdAt << ","
        << "\"updatedAt\":" << pkg.updatedAt
        << "}";
    return oss.str();
}

domain::engineering::RuntimePackage PackageRepository::deserializePackage(
    const std::string& json)
{
    domain::engineering::RuntimePackage pkg;
    pkg.packageId = findString(json, "packageId");
    pkg.packageVersion = findString(json, "packageVersion");
    pkg.status = findString(json, "status");
    pkg.projectId = findString(json, "projectId");
    pkg.projectRevision = findInt(json, "projectRevision");
    pkg.snapshotId = findString(json, "snapshotId");
    pkg.idempotencyKey = findString(json, "idempotencyKey");
    pkg.contentHash = findString(json, "contentHash");
    pkg.assetRefs = deserializeAssetRefs(findRawJson(json, "assetRefs"));
    pkg.createdBy = findString(json, "createdBy");
    pkg.createdAt = findInt(json, "createdAt");
    pkg.updatedAt = findInt(json, "updatedAt");

    // 加载附属文件（如果存在）
    return pkg;
}

std::string PackageRepository::serializeBuildRecord(
    const domain::engineering::PackageBuildRecord& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"buildId\":" << quote(r.buildId) << ","
        << "\"packageId\":" << quote(r.packageId) << ","
        << "\"status\":" << quote(r.status) << ","
        << "\"errorCode\":" << quote(r.errorCode) << ","
        << "\"errorMessage\":" << quote(r.errorMessage) << ","
        << "\"idempotencyKey\":" << quote(r.idempotencyKey) << ","
        << "\"startedAt\":" << r.startedAt << ","
        << "\"finishedAt\":" << r.finishedAt
        << "}";
    return oss.str();
}

domain::engineering::PackageBuildRecord PackageRepository::deserializeBuildRecord(
    const std::string& json)
{
    domain::engineering::PackageBuildRecord r;
    r.buildId = findString(json, "buildId");
    r.packageId = findString(json, "packageId");
    r.status = findString(json, "status");
    r.errorCode = findString(json, "errorCode");
    r.errorMessage = findString(json, "errorMessage");
    r.idempotencyKey = findString(json, "idempotencyKey");
    r.startedAt = findInt(json, "startedAt");
    r.finishedAt = findInt(json, "finishedAt");
    return r;
}

// ── 接口实现 ────────────────────────────────────────────

domain::engineering::RuntimePackage PackageRepository::createPackage(
    const domain::engineering::RuntimePackage& pkg)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (pkg.packageId.empty())
        throw std::runtime_error("PACKAGE_PARAM_ERROR: packageId empty");
    if (m_packages.contains(pkg.packageId))
        throw std::runtime_error("PACKAGE_VERSION_CONFLICT: package exists");
    m_packages[pkg.packageId] = pkg;
    flushPackage(pkg);
    return pkg;
}

domain::engineering::RuntimePackage PackageRepository::savePackage(
    const domain::engineering::RuntimePackage& pkg,
    std::string_view baseVersion)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_packages.find(pkg.packageId);
    if (it == m_packages.end())
        throw std::runtime_error("PACKAGE_PARAM_ERROR: package not found");
    if (it->second.packageVersion != baseVersion)
        throw std::runtime_error("PACKAGE_VERSION_CONFLICT: version mismatch");
    m_packages[pkg.packageId] = pkg;
    flushPackage(pkg);
    return pkg;
}

std::optional<domain::engineering::RuntimePackage> PackageRepository::getPackage(
    std::string_view packageId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_packages.find(std::string(packageId));
    if (it == m_packages.end()) return std::nullopt;
    return it->second;
}

std::optional<domain::engineering::RuntimePackage> PackageRepository::findByIdempotencyKey(
    std::string_view idempotencyKey) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [_, pkg] : m_packages) {
        if (pkg.idempotencyKey == idempotencyKey)
            return pkg;
    }
    return std::nullopt;
}

std::vector<domain::engineering::RuntimePackage> PackageRepository::listPackages() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::RuntimePackage> pkgs;
    pkgs.reserve(m_packages.size());
    for (const auto& [_, pkg] : m_packages)
        pkgs.push_back(pkg);
    std::sort(pkgs.begin(), pkgs.end(),
        [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return pkgs;
}

void PackageRepository::saveBuildRecord(
    const domain::engineering::PackageBuildRecord& record)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_buildRecords[record.buildId] = record;
    flushBuildRecord(record);
}

std::optional<domain::engineering::PackageBuildRecord> PackageRepository::getBuildRecord(
    std::string_view buildId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_buildRecords.find(std::string(buildId));
    if (it == m_buildRecords.end()) return std::nullopt;
    return it->second;
}

bool PackageRepository::exportPackageTo(
    const domain::engineering::RuntimePackage& pkg,
    const std::filesystem::path& relativePath)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    try {
        // 基于 m_exportRoot 构建目标路径
        auto target = (m_exportRoot / relativePath).lexically_normal();

        // 确保目标仍在 m_exportRoot 内
        auto rootNormal = m_exportRoot.lexically_normal();
        auto targetStr = target.string();
        auto rootStr = rootNormal.string();
        if (targetStr.find(rootStr) != 0) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: path outside export root");
        }

        std::filesystem::create_directories(target);
        atomicWrite(target / "package.json", serializePackage(pkg));
        atomicWrite(target / "manifest.json", pkg.manifestJson);
        atomicWrite(target / "model-bundle.json", pkg.modelBundleJson);
        atomicWrite(target / "resource-manifest.json",
                    serializeResources(pkg.resources));
        return true;
    } catch (const std::runtime_error&) {
        throw;
    } catch (...) {
        return false;
    }
}

bool PackageRepository::exportFormalDirectoryTo(
    const domain::engineering::RuntimePackage& pkg,
    const std::filesystem::path& relativePath,
    const std::function<bool(const std::filesystem::path&)>& validateCopy)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    try {
        if (pkg.formalPackageDir.empty()) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: formal package directory is empty");
        }
        const auto source = pathFromUtf8(pkg.formalPackageDir);
        std::error_code ec;
        const auto sourceStatus = std::filesystem::symlink_status(source, ec);
        if (ec || !std::filesystem::is_directory(sourceStatus)) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: invalid formal source");
        }
        const auto canonicalSource = std::filesystem::canonical(source, ec);
        if (ec) throw std::runtime_error("PACKAGE_EXPORT_FAILED: source resolution failed");

        const auto target = resolveRelativeExportTarget(m_exportRoot, relativePath);
        const auto existing = std::filesystem::symlink_status(target, ec);
        if (ec && ec != std::errc::no_such_file_or_directory) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: target status unavailable");
        }
        if (existing.type() != std::filesystem::file_type::not_found) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: export path exists");
        }

        auto stagePath = target;
        stagePath += ".staging";
        OwnedStage stage(stagePath);
        std::filesystem::copy(canonicalSource, stage.path(),
                              std::filesystem::copy_options::recursive
                                  | std::filesystem::copy_options::copy_symlinks,
                              ec);
        if (ec) throw std::runtime_error("PACKAGE_EXPORT_FAILED: cannot copy formal package");

        for (std::filesystem::recursive_directory_iterator it(stage.path(), ec), end;
             !ec && it != end; it.increment(ec)) {
            const auto status = it->symlink_status(ec);
            if (ec || (!std::filesystem::is_regular_file(status)
                       && !std::filesystem::is_directory(status))) {
                throw std::runtime_error("PACKAGE_EXPORT_FAILED: non-regular staged entry");
            }
        }
        if (ec) throw std::runtime_error("PACKAGE_EXPORT_FAILED: cannot enumerate staged package");
        if (!validateCopy(stage.path())) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: staged formal package rejected");
        }

        ec = renameDirectoryNoReplace(stage.path(), target);
        if (ec) {
            throw std::runtime_error("PACKAGE_EXPORT_FAILED: cannot publish without replacement: "
                                     + ec.message());
        }
        stage.release();
        return true;
    } catch (const std::runtime_error&) {
        throw;
    } catch (...) {
        return false;
    }
}

}  // namespace huayan::infrastructure::engineering
