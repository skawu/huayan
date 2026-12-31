#include <huayan/infrastructure/engineering/AssetRepository.h>
#include <huayan/domain/engineering/IndustrialObjectModel.h>
#include <set>
#include <map>
#include <tuple>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace huayan::infrastructure::engineering {

namespace {

// ── 顶层 JSON 解析工具（只处理当前层级，跳过嵌套结构）────

/// 跳过空白字符
static void skipWs(const std::string& s, size_t& pos)
{
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
        ++pos;
}

/// 解析 JSON 字符串（处理转义），假设 pos 指向开头的 "
static std::string parseString(const std::string& s, size_t& pos)
{
    if (pos >= s.size() || s[pos] != '"') return {};
    ++pos; // skip "
    std::string out;
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < s.size()) {
            char e = s[pos++];
            switch (e) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case '/': out += '/'; break;
            case 'b': out += '\b'; break;
            case 'f': out += '\f'; break;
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

/// 跳过完整 JSON 值（字符串/数字/对象/数组/布尔/null）
static void skipValue(const std::string& s, size_t& pos)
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
        // number, true, false, null
        while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']'
               && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
            ++pos;
    }
}

/// 在顶层 JSON 对象中查找指定 key 并返回其字符串值
std::string findStringField(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {};
    ++pos; // skip {
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) {
            if (pos < json.size() && json[pos] == '"') {
                return parseString(json, pos);
            }
            return {};
        }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return {};
}

/// 在顶层 JSON 对象中查找指定 key 并返回其整数值
std::int64_t findIntField(const std::string& json, const std::string& key)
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
        if (k == key) {
            bool neg = false;
            if (pos < json.size() && json[pos] == '-') { neg = true; ++pos; }
            std::int64_t val = 0;
            while (pos < json.size() && json[pos] >= '0' && json[pos] <= '9') {
                val = val * 10 + (json[pos] - '0');
                ++pos;
            }
            return neg ? -val : val;
        }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return 0;
}

/// 在顶层 JSON 对象中查找指定 key 并返回其对象子串（含 {}）
std::string findObjectField(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return "{}";
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) {
            if (pos < json.size() && json[pos] == '{') {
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
                return json.substr(start, pos - start);
            }
            return "{}";
        }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return "{}";
}

/// 在顶层 JSON 对象中查找指定 key 并返回其数组子串（含 []）
std::string findArrayField(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return "[]";
    ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) {
            if (pos < json.size() && json[pos] == '[') {
                size_t start = pos;
                int depth = 1; ++pos;
                while (pos < json.size() && depth > 0) {
                    char c = json[pos++];
                    if (c == '[') ++depth;
                    else if (c == ']') --depth;
                    else if (c == '"') {
                        while (pos < json.size()) {
                            char c2 = json[pos++];
                            if (c2 == '"') break;
                            if (c2 == '\\' && pos < json.size()) ++pos;
                        }
                    }
                }
                return json.substr(start, pos - start);
            }
            return "[]";
        }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return "[]";
}

/// 读取文件内容
std::string readFile(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input.is_open()) {
        return {};
    }
    return std::string((std::istreambuf_iterator<char>(input)), std::istreambuf_iterator<char>());
}

std::string quote(const std::string& value)
{
    return "\"" + AssetRepository::escapeJson(value) + "\"";
}

/// 分割 JSON 字符串数组（不含 regex），依赖顶层 parseString
std::vector<std::string> splitStringArray(const std::string& arrayJson)
{
    std::vector<std::string> values;
    size_t pos = 0;
    skipWs(arrayJson, pos);
    if (pos >= arrayJson.size() || arrayJson[pos] != '[') return values;
    ++pos; // skip [
    while (pos < arrayJson.size()) {
        skipWs(arrayJson, pos);
        if (pos >= arrayJson.size() || arrayJson[pos] == ']') break;
        if (arrayJson[pos] == '"') {
            values.push_back(parseString(arrayJson, pos));
        } else {
            ++pos;
        }
        skipWs(arrayJson, pos);
        if (pos < arrayJson.size() && arrayJson[pos] == ',') ++pos;
    }
    return values;
}

