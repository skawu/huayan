#pragma once

// 内置 AssetPackage 离线校验器（标准 C++20，无 Qt、无网络、无 Python）。
//
// 取代原 tools/assets/validate_builtin_asset_package.py，确保正式构建与 CTest
// 不再依赖 Python 解释器。校验语义见 ADR-HY-012：
//   - 资产包身份：stable ID、version、source、kind、readOnly、offline、license、compatibility；
//   - 资源清单：登记文件与磁盘文件必须一一对应（未登记/缺失均失败关闭）；
//   - 内容摘要：逐文件 SHA-256 必须与清单一致；
//   - 依赖闭包：dependencies 必须完整；
//   - 引用完整性：Component/Kit/Template 之间统一 id + version；
//   - 目录逃逸、重复身份、同 ID/version 不同摘要必须拒绝。
//
// 资产层只复用和分发模型定义，因此本校验器不解释对象类型、方法或状态机。

#include "MinimalJson.h"
#include "Sha256.h"

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace huayan::tests::assets {

class AssetPackageError : public std::runtime_error {
public:
    explicit AssetPackageError(const std::string& message)
        : std::runtime_error(message)
    {
    }
};

struct AssetKey {
    std::string id;
    std::string version;

    [[nodiscard]] std::string str() const { return id + "@" + version; }

    friend bool operator<(const AssetKey& lhs, const AssetKey& rhs)
    {
        return lhs.id == rhs.id ? lhs.version < rhs.version : lhs.id < rhs.id;
    }

    friend bool operator==(const AssetKey& lhs, const AssetKey& rhs)
    {
        return lhs.id == rhs.id && lhs.version == rhs.version;
    }
};

struct LoadedAsset {
    AssetKey key;
    std::string kind;
    std::string relativePath;
    std::string sha256;
    JsonValue document;
};

struct AssetPackageReport {
    std::string id;
    std::string version;
    std::string kind;
    std::string source;
    std::string license;
    bool readOnly = false;
    bool offline = false;
    std::string contentDigest;
    std::vector<LoadedAsset> assets;
    std::size_t planCount = 0;
};

namespace detail {

[[nodiscard]] inline std::string readFileBytes(const std::filesystem::path& path)
{
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        throw AssetPackageError("cannot read " + path.generic_string());
    }
    std::ostringstream buffer;
    buffer << stream.rdbuf();
    return buffer.str();
}

[[nodiscard]] inline const JsonValue& requireMember(const JsonValue& object,
                                                    const std::string& key,
                                                    const std::string& source)
{
    const auto* member = object.find(key);
    if (member == nullptr) {
        throw AssetPackageError(source + ": missing required field '" + key + "'");
    }
    return *member;
}

[[nodiscard]] inline std::string requireNonEmptyString(const JsonValue& object,
                                                       const std::string& key,
                                                       const std::string& source)
{
    const auto& member = requireMember(object, key, source);
    if (!member.isString() || member.asString().empty()) {
        throw AssetPackageError(source + ": " + key + " must be a non-empty string");
    }
    return member.asString();
}

[[nodiscard]] inline bool requireBool(const JsonValue& object,
                                      const std::string& key,
                                      const std::string& source)
{
    const auto& member = requireMember(object, key, source);
    if (!member.isBool()) {
        throw AssetPackageError(source + ": " + key + " must be a boolean");
    }
    return member.asBool();
}

[[nodiscard]] inline AssetKey readReference(const JsonValue& value,
                                            const std::string& field,
                                            const std::string& source)
{
    if (!value.isObject()) {
        throw AssetPackageError(source + ": " + field + " reference must be an object");
    }
    AssetKey key;
    key.id = requireNonEmptyString(value, "id", source + ":" + field);
    key.version = requireNonEmptyString(value, "version", source + ":" + field);
    return key;
}

/// 解析包内相对路径，任何逃逸出包根的路径都必须拒绝。
[[nodiscard]] inline std::filesystem::path resolvePackagePath(
    const std::filesystem::path& packageRoot, const std::string& relative)
{
    if (relative.empty()) {
        throw AssetPackageError("package entry path must be a non-empty string");
    }
    const auto normalizedRoot = std::filesystem::weakly_canonical(packageRoot);
    const auto candidate = std::filesystem::weakly_canonical(packageRoot / relative);

    auto rootIt = normalizedRoot.begin();
    auto candidateIt = candidate.begin();
    for (; rootIt != normalizedRoot.end(); ++rootIt, ++candidateIt) {
        if (candidateIt == candidate.end() || *candidateIt != *rootIt) {
            throw AssetPackageError("package entry escapes package root: " + relative);
        }
    }
    return candidate;
}

[[nodiscard]] inline std::vector<std::string> requireUniqueStrings(const JsonValue& object,
                                                                   const std::string& key,
                                                                   const std::string& source)
{
    const auto& member = requireMember(object, key, source);
    if (!member.isArray()) {
        throw AssetPackageError(source + ": " + key + " must be an array");
    }
    std::vector<std::string> values;
    std::set<std::string> seen;
    for (const auto& entry : member.asArray()) {
        if (!entry.isString() || entry.asString().empty()) {
            throw AssetPackageError(source + ": " + key + " contains an empty/non-string value");
        }
        if (!seen.insert(entry.asString()).second) {
            throw AssetPackageError(source + ": " + key + " contains duplicates");
        }
        values.push_back(entry.asString());
    }
    return values;
}

}  // namespace detail

