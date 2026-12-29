#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <huayan/domain/engineering/CanonicalId.h>
#include <huayan/infrastructure/storage/PhysicalFileCommit.h>  // #2684 R1

// 复用仓库既有 RapidJSON 依赖（R4：canonical reader/writer 用 RapidJSON，不自研 parser）
#include <rapidjson/document.h>
#include <rapidjson/writer.h>
#include <rapidjson/stringbuffer.h>


#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <cstdint>

namespace huayan::infrastructure::engineering {

using huayan::domain::engineering::generateCanonicalId;
using huayan::domain::engineering::isCanonicalId;

// ═══════════════════════════════════════════════════════════════════
//  JSON 序列化（最小实现，只覆盖本服务所需字段）
// ═══════════════════════════════════════════════════════════════════

std::string ProjectRepository::escapeJson(const std::string& s)
{
    std::string out;
    out.reserve(s.size() + 4);
    for (char c : s) {
        switch (c) {
        case '"':  out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\b': out += "\\b";  break;
        case '\f': out += "\\f";  break;
        case '\n': out += "\\n";  break;
        case '\r': out += "\\r";  break;
        case '\t': out += "\\t";  break;
        default:
            if (static_cast<unsigned char>(c) < 0x20) {
                char buf[8];
                std::snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                out += buf;
            } else {
                out += c;
            }
            break;
        }
    }
    return out;
}

std::string ProjectRepository::unescapeJson(const std::string& s, size_t& pos)
{
    std::string out;
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') break;
        if (c == '\\') {
            if (pos >= s.size()) break;
            char esc = s[pos++];
            switch (esc) {
            case '"':  out += '"';  break;
            case '\\': out += '\\'; break;
            case '/':  out += '/';  break;
            case 'b':  out += '\b'; break;
            case 'f':  out += '\f'; break;
            case 'n':  out += '\n'; break;
            case 'r':  out += '\r'; break;
            case 't':  out += '\t'; break;
            case 'u': {
                if (pos + 4 > s.size()) break;
                unsigned int code = 0;
                for (int i = 0; i < 4; ++i) {
                    code = (code << 4) + (s[pos + i] >= 'a' ? s[pos + i] - 'a' + 10 :
                                           s[pos + i] >= 'A' ? s[pos + i] - 'A' + 10 :
                                           s[pos + i] - '0');
                }
                pos += 4;
                if (code < 0x80) {
                    out += static_cast<char>(code);
                } else if (code < 0x800) {
                    out += static_cast<char>(0xC0 | (code >> 6));
                    out += static_cast<char>(0x80 | (code & 0x3F));
                } else {
                    out += static_cast<char>(0xE0 | (code >> 12));
                    out += static_cast<char>(0x80 | ((code >> 6) & 0x3F));
                    out += static_cast<char>(0x80 | (code & 0x3F));
                }
                break;
            }
            default: out += esc; break;
            }
        } else {
            out += c;
        }
    }
    return out;
}

/// 跳过空白字符
static void skipWs(const std::string& s, size_t& pos)
{
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
        ++pos;
}

/// 解析 JSON 字符串值
static std::string parseString(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size() || s[pos] != '"')
        return {};
    ++pos;
    return ProjectRepository::unescapeJson(s, pos);
}

/// 解析 JSON 数值（返回 int64_t）
static int64_t parseInt(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    bool neg = false;
    if (pos < s.size() && s[pos] == '-') { neg = true; ++pos; }
    if (pos < s.size() && s[pos] == '+') { ++pos; }
    int64_t val = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
        val = val * 10 + (s[pos] - '0');
        ++pos;
    }
    return neg ? -val : val;
}

/// 读取完整 JSON 对象（跳过大括号平衡）并返回其子串
static std::string readObject(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size() || s[pos] != '{') return {};
    size_t start = pos;
    int depth = 1; ++pos;
    while (pos < s.size() && depth > 0) {
        if (s[pos] == '{') ++depth;
        else if (s[pos] == '}') --depth;
        else if (s[pos] == '"') { ++pos; ProjectRepository::unescapeJson(s, pos); continue; }
        ++pos;
    }
    return s.substr(start, pos - start);
}

/// 读取完整 JSON 数组
static std::string readArray(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size() || s[pos] != '[') return {};
    size_t start = pos;
    int depth = 1; ++pos;
    while (pos < s.size() && depth > 0) {
        if (s[pos] == '[') ++depth;
        else if (s[pos] == ']') --depth;
        else if (s[pos] == '"') { ++pos; ProjectRepository::unescapeJson(s, pos); continue; }
        ++pos;
    }
    return s.substr(start, pos - start);
}

/// 跳过 JSON 值（不返回，只移动 pos）
static void skipValue(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size()) return;
    if (s[pos] == '{' || s[pos] == '[') {
        int depth = 1;
        char open = s[pos++];
        char close = (open == '{') ? '}' : ']';
        while (pos < s.size() && depth > 0) {
            if (s[pos] == open) ++depth;
            else if (s[pos] == close) --depth;
            else if (s[pos] == '"') { ++pos; ProjectRepository::unescapeJson(s, pos); continue; }
            ++pos;
        }
    } else if (s[pos] == '"') {
        ++pos;
        ProjectRepository::unescapeJson(s, pos);
    } else {
        while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']'
               && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
            ++pos;
    }
}

/// 搜索指定 key 并返回其字符串值（JSON 对象起始必须是 {）
static std::string findStringField(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == '{') ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        if (k == key) {
            skipWs(json, pos);
            return parseString(json, pos);
        }
        skipValue(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return {};
}

static int64_t findIntField(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == '{') ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        if (k == key) {
            skipWs(json, pos);
            return parseInt(json, pos);
        }
        skipValue(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return 0;
}

/// 读取文件内容
static std::string readFile(const std::filesystem::path& path)
{
    std::ifstream ifs(path);
    if (!ifs.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(ifs)),
                        std::istreambuf_iterator<char>());
}

/// 解析 JSON 对象数组，每项为一个子串
static std::vector<std::string> parseObjectArray(const std::string& json, size_t& pos)
{
    std::vector<std::string> items;
    auto arr = readArray(json, pos);
    if (arr.empty()) return items;
    size_t p = 1; // skip '['
    while (p < arr.size()) {
        skipWs(arr, p);
        if (p >= arr.size() || arr[p] == ']') break;
        auto obj = readObject(arr, p);
        if (!obj.empty()) items.push_back(std::move(obj));
        skipWs(arr, p);
        if (p < arr.size() && arr[p] == ',') ++p;
    }
    return items;
}

// ═══════════════════════════════════════════════════════════════════
//  序列化辅助模板
// ═══════════════════════════════════════════════════════════════════

// ── serializeModelPage ────────────────────────────────────────────

static std::string serializeModelPage(const huayan::domain::engineering::ModelPage& p)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(p.id) << "\","
        << "\"title\":\"" << ProjectRepository::escapeJson(p.title) << "\","
        << "\"layoutPath\":\"" << ProjectRepository::escapeJson(p.layoutPath) << "\","
        << "\"componentIds\":[";
    for (size_t i = 0; i < p.componentIds.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << ProjectRepository::escapeJson(p.componentIds[i]) << "\"";
    }
    oss << "]}";
    return oss.str();
}

static huayan::domain::engineering::ModelPage deserializeModelPage(const std::string& json)
{
    huayan::domain::engineering::ModelPage p;
    p.id = findStringField(json, "id");
    p.title = findStringField(json, "title");
    p.layoutPath = findStringField(json, "layoutPath");
    // componentIds 数组：解析顶层键
    size_t pos = 0;
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == '{') ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        if (key == "componentIds") {
            auto arr = readArray(json, pos);
            size_t ap = 1;
            while (ap < arr.size()) {
                skipWs(arr, ap);
                if (ap >= arr.size() || arr[ap] == ']') break;
                p.componentIds.push_back(parseString(arr, ap));
                skipWs(arr, ap);
                if (ap < arr.size() && arr[ap] == ',') ++ap;
            }
        } else {
            skipValue(json, pos);
        }
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return p;
}

// ── serializeModelAction ──────────────────────────────────────────

static std::string serializeModelAction(const huayan::domain::engineering::ModelAction& a)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(a.id) << "\","
        << "\"name\":\"" << ProjectRepository::escapeJson(a.name) << "\","
        << "\"actionType\":\"" << ProjectRepository::escapeJson(a.actionType) << "\","
        << "\"targetId\":\"" << ProjectRepository::escapeJson(a.targetId) << "\""
        << "}";
    return oss.str();
}

static huayan::domain::engineering::ModelAction deserializeModelAction(const std::string& json)
{
    huayan::domain::engineering::ModelAction a;
    a.id = findStringField(json, "id");
    a.name = findStringField(json, "name");
    a.actionType = findStringField(json, "actionType");
    a.targetId = findStringField(json, "targetId");
    return a;
}

// ── serializeModelRule ────────────────────────────────────────────

static std::string serializeModelRule(const huayan::domain::engineering::ModelRule& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(r.id) << "\","
        << "\"name\":\"" << ProjectRepository::escapeJson(r.name) << "\","
        << "\"ruleType\":\"" << ProjectRepository::escapeJson(r.ruleType) << "\","
        << "\"expression\":\"" << ProjectRepository::escapeJson(r.expression) << "\""
        << "}";
    return oss.str();
}

static huayan::domain::engineering::ModelRule deserializeModelRule(const std::string& json)
{
    huayan::domain::engineering::ModelRule r;
    r.id = findStringField(json, "id");
    r.name = findStringField(json, "name");
    r.ruleType = findStringField(json, "ruleType");
    r.expression = findStringField(json, "expression");
    return r;
}

// ── serializeModelAlarm ───────────────────────────────────────────

static std::string serializeModelAlarm(const huayan::domain::engineering::ModelAlarm& a)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(a.id) << "\","
        << "\"name\":\"" << ProjectRepository::escapeJson(a.name) << "\","
        << "\"sourceTagId\":\"" << ProjectRepository::escapeJson(a.sourceTagId) << "\","
        << "\"condition\":\"" << ProjectRepository::escapeJson(a.condition) << "\","
        << "\"severity\":\"" << ProjectRepository::escapeJson(a.severity) << "\""
        << "}";
    return oss.str();
}

static huayan::domain::engineering::ModelAlarm deserializeModelAlarm(const std::string& json)
{
    huayan::domain::engineering::ModelAlarm a;
    a.id = findStringField(json, "id");
    a.name = findStringField(json, "name");
    a.sourceTagId = findStringField(json, "sourceTagId");
    a.condition = findStringField(json, "condition");
    a.severity = findStringField(json, "severity");
    return a;
}

// ── serializeTrendConfig ──────────────────────────────────────────

static std::string serializeTrendConfig(const huayan::domain::engineering::ModelTrendConfig& t)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(t.id) << "\","
        << "\"tagId\":\"" << ProjectRepository::escapeJson(t.tagId) << "\","
        << "\"sampleIntervalMs\":" << t.sampleIntervalMs << ","
        << "\"retentionPeriodSec\":" << t.retentionPeriodSec
        << "}";
    return oss.str();
}

static huayan::domain::engineering::ModelTrendConfig deserializeTrendConfig(const std::string& json)
{
    huayan::domain::engineering::ModelTrendConfig t;
    t.id = findStringField(json, "id");
    t.tagId = findStringField(json, "tagId");
    t.sampleIntervalMs = static_cast<int32_t>(findIntField(json, "sampleIntervalMs"));
    t.retentionPeriodSec = static_cast<int32_t>(findIntField(json, "retentionPeriodSec"));
    return t;
}

// ── serializeAdapterMapping ───────────────────────────────────────

static std::string serializeAdapterMapping(const huayan::domain::engineering::AdapterMapping& m)
{
    std::ostringstream oss;
    oss << "{"
        << "\"adapterId\":\"" << ProjectRepository::escapeJson(m.adapterId) << "\","
        << "\"protocol\":\"" << ProjectRepository::escapeJson(m.protocol) << "\","
        << "\"mappedTagIds\":[";
    for (size_t i = 0; i < m.mappedTagIds.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "\"" << ProjectRepository::escapeJson(m.mappedTagIds[i]) << "\"";
    }
    oss << "]}";
    return oss.str();
}

static huayan::domain::engineering::AdapterMapping deserializeAdapterMapping(const std::string& json)
{
    huayan::domain::engineering::AdapterMapping m;
    m.adapterId = findStringField(json, "adapterId");
    m.protocol = findStringField(json, "protocol");
    // mappedTagIds 数组
    size_t pos = 0;
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == '{') ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        if (key == "mappedTagIds") {
            auto arr = readArray(json, pos);
            size_t ap = 1;
            while (ap < arr.size()) {
                skipWs(arr, ap);
                if (ap >= arr.size() || arr[ap] == ']') break;
                m.mappedTagIds.push_back(parseString(arr, ap));
                skipWs(arr, ap);
                if (ap < arr.size() && arr[ap] == ',') ++ap;
            }
        } else {
            skipValue(json, pos);
        }
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return m;
}

// ═══════════════════════════════════════════════════════════════════
//  序列化: ProjectMetadata
// ═══════════════════════════════════════════════════════════════════

static std::string projectStatusToString(huayan::domain::engineering::ProjectStatus s)
{
    using namespace huayan::domain::engineering;
    switch (s) {
        case ProjectStatus::Active:   return "\"active\"";
        case ProjectStatus::Frozen:   return "\"frozen\"";
        case ProjectStatus::Archived: return "\"archived\"";
        case ProjectStatus::Draft:
        default:                      return "\"draft\"";
    }
}

static huayan::domain::engineering::ProjectStatus projectStatusFromString(std::string_view v)
{
    using namespace huayan::domain::engineering;
    if (v == "active")   return ProjectStatus::Active;
    if (v == "frozen")   return ProjectStatus::Frozen;
    if (v == "archived") return ProjectStatus::Archived;
    return ProjectStatus::Draft;
}

// RapidJSON 辅助（匿名 namespace 外，供前方 serializeMetadataRj 等使用）
using RJValue = rapidjson::Value;
using RJAlloc = rapidjson::Document::AllocatorType;

static void rjAddStr(RJValue& obj, RJAlloc& a, const char* key, const std::string& v)
{
    obj.AddMember(rapidjson::StringRef(key), RJValue(v.c_str(), a), a);
}
static void rjAddOptStr(RJValue& obj, RJAlloc& a, const char* key, const std::string& v)
{
    if (v.empty()) return;
    rjAddStr(obj, a, key, v);
}

