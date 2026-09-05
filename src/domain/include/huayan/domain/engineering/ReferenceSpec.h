#pragma once

#include <huayan/domain/engineering/CanonicalId.h>

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

// ── ADR-HY-015：VersionRequirement 文法 ──
// 仅允许显式版本约束，禁止隐式 latest/current/wildcard。
//   EXACT：精确版本（"1.2.3"）
//   RANGE：半开区间 [minInclusive, maxExclusive)
enum class VersionRequirementKind : std::uint8_t {
    Exact,
    Range,
};

struct VersionRequirement {
    VersionRequirementKind kind{VersionRequirementKind::Exact};
    std::string exactVersion;       /// EXACT 时使用
    std::string minInclusive;       /// RANGE 下界（含）
    std::string maxExclusive;       /// RANGE 上界（不含）

    [[nodiscard]] bool isExact() const noexcept { return kind == VersionRequirementKind::Exact; }
};

// ── ReferenceSpec：外部/内部版本化依赖的唯一 owner ──
enum class ReferenceScope : std::uint8_t {
    IntraProject,   /// 同工程内部引用
    External,       /// 外部包/模板引用（必须版本化）
};

enum class ReferenceRequirement : std::uint8_t {
    Required,       /// 缺失即阻断
    Optional,       /// 缺失可降级
};

struct ReferenceSpec {
    ReferenceScope scope{ReferenceScope::External};
    ReferenceRequirement requirement{ReferenceRequirement::Required};
    std::string targetKind;              /// 目标类型（如 "asset-package"、"template"）
    CanonicalId targetIdentity;          /// 目标实体 CanonicalId（UUIDv4）
    VersionRequirement versionRequirement;  /// 显式版本约束（ADR-HY-015）
    std::string resolvedVersion;         /// reader 解析到的实际版本（运行时填充）
    std::string dependencyRef;           /// 依赖图内引用键（可选）
    std::vector<std::string> locatorHints;  /// 定位提示（可选）
    std::string integrity;               /// 完整性校验摘要（可选）
};

// 工程自有资源描述符（content.resources 内部项的载体，不增产品语义）。
struct EngineeringResourceDescriptor {
    CanonicalId identity;             /// 资源实体 CanonicalId
    std::string kind;                 /// 资源类型（如 "icon"、"script"）
    std::string mediaType;            /// MIME 类型
    std::int64_t sizeBytes{0};        /// 字节大小
    std::string digest;               /// 内容摘要（完整性）
    std::string packageLocator;       /// 包内定位路径
};

}  // namespace huayan::domain::engineering
