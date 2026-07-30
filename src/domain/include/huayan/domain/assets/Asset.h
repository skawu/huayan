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

struct VariableDefinition {
    std::string id;
    std::string dataType;
};

struct MethodDefinition {
    std::string id;
    std::string name;
    std::string permission;
};

struct StateMachineDefinition {
    std::string id;
    std::vector<std::string> states;
};

struct ObjectTypeDefinition {
    std::string id;
    std::string name;
    std::string baseType;
    std::vector<VariableDefinition> variables;
    std::vector<MethodDefinition> methods;
    std::string stateMachineRef;
};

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
    std::vector<ObjectTypeDefinition> objectTypes;
    std::vector<MethodDefinition> methods;
    std::vector<StateMachineDefinition> stateMachines;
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