// canonical metadata（R3）：只持久化 #2199 / TD-03 冻结拥有的字段
//   id / name / description / industry / scenario
// 其余 legacy 内存字段（version/status/createdAt/updatedAt/createdBy/updatedBy）
// 不构成 canonical persisted metadata 的第二事实源。
static RJValue serializeMetadataRj(const huayan::domain::engineering::ProjectMetadata& m, RJAlloc& a)
{
    RJValue d(rapidjson::kObjectType);
    rjAddStr(d, a, "id", m.id.value);
    rjAddStr(d, a, "name", m.name);
    rjAddStr(d, a, "description", m.description);
    rjAddOptStr(d, a, "industry", m.industry);
    rjAddOptStr(d, a, "scenario", m.scenario);
    return d;
}

static huayan::domain::engineering::ProjectMetadata deserializeMetadataRj(const std::string& json)
{
    huayan::domain::engineering::ProjectMetadata m;
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject()) return m;
    auto getStr = [&](const char* k) -> std::string {
        if (d.HasMember(k) && d[k].IsString()) return std::string(d[k].GetString(), d[k].GetStringLength());
        return std::string{};
    };
    m.id.value = getStr("id");
    m.name = getStr("name");
    m.description = getStr("description");
    m.industry = getStr("industry");
    m.scenario = getStr("scenario");
    // 注意：version/status/createdAt/updatedAt/createdBy/updatedBy 不进入 canonical metadata；
    // 这些 legacy 事实源归 revision / 后续兼容边界（#960 bridge），此处不持久化。
    return m;
}

// ═══════════════════════════════════════════════════════════════════
//  序列化: ProjectModel（完整双向）
// ═══════════════════════════════════════════════════════════════════

static std::string serializeModelObject(const huayan::domain::engineering::ModelObject& o)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(o.id) << "\","
        << "\"name\":\"" << ProjectRepository::escapeJson(o.name) << "\","
        << "\"type\":\"" << ProjectRepository::escapeJson(o.type) << "\","
        << "\"parentId\":\"" << ProjectRepository::escapeJson(o.parentId) << "\""
        << "}";
    return oss.str();
}

static std::string serializeTagBinding(const huayan::domain::engineering::ModelTagBinding& b)
{
    std::ostringstream oss;
    oss << "{"
        << "\"tagId\":\"" << ProjectRepository::escapeJson(b.tagId) << "\","
        << "\"objectId\":\"" << ProjectRepository::escapeJson(b.objectId) << "\","
        << "\"propertyName\":\"" << ProjectRepository::escapeJson(b.propertyName) << "\","
        << "\"adapterId\":\"" << ProjectRepository::escapeJson(b.adapterId) << "\""
        << "}";
    return oss.str();
}

static std::string serializeModel(const huayan::domain::engineering::ProjectModel& model)
{
    std::ostringstream oss;
    oss << "{";

    // objects
    oss << "\"objects\":[";
    for (size_t i = 0; i < model.objects.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelObject(model.objects[i]);
    }
    oss << "],";

    // tagBindings
    oss << "\"tagBindings\":[";
    for (size_t i = 0; i < model.tagBindings.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeTagBinding(model.tagBindings[i]);
    }
    oss << "],";

    // pages
    oss << "\"pages\":[";
    for (size_t i = 0; i < model.pages.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelPage(model.pages[i]);
    }
    oss << "],";

    // actions
    oss << "\"actions\":[";
    for (size_t i = 0; i < model.actions.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelAction(model.actions[i]);
    }
    oss << "],";

    // rules
    oss << "\"rules\":[";
    for (size_t i = 0; i < model.rules.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelRule(model.rules[i]);
    }
    oss << "],";

    // alarms
    oss << "\"alarms\":[";
    for (size_t i = 0; i < model.alarms.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelAlarm(model.alarms[i]);
    }
    oss << "],";

    // trendConfigs
    oss << "\"trendConfigs\":[";
    for (size_t i = 0; i < model.trendConfigs.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeTrendConfig(model.trendConfigs[i]);
    }
    oss << "],";

    // adapterMappings
    oss << "\"adapterMappings\":[";
    for (size_t i = 0; i < model.adapterMappings.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeAdapterMapping(model.adapterMappings[i]);
    }
    oss << "]}";

    return oss.str();
}

/// 反序列化完整 ProjectModel
static huayan::domain::engineering::ProjectModel deserializeModel(const std::string& json)
{
    huayan::domain::engineering::ProjectModel model;
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return model;
    ++pos;

    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);

        if (key == "objects") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items) {
                huayan::domain::engineering::ModelObject obj;
                obj.id = findStringField(sub, "id");
                obj.name = findStringField(sub, "name");
                obj.type = findStringField(sub, "type");
                obj.parentId = findStringField(sub, "parentId");
                model.objects.push_back(std::move(obj));
            }
        } else if (key == "tagBindings") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items) {
                huayan::domain::engineering::ModelTagBinding b;
                b.tagId = findStringField(sub, "tagId");
                b.objectId = findStringField(sub, "objectId");
                b.propertyName = findStringField(sub, "propertyName");
                b.adapterId = findStringField(sub, "adapterId");
                model.tagBindings.push_back(std::move(b));
            }
        } else if (key == "pages") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items)
                model.pages.push_back(deserializeModelPage(sub));
        } else if (key == "actions") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items)
                model.actions.push_back(deserializeModelAction(sub));
        } else if (key == "rules") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items)
                model.rules.push_back(deserializeModelRule(sub));
        } else if (key == "alarms") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items)
                model.alarms.push_back(deserializeModelAlarm(sub));
        } else if (key == "trendConfigs") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items)
                model.trendConfigs.push_back(deserializeTrendConfig(sub));
        } else if (key == "adapterMappings") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items)
                model.adapterMappings.push_back(deserializeAdapterMapping(sub));
        } else {
            skipValue(json, pos);
        }

        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }

    return model;
}

// ═══════════════════════════════════════════════════════════════════
//  M1~M6：ProjectModel ↔ canonical content slots（#2659 C2 canonical ownership）
//
//  canonical writer 只持久化 7 envelopes；ProjectModel 是 C++ 内存 compat 结构，
//  **不是** canonical 第二事实源。为让 updateProjectModel 这类成功操作在
//  save/reopen 后可观察（#2659 C2.3 / Acceptance 4），M1~M6 既有归属映射把
//  ProjectModel 的 8 个 vector 事实分派进 canonical content 的 5 个 opaque slot：
//
//    content.objects       = { "objects": [ModelObject...] }          (M1)
//    content.data          = { "tagBindings": [...],                  (M2+M6)
//                              "adapterMappings": [...] }
//    content.presentation  = { "pages": [...] }                       (M3)
//    content.behavior      = { "actions": [...], "rules": [...] }     (M4)
//    content.monitoring    = { "alarms": [...], "trendConfigs": [...] } (M5)
//
//  slot 值保持 JSON object（满足 opaque 契约）；内部 key 即 ProjectModel 既有
//  vector 字段名，是对既有结构的忠实机器表达，**不新增产品语义/判别器**。
//  读回（decode）只作为 derived in-memory projection 重建 ProjectModel，
//  绝不把 model root 写回 canonical（R2/#2659 C2.2）。
//
//  WBS-02 §9 未冻结 slot 内部 item schema：本 writer 写入的 slot 由本 reader
//  自洽 round-trip；对来自未来/其它 writer 的 slot 内容，decode 采用宽容策略
//  （能读则读，读不到的部分保持空），derived projection 失败不影响 canonical 事实。
// ═══════════════════════════════════════════════════════════════════

static std::string joinSlotItems(const std::vector<std::string>& parts)
{
    std::string body;
    for (size_t i = 0; i < parts.size(); ++i) {
        if (i > 0) body += ",";
        body += parts[i];
    }
    return body;
}

/// 组装单 key 数组 slot 文本：{"<key>":[items]}
static std::string singleKeySlot(const char* key, const std::vector<std::string>& items)
{
    return std::string("{\"") + key + "\":[" + joinSlotItems(items) + "]}";
}

/// 组装双 key 数组 slot 文本：{"<key1>":[..],"<key2>":[..]}
static std::string twoKeySlot(const char* key1, const std::vector<std::string>& items1,
                              const char* key2, const std::vector<std::string>& items2)
{
    std::string body;
    body += std::string("\"") + key1 + "\":[" + joinSlotItems(items1) + "]";
    body += ",";
    body += std::string("\"") + key2 + "\":[" + joinSlotItems(items2) + "]";
    return "{" + body + "}";
}

/// 把 ProjectModel 全量编码进 doc.content 的 M1~M6 五个 slot。
/// 覆盖相关 slot；其余 7 个 slot（settings/definitions/applications/semantics/
/// resources/releaseConfig/provenance）不属于 M1~M6，保持原值不被抹除。
static void encodeModelToContent(domain::engineering::ProjectDocument& doc)
{
    const auto& model = doc.model;
    std::vector<std::string> objects;      // M1
    for (const auto& o : model.objects) objects.push_back(serializeModelObject(o));
    std::vector<std::string> tagBindings;  // M2
    for (const auto& b : model.tagBindings) tagBindings.push_back(serializeTagBinding(b));
    std::vector<std::string> pages;        // M3
    for (const auto& p : model.pages) pages.push_back(serializeModelPage(p));
    std::vector<std::string> actions;      // M4
    for (const auto& a : model.actions) actions.push_back(serializeModelAction(a));
    std::vector<std::string> rules;        // M4
    for (const auto& r : model.rules) rules.push_back(serializeModelRule(r));
    std::vector<std::string> alarms;       // M5
    for (const auto& a : model.alarms) alarms.push_back(serializeModelAlarm(a));
    std::vector<std::string> trendConfigs; // M5
    for (const auto& t : model.trendConfigs) trendConfigs.push_back(serializeTrendConfig(t));
    std::vector<std::string> adapterMappings;  // M6
    for (const auto& m : model.adapterMappings)
        adapterMappings.push_back(serializeAdapterMapping(m));

    doc.content.objects = singleKeySlot("objects", objects);
    doc.content.data = twoKeySlot("tagBindings", tagBindings,
                                  "adapterMappings", adapterMappings);
    doc.content.presentation = singleKeySlot("pages", pages);
    doc.content.behavior = twoKeySlot("actions", actions, "rules", rules);
    doc.content.monitoring = twoKeySlot("alarms", alarms, "trendConfigs", trendConfigs);
}

// ═══════════════════════════════════════════════════════════════════
//  #2665 R1：canonical opaque-content 兼容推导的有界 RapidJSON 读取
//
//  canonical slot 内容可能由 product writer（M1~M6）或未来/其它 writer 写入，
//  不能假定其一定是规范序列化形态。legacy cursor parser（findStringField /
//  deserializeModel）遇到非规范内容时游标可能不再前进，导致不可终止的旋转
//  （#2665 缺陷：非规范 opaque content 令 getProject()/reopen 挂起）。
//  本段改用 RapidJSON DOM，保证有界终止：
//    - 解析一次性有界完成；parse 失败或根非 object 即返回空 model；
//    - 只按已知 M1~M6 slot key 与已知 item 字段名/类型读取；
//    - 未知 key / 未知内部 key 原样忽略，不影响其它 slot 与 canonical 事实；
//    - 不推断、不发明缺失的 legacy 事实（缺失即保持默认空值）。
//  解码结果仅是 derived in-memory projection，非 canonical 第二事实源（R2）。
//  Snapshot 路径仍使用 legacy 反序列化（#2663 R4 行为保持不变）。
// ═══════════════════════════════════════════════════════════════════

static std::string rjStringMember(const rapidjson::Value& obj, const char* key)
{
    if (!obj.IsObject()) return {};
    auto it = obj.FindMember(key);
    if (it == obj.MemberEnd() || !it->value.IsString()) return {};
    return std::string(it->value.GetString(), it->value.GetStringLength());
}

static int64_t rjIntMember(const rapidjson::Value& obj, const char* key)
{
    if (!obj.IsObject()) return 0;
    auto it = obj.FindMember(key);
    if (it == obj.MemberEnd()) return 0;
    if (it->value.IsInt64()) return it->value.GetInt64();
    if (it->value.IsInt()) return it->value.GetInt();
    return 0;
}

static std::vector<std::string> rjStringArrayMember(const rapidjson::Value& obj,
                                                    const char* key)
{
    std::vector<std::string> out;
    if (!obj.IsObject()) return out;
    auto it = obj.FindMember(key);
    if (it == obj.MemberEnd() || !it->value.IsArray()) return out;
    for (const auto& v : it->value.GetArray()) {
        if (v.IsString()) out.emplace_back(v.GetString(), v.GetStringLength());
    }
    return out;
}

template <typename T, typename Reader>
static std::vector<T> rjObjectArrayMember(const rapidjson::Value& obj,
                                          const char* key, Reader reader)
{
    std::vector<T> out;
    if (!obj.IsObject()) return out;
    auto it = obj.FindMember(key);
    if (it == obj.MemberEnd() || !it->value.IsArray()) return out;
    for (const auto& item : it->value.GetArray()) {
        if (item.IsObject()) out.push_back(reader(item));
    }
    return out;
}

static huayan::domain::engineering::ModelObject rjModelObject(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelObject o;
    o.id = rjStringMember(v, "id");
    o.name = rjStringMember(v, "name");
    o.type = rjStringMember(v, "type");
    o.parentId = rjStringMember(v, "parentId");
    return o;
}

static huayan::domain::engineering::ModelTagBinding rjModelTagBinding(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelTagBinding b;
    b.tagId = rjStringMember(v, "tagId");
    b.objectId = rjStringMember(v, "objectId");
    b.propertyName = rjStringMember(v, "propertyName");
    b.adapterId = rjStringMember(v, "adapterId");
    return b;
}

static huayan::domain::engineering::ModelPage rjModelPage(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelPage p;
    p.id = rjStringMember(v, "id");
    p.title = rjStringMember(v, "title");
    p.layoutPath = rjStringMember(v, "layoutPath");
    p.componentIds = rjStringArrayMember(v, "componentIds");
    return p;
}

static huayan::domain::engineering::ModelAction rjModelAction(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelAction a;
    a.id = rjStringMember(v, "id");
    a.name = rjStringMember(v, "name");
    a.actionType = rjStringMember(v, "actionType");
    a.targetId = rjStringMember(v, "targetId");
    return a;
}

static huayan::domain::engineering::ModelRule rjModelRule(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelRule r;
    r.id = rjStringMember(v, "id");
    r.name = rjStringMember(v, "name");
    r.ruleType = rjStringMember(v, "ruleType");
    r.expression = rjStringMember(v, "expression");
    return r;
}

