#pragma once

// 统一正式 AssetPackage 校验实现（infrastructure，唯一实现）。
//
// 分层（ADR-HY-012 / AT-03 最终整改）：
//   application 拥有 DTO / 错误分类 / 查询接口 / Source 端口；
//   infrastructure 实现 Source 与 readAssetPackage() 校验器，消费
//   application::assets 的 DTO，返回 AssetPackageProjection。
//
// 本文件是生产与测试「唯一」共享的包校验实现：
//   - test_builtin_asset_package 与 test_at03_asset_loading 均消费同一实现；
//   - 旧 tests/assets/support/ 仅作薄转发或删除，不保留第二套解析/校验逻辑。
//
// 严格能力（不得退化）见 JsonReader.h / Sha256.h 与专项测试。

#include <huayan/application/assets/AssetPackageQuery.h>
#include <huayan/application/assets/AssetTypes.h>
#include <huayan/infrastructure/assets/JsonReader.h>
#include <huayan/infrastructure/assets/Sha256.h>

#include <algorithm>
#include <cmath>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::assets {

using huayan::application::assets::AssetAnchor;
using huayan::application::assets::AssetKind;
using huayan::application::assets::AssetLoadErrorCode;
using huayan::application::assets::AssetLoadState;
using huayan::application::assets::AssetPackageProjection;
using huayan::application::assets::AssetPackageReadOptions;
using huayan::application::assets::AssetPackageSource;
using huayan::application::assets::AssetProjection;
using huayan::application::assets::parseAssetKind;

