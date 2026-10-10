// #960：LegacyProjectV0 / 历史 Qt wrapper → canonical ProjectDocument 单向转换器实现。
//
// 冻结依据见 LegacyProjectConverter.h 文件头。实现约束：
//   * 标准 C++ + 仓库既有 RapidJSON，零 Qt 依赖；
//   * 每个 legacy 事实要么落到已授权 canonical 落点，要么以稳定 path+reason 失败；
//   * 身份/引用迁移严格走 IdentityMap，无 slug/hash/静默替换；
//   * 输出经 canonical writer/reader（ProjectRepository）往返验证后才算转换成功。

#include <huayan/infrastructure/engineering/LegacyProjectConverter.h>

#include <huayan/domain/engineering/CanonicalId.h>
#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <rapidjson/document.h>
#include <rapidjson/stringbuffer.h>
#include <rapidjson/writer.h>

#include <algorithm>
#include <array>
#include <cstddef>
#include <exception>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace huayan::infrastructure::engineering {
namespace {

using ::huayan::domain::engineering::generateCanonicalId;
using ::huayan::domain::engineering::isCanonicalId;

using RJValue = rapidjson::Value;
using RJAlloc = rapidjson::Document::AllocatorType;

// ── 稳定失败分类（机器判别用，禁止自由文本化）──────────────────────────
constexpr const char* kRJson = "malformed-json";
constexpr const char* kRRoot = "root-not-object";
constexpr const char* kRShape = "shape-mismatch";
constexpr const char* kRMissingProject = "missing-legacy-project";
constexpr const char* kRWrapperField = "unsupported-wrapper-field";
constexpr const char* kRLegacyField = "unsupported-legacy-field";
constexpr const char* kRMissingField = "missing-required-legacy-field";
constexpr const char* kRFieldType = "invalid-field-type";
constexpr const char* kRIdentity = "invalid-identity";
constexpr const char* kRRemapRequired = "identity-remap-required";
constexpr const char* kRRemapTarget = "invalid-identity-remap-target";
// #960 Round-4（5597901515）：IdentityMap 完整性 —— 单值 source、单源 target、
// 页面身份闭包内不得出现最终身份碰撞。三者均确定性失败，绝不静默取首个匹配。
constexpr const char* kRIdentityMapDuplicate = "duplicate-identity-map-source";
constexpr const char* kRIdentityMapTargetCollision = "identity-map-target-collision";
constexpr const char* kRPageIdentityCollision = "page-identity-collision";
constexpr const char* kRUnmappedRef = "unmapped-owned-reference";
constexpr const char* kRPageId = "page-missing-id";
constexpr const char* kRSchemaVersion = "unsupported-legacy-schema-version";
constexpr const char* kRDeploymentFact = "non-default-deployment-fact";
constexpr const char* kRWrapperFact = "non-empty-wrapper-fact";
constexpr const char* kRAmbiguousDeployment = "ambiguous-deployment-alias";
constexpr const char* kRAmbiguousTrend = "ambiguous-trend-config-alias";
constexpr const char* kRCommitFacts = "missing-migration-commit-facts";
constexpr const char* kRCanonical = "canonical-validation-failed";
constexpr const char* kRCanonicalWrite = "canonical-serialization-failed";
constexpr const char* kRRoundTrip = "canonical-roundtrip-mismatch";

// ── 受支持的 legacy producer schemaVersion（冻结集合，见 5594749325 §1）──
constexpr std::array<const char*, 4> kSupportedLegacySchemaVersions{"1.0", "1.0.0", "1.1", "1.2"};

// ── 兼容矩阵（exhaustive：source path → 分类 → 落点 → 重写规则）────────
constexpr std::array<LegacyFieldRule, 26> kMatrix{{
    // bare LegacyProjectV0 根字段（映射冻结于 5584296063 §1）
    {"schemaVersion", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Provenance,
     "content.provenance", "none", true},
    {"projectId", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Identity,
     "metadata.id", "REMAP_WITH_IDENTITY_MAP | IDENTITY_PRESERVED", true},
    {"name", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::MetadataName,
     "metadata.name", "none", true},
    {"entryPageId", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Presentation,
     "content.presentation", "IdentityMap(page) rewrite; unmapped -> fail-closed", true},
    {"designResolution", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Presentation,
     "content.presentation", "none", true},
    {"pages", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Presentation,
     "content.presentation", "IdentityMap(page) rewrite per item id", true},
    {"theme", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Presentation,
     "content.presentation", "none", true},
    {"tags", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Data,
     "content.data", "none", false},
    {"dataSources", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Data,
     "content.data", "none", false},
    {"alarmRules", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Monitoring,
     "content.monitoring", "none", false},
    {"trendConfig", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Monitoring,
     "content.monitoring", "normalized as trendConfigs; trendConfig+trendConfigs -> ambiguity", false},
    // 真实 producer 兼容字段（冻结于 5594749325 §2）
    {"description", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::MetadataDescription,
     "metadata.description", "none", false},
    {"author", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Provenance,
     "content.provenance (non-authoritative)", "never metadata.createdBy", false},
    {"createdAt", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Provenance,
     "content.provenance (non-authoritative)", "never metadata.createdAt", false},
    {"modifiedAt", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Provenance,
     "content.provenance (non-authoritative)", "never metadata.updatedAt", false},
    {"version", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Provenance,
     "content.provenance (non-authoritative)", "never metadata.version", false},
    {"trendConfigs", LegacySourceShape::BareLegacyProjectV0, LegacyFieldClass::Monitoring,
     "content.monitoring", "historical Designer alias of trendConfig; dual -> ambiguity", false},

    // 历史 Qt wrapper 字段（嵌套 project 递归按 bare 规则处理）
    {"project", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::NestedProject,
     "content.* (nested legacy root)", "recurse bare rules", true},
    {"documentVersion", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Provenance,
     "content.provenance", "none", false},
    {"documentType", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Provenance,
     "content.provenance", "none", false},
    {"storageFormat", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Provenance,
     "content.provenance", "none", false},

    // wrapper 其余已知事实：无已授权无损落点 → 确定性失败（绝不静默丢弃）
    {"deploymentProfile", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Normalized,
     "content.provenance (normalized)", "default-only; non-default -> non-default-deployment-fact",
     false},
    {"deployment", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Normalized,
     "content.provenance (normalized)", "historical alias; dual alias -> ambiguity failure", false},
    {"metadata", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Normalized,
     "content.provenance.source.wrapperMetadata (non-authoritative)",
     "object only; lossless preservation; empty -> structural default", false},
    {"fbTypes", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Normalized,
     "extensions['legacy.fbTypes'] (transparent)", "non-empty -> transparent preservation (B)", false},
    {"deviceModel", LegacySourceShape::HistoricalQtWrapper, LegacyFieldClass::Normalized,
     "extensions['legacy.deviceModel'] (transparent)", "non-empty -> transparent preservation (B)", false},
}};

std::string toText(const RJValue& v)
{
    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
    v.Accept(w);
    return std::string(buf.GetString(), buf.GetSize());
}

const LegacyFieldRule* findRule(LegacySourceShape shape, const std::string& path)
{
    for (const auto& rule : kMatrix) {
        if (rule.shape == shape && path == rule.path) return &rule;
    }
    return nullptr;
}

/// #960 Round-4（5597901515）：IdentityMap 完整性校验（fail-closed）。
///
/// * 同一 `(sourceId, targetKind)` 出现多条 → `duplicate-identity-map-source`
///   （映射必须单值，绝不"取首个匹配"）；
/// * 同一 `targetId` 被多个源条目声明 → `identity-map-target-collision`
///   （canonical 目标必须单源，含 project 映射的单源/单目标完整性）。
[[nodiscard]] bool validateIdentityMap(const std::vector<LegacyIdentityMapping>& map,
                                      LegacyConversionDiagnostic& out)
{
    for (std::size_t i = 0; i < map.size(); ++i) {
        for (std::size_t j = i + 1; j < map.size(); ++j) {
            const LegacyIdentityMapping& a = map[i];
            const LegacyIdentityMapping& b = map[j];
            if (a.sourceId == b.sourceId && a.targetKind == b.targetKind) {
                out = LegacyConversionDiagnostic{
                    "identityMap", kRIdentityMapDuplicate,
                    "duplicate IdentityMap entry for the same (sourceId, targetKind); "
                    "mapping must be single-valued and must not be resolved by first match",
                    a.sourceId};
                return false;
            }
            if (a.targetId == b.targetId) {
                out = LegacyConversionDiagnostic{
                    "identityMap", kRIdentityMapTargetCollision,
                    "the same canonical target is claimed by more than one source entry; "
                    "targets must be single-source (project mapping integrity)",
                    a.targetId};
                return false;
            }
        }
    }
    return true;
}

const LegacyIdentityMapping* findMapping(
    const std::vector<LegacyIdentityMapping>& map,
    const std::string& sourceId,
    const std::string& kind)
{
    for (const auto& m : map) {
        if (m.targetKind == kind && m.sourceId == sourceId) return &m;
    }
    return nullptr;
}

bool isNonEmptyString(const RJValue& parent, const char* key)
{
    return parent.HasMember(key) && parent[key].IsString()
        && parent[key].GetStringLength() > 0;
}

std::string asString(const RJValue& v)
{
    return std::string(v.GetString(), v.GetStringLength());
}

/// 结构性默认 deployment：mode=single 且所有环境/部署字段为空（C++ writer 默认写出形态）。
bool isStructuralDefaultDeployment(const RJValue& v)
{
    const char* kFields[] = {"mqtt_broker", "backend_image", "data_dir", "log_dir"};
    const char* mode = nullptr;
    if (v.HasMember("mode")) {
        if (!v["mode"].IsString()) return false;
        mode = v["mode"].GetString();
    }
    if (mode != nullptr && std::string_view(mode) != "single") return false;
    for (const char* field : kFields) {
        if (!v.HasMember(field)) continue;
        if (!v[field].IsString()) return false;
        if (v[field].GetStringLength() != 0) return false;
    }
    return true;
}

}  // namespace