static huayan::domain::engineering::ModelAlarm rjModelAlarm(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelAlarm a;
    a.id = rjStringMember(v, "id");
    a.name = rjStringMember(v, "name");
    a.sourceTagId = rjStringMember(v, "sourceTagId");
    a.condition = rjStringMember(v, "condition");
    a.severity = rjStringMember(v, "severity");
    return a;
}

static huayan::domain::engineering::ModelTrendConfig rjModelTrendConfig(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::ModelTrendConfig t;
    t.id = rjStringMember(v, "id");
    t.tagId = rjStringMember(v, "tagId");
    t.sampleIntervalMs = static_cast<int32_t>(rjIntMember(v, "sampleIntervalMs"));
    t.retentionPeriodSec = static_cast<int32_t>(rjIntMember(v, "retentionPeriodSec"));
    return t;
}

static huayan::domain::engineering::AdapterMapping rjAdapterMapping(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::AdapterMapping m;
    m.adapterId = rjStringMember(v, "adapterId");
    m.protocol = rjStringMember(v, "protocol");
    m.mappedTagIds = rjStringArrayMember(v, "mappedTagIds");
    return m;
}

/// #2665 R1：有界 RapidJSON slot 解码（canonical opaque content 兼容推导专用）。
/// slot 为空、不可解析或根非 object 时返回空 model —— compat projection 非权威，
/// 允许部分/空，绝不因 slot 形态而失败或不可终止。
static huayan::domain::engineering::ProjectModel deserializeModelSlotRj(
    const std::string& slotJson)
{
    huayan::domain::engineering::ProjectModel model;
    if (slotJson.empty()) return model;
    rapidjson::Document d;
    d.Parse(slotJson.c_str());
    if (d.HasParseError() || !d.IsObject()) return model;
    model.objects = rjObjectArrayMember<huayan::domain::engineering::ModelObject>(
        d, "objects", rjModelObject);
    model.tagBindings =
        rjObjectArrayMember<huayan::domain::engineering::ModelTagBinding>(
            d, "tagBindings", rjModelTagBinding);
    model.pages = rjObjectArrayMember<huayan::domain::engineering::ModelPage>(
        d, "pages", rjModelPage);
    model.actions = rjObjectArrayMember<huayan::domain::engineering::ModelAction>(
        d, "actions", rjModelAction);
    model.rules = rjObjectArrayMember<huayan::domain::engineering::ModelRule>(
        d, "rules", rjModelRule);
    model.alarms = rjObjectArrayMember<huayan::domain::engineering::ModelAlarm>(
        d, "alarms", rjModelAlarm);
    model.trendConfigs =
        rjObjectArrayMember<huayan::domain::engineering::ModelTrendConfig>(
            d, "trendConfigs", rjModelTrendConfig);
    model.adapterMappings =
        rjObjectArrayMember<huayan::domain::engineering::AdapterMapping>(
            d, "adapterMappings", rjAdapterMapping);
    return model;
}

/// 从 canonical content 的 M1~M6 slots 反向解码出 ProjectModel（derived
/// in-memory projection）。宽容：slot 为空/不可解析则对应部分保持空。
static domain::engineering::ProjectModel decodeModelFromContent(
    const domain::engineering::EngineeringContent& content)
{
    domain::engineering::ProjectModel model;
    // #2665 R1：每 slot 用有界 RapidJSON DOM 解析 —— 非规范 opaque content
    // 只会导致对应 slot 解码为空，不会造成不可终止的游标旋转。
    if (!content.objects.empty())
        model = deserializeModelSlotRj(content.objects);
    // data / presentation / behavior / monitoring 与 objects 的 key 不相交，
    // 逐 slot 增量合并。
    if (!content.data.empty()) {
        auto d = deserializeModelSlotRj(content.data);
        model.tagBindings = std::move(d.tagBindings);
        model.adapterMappings = std::move(d.adapterMappings);
    }
    if (!content.presentation.empty()) {
        auto p = deserializeModelSlotRj(content.presentation);
        model.pages = std::move(p.pages);
    }
    if (!content.behavior.empty()) {
        auto b = deserializeModelSlotRj(content.behavior);
        model.actions = std::move(b.actions);
        model.rules = std::move(b.rules);
    }
    if (!content.monitoring.empty()) {
        auto mn = deserializeModelSlotRj(content.monitoring);
        model.alarms = std::move(mn.alarms);
        model.trendConfigs = std::move(mn.trendConfigs);
    }
    return model;
}

/// H4-04（Round-2 correction）：revisions[] 仅是 canonical current revision
/// envelope 的确定性派生投影。canonical ProjectDocument 不存储历史 revision
/// list；同一 canonical head 在任何生命周期（same-process / destroy→reopen）
/// 都派生完全一致的输出（≤ 当前 head 一条）。超出 current head 的历史枚举无
/// canonical owner —— 调用方需如实面对 AUTHORITY_GAP，不得把该投影当作持久化
/// 历史修订日志，也不得在本文件内累积第二事实源。
static std::vector<domain::engineering::ProjectRevision> deriveRevisionProjection(
    const domain::engineering::ProjectDocument& doc)
{
    std::vector<domain::engineering::ProjectRevision> out;
    if (doc.revision.sequence < 0) {
        return out;
    }
    domain::engineering::ProjectRevision rev;
    rev.revision = doc.revision.sequence;
    rev.createdBy = doc.revision.committedBy;
    rev.createdAt = 0;  // committedAt 为 ISO-8601 文本；数值时间戳非 canonical 事实
    rev.changeSummary = doc.revision.changeSummary;
    rev.preChangeRevision = doc.revision.sequence > 0
        ? doc.revision.sequence - 1 : -1;
    out.push_back(std::move(rev));
    return out;
}

/// #2663 C2：Snapshot-only 的 legacy 引用投影守卫。
///
/// 只在构造 legacy ProjectSnapshot payload 之前调用（generateSnapshot），
/// 绝不用于 generic get/open/reopen。legacy AssetReferenceItem 要求完整的
/// {assetId, assetVersion, packageId}；frozen canonical 事实中 packageId 没有
/// canonical owner（ReferenceSpec 只冻结 targetKind / targetIdentity /
/// versionRequirement / resolvedVersion / dependencyRef / locatorHints /
/// integrity），且 WBS-03 未授权反映射。因此在无法无损产出完整 legacy 形状时，
/// 于返回/写入快照之前 fail-closed AUTHORITY_GAP：不猜测或留空 packageId，
/// 不从 dependencyRef / name / path / URI 推断，不丢弃非资产引用，
/// 不新增 ReferenceSpec 字段 / 判别式 / 反向映射。
static void requireLosslessLegacyReferences(
    const domain::engineering::ProjectDocument& doc)
{
    for (const auto& r : doc.references) {
        if (r.scope != domain::engineering::ReferenceScope::External) continue;
        throw std::runtime_error(
            "AUTHORITY_GAP: cannot project EXTERNAL canonical reference into legacy "
            "AssetReferenceItem without lossless packageId — canonical ReferenceSpec has "
            "no frozen packageId owner (targetKind="
            + r.targetKind + ", targetIdentity=" + r.targetIdentity.value
            + ", requirement="
            + (r.requirement == domain::engineering::ReferenceRequirement::Required
                   ? "required" : "optional")
            + "). Reverse mapping is not authorized under frozen WBS-03; this check applies "
              "only to the legacy ProjectSnapshot projection (generic get/open stays valid); "
              "a frozen canonical owner for legacy packageId is required before this "
              "projection may produce a complete snapshot instead of failing closed.");
    }
}

/// 在从磁盘重建（deserialize）后为内存 doc 补齐 derived compat projection：
///   revisionNumber ← revision.sequence；revisions ← deriveRevisionProjection（当前 head）
///   model ← content M1~M6 decode；assetReferences ← references（EXTERNAL asset）
/// 仅在对应 mirror 字段为空时派生（不覆盖本会话已写入的内存状态）。
/// canonical 事实源保持 7 envelopes 不变；mirror 永不写回磁盘（R2）。
static void applyCompatProjection(domain::engineering::ProjectDocument& doc)
{
    if (doc.revisionNumber == 0 && doc.revision.sequence > 0) {
        doc.revisionNumber = doc.revision.sequence;
    }
    if (doc.revisions.empty()) {
        doc.revisions = deriveRevisionProjection(doc);
    }
    const bool modelMirrorEmpty = doc.model.objects.empty()
        && doc.model.tagBindings.empty() && doc.model.pages.empty()
        && doc.model.actions.empty() && doc.model.rules.empty()
        && doc.model.alarms.empty() && doc.model.trendConfigs.empty()
        && doc.model.adapterMappings.empty();
    if (modelMirrorEmpty) {
        doc.model = decodeModelFromContent(doc.content);
    }
    // #2663 C1：generic compat projection 既不虚构 assetReferences，也不得仅因
    // references 非空而拒绝一个有效 canonical 工程。legacy AssetReferenceItem 要求
    // 完整 {assetId, assetVersion, packageId}，而 frozen canonical 事实中 packageId
    // 没有 canonical owner（ReferenceSpec 只冻结 targetKind / targetIdentity /
    // versionRequirement / resolvedVersion / dependencyRef / locatorHints /
    // integrity），WBS-03 反映射未授权。因此 generic get/open/reopen 路径保持
    // assetReferences 不派生（保持 canonical 原值，通常为空）；fail-closed
    // AUTHORITY_GAP 只落在 Snapshot legacy 投影边界，见 requireLosslessLegacyReferences。
}

// ═══════════════════════════════════════════════════════════════════
//  序列化: AssetReferenceItem / DeploymentProfileRef / Revision
// ═══════════════════════════════════════════════════════════════════

static std::string serializeAssetRef(const huayan::domain::engineering::AssetReferenceItem& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"assetId\":\"" << ProjectRepository::escapeJson(r.assetId) << "\","
        << "\"assetVersion\":\"" << ProjectRepository::escapeJson(r.assetVersion) << "\","
        << "\"packageId\":\"" << ProjectRepository::escapeJson(r.packageId) << "\""
        << "}";
    return oss.str();
}

static std::string serializeRevision(const huayan::domain::engineering::ProjectRevision& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"revision\":" << r.revision << ","
        << "\"createdBy\":\"" << ProjectRepository::escapeJson(r.createdBy) << "\","
        << "\"createdAt\":" << r.createdAt << ","
        << "\"changeSummary\":\"" << ProjectRepository::escapeJson(r.changeSummary) << "\","
        << "\"preChangeRevision\":" << r.preChangeRevision
        << "}";
    return oss.str();
}

static std::string serializeDeployRef(const huayan::domain::engineering::DeploymentProfileRef& d)
{
    std::ostringstream oss;
    oss << "{"
        << "\"profileId\":\"" << ProjectRepository::escapeJson(d.profileId) << "\","
        << "\"profileVersion\":\"" << ProjectRepository::escapeJson(d.profileVersion) << "\""
        << "}";
    return oss.str();
}

// ═══════════════════════════════════════════════════════════════════
//  序列化顶层: ProjectDocument
// ═══════════════════════════════════════════════════════════════════

// ═══════════════════════════════════════════════════════════════════
//  canonical ProjectDocument 1.0.0 reader/writer（RapidJSON）
//
//  - 严格输出/解析 7-envelope root（R2）。
//  - 不输出任何 legacy/compat 扁平字段（model/assetReferences/
//    deploymentProfileRef/revisions/revisionNumber）作为 canonical 第二事实源（R2）。
//  - 不引入任何 _kind discriminator 等未冻结内部 schema 协议（R5）。
//  - extensions 以 JSON 文本保存任意 value 类型，经 RapidJSON DOM
//    round-trip 保持类型不丢失（R6）。
//  - 复用仓库既有 RapidJSON，不使用自研手工 parser（R4）。
// ═══════════════════════════════════════════════════════════════════

namespace {

using RJValue = rapidjson::Value;
using RJAlloc = rapidjson::Document::AllocatorType;

// ── RevisionEnvelope ──
RJValue serializeRevisionRj(const domain::engineering::RevisionEnvelope& r, RJAlloc& a)
{
    RJValue o(rapidjson::kObjectType);
    rjAddStr(o, a, "revisionId", r.revisionId.value);
    o.AddMember("sequence", r.sequence, a);
    if (r.parentRevision.empty())
        o.AddMember("parentRevision", rapidjson::Value(rapidjson::kNullType), a);
    else
        rjAddStr(o, a, "parentRevision", r.parentRevision.value);
    if (r.sourceRevision.empty())
        o.AddMember("sourceRevision", rapidjson::Value(rapidjson::kNullType), a);
    else
        rjAddStr(o, a, "sourceRevision", r.sourceRevision.value);
    rjAddStr(o, a, "committedAt", r.committedAt);
    rjAddStr(o, a, "committedBy", r.committedBy);
    rjAddStr(o, a, "changeSummary", r.changeSummary);
    return o;
}

// ── VersionRequirement（ADR-HY-015 EXACT|RANGE）──
RJValue serializeVersionReqRj(const domain::engineering::VersionRequirement& v, RJAlloc& a)
{
    RJValue o(rapidjson::kObjectType);
    rjAddStr(o, a, "kind",
        v.kind == domain::engineering::VersionRequirementKind::Exact ? "EXACT" : "RANGE");
    if (v.isExact()) {
        rjAddStr(o, a, "exactVersion", v.exactVersion);
    } else {
        rjAddOptStr(o, a, "minInclusive", v.minInclusive);
        rjAddOptStr(o, a, "maxExclusive", v.maxExclusive);
    }
    return o;
}

// ── ReferenceSpec（WBS-03；root references 只承载 EXTERNAL 版本化依赖）──
RJValue serializeReferenceRj(const domain::engineering::ReferenceSpec& r, RJAlloc& a)
{
    RJValue o(rapidjson::kObjectType);
    rjAddStr(o, a, "scope",
        r.scope == domain::engineering::ReferenceScope::External ? "EXTERNAL" : "INTRA_PROJECT");
    rjAddStr(o, a, "requirement",
        r.requirement == domain::engineering::ReferenceRequirement::Required ? "REQUIRED" : "OPTIONAL");
    rjAddStr(o, a, "targetKind", r.targetKind);
    rjAddStr(o, a, "targetIdentity", r.targetIdentity.value);
    o.AddMember("versionRequirement", serializeVersionReqRj(r.versionRequirement, a), a);
    rjAddOptStr(o, a, "resolvedVersion", r.resolvedVersion);
    rjAddOptStr(o, a, "dependencyRef", r.dependencyRef);
    if (!r.locatorHints.empty()) {
        RJValue hints(rapidjson::kArrayType);
        for (const auto& h : r.locatorHints) hints.PushBack(RJValue(h.c_str(), a), a);
        o.AddMember("locatorHints", std::move(hints), a);
    }
    rjAddOptStr(o, a, "integrity", r.integrity);
    return o;
}

// ── EngineeringContent（WBS-02 exactly 12 domain slots，每 slot 独立 opaque object）──
// 每个 canonical 一级 slot 值是 opaque JSON object：值为合法 JSON object 文本，经
// RapidJSON DOM 解析后原样写入，内容与类型无损（R5）。空对象/空文本时合法省略。
RJValue serializeContentRj(const domain::engineering::EngineeringContent& c, RJAlloc& a)
{
    RJValue o(rapidjson::kObjectType);

    auto opaque = [&](const char* key, const std::string& blob) {
        if (blob.empty()) return;                      // 空 → 可选省略
        rapidjson::Document d(&a);
        // fail-closed（#2199 Round 4/5 Finding 2）：非空 opaque slot 必须是合法 JSON object；
        // 非法/非 object 不得 silent omit，canonical write 必须 throw。
        if (d.Parse(blob.c_str()).HasParseError() || !d.IsObject())
            throw std::runtime_error(
                std::string("canonical content opaque slot is not a JSON object: ") + key);
        o.AddMember(rapidjson::StringRef(key), RJValue().CopyFrom(d, a), a);
    };

    // exactly 12 slots：settings/definitions/objects/applications/presentation/data/
    // behavior/monitoring/semantics/resources/releaseConfig/provenance
    opaque("settings", c.settings);
    opaque("definitions", c.definitions);
    opaque("objects", c.objects);
    opaque("applications", c.applications);
    opaque("presentation", c.presentation);
    opaque("data", c.data);
    opaque("behavior", c.behavior);
    opaque("monitoring", c.monitoring);
    opaque("semantics", c.semantics);
    opaque("resources", c.resources);
    opaque("releaseConfig", c.releaseConfig);
    opaque("provenance", c.provenance);
    return o;
}

}  // namespace

