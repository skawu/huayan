#pragma once

#include <huayan/domain/engineering/ProjectDocument.h>

#include <rapidjson/document.h>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

namespace huayan::infrastructure::engineering {

// SR33 rule core: reports authored page/item geometry only, not painted extents,
// actual interaction reachability or observed status. No persistent or UI state.
enum class PresentationRuleState { Passed, Violation, NotChecked };

struct PresentationRuleFinding {
    std::string ruleId;
    std::string ruleVersion;
    PresentationRuleState state;
    std::string pageId; // empty if not uniquely locatable
    std::string itemId; // scoped by pageId, never invented from an array index
    std::string reasonCode;
    std::string reason;
    std::string suggestion;
};

struct PresentationGeometryReport {
    std::string projectId;
    std::string revisionId;
    std::int64_t revisionSequence{};
    bool sourceIdentityVerified{};
    std::vector<PresentationRuleFinding> findings;
};

namespace presentation_geometry_detail {

using Value = rapidjson::Value;

// A missing or repeated field is never silently converted into a valid default.
inline const Value* uniqueMember(const Value& object, std::string_view name)
{
    if (!object.IsObject()) return nullptr;
    const Value* result = nullptr;
    for (auto it = object.MemberBegin(); it != object.MemberEnd(); ++it) {
        if (std::string_view(it->name.GetString(), it->name.GetStringLength()) != name)
            continue;
        if (result) return nullptr;
        result = &it->value;
    }
    return result;
}

inline std::string stableId(const Value* value)
{
    if (!value || !value->IsString()) return {};
    std::string result(value->GetString(), value->GetStringLength());
    bool nonSpace = false;
    for (const unsigned char c : result) {
        if (c < 0x20 || c == 0x7f) return {};
        if (c != ' ') nonSpace = true;
    }
    return nonSpace ? result : std::string{};
}

inline std::string identity(const Value& object)
{
    return stableId(uniqueMember(object, "id"));
}

// Count even aliased IDs in malformed objects, so an otherwise well-formed
// sibling is not mistaken for a unique target.
inline std::map<std::string, std::size_t> identityCounts(const Value& array)
{
    std::map<std::string, std::size_t> counts;
    for (const auto& object : array.GetArray()) {
        if (!object.IsObject()) continue;
        for (auto it = object.MemberBegin(); it != object.MemberEnd(); ++it) {
            if (std::string_view(it->name.GetString(), it->name.GetStringLength()) != "id")
                continue;
            auto id = stableId(&it->value);
            if (!id.empty()) ++counts[id];
        }
    }
    return counts;
}

inline bool isUnique(const std::map<std::string, std::size_t>& counts, const std::string& id)
{
    const auto it = counts.find(id);
    return !id.empty() && it != counts.end() && it->second == 1;
}

inline bool number(const Value& object, std::string_view key, double& out)
{
    const auto* member = uniqueMember(object, key);
    if (!member || !member->IsNumber()) return false;
    // The canonical reader supplies binary64 authored coordinates, not arbitrary
    // precision decimal text. Limit the entire accepted numeric domain (including
    // values RapidJSON represents as double after an integer-token overflow) to
    // the binary64 consecutive-integer range; out-of-domain is not proven geometry.
    constexpr double maxGeometryMagnitude = 9007199254740991.0;
    if (member->IsUint64() && member->GetUint64() > 9007199254740991ULL)
        return false;
    if (member->IsInt64() && member->GetInt64() < -9007199254740991LL)
        return false;
    out = member->GetDouble();
    return std::isfinite(out) && std::abs(out) <= maxGeometryMagnitude;
}

inline bool outsideAxis(double origin, double extent, double limit)
{
    // Positive finite extents and limits are established by the callers.
    // Difference comparisons avoid sum overflow and rounding a tiny positive
    // extent at the upper boundary back onto the boundary.
    return origin < 0 || origin >= limit || extent > limit
        || extent > limit - origin || origin > limit - extent;
}

inline void add(PresentationGeometryReport& report, std::string ruleId,
                PresentationRuleState state, std::string pageId, std::string itemId,
                std::string reasonCode, std::string reason, std::string suggestion = {})
{
    report.findings.push_back({std::move(ruleId), "1.0.0", state, std::move(pageId),
        std::move(itemId), std::move(reasonCode), std::move(reason), std::move(suggestion)});
}

} // namespace presentation_geometry_detail

// Consume only the canonical ProjectDocument obtained from the existing reader;
// model/pages compatibility mirrors are deliberately not consulted. One report
// describes one immutable input revision; callers retain it or run a fresh check
// after committing a correction. This is not a whole-project validation gate.
[[nodiscard]] inline PresentationGeometryReport inspectPresentationGeometry(
    const domain::engineering::ProjectDocument& document)
{
    using namespace presentation_geometry_detail;
    using State = PresentationRuleState;
    PresentationGeometryReport report;
    report.sourceIdentityVerified = document.schemaVersion == "1.0.0"
        && domain::engineering::isCanonicalId(document.metadata.id.value)
        && domain::engineering::isCanonicalId(document.revision.revisionId.value)
        && document.revision.sequence >= 0;
    if (report.sourceIdentityVerified) {
        report.projectId = document.metadata.id.value;
        report.revisionId = document.revision.revisionId.value;
        report.revisionSequence = document.revision.sequence;
    }
    add(report, "presentation.visual.occlusion", State::NotChecked, {}, {},
        "VISUAL_OCCLUSION_UNSUPPORTED", "本规则集不检查遮挡、变换后的绘制范围或有意层叠。");
    add(report, "presentation.interaction.reachability", State::NotChecked, {}, {},
        "INTERACTION_REACHABILITY_UNSUPPORTED", "本规则集不检查实际控件交互可达性。");
    add(report, "presentation.status.semantic", State::NotChecked, {}, {},
        "STATUS_SEMANTIC_UNSUPPORTED", "本规则集不检查状态标识的可辨识性或真实数据语义。");

    if (!report.sourceIdentityVerified) {
        add(report, "presentation.geometry.scope", State::NotChecked, {}, {},
            "SOURCE_IDENTITY_UNVERIFIED", "工程或修订身份未经核实，不能生成可追溯定位。",
            "请使用正式工程读取器读取有效的工程修订。");
        return report;
    }
    rapidjson::Document presentation;
    const auto& json = document.content.presentation;
    if (json.empty() || json.find('\0') != std::string::npos
            || presentation.Parse<rapidjson::kParseValidateEncodingFlag |
                                  rapidjson::kParseFullPrecisionFlag>(json.data(), json.size()).HasParseError()
            || !presentation.IsObject()) {
        add(report, "presentation.geometry.scope", State::NotChecked, {}, {},
            "PRESENTATION_UNAVAILABLE", "规范工程画面域为空或无法读取，未检查几何。",
            "请检查 presentation 工程域。");
        return report;
    }
    const auto* pages = uniqueMember(presentation, "pages");
    if (!pages || !pages->IsArray() || pages->Empty()) {
        add(report, "presentation.geometry.scope", State::NotChecked, {}, {},
            "PAGES_UNAVAILABLE", "没有可唯一读取的画面列表，未检查几何。",
            "请检查工程画面列表。");
        return report;
    }

    const auto pageCounts = identityCounts(*pages);
    for (const auto& page : pages->GetArray()) {
        const auto pageId = identity(page);
        if (!isUnique(pageCounts, pageId)) {
            add(report, "presentation.geometry.scope", State::NotChecked, {}, {},
                "PAGE_ID_UNRESOLVED", "画面标识缺失、非法或重复，无法提供唯一位置。",
                "请检查画面标识后重新检查。");
            continue;
        }
        double pw{}, ph{};
        const bool pageSizeValid = number(page, "width", pw) && number(page, "height", ph)
            && pw > 0 && ph > 0;
        add(report, "presentation.page.geometry", pageSizeValid ? State::Passed : State::Violation,
            pageId, {}, pageSizeValid ? "PAGE_SIZE_VALID" : "PAGE_SIZE_INVALID",
            pageSizeValid ? "画面宽高为有限正数。" : "画面宽高必须是唯一、有限且不超出规则数域的正数。",
            pageSizeValid ? "" : "请将画面尺寸设置为有效正数。");

        const auto* items = uniqueMember(page, "items");
        if (!items || !items->IsArray() || items->Empty()) {
            add(report, "presentation.geometry.scope", State::NotChecked, pageId, {},
                "ITEMS_UNAVAILABLE", "没有可唯一读取的图元列表，未检查图元几何。",
                "请核实画面内容。");
            continue;
        }
        const auto itemCounts = identityCounts(*items);
        for (const auto& item : items->GetArray()) {
            const auto itemId = identity(item);
            if (!isUnique(itemCounts, itemId)) {
                add(report, "presentation.geometry.scope", State::NotChecked, pageId, {},
                    "ITEM_ID_UNRESOLVED", "图元标识缺失、非法或重复，无法提供唯一位置。",
                    "请检查该画面图元标识后重新检查。");
                continue;
            }

            double x{}, y{}, w{}, h{};
            const bool valid = number(item, "x", x) && number(item, "y", y)
                && number(item, "width", w) && number(item, "height", h) && w > 0 && h > 0;
            add(report, "presentation.item.geometry", valid ? State::Passed : State::Violation,
                pageId, itemId, valid ? "ITEM_RECT_VALID" : "ITEM_RECT_INVALID",
                valid ? "图元作者矩形坐标为有限数，宽高为有限正数。"
                      : "图元坐标或宽高缺失、重复、不是可表示的有限数、超出规则数域（绝对值不超过 2^53−1），或宽高不为正。",
                valid ? "" : "请检查图元位置与尺寸，确保宽高为正。");

            if (!valid || !pageSizeValid) {
                add(report, "presentation.item.bounds", State::NotChecked, pageId, itemId,
                    "BOUNDS_PREREQUISITE_INVALID", "画面或图元尺寸无效，未检查边界。",
                    "请先修正尺寸或坐标。");
                continue;
            }

            const bool outsideX = outsideAxis(x, w, pw);
            const bool outsideY = outsideAxis(y, h, ph);
            add(report, "presentation.item.bounds", outsideX || outsideY ? State::Violation : State::Passed,
                pageId, itemId, outsideX && outsideY ? "OUTSIDE_BOTH_AXES" : outsideX ? "OUTSIDE_HORIZONTAL"
                    : outsideY ? "OUTSIDE_VERTICAL" : "AUTHORED_BOUNDS_VALID",
                outsideX && outsideY ? "图元作者矩形同时超出画面水平及垂直边界。"
                    : outsideX ? "图元作者矩形超出画面水平边界。"
                    : outsideY ? "图元作者矩形超出画面垂直边界。" : "图元作者矩形在画面边界内。",
                outsideX || outsideY ? "请调整相应坐标或尺寸，使矩形完整位于画面内，并重新检查。" : "");
        }
    }
    return report;
}

} // namespace huayan::infrastructure::engineering