std::vector<std::string> splitObjectArray(const std::string& arrayJson)
{
    std::vector<std::string> objects;
    bool inString = false;
    bool escaped = false;
    int depth = 0;
    std::size_t start = std::string::npos;
    for (std::size_t i = 0; i < arrayJson.size(); ++i) {
        const char c = arrayJson[i];
        if (inString) {
            if (escaped) {
                escaped = false;
            } else if (c == '\\') {
                escaped = true;
            } else if (c == '"') {
                inString = false;
            }
            continue;
        }
        if (c == '"') {
            inString = true;
        } else if (c == '{') {
            if (depth == 0) {
                start = i;
            }
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0 && start != std::string::npos) {
                objects.push_back(arrayJson.substr(start, i - start + 1));
                start = std::string::npos;
            }
        }
    }
    return objects;
}

std::string serializeStringArray(const std::vector<std::string>& values)
{
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < values.size(); ++i) {
        if (i) {
            out << ',';
        }
        out << quote(values[i]);
    }
    out << ']';
    return out.str();
}

std::string serializeResources(const std::vector<domain::engineering::AssetResourceRef>& refs)
{
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < refs.size(); ++i) {
        if (i) {
            out << ',';
        }
        out << "{\"resourceId\":" << quote(refs[i].resourceId)
            << ",\"resourceVersion\":" << quote(refs[i].resourceVersion)
            << ",\"usageType\":" << quote(refs[i].usageType) << '}';
    }
    out << ']';
    return out.str();
}

std::vector<domain::engineering::AssetResourceRef> parseResources(const std::string& json)
{
    std::vector<domain::engineering::AssetResourceRef> refs;
    for (const auto& item : splitObjectArray(json)) {
        refs.push_back({findStringField(item, "resourceId"),
                        findStringField(item, "resourceVersion"),
                        findStringField(item, "usageType")});
    }
    return refs;
}

std::string serializeDependencies(const std::vector<domain::engineering::AssetDependency>& deps)
{
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < deps.size(); ++i) {
        if (i) {
            out << ',';
        }
        out << "{\"dependencyType\":" << quote(deps[i].dependencyType)
            << ",\"targetId\":" << quote(deps[i].targetId)
            << ",\"targetVersion\":" << quote(deps[i].targetVersion)
            << ",\"required\":" << (deps[i].required ? "true" : "false") << '}';
    }
    out << ']';
    return out.str();
}

std::vector<domain::engineering::AssetDependency> parseDependencies(const std::string& json)
{
    std::vector<domain::engineering::AssetDependency> deps;
    for (const auto& item : splitObjectArray(json)) {
        domain::engineering::AssetDependency dep;
        dep.dependencyType = findStringField(item, "dependencyType");
        dep.targetId = findStringField(item, "targetId");
        dep.targetVersion = findStringField(item, "targetVersion");
        dep.required = item.find("\"required\":false") == std::string::npos;
        deps.push_back(std::move(dep));
    }
    return deps;
}

std::string serializeManifestItems(const std::vector<domain::engineering::AssetManifestItem>& items)
{
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < items.size(); ++i) {
        if (i) {
            out << ',';
        }
        out << "{\"assetId\":" << quote(items[i].assetId)
            << ",\"assetVersion\":" << quote(items[i].assetVersion)
            << ",\"assetType\":" << quote(items[i].assetType) << '}';
    }
    out << ']';
    return out.str();
}

std::vector<domain::engineering::AssetManifestItem> parseManifestItems(const std::string& json)
{
    std::vector<domain::engineering::AssetManifestItem> items;
    for (const auto& item : splitObjectArray(json)) {
        items.push_back({findStringField(item, "assetId"),
                         findStringField(item, "assetVersion"),
                         findStringField(item, "assetType")});
    }
    return items;
}

std::string serializeEntryPoints(const std::vector<domain::engineering::AssetPackageEntryPoint>& entries)
{
    std::ostringstream out;
    out << '[';
    for (std::size_t i = 0; i < entries.size(); ++i) {
        if (i) {
            out << ',';
        }
        out << "{\"entryPointId\":" << quote(entries[i].entryPointId)
            << ",\"entryPointName\":" << quote(entries[i].entryPointName)
            << ",\"entryPointType\":" << quote(entries[i].entryPointType) << '}';
    }
    out << ']';
    return out.str();
}