std::string ProjectRepository::serializeProject(const domain::engineering::ProjectDocument& inDoc)
{
    // canonical writer 不修改入参：在局部副本上规整
    domain::engineering::ProjectDocument doc = inDoc;
    // canonical writer 保证 schemaVersion 严格为 1.0.0（R2）
    doc.schemaVersion = "1.0.0";

    rapidjson::Document d(rapidjson::kObjectType);
    auto& a = d.GetAllocator();

    // root additionalProperties=false 严格 7 envelopes（R2）
    rjAddStr(d, a, "schemaVersion", doc.schemaVersion);
    d.AddMember("metadata", serializeMetadataRj(doc.metadata, a), a);
    d.AddMember("revision", serializeRevisionRj(doc.revision, a), a);
    d.AddMember("content", serializeContentRj(doc.content, a), a);

    if (!doc.references.empty()) {
        // root references 只承载 EXTERNAL versioned dependency owner（WBS-03）。
        // INTRA_PROJECT 不重复登记进 root references。
        RJValue refs(rapidjson::kArrayType);
        for (const auto& r : doc.references) {
            if (r.scope != domain::engineering::ReferenceScope::External) continue;
            refs.PushBack(serializeReferenceRj(r, a), a);
        }
        if (!refs.Empty()) d.AddMember("references", std::move(refs), a);
    }
    if (doc.validation.has_value()) {
        // 复用既有 serializeValidation（projectId/revision/blockers/errors/warnings/suggestions/summary），
        // 解析为 RapidJSON Value 并入 canonical root（R4：canonical path 用 RapidJSON 输出）。
        std::string vtxt = serializeValidation(doc.validation.value());
        rapidjson::Document vd(&a);
        vd.Parse(vtxt.c_str());
        if (!vd.HasParseError() && vd.IsObject())
            d.AddMember("validation", RJValue().CopyFrom(vd, a), a);
    }
    if (!doc.extensions.empty()) {
        // extensions：namespaced opaque。value 以 JSON 文本保存，解析回 DOM 写入。
        // R6：malformed extension 不得静默字符串化（opaque-preserve 要求任意 JSON
        // value 的 JSON 类型与内容不被错误字符串化）——非法文本直接 fail-closed。
        RJValue ext(rapidjson::kObjectType);
        for (const auto& [k, v] : doc.extensions) {
            rapidjson::Document vd(&a);
            if (vd.Parse(v.c_str()).HasParseError()) {
                throw std::runtime_error(
                    "extensions opaque value must be valid JSON; cannot preserve malformed "
                    "text for key: " + k);
            }
            ext.AddMember(RJValue(k.c_str(), a), RJValue().CopyFrom(vd, a), a);
        }
        d.AddMember("extensions", std::move(ext), a);
    }

    // 注意：legacy/compat 镜像（model/assetReferences/deploymentProfileRef/
    // revisions/revisionNumber）不进入 canonical persisted root（R2）。

    rapidjson::StringBuffer buf;
    rapidjson::Writer<rapidjson::StringBuffer> writer(buf);
    d.Accept(writer);
    return std::string(buf.GetString(), buf.GetSize());
}

// #1222 F2：模型承载序列化入口（供 Designer ordinary save 使用）。
//
// `serializeProject` 只输出 canonical `content`，**不写** `doc.model`
// （见上方 R2 注释：compat 镜像不进 canonical root）。因此持有
// `ProjectModel` 的调用方必须先经 `encodeModelToContent` 编码。
// 该方法在本文件内是唯一 encoding 所有者，故由本类提供这一个薄入口，
// 避免 Designer 侧重造编码逻辑（HR-02：不得新增第二个 serializer）。
// 不新增 schema、不改 canonical 业务字段、不复制 M1~M6 编码。
std::string ProjectRepository::serializeProjectWithModel(
    const domain::engineering::ProjectDocument& doc)
{
    domain::engineering::ProjectDocument encoded = doc;
    encodeModelToContent(encoded);
    return serializeProject(encoded);
}

// ── #1222 F2 / D2：path-targeted canonical production seam（exactly one）──
//
// 复用本类唯一 serializer 与 #2684 唯一物理提交原语；Designer 只消费该 seam，
// 不再自行编排 serialize + commit + decode（否则构成第二 persistence owner）。
namespace {

/// #1222 Round-3 blocker 1：两种**明确区分**的提交真值语义。
///   CanonicalContent(0) —— `doc.content` 是持久化真值（通用 canonical 文档提交）；
///                           **不得**由派生 model 重新生成 content。
///   AuthoritativeModel(1) —— `doc.model` 是权威输入（显式 ProjectModel 更新契约）；
///                             经唯一 encodeModelToContent 编码为 canonical content。
constexpr int kPathAuthorityCanonicalContent = 0;
constexpr int kPathAuthorityAuthoritativeModel = 1;

}  // namespace

application::engineering::ProjectWriteOutcome
ProjectRepository::commitDocumentToPath(
    const domain::engineering::ProjectDocument& doc,
    const std::filesystem::path& target)
{
    return commitDocumentToPathImpl(doc, target, kPathAuthorityCanonicalContent);
}

application::engineering::ProjectWriteOutcome
ProjectRepository::commitProjectModelToPath(
    const domain::engineering::ProjectDocument& doc,
    const std::filesystem::path& target)
{
    return commitDocumentToPathImpl(doc, target, kPathAuthorityAuthoritativeModel);
}

application::engineering::ProjectWriteOutcome
ProjectRepository::commitDocumentToPathImpl(
    const domain::engineering::ProjectDocument& doc,
    const std::filesystem::path& target,
    int authority)
{
    // ── #1222 Round-3（HR-02 blocker @ 1e96df8f）：revision 链推进 ──────
    //
    // ordinary save 不能每次无脑铸新 revisionId + sequence=0 + 无 parent
    // （那只对**首次提交**成立）。对已是 canonical 的目标，必须在
    // candidate-before-commit 语义下推进 revision 链：
    //   new revisionId, sequence = previous+1, parentRevision = previous revisionId,
    //   sourceRevision 策略保留.
    // 前序事实唯一来源是**目标文件本身**（path-targeted，不同进程/无内存镜像亦成立）。
    domain::engineering::ProjectDocument candidate = doc;

    const auto previous = readDocumentFromPath(target);
    // #3094 F-02: a present but invalid/unreadable target is NOT a new project.
    // Reader tightening must never turn an old project into a "first save" that
    // silently overwrites its original bytes. Keep legacy/malformed targets
    // untouched and require an explicit migration/recovery operation instead.
    std::error_code targetStatusError;
    const auto targetStatus = std::filesystem::symlink_status(target, targetStatusError);
    if (targetStatusError && targetStatusError != std::errc::no_such_file_or_directory) {
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    }
    const bool targetPresent = targetStatus.type() != std::filesystem::file_type::not_found;
    if (targetPresent && !previous.has_value()) {
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    }
    if (previous.has_value()) {
        // 已存在 canonical 目标 ⇒ 视为既有工程。
        //
        // #1222 Round-3 P0-1（frozen D1）：**既有目标身份不可变**。
        //   * 输入为空/非 canonical ⇒ 继承既有身份；
        //   * 输入是**不同但语法有效**的 canonical id ⇒ **fail closed**
        //     （绝不改既有工程身份后落盘）。
        const std::string incomingId = candidate.metadata.id.value;
        const std::string existingId = previous->metadata.id.value;
        if (isCanonicalId(incomingId)) {
            if (incomingId != existingId) {
                return application::engineering::ProjectWriteOutcome::PreCommitFailure;
            }
        }
        candidate.metadata.id = previous->metadata.id;

        // #3095: sequence is signed int64. At the maximum legal value there is
        // no representable successor; fail closed before mutating candidate.
        if (previous->revision.sequence == std::numeric_limits<int64_t>::max()) {
            return application::engineering::ProjectWriteOutcome::PreCommitFailure;
        }
        const int64_t nextSeq = previous->revision.sequence + 1;
        candidate.revision.revisionId = generateCanonicalId();
        candidate.revision.sequence = nextSeq;
        candidate.revision.parentRevision = previous->revision.revisionId;
        candidate.revision.sourceRevision = previous->revision.sourceRevision;
        if (candidate.revision.committedAt.empty()) {
            candidate.revision.committedAt = std::to_string(nowSec());
        }
        if (candidate.revision.changeSummary.empty()) {
            candidate.revision.changeSummary = "Designer ordinary save";
        }
        candidate.revisionNumber = nextSeq;
        candidate.metadata.createdAt = previous->metadata.createdAt;
    } else {
        // 首次提交。
        if (!isCanonicalId(candidate.metadata.id.value)) {
            candidate.metadata.id.value = generateCanonicalId().value;
        }
        // #1222 Round-3 P0-2：若调用方携带的是**已建立的** #960 迁移
        // revision/provenance 事实（例如迁移产物），首次目标提交必须**保留**
        // 这些既有事实，不得清空重铸。只有真正的新 Designer 文档（无初始
        // revision）才在本处建立 sequence 0 / 无 parent 的初始 revision。
        const bool hasEstablishedRevision =
            isCanonicalId(candidate.revision.revisionId.value);
        if (hasEstablishedRevision) {
            // 保留 revisionId/sequence/parentRevision/sourceRevision 原样。
            candidate.revisionNumber = candidate.revision.sequence;
        } else {
            candidate.revision.revisionId = generateCanonicalId();
            candidate.revision.sequence = 0;
            candidate.revision.parentRevision = {};
            candidate.revision.sourceRevision = {};
            candidate.revisionNumber = 0;
        }
        if (candidate.revision.committedAt.empty()) {
            candidate.revision.committedAt = std::to_string(nowSec());
        }
    }
    candidate.metadata.updatedAt = nowSec();
    // revisions[] 仅是当前 revision envelope 的确定性派生投影（不建第二历史根）。
    candidate.revisions = deriveRevisionProjection(candidate);

    // Round-3：身份/修订链建立后，按 canonical 契约做**最终**校验
    // （唯一判定点；失败不落盘，既有文件保持 last-good）。
    if (!isValidProjectDocument(candidate)) {
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    }

    // 1) 唯一序列化路径。注意用 candidate（已推进 revision 链），而非原始 doc。
    //    #1222 Round-3 blocker 1：**由 authority 决定真值来源**：
    //      * CanonicalContent  —— canonical `content` 即真值，直接交唯一
    //        serializer（**绝不**跑 encodeModelToContent，否则 valid #960
    //        canonical content 会被派生 model 覆盖）；
    //      * AuthoritativeModel —— 显式 ProjectModel 更新契约，经唯一
    //        encodeModelToContent 把 model 编码为 canonical content。
    const std::string payload =
        (authority == kPathAuthorityAuthoritativeModel)
            ? serializeProjectWithModel(candidate)   // model 即真值
            : serializeProject(candidate);           // content 即真值

    // 2) 唯一物理提交原语（#2684）：三态原样透传，调用方不得压扁。
    const storage::PhysicalCommitResult commit =
        storage::commitFileAtomically(target, payload);

    switch (commit.status) {
    case storage::PhysicalCommitStatus::Committed:
        return application::engineering::ProjectWriteOutcome::Committed;
    case storage::PhysicalCommitStatus::PreCommitFailure:
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    case storage::PhysicalCommitStatus::OutcomeUnknownRecoveryRequired:
        // outcome-unknown 不得盲目再铸 revision：本函数**不**重试；
        // 由调用方进入 recovery-required，前序文件保持 last-good。
        return application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired;
    }
    return application::engineering::ProjectWriteOutcome::PreCommitFailure;
}

const char* ProjectRepository::projectDocumentReadStatusName(
    ProjectDocumentReadStatus status) noexcept
{
    switch (status) {
    case ProjectDocumentReadStatus::Ok:                 return "ok";
    case ProjectDocumentReadStatus::FileUnavailable:    return "file-unavailable";
    case ProjectDocumentReadStatus::NotCanonical:       return "not-canonical";
    case ProjectDocumentReadStatus::LegacyUnmigrated:   return "legacy-unmigrated";
    case ProjectDocumentReadStatus::UnsupportedVersion: return "unsupported-version";
    case ProjectDocumentReadStatus::InvalidOrCorrupt:   return "invalid-or-corrupt";
    }
    return "invalid-or-corrupt";
}

