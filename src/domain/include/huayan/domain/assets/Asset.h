#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

namespace huayan::domain::assets {

enum class AssetKind {
    Template,
    Kit,
    Component,
};

enum class TemplateKind {
    Project,
    Page,
};

enum class AssetValueType {
    Bool,
    Int64,
    Double,
    String,
    Enum,
    Color,
    TagRef,
};

struct AssetId {
    std::string value;

    [[nodiscard]] bool empty() const noexcept
    {
        return value.empty();
    }
};

struct AssetVersion {
    std::string value{"0.1.0"};

    [[nodiscard]] bool empty() const noexcept
    {
        return value.empty();
    }
};

struct AssetReference {
    AssetId id;
    AssetVersion version{};
};

struct CanvasSize {
    std::int32_t width{1920};
    std::int32_t height{1080};
};

struct PropertyDefinition {
    std::string id;
    std::string name;
    AssetValueType valueType{AssetValueType::String};
    std::string defaultValue;
    std::string unit;
    std::vector<std::string> options;
};

struct ActionDefinition {
    std::string id;
    std::string name;
    std::string permission;
};

struct ComponentDefinition {
    AssetId id;
    std::string type;
    std::string name;
    AssetVersion version;
    std::string category;
    std::string description;
    CanvasSize defaultSize{160, 100};
    std::string designerEntryUri;
    std::string runtimeEntryUri;
    std::vector<PropertyDefinition> editableProperties;
    std::vector<PropertyDefinition> bindableProperties;
    std::vector<ActionDefinition> actions;
};

struct TagTemplateDefinition {
    std::string id;
    std::string name;
    AssetValueType dataType{AssetValueType::Double};
    std::string unit;
};

/// Kit 是纯资产聚合：它只按 id + version 复用和分发已有资产，
/// 不拥有属性、状态、命令、事件、能力或对象类型的解释权。
/// 对象类型、方法与状态机等模型语义由模型体系（Huayan 模型体系设计）唯一定义，
/// 资产层不得反向定义或再解释，故此处刻意不提供
/// ObjectTypeDefinition / MethodDefinition / StateMachineDefinition / VariableDefinition。
struct KitDefinition {
    AssetId id;
    std::string name;
    AssetVersion version;
    std::string industry;
    std::string scenario;
    std::string description;
    std::vector<AssetReference> components;
    std::vector<TagTemplateDefinition> tagTemplates;
    std::vector<std::string> alarmRules;
    std::vector<std::string> trendConfigs;
};

struct TemplatePageDefinition {
    std::string id;
    std::string title;
    std::string templateType;
    std::vector<AssetReference> starterItems;
};

struct TemplateDefinition {
    AssetId id;
    std::string name;
    AssetVersion version;
    TemplateKind kind{TemplateKind::Project};
    std::string industry;
    std::string scenario;
    std::string description;
    CanvasSize resolution{1920, 1080};
    std::vector<AssetReference> requiredKits;
    std::vector<TemplatePageDefinition> pages;
};

[[nodiscard]] constexpr std::string_view toString(AssetKind kind) noexcept
{
    switch (kind) {
    case AssetKind::Template:
        return "template";
    case AssetKind::Kit:
        return "kit";
    case AssetKind::Component:
        return "component";
    }
    return "unknown";
}

[[nodiscard]] constexpr std::string_view toString(TemplateKind kind) noexcept
{
    switch (kind) {
    case TemplateKind::Project:
        return "project";
    case TemplateKind::Page:
        return "page";
    }
    return "unknown";
}

[[nodiscard]] constexpr std::string_view toString(AssetValueType type) noexcept
{
    switch (type) {
    case AssetValueType::Bool:
        return "bool";
    case AssetValueType::Int64:
        return "int64";
    case AssetValueType::Double:
        return "double";
    case AssetValueType::String:
        return "string";
    case AssetValueType::Enum:
        return "enum";
    case AssetValueType::Color:
        return "color";
    case AssetValueType::TagRef:
        return "tagRef";
    }
    return "unknown";
}

}  // namespace huayan::domain::assets