std::vector<domain::engineering::AssetPackageEntryPoint> parseEntryPoints(const std::string& json)
{
    std::vector<domain::engineering::AssetPackageEntryPoint> entries;
    for (const auto& item : splitObjectArray(json)) {
        entries.push_back({findStringField(item, "entryPointId"),
                           findStringField(item, "entryPointName"),
                           findStringField(item, "entryPointType")});
    }
    return entries;
}

std::string serializeCompatibility(const domain::engineering::AssetCompatibility& compatibility)
{
    std::ostringstream out;
    out << "{\"schemaVersion\":" << quote(compatibility.schemaVersion)
        << ",\"minRuntimeVersion\":" << quote(compatibility.minRuntimeVersion)
        << ",\"maxRuntimeVersion\":" << quote(compatibility.maxRuntimeVersion) << '}';
    return out.str();
}

domain::engineering::AssetCompatibility parseCompatibility(const std::string& json)
{
    return {findStringField(json, "schemaVersion"),
            findStringField(json, "minRuntimeVersion"),
            findStringField(json, "maxRuntimeVersion")};
}

std::string serializeMetadata(const domain::engineering::AssetMetadata& metadata)
{
    std::ostringstream out;
    out << "{\"createdBy\":" << quote(metadata.createdBy)
        << ",\"updatedBy\":" << quote(metadata.updatedBy)
        << ",\"createdAt\":" << metadata.createdAt
        << ",\"updatedAt\":" << metadata.updatedAt
        << ",\"tags\":" << serializeStringArray(metadata.tags)
        << ",\"industry\":" << quote(metadata.industry)
        << ",\"scenario\":" << quote(metadata.scenario) << '}';
    return out.str();
}

domain::engineering::AssetMetadata parseMetadata(const std::string& json)
{
    domain::engineering::AssetMetadata metadata;
    metadata.createdBy = findStringField(json, "createdBy");
    metadata.updatedBy = findStringField(json, "updatedBy");
    metadata.createdAt = findIntField(json, "createdAt");
    metadata.updatedAt = findIntField(json, "updatedAt");
    metadata.tags = splitStringArray(findArrayField(json, "tags"));
    metadata.industry = findStringField(json, "industry");
    metadata.scenario = findStringField(json, "scenario");
    return metadata;
}

}  // namespace

std::string AssetRepository::escapeJson(const std::string& value)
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

std::string AssetRepository::unescapeJson(const std::string& value)
{
    std::string out;
    out.reserve(value.size());
    bool escaped = false;
    for (char c : value) {
        if (escaped) {
            switch (c) {
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            default: out += c; break;
            }
            escaped = false;
        } else if (c == '\\') {
            escaped = true;
        } else {
            out += c;
        }
    }
    return out;
}

AssetRepository::AssetRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot / "assets");
    std::filesystem::create_directories(m_storageRoot / "packages");
    loadFromDisk();
}

std::filesystem::path AssetRepository::assetDir(std::string_view assetId) const
{
    return m_storageRoot / "assets" / std::string(assetId);
}

std::filesystem::path AssetRepository::assetJsonPath(std::string_view assetId) const
{
    return assetDir(assetId) / "asset.json";
}

std::filesystem::path AssetRepository::assetVersionPath(std::string_view assetId, std::string_view version) const
{
    return assetDir(assetId) / "versions" / (std::string(version) + ".json");
}

std::filesystem::path AssetRepository::packageDir(std::string_view packageId) const
{
    return m_storageRoot / "packages" / std::string(packageId);
}

std::filesystem::path AssetRepository::packageJsonPath(std::string_view packageId) const
{
    return packageDir(packageId) / "package.json";
}

std::filesystem::path AssetRepository::packageManifestPath(std::string_view packageId) const
{
    return packageDir(packageId) / "manifest.json";
}

void AssetRepository::atomicWrite(const std::filesystem::path& path, const std::string& content) const
{
    std::filesystem::create_directories(path.parent_path());
    const auto temp = path.string() + ".tmp";
    {
        std::ofstream output(temp, std::ios::trunc);
        if (!output.is_open()) {
            throw std::runtime_error("ASSET_STORAGE_ERROR: open failed");
        }
        output << content;
    }
    std::error_code ec;
    std::filesystem::rename(temp, path, ec);
    if (ec) {
        std::filesystem::remove(path, ec);
        std::filesystem::rename(temp, path, ec);
        if (ec) {
            throw std::runtime_error("ASSET_STORAGE_ERROR: rename failed");
        }
    }
}