namespace detail {

using json::JsonValue;
using json::parseJson;

// ── 包内相对路径规范化与安全校验 ─────────────────────────────
// 拒绝：绝对路径、../、盘符、UNC、非法 scheme、空路径。
[[nodiscard]] inline bool isSafeRelativePath(std::string_view rel)
{
    if (rel.empty()) return false;
    const std::string s{rel};

    // 绝对路径 / 盘符 / UNC / 反斜杠
    if (s.front() == '/' || s.front() == '\\') return false;
    if (s.size() >= 2 && s[1] == ':') return false;               // C: 盘符
    if (s.size() >= 2 && s[0] == '\\' && s[1] == '\\') return false;  // UNC

    // 非法 scheme（如 qrc:/、file://、http://）
    const std::size_t colon = s.find(':');
    if (colon != std::string::npos) return false;

    // 规范化：不允许任何段为 ".."
    std::size_t start = 0;
    while (start <= s.size()) {
        std::size_t end = s.find('/', start);
        if (end == std::string::npos) end = s.size();
        const std::string seg = s.substr(start, end - start);
        if (seg == "..") return false;
        start = end + 1;
    }
    return true;
}

// 验证 digest 是否为 64 位小写十六进制
[[nodiscard]] inline bool isLowerHex64(std::string_view s)
{
    if (s.size() != 64) return false;
    for (char c : s) {
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}

// 受控锚点方向与用途枚举
[[nodiscard]] inline bool isDirection(std::string_view d)
{
    return d == "left" || d == "right" || d == "top" || d == "bottom" || d == "center";
}
[[nodiscard]] inline bool isPurpose(std::string_view p)
{
    return p == "process" || p == "utility" || p == "signal" || p == "power" || p == "ground"
           || p == "display";
}

}  // namespace detail

// 读取并校验一个 AssetPackage（catalog + 各资源），返回只读投影。
// 生产（Designer QRC Source）与测试（文件系统 / 内存桩）共用本实现。
[[nodiscard]] inline AssetPackageProjection readAssetPackage(
    std::string_view packageId,
    std::string_view packageVersion,
    const AssetPackageSource& source,
    const AssetPackageReadOptions& options = {})
{
    using namespace huayan::infrastructure::assets::detail;

    auto fail = [&](AssetLoadState st, AssetLoadErrorCode c, std::string msg) {
        AssetPackageProjection p;
        p.packageId = std::string(packageId);
        p.packageVersion = std::string(packageVersion);
        p.loadState = st;
        p.errorCode = c;
        p.errorMessage = std::move(msg);
        return p;
    };

    // 1. package 根存在（Source 层面：catalog.json 存在）
    if (!source.exists("catalog.json")) {
        return fail(AssetLoadState::Missing, AssetLoadErrorCode::Missing,
                    "missing catalog.json in package root");
    }

    // 2. 读取 catalog
    auto catalogRaw = source.readFile("catalog.json");
    if (!catalogRaw.has_value()) {
        return fail(AssetLoadState::Missing, AssetLoadErrorCode::Missing,
                    "cannot read catalog.json");
    }

    JsonValue cat;
    try {
        cat = parseJson(*catalogRaw);
    } catch (const std::exception& e) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    std::string("catalog.json is not valid JSON: ") + e.what());
    }
    if (!cat.isObject()) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json is not a JSON object");
    }

    AssetPackageProjection pkg;
    pkg.packageId = std::string(packageId);
    pkg.packageVersion = std::string(packageVersion);
    pkg.loadState = AssetLoadState::Ready;
    pkg.errorCode = AssetLoadErrorCode::None;

    // 3. 顶层字段：id / version / license / source / readOnly / offline
    auto reqString = [&](const char* key) -> std::optional<std::string> {
        const JsonValue* v = cat.find(key);
        if (v == nullptr || !v->isString() || v->asString().empty()) return std::nullopt;
        return v->asString();
    };

    const auto catId = reqString("id");
    const auto catVersion = reqString("version");
    if (!catId.has_value() || !catVersion.has_value()) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json missing 'id' or 'version'");
    }
    if (*catId != packageId || *catVersion != packageVersion) {
        return fail(AssetLoadState::VersionMismatch, AssetLoadErrorCode::VersionMismatch,
                    "catalog id/version mismatch (expected " + std::string(packageId) + "@"
                        + std::string(packageVersion) + ", got " + *catId + "@" + *catVersion + ")");
    }

    // license
    const auto license = reqString("license");
    if (!license.has_value()) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json missing 'license'");
    }
    pkg.license = *license;

    // source=installation
    const std::string sourceStr =
        (cat.find("source") != nullptr && cat.find("source")->isString())
            ? cat.find("source")->asString()
            : "";
    if (sourceStr != "installation") {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json: source must be 'installation'");
    }

    // readOnly=true / offline=true
    const bool readOnly =
        (cat.find("readOnly") != nullptr && cat.find("readOnly")->isBool())
            ? cat.find("readOnly")->asBool()
            : false;
    const bool offline =
        (cat.find("offline") != nullptr && cat.find("offline")->isBool())
            ? cat.find("offline")->asBool()
            : false;
    if (!readOnly) {
        return fail(AssetLoadState::Error, AssetLoadErrorCode::ReadOnlyViolation,
                    "installation package must be readOnly");
    }
    if (!offline) {
        return fail(AssetLoadState::Error, AssetLoadErrorCode::ReadOnlyViolation,
                    "installation package must be offline");
    }
    pkg.readOnly = readOnly;
    pkg.offline = offline;

    // 4. compatibility 完整且匹配
    const JsonValue* comp = cat.find("compatibility");
    if (comp == nullptr || !comp->isObject() || comp->find("componentSchema") == nullptr
        || comp->find("kitSchema") == nullptr || comp->find("templateSchema") == nullptr) {
        return fail(AssetLoadState::Incompatible, AssetLoadErrorCode::Incompatible,
                    "catalog.json: compatibility must include componentSchema/kitSchema/templateSchema");
    }
    if (!options.expectCompatibility.empty()) {
        const JsonValue* ver = comp->find("version");
        if (ver != nullptr && ver->isString() && ver->asString() != options.expectCompatibility) {
            pkg.compatible = false;
            pkg.compatibilityReason = "incompatible compatibility: " + ver->asString();
            return fail(AssetLoadState::Incompatible, AssetLoadErrorCode::Incompatible,
                        pkg.compatibilityReason);
        }
    }
    pkg.compatible = true;

    // 5. dependencies 闭合（内置包禁止外部依赖）
    const JsonValue* deps = cat.find("dependencies");
    if (deps == nullptr || !deps->isArray()) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json: dependencies must be an array");
    }
    if (!deps->asArray().empty()) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json: unresolved package dependency (dependencies must be empty)");
    }

    // 6. resources[] 解析
    const JsonValue* resources = cat.find("resources");
    if (resources == nullptr || !resources->isArray() || resources->asArray().empty()) {
        return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                    "catalog.json: resources must be a non-empty array");
    }

    struct ResourceEntry {
        std::string path;
        AssetKind kind{AssetKind::Unknown};
        std::int64_t bytes{0};
        std::string sha256;
        std::string license;
        std::string origin;
        // 结构化锚点与受控状态维度（放 catalog 资源条目而非 component JSON，
        // 保持 component.schema.json additionalProperties:false 严格合规）
        std::vector<AssetAnchor> anchors;
        std::vector<std::string> supportedStates;
    };
    std::map<std::string, ResourceEntry> entries;
    std::set<std::string> seenPaths;
    for (const auto& res : resources->asArray()) {
        if (!res.isObject()) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json:resources: entry must be an object");
        }
        const JsonValue* pv = res.find("path");
        if (pv == nullptr || !pv->isString() || pv->asString().empty()) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json:resources: entry missing non-empty 'path'");
        }
        const std::string path = pv->asString();
        if (!isSafeRelativePath(path)) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::PathEscape,
                        "catalog.json:resources: unsafe path '" + path + "'");
        }
        if (!seenPaths.insert(path).second) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json:resources: duplicate resource path '" + path + "'");
        }

        const JsonValue* kv = res.find("kind");
        const AssetKind kind =
            (kv != nullptr && kv->isString()) ? parseAssetKind(kv->asString()) : AssetKind::Unknown;
        if (kind == AssetKind::Unknown) {
            return fail(AssetLoadState::UnsupportedEntry, AssetLoadErrorCode::UnsupportedEntry,
                        "catalog.json:resources: unknown/unsupported kind for '" + path + "'");
        }

        const JsonValue* bv = res.find("bytes");
        if (bv == nullptr || !bv->isNumber() || bv->asNumber() < 0
            || bv->asNumber() != std::floor(bv->asNumber())) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json:resources: 'bytes' must be a non-negative integer for '" + path
                            + "'");
        }
        const auto bytes = static_cast<std::int64_t>(bv->asNumber());

        const JsonValue* sv = res.find("sha256");
        if (sv == nullptr || !sv->isString() || !isLowerHex64(sv->asString())) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json:resources: 'sha256' must be 64 lowercase hex for '" + path
                            + "'");
        }

        ResourceEntry e;
        e.path = path;
        e.kind = kind;
        e.bytes = bytes;
        e.sha256 = sv->asString();
        if (options.requireLicense) {
            const JsonValue* lv = res.find("license");
            const JsonValue* ov = res.find("origin");
            if (lv == nullptr || !lv->isString() || lv->asString().empty()) {
                return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                            "catalog.json:resources: missing 'license' for '" + path + "'");
            }
            if (ov == nullptr || !ov->isString() || ov->asString().empty()) {
                return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                            "catalog.json:resources: missing 'origin' for '" + path + "'");
            }
            e.license = lv->asString();
            e.origin = ov->asString();
        }

        // 结构化锚点（catalog 资源条目，保持 component JSON 严格合规）
        const JsonValue* anchors = res.find("anchors");
        if (anchors != nullptr && anchors->isArray()) {
            std::set<std::string> names;
            for (const auto& a : anchors->asArray()) {
                if (!a.isObject()) continue;
                const JsonValue* nv = a.find("name");
                const JsonValue* xv = a.find("x");
                const JsonValue* yv = a.find("y");
                const JsonValue* dv = a.find("direction");
                const JsonValue* pv2 = a.find("purpose");
                if (nv == nullptr || !nv->isString() || nv->asString().empty()) continue;
                if (xv == nullptr || !xv->isNumber() || yv == nullptr || !yv->isNumber()) continue;
                const double x = xv->asNumber();
                const double y = yv->asNumber();
                if (x < 0.0 || x > 1.0 || y < 0.0 || y > 1.0) continue;
                const std::string dir = dv != nullptr && dv->isString() ? dv->asString() : "";
                const std::string purpose = pv2 != nullptr && pv2->isString() ? pv2->asString() : "";
                if (!isDirection(dir) || !isPurpose(purpose)) continue;
                if (!names.insert(nv->asString()).second) continue;  // 名称唯一
                AssetAnchor anchor;
                anchor.name = nv->asString();
                anchor.x = x;
                anchor.y = y;
                anchor.direction = dir;
                anchor.purpose = purpose;
                e.anchors.push_back(std::move(anchor));
            }
        }

        // 受控状态维度
        const JsonValue* states = res.find("supportedStates");
        if (states != nullptr && states->isArray()) {
            for (const auto& s : states->asArray()) {
                if (s.isString() && !s.asString().empty()) e.supportedStates.push_back(s.asString());
            }
        }

        entries.emplace(path, std::move(e));
    }

    // 6b. failOnUnlistedFile：包内全部普通文件必须登记（catalog.json / README.md 豁免）
    if (options.failOnUnlistedFile) {
        std::set<std::string> onDisk;
        for (const auto& f : source.listFiles()) {
            if (f == "catalog.json" || f == "README.md") continue;
            onDisk.insert(f);
        }
        std::set<std::string> declared;
        for (const auto& [p, e] : entries) {
            (void)e;
            declared.insert(p);
        }
        if (onDisk != declared) {
            std::string missing;
            for (const auto& f : onDisk) {
                if (declared.find(f) == declared.end()) {
                    if (!missing.empty()) missing += ", ";
                    missing += f;
                }
            }
            std::string unlisted;
            for (const auto& p : declared) {
                if (onDisk.find(p) == onDisk.end()) {
                    if (!unlisted.empty()) unlisted += ", ";
                    unlisted += p;
                }
            }
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json: resource inventory mismatch between catalog and package files"
                            + (missing.empty() ? "" : " (unlisted: " + missing + ")")
                            + (unlisted.empty() ? "" : " (missing: " + unlisted + ")"));
        }
    }

    // 7. 逐资源加载、校验字节、摘要、JSON 合法性，构造投影
    std::map<std::string, AssetProjection> assetMap;
    std::map<std::string, std::string> identityDigests;  // id|version -> digest
    Sha256 packageHasher;

    for (const auto& [path, e] : entries) {
        auto bytes = source.readFile(path);
        if (!bytes.has_value()) {
            return fail(AssetLoadState::Missing, AssetLoadErrorCode::Missing,
                        "missing package resource: " + path);
        }
        // 先校验内容摘要（内容篡改优先于字节数），再校验字节数。
        const std::string contentDigest = Sha256::hexDigestOf(*bytes);
        if (options.requireDigest && contentDigest != e.sha256) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "content digest mismatch for " + path);
        }
        if (static_cast<std::int64_t>(bytes->size()) != e.bytes) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        "catalog.json:resources: byte-size mismatch for " + path + " (declared "
                            + std::to_string(e.bytes) + ", actual " + std::to_string(bytes->size())
                            + ")");
        }

        packageHasher.update(path);
        packageHasher.update(std::string{"\0", 1});
        packageHasher.update(contentDigest);
        packageHasher.update(std::string{"\n"});

        const bool isDefinition = (e.kind == AssetKind::Component || e.kind == AssetKind::Kit
                                   || e.kind == AssetKind::Template);
        if (!isDefinition) {
            // resource（QML/SVG/PNG）：不解析 JSON，直接登记
            AssetProjection p;
            p.id = path;
            p.version = std::string(packageVersion);
            p.kind = e.kind;
            p.readOnly = true;
            p.offline = true;
            p.compatible = true;
            p.contentDigest = contentDigest;
            p.loadState = AssetLoadState::Ready;
            p.errorCode = AssetLoadErrorCode::None;
            assetMap[path] = std::move(p);
            continue;
        }

        JsonValue doc;
        try {
            doc = parseJson(*bytes);
        } catch (const std::exception& ex) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        path + ": " + ex.what());
        }
        if (!doc.isObject()) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        path + ": top-level JSON value must be an object");
        }

        AssetProjection p;
        p.kind = e.kind;
        p.contentDigest = contentDigest;
        p.readOnly = true;
        p.offline = true;
        p.compatible = true;
        p.loadState = AssetLoadState::Ready;
        p.errorCode = AssetLoadErrorCode::None;

        auto needStr = [&](const char* key, std::string* out) -> bool {
            const JsonValue* v = doc.find(key);
            if (v == nullptr || !v->isString() || v->asString().empty()) return false;
            *out = v->asString();
            return true;
        };
        if (!needStr("id", &p.id) || !needStr("version", &p.version)) {
            return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                        path + ": asset definition missing 'id'/'version'");
        }

        // 仅 Component 需要 type/category/runtimeEntryUri（符合 component.schema.json）
        if (e.kind == AssetKind::Component) {
            if (!needStr("type", &p.type) || !needStr("category", &p.category)
                || !needStr("runtimeEntryUri", &p.runtimeEntryUri)) {
                return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                            path + ": component missing required type/category/runtimeEntryUri");
            }
        } else {
            // Kit/Template 不得携带 Component 专属字段（type/category/runtimeEntryUri），
            // 用于捕获「resource kind 与内容不一致」。
            if (doc.find("type") != nullptr || doc.find("category") != nullptr
                || doc.find("runtimeEntryUri") != nullptr) {
                return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                            path + ": resource kind mismatch (declared "
                                + std::string(huayan::application::assets::toString(e.kind).data())
                                + " but JSON carries component-only fields)");
            }
        }

        // designerEntryUri：Component 必填；scheme 仅允许受控 qrc:/。
        // 若入口指向本包前缀（qrc:/assets/primitives/industrial-assets/），
        // 必须指向同包已登记且为 resource kind 的条目；
        // 指向共享 Designer/Runtime 基础设施（qrc:/designer/... 等）的受控
        // 入口仅校验 scheme，作为包外受控共享入口接受。
        if (e.kind == AssetKind::Component) {
            if (!needStr("designerEntryUri", &p.designerEntryUri)) {
                return fail(AssetLoadState::Corrupt, AssetLoadErrorCode::Corrupt,
                            path + ": component missing designerEntryUri");
            }
            if (p.designerEntryUri.rfind("qrc:/", 0) != 0) {
                return fail(AssetLoadState::UnsupportedEntry, AssetLoadErrorCode::UnsupportedEntry,
                            path + ": designerEntryUri must use qrc:/ scheme");
            }
            // 包前缀（qrc 全路径）。catalog 资源 path 为包内相对路径，
            // 因此把 qrc 全路径中该前缀去掉后得到包内相对路径再匹配登记条目。
            constexpr std::string_view kPackagePrefix = "qrc:/assets/primitives/industrial-assets/";
            if (p.designerEntryUri.rfind(kPackagePrefix.data(), 0, kPackagePrefix.size()) == 0) {
                std::string entryRel = p.designerEntryUri.substr(kPackagePrefix.size());
                while (!entryRel.empty() && entryRel.front() == '/') entryRel.erase(entryRel.begin());
                auto it = entries.find(entryRel);
                if (it == entries.end()) {
                    return fail(AssetLoadState::Error, AssetLoadErrorCode::InvalidEntry,
                                path + ": designerEntryUri not registered: " + p.designerEntryUri);
                }
                if (it->second.kind != AssetKind::Resource) {
                    return fail(AssetLoadState::Error, AssetLoadErrorCode::InvalidEntry,
                                path + ": designerEntryUri must point to a resource-kind entry: "
                                    + p.designerEntryUri);
                }
            }
        } else {
            p.designerEntryUri = "qrc:/" + path;
        }

        const JsonValue* ds = doc.find("defaultSize");
        if (ds != nullptr && ds->isObject()) {
            const JsonValue* w = ds->find("width");
            const JsonValue* h = ds->find("height");
            if (w != nullptr && w->isNumber()) p.defaultWidth = static_cast<std::int32_t>(w->asNumber());
            if (h != nullptr && h->isNumber()) p.defaultHeight = static_cast<std::int32_t>(h->asNumber());
        }

        // 锚点与受控状态维度来自 catalog 资源条目（保持 component JSON 严格合规）
        p.anchors = e.anchors;
        p.supportedStates = e.supportedStates;

        // 重复身份：相同内容重复必须失败，不同内容重复也必须失败
        const std::string identity = p.id + "|" + p.version;
        auto dup = identityDigests.find(identity);
        if (dup != identityDigests.end()) {
            return fail(AssetLoadState::Error, AssetLoadErrorCode::DuplicateIdentity,
                        dup->second == contentDigest ? "duplicate asset identity " + identity
                                                     : "conflicting content for duplicate asset identity "
                                                           + identity);
        }
        identityDigests.emplace(identity, contentDigest);
        assetMap.emplace(identity, std::move(p));
    }

    pkg.packageDigest = packageHasher.hexDigest();
    pkg.assets = std::move(assetMap);
    pkg.loadState = AssetLoadState::Ready;
    pkg.errorCode = AssetLoadErrorCode::None;
    return pkg;
}

}  // namespace huayan::infrastructure::assets