std::span<const LegacyFieldRule> legacyCompatibilityMatrix() noexcept
{
    return std::span<const LegacyFieldRule>(kMatrix.data(), kMatrix.size());
}

std::span<const char* const> LegacyProjectConverter::supportedSchemaVersions() noexcept
{
    return std::span<const char* const>(kSupportedLegacySchemaVersions.data(),
                                        kSupportedLegacySchemaVersions.size());
}

std::string_view LegacyProjectConverter::shapeName(LegacySourceShape shape) noexcept
{
    return shape == LegacySourceShape::HistoricalQtWrapper
        ? "historical-qt-wrapper"
        : "bare-legacy-project-v0";
}

LegacyConversionResult LegacyProjectConverter::convert(
    std::string_view legacyJson, const LegacyConversionRequest& request)
{
    LegacyConversionResult result;
    auto reject = [&result](const char* path, const char* reason,
                            std::string detail, std::string sourceId = std::string{}) {
        result.status = LegacyConversionStatus::Rejected;
        result.diagnostics.push_back(
            LegacyConversionDiagnostic{path, reason, std::move(detail), std::move(sourceId)});
    };

    // ── 0. 迁移修订事实（REQUIRED；不得隐式补默认值）───────────────────
    if (request.committedAt.empty() || request.committedBy.empty()) {
        reject("revision", kRCommitFacts,
               "migration revision requires explicit committedAt and committedBy");
        return result;
    }

    // ── 0b. IdentityMap 完整性（#960 Round-4，fail-closed）──────────────
    {
        LegacyConversionDiagnostic integrityDiag;
        if (!validateIdentityMap(request.identityMap, integrityDiag)) {
            reject(integrityDiag.path.c_str(), integrityDiag.reason.c_str(),
                   integrityDiag.detail, integrityDiag.sourceIdentity);
            return result;
        }
    }

    // ── 1. 有界解析（RapidJSON；malformed → 稳定失败）──────────────────
    rapidjson::Document d;
    d.Parse(legacyJson.data(), legacyJson.size());
    if (d.HasParseError() || !d.IsObject()) {
        reject("$", d.HasParseError() ? kRJson : kRRoot,
               "legacy input must be a well-formed JSON object");
        return result;
    }

    // ── 2. 来源形状必须与显式分类一致（转换器不猜测）────────────────────
    const bool hasNestedProject = d.HasMember("project");
    if (request.shape == LegacySourceShape::BareLegacyProjectV0 && hasNestedProject) {
        reject("$", kRShape,
               "root carries historical wrapper key 'project' but request classified it as "
               "bare LegacyProjectV0");
        return result;
    }
    if (request.shape == LegacySourceShape::HistoricalQtWrapper && !hasNestedProject) {
        reject("project", kRMissingProject,
               "historical Qt wrapper requires an object member 'project'");
        return result;
    }

    const RJValue* root = &d;
    if (request.shape == LegacySourceShape::HistoricalQtWrapper) {
        if (!d["project"].IsObject()) {
            reject("project", kRFieldType, "wrapper member 'project' must be an object");
            return result;
        }
        root = &d["project"];
    }

    // ── 3. wrapper 事实分类：结构性默认可归一化，非默认事实 fail-closed ───
    //    真实 C++ writer 恒定写出 deploymentProfile + metadata，故“仅存在”
    //    不能使历史 wrapper 不可转换；但任何非结构性默认值仍无授权落点。
    std::vector<std::pair<std::string, std::string>> wrapperProvenance;
    std::vector<std::pair<std::string, std::string>> normalizedFacts;  // {source path, rule}
    const RJValue* wrapperMetadata = nullptr;  // 非权威来源 provenance 保留（R3-4）
    std::map<std::string, std::string> preservedExtensions;  // #2972 B：fbTypes/deviceModel 透明保留
    if (request.shape == LegacySourceShape::HistoricalQtWrapper) {
        // 3a. deployment 别名互斥检查（先于归一化）
        if (d.HasMember("deployment") && d.HasMember("deploymentProfile")) {
            reject("deployment", kRAmbiguousDeployment,
                   "historical alias 'deployment' and 'deploymentProfile' both present; "
                   "ambiguous deployment fact");
            return result;
        }

        for (auto it = d.MemberBegin(); it != d.MemberEnd(); ++it) {
            const std::string key = asString(it->name);
            if (key == "project") continue;
            const LegacyFieldRule* rule =
                findRule(LegacySourceShape::HistoricalQtWrapper, key);
            if (rule == nullptr) {
                reject(key.c_str(), kRWrapperField,
                       "historical wrapper field has no authorized lossless canonical target");
                return result;
            }

            if (rule->klass == LegacyFieldClass::Provenance) {
                if (!it->value.IsString()) {
                    reject(key.c_str(), kRFieldType,
                           std::string("historical wrapper field must be a string: ") + key);
                    return result;
                }
                wrapperProvenance.emplace_back(key, asString(it->value));
                continue;
            }

            if (rule->klass != LegacyFieldClass::Normalized) {
                reject(key.c_str(), kRWrapperField,
                       std::string("historical wrapper field classified unsupported: ") + key);
                return result;
            }

            // 结构性默认归一化（provenance 留痕，非静默丢失）
            if (key == "deploymentProfile" || key == "deployment") {
                if (!it->value.IsObject()) {
                    reject(key.c_str(), kRFieldType,
                           std::string("deployment fact must be an object: ") + key);
                    return result;
                }
                if (!isStructuralDefaultDeployment(it->value)) {
                    reject(key.c_str(), kRDeploymentFact,
                           "non-default deployment fact is environment/deployment-domain owned; "
                           "a separate deployment migration is required and it must not be "
                           "placed into ProjectDocument releaseConfig/provenance as "
                           "authoritative behavior");
                    return result;
                }
                normalizedFacts.emplace_back(key, "structural-default-deployment-profile");
                continue;
            }

            // wrapper metadata：完整 JSON 无损保留到非权威来源 provenance（R3-4）
            if (key == "metadata") {
                if (!it->value.IsObject()) {
                    reject("metadata", kRFieldType,
                           "wrapper metadata must be a JSON object to be preserved as "
                           "non-authoritative source provenance");
                    return result;
                }
                if (it->value.ObjectEmpty()) {
                    normalizedFacts.emplace_back(key, "empty-structural-default");
                } else {
                    wrapperMetadata = &it->value;
                    normalizedFacts.emplace_back(key, "preserved-non-authoritative");
                }
                continue;
            }

            // #2972 方案 B：fbTypes / deviceModel 非空 → 透明保留进 extensions，
            // 不再 fail-closed（IEC61499 退出主线，旧代码专项治理，见 ADR-HY-010）。
            if (key == "fbTypes" || key == "deviceModel") {
                if (!it->value.IsObject() && !it->value.IsArray()) {
                    reject(key.c_str(), kRFieldType,
                           std::string("wrapper fact must be an object or array: ") + key);
                    return result;
                }
                const bool neutral = (it->value.IsObject() && it->value.ObjectEmpty())
                    || (it->value.IsArray() && it->value.Empty());
                if (neutral) {
                    normalizedFacts.emplace_back(key, "empty-structural-default");
                } else {
                    preservedExtensions["legacy." + key] = toText(it->value);
                    normalizedFacts.emplace_back(key, "preserved-extension-transparent");
                }
                continue;
            }

            // 其余 Normalized 字段：仅缺失/空为中性，非空仍 fail-closed
            if (!it->value.IsObject() && !it->value.IsArray()) {
                reject(key.c_str(), kRFieldType,
                       std::string("wrapper fact must be an object or array: ") + key);
                return result;
            }
            const bool neutral = (it->value.IsObject() && it->value.ObjectEmpty())
                || (it->value.IsArray() && it->value.Empty());
            if (!neutral) {
                reject(key.c_str(), kRWrapperFact,
                       std::string("non-empty wrapper fact has no authorized lossless "
                                   "canonical owner: ") + key);
                return result;
            }
            normalizedFacts.emplace_back(key, "empty-structural-default");
        }
    }

    // ── 4. legacy 根字段逐项分类（未知字段 → 失败，不静默丢弃）───────────
    for (auto it = root->MemberBegin(); it != root->MemberEnd(); ++it) {
        const std::string key = asString(it->name);
        const LegacyFieldRule* rule = findRule(LegacySourceShape::BareLegacyProjectV0, key);
        if (rule == nullptr) {
            reject(key.c_str(), kRLegacyField,
                   "legacy root field has no authorized canonical owner: " + key);
            return result;
        }
    }
    for (const auto& rule : kMatrix) {
        if (rule.shape != LegacySourceShape::BareLegacyProjectV0 || !rule.required) continue;
        // theme 的必填性是版本相关的（R3-2：1.0 允许缺失并归一化），在 §5 按版本判定。
        if (std::string_view(rule.path) == "theme") continue;
        if (!root->HasMember(rule.path)) {
            reject(rule.path, kRMissingField,
                   "legacy root missing required field: " + std::string(rule.path));
            return result;
        }
    }

    // ── 5. 字段类型与取值约束（确定性）──────────────────────────────────
    if (!isNonEmptyString(*root, "schemaVersion")) {
        reject("schemaVersion", kRFieldType, "schemaVersion must be a non-empty string");
        return result;
    }
    const std::string legacySchemaVersion = asString((*root)["schemaVersion"]);
    bool supportedVersion = false;
    for (const char* v : kSupportedLegacySchemaVersions) {
        if (legacySchemaVersion == v) { supportedVersion = true; break; }
    }
    if (!supportedVersion) {
        reject("schemaVersion", kRSchemaVersion,
               "unsupported legacy schemaVersion: " + legacySchemaVersion);
        return result;
    }
    if (!isNonEmptyString(*root, "name")) {
        reject("name", kRFieldType, "name must be a non-empty string");
        return result;
    }
    if (!isNonEmptyString(*root, "entryPageId")) {
        reject("entryPageId", kRFieldType, "entryPageId must be a non-empty string");
        return result;
    }
    if (!root->HasMember("designResolution") || !(*root)["designResolution"].IsObject()
        || !(*root)["designResolution"].HasMember("width")
        || !(*root)["designResolution"]["width"].IsInt()
        || !(*root)["designResolution"].HasMember("height")
        || !(*root)["designResolution"]["height"].IsInt()
        || (*root)["designResolution"]["width"].GetInt() < 1
        || (*root)["designResolution"]["height"].GetInt() < 1) {
        reject("designResolution", kRFieldType,
               "designResolution must be an object with positive integer width/height");
        return result;
    }
    // R3-2：仅对已证明的 legacy 1.0 形态（无 theme，Qt ProjectModel 归一为空 map）
    // 做确定性归一化并入 provenance；不得推广为任意缺失字段豁免。
    const bool themeDefaulted = legacySchemaVersion == "1.0" && !root->HasMember("theme");
    if (themeDefaulted) {
        normalizedFacts.emplace_back("theme", "legacy-1.0-default-empty-theme");
    } else if (!root->HasMember("theme") || !(*root)["theme"].IsObject()) {
        reject("theme", kRFieldType, "theme must be an object");
        return result;
    }
    if (!root->HasMember("pages") || !(*root)["pages"].IsArray()) {
        reject("pages", kRFieldType, "pages must be an array");
        return result;
    }
    for (const char* key : {"tags", "dataSources", "alarmRules", "trendConfig", "trendConfigs"}) {
        if (root->HasMember(key) && !(*root)[key].IsArray()) {
            reject(key, kRFieldType, std::string("legacy field must be an array: ") + key);
            return result;
        }
    }
    // 历史 Designer 别名 trendConfigs 与 trendConfig 互斥（不得合并/猜测）
    if (root->HasMember("trendConfig") && root->HasMember("trendConfigs")) {
        reject("trendConfig", kRAmbiguousTrend,
               "both 'trendConfig' and historical alias 'trendConfigs' present; "
               "ambiguous monitoring trend list");
        return result;
    }
    // 真实 producer 可选字段（描述进入 metadata；其余仅作非权威来源事实）
    for (const char* key : {"description", "author", "createdAt", "modifiedAt", "version"}) {
        if (root->HasMember(key) && !(*root)[key].IsString()) {
            reject(key, kRFieldType, std::string("legacy field must be a string: ") + key);
            return result;
        }
    }

    // ── 6. 身份迁移（fail-closed；无 slug/hash/静默替换）────────────────
    if (!(*root).HasMember("projectId") || !(*root)["projectId"].IsString()) {
        reject("projectId", kRIdentity, "projectId must be a string");
        return result;
    }
    const std::string legacyProjectId = asString((*root)["projectId"]);
    if (legacyProjectId.empty()) {
        reject("projectId", kRIdentity, "projectId must not be empty", legacyProjectId);
        return result;
    }

    std::string targetProjectId;
    std::string identityPolicy;
    if (isCanonicalId(legacyProjectId)) {
        // 已是 canonical CanonicalId：仅在无冲突/无所有权违反时保留。
        targetProjectId = legacyProjectId;
        identityPolicy = "IDENTITY_PRESERVED";
        result.appliedIdentityMap.push_back(
            LegacyIdentityMapping{legacyProjectId, targetProjectId, "project"});
    } else {
        const LegacyIdentityMapping* m =
            findMapping(request.identityMap, legacyProjectId, "project");
        if (m == nullptr) {
            reject("projectId", kRRemapRequired,
                   "legacy projectId is not a canonical id and no authorized "
                   "REMAP_WITH_IDENTITY_MAP entry was supplied; refusing to slug/hash/coerce",
                   legacyProjectId);
            return result;
        }
        if (!isCanonicalId(m->targetId)) {
            reject("projectId", kRRemapTarget,
                   "IdentityMap target for legacy projectId is not a canonical id",
                   legacyProjectId);
            return result;
        }
        targetProjectId = m->targetId;
        identityPolicy = "REMAP_WITH_IDENTITY_MAP";
        result.appliedIdentityMap.push_back(*m);
    }

    // ── 7. owned reference（page id / entryPageId）经同一 IdentityMap 重写 ──
    RJValue pagesCopy(rapidjson::kArrayType);
    std::vector<std::string> mappedPageIds;
    for (const auto& page : (*root)["pages"].GetArray()) {
        if (!page.IsObject() || !page.HasMember("id") || !page["id"].IsString()
            || page["id"].GetStringLength() == 0) {
            reject("pages[]", kRPageId, "each page must carry a non-empty string id");
            return result;
        }
        const std::string pageId = asString(page["id"]);
        std::string finalPageId = pageId;
        if (isCanonicalId(pageId)) {
            // canonical page id 可直接保留（TD-04 project-owned Instance Identity）
        } else {
            const LegacyIdentityMapping* m =
                findMapping(request.identityMap, pageId, "page");
            if (m == nullptr) {
                reject("pages[].id", kRRemapRequired,
                       "page id is not a canonical id and no explicit page IdentityMap entry "
                       "was supplied; name/path/string-presence fallback is forbidden",
                       pageId);
                return result;
            }
            if (!isCanonicalId(m->targetId)) {
                reject("pages[].id", kRRemapTarget,
                       "IdentityMap target for page id is not a canonical id", pageId);
                return result;
            }
            finalPageId = m->targetId;
            result.appliedIdentityMap.push_back(*m);
        }
        // Round-4：最终页面身份闭包内不得碰撞（两个 source 映射到同一 page 身份，
        // 或 legacy page id 本身重复且已 canonical）。确定性失败，不静默去重。
        if (std::find(mappedPageIds.begin(), mappedPageIds.end(), finalPageId)
            != mappedPageIds.end()) {
            reject("pages[].id", kRPageIdentityCollision,
                   "two owned pages resolve to the same canonical page identity",
                   finalPageId);
            return result;
        }
        RJValue pageCopy(rapidjson::kObjectType);
        pageCopy.CopyFrom(page, d.GetAllocator());
        pageCopy["id"] = RJValue(finalPageId.c_str(), d.GetAllocator());
        pagesCopy.PushBack(std::move(pageCopy), d.GetAllocator());
        mappedPageIds.push_back(finalPageId);
    }

    std::string entryPageId = asString((*root)["entryPageId"]);
    if (isCanonicalId(entryPageId)) {
        // 已是 canonical：直接经 owned pages 校验
    } else if (const LegacyIdentityMapping* m =
                   findMapping(request.identityMap, entryPageId, "page")) {
        entryPageId = m->targetId;
    } else {
        reject("entryPageId", kRUnmappedRef,
               "entryPageId is neither canonical nor resolvable through the page IdentityMap",
               entryPageId);
        return result;
    }
    if (std::find(mappedPageIds.begin(), mappedPageIds.end(), entryPageId)
        == mappedPageIds.end()) {
        reject("entryPageId", kRUnmappedRef,
               "entryPageId has no deterministic IdentityMap target among owned pages",
               entryPageId);
        return result;
    }

    // ── 8. 组装 canonical ProjectDocument（无第二根、无双写）─────────────
    ::huayan::domain::engineering::ProjectDocument doc;
    doc.extensions = std::move(preservedExtensions);  // #2972 B：fbTypes/deviceModel 透明保留
    doc.schemaVersion = "1.0.0";
    doc.metadata.id.value = targetProjectId;
    doc.metadata.name = asString((*root)["name"]);
    if (root->HasMember("description"))
        doc.metadata.description = asString((*root)["description"]);

    doc.revision.revisionId = generateCanonicalId();
    doc.revision.sequence = 0;
    doc.revision.committedAt = request.committedAt;
    doc.revision.committedBy = request.committedBy;
    doc.revision.changeSummary =
        std::string("legacy migration: ") + std::string(shapeName(request.shape))
        + " -> canonical ProjectDocument 1.0.0";

    {
        rapidjson::Document pres(rapidjson::kObjectType);
        RJAlloc& a = pres.GetAllocator();
        pres.AddMember("entryPageId", RJValue(entryPageId.c_str(), a), a);
        pres.AddMember("designResolution",
                       RJValue().CopyFrom((*root)["designResolution"], a), a);
        pres.AddMember("pages", RJValue().CopyFrom(pagesCopy, a), a);
        if (themeDefaulted) {
            RJValue emptyTheme(rapidjson::kObjectType);
            pres.AddMember("theme", emptyTheme, a);
        } else {
            pres.AddMember("theme", RJValue().CopyFrom((*root)["theme"], a), a);
        }
        doc.content.presentation = toText(pres);
    }
    {
        rapidjson::Document dat(rapidjson::kObjectType);
        RJAlloc& a = dat.GetAllocator();
        if (root->HasMember("tags"))
            dat.AddMember("tags", RJValue().CopyFrom((*root)["tags"], a), a);
        if (root->HasMember("dataSources"))
            dat.AddMember("dataSources", RJValue().CopyFrom((*root)["dataSources"], a), a);
        doc.content.data = toText(dat);
    }
    {
        rapidjson::Document mon(rapidjson::kObjectType);
        RJAlloc& a = mon.GetAllocator();
        if (root->HasMember("alarmRules"))
            mon.AddMember("alarmRules", RJValue().CopyFrom((*root)["alarmRules"], a), a);
        // canonical 监测趋势列表统一为单一归一化表示（trendConfig 或历史别名 trendConfigs）
        if (root->HasMember("trendConfig"))
            mon.AddMember("trendConfigs", RJValue().CopyFrom((*root)["trendConfig"], a), a);
        else if (root->HasMember("trendConfigs"))
            mon.AddMember("trendConfigs", RJValue().CopyFrom((*root)["trendConfigs"], a), a);
        doc.content.monitoring = toText(mon);
    }
    {
        // provenance：来源/迁移追踪唯一落点（不得新增 ad-hoc schema 字段/根）。
        rapidjson::Document prov(rapidjson::kObjectType);
        RJAlloc& a = prov.GetAllocator();

        RJValue src(rapidjson::kObjectType);
        const std::string shape = std::string(shapeName(request.shape));
        src.AddMember("shape", RJValue(shape.c_str(), a), a);
        src.AddMember("legacySchemaVersion", RJValue(legacySchemaVersion.c_str(), a), a);
        for (const auto& [key, value] : wrapperProvenance)
            src.AddMember(RJValue(key.c_str(), a), RJValue(value.c_str(), a), a);

        // 非权威 legacy 来源事实（不得成为 canonical metadata.createdBy/createdAt/
        // updatedAt/version；迁移 revision.committed* 独立提供）
        RJValue nonAuth(rapidjson::kObjectType);
        for (const char* key : {"author", "createdAt", "modifiedAt", "version"}) {
            if (root->HasMember(key))
                nonAuth.AddMember(RJValue(key, a), RJValue(asString((*root)[key]).c_str(), a), a);
        }
        src.AddMember("nonAuthoritative", std::move(nonAuth), a);

        // R3-4：wrapper metadata 完整无损保留为来源/导入 provenance（非权威，
        // 绝不进入 canonical metadata/revision/releaseConfig/部署域/引用）
        if (wrapperMetadata != nullptr) {
            src.AddMember("wrapperMetadata", RJValue().CopyFrom(*wrapperMetadata, a), a);
        }

        // 结构性默认归一化留痕（非静默丢失）
        RJValue normArr(rapidjson::kArrayType);
        for (const auto& [path, rule] : normalizedFacts) {
            RJValue item(rapidjson::kObjectType);
            item.AddMember("path", RJValue(path.c_str(), a), a);
            item.AddMember("rule", RJValue(rule.c_str(), a), a);
            normArr.PushBack(std::move(item), a);
        }
        src.AddMember("normalized", std::move(normArr), a);

        prov.AddMember("source", std::move(src), a);

        RJValue ident(rapidjson::kObjectType);
        ident.AddMember("policy", RJValue(identityPolicy.c_str(), a), a);
        ident.AddMember("sourceProjectId", RJValue(legacyProjectId.c_str(), a), a);
        ident.AddMember("targetProjectId", RJValue(targetProjectId.c_str(), a), a);
        prov.AddMember("identity", std::move(ident), a);

        RJValue mapArr(rapidjson::kArrayType);
        for (const auto& m : result.appliedIdentityMap) {
            RJValue item(rapidjson::kObjectType);
            item.AddMember("sourceId", RJValue(m.sourceId.c_str(), a), a);
            item.AddMember("targetId", RJValue(m.targetId.c_str(), a), a);
            item.AddMember("targetKind", RJValue(m.targetKind.c_str(), a), a);
            mapArr.PushBack(std::move(item), a);
        }
        prov.AddMember("identityMap", std::move(mapArr), a);

        doc.content.provenance = toText(prov);
    }

    // ── 9. canonical 校验 + writer/reader 往返（无 legacy writer）────────
    if (!::huayan::domain::engineering::isValidProjectDocument(doc)) {
        reject("$", kRCanonical, "converted document failed canonical ProjectDocument validation");
        return result;
    }

    std::string canonicalText;
    ::huayan::domain::engineering::ProjectDocument reopened;
    try {
        canonicalText = ProjectRepository::serializeProject(doc);
        reopened = ProjectRepository::deserializeProject(canonicalText);
    } catch (const std::exception& exc) {
        reject("$", kRCanonicalWrite,
               std::string("canonical writer/reader rejected the converted document: ")
                   + exc.what());
        return result;
    }

    if (reopened.metadata.id.value != doc.metadata.id.value
        || reopened.metadata.name != doc.metadata.name
        || reopened.content.presentation != doc.content.presentation
        || reopened.content.data != doc.content.data
        || reopened.content.monitoring != doc.content.monitoring
        || reopened.content.provenance != doc.content.provenance) {
        reject("$", kRRoundTrip, "canonical save/reopen round-trip is not lossless");
        return result;
    }

    result.status = LegacyConversionStatus::Converted;
    result.document = std::move(doc);
    return result;
}

}  // namespace huayan::infrastructure::engineering
