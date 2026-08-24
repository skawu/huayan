#pragma once

#include <huayan/domain/engineering/CanonicalId.h>

#include <cstdint>
#include <string>
#include <vector>

namespace huayan::domain::engineering {

// ── 版本要求（TD04-WBS03 §3）：显式 typed requirement ──
// 冻结为 EXACT | RANGE，禁止 implicit latest/current/newest、caret/tilde/wildcard。
enum class VersionRequirementKind { Exact = 0, Range = 1 };

struct VersionRequirement {
    VersionRequirementKind kind{VersionRequirementKind::Exact};
    std::string exactVersion;               // kind=EXACT：ConcreteVersion（MAJOR.MINOR.PATCH）
    std::string minInclusive;               // kind=RANGE：至少一个 bound
    std::string maxExclusive;               // kind=RANGE：minInclusive < maxExclusive
};

// ── 引用范畴（WBS-03 §2）：INTRA_PROJECT / EXTERNAL ──
enum class ReferenceScope { IntraProject = 0, External = 1 };

// ── 引用必需性（WBS-03）：REQUIRED / OPTIONAL（消费关系，非生命周期阶段）──
enum class ReferenceRequirement { Required = 0, Optional = 1 };

// ── root `references` 条目（WBS-03 §3 ReferenceSpec 冻结伪 IDL）──
// 外部版本化依赖唯一声明/锁定 owner。INTRA_PROJECT 引用不进 root references 重复登记。
struct ReferenceSpec {
    ReferenceScope scope{ReferenceScope::External};
    ReferenceRequirement requirement{ReferenceRequirement::Required};
    std::string targetKind;                 // ReferenceTargetKind（抽象）
    CanonicalId targetIdentity;             // IdentityRef := CanonicalId（ADR-HY-015）
    VersionRequirement versionRequirement;   // 可选；EXACT|RANGE grammar
    std::string resolvedVersion;            // ConcreteVersion（派生，非事实源）
    std::string dependencyRef;              // RootExternalDependencyRef
    std::vector<std::string> locatorHints; // 仅定位提示，不作为权威
    std::string integrity;                 // IntegrityExpectation（algorithm-tagged digest，V0.0 至少 SHA-256）
};

// ── 工程自有资源描述（WBS-03 §4 EngineeringResourceDescriptor）──
// 只存逻辑描述，不内嵌外部 Asset/Package 版本依赖（那归 root references），
// 也不得把 payload 作为 generic binary/base64 内嵌 ProjectDocument。
struct EngineeringResourceDescriptor {
    CanonicalId identity;                   // IdentityRef
    std::string kind;                       // ResourceKind
    std::string mediaType;                  // MediaType
    std::int64_t sizeBytes{0};              // 可选
    std::string digest;                     // ContentDigest（REQUIRED，algorithm-tagged，SHA-256 起）
    std::string packageLocator;            // PackageLocatorHint（固定字段，仅 hint）
};

}  // namespace huayan::domain::engineering