namespace {

/// canonical-shaped 判据（与 Designer ordinary open 的冻结语义一致）：
/// 根对象出现 `metadata` / `revision` / `content` 任一即为 canonical 专属 envelope。
/// 不得使用 `schemaVersion` 单键作为判据——legacy 文档同样携带该键。
bool isCanonicalShaped(const rapidjson::Document& d)
{
    return d.IsObject()
        && (d.HasMember("metadata") || d.HasMember("revision") || d.HasMember("content"));
}

/// 受支持的 legacy 形状判据（形状知识属本类，转换/迁移归 #960 legacy 转换器）。
///   * bare LegacyProjectV0：根即 legacy project（`projectId` + `pages`）；
///   * 历史 Qt wrapper：根含嵌套 `project` / `documentVersion` / `documentType`。
bool isLegacyShaped(const rapidjson::Document& d)
{
    if (!d.IsObject()) {
        return false;
    }
    const bool bare = d.HasMember("projectId") && d.HasMember("pages");
    const bool wrapper = d.HasMember("project") || d.HasMember("documentVersion")
        || d.HasMember("documentType");
    return bare || wrapper;
}

/// 解析失败时按原文特征判定 canonical-shaped（损坏 canonical 必须 fail-closed，
/// 绝不回落 legacy 重解释）。
bool rawTextCarriesCanonicalEnvelope(const std::string& json)
{
    return json.find("\"metadata\"") != std::string::npos
        || json.find("\"revision\"") != std::string::npos
        || json.find("\"content\"") != std::string::npos;
}

bool rawTextCarriesLegacyShape(const std::string& json)
{
    return json.find("\"projectId\"") != std::string::npos
        || json.find("\"documentVersion\"") != std::string::npos
        || json.find("\"documentType\"") != std::string::npos
        || json.find("\"project\"") != std::string::npos;
}

}  // namespace

// Only committed/path-based reads grant strict nested schema admission.
// Designer precommit model projections are not yet assigned final revisions.
static void requireUniqueCanonicalFields(const rapidjson::Value& object,
                                         const char* envelope);
static void requireCanonicalCoreFields(const rapidjson::Value& metadata,
                                       const rapidjson::Value& revision);

ProjectRepository::ProjectDocumentReadResult
ProjectRepository::readDocumentFromPathDiagnosed(const std::filesystem::path& target)
{
    return readDocumentFromPathDiagnosedImpl(target, nullptr);
}

ProjectRepository::ProjectDocumentReadResult
ProjectRepository::readDocumentFromPathDiagnosedImpl(
    const std::filesystem::path& target, std::string* validatedBytes)
{
    ProjectDocumentReadResult result;

    // An existing directory (or special file) may be openable by ifstream
    // on POSIX, but attempting to read it can throw or block. Reject it
    // before parsing and contain a read failure even if the path changes.
    std::error_code pathError;
    if (!std::filesystem::is_regular_file(target, pathError)) {
        result.status = ProjectDocumentReadStatus::FileUnavailable;
        result.detail = "project path is not a readable regular file";
        return result;
    }
    std::ifstream in(target, std::ios::binary);
    if (!in) {
        result.status = ProjectDocumentReadStatus::FileUnavailable;
        result.detail = "project file cannot be opened for reading";
        return result;
    }
    std::string json;
    try {
        json.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
    } catch (const std::ios_base::failure&) {
        result.status = ProjectDocumentReadStatus::FileUnavailable;
        result.detail = "project file could not be read completely";
        return result;
    }
    if (json.empty()) {
        result.status = ProjectDocumentReadStatus::FileUnavailable;
        result.detail = "project file is empty";
        return result;
    }

    rapidjson::Document d;
    d.Parse(json.data(), json.size());
    if (d.HasParseError() || !d.IsObject()) {
        // 无法解析（或根不是对象）：原文是否携带 canonical 专属 envelope 决定
        // 「损坏 canonical」还是「非 canonical / legacy 文本」。
        if (rawTextCarriesCanonicalEnvelope(json)) {
            result.status = ProjectDocumentReadStatus::InvalidOrCorrupt;
            result.detail = "canonical-shaped input is not a well-formed JSON object";
            return result;
        }
        if (rawTextCarriesLegacyShape(json)) {
            result.status = ProjectDocumentReadStatus::LegacyUnmigrated;
            result.detail = "legacy input is not a well-formed JSON object";
            return result;
        }
        result.status = ProjectDocumentReadStatus::NotCanonical;
        result.detail = "input is not a canonical project document";
        return result;
    }

    const bool canonicalShaped = isCanonicalShaped(d);
    if (!canonicalShaped) {
        if (isLegacyShaped(d)) {
            result.status = ProjectDocumentReadStatus::LegacyUnmigrated;
            result.detail = "legacy project shape requires engineering migration before Runtime use";
            if (d.HasMember("schemaVersion") && d["schemaVersion"].IsString()) {
                result.schemaVersion.assign(d["schemaVersion"].GetString(),
                                            d["schemaVersion"].GetStringLength());
            }
            return result;
        }
        result.status = ProjectDocumentReadStatus::NotCanonical;
        result.detail = "input carries no canonical project envelope";
        return result;
    }

    if (!d.HasMember("schemaVersion") || !d["schemaVersion"].IsString()) {
        result.status = ProjectDocumentReadStatus::InvalidOrCorrupt;
        result.detail = "canonical project requires a string schemaVersion";
        return result;
    }
    result.schemaVersion.assign(d["schemaVersion"].GetString(),
                                d["schemaVersion"].GetStringLength());
    if (result.schemaVersion != "1.0.0") {
        result.status = ProjectDocumentReadStatus::UnsupportedVersion;
        result.detail = "canonical project schemaVersion is not supported by this reader";
        return result;
    }

    // canonical-shaped 且版本为 1.0.0：唯一反序列化路径。任何失败确定性归为损坏。
    domain::engineering::ProjectDocument doc;
    try {
        // Reject duplicate authority keys before the decoder may visit a
        // different occurrence than the preflight validated. Never select an
        // arbitrary first/last metadata/revision from an ambiguous file.
        requireUniqueCanonicalFields(d, "root");
        if (d.HasMember("metadata") && d["metadata"].IsObject()
            && d.HasMember("revision") && d["revision"].IsObject()) {
            requireUniqueCanonicalFields(d["metadata"], "metadata");
            requireUniqueCanonicalFields(d["revision"], "revision");
            requireCanonicalCoreFields(d["metadata"], d["revision"]);
        }
        // Published presentation remains an opaque, extensible domain. Its
        // known page/item collections, when present, must nevertheless keep
        // their structural types. Otherwise a malformed array is projected
        // as an empty canvas and a later save can silently discard contents.
        if (d.HasMember("content") && d["content"].IsObject()) {
            const auto& content = d["content"];
            if (content.HasMember("presentation") && content["presentation"].IsObject()) {
                const auto& presentation = content["presentation"];
                if (presentation.HasMember("pages")) {
                    const auto& pages = presentation["pages"];
                    if (!pages.IsArray())
                        throw std::runtime_error("canonical presentation.pages must be an array");
                    for (const auto& page : pages.GetArray()) {
                        if (!page.IsObject())
                            throw std::runtime_error("canonical presentation page must be an object");
                        if (page.HasMember("items")) {
                            const auto& items = page["items"];
                            if (!items.IsArray())
                                throw std::runtime_error("canonical presentation page.items must be an array");
                            for (const auto& item : items.GetArray())
                                if (!item.IsObject())
                                    throw std::runtime_error("canonical presentation item must be an object");
                        }
                    }
                }
            }
        }
        doc = deserializeProject(json);
    } catch (const std::exception& exc) {
        result.status = ProjectDocumentReadStatus::InvalidOrCorrupt;
        result.detail = std::string("canonical project decode failed: ") + exc.what();
        return result;
    }

    // 本类唯一解码：canonical reader 只还原 7 envelopes，compat 镜像需在此派生。
    // 生产调用方（含 Designer/Runtime）**不得**再持有第二份 decode 逻辑。
    if (doc.model.objects.empty() && doc.model.pages.empty()
        && doc.model.tagBindings.empty() && doc.model.actions.empty()
        && doc.model.rules.empty() && doc.model.alarms.empty()
        && doc.model.trendConfigs.empty() && doc.model.adapterMappings.empty()) {
        doc.model = decodeModelFromContent(doc.content);
    }
    result.status = ProjectDocumentReadStatus::Ok;
    result.document = std::move(doc);
    result.detail.clear();
    if (validatedBytes != nullptr) {
        *validatedBytes = std::move(json);
    }
    return result;
}

ProjectRepository::ProjectDocumentCopyResult
ProjectRepository::copySavedDocumentToNewPath(
    const std::filesystem::path& source, const std::filesystem::path& target)
{
    using application::engineering::ProjectWriteOutcome;
    using storage::PhysicalCommitStatus;
    ProjectDocumentCopyResult result;
    std::string validatedBytes;
    const auto read = readDocumentFromPathDiagnosedImpl(source, &validatedBytes);
    result.sourceStatus = read.status;
    if (!read.ok()) {
        result.detail = read.detail;
        return result;
    }

    // No path existence check followed by replacing save: the atomic
    // publication itself enforces a new destination across writers.
    const auto write = storage::commitNewFileAtomically(target, validatedBytes);
    switch (write.status) {
    case PhysicalCommitStatus::Committed:
        result.outcome = ProjectWriteOutcome::Committed;
        break;
    case PhysicalCommitStatus::PreCommitFailure:
        result.outcome = ProjectWriteOutcome::PreCommitFailure;
        break;
    case PhysicalCommitStatus::OutcomeUnknownRecoveryRequired:
        result.outcome = ProjectWriteOutcome::OutcomeUnknownRecoveryRequired;
        break;
    }
    result.detail = write.detail;
    return result;
}

std::optional<domain::engineering::ProjectDocument>
ProjectRepository::readDocumentFromPath(const std::filesystem::path& target)
{
    auto diagnosed = readDocumentFromPathDiagnosed(target);
    if (!diagnosed.ok()) {
        return std::nullopt;
    }
    return std::optional<domain::engineering::ProjectDocument>(std::move(diagnosed.document));
}

// ═══════════════════════════════════════════════════════════════════
//  反序列化顶层: ProjectDocument（完整双向）
// ═══════════════════════════════════════════════════════════════════

// ── deserializeRevisionEnvelope（WBS-04）──
static huayan::domain::engineering::RevisionEnvelope deserializeRevisionEnvelopeRj(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::RevisionEnvelope r;
    auto getStr = [&](const char* k) -> std::string {
        if (v.HasMember(k) && v[k].IsString())
            return std::string(v[k].GetString(), v[k].GetStringLength());
        return std::string{};
    };
    auto getInt = [&](const char* k, std::int64_t def) -> std::int64_t {
        if (v.HasMember(k) && v[k].IsInt64()) return v[k].GetInt64();
        return def;
    };
    r.revisionId.value = getStr("revisionId");
    r.sequence = getInt("sequence", 0);
    auto parent = getStr("parentRevision");   if (!parent.empty()) r.parentRevision.value = parent;
    auto source = getStr("sourceRevision");   if (!source.empty()) r.sourceRevision.value = source;
    r.committedAt = getStr("committedAt");
    r.committedBy = getStr("committedBy");
    r.changeSummary = getStr("changeSummary");
    return r;
}

// ── deserializeVersionRequirement（ADR-HY-015 EXACT|RANGE）──
static huayan::domain::engineering::VersionRequirement deserializeVersionRequirementRj(
    const rapidjson::Value& v)
{
    huayan::domain::engineering::VersionRequirement vr;
    if (v.HasMember("kind") && v["kind"].IsString()) {
        std::string kind(v["kind"].GetString(), v["kind"].GetStringLength());
        // 冻结 grammar 严格枚举：EXACT / RANGE。禁止 latest/current/newest/
        // wildcard / implicit latest（R7）。未知 kind 视为契约违反，fail-closed。
        if (kind == "EXACT") {
            vr.kind = huayan::domain::engineering::VersionRequirementKind::Exact;
        } else if (kind == "RANGE") {
            vr.kind = huayan::domain::engineering::VersionRequirementKind::Range;
        } else {
            throw std::runtime_error(
                "VersionRequirement kind not in frozen grammar {EXACT,RANGE}: " + kind);
        }
    } else {
        throw std::runtime_error(
            "VersionRequirement requires explicit kind (EXACT|RANGE); implicit latest forbidden");
    }
    auto getStr = [&](const char* k) -> std::string {
        if (v.HasMember(k) && v[k].IsString())
            return std::string(v[k].GetString(), v[k].GetStringLength());
        return std::string{};
    };
    // 冻结 grammar 的取值约束（R7）：与 schema oneOf 同形。
    // EXACT 必须携带 exactVersion；RANGE 必须携带 minInclusive 与/或 maxExclusive。
    // 缺失即 fail-closed，不得构造空版本需求。
    if (vr.kind == huayan::domain::engineering::VersionRequirementKind::Exact) {
        vr.exactVersion = getStr("exactVersion");
        if (vr.exactVersion.empty())
            throw std::runtime_error(
                "VersionRequirement EXACT requires exactVersion (pattern MAJOR.MINOR.PATCH)");
    } else {
        vr.minInclusive = getStr("minInclusive");
        vr.maxExclusive = getStr("maxExclusive");
        if (vr.minInclusive.empty() && vr.maxExclusive.empty())
            throw std::runtime_error(
                "VersionRequirement RANGE requires minInclusive and/or maxExclusive");
    }
    return vr;
}

// ── deserializeReferences（WBS-03）──
static std::vector<huayan::domain::engineering::ReferenceSpec> deserializeReferencesRj(
    const rapidjson::Value& arr)
{
    std::vector<huayan::domain::engineering::ReferenceSpec> out;
    if (!arr.IsArray()) return out;
    for (const auto& v : arr.GetArray()) {
        if (!v.IsObject()) continue;
        huayan::domain::engineering::ReferenceSpec r;
        auto getStr = [&](const char* k) -> std::string {
            if (v.HasMember(k) && v[k].IsString())
                return std::string(v[k].GetString(), v[k].GetStringLength());
            return std::string{};
        };
        // fail-closed（R7）：scope/requirement 必须显式、合法，不得隐式默认。
        // root references 只承载 EXTERNAL（WBS-03）；INTRA_PROJECT 不得登记进 root
        // references，schema enum 亦仅 EXTERNAL。
        auto scope = getStr("scope");
        if (scope == "EXTERNAL") {
            r.scope = huayan::domain::engineering::ReferenceScope::External;
        } else if (scope == "INTRA_PROJECT") {
            throw std::runtime_error(
                "root references must be EXTERNAL; INTRA_PROJECT not allowed in root references (WBS-03)");
        } else {
            throw std::runtime_error(
                "ReferenceSpec scope must be EXTERNAL (got: " + scope + ")");
        }
        auto req = getStr("requirement");
        if (req == "REQUIRED") {
            r.requirement = huayan::domain::engineering::ReferenceRequirement::Required;
        } else if (req == "OPTIONAL") {
            r.requirement = huayan::domain::engineering::ReferenceRequirement::Optional;
        } else {
            throw std::runtime_error(
                "ReferenceSpec requirement must be REQUIRED|OPTIONAL (got: " + req + ")");
        }
        r.targetKind = getStr("targetKind");
        r.targetIdentity.value = getStr("targetIdentity");
        if (v.HasMember("versionRequirement") && v["versionRequirement"].IsObject())
            r.versionRequirement = deserializeVersionRequirementRj(v["versionRequirement"]);
        else
            throw std::runtime_error(
                "ReferenceSpec requires explicit versionRequirement (EXACT|RANGE); implicit latest forbidden");
        r.resolvedVersion = getStr("resolvedVersion");
        r.dependencyRef = getStr("dependencyRef");
        r.integrity = getStr("integrity");
        out.push_back(std::move(r));
    }
    return out;
}

