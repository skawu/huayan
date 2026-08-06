#pragma once

// 资产只读 DTO 与错误分类（application 拥有，纯 C++，无 Qt / QML / filesystem）。
//
// 分层（ADR-HY-012 / AT-03 最终整改）：
//   application 拥有所有资产 DTO、错误分类、查询接口与状态合成规则；
//   infrastructure 只实现 PackageSource / Reader / 完整性适配，并依赖本层的 DTO；
//   Designer Qt adapter 装配 infrastructure + application 并暴露只读 QML Model；
//   QML 只消费 DesignerAssetModel 投影。
//
// 本头文件不得 include <huayan/infrastructure/**>，也不依赖 Qt、QML、std::filesystem。

#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::application::assets {

// ── 资产种类 ──────────────────────────────────────────────────
enum class AssetKind {
    Unknown,
    Component,
    Kit,
    Template,
    Resource,  // QML / SVG / PNG 等非资产定义文件
};

[[nodiscard]] constexpr std::string_view toString(AssetKind kind) noexcept
{
    switch (kind) {
        case AssetKind::Component:
            return "component";
        case AssetKind::Kit:
            return "kit";
        case AssetKind::Template:
            return "template";
        case AssetKind::Resource:
            return "resource";
        case AssetKind::Unknown:
            return "unknown";
    }
    return "unknown";
}

[[nodiscard]] inline AssetKind parseAssetKind(std::string_view s) noexcept
{
    if (s == "component") return AssetKind::Component;
    if (s == "kit") return AssetKind::Kit;
    if (s == "template") return AssetKind::Template;
    if (s == "resource") return AssetKind::Resource;
    return AssetKind::Unknown;
}

// ── 错误分类（fail-closed）───────────────────────────────────
enum class AssetLoadErrorCode {
    None,
    Missing,            // 包根、catalog 或登记资源缺失
    Corrupt,            // 摘要损坏 / JSON 非法 / 字段类型错误
    VersionMismatch,    // 资产版本与请求版本不一致
    DuplicateIdentity,  // 重复 id+version 身份冲突（相同/不同内容均失败）
    Incompatible,       // 兼容性不满足
    ReadOnlyViolation,  // 只读来源被要求写入 / 只读字段不一致
    UnsupportedEntry,   // 入口 URI 不支持 / kind 未知
    PathEscape,         // 路径逃逸（绝对路径 / ../ / 盘符 / UNC / 非法 scheme）
    InvalidEntry,       // designerEntryUri 未登记 / 指向错误 kind / scheme 不允许
};

[[nodiscard]] constexpr std::string_view toString(AssetLoadErrorCode code) noexcept
{
    switch (code) {
        case AssetLoadErrorCode::None:
            return "none";
        case AssetLoadErrorCode::Missing:
            return "missing";
        case AssetLoadErrorCode::Corrupt:
            return "corrupt";
        case AssetLoadErrorCode::VersionMismatch:
            return "version-mismatch";
        case AssetLoadErrorCode::DuplicateIdentity:
            return "duplicate-identity";
        case AssetLoadErrorCode::Incompatible:
            return "incompatible";
        case AssetLoadErrorCode::ReadOnlyViolation:
            return "read-only-violation";
        case AssetLoadErrorCode::UnsupportedEntry:
            return "unsupported-entry";
        case AssetLoadErrorCode::PathEscape:
            return "path-escape";
        case AssetLoadErrorCode::InvalidEntry:
            return "invalid-entry";
    }
    return "unknown";
}

enum class AssetLoadState {
    Unloaded,
    Loading,
    Ready,
    Missing,
    Corrupt,
    Incompatible,
    VersionMismatch,
    UnsupportedEntry,
    Error,
};

[[nodiscard]] constexpr std::string_view toString(AssetLoadState state) noexcept
{
    switch (state) {
        case AssetLoadState::Unloaded:
            return "unloaded";
        case AssetLoadState::Loading:
            return "loading";
        case AssetLoadState::Ready:
            return "ready";
        case AssetLoadState::Missing:
            return "missing";
        case AssetLoadState::Corrupt:
            return "corrupt";
        case AssetLoadState::Incompatible:
            return "incompatible";
        case AssetLoadState::VersionMismatch:
            return "version-mismatch";
        case AssetLoadState::UnsupportedEntry:
            return "unsupported-entry";
        case AssetLoadState::Error:
            return "error";
    }
    return "unknown";
}

// ── 结构化连接锚点（不再是字符串数组）────────────────────────
struct AssetAnchor {
    std::string name;        // 唯一锚点 id，如 "inlet"
    double x{0.0};           // 0～1 归一化横坐标
    double y{0.0};           // 0～1 归一化纵坐标
    std::string direction;   // 受控枚举：left|right|top|bottom|center
    std::string purpose;     // 受控枚举：process|utility|signal|power|ground|display
};

// ── 单资产只读投影（QML 消费对象的数据镜像）──────────────────
struct AssetProjection {
    std::string id;
    std::string version;
    AssetKind kind{AssetKind::Unknown};
    std::string type;                  // component schema 的 type（如 "AlphaPump"）
    std::string name;
    std::string category;
    std::string source;                // 包 id 或 "installation"
    bool readOnly{true};
    bool offline{true};
    bool compatible{true};
    std::string compatibilityReason;
    std::string contentDigest;         // sha256 of the asset JSON content
    std::string designerEntryUri;      // 受控 qrc:/ 入口，指向 QML 组件（非裸 SVG）
    std::string runtimeEntryUri;       // 受控 Runtime 入口（沿用既有合法模式）
    std::int32_t defaultWidth{160};
    std::int32_t defaultHeight{100};
    AssetLoadState loadState{AssetLoadState::Unloaded};
    AssetLoadErrorCode errorCode{AssetLoadErrorCode::None};
    std::string errorMessage;
    std::vector<AssetAnchor> anchors;          // 结构化锚点（含归一化 x/y、方向、用途）
    std::vector<std::string> supportedStates;  // 该资产支持的状态维度值

    // 便捷：按名称查找锚点
    [[nodiscard]] const AssetAnchor* findAnchor(std::string_view name) const noexcept
    {
        for (const auto& a : anchors) {
            if (a.name == name) return &a;
        }
        return nullptr;
    }
};

// ── 包级只读投影 ──────────────────────────────────────────────
struct AssetPackageProjection {
    std::string packageId;
    std::string packageVersion;
    std::string packageDigest;
    std::string license;
    bool readOnly{true};
    bool offline{true};
    bool compatible{true};
    std::string compatibilityReason;
    AssetLoadState loadState{AssetLoadState::Unloaded};
    AssetLoadErrorCode errorCode{AssetLoadErrorCode::None};
    std::string errorMessage;
    std::map<std::string, AssetProjection> assets;  // key = id|version
};

}  // namespace huayan::application::assets
