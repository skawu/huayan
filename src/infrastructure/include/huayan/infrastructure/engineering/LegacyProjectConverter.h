#pragma once

// #960：LegacyProjectV0 / 历史 Qt wrapper → canonical ProjectDocument 的**标准 C++ 单向转换器**。
//
// 冻结依据（Issue #960）：
//   - execution boundary `5584256121`
//   - mapping / identity freeze `5584296063`
//   - implementation readiness freeze `5586751419`
//   - execution release `5585417913` / `5593313728`
//
// 契约要点：
//   * 输入：不可变 legacy JSON 文本 + 显式来源形状分类（bare LegacyProjectV0
//     或受支持的历史 Qt wrapper）；
//   * 输出：完整 canonical `huayan::domain::engineering::ProjectDocument`
//     + 迁移 IdentityMap provenance，或确定性转换失败（稳定 path + reason）；
//   * 不暴露任何 Qt 类型（QString/QJson*/QVariant*/ProjectModel/PageModel/...）；
//   * 不提供 canonical→legacy 写入路径，不做长期双写，不做静默字段丢失，
//     不把 legacy 自由字符串 id 强转/哈希/slug 成 pseudo-UUID；
//   * Designer 持久化接入归 #1222，Runtime 默认加载切换归 #983。

#include <huayan/domain/engineering/ProjectDocument.h>

#include <span>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::infrastructure::engineering {

/// 受支持的 legacy 输入形状（必须由调用方显式分类，转换器不猜测）。
enum class LegacySourceShape {
    BareLegacyProjectV0,   ///< 根即 legacy ProjectModel（schemas/project.schema.json）
    HistoricalQtWrapper,   ///< 根为历史 Qt wrapper（含嵌套 `project`）
};

/// 转换结果状态（exactly two；无部分成功）。
enum class LegacyConversionStatus {
    Converted,  ///< 完整转换为 canonical ProjectDocument
    Rejected,   ///< 确定性失败（含 unsupported / non-convertible）
};

/// 稳定诊断：source 字段路径 + 原因分类（+ 身份/引用上下文）。
struct LegacyConversionDiagnostic {
    std::string path;            ///< 如 "projectId"、"deploymentProfile"、"pages[0].id"
    std::string reason;          ///< 稳定分类 token，如 "unsupported-wrapper-field"
    std::string detail;          ///< 稳定人读说明
    std::string sourceIdentity;  ///< 身份/引用失败时的 legacy id 上下文（可空）
};

/// TD-04 授权的迁移身份映射项（IdentityMap 复用既有语义，不新造 ID 规则）。
struct LegacyIdentityMapping {
    std::string sourceId;    ///< legacy id（自由字符串或 legacy UUID）
    std::string targetId;    ///< canonical CanonicalId（小写 RFC 9562 UUID）
    std::string targetKind;  ///< 被映射实体类别："project" | "page"
};

/// 转换请求（全部显式；无隐式默认、无 implicit latest）。
struct LegacyConversionRequest {
    LegacySourceShape shape{LegacySourceShape::BareLegacyProjectV0};
    std::vector<LegacyIdentityMapping> identityMap;  ///< 授权迁移身份映射
    std::string committedAt;                         ///< REQUIRED：迁移修订时间（ISO-8601）
    std::string committedBy;                         ///< REQUIRED：迁移执行者标识
};

/// 转换结果（成功时 document 为完整 canonical ProjectDocument）。
struct LegacyConversionResult {
    LegacyConversionStatus status{LegacyConversionStatus::Rejected};
    domain::engineering::ProjectDocument document;
    std::vector<LegacyConversionDiagnostic> diagnostics;
    std::vector<LegacyIdentityMapping> appliedIdentityMap;  ///< 实际生效的映射（provenance）

    [[nodiscard]] bool ok() const noexcept
    {
        return status == LegacyConversionStatus::Converted;
    }
};

// ── 兼容矩阵（机器可读，供测试与 PR 证据消费）───────────────────────────

/// 字段语义分类 → canonical 落点。
enum class LegacyFieldClass {
    Identity,       ///< → metadata.id（须经 identity policy）
    MetadataName,   ///< → metadata.name
    MetadataDescription,  ///< → metadata.description
    Presentation,   ///< → content.presentation
    Data,           ///< → content.data
    Monitoring,     ///< → content.monitoring
    Provenance,     ///< → content.provenance（来源/迁移追踪唯一落点，非权威事实）
    NestedProject,  ///< wrapper 嵌套 legacy root（递归按 bare 规则处理）
    Normalized,     ///< 结构性默认值：归一化为“无语义事实”，并在 provenance 留痕
    Unsupported,    ///< 无已授权无损落点 → 确定性失败，绝不静默丢弃
};

struct LegacyFieldRule {
    const char* path;            ///< source 字段路径
    LegacySourceShape shape;     ///< 适用输入形状
    LegacyFieldClass klass;      ///< 语义分类
    const char* target;          ///< canonical 落点；Unsupported 时为 ""
    const char* rewrite;         ///< identity/reference 重写规则
    bool required;               ///< legacy 输入中是否必须出现
};

/// 冻结的兼容矩阵（exhaustive；每项对应 PR 证据与测试用例）。
[[nodiscard]] std::span<const LegacyFieldRule> legacyCompatibilityMatrix() noexcept;

/// LegacyProjectV0 → canonical ProjectDocument 的唯一标准 C++ 转换入口。
class LegacyProjectConverter {
public:
    LegacyProjectConverter() = delete;

    /// 受支持的 legacy producer schemaVersion（冻结集合：`1.0` / `1.0.0` / `1.1` / `1.2`）。
    [[nodiscard]] static std::span<const char* const> supportedSchemaVersions() noexcept;

    /// 单向转换；不抛异常，所有失败以 diagnostics 表达（确定性、可定位）。
    [[nodiscard]] static LegacyConversionResult convert(
        std::string_view legacyJson,
        const LegacyConversionRequest& request);

    /// 来源形状的稳定名称（诊断/证据用）。
    [[nodiscard]] static std::string_view shapeName(LegacySourceShape shape) noexcept;
};

}  // namespace huayan::infrastructure::engineering