void AssetRepository::loadFromDisk()
{
    m_assets.clear();
    m_packages.clear();
    const auto assetsRoot = m_storageRoot / "assets";
    if (std::filesystem::exists(assetsRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(assetsRoot)) {
            if (!entry.is_directory()) {
                continue;
            }
            const auto json = readFile(entry.path() / "asset.json");
            if (!json.empty()) {
                auto asset = deserializeAsset(json);
                if (!asset.assetId.empty()) {
                    m_assets[asset.assetId] = std::move(asset);
                }
            }
        }
    }
    const auto packagesRoot = m_storageRoot / "packages";
    if (std::filesystem::exists(packagesRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(packagesRoot)) {
            if (!entry.is_directory()) {
                continue;
            }
            const auto json = readFile(entry.path() / "package.json");
            if (!json.empty()) {
                auto package = deserializeAssetPackage(json);
                if (!package.packageId.empty()) {
                    m_packages[package.packageId] = std::move(package);
                }
            }
        }
    }
}

domain::engineering::EngineeringAsset AssetRepository::createAsset(
    const domain::engineering::EngineeringAsset& asset)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (asset.assetId.empty()) {
        throw std::runtime_error("ASSET_PARAM_ERROR: assetId is empty");
    }
    if (m_assets.contains(asset.assetId)) {
        throw std::runtime_error("ASSET_VERSION_CONFLICT: asset already exists");
    }
    m_assets[asset.assetId] = asset;
    flushAsset(asset);
    flushAssetVersion(asset);
    return asset;
}

domain::engineering::EngineeringAsset AssetRepository::saveAsset(
    const domain::engineering::EngineeringAsset& asset,
    std::string_view baseVersion)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_assets.find(asset.assetId);
    if (it == m_assets.end()) {
        throw std::runtime_error("ASSET_NOT_FOUND: asset not found");
    }
    if (it->second.assetVersion != baseVersion) {
        throw std::runtime_error("ASSET_VERSION_CONFLICT: asset version conflict");
    }
    m_assets[asset.assetId] = asset;
    flushAsset(asset);
    flushAssetVersion(asset);
    return asset;
}

std::optional<domain::engineering::EngineeringAsset> AssetRepository::getAsset(
    std::string_view assetId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_assets.find(std::string(assetId));
    if (it == m_assets.end()) {
        return std::nullopt;
    }
    return it->second;
}

