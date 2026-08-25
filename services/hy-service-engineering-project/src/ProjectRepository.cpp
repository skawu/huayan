#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <huayan/domain/engineering/CanonicalId.h>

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
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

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

static huayan::domain::engineering::ModelObject deserializeModelObject(const std::string& json)
{
    huayan::domain::engineering::ModelObject o;
    o.id = findStringField(json, "id");
    o.name = findStringField(json, "name");
    o.type = findStringField(json, "type");
    o.parentId = findStringField(json, "parentId");
    return o;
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

// ── EngineeringContent（WBS-02 exactly 12 domain slots，每 slot 独立 key，无 _kind）──
RJValue serializeContentRj(const domain::engineering::EngineeringContent& c, RJAlloc& a)
{
    RJValue o(rapidjson::kObjectType);

    auto arrOfJson = [&](const char* key, const std::vector<std::string>& items) {
        RJValue arr(rapidjson::kArrayType);
        for (const auto& s : items) {
            rapidjson::Document d(&a);
            if (!d.Parse(s.c_str()).HasParseError())
                arr.PushBack(RJValue().CopyFrom(d, a), a);
            else
                arr.PushBack(RJValue(s.c_str(), a), a);
        }
        o.AddMember(rapidjson::StringRef(key), std::move(arr), a);
    };

    std::vector<std::string> objectsJson, presentationJson;
    for (const auto& x : c.objects) objectsJson.push_back(serializeModelObject(x));
    for (const auto& x : c.presentation) presentationJson.push_back(serializeModelPage(x));

    std::vector<std::string> tagBindJson, adapterJson, actionJson, ruleJson, alarmJson, trendJson;
    for (const auto& x : c.dataTagBindings) {
        std::ostringstream oss;
        oss << "{\"tagId\":\"" << ProjectRepository::escapeJson(x.tagId) << "\""
            << ",\"objectId\":\"" << ProjectRepository::escapeJson(x.objectId) << "\""
            << ",\"propertyName\":\"" << ProjectRepository::escapeJson(x.propertyName) << "\""
            << ",\"adapterId\":\"" << ProjectRepository::escapeJson(x.adapterId) << "\"}";
        tagBindJson.push_back(oss.str());
    }
    for (const auto& x : c.dataAdapterMappings) {
        std::ostringstream oss;
        oss << "{\"adapterId\":\"" << ProjectRepository::escapeJson(x.adapterId) << "\""
            << ",\"protocol\":\"" << ProjectRepository::escapeJson(x.protocol) << "\""
            << ",\"mappedTagIds\":[";
        for (size_t i = 0; i < x.mappedTagIds.size(); ++i) {
            if (i > 0) oss << ",";
            oss << "\"" << ProjectRepository::escapeJson(x.mappedTagIds[i]) << "\"";
        }
        oss << "]}";
        adapterJson.push_back(oss.str());
    }
    for (const auto& x : c.behaviorActions) {
        std::ostringstream oss;
        oss << "{\"id\":\"" << ProjectRepository::escapeJson(x.id) << "\""
            << ",\"name\":\"" << ProjectRepository::escapeJson(x.name) << "\""
            << ",\"actionType\":\"" << ProjectRepository::escapeJson(x.actionType) << "\""
            << ",\"targetId\":\"" << ProjectRepository::escapeJson(x.targetId) << "\"}";
        actionJson.push_back(oss.str());
    }
    for (const auto& x : c.behaviorRules) {
        std::ostringstream oss;
        oss << "{\"id\":\"" << ProjectRepository::escapeJson(x.id) << "\""
            << ",\"name\":\"" << ProjectRepository::escapeJson(x.name) << "\""
            << ",\"ruleType\":\"" << ProjectRepository::escapeJson(x.ruleType) << "\""
            << ",\"expression\":\"" << ProjectRepository::escapeJson(x.expression) << "\"}";
        ruleJson.push_back(oss.str());
    }
    for (const auto& x : c.monitoringAlarms) {
        std::ostringstream oss;
        oss << "{\"id\":\"" << ProjectRepository::escapeJson(x.id) << "\""
            << ",\"name\":\"" << ProjectRepository::escapeJson(x.name) << "\""
            << ",\"sourceTagId\":\"" << ProjectRepository::escapeJson(x.sourceTagId) << "\""
            << ",\"condition\":\"" << ProjectRepository::escapeJson(x.condition) << "\""
            << ",\"severity\":\"" << ProjectRepository::escapeJson(x.severity) << "\"}";
        alarmJson.push_back(oss.str());
    }
    for (const auto& x : c.monitoringTrends) {
        std::ostringstream oss;
        oss << "{\"id\":\"" << ProjectRepository::escapeJson(x.id) << "\""
            << ",\"tagId\":\"" << ProjectRepository::escapeJson(x.tagId) << "\""
            << ",\"sampleIntervalMs\":" << x.sampleIntervalMs
            << ",\"retentionPeriodSec\":" << x.retentionPeriodSec << "}";
        trendJson.push_back(oss.str());
    }

    arrOfJson("objects", objectsJson);
    arrOfJson("presentation", presentationJson);
    arrOfJson("dataTagBindings", tagBindJson);
    arrOfJson("dataAdapterMappings", adapterJson);
    arrOfJson("behaviorActions", actionJson);
    arrOfJson("behaviorRules", ruleJson);
    arrOfJson("monitoringAlarms", alarmJson);
    arrOfJson("monitoringTrends", trendJson);

    // opaque 未冻结 domain：以 JSON object blob 形式原样写入（非数组）
    auto opaque = [&](const char* key, const std::string& blob) {
        if (blob.empty()) return;
        rapidjson::Document d(&a);
        if (d.Parse(blob.c_str()).HasParseError()) return;
        o.AddMember(rapidjson::StringRef(key), RJValue().CopyFrom(d, a), a);
    };
    opaque("settings", c.settings);
    opaque("definitions", c.definitions);
    opaque("applications", c.applications);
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
        // extensions：namespaced opaque。value 以 JSON 文本保存，解析回 DOM 写入（R6）。
        RJValue ext(rapidjson::kObjectType);
        for (const auto& [k, v] : doc.extensions) {
            rapidjson::Document vd(&a);
            if (vd.Parse(v.c_str()).HasParseError()) {
                // 非法 JSON 文本：作为字符串值保持（fail-closed 兜底）
                ext.AddMember(RJValue(k.c_str(), a), RJValue(v.c_str(), a), a);
            } else {
                ext.AddMember(RJValue(k.c_str(), a), RJValue().CopyFrom(vd, a), a);
            }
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
    auto getInt = [&](const char* k, int32_t def) -> int32_t {
        if (v.HasMember(k) && v[k].IsInt()) return v[k].GetInt();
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
    vr.exactVersion = getStr("exactVersion");
    vr.minInclusive = getStr("minInclusive");
    vr.maxExclusive = getStr("maxExclusive");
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
        auto scope = getStr("scope");
        r.scope = (scope == "INTRA_PROJECT")
            ? huayan::domain::engineering::ReferenceScope::IntraProject
            : huayan::domain::engineering::ReferenceScope::External;
        auto req = getStr("requirement");
        r.requirement = (req == "OPTIONAL")
            ? huayan::domain::engineering::ReferenceRequirement::Optional
            : huayan::domain::engineering::ReferenceRequirement::Required;
        r.targetKind = getStr("targetKind");
        r.targetIdentity.value = getStr("targetIdentity");
        if (v.HasMember("versionRequirement") && v["versionRequirement"].IsObject())
            r.versionRequirement = deserializeVersionRequirementRj(v["versionRequirement"]);
        r.resolvedVersion = getStr("resolvedVersion");
        r.dependencyRef = getStr("dependencyRef");
        r.integrity = getStr("integrity");
        out.push_back(std::move(r));
    }
    return out;
}

// ── deserializeContent（WBS-02 12 domains；每 domain 独立 key，无 _kind）──
static const char* kContentSlots[] = {
    "objects", "presentation", "dataTagBindings", "dataAdapterMappings",
    "behaviorActions", "behaviorRules", "monitoringAlarms", "monitoringTrends",
    "settings", "definitions", "applications", "semantics",
    "resources", "releaseConfig", "provenance"};

static huayan::domain::engineering::EngineeringContent deserializeContentRj(const rapidjson::Value& content)
{
    huayan::domain::engineering::EngineeringContent c;
    if (!content.IsObject()) return c;

    auto objArr = [&](const char* key) -> std::vector<std::string> {
        std::vector<std::string> out;
        if (content.HasMember(key) && content[key].IsArray())
            for (const auto& v : content[key].GetArray())
                if (v.IsObject()) {
                    rapidjson::StringBuffer buf;
                    rapidjson::Writer<rapidjson::StringBuffer> w(buf);
                    v.Accept(w);
                    out.push_back(std::string(buf.GetString(), buf.GetSize()));
                }
        return out;
    };
    auto toStr = [&](const rapidjson::Value& v) -> std::string {
        rapidjson::StringBuffer buf;
        rapidjson::Writer<rapidjson::StringBuffer> w(buf);
        v.Accept(w);
        return std::string(buf.GetString(), buf.GetSize());
    };
    auto strArr = [&](const char* key) -> std::vector<std::string> {
        std::vector<std::string> out;
        if (content.HasMember(key) && content[key].IsArray())
            for (const auto& v : content[key].GetArray())
                if (v.IsString()) out.push_back(std::string(v.GetString(), v.GetStringLength()));
        return out;
    };

    for (const auto& s : objArr("objects")) c.objects.push_back(deserializeModelObject(s));
    for (const auto& s : objArr("presentation")) c.presentation.push_back(deserializeModelPage(s));

    for (const auto& s : objArr("dataTagBindings")) {
        huayan::domain::engineering::ModelTagBinding b;
        b.tagId = findStringField(s, "tagId");
        b.objectId = findStringField(s, "objectId");
        b.propertyName = findStringField(s, "propertyName");
        b.adapterId = findStringField(s, "adapterId");
        c.dataTagBindings.push_back(std::move(b));
    }
    for (const auto& s : objArr("dataAdapterMappings")) {
        huayan::domain::engineering::AdapterMapping m;
        m.adapterId = findStringField(s, "adapterId");
        m.protocol = findStringField(s, "protocol");
        // mappedTagIds 为字符串数组
        rapidjson::Document d;
        if (!d.Parse(s.c_str()).HasParseError() && d.IsObject() && d.HasMember("mappedTagIds")
                && d["mappedTagIds"].IsArray())
            for (const auto& e : d["mappedTagIds"].GetArray())
                if (e.IsString()) m.mappedTagIds.push_back(std::string(e.GetString(), e.GetStringLength()));
        c.dataAdapterMappings.push_back(std::move(m));
    }
    for (const auto& s : objArr("behaviorActions")) {
        huayan::domain::engineering::ModelAction a;
        a.id = findStringField(s, "id");
        a.name = findStringField(s, "name");
        a.actionType = findStringField(s, "actionType");
        a.targetId = findStringField(s, "targetId");
        c.behaviorActions.push_back(std::move(a));
    }
    for (const auto& s : objArr("behaviorRules")) {
        huayan::domain::engineering::ModelRule r;
        r.id = findStringField(s, "id");
        r.name = findStringField(s, "name");
        r.ruleType = findStringField(s, "ruleType");
        r.expression = findStringField(s, "expression");
        c.behaviorRules.push_back(std::move(r));
    }
    for (const auto& s : objArr("monitoringAlarms")) {
        huayan::domain::engineering::ModelAlarm al;
        al.id = findStringField(s, "id");
        al.name = findStringField(s, "name");
        al.sourceTagId = findStringField(s, "sourceTagId");
        al.condition = findStringField(s, "condition");
        al.severity = findStringField(s, "severity");
        c.monitoringAlarms.push_back(std::move(al));
    }
    for (const auto& s : objArr("monitoringTrends")) {
        huayan::domain::engineering::ModelTrendConfig t;
        t.id = findStringField(s, "id");
        t.tagId = findStringField(s, "tagId");
        t.sampleIntervalMs = static_cast<int32_t>(findIntField(s, "sampleIntervalMs"));
        t.retentionPeriodSec = static_cast<int32_t>(findIntField(s, "retentionPeriodSec"));
        c.monitoringTrends.push_back(std::move(t));
    }

    // opaque 未冻结 domain：单个 JSON object blob（serialize 以对象形式写入）
    auto opaque = [&](const char* key, std::string& dst) {
        if (content.HasMember(key) && !content[key].IsNull())
            dst = toStr(content[key]);
    };
    opaque("settings", c.settings);
    opaque("definitions", c.definitions);
    opaque("applications", c.applications);
    opaque("semantics", c.semantics);
    opaque("resources", c.resources);
    opaque("releaseConfig", c.releaseConfig);
    opaque("provenance", c.provenance);
    (void)strArr;

    // closed core：允许的 content 一级键已穷举于 kContentSlots。
    // 其余未知 content domain：fail-closed（R5：不得发明第二层协议）。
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
// canonical root 已知 key 集合（7 envelopes + 既有兼容镜像字段）
// 兼容镜像（model/assetReferences/deploymentProfileRef/revisions/revisionNumber）
// 是 pre-canonical 既有 schema 的合法顶层键，反序列化时接受并回填兼容结构；
// 它们不属于 canonical 1.0.0 的 7 核心 envelope，但也不应被 fail-closed 拒绝。
const char* kKnownRootKeys[] = {
    "schemaVersion", "metadata", "revision", "content",
    "references", "validation", "extensions",
    "model", "assetReferences", "deploymentProfileRef", "revisions", "revisionNumber"};
bool isKnownRootKey(const std::string& k)
{
    for (const auto* p : kKnownRootKeys)
        if (k == p) return true;
    return false;
}
}  // namespace

domain::engineering::ProjectDocument ProjectRepository::deserializeProject(const std::string& json)
{
    domain::engineering::ProjectDocument doc;
    rapidjson::Document d;
    if (d.Parse(json.c_str()).HasParseError() || !d.IsObject())
        throw std::runtime_error("canonical ProjectDocument must be a JSON object");

    std::string seenSchemaVersion;
    bool hasSchemaVersion = false;

    for (auto it = d.MemberBegin(); it != d.MemberEnd(); ++it) {
        std::string key(it->name.GetString(), it->name.GetStringLength());
        const auto& v = it->value;

        // fail-closed：未知 root/core 字段不得静默吞掉后重新保存（R7 一致）
        if (!isKnownRootKey(key))
            throw std::runtime_error(
                "canonical ProjectDocument unknown root/core field not allowed: " + key);

        auto toJson = [&](const rapidjson::Value& val) -> std::string {
            rapidjson::StringBuffer buf;
            rapidjson::Writer<rapidjson::StringBuffer> w(buf);
            val.Accept(w);
            return std::string(buf.GetString(), buf.GetSize());
        };

        if (key == "schemaVersion") {
            if (v.IsString()) { seenSchemaVersion = std::string(v.GetString(), v.GetStringLength()); hasSchemaVersion = true; }
        } else if (key == "metadata") {
            if (v.IsObject()) doc.metadata = deserializeMetadataRj(toJson(v));
        } else if (key == "revision") {
            if (v.IsObject()) doc.revision = deserializeRevisionEnvelopeRj(v);
        } else if (key == "content") {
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
        } else if (key == "model") {
            // 兼容镜像：canonical content 优先；model 仅在 content 为空时作为回填来源
            if (v.IsObject()) {
                auto m = deserializeModel(toJson(v));
                if (doc.content.objects.empty()) doc.content.objects = m.objects;
                if (doc.content.presentation.empty()) doc.content.presentation = m.pages;
                if (doc.content.behaviorActions.empty()) doc.content.behaviorActions = m.actions;
                if (doc.content.behaviorRules.empty()) doc.content.behaviorRules = m.rules;
                if (doc.content.monitoringAlarms.empty()) doc.content.monitoringAlarms = m.alarms;
                if (doc.content.monitoringTrends.empty()) doc.content.monitoringTrends = m.trendConfigs;
                if (doc.content.dataTagBindings.empty()) doc.content.dataTagBindings = m.tagBindings;
                if (doc.content.dataAdapterMappings.empty()) doc.content.dataAdapterMappings = m.adapterMappings;
                doc.model = std::move(m);
            }
        } else if (key == "assetReferences") {
            if (v.IsArray()) {
                for (const auto& item : v.GetArray()) {
                    if (!item.IsObject()) continue;
                    auto getStr = [&](const char* kk) -> std::string {
                        if (item.HasMember(kk) && item[kk].IsString())
                            return std::string(item[kk].GetString(), item[kk].GetStringLength());
                        return std::string{};
                    };
                    huayan::domain::engineering::AssetReferenceItem ref;
                    ref.assetId = getStr("assetId");
                    ref.assetVersion = getStr("assetVersion");
                    ref.packageId = getStr("packageId");
                    if (!ref.assetId.empty()) doc.assetReferences.push_back(std::move(ref));
                }
            }
        } else if (key == "deploymentProfileRef") {
            if (v.IsObject()) {
                auto getStr = [&](const char* kk) -> std::string {
                    if (v.HasMember(kk) && v[kk].IsString())
                        return std::string(v[kk].GetString(), v[kk].GetStringLength());
                    return std::string{};
                };
                doc.deploymentProfileRef.profileId = getStr("profileId");
                doc.deploymentProfileRef.profileVersion = getStr("profileVersion");
            }
        } else if (key == "revisions") {
            if (v.IsArray()) {
                for (const auto& item : v.GetArray()) {
                    if (!item.IsObject()) continue;
                    auto getStr = [&](const char* kk) -> std::string {
                        if (item.HasMember(kk) && item[kk].IsString())
                            return std::string(item[kk].GetString(), item[kk].GetStringLength());
                        return std::string{};
                    };
                    auto getInt = [&](const char* kk, int32_t def) -> int32_t {
                        if (item.HasMember(kk) && item[kk].IsInt()) return item[kk].GetInt();
                        return def;
                    };
                    huayan::domain::engineering::ProjectRevision rev;
                    rev.revision = getInt("revision", 0);
                    rev.createdBy = getStr("createdBy");
                    rev.createdAt = getInt("createdAt", 0);
                    rev.changeSummary = getStr("changeSummary");
                    rev.preChangeRevision = getInt("preChangeRevision", 0);
                    doc.revisions.push_back(std::move(rev));
                }
            }
        } else if (key == "revisionNumber") {
            if (v.IsInt()) doc.revisionNumber = v.GetInt();
        }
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

        if (key == "blockers")       r.blockers = deserializeValidationItems(json);
        else if (key == "errors")    r.errors = deserializeValidationItems(json);
        else if (key == "warnings")  r.warnings = deserializeValidationItems(json);
        else if (key == "suggestions") r.suggestions = deserializeValidationItems(json);
        else                         skipValue(json, pos);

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

        auto content = readFile(projJson);
        if (content.empty()) continue;

        try {
            auto doc = deserializeProject(content);
            if (!doc.metadata.id.value.empty()) {
                m_projects[doc.metadata.id.value] = std::move(doc);
            }
        } catch (const std::exception& e) {
            // fail-closed：legacy/corrupt 单工程不静默吞掉，记录并跳过该目录，
            // 不污染已加载的 canonical 工程集合。
            std::cerr << "[ProjectRepository] skip unloadable project "
                      << projJson.string() << ": " << e.what() << '\n';
        }

        // 加载 validation
        const auto valJson = entry.path() / "validation.json";
        if (std::filesystem::exists(valJson)) {
            auto valContent = readFile(valJson);
            if (!valContent.empty()) {
                auto val = deserializeValidation(valContent);
                if (!val.projectId.empty()) {
                    m_validations[val.projectId] = std::move(val);
                }
            }
        }

        // 加载 snapshots
        const auto snapDir = entry.path() / "snapshots";
        if (std::filesystem::exists(snapDir) && std::filesystem::is_directory(snapDir)) {
            for (const auto& snapEntry : std::filesystem::directory_iterator(snapDir)) {
                if (!snapEntry.is_regular_file()) continue;
                if (snapEntry.path().extension() != ".json") continue;
                auto snapContent = readFile(snapEntry.path());
                if (snapContent.empty()) continue;
                auto snap = deserializeSnapshot(snapContent);
                if (!snap.snapshotId.empty()) {
                    m_snapshots[snap.snapshotId] = std::move(snap);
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
//  原子写入
// ═══════════════════════════════════════════════════════════════════

static void atomicWrite(const std::filesystem::path& path, const std::string& content)
{
    auto tmpPath = path;
    tmpPath += ".tmp";

    std::ofstream ofs(tmpPath, std::ios::binary | std::ios::trunc);
    if (!ofs.is_open()) {
        throw std::runtime_error("cannot write: " + tmpPath.string());
    }
    ofs.write(content.data(), static_cast<std::streamsize>(content.size()));
    ofs.close();

    std::filesystem::rename(tmpPath, path);
}

void ProjectRepository::flushProject(const domain::engineering::ProjectDocument& doc)
{
    auto dir = projectDir(doc.metadata.id.value);
    std::filesystem::create_directories(dir);
    atomicWrite(projectJsonPath(doc.metadata.id.value), serializeProject(doc));
}

void ProjectRepository::updateAndFlush(const std::string& projectId,
                                        domain::engineering::ProjectDocument doc)
{
    m_projects[projectId] = doc;
    flushProject(doc);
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
    // 兼容镜像：保留扁平 revisions 记录（创建作为第 1 条），与 canonical revision envelope 并存
    stored.revisions.clear();
    {
        domain::engineering::ProjectRevision initialRev;
        initialRev.revision = 0;
        initialRev.createdBy = stored.metadata.createdBy;
        initialRev.createdAt = now;
        initialRev.changeSummary = "工程创建";
        initialRev.preChangeRevision = -1;
        stored.revisions.push_back(std::move(initialRev));
    }

    const auto id = stored.metadata.id.value;
    auto dir = projectDir(id);
    std::filesystem::create_directories(dir);
    atomicWrite(projectJsonPath(id), serializeProject(stored));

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
    return it->second;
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
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto key = std::string(projectId);
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return -1;
    }

    auto& doc = it->second;

    // WBS-04：expected-base conditional commit invariant（保留既有乐观锁语义）
    if (doc.revision.sequence != baseRevision) {
        throw std::runtime_error(
            "PROJECT_VERSION_CONFLICT: project=" + key
            + " expected=" + std::to_string(baseRevision)
            + " actual=" + std::to_string(doc.revision.sequence));
    }

    const auto now = nowSec();
    const int64_t newRev = doc.revision.sequence + 1;

    // WBS-04 §5.4：parentRevision exactly 指向本事务 expectedBase（上一 committed head 身份）
    const auto parentRevisionId = doc.revision.revisionId;
    const auto sourceRevisionId = doc.revision.sourceRevision;

    doc.model = model;
    doc.revisionNumber = newRev;
    doc.revision.revisionId = generateCanonicalId();   // 新 committed revision 身份
    doc.revision.sequence = newRev;
    doc.revision.parentRevision = parentRevisionId;     // 指向 expectedBase 的修订身份
    doc.revision.sourceRevision = sourceRevisionId;
    doc.revision.committedAt = std::to_string(now);
    doc.revision.committedBy = std::string(changedBy);
    doc.revision.changeSummary = std::string(changeSummary);

    doc.metadata.updatedAt = now;
    doc.metadata.updatedBy = std::string(changedBy);
    doc.metadata.status = domain::engineering::ProjectStatus::Active;

    // 兼容镜像：追加一条扁平 revision 记录（与 canonical revision envelope 并存）
    {
        domain::engineering::ProjectRevision rev;
        rev.revision = newRev;
        rev.createdBy = std::string(changedBy);
        rev.createdAt = now;
        rev.changeSummary = std::string(changeSummary);
        rev.preChangeRevision = newRev - 1;
        doc.revisions.push_back(std::move(rev));
    }

    flushProject(doc);

    return newRev;
}

bool ProjectRepository::saveProjectDocument(const domain::engineering::ProjectDocument& doc)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    updateAndFlush(doc.metadata.id.value, doc);
    return true;
}

std::vector<domain::engineering::ProjectRevision> ProjectRepository::getRevisions(
    std::string_view projectId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    const auto it = m_projects.find(std::string(projectId));
    if (it == m_projects.end()) {
        return {};
    }
    return it->second.revisions;
}

void ProjectRepository::saveValidationResult(
    std::string_view projectId,
    const domain::engineering::ModelValidationResult& result)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_validations[std::string(projectId)] = result;

    auto dir = projectDir(projectId);
    std::filesystem::create_directories(dir);
    atomicWrite(validationJsonPath(projectId), serializeValidation(result));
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

    const auto& doc = it->second;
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
    atomicWrite(snapshotJsonPath(key, snapshot.snapshotId), serializeSnapshot(snapshot));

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
    auto it = m_projects.find(key);
    if (it == m_projects.end()) {
        return false;
    }
    it->second.metadata.status = domain::engineering::ProjectStatus::Archived;
    it->second.metadata.updatedAt = nowSec();
    flushProject(it->second);
    return true;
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
