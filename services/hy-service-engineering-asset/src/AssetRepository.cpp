#include <huayan/infrastructure/engineering/AssetRepository.h>

#include <algorithm>
#include <fstream>
#include <regex>
#include <sstream>
#include <stdexcept>

namespace huayan::infrastructure::engineering {

namespace {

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

std::string findStringField(const std::string& json, const std::string& key)
{
    const std::regex pattern("\\\"" + key + "\\\"\\s*:\\s*\\\"((?:\\\\.|[^\\\"])*)\\\"");
    std::smatch match;
    if (!std::regex_search(json, match, pattern)) {
        return {};
    }
    return AssetRepository::unescapeJson(match[1].str());
}

std::int64_t findIntField(const std::string& json, const std::string& key)
{
    const std::regex pattern("\\\"" + key + "\\\"\\s*:\\s*(-?[0-9]+)");
    std::smatch match;
    if (!std::regex_search(json, match, pattern)) {
        return 0;
    }
    return std::stoll(match[1].str());
}

std::string findRawObjectField(const std::string& json, const std::string& key)
{
    const auto token = "\"" + key + "\"";
    auto keyPos = json.find(token);
    if (keyPos == std::string::npos) {
        return "{}";
    }
    auto colon = json.find(':', keyPos + token.size());
    if (colon == std::string::npos) {
        return "{}";
    }
    auto pos = json.find('{', colon + 1);
    if (pos == std::string::npos) {
        return "{}";
    }
    int depth = 0;
    bool inString = false;
    bool escaped = false;
    for (auto i = pos; i < json.size(); ++i) {
        const char c = json[i];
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
            ++depth;
        } else if (c == '}') {
            --depth;
            if (depth == 0) {
                return json.substr(pos, i - pos + 1);
            }
        }
    }
    return "{}";
}

std::string findArrayField(const std::string& json, const std::string& key)
{
    const auto token = "\"" + key + "\"";
    auto keyPos = json.find(token);
    if (keyPos == std::string::npos) {
        return "[]";
    }
    auto colon = json.find(':', keyPos + token.size());
    if (colon == std::string::npos) {
        return "[]";
    }
    auto pos = json.find('[', colon + 1);
    if (pos == std::string::npos) {
        return "[]";
    }
    int depth = 0;
    bool inString = false;
    bool escaped = false;
    for (auto i = pos; i < json.size(); ++i) {
        const char c = json[i];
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
        } else if (c == '[') {
            ++depth;
        } else if (c == ']') {
            --depth;
            if (depth == 0) {
                return json.substr(pos, i - pos + 1);
            }
        }
    }
    return "[]";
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

std::vector<std::string> splitStringArray(const std::string& arrayJson)
{
    std::vector<std::string> values;
    const std::regex pattern("\\\"((?:\\\\.|[^\\\"])*)\\\"");
    auto begin = std::sregex_iterator(arrayJson.begin(), arrayJson.end(), pattern);
    auto end = std::sregex_iterator();
    for (auto it = begin; it != end; ++it) {
        values.push_back(AssetRepository::unescapeJson((*it)[1].str()));
    }
    return values;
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
    auto it = m_assets.find(std::string(assetId));
    if (it == m_assets.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<domain::engineering::EngineeringAsset> AssetRepository::listAssets() const
{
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
    auto it = m_packages.find(std::string(packageId));
    if (it == m_packages.end()) {
        return std::nullopt;
    }
    return it->second;
}

std::vector<domain::engineering::AssetPackage> AssetRepository::listAssetPackages() const
{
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
    asset.modelPayloadJson = findRawObjectField(json, "modelPayload");
    asset.resourceRefs = parseResources(findArrayField(json, "resourceRefs"));
    asset.dependencies = parseDependencies(findArrayField(json, "dependencies"));
    asset.compatibility = parseCompatibility(findRawObjectField(json, "compatibility"));
    asset.metadata = parseMetadata(findRawObjectField(json, "metadata"));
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
    package.manifest.manifestVersion = findStringField(findRawObjectField(json, "manifest"), "manifestVersion");
    package.manifest.packageId = findStringField(findRawObjectField(json, "manifest"), "packageId");
    package.manifest.packageType = findStringField(findRawObjectField(json, "manifest"), "packageType");
    package.manifest.assets = parseManifestItems(findArrayField(findRawObjectField(json, "manifest"), "assets"));
    package.manifest.dependencies = parseDependencies(findArrayField(findRawObjectField(json, "manifest"), "dependencies"));
    package.manifest.resources = parseResources(findArrayField(findRawObjectField(json, "manifest"), "resources"));
    package.manifest.contentHash = findStringField(findRawObjectField(json, "manifest"), "contentHash");
    package.manifest.createdAt = findIntField(findRawObjectField(json, "manifest"), "createdAt");
    package.assetRefs = parseManifestItems(findArrayField(json, "assetRefs"));
    package.resourceRefs = parseResources(findArrayField(json, "resourceRefs"));
    package.entryPoints = parseEntryPoints(findArrayField(json, "entryPoints"));
    package.compatibility = parseCompatibility(findRawObjectField(json, "compatibility"));
    package.metadata = parseMetadata(findRawObjectField(json, "metadata"));
    return package;
}

}  // namespace huayan::infrastructure::engineering