AssetRepository::VersionImpact AssetRepository::inspectAssetVersions(std::string_view assetId,
    std::string_view oldVersion, std::string_view proposedVersion) const
{
    using namespace domain::engineering;
    VersionImpact result;
    const auto safeId = [](std::string_view id) {
        return !id.empty() && id != "." && id != ".." && std::all_of(id.begin(),id.end(),[](char c) {
            return (c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9') || c=='-' || c=='_' || c=='.';
        });
    };
    const auto validVersion = [](std::string_view v) { return isExactObjectVersion(std::string(v)); };
    if (!safeId(assetId) || !validVersion(oldVersion) || !validVersion(proposedVersion)) {
        result.status="INVALID_REQUEST"; return result;
    }
    // The record comparison endpoint does not authorize upgrades. Reject
    // reverse numeric version order (and noncanonical aliases of equal value)
    // rather than describe a downgrade as a proposed newer record.
    const auto numericVersion=[](std::string_view version) {
        std::vector<std::string_view> parts;
        while(!version.empty()) {
            const auto dot=version.find('.'); auto part=version.substr(0,dot);
            while(part.size()>1&&part.front()=='0')part.remove_prefix(1);
            parts.push_back(part);
            if(dot==std::string_view::npos)break;
            version.remove_prefix(dot+1);
        }
        return parts;
    };
    if(oldVersion!=proposedVersion) {
        const auto a=numericVersion(oldVersion),b=numericVersion(proposedVersion);int order=0;
        for(std::size_t i=0;i<a.size()&&!order;++i)
            order=a[i].size()==b[i].size()?a[i].compare(b[i]):a[i].size()<b[i].size()?-1:1;
        if(order>=0){result.status="INVALID_REQUEST";return result;}
    }
    std::lock_guard<std::mutex> lock(m_mutex);
    bool identityConflict=false;
    const auto readExact = [&](std::string_view id, std::string_view version) -> std::optional<EngineeringAsset> {
        if (!safeId(id) || !validVersion(version)) { identityConflict=true; return std::nullopt; }
        if (!m_assets.contains(std::string(id))) return std::nullopt;
        const auto path=assetVersionPath(id,version);
        // Do not follow substituted intermediate paths or a version-record link.
        std::error_code ec;
        for (const auto &p : {m_storageRoot / "assets",assetDir(id),path.parent_path(),path}) {
            const auto state=std::filesystem::symlink_status(p,ec);
            if (ec || !std::filesystem::exists(state)) return std::nullopt;
            if (std::filesystem::is_symlink(state)) { identityConflict=true; return std::nullopt; }
        }
        if (!std::filesystem::is_regular_file(std::filesystem::symlink_status(path,ec)) || ec) return std::nullopt;
        const auto bytes=std::filesystem::file_size(path,ec);
        if (ec || bytes>16*1024*1024) return std::nullopt;
        const auto raw=readFile(path);
        if (raw.empty()) return std::nullopt;
        auto record=deserializeAsset(raw);
        if (serializeAsset(record)!=raw || record.assetId!=id || record.assetVersion!=version || record.assetType.empty() ||
            (record.status!="draft" && record.status!="released" && record.status!="deprecated")) {
            identityConflict=true; return std::nullopt;
        }
        return record;
    };
    result.oldRecord=readExact(assetId,oldVersion);
    result.proposedRecord=readExact(assetId,proposedVersion);
    if (identityConflict) { result.status="IDENTITY_CONFLICT"; return result; }
    if (!result.oldRecord || !result.proposedRecord) { result.status="MISSING_DEPENDENCY"; return result; }
    const auto &a=*result.oldRecord, &b=*result.proposedRecord;
    if (a.assetType!=b.assetType) { result.status="IDENTITY_CONFLICT"; return result; }
    result.payloadChanged=a.modelPayloadJson!=b.modelPayloadJson;
    bool missing=false;
    // Resolve pinned required dependencies against the same read-locked record
    // authority, never the latest version. Report an unavailable or unsupported
    // edge rather than declaring physical package or permission qualification.
    using Key=std::pair<std::string,std::string>;
    const auto walk=[&](const EngineeringAsset &root) {
    std::map<Key,int> seen;
    std::vector<std::pair<EngineeringAsset,std::size_t>> stack{{root,0}};
    seen[{root.assetId,root.assetVersion}]=1;
    while (!stack.empty()) {
        auto &frame=stack.back();
        if (frame.second>=frame.first.dependencies.size()) {
            seen[{frame.first.assetId,frame.first.assetVersion}]=2; stack.pop_back(); continue;
        }
        const auto edge=frame.first.dependencies[frame.second++];
        const Key key{edge.targetId,edge.targetVersion};
        if (edge.dependencyType!="asset") {
            result.risks.push_back({"error","ASSET_DEPENDENCY_UNSUPPORTED","dependency type cannot be resolved",edge.targetId}); missing=true; continue;
        }
        if (seen[key]==1) {
            result.risks.push_back({"error","ASSET_DEPENDENCY_CYCLE","cycle in exact dependency records",edge.targetId}); identityConflict=true; continue;
        }
        if (seen[key]==2) continue;
        const auto target=readExact(edge.targetId,edge.targetVersion);
        if (!target || target->status=="deprecated") {
            result.risks.push_back({edge.required?"error":"warning","ASSET_DEPENDENCY_MISSING","exact dependency record unavailable",edge.targetId});
            missing=missing||edge.required; continue;
        }
        seen[key]=1; stack.emplace_back(*target,0);
    }
    };
    walk(a);
    if(oldVersion!=proposedVersion) walk(b);
    const auto edges=[](const auto &asset) {
        std::set<std::tuple<std::string,std::string,std::string,bool>> v;
        for (const auto &d : asset.dependencies) v.emplace(d.dependencyType,d.targetId,d.targetVersion,d.required);
        return v;
    };
    if (edges(a)!=edges(b)) result.risks.push_back({"warning","ASSET_DEPENDENCIES_CHANGED","pinned dependency set differs",b.assetId});
    if (a.status!=b.status) result.risks.push_back({"warning","ASSET_STATUS_CHANGED","record lifecycle status differs",b.assetId});
    if (a.status=="deprecated" || b.status=="deprecated") result.risks.push_back({"warning","ASSET_DEPRECATED","deprecated record must not be upgraded automatically",b.assetId});
    result.risks.push_back({"warning","ASSET_RECORD_VALIDATION_ONLY","records are not physical package, permission or publication proof",b.assetId});
    result.status=identityConflict?"IDENTITY_CONFLICT":missing?"MISSING_DEPENDENCY":oldVersion==proposedVersion?"NO_CHANGE":"IMPACT_AVAILABLE";
    return result;
}

std::vector<domain::engineering::EngineeringAsset> AssetRepository::listAssets() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::EngineeringAsset> assets;
    assets.reserve(m_assets.size());
    for (const auto& [_, asset] : m_assets) {
        assets.push_back(asset);
    }
    std::sort(assets.begin(), assets.end(), [](const auto& a, const auto& b) {
        return a.assetId < b.assetId;
    });
    return assets;
}