// ── deserializeContent（WBS-02 exactly 12 domains；每 domain 独立 opaque object）──
static const char* kContentSlots[] = {
    "settings", "definitions", "objects", "applications", "presentation",
    "data", "behavior", "monitoring", "semantics", "resources",
    "releaseConfig", "provenance"};

static huayan::domain::engineering::EngineeringContent deserializeContentRj(const rapidjson::Value& content)
{
    huayan::domain::engineering::EngineeringContent c;
    // fail-closed（#2199 Round 4/5 Finding 2）：content 必须是 object。
    if (!content.IsObject())
        throw std::runtime_error("canonical ProjectDocument content must be an object");

    // opaque-preserve：把任意 slot 值序列化为 JSON 文本存入对应 std::string 字段，
    // round-trip 经 RapidJSON DOM 重新解析，类型与内容无损（R4/R6）。
    auto toStr = [&](const rapidjson::Value& v) -> std::string {
        rapidjson::StringBuffer buf;
        rapidjson::Writer<rapidjson::StringBuffer> w(buf);
        v.Accept(w);
        return std::string(buf.GetString(), buf.GetSize());
    };
    // fail-closed（#2199 Round 4/5 Finding 2 / Round 5/5 F2）：任一已存在 canonical slot
    // 若 value 非 object，包括 JSON null，canonical reader 必须 throw，
    // 不得 silent omit / silent accept（null 同样视为非法非 object）。
    auto readSlot = [&](const char* key, std::string& dst) {
        if (!content.HasMember(key)) return;
        const auto& v = content[key];
        if (!v.IsObject())
            throw std::runtime_error(
                std::string("canonical content slot must be an object: ") + key);
        dst = toStr(v);
    };

    readSlot("settings", c.settings);
    readSlot("definitions", c.definitions);
    readSlot("objects", c.objects);
    readSlot("applications", c.applications);
    readSlot("presentation", c.presentation);
    readSlot("data", c.data);
    readSlot("behavior", c.behavior);
    readSlot("monitoring", c.monitoring);
    readSlot("semantics", c.semantics);
    readSlot("resources", c.resources);
    readSlot("releaseConfig", c.releaseConfig);
    readSlot("provenance", c.provenance);

    // closed core：允许的 content 一级键已穷举于 kContentSlots（exactly 12）。
    // 其余未知 content domain：fail-closed（R5：不得发明第二层协议/拆子一级 domain）。
    for (auto it = content.MemberBegin(); it != content.MemberEnd(); ++it) {
        std::string k(it->name.GetString(), it->name.GetStringLength());
        bool allowed = false;
        for (const char* s : kContentSlots)
            if (k == s) { allowed = true; break; }
        if (!allowed)
            throw std::runtime_error("canonical content unknown domain not allowed: " + k);
    }
    return c;
}

namespace {
// canonical 1.0.0 persisted root 严格 7 envelopes（WBS-01 / R2）：
//   schemaVersion / metadata / revision / content（REQUIRED）
//   references / validation / extensions（OPTIONAL）
// legacy/compat 镜像字段（model/assetReferences/deploymentProfileRef/revisions/
// revisionNumber）不属于 canonical root；reader 遇到即 fail-closed（R2），
// 其兼容迁移由 #960 bridge 承担，不得在 canonical reader 内回填（第二事实源）。
const char* kCanonicalRootKeys[] = {
    "schemaVersion", "metadata", "revision", "content",
    "references", "validation", "extensions"};
bool isCanonicalRootKey(const std::string& k)
{
    for (const auto* p : kCanonicalRootKeys)
        if (k == p) return true;
    return false;
}
}  // namespace


// These small, closed authority envelopes cannot contain duplicate keys.
// RapidJSON FindMember()/operator[] may see a different occurrence than the
// loop-based deserializer; an ambiguous identity/revision is invalid.
static void requireUniqueCanonicalFields(const rapidjson::Value& object,
                                         const char* envelope)
{
    if (!object.IsObject()) return; // existing required-type check diagnoses this
    for (auto it = object.MemberBegin(); it != object.MemberEnd(); ++it) {
        const std::string_view current(it->name.GetString(),
                                       it->name.GetStringLength());
        for (auto prev = object.MemberBegin(); prev != it; ++prev) {
            if (current == std::string_view(prev->name.GetString(),
                                            prev->name.GetStringLength())) {
                throw std::runtime_error(std::string("duplicate canonical ")
                                         + envelope + " field: "
                                         + std::string(current));
            }
        }
    }
}

// The canonical Reader is the only place that can grant writable-open.
// Keep its nested envelope preflight aligned with project-document.schema.json
// instead of letting missing fields silently become domain default values.
static void requireCanonicalCoreFields(const rapidjson::Value& metadata,
                                const rapidjson::Value& revision)
{
    using ::huayan::domain::engineering::isCanonicalId;
    auto require = [](const rapidjson::Value& obj, const char* field,
                      const char* domain) -> const rapidjson::Value& {
        const auto it = obj.FindMember(field);
        if (it == obj.MemberEnd()) {
            throw std::runtime_error(std::string("canonical ") + domain
                                     + " missing required field: " + field);
        }
        return it->value;
    };
    auto requireId = [&](const rapidjson::Value& obj, const char* field,
                         const char* domain) {
        const auto& value = require(obj, field, domain);
        if (!value.IsString()
            || !isCanonicalId(std::string_view(value.GetString(),
                                               value.GetStringLength()))) {
            throw std::runtime_error(std::string("canonical ") + domain
                                     + "." + field + " must be lowercase UUIDv4");
        }
    };
    auto requireString = [&](const rapidjson::Value& obj, const char* field,
                             const char* domain, bool nonempty) {
        const auto& value = require(obj, field, domain);
        if (!value.IsString() || (nonempty && value.GetStringLength() == 0)) {
            throw std::runtime_error(std::string("canonical ") + domain
                                     + "." + field + " must be a valid string");
        }
    };

    requireId(metadata, "id", "metadata");
    requireString(metadata, "name", "metadata", true);
    static const char* kMetadataKeys[] = {
        "id", "name", "description", "industry", "scenario"};
    for (auto it = metadata.MemberBegin(); it != metadata.MemberEnd(); ++it) {
        bool known = false;
        for (const char* allowed : kMetadataKeys) {
            if (std::string_view(it->name.GetString(),
                                 it->name.GetStringLength()) == allowed) {
                known = true;
                break;
            }
        }
        if (!known) {
            throw std::runtime_error(
                std::string("canonical metadata unknown field: ") + it->name.GetString());
        }
        const std::string_view name(it->name.GetString(), it->name.GetStringLength());
        if ((name == "description" || name == "industry" || name == "scenario")
            && !it->value.IsString()) {
            throw std::runtime_error(
                std::string("canonical metadata field must be string: ") + it->name.GetString());
        }
    }

    requireId(revision, "revisionId", "revision");
    const auto& sequence = require(revision, "sequence", "revision");
    if (!sequence.IsInt64() || sequence.GetInt64() < 0) {
        throw std::runtime_error("canonical revision.sequence must be nonnegative integer");
    }
    requireString(revision, "committedAt", "revision", false);
    requireString(revision, "committedBy", "revision", false);
    requireString(revision, "changeSummary", "revision", false);
    static const char* kRevisionKeys[] = {
        "revisionId", "sequence", "parentRevision", "sourceRevision",
        "committedAt", "committedBy", "changeSummary"};
    for (auto it = revision.MemberBegin(); it != revision.MemberEnd(); ++it) {
        bool known = false;
        for (const char* allowed : kRevisionKeys) {
            if (std::string_view(it->name.GetString(),
                                 it->name.GetStringLength()) == allowed) {
                known = true;
                break;
            }
        }
        if (!known) {
            throw std::runtime_error(
                std::string("canonical revision unknown field: ") + it->name.GetString());
        }
        const std::string_view name(it->name.GetString(), it->name.GetStringLength());
        if ((name == "parentRevision" || name == "sourceRevision")
            && !it->value.IsString() && !it->value.IsNull()) {
            throw std::runtime_error(
                std::string("canonical revision reference must be string or null: ")
                + it->name.GetString());
        }
    }
}

domain::engineering::ProjectDocument ProjectRepository::deserializeProject(const std::string& json)
{
    domain::engineering::ProjectDocument doc;
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject())
        throw std::runtime_error("canonical ProjectDocument must be a JSON object");

    std::string seenSchemaVersion;
    bool hasSchemaVersion = false;
    bool hasMetadata = false;
    bool hasRevision = false;
    bool hasContent = false;

    for (auto it = d.MemberBegin(); it != d.MemberEnd(); ++it) {
    std::string key(it->name.GetString(), it->name.GetStringLength());
    const auto& v = it->value;

    // fail-closed：canonical persisted root 严格 7 envelopes（R2）。
    // 未知 root 字段，含 legacy/compat 镜像（model/assetReferences/
    // deploymentProfileRef/revisions/revisionNumber），一律拒绝，不得回填。
    if (!isCanonicalRootKey(key))
        throw std::runtime_error(
            "canonical ProjectDocument root must be one of 7 envelopes, found: " + key);

    auto toJson = [&](const rapidjson::Value& val) -> std::string {
        rapidjson::StringBuffer buf;
        rapidjson::Writer<rapidjson::StringBuffer> w(buf);
        val.Accept(w);
        return std::string(buf.GetString(), buf.GetSize());
    };

    if (key == "schemaVersion") {
        if (v.IsString()) { seenSchemaVersion = std::string(v.GetString(), v.GetStringLength()); hasSchemaVersion = true; }
    } else if (key == "metadata") {
        // fail-closed（#2199 Round 4/5 Finding 1）：metadata REQUIRED 且必须是 object。
        if (!v.IsObject())
            throw std::runtime_error("canonical ProjectDocument metadata must be an object");
        hasMetadata = true;
        doc.metadata = deserializeMetadataRj(toJson(v));
    } else if (key == "revision") {
        // fail-closed（#2199 Round 4/5 Finding 1）：revision REQUIRED 且必须是 object。
        if (!v.IsObject())
            throw std::runtime_error("canonical ProjectDocument revision must be an object");
        hasRevision = true;
        doc.revision = deserializeRevisionEnvelopeRj(v);
    } else if (key == "content") {
        // fail-closed（#2199 Round 4/5 Finding 1）：content REQUIRED 且必须是 object。
        if (!v.IsObject())
            throw std::runtime_error("canonical ProjectDocument content must be an object");
        hasContent = true;
        doc.content = deserializeContentRj(v);
    } else if (key == "references") {
            doc.references = deserializeReferencesRj(v);
        } else if (key == "validation") {
            if (v.IsObject()) doc.validation = deserializeValidation(toJson(v));
        } else if (key == "extensions") {
            if (v.IsObject()) {
                for (auto eit = v.MemberBegin(); eit != v.MemberEnd(); ++eit) {
                    std::string ek(eit->name.GetString(), eit->name.GetStringLength());
                    // R6：opaque-preserve。把任意 JSON value 序列化为 JSON 文本保存，
                    // round-trip 经 RapidJSON DOM 重新解析，保持类型不丢失。
                    doc.extensions[ek] = toJson(eit->value);
                }
            }
        }
        // 注意：legacy/compat root 镜像字段（model/assetReferences/deploymentProfileRef/
        // revisions/revisionNumber）在 isCanonicalRootKey 处已 fail-closed（R2），
        // 不会在这里回填成 canonical 第二事实源；其兼容迁移由 #960 bridge 承担。
    }

    // fail-closed：缺 schemaVersion 的 Existing/Legacy 输入不得默认补成 1.0.0
    if (!hasSchemaVersion) {
        throw std::runtime_error(
            "canonical ProjectDocument missing required schemaVersion; "
            "pre-canonical/legacy input must not be coerced to 1.0.0");
    }
    // fail-closed：unsupported / future schema 不得 writable-open
    if (seenSchemaVersion != "1.0.0") {
        throw std::runtime_error(
            "unsupported ProjectDocument schemaVersion: " + seenSchemaVersion
            + "; canonical writer supports exactly 1.0.0");
    }
    // fail-closed（#2199 Round 4/5 Finding 1）：4 个 REQUIRED root envelopes 必须齐备，
    // 缺失任一即 throw，不得 silent-default。
    if (!hasMetadata)
        throw std::runtime_error("canonical ProjectDocument missing required envelope: metadata");
    if (!hasRevision)
        throw std::runtime_error("canonical ProjectDocument missing required envelope: revision");
    if (!hasContent)
        throw std::runtime_error("canonical ProjectDocument missing required envelope: content");
    doc.schemaVersion = seenSchemaVersion;
    return doc;
}

// ═══════════════════════════════════════════════════════════════════
//  序列化 ValidationItem / ValidationResult
// ═══════════════════════════════════════════════════════════════════

static std::string serializeValidationItem(const huayan::domain::engineering::ValidationItem& item)
{
    std::ostringstream oss;
    oss << "{"
        << "\"severity\":" << static_cast<int>(item.severity) << ","
        << "\"code\":\"" << ProjectRepository::escapeJson(item.code) << "\","
        << "\"category\":\"" << ProjectRepository::escapeJson(item.category) << "\","
        << "\"message\":\"" << ProjectRepository::escapeJson(item.message) << "\","
        << "\"sourceId\":\"" << ProjectRepository::escapeJson(item.sourceId) << "\","
        << "\"suggestion\":\"" << ProjectRepository::escapeJson(item.suggestion) << "\""
        << "}";
    return oss.str();
}

static huayan::domain::engineering::ValidationItem deserializeValidationItem(const std::string& json)
{
    huayan::domain::engineering::ValidationItem item;
    item.severity = static_cast<huayan::domain::engineering::ValidationSeverity>(
        findIntField(json, "severity"));
    item.code = findStringField(json, "code");
    item.category = findStringField(json, "category");
    item.message = findStringField(json, "message");
    item.sourceId = findStringField(json, "sourceId");
    item.suggestion = findStringField(json, "suggestion");
    return item;
}