/// 离线加载并校验内置资产包；任何违规都抛出 AssetPackageError（失败关闭）。
[[nodiscard]] inline AssetPackageReport validatePackage(const std::filesystem::path& packageRoot)
{
    using namespace detail;

    if (!std::filesystem::is_directory(packageRoot)) {
        throw AssetPackageError("package root is not a directory: " + packageRoot.generic_string());
    }

    const auto catalogPath = packageRoot / "catalog.json";
    if (!std::filesystem::is_regular_file(catalogPath)) {
        throw AssetPackageError("missing catalog.json in " + packageRoot.generic_string());
    }

    const std::string catalogRaw = readFileBytes(catalogPath);
    JsonValue catalog;
    try {
        catalog = parseJson(catalogRaw);
    } catch (const JsonError& error) {
        throw AssetPackageError(std::string("catalog.json: ") + error.what());
    }
    if (!catalog.isObject()) {
        throw AssetPackageError("catalog.json: top-level JSON value must be an object");
    }

    AssetPackageReport report;
    report.id = requireNonEmptyString(catalog, "id", "catalog.json");
    report.version = requireNonEmptyString(catalog, "version", "catalog.json");
    report.kind = requireNonEmptyString(catalog, "kind", "catalog.json");
    report.source = requireNonEmptyString(catalog, "source", "catalog.json");
    report.license = requireNonEmptyString(catalog, "license", "catalog.json");
    report.readOnly = requireBool(catalog, "readOnly", "catalog.json");
    report.offline = requireBool(catalog, "offline", "catalog.json");

    // 内置安装资产必须只读且完全离线。
    if (!report.readOnly) {
        throw AssetPackageError("catalog.json: builtin installation package must be readOnly");
    }
    if (!report.offline) {
        throw AssetPackageError("catalog.json: builtin installation package must be offline");
    }
    if (report.kind != "builtin-asset-package") {
        throw AssetPackageError("catalog.json: unexpected package kind '" + report.kind + "'");
    }
    if (report.source != "installation") {
        throw AssetPackageError("catalog.json: unexpected package source '" + report.source + "'");
    }

    const auto& compatibility = requireMember(catalog, "compatibility", "catalog.json");
    if (!compatibility.isObject() || compatibility.asObject().empty()) {
        throw AssetPackageError("catalog.json: compatibility must be a non-empty object");
    }

    // 依赖闭包：内置包必须显式声明依赖，且当前不允许外部依赖。
    const auto& dependencies = requireMember(catalog, "dependencies", "catalog.json");
    if (!dependencies.isArray()) {
        throw AssetPackageError("catalog.json: dependencies must be an array");
    }
    for (const auto& dependency : dependencies.asArray()) {
        const auto key = readReference(dependency, "dependencies", "catalog.json");
        throw AssetPackageError("catalog.json: unresolved package dependency " + key.str());
    }

    const auto templatePaths = requireUniqueStrings(catalog, "templates", "catalog.json");
    const auto kitPaths = requireUniqueStrings(catalog, "kits", "catalog.json");
    const auto componentPaths = requireUniqueStrings(catalog, "components", "catalog.json");

    // 登记路径在用于库存比对前必须先通过包内路径解析，确保逃逸路径（如 ../x）
    // 按 escape 原因失败关闭，而不是被库存检查先行拦截。
    for (const auto& path : componentPaths) {
        (void)resolvePackagePath(packageRoot, path);
    }
    for (const auto& path : kitPaths) {
        (void)resolvePackagePath(packageRoot, path);
    }
    for (const auto& path : templatePaths) {
        (void)resolvePackagePath(packageRoot, path);
    }

    // 资源清单：登记项必须覆盖所有资产文件，并给出 SHA-256。
    const auto& resources = requireMember(catalog, "resources", "catalog.json");
    if (!resources.isArray() || resources.asArray().empty()) {
        throw AssetPackageError("catalog.json: resources must be a non-empty array");
    }
    std::map<std::string, std::string> declaredDigests;
    for (const auto& resource : resources.asArray()) {
        if (!resource.isObject()) {
            throw AssetPackageError("catalog.json: resources entry must be an object");
        }
        const auto path = requireNonEmptyString(resource, "path", "catalog.json:resources");
        const auto digest = requireNonEmptyString(resource, "sha256", "catalog.json:resources");
        if (digest.size() != 64) {
            throw AssetPackageError("catalog.json:resources: sha256 must be 64 hex chars: " + path);
        }
        if (!declaredDigests.emplace(path, digest).second) {
            throw AssetPackageError("catalog.json:resources: duplicate resource path " + path);
        }
    }

    std::vector<std::pair<std::string, std::string>> declaredAssets;
    declaredAssets.reserve(templatePaths.size() + kitPaths.size() + componentPaths.size());
    for (const auto& path : componentPaths) {
        declaredAssets.emplace_back("component", path);
    }
    for (const auto& path : kitPaths) {
        declaredAssets.emplace_back("kit", path);
    }
    for (const auto& path : templatePaths) {
        declaredAssets.emplace_back("template", path);
    }

    // 登记集合与 resources 清单必须一致。
    std::set<std::string> declaredAssetPaths;
    for (const auto& [kind, path] : declaredAssets) {
        (void)kind;
        declaredAssetPaths.insert(path);
    }
    for (const auto& [path, digest] : declaredDigests) {
        (void)digest;
        if (declaredAssetPaths.find(path) == declaredAssetPaths.end()) {
            throw AssetPackageError("catalog.json: resource inventory mismatch, unlisted asset " + path);
        }
    }
    for (const auto& path : declaredAssetPaths) {
        if (declaredDigests.find(path) == declaredDigests.end()) {
            throw AssetPackageError("catalog.json: resource inventory mismatch, missing digest " + path);
        }
    }

    // 每个资源条目的 kind 必须合法，且与该路径所属登记集合一致；
    // bytes 必须是非负整数，且等于磁盘实际字节数。
    std::map<std::string, std::string> pathToExpectedKind;
    for (const auto& [kind, path] : declaredAssets) {
        pathToExpectedKind.emplace(path, kind);
    }
    static const std::set<std::string> kKnownKinds{"component", "kit", "template"};
    for (const auto& resource : resources.asArray()) {
        const auto path = requireNonEmptyString(resource, "path", "catalog.json:resources");
        const auto kind = requireNonEmptyString(resource, "kind", "catalog.json:resources");
        if (kKnownKinds.find(kind) == kKnownKinds.end()) {
            throw AssetPackageError("catalog.json:resources: unknown resource kind '" + kind
                                    + "' for " + path);
        }
        const auto expected = pathToExpectedKind.find(path);
        if (expected == pathToExpectedKind.end() || expected->second != kind) {
            throw AssetPackageError("catalog.json:resources: resource kind mismatch for " + path
                                    + " (declared '" + kind + "')");
        }
        const auto& bytesMember = requireMember(resource, "bytes", "catalog.json:resources");
        if (!bytesMember.isNumber() || bytesMember.asNumber() < 0.0
            || bytesMember.asNumber() != std::floor(bytesMember.asNumber())) {
            throw AssetPackageError("catalog.json:resources: bytes must be a non-negative integer for "
                                    + path);
        }
        const auto absolute = resolvePackagePath(packageRoot, path);
        if (!std::filesystem::is_regular_file(absolute)) {
            throw AssetPackageError("missing package resource: " + path);
        }
        const auto actualBytes =
            static_cast<long long>(std::filesystem::file_size(absolute));
        if (static_cast<long long>(bytesMember.asNumber()) != actualBytes) {
            throw AssetPackageError("catalog.json:resources: byte-size mismatch for " + path
                                    + " (declared " + std::to_string(static_cast<long long>(
                                                            bytesMember.asNumber()))
                                    + ", actual " + std::to_string(actualBytes) + ")");
        }
    }

    // 磁盘实际文件必须与登记清单一一对应（未登记文件必须拒绝）。
    // 除明确豁免的 catalog.json / README.md 外，包内所有普通文件都必须登记，
    // 不限于 .json。
    std::set<std::string> onDiskAssets;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(packageRoot)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto relative =
            std::filesystem::relative(entry.path(), packageRoot).generic_string();
        if (relative == "catalog.json" || relative == "README.md") {
            continue;
        }
        onDiskAssets.insert(relative);
    }
    if (onDiskAssets != declaredAssetPaths) {
        throw AssetPackageError("catalog.json: resource inventory mismatch between catalog and package files");
    }

    // 逐文件加载、校验摘要并建立身份索引。
    std::map<AssetKey, std::string> identityDigests;
    std::map<std::string, LoadedAsset> componentsByKey;
    std::map<std::string, LoadedAsset> kitsByKey;
    std::vector<LoadedAsset> templates;
    Sha256 packageHasher;

    for (const auto& [kind, relative] : declaredAssets) {
        const auto absolute = resolvePackagePath(packageRoot, relative);
        if (!std::filesystem::is_regular_file(absolute)) {
            throw AssetPackageError("missing package resource: " + relative);
        }
        const std::string raw = readFileBytes(absolute);
        const std::string digest = Sha256::hexDigestOf(raw);

        const auto declared = declaredDigests.find(relative);
        if (declared == declaredDigests.end() || declared->second != digest) {
            throw AssetPackageError("content digest mismatch for " + relative);
        }

        JsonValue document;
        try {
            document = parseJson(raw);
        } catch (const JsonError& error) {
            throw AssetPackageError(relative + ": " + error.what());
        }
        if (!document.isObject()) {
            throw AssetPackageError(relative + ": top-level JSON value must be an object");
        }

        LoadedAsset asset;
        asset.key.id = requireNonEmptyString(document, "id", relative);
        asset.key.version = requireNonEmptyString(document, "version", relative);
        asset.kind = kind;
        asset.relativePath = relative;
        asset.sha256 = digest;
        asset.document = document;

        // 同 ID/version 不同摘要必须拒绝；重复资产身份也必须拒绝。
        const auto existing = identityDigests.find(asset.key);
        if (existing != identityDigests.end()) {
            if (existing->second != digest) {
                throw AssetPackageError("conflicting content for duplicate asset identity "
                                        + asset.key.str());
            }
            throw AssetPackageError("duplicate asset identity " + asset.key.str());
        }
        identityDigests.emplace(asset.key, digest);

        packageHasher.update(relative);
        packageHasher.update(std::string{"\0", 1});
        packageHasher.update(digest);
        packageHasher.update(std::string{"\n"});

        if (kind == "component") {
            componentsByKey.emplace(asset.key.str(), asset);
        } else if (kind == "kit") {
            kitsByKey.emplace(asset.key.str(), asset);
        } else {
            templates.push_back(asset);
        }
        report.assets.push_back(asset);
    }

    report.contentDigest = packageHasher.hexDigest();

    // Kit 只按 id + version 引用 Component；缺失引用必须失败关闭。
    for (const auto& [key, kit] : kitsByKey) {
        (void)key;
        const auto* components = kit.document.find("components");
        if (components == nullptr || !components->isArray()) {
            throw AssetPackageError(kit.relativePath + ": components must be an array");
        }
        std::set<std::string> seen;
        for (const auto& reference : components->asArray()) {
            const auto refKey = readReference(reference, "components", kit.relativePath);
            if (!seen.insert(refKey.str()).second) {
                throw AssetPackageError(kit.relativePath + ": duplicate component reference "
                                        + refKey.str());
            }
            if (componentsByKey.find(refKey.str()) == componentsByKey.end()) {
                throw AssetPackageError(kit.relativePath + ": unresolved component " + refKey.str());
            }
        }

        // 资产层不得反向定义模型语义。
        for (const char* forbidden : {"objectTypes", "methods", "stateMachines"}) {
            if (kit.document.find(forbidden) != nullptr) {
                throw AssetPackageError(kit.relativePath + ": kit must not define model semantics '"
                                        + forbidden + "'");
            }
        }
    }

    // Template 引用 Kit 与 Component，同样统一 id + version。
    for (const auto& templ : templates) {
        const auto* requiredKits = templ.document.find("requiredKits");
        if (requiredKits == nullptr || !requiredKits->isArray()) {
            throw AssetPackageError(templ.relativePath + ": requiredKits must be an array");
        }
        std::set<std::string> seenKits;
        for (const auto& reference : requiredKits->asArray()) {
            const auto refKey = readReference(reference, "requiredKits", templ.relativePath);
            if (!seenKits.insert(refKey.str()).second) {
                throw AssetPackageError(templ.relativePath + ": duplicate kit reference "
                                        + refKey.str());
            }
            if (kitsByKey.find(refKey.str()) == kitsByKey.end()) {
                throw AssetPackageError(templ.relativePath + ": unresolved kit " + refKey.str());
            }
        }

        const auto* pages = templ.document.find("pages");
        if (pages == nullptr || !pages->isArray() || pages->asArray().empty()) {
            throw AssetPackageError(templ.relativePath + ": pages must be a non-empty array");
        }
        for (const auto& page : pages->asArray()) {
            if (!page.isObject()) {
                throw AssetPackageError(templ.relativePath + ": page must be an object");
            }
            const auto* starterItems = page.find("starterItems");
            if (starterItems == nullptr || !starterItems->isArray()) {
                throw AssetPackageError(templ.relativePath + ": starterItems must be an array");
            }
            std::set<std::string> seenItems;
            for (const auto& reference : starterItems->asArray()) {
                const auto refKey = readReference(reference, "starterItems", templ.relativePath);
                if (!seenItems.insert(refKey.str()).second) {
                    throw AssetPackageError(templ.relativePath
                                            + ": duplicate starter component reference "
                                            + refKey.str());
                }
                if (componentsByKey.find(refKey.str()) == componentsByKey.end()) {
                    throw AssetPackageError(templ.relativePath + ": unresolved component "
                                            + refKey.str());
                }
            }
        }
        ++report.planCount;
    }

    if (report.planCount == 0) {
        throw AssetPackageError("package must provide at least one template plan");
    }

    return report;
}

}  // namespace huayan::tests::assets