domain::engineering::AssetPackage AssetRepository::createAssetPackage(
    const domain::engineering::AssetPackage& package)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (package.packageId.empty()) {
        throw std::runtime_error("ASSET_PACKAGE_INVALID: packageId is empty");
    }
    if (m_packages.contains(package.packageId)) {
        throw std::runtime_error("ASSET_PACKAGE_VERSION_CONFLICT: package already exists");
    }
    m_packages[package.packageId] = package;
    flushAssetPackage(package);
    return package;
}

domain::engineering::AssetPackage AssetRepository::saveAssetPackage(
    const domain::engineering::AssetPackage& package,
    std::string_view baseVersion)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_packages.find(package.packageId);
    if (it == m_packages.end()) {
        throw std::runtime_error("ASSET_PACKAGE_NOT_FOUND: package not found");
    }
    if (it->second.packageVersion != baseVersion) {
        throw std::runtime_error("ASSET_PACKAGE_VERSION_CONFLICT: package version conflict");
    }
    m_packages[package.packageId] = package;
    flushAssetPackage(package);
    return package;
}

std::optional<domain::engineering::AssetPackage> AssetRepository::getAssetPackage(
    std::string_view packageId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_packages.find(std::string(packageId));
    if (it == m_packages.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<domain::engineering::AssetPackage> AssetRepository::listAssetPackages() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::AssetPackage> packages;
    packages.reserve(m_packages.size());
    for (const auto& [_, package] : m_packages) {
        packages.push_back(package);
    }
    std::sort(packages.begin(), packages.end(), [](const auto& a, const auto& b) {
        return a.packageId < b.packageId;
    });
    return packages;
}

void AssetRepository::flushAsset(const domain::engineering::EngineeringAsset& asset) const
{
    atomicWrite(assetJsonPath(asset.assetId), serializeAsset(asset));
}

void AssetRepository::flushAssetVersion(const domain::engineering::EngineeringAsset& asset) const
{
    atomicWrite(assetVersionPath(asset.assetId, asset.assetVersion), serializeAsset(asset));
}

void AssetRepository::flushAssetPackage(const domain::engineering::AssetPackage& package) const
{
    atomicWrite(packageJsonPath(package.packageId), serializeAssetPackage(package));
    atomicWrite(packageManifestPath(package.packageId), serializeManifest(package.manifest));
}

std::string AssetRepository::serializeManifest(const domain::engineering::AssetManifest& manifest)
{
    std::ostringstream out;
    out << "{\"manifestVersion\":" << quote(manifest.manifestVersion)
        << ",\"packageId\":" << quote(manifest.packageId)
        << ",\"packageType\":" << quote(manifest.packageType)
        << ",\"assets\":" << serializeManifestItems(manifest.assets)
        << ",\"dependencies\":" << serializeDependencies(manifest.dependencies)
        << ",\"resources\":" << serializeResources(manifest.resources)
        << ",\"contentHash\":" << quote(manifest.contentHash)
        << ",\"createdAt\":" << manifest.createdAt << '}';
    return out.str();
}

std::string AssetRepository::serializeAsset(const domain::engineering::EngineeringAsset& asset)
{
    std::ostringstream out;
    out << "{\"assetId\":" << quote(asset.assetId)
        << ",\"assetName\":" << quote(asset.assetName)
        << ",\"assetType\":" << quote(asset.assetType)
        << ",\"assetVersion\":" << quote(asset.assetVersion)
        << ",\"status\":" << quote(asset.status)
        << ",\"modelPayload\":" << (asset.modelPayloadJson.empty() ? "{}" : asset.modelPayloadJson)
        << ",\"resourceRefs\":" << serializeResources(asset.resourceRefs)
        << ",\"dependencies\":" << serializeDependencies(asset.dependencies)
        << ",\"compatibility\":" << serializeCompatibility(asset.compatibility)
        << ",\"metadata\":" << serializeMetadata(asset.metadata) << '}';
    return out.str();
}

domain::engineering::EngineeringAsset AssetRepository::deserializeAsset(const std::string& json)
{
    domain::engineering::EngineeringAsset asset;
    asset.assetId = findStringField(json, "assetId");
    asset.assetName = findStringField(json, "assetName");
    asset.assetType = findStringField(json, "assetType");
    asset.assetVersion = findStringField(json, "assetVersion");
    asset.status = findStringField(json, "status");
    asset.modelPayloadJson = findObjectField(json, "modelPayload");
    asset.resourceRefs = parseResources(findArrayField(json, "resourceRefs"));
    asset.dependencies = parseDependencies(findArrayField(json, "dependencies"));
    asset.compatibility = parseCompatibility(findObjectField(json, "compatibility"));
    asset.metadata = parseMetadata(findObjectField(json, "metadata"));
    return asset;
}

std::string AssetRepository::serializeAssetPackage(const domain::engineering::AssetPackage& package)
{
    std::ostringstream out;
    out << "{\"packageId\":" << quote(package.packageId)
        << ",\"packageName\":" << quote(package.packageName)
        << ",\"packageType\":" << quote(package.packageType)
        << ",\"packageVersion\":" << quote(package.packageVersion)
        << ",\"status\":" << quote(package.status)
        << ",\"manifest\":" << serializeManifest(package.manifest)
        << ",\"assetRefs\":" << serializeManifestItems(package.assetRefs)
        << ",\"resourceRefs\":" << serializeResources(package.resourceRefs)
        << ",\"entryPoints\":" << serializeEntryPoints(package.entryPoints)
        << ",\"compatibility\":" << serializeCompatibility(package.compatibility)
        << ",\"metadata\":" << serializeMetadata(package.metadata) << '}';
    return out.str();
}

domain::engineering::AssetPackage AssetRepository::deserializeAssetPackage(const std::string& json)
{
    domain::engineering::AssetPackage package;
    package.packageId = findStringField(json, "packageId");
    package.packageName = findStringField(json, "packageName");
    package.packageType = findStringField(json, "packageType");
    package.packageVersion = findStringField(json, "packageVersion");
    package.status = findStringField(json, "status");
    package.manifest.manifestVersion = findStringField(findObjectField(json, "manifest"), "manifestVersion");
    package.manifest.packageId = findStringField(findObjectField(json, "manifest"), "packageId");
    package.manifest.packageType = findStringField(findObjectField(json, "manifest"), "packageType");
    package.manifest.assets = parseManifestItems(findArrayField(findObjectField(json, "manifest"), "assets"));
    package.manifest.dependencies = parseDependencies(findArrayField(findObjectField(json, "manifest"), "dependencies"));
    package.manifest.resources = parseResources(findArrayField(findObjectField(json, "manifest"), "resources"));
    package.manifest.contentHash = findStringField(findObjectField(json, "manifest"), "contentHash");
    package.manifest.createdAt = findIntField(findObjectField(json, "manifest"), "createdAt");
    package.assetRefs = parseManifestItems(findArrayField(json, "assetRefs"));
    package.resourceRefs = parseResources(findArrayField(json, "resourceRefs"));
    package.entryPoints = parseEntryPoints(findArrayField(json, "entryPoints"));
    package.compatibility = parseCompatibility(findObjectField(json, "compatibility"));
    package.metadata = parseMetadata(findObjectField(json, "metadata"));
    return package;
}

}  // namespace huayan::infrastructure::engineering