static std::string serializeValidationItems(const std::vector<huayan::domain::engineering::ValidationItem>& items)
{
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < items.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeValidationItem(items[i]);
    }
    oss << "]";
    return oss.str();
}

static std::vector<huayan::domain::engineering::ValidationItem> deserializeValidationItems(
    const std::string& json)
{
    std::vector<huayan::domain::engineering::ValidationItem> items;
    size_t pos = 0;
    auto arr = readArray(json, pos);
    if (arr.empty()) return items;
    size_t p = 1;
    while (p < arr.size()) {
        skipWs(arr, p);
        if (p >= arr.size() || arr[p] == ']') break;
        auto obj = readObject(arr, p);
        if (!obj.empty())
            items.push_back(deserializeValidationItem(obj));
        skipWs(arr, p);
        if (p < arr.size() && arr[p] == ',') ++p;
    }
    return items;
}

std::string ProjectRepository::serializeValidation(const domain::engineering::ModelValidationResult& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"projectId\":\"" << escapeJson(r.projectId) << "\","
        << "\"revision\":" << r.revision << ","
        << "\"blockers\":" << serializeValidationItems(r.blockers) << ","
        << "\"errors\":" << serializeValidationItems(r.errors) << ","
        << "\"warnings\":" << serializeValidationItems(r.warnings) << ","
        << "\"suggestions\":" << serializeValidationItems(r.suggestions) << ","
        << "\"summary\":\"" << escapeJson(r.summary) << "\""
        << "}";
    return oss.str();
}

domain::engineering::ModelValidationResult ProjectRepository::deserializeValidation(const std::string& json)
{
    domain::engineering::ModelValidationResult r;
    r.projectId = findStringField(json, "projectId");
    r.revision = findIntField(json, "revision");
    r.summary = findStringField(json, "summary");

    size_t pos = 0;
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == '{') ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);

        // #983：items 数组必须从**当前游标**读取（pos 已在 '[' 上）。此前把整段
        // validation 对象文本再次交给 items 解析器（该函数从 pos=0 期望 '['），
        // 于是 blockers/errors/... 恒为空 —— Runtime 无法据 canonical validation
        // envelope 报出「canonical validation/reference failure」。此处按同一解析器
        // 语义取数组子串，不新增第二个解析器、不改 canonical schema。
        if (key == "blockers" || key == "errors" || key == "warnings"
            || key == "suggestions") {
            auto items = deserializeValidationItems(readArray(json, pos));
            if (key == "blockers")         r.blockers = std::move(items);
            else if (key == "errors")      r.errors = std::move(items);
            else if (key == "warnings")    r.warnings = std::move(items);
            else                           r.suggestions = std::move(items);
        } else {
            skipValue(json, pos);
        }

        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }

    return r;
}

// ═══════════════════════════════════════════════════════════════════
//  序列化 Snapshot（完整双向：含 model、assetReferences）
// ═══════════════════════════════════════════════════════════════════

std::string ProjectRepository::serializeSnapshot(const domain::engineering::ProjectSnapshot& s)
{
    std::ostringstream oss;
    oss << "{"
        << "\"snapshotId\":\"" << escapeJson(s.snapshotId) << "\","
        << "\"projectId\":\"" << escapeJson(s.projectId) << "\","
        << "\"revision\":" << s.revision << ","
        << "\"model\":" << serializeModel(s.model) << ","
        << "\"assetReferences\":[";
    for (size_t i = 0; i < s.assetReferences.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeAssetRef(s.assetReferences[i]);
    }
    oss << "],"
        << "\"createdAt\":" << s.createdAt
        << "}";
    return oss.str();
}

domain::engineering::ProjectSnapshot ProjectRepository::deserializeSnapshot(const std::string& json)
{
    domain::engineering::ProjectSnapshot snap;
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return snap;
    ++pos;

    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);

        if (key == "snapshotId") {
            snap.snapshotId = parseString(json, pos);
        } else if (key == "projectId") {
            snap.projectId = parseString(json, pos);
        } else if (key == "revision") {
            snap.revision = parseInt(json, pos);
        } else if (key == "model") {
            auto sub = readObject(json, pos);
            if (!sub.empty()) snap.model = deserializeModel(sub);
        } else if (key == "assetReferences") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items) {
                huayan::domain::engineering::AssetReferenceItem ref;
                ref.assetId = findStringField(sub, "assetId");
                ref.assetVersion = findStringField(sub, "assetVersion");
                ref.packageId = findStringField(sub, "packageId");
                snap.assetReferences.push_back(std::move(ref));
            }
        } else if (key == "createdAt") {
            snap.createdAt = parseInt(json, pos);
        } else {
            skipValue(json, pos);
        }

        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }

    return snap;
}

// ═══════════════════════════════════════════════════════════════════
//  跨平台 localtime
// ═══════════════════════════════════════════════════════════════════

std::tm ProjectRepository::localTimeSafe(std::time_t t)
{
    std::tm tm{};
#ifdef _WIN32
    ::localtime_s(&tm, &t);
#else
    ::localtime_r(&t, &tm);
#endif
    return tm;
}

// ═══════════════════════════════════════════════════════════════════
//  构造与磁盘加载
// ═══════════════════════════════════════════════════════════════════

ProjectRepository::ProjectRepository(std::filesystem::path storageRoot)
    : m_storageRoot(std::move(storageRoot))
{
    std::filesystem::create_directories(m_storageRoot);
    loadFromDisk();
}

void ProjectRepository::loadFromDisk()
{
    if (!std::filesystem::exists(m_storageRoot))
        return;

    for (const auto& entry : std::filesystem::directory_iterator(m_storageRoot)) {
        if (!entry.is_directory()) continue;
        const auto projJson = entry.path() / "project.json";
        if (!std::filesystem::exists(projJson)) continue;

        // 启动恢复与 Designer/Runtime 普通打开必须由同一个 canonical Reader
        // 判定，不得直接调用宽松的 precommit deserializer 放行损坏工程。
        const auto read = readDocumentFromPathDiagnosed(projJson);
        if (!read.ok()) {
            // 保留原始文件供诊断/迁移，绝不因扫描失败覆盖或删除用户数据。
            std::cerr << "[ProjectRepository] skip unloadable project "
                      << projJson.string() << ": " << read.detail << '\n';
            continue; // 同项目 validation/snapshot 亦不得成为孤立可见事实
        }
        auto doc = std::move(read.document);
        // Service-managed storage path is <root>/<projectId>/project.json.
        // A misplaced valid document must not silently steal/overwrite the
        // identity of another project when the directory scan order changes.
        if (entry.path().filename().string() != doc.metadata.id.value) {
            std::cerr << "[ProjectRepository] skip identity/path mismatch "
                      << projJson.string() << ": metadata.id="
                      << doc.metadata.id.value << '\n';
            continue; // preserve bytes; no validation/snapshot orphan facts
        }
        if (m_projects.contains(doc.metadata.id.value)) {
            std::cerr << "[ProjectRepository] skip duplicate project identity "
                      << projJson.string() << ": metadata.id="
                      << doc.metadata.id.value << '\n';
            continue;
        }
        const std::string canonicalId = doc.metadata.id.value;
        m_projects.emplace(canonicalId, std::move(doc));

        // Auxiliary facts belong exclusively to the already-admitted
        // canonical project. Never trust a validation/snapshot file's claimed
        // projectId to inject facts into another project's in-memory index.
        const auto valJson = entry.path() / "validation.json";
        if (std::filesystem::exists(valJson)) {
            try {
                const auto valContent = readFile(valJson);
                if (!valContent.empty()) {
                    auto val = deserializeValidation(valContent);
                    if (val.projectId == canonicalId) {
                        m_validations.emplace(canonicalId, std::move(val));
                    } else {
                        std::cerr << "[ProjectRepository] skip validation owner mismatch "
                                  << valJson.string() << '\n';
                    }
                }
            } catch (const std::exception& e) {
                std::cerr << "[ProjectRepository] skip invalid validation "
                          << valJson.string() << ": " << e.what() << '\n';
            }
        }

        // Historical snapshots may refer to earlier revisions, but never to
        // another project, nor to an ID different from their persisted name.
        const auto snapDir = entry.path() / "snapshots";
        if (std::filesystem::exists(snapDir) && std::filesystem::is_directory(snapDir)) {
            for (const auto& snapEntry : std::filesystem::directory_iterator(snapDir)) {
                if (!snapEntry.is_regular_file()) continue;
                if (snapEntry.path().extension() != ".json") continue;
                try {
                    const auto snapContent = readFile(snapEntry.path());
                    if (snapContent.empty()) continue;
                    auto snap = deserializeSnapshot(snapContent);
                    if (snap.projectId != canonicalId
                        || snap.snapshotId.empty()
                        || snapEntry.path().stem().string() != snap.snapshotId
                        || m_snapshots.contains(snap.snapshotId)) {
                        std::cerr << "[ProjectRepository] skip snapshot ownership/identity mismatch "
                                  << snapEntry.path().string() << '\n';
                        continue;
                    }
                    const auto snapshotId = snap.snapshotId;
                    m_snapshots.emplace(snapshotId, std::move(snap));
                } catch (const std::exception& e) {
                    std::cerr << "[ProjectRepository] skip invalid snapshot "
                              << snapEntry.path().string() << ": " << e.what() << '\n';
                }
            }
        }
    }
}

// ═══════════════════════════════════════════════════════════════════
//  文件路径
// ═══════════════════════════════════════════════════════════════════

std::filesystem::path ProjectRepository::projectDir(std::string_view projectId) const
{
    return m_storageRoot / std::string(projectId);
}

std::filesystem::path ProjectRepository::projectJsonPath(std::string_view projectId) const
{
    return projectDir(projectId) / "project.json";
}

std::filesystem::path ProjectRepository::validationJsonPath(std::string_view projectId) const
{
    return projectDir(projectId) / "validation.json";
}

std::filesystem::path ProjectRepository::snapshotsDir(std::string_view projectId) const
{
    return projectDir(projectId) / "snapshots";
}

std::filesystem::path ProjectRepository::snapshotJsonPath(std::string_view projectId,
                                                           std::string_view snapshotId) const
{
    return snapshotsDir(projectId) / (std::string(snapshotId) + ".json");
}

// ═══════════════════════════════════════════════════════════════════
//  原子写入（#2684：唯一物理提交原语，见 PhysicalFileCommit.h）
// ═══════════════════════════════════════════════════════════════════

/// 唯一物理原子提交（R1/R4）：委托 infrastructure 原语，禁止任何第二套
/// `.tmp + rename` 或 delete-then-rename 回退。
///
/// #2684 R5（Round-3 blocker 2）：这是**异常 façade**，只允许把结果映射为
/// 抛错/成功；OutcomeUnknown 必须以 typed recovery-required error 退出，绝不
/// 降级为普通 `std::runtime_error`。
static void commitOrThrow(const std::filesystem::path& path, const std::string& content)
{
    const auto outcome =
        huayan::infrastructure::storage::commitFileAtomically(path, content);
    if (outcome.committed()) return;
    if (outcome.status
        == huayan::infrastructure::storage::PhysicalCommitStatus::
            OutcomeUnknownRecoveryRequired) {
        throw application::engineering::ProjectRecoveryRequiredError(
            path.string() + ": " + outcome.detail);
    }
    throw std::runtime_error(
        "atomic commit failed (" + outcome.detail + "): " + path.string());
}

/// 仅委托唯一原语（不复制任何事务/提交逻辑）。
static huayan::infrastructure::storage::PhysicalCommitResult tryAtomicWrite(
    const std::filesystem::path& path, const std::string& content)
{
    return huayan::infrastructure::storage::commitFileAtomically(path, content);
}

void ProjectRepository::flushProject(const domain::engineering::ProjectDocument& doc)
{
    auto dir = projectDir(doc.metadata.id.value);
    std::filesystem::create_directories(dir);
    commitOrThrow(projectJsonPath(doc.metadata.id.value), serializeProject(doc));
}

/// R6：物理提交成功**之后**才更新权威内存态（绝不反向）。
/// Round-3 blocker 2：作为 `updateAndFlushOutcome` 的**代理**；OutcomeUnknown
/// 以 typed recovery error 传播，不再被静默吞掉。
void ProjectRepository::updateAndFlush(const std::string& projectId,
                                        domain::engineering::ProjectDocument doc)
{
    const auto outcome = updateAndFlushOutcome(projectId, std::move(doc));
    if (outcome == application::engineering::ProjectWriteOutcome::Committed) return;
    if (outcome
        == application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired) {
        throw application::engineering::ProjectRecoveryRequiredError(
            "updateAndFlush " + projectId);
    }
    throw std::runtime_error("updateAndFlush pre-commit failure: " + projectId);
}

/// R6 稳定结果版本（代理）：仅 Committed 为 true；OutcomeUnknown 以 typed
/// recovery error 传播（禁止 false）。
bool ProjectRepository::updateAndFlushStable(const std::string& projectId,
                                             domain::engineering::ProjectDocument doc)
{
    const auto outcome = updateAndFlushOutcome(projectId, std::move(doc));
    if (outcome
        == application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired) {
        throw application::engineering::ProjectRecoveryRequiredError(
            "updateAndFlushStable " + projectId);
    }
    return outcome == application::engineering::ProjectWriteOutcome::Committed;
}

/// #2684 R5/R6（Round-3 blocker 1/2）：**唯一 ProjectDocument 事务实现**
/// （candidate-before-commit 语义；三态结果）。其余写路径只能代理本方法，
/// 不得复制其事务逻辑。
application::engineering::ProjectWriteOutcome ProjectRepository::updateAndFlushOutcome(
    const std::string& projectId, domain::engineering::ProjectDocument doc)
{
    auto dir = projectDir(projectId);
    std::filesystem::create_directories(dir);
    const auto outcome =
        tryAtomicWrite(projectJsonPath(projectId), serializeProject(doc));
    switch (outcome.status) {
    case huayan::infrastructure::storage::PhysicalCommitStatus::Committed:
        m_projects[projectId] = std::move(doc);
        return application::engineering::ProjectWriteOutcome::Committed;
    case huayan::infrastructure::storage::PhysicalCommitStatus::PreCommitFailure:
        // last-good 保留（内存+磁盘）；可安全重试。
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    case huayan::infrastructure::storage::PhysicalCommitStatus::
        OutcomeUnknownRecoveryRequired:
    default:
        // 提交点可能已越过；不得按普通失败重试，需 RecoveryRequired 流程。
        return application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired;
    }
}

// ═══════════════════════════════════════════════════════════════════
//  接口实现
// ═══════════════════════════════════════════════════════════════════

