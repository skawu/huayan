#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <huayan/domain/engineering/CanonicalId.h>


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

static std::string serializeMetadata(const huayan::domain::engineering::ProjectMetadata& m)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(m.id.value) << "\","
        << "\"name\":\"" << ProjectRepository::escapeJson(m.name) << "\","
        << "\"description\":\"" << ProjectRepository::escapeJson(m.description) << "\","
        << "\"version\":\"" << ProjectRepository::escapeJson(m.version) << "\","
        << "\"status\":" << projectStatusToString(m.status) << ","
        << "\"createdBy\":\"" << ProjectRepository::escapeJson(m.createdBy) << "\","
        << "\"createdAt\":" << m.createdAt << ","
        << "\"updatedBy\":\"" << ProjectRepository::escapeJson(m.updatedBy) << "\","
        << "\"updatedAt\":" << m.updatedAt << ","
        << "\"industry\":\"" << ProjectRepository::escapeJson(m.industry) << "\","
        << "\"scenario\":\"" << ProjectRepository::escapeJson(m.scenario) << "\""
        << "}";
    return oss.str();
}

static huayan::domain::engineering::ProjectMetadata deserializeMetadata(const std::string& json)
{
    huayan::domain::engineering::ProjectMetadata m;
    m.id.value = findStringField(json, "id");
    m.name = findStringField(json, "name");
    m.description = findStringField(json, "description");
    m.version = findStringField(json, "version");
    m.status = projectStatusFromString(findStringField(json, "status"));
    m.createdBy = findStringField(json, "createdBy");
    m.createdAt = findIntField(json, "createdAt");
    m.updatedBy = findStringField(json, "updatedBy");
    m.updatedAt = findIntField(json, "updatedAt");
    m.industry = findStringField(json, "industry");
    m.scenario = findStringField(json, "scenario");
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

// ── serializeRevision（WBS-04 RevisionEnvelope）──
static std::string serializeRevisionEnvelope(
    const huayan::domain::engineering::RevisionEnvelope& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"revisionId\":\"" << ProjectRepository::escapeJson(r.revisionId.value) << "\","
        << "\"sequence\":" << r.sequence << ","
        << "\"parentRevision\":" << (r.parentRevision.empty() ? "null"
            : "\"" + ProjectRepository::escapeJson(r.parentRevision.value) + "\"") << ","
        << "\"sourceRevision\":" << (r.sourceRevision.empty() ? "null"
            : "\"" + ProjectRepository::escapeJson(r.sourceRevision.value) + "\"") << ","
        << "\"committedAt\":\"" << ProjectRepository::escapeJson(r.committedAt) << "\","
        << "\"committedBy\":\"" << ProjectRepository::escapeJson(r.committedBy) << "\","
        << "\"changeSummary\":\"" << ProjectRepository::escapeJson(r.changeSummary) << "\""
        << "}";
    return oss.str();
}

// ── serializeVersionRequirement（ADR-HY-015 EXACT|RANGE）──
static std::string serializeVersionRequirement(
    const huayan::domain::engineering::VersionRequirement& v)
{
    std::ostringstream oss;
    oss << "{\"kind\":\""
        << (v.kind == huayan::domain::engineering::VersionRequirementKind::Exact ? "EXACT" : "RANGE")
        << "\"";
    if (v.kind == huayan::domain::engineering::VersionRequirementKind::Exact) {
        oss << ",\"exactVersion\":\"" << ProjectRepository::escapeJson(v.exactVersion) << "\"";
    } else {
        if (!v.minInclusive.empty())
            oss << ",\"minInclusive\":\"" << ProjectRepository::escapeJson(v.minInclusive) << "\"";
        if (!v.maxExclusive.empty())
            oss << ",\"maxExclusive\":\"" << ProjectRepository::escapeJson(v.maxExclusive) << "\"";
    }
    oss << "}";
    return oss.str();
}

// ── serializeReferences（WBS-03 ReferenceSpec）──
static std::string serializeReferences(
    const std::vector<huayan::domain::engineering::ReferenceSpec>& refs)
{
    std::ostringstream oss;
    oss << "[";
    for (size_t i = 0; i < refs.size(); ++i) {
        if (i > 0) oss << ",";
        const auto& r = refs[i];
        oss << "{"
            << "\"scope\":\""
            << (r.scope == huayan::domain::engineering::ReferenceScope::External
                    ? "EXTERNAL" : "INTRA_PROJECT") << "\","
            << "\"requirement\":\""
            << (r.requirement == huayan::domain::engineering::ReferenceRequirement::Required
                    ? "REQUIRED" : "OPTIONAL") << "\","
            << "\"targetKind\":\"" << ProjectRepository::escapeJson(r.targetKind) << "\","
            << "\"targetIdentity\":\"" << ProjectRepository::escapeJson(r.targetIdentity.value) << "\"";
        if (r.versionRequirement.kind != huayan::domain::engineering::VersionRequirementKind::Exact
                || !r.versionRequirement.exactVersion.empty()) {
            oss << ",\"versionRequirement\":" << serializeVersionRequirement(r.versionRequirement);
        }
        if (!r.resolvedVersion.empty())
            oss << ",\"resolvedVersion\":\"" << ProjectRepository::escapeJson(r.resolvedVersion) << "\"";
        if (!r.dependencyRef.empty())
            oss << ",\"dependencyRef\":\"" << ProjectRepository::escapeJson(r.dependencyRef) << "\"";
        if (!r.locatorHints.empty()) {
            oss << ",\"locatorHints\":[";
            for (size_t j = 0; j < r.locatorHints.size(); ++j) {
                if (j > 0) oss << ",";
                oss << "\"" << ProjectRepository::escapeJson(r.locatorHints[j]) << "\"";
            }
            oss << "]";
        }
        if (!r.integrity.empty())
            oss << ",\"integrity\":\"" << ProjectRepository::escapeJson(r.integrity) << "\"";
        oss << "}";
    }
    oss << "]";
    return oss.str();
}

// 把 doc.model 扁平数组按 WBS-02 M1~M8 同步进 canonical content（当 content 对应域为空时）。
static void syncModelIntoContent(huayan::domain::engineering::ProjectDocument& doc)
{
    auto& c = doc.content;
    if (c.objects.empty()) c.objects = doc.model.objects;
    if (c.presentation.empty()) c.presentation = doc.model.pages;
    if (c.behaviorActions.empty()) c.behaviorActions = doc.model.actions;
    if (c.behaviorRules.empty()) c.behaviorRules = doc.model.rules;
    if (c.monitoringAlarms.empty()) c.monitoringAlarms = doc.model.alarms;
    if (c.monitoringTrends.empty()) c.monitoringTrends = doc.model.trendConfigs;
    if (c.dataTagBindings.empty()) c.dataTagBindings = doc.model.tagBindings;
    if (c.dataAdapterMappings.empty()) c.dataAdapterMappings = doc.model.adapterMappings;
}

// 反向：把 canonical content round-trip 进兼容 model 镜像（deserialize 后用）。
static void syncContentIntoModel(huayan::domain::engineering::ProjectDocument& doc)
{
    auto& c = doc.content;
    if (!c.objects.empty()) doc.model.objects = c.objects;
    if (!c.presentation.empty()) doc.model.pages = c.presentation;
    if (!c.behaviorActions.empty()) doc.model.actions = c.behaviorActions;
    if (!c.behaviorRules.empty()) doc.model.rules = c.behaviorRules;
    if (!c.monitoringAlarms.empty()) doc.model.alarms = c.monitoringAlarms;
    if (!c.monitoringTrends.empty()) doc.model.trendConfigs = c.monitoringTrends;
    if (!c.dataTagBindings.empty()) doc.model.tagBindings = c.dataTagBindings;
    if (!c.dataAdapterMappings.empty()) doc.model.adapterMappings = c.dataAdapterMappings;
}

// ── serializeContent（WBS-02 exactly 12 domains，一级 closed core）──
static std::string serializeContent(huayan::domain::engineering::EngineeringContent& content)
{
    std::ostringstream oss;
    oss << "{";

    // objects
    oss << "\"objects\":[";
    for (size_t i = 0; i < content.objects.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelObject(content.objects[i]);
    }
    oss << "],";

    // presentation
    oss << "\"presentation\":[";
    for (size_t i = 0; i < content.presentation.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelPage(content.presentation[i]);
    }
    oss << "],";

    // data（M2 tagBindings + M6 adapterMappings），注入 _kind discriminator 以 round-trip
    oss << "\"data\":[";
    for (size_t i = 0; i < content.dataTagBindings.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"_kind\":\"tagBinding\""
            << ",\"tagId\":\"" << ProjectRepository::escapeJson(content.dataTagBindings[i].tagId) << "\""
            << ",\"objectId\":\"" << ProjectRepository::escapeJson(content.dataTagBindings[i].objectId) << "\""
            << ",\"propertyName\":\"" << ProjectRepository::escapeJson(content.dataTagBindings[i].propertyName) << "\""
            << ",\"adapterId\":\"" << ProjectRepository::escapeJson(content.dataTagBindings[i].adapterId) << "\"}";
    }
    for (size_t i = 0; i < content.dataAdapterMappings.size(); ++i) {
        if (!content.dataTagBindings.empty() || i > 0) oss << ",";
        oss << "{\"_kind\":\"adapterMapping\""
            << ",\"adapterId\":\"" << ProjectRepository::escapeJson(content.dataAdapterMappings[i].adapterId) << "\""
            << ",\"protocol\":\"" << ProjectRepository::escapeJson(content.dataAdapterMappings[i].protocol) << "\""
            << ",\"mappedTagIds\":[";
        for (size_t j = 0; j < content.dataAdapterMappings[i].mappedTagIds.size(); ++j) {
            if (j > 0) oss << ",";
            oss << "\"" << ProjectRepository::escapeJson(content.dataAdapterMappings[i].mappedTagIds[j]) << "\"";
        }
        oss << "]}";
    }
    oss << "],";

    // behavior（M4 actions + rules）
    oss << "\"behavior\":[";
    for (size_t i = 0; i < content.behaviorActions.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"_kind\":\"action\""
            << ",\"id\":\"" << ProjectRepository::escapeJson(content.behaviorActions[i].id) << "\""
            << ",\"name\":\"" << ProjectRepository::escapeJson(content.behaviorActions[i].name) << "\""
            << ",\"actionType\":\"" << ProjectRepository::escapeJson(content.behaviorActions[i].actionType) << "\""
            << ",\"targetId\":\"" << ProjectRepository::escapeJson(content.behaviorActions[i].targetId) << "\"}";
    }
    for (size_t i = 0; i < content.behaviorRules.size(); ++i) {
        oss << ",{\"_kind\":\"rule\""
            << ",\"id\":\"" << ProjectRepository::escapeJson(content.behaviorRules[i].id) << "\""
            << ",\"name\":\"" << ProjectRepository::escapeJson(content.behaviorRules[i].name) << "\""
            << ",\"ruleType\":\"" << ProjectRepository::escapeJson(content.behaviorRules[i].ruleType) << "\""
            << ",\"expression\":\"" << ProjectRepository::escapeJson(content.behaviorRules[i].expression) << "\"}";
    }
    oss << "],";

    // monitoring（M5 alarms + trends）
    oss << "\"monitoring\":[";
    for (size_t i = 0; i < content.monitoringAlarms.size(); ++i) {
        if (i > 0) oss << ",";
        oss << "{\"_kind\":\"alarm\""
            << ",\"id\":\"" << ProjectRepository::escapeJson(content.monitoringAlarms[i].id) << "\""
            << ",\"name\":\"" << ProjectRepository::escapeJson(content.monitoringAlarms[i].name) << "\""
            << ",\"sourceTagId\":\"" << ProjectRepository::escapeJson(content.monitoringAlarms[i].sourceTagId) << "\""
            << ",\"condition\":\"" << ProjectRepository::escapeJson(content.monitoringAlarms[i].condition) << "\""
            << ",\"severity\":\"" << ProjectRepository::escapeJson(content.monitoringAlarms[i].severity) << "\"}";
    }
    for (size_t i = 0; i < content.monitoringTrends.size(); ++i) {
        oss << ",{\"_kind\":\"trend\""
            << ",\"id\":\"" << ProjectRepository::escapeJson(content.monitoringTrends[i].id) << "\""
            << ",\"tagId\":\"" << ProjectRepository::escapeJson(content.monitoringTrends[i].tagId) << "\""
            << ",\"sampleIntervalMs\":" << content.monitoringTrends[i].sampleIntervalMs
            << ",\"retentionPeriodSec\":" << content.monitoringTrends[i].retentionPeriodSec << "}";
    }
    oss << "]";

    // opaque 未冻结 domain（默认空对象，省略写）
    auto opaque = [&](const char* key, const std::string& blob) {
        if (!blob.empty() && blob != "{}") {
            oss << ",\"" << key << "\":" << blob;
        }
    };
    opaque("settings", content.settings);
    opaque("definitions", content.definitions);
    opaque("applications", content.applications);
    opaque("semantics", content.semantics);
    opaque("resources", content.resources);
    opaque("releaseConfig", content.releaseConfig);
    opaque("provenance", content.provenance);

    oss << "}";
    return oss.str();
}

std::string ProjectRepository::serializeProject(const domain::engineering::ProjectDocument& inDoc)
{
    // canonical writer 不修改入参：在局部副本上规整
    domain::engineering::ProjectDocument doc = inDoc;
    // canonical writer 保证 schemaVersion 严格为 1.0.0
    doc.schemaVersion = "1.0.0";
    // 同步 model 镜像进 canonical content（兼容既有 service 填 model 的路径）
    syncModelIntoContent(doc);

    std::ostringstream oss;
    oss << "{"
        << "\"schemaVersion\":\"" << ProjectRepository::escapeJson(doc.schemaVersion) << "\","
        << "\"metadata\":" << serializeMetadata(doc.metadata) << ","
        << "\"revision\":" << serializeRevisionEnvelope(doc.revision) << ","
        << "\"content\":" << serializeContent(doc.content);
    if (!doc.references.empty()) {
        oss << ",\"references\":" << serializeReferences(doc.references);
    }
    if (doc.validation.has_value()) {
        oss << ",\"validation\":" << serializeValidation(doc.validation.value());
    }
    if (!doc.extensions.empty()) {
        oss << ",\"extensions\":{";
        bool first = true;
        for (const auto& [k, v] : doc.extensions) {
            if (!first) oss << ",";
            first = false;
            oss << "\"" << ProjectRepository::escapeJson(k) << "\":\""
                << ProjectRepository::escapeJson(v) << "\"";
        }
        oss << "}";
    }

    // ── 兼容镜像块（WBS-02 既有 service/Legacy 路径的扁平字段）──
    // canonical content/references 是权威；下列镜像为向后兼容保留，deserialize 时回填。
    oss << ",\"model\":" << serializeModel(doc.model);
    oss << ",\"assetReferences\":[";
    for (size_t i = 0; i < doc.assetReferences.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeAssetRef(doc.assetReferences[i]);
    }
    oss << "]";
    oss << ",\"deploymentProfileRef\":" << serializeDeployRef(doc.deploymentProfileRef);
    oss << ",\"revisions\":[";
    for (size_t i = 0; i < doc.revisions.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeRevision(doc.revisions[i]);
    }
    oss << "]";
    oss << ",\"revisionNumber\":" << doc.revisionNumber;

    oss << "}";
    return oss.str();
}

// ═══════════════════════════════════════════════════════════════════
//  反序列化顶层: ProjectDocument（完整双向）
// ═══════════════════════════════════════════════════════════════════

// ── deserializeRevisionEnvelope（WBS-04）──
static huayan::domain::engineering::RevisionEnvelope deserializeRevisionEnvelope(
    const std::string& json)
{
    huayan::domain::engineering::RevisionEnvelope r;
    r.revisionId.value = findStringField(json, "revisionId");
    r.sequence = findIntField(json, "sequence");
    {
        auto s = findStringField(json, "parentRevision");
        if (!s.empty() && s != "null") r.parentRevision.value = s;
    }
    {
        auto s = findStringField(json, "sourceRevision");
        if (!s.empty() && s != "null") r.sourceRevision.value = s;
    }
    r.committedAt = findStringField(json, "committedAt");
    r.committedBy = findStringField(json, "committedBy");
    r.changeSummary = findStringField(json, "changeSummary");
    return r;
}

// ── deserializeVersionRequirement（ADR-HY-015）──
static huayan::domain::engineering::VersionRequirement deserializeVersionRequirement(
    const std::string& json)
{
    huayan::domain::engineering::VersionRequirement v;
    auto kind = findStringField(json, "kind");
    v.kind = (kind == "RANGE")
        ? huayan::domain::engineering::VersionRequirementKind::Range
        : huayan::domain::engineering::VersionRequirementKind::Exact;
    v.exactVersion = findStringField(json, "exactVersion");
    v.minInclusive = findStringField(json, "minInclusive");
    v.maxExclusive = findStringField(json, "maxExclusive");
    return v;
}

// ── deserializeReferences（WBS-03）──
static std::vector<huayan::domain::engineering::ReferenceSpec> deserializeReferences(
    const std::string& jsonArray)
{
    std::vector<huayan::domain::engineering::ReferenceSpec> out;
    size_t p = 0;
    // parseObjectArray 接受 (json, pos)，此处直接遍历数组子串
    auto items = parseObjectArray(jsonArray, p);
    auto arr = readArray(jsonArray, p);
    if (arr.empty()) return out;
    size_t ap = 1;
    while (ap < arr.size()) {
        skipWs(arr, ap);
        if (ap >= arr.size() || arr[ap] == ']') break;
        auto sub = readObject(arr, ap);
        if (!sub.empty()) {
            huayan::domain::engineering::ReferenceSpec r;
            auto scope = findStringField(sub, "scope");
            r.scope = (scope == "INTRA_PROJECT")
                ? huayan::domain::engineering::ReferenceScope::IntraProject
                : huayan::domain::engineering::ReferenceScope::External;
            auto req = findStringField(sub, "requirement");
            r.requirement = (req == "OPTIONAL")
                ? huayan::domain::engineering::ReferenceRequirement::Optional
                : huayan::domain::engineering::ReferenceRequirement::Required;
            r.targetKind = findStringField(sub, "targetKind");
            r.targetIdentity.value = findStringField(sub, "targetIdentity");
            // versionRequirement（可选）
            {
                size_t vp = 0;
                skipWs(sub, vp);
                if (vp < sub.size() && sub[vp] == '{') ++vp;
                bool hasVr = false;
                while (vp < sub.size()) {
                    skipWs(sub, vp);
                    if (vp >= sub.size() || sub[vp] == '}') break;
                    auto k = parseString(sub, vp);
                    skipWs(sub, vp);
                    if (vp < sub.size() && sub[vp] == ':') ++vp;
                    if (k == "versionRequirement") {
                        auto vrSub = readObject(sub, vp);
                        if (!vrSub.empty()) r.versionRequirement = deserializeVersionRequirement(vrSub);
                        hasVr = true;
                    } else {
                        skipValue(sub, vp);
                    }
                    skipWs(sub, vp);
                    if (vp < sub.size() && sub[vp] == ',') ++vp;
                }
                (void)hasVr;
            }
            r.resolvedVersion = findStringField(sub, "resolvedVersion");
            r.dependencyRef = findStringField(sub, "dependencyRef");
            r.integrity = findStringField(sub, "integrity");
            out.push_back(std::move(r));
        }
        skipWs(arr, ap);
        if (ap < arr.size() && arr[ap] == ',') ++ap;
    }
    return out;
}

// ── deserializeContent（WBS-02 12 domains → 反向 round-trip 进 model 镜像）──
static huayan::domain::engineering::EngineeringContent deserializeContent(const std::string& json)
{
    huayan::domain::engineering::EngineeringContent c;
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return c;
    ++pos;

    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);

        auto items = readArray(json, pos);
        size_t p = 0;  // parseObjectArray 需要可写 pos 引用
        if (key == "objects") {
            auto subs = parseObjectArray(items, p);
            for (auto& s : subs) {
                huayan::domain::engineering::ModelObject o;
                o.id = findStringField(s, "id");
                o.name = findStringField(s, "name");
                o.type = findStringField(s, "type");
                o.parentId = findStringField(s, "parentId");
                c.objects.push_back(std::move(o));
            }
        } else if (key == "presentation") {
            auto subs = parseObjectArray(items, p);
            for (auto& s : subs) c.presentation.push_back(deserializeModelPage(s));
        } else if (key == "data") {
            auto subs = parseObjectArray(items, p);
            for (auto& s : subs) {
                auto kind = findStringField(s, "_kind");
                if (kind == "adapterMapping") {
                    huayan::domain::engineering::AdapterMapping m;
                    m.adapterId = findStringField(s, "adapterId");
                    m.protocol = findStringField(s, "protocol");
                    size_t mp = 0;
                    auto ids = readArray(s, mp);
                    size_t ip = 1;
                    while (ip < ids.size()) {
                        skipWs(ids, ip);
                        if (ip >= ids.size() || ids[ip] == ']') break;
                        m.mappedTagIds.push_back(parseString(ids, ip));
                        skipWs(ids, ip);
                        if (ip < ids.size() && ids[ip] == ',') ++ip;
                    }
                    c.dataAdapterMappings.push_back(std::move(m));
                } else {  // tagBinding（默认）
                    huayan::domain::engineering::ModelTagBinding b;
                    b.tagId = findStringField(s, "tagId");
                    b.objectId = findStringField(s, "objectId");
                    b.propertyName = findStringField(s, "propertyName");
                    b.adapterId = findStringField(s, "adapterId");
                    c.dataTagBindings.push_back(std::move(b));
                }
            }
        } else if (key == "behavior") {
            auto subs = parseObjectArray(items, p);
            for (auto& s : subs) {
                auto kind = findStringField(s, "_kind");
                if (kind == "rule") {
                    huayan::domain::engineering::ModelRule r;
                    r.id = findStringField(s, "id");
                    r.name = findStringField(s, "name");
                    r.ruleType = findStringField(s, "ruleType");
                    r.expression = findStringField(s, "expression");
                    c.behaviorRules.push_back(std::move(r));
                } else {  // action（默认）
                    huayan::domain::engineering::ModelAction a;
                    a.id = findStringField(s, "id");
                    a.name = findStringField(s, "name");
                    a.actionType = findStringField(s, "actionType");
                    a.targetId = findStringField(s, "targetId");
                    c.behaviorActions.push_back(std::move(a));
                }
            }
        } else if (key == "monitoring") {
            auto subs = parseObjectArray(items, p);
            for (auto& s : subs) {
                auto kind = findStringField(s, "_kind");
                if (kind == "trend") {
                    huayan::domain::engineering::ModelTrendConfig t;
                    t.id = findStringField(s, "id");
                    t.tagId = findStringField(s, "tagId");
                    t.sampleIntervalMs = static_cast<int32_t>(findIntField(s, "sampleIntervalMs"));
                    t.retentionPeriodSec = static_cast<int32_t>(findIntField(s, "retentionPeriodSec"));
                    c.monitoringTrends.push_back(std::move(t));
                } else {  // alarm（默认）
                    huayan::domain::engineering::ModelAlarm a;
                    a.id = findStringField(s, "id");
                    a.name = findStringField(s, "name");
                    a.sourceTagId = findStringField(s, "sourceTagId");
                    a.condition = findStringField(s, "condition");
                    a.severity = findStringField(s, "severity");
                    c.monitoringAlarms.push_back(std::move(a));
                }
            }
        } else if (key == "settings" || key == "definitions" || key == "applications"
                || key == "semantics" || key == "resources" || key == "releaseConfig"
                || key == "provenance") {
            // 未冻结 domain：opaque 保留（不增产品语义），仅存原始子对象文本
            auto sub = readObject(json, pos);
            if (!sub.empty()) {
                if (key == "settings") c.settings = sub;
                else if (key == "definitions") c.definitions = sub;
                else if (key == "applications") c.applications = sub;
                else if (key == "semantics") c.semantics = sub;
                else if (key == "resources") c.resources = sub;
                else if (key == "releaseConfig") c.releaseConfig = sub;
                else if (key == "provenance") c.provenance = sub;
            }
            continue;  // readObject 已消费子对象，跳过默认 skipValue
        } else {
            // 未知 content domain：closed core，fail-closed
            throw std::runtime_error(
                "canonical content unknown domain not allowed: " + key);
        }

        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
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
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{')
        throw std::runtime_error("canonical ProjectDocument must be a JSON object");

    std::string seenSchemaVersion;
    bool hasSchemaVersion = false;
    ++pos;

    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);

        // fail-closed：未知 root/core 字段不得静默吞掉后重新保存
        if (!isKnownRootKey(key)) {
            throw std::runtime_error(
                "canonical ProjectDocument unknown root/core field not allowed: " + key);
        }

        if (key == "schemaVersion") {
            seenSchemaVersion = parseString(json, pos);
            hasSchemaVersion = true;
        } else if (key == "metadata") {
            auto sub = readObject(json, pos);
            if (!sub.empty()) doc.metadata = deserializeMetadata(sub);
        } else if (key == "revision") {
            auto sub = readObject(json, pos);
            if (!sub.empty()) doc.revision = deserializeRevisionEnvelope(sub);
        } else if (key == "content") {
            auto sub = readObject(json, pos);
            if (!sub.empty()) doc.content = deserializeContent(sub);
        } else if (key == "references") {
            auto sub = readArray(json, pos);
            doc.references = deserializeReferences(sub);
        } else if (key == "validation") {
            auto sub = readObject(json, pos);
            if (!sub.empty())
                doc.validation = deserializeValidation(sub);
        } else if (key == "extensions") {
            auto sub = readObject(json, pos);
            size_t ep = 1;
            while (ep < sub.size()) {
                skipWs(sub, ep);
                if (ep >= sub.size() || sub[ep] == '}') break;
                auto ek = parseString(sub, ep);
                skipWs(sub, ep);
                if (ep < sub.size() && sub[ep] == ':') ++ep;
                doc.extensions[ek] = parseString(sub, ep);
                skipWs(sub, ep);
                if (ep < sub.size() && sub[ep] == ',') ++ep;
            }
        } else if (key == "model") {
            // 兼容镜像：canonical content 优先；model 仅在 content 为空时作为回填来源
            auto sub = readObject(json, pos);
            if (!sub.empty()) {
                auto m = deserializeModel(sub);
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
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items) {
                huayan::domain::engineering::AssetReferenceItem ref;
                ref.assetId = findStringField(sub, "assetId");
                ref.assetVersion = findStringField(sub, "assetVersion");
                ref.packageId = findStringField(sub, "packageId");
                if (!ref.assetId.empty()) doc.assetReferences.push_back(std::move(ref));
            }
        } else if (key == "deploymentProfileRef") {
            auto sub = readObject(json, pos);
            if (!sub.empty()) {
                doc.deploymentProfileRef.profileId = findStringField(sub, "profileId");
                doc.deploymentProfileRef.profileVersion = findStringField(sub, "profileVersion");
            }
        } else if (key == "revisions") {
            auto items = parseObjectArray(json, pos);
            for (auto& sub : items) {
                huayan::domain::engineering::ProjectRevision rev;
                rev.revision = findIntField(sub, "revision");
                rev.createdBy = findStringField(sub, "createdBy");
                rev.createdAt = findIntField(sub, "createdAt");
                rev.changeSummary = findStringField(sub, "changeSummary");
                rev.preChangeRevision = findIntField(sub, "preChangeRevision");
                doc.revisions.push_back(std::move(rev));
            }
        } else if (key == "revisionNumber") {
            doc.revisionNumber = parseInt(json, pos);
        }

        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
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

    // 反向把 canonical content round-trip 进兼容 model 镜像
    syncContentIntoModel(doc);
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