domain::engineering::ProjectMetadata ProjectRepository::createProject(
    const domain::engineering::ProjectDocument& doc)
{
    std::lock_guard<std::mutex> lock(m_mutex);

    domain::engineering::ProjectDocument stored = doc;
    const auto now = nowSec();

    // canonical writer：metadata.id 必须是合法 CanonicalId（lowercase RFC 9562 UUIDv4）
    if (!isCanonicalId(stored.metadata.id.value)) {
        stored.metadata.id.value = generateCanonicalId().value;
    }
    stored.schemaVersion = "1.0.0";
    stored.metadata.createdAt = now;
    stored.metadata.updatedAt = now;
    stored.metadata.status = domain::engineering::ProjectStatus::Draft;

    // WBS-04 RevisionEnvelope：initial committed revision sequence=0，parentRevision=Absent
    stored.revision.revisionId = generateCanonicalId();
    stored.revision.sequence = 0;
    stored.revision.parentRevision = {};       // Absent
    stored.revision.sourceRevision = {};        // Absent
    stored.revision.committedAt = std::to_string(now);
    stored.revision.committedBy = stored.metadata.createdBy;
    stored.revision.changeSummary = "工程创建";

    stored.revisionNumber = 0;
    // H4-04（Round-2 correction）：revisions[] 只是 canonical current revision
    // envelope 的确定性派生投影（创建后 = 当前 head 单条），不再作为独立可变
    // 第二历史维护。与 reopen 后 projection 输出完全一致（createdAt 无 canonical
    // 数值事实 → 0），杜绝"进程内多条历史、reopen 坍缩"的假象。
    stored.revisions = deriveRevisionProjection(stored);

    const auto id = stored.metadata.id.value;
    auto dir = projectDir(id);
    std::filesystem::create_directories(dir);

    // #2684 R5/R6（Round-3 blocker 1）：保留三态，绝不把 OutcomeUnknown 降级为
    // 普通创建失败。
    //   * Committed  → 物理提交成功，才进入权威内存态；
    //   * PreCommitFailure → 确定未提交（last-good/磁盘不变），抛普通失败；
    //   * OutcomeUnknownRecoveryRequired → 提交点可能已越过，抛 **typed
    //     recovery-required error**（不得表现为普通创建失败，也不得写入内存）。
    const auto outcome = tryAtomicWrite(projectJsonPath(id), serializeProject(stored));
    if (outcome.status
        == huayan::infrastructure::storage::PhysicalCommitStatus::
            OutcomeUnknownRecoveryRequired) {
        throw application::engineering::ProjectRecoveryRequiredError(
            "createProject " + id + ": " + outcome.detail);
    }
    if (outcome.status
        != huayan::infrastructure::storage::PhysicalCommitStatus::Committed) {
        throw std::runtime_error("cannot create project (pre-commit failure): "
                                 + outcome.detail);
    }

    m_projects[id] = std::move(stored);

    return m_projects[id].metadata;
}

std::optional<domain::engineering::ProjectDocument> ProjectRepository::getProject(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_projects.find(std::string(projectId));
    if (it == m_projects.end()) {
        return std::nullopt;
    }
    // #2659 C2：重建后（loadFromDisk/deserialize）内存 doc 只含 canonical facts；
    // 返回给 service 前补齐 derived compat projection（mirror 为空时从 canonical 派生），
    // 使成功操作在 reopen 后可观察。canonical 7-envelope 事实源不变。
    auto doc = it->second;
    applyCompatProjection(doc);
    return doc;
}

std::vector<domain::engineering::ProjectMetadata> ProjectRepository::listProjects() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::ProjectMetadata> result;
    result.reserve(m_projects.size());
    for (const auto& [_, doc] : m_projects) {
        if (doc.metadata.status != domain::engineering::ProjectStatus::Archived) {
            result.push_back(doc.metadata);
        }
    }
    return result;
}

int64_t ProjectRepository::saveProjectModel(
    std::string_view projectId,
    const domain::engineering::ProjectModel& model,
    int64_t baseRevision,
    std::string_view changedBy,
    std::string_view changeSummary)
{
    // #2684 R5/R6（Round-3 blocker 2）：legacy int64 façade 仅**代理**唯一事务
    // 实现 `saveProjectModelStable`（由它持有互斥并判定项目是否存在），绝不复制
    // 事务逻辑、也不重复加锁。OutcomeUnknown 禁止返回 `-1`，必须以 typed
    // recovery-required error 退出。
    const auto key = std::string(projectId);
    int64_t newRev = -1;
    const auto outcome = saveProjectModelStable(key, model, baseRevision,
                                                changedBy, changeSummary, newRev);
    if (outcome == application::engineering::ProjectWriteOutcome::Committed) {
        return newRev;
    }
    if (outcome
        == application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired) {
        throw application::engineering::ProjectRecoveryRequiredError(
            "saveProjectModel " + key);
    }
    // PreCommitFailure：确定未提交（last-good 保留）。legacy 契约用 -1 表达
    // "未提交"，此处保持既有语义（该分支可安全重试）。
    return -1;
}

bool ProjectRepository::saveProjectDocument(const domain::engineering::ProjectDocument& doc)
{
    // #2684 R5（Round-3 blocker 2）：legacy bool façade 仅代理唯一事务实现；
    // OutcomeUnknown 以 typed recovery-required error 传播（禁止返回 false）。
    const auto outcome = saveProjectDocumentStable(doc);
    if (outcome
        == application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired) {
        throw application::engineering::ProjectRecoveryRequiredError(
            "saveProjectDocument " + doc.metadata.id.value);
    }
    return outcome == application::engineering::ProjectWriteOutcome::Committed;
}

/// #2684 R5（Round-2 blocker 2）：三态版本（不压成 bool）。
application::engineering::ProjectWriteOutcome
ProjectRepository::saveProjectDocumentStable(
    const domain::engineering::ProjectDocument& doc)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    return updateAndFlushOutcome(doc.metadata.id.value, doc);
}

/// #2684 R5/R6（Round-2 blocker 1/2）：模型写路径的三态稳定版本。
/// candidate-before-commit：从 last committed A 复制 candidate B，先物理提交，
/// 仅 Committed 才替换 m_projects；PreCommitFailure / OutcomeUnknown 均保持内存 A。
application::engineering::ProjectWriteOutcome
ProjectRepository::saveProjectModelStable(
    std::string_view projectId,
    const domain::engineering::ProjectModel& model,
    int64_t baseRevision,
    std::string_view changedBy,
    std::string_view changeSummary,
    int64_t& outNewRevision)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        outNewRevision = -1;
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    }
    const domain::engineering::ProjectDocument committed = it->second;
    if (committed.revision.sequence != baseRevision) {
        throw std::runtime_error(
            "PROJECT_VERSION_CONFLICT: project=" + key
            + " expected=" + std::to_string(baseRevision)
            + " actual=" + std::to_string(committed.revision.sequence));
    }
    // #3095: signed int64 has no successor at its maximum; reject before any
    // candidate document, in-memory state, or on-disk bytes are changed.
    if (committed.revision.sequence == std::numeric_limits<int64_t>::max()) {
        outNewRevision = -1;
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    }
    const auto now = nowSec();
    const int64_t newRev = committed.revision.sequence + 1;
    const auto parentRevisionId = committed.revision.revisionId;
    const auto sourceRevisionId = committed.revision.sourceRevision;

    domain::engineering::ProjectDocument doc = committed;
    doc.model = model;
    doc.revisionNumber = newRev;
    doc.revision.revisionId = generateCanonicalId();
    doc.revision.sequence = newRev;
    doc.revision.parentRevision = parentRevisionId;
    doc.revision.sourceRevision = sourceRevisionId;
    doc.revision.committedAt = std::to_string(now);
    doc.revision.committedBy = std::string(changedBy);
    doc.revision.changeSummary = std::string(changeSummary);
    doc.metadata.updatedAt = now;
    doc.metadata.updatedBy = std::string(changedBy);
    encodeModelToContent(doc);
    doc.revisions = deriveRevisionProjection(doc);

    auto dir = projectDir(key);
    std::filesystem::create_directories(dir);
    const auto outcome =
        tryAtomicWrite(projectJsonPath(key), serializeProject(doc));
    switch (outcome.status) {
    case huayan::infrastructure::storage::PhysicalCommitStatus::Committed:
        it->second = std::move(doc);
        outNewRevision = newRev;
        return application::engineering::ProjectWriteOutcome::Committed;
    case huayan::infrastructure::storage::PhysicalCommitStatus::PreCommitFailure:
        outNewRevision = -1;
        return application::engineering::ProjectWriteOutcome::PreCommitFailure;
    case huayan::infrastructure::storage::PhysicalCommitStatus::
        OutcomeUnknownRecoveryRequired:
    default:
        outNewRevision = -1;
        return application::engineering::ProjectWriteOutcome::
            OutcomeUnknownRecoveryRequired;
    }
}

std::vector<domain::engineering::ProjectRevision> ProjectRepository::getRevisions(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_projects.find(std::string(projectId));
    if (it == m_projects.end()) {
        return {};
    }
    // H4-04（Round-2 correction）：返回 canonical current head 的确定性派生投影
    // （与 getProject 的 applyCompatProjection 同一派生路径，≤ 当前 head 一条）。
    // reopen 后 raw mirrors 为空，若直接返回会造成 same-process/reopen 不一致；
    // 且该 API 不承载持久化历史修订列表语义（canonical 不存 revision list）。
    auto doc = it->second;
    applyCompatProjection(doc);
    return doc.revisions;
}

void ProjectRepository::saveValidationResult(
    std::string_view projectId,
    const domain::engineering::ModelValidationResult& result)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_validations[std::string(projectId)] = result;

    auto dir = projectDir(projectId);
    std::filesystem::create_directories(dir);
    commitOrThrow(validationJsonPath(projectId), serializeValidation(result));
}

std::optional<domain::engineering::ModelValidationResult> ProjectRepository::getValidationResult(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_validations.find(std::string(projectId));
    if (it == m_validations.end()) {
        return std::nullopt;
    }
    return it->second;
}

domain::engineering::ProjectSnapshot ProjectRepository::generateSnapshot(
    std::string_view projectId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    const auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        throw std::runtime_error("project not found: " + key);
    }

    // H4-03（Round-2 correction）：snapshot 必须消费 canonical facts 的派生投影，
    // 不能直接读 raw compat mirrors —— reopen 后内存 doc 只含 canonical 事实
    // （revision envelope + content），raw mirrors 为空，直接读会产生 revision 0 /
    // 空 model / 空 assetReferences 的假象（success → reload loss）。在构造 legacy
    // snapshot payload 前先对本地副本做 applyCompatProjection（派生不落盘）。
    auto doc = it->second;
    applyCompatProjection(doc);
    // #2663 C2：legacy 引用投影的无损检查只放在 Snapshot 边界，且必须在构造/
    // 写入 snapshot payload 之前 —— generic get/open 不受影响（C1）。
    requireLosslessLegacyReferences(doc);
    const auto now = nowSec();

    domain::engineering::ProjectSnapshot snapshot;
    snapshot.snapshotId = makeSnapshotId();
    snapshot.projectId = key;
    snapshot.revision = doc.revisionNumber;
    snapshot.model = doc.model;
    snapshot.assetReferences = doc.assetReferences;
    snapshot.createdAt = now;

    auto snapDir = snapshotsDir(key);
    std::filesystem::create_directories(snapDir);
    commitOrThrow(snapshotJsonPath(key, snapshot.snapshotId), serializeSnapshot(snapshot));

    m_snapshots[snapshot.snapshotId] = snapshot;
    return snapshot;
}

std::optional<domain::engineering::ProjectSnapshot> ProjectRepository::getSnapshot(
    std::string_view snapshotId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_snapshots.find(std::string(snapshotId));
    if (it == m_snapshots.end()) {
        return std::nullopt;
    }
    return it->second;
}

bool ProjectRepository::archiveProject(std::string_view projectId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    const auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return false;
    }
    // #2659 C2.4 fail-closed：metadata.status 不是 #2199 冻结 canonical metadata
    // 字段（仅 id/name/description/industry/scenario），且 #2659 明确禁止把
    // status 重新加回 canonical metadata。归档生命周期事实没有已冻结的 canonical
    // owner —— 若在此原地标 Archived 后 flush，canonical writer 会丢弃 status，
    // reopen 后静默回到 Draft（silent success→reload loss）。因此 mutation 前
    // fail-closed，返回可诊断 AUTHORITY_GAP；不得发明字段或第二事实源来"通过"。
    throw std::runtime_error(
        "AUTHORITY_GAP: archiveProject cannot be represented under frozen canonical "
        "Authority — ProjectMetadata.status has no frozen canonical owner "
        "(#2199 metadata envelope owns id/name/description/industry/scenario only) and "
        "#2659 forbids re-adding status to canonical metadata. Engineering lifecycle/"
        "archive state needs a frozen canonical owner before this legacy API can succeed "
        "without silent reload loss.");
}

bool ProjectRepository::deleteProject(std::string_view projectId)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return false;
    }
    it->second.metadata.status = domain::engineering::ProjectStatus::Archived;
    it->second.metadata.updatedAt = nowSec();
    flushProject(it->second);
    return true;
}

// ═══════════════════════════════════════════════════════════════════
//  工具函数
// ═══════════════════════════════════════════════════════════════════

std::string ProjectRepository::makeSnapshotId() const
{
    const auto now = std::chrono::system_clock::now();
    const auto tt = std::chrono::system_clock::to_time_t(now);
    const auto tm = localTimeSafe(tt);

    std::ostringstream oss;
    oss << "snap_" << std::put_time(&tm, "%Y%m%d_%H%M%S")
        << "_" << std::hex << std::hash<std::string>{}(std::to_string(nowSec()));
    return oss.str();
}

int64_t ProjectRepository::nowSec()
{
    return std::chrono::duration_cast<std::chrono::seconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
}

}  // namespace huayan::infrastructure::engineering

// ───────────────────────────────────────────────────────────────────
//  #2665 Phase D 最小 seam 实现（minimum repository seam）
//
//  仅把 canonical opaque content 的兼容推导路径转发给有界回归测试
//  （tests/unit/test_ProjectRepositoryCompat.cpp）。定义在全局作用域，
//  类型与被调用的内部实现均使用全限定名（当前文件主体位于
//  huayan::infrastructure::engineering，嵌套写 huayan:: 会被解析为内层名）。
//  不改变任何产品语义、不参与产品调用链。
// ───────────────────────────────────────────────────────────────────

::huayan::domain::engineering::ProjectModel
huayan_compat_probe_decode_canonical_slots_bounded(
    const ::huayan::domain::engineering::EngineeringContent& content)
{
    return ::huayan::infrastructure::engineering::decodeModelFromContent(content);
}
