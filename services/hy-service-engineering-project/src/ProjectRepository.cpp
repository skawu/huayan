#include <huayan/infrastructure/engineering/ProjectRepository.h>

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <random>
#include <sstream>
#include <stdexcept>
#include <string>

namespace huayan::infrastructure::engineering {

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
    ++pos; // skip opening quote
    return ProjectRepository::unescapeJson(s, pos); // 使用静态方法
}

/// 注意：下面用到的静态方法需要从类外部调用，由于它们都是公开的静态方法
/// 所以可以正常访问。但为了方便，在free function中通过类作用域调用。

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

/// 跳过 JSON 值
static void skipValue(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size()) return;
    if (s[pos] == '{') {
        int depth = 1;
        ++pos;
        while (pos < s.size() && depth > 0) {
            if (s[pos] == '{') ++depth;
            else if (s[pos] == '}') --depth;
            else if (s[pos] == '"') {
                ++pos;
                ProjectRepository::unescapeJson(s, pos);
                continue;
            }
            ++pos;
        }
    } else if (s[pos] == '[') {
        int depth = 1;
        ++pos;
        while (pos < s.size() && depth > 0) {
            if (s[pos] == '[') ++depth;
            else if (s[pos] == ']') --depth;
            else if (s[pos] == '"') {
                ++pos;
                ProjectRepository::unescapeJson(s, pos);
                continue;
            }
            ++pos;
        }
    } else if (s[pos] == '"') {
        ++pos;
        ProjectRepository::unescapeJson(s, pos);
    } else {
        while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
            ++pos;
    }
}

/// 解析 JSON 对象键值对中的字符串值（已知 key 已匹配）
static std::string parseStringValue(const std::string& json, size_t& pos)
{
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == ':') ++pos;
    skipWs(json, pos);
    return parseString(json, pos);
}

/// 解析 JSON 对象键值对中的整数值
static int64_t parseIntValue(const std::string& json, size_t& pos)
{
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == ':') ++pos;
    skipWs(json, pos);
    return parseInt(json, pos);
}

/// 搜索指定 key 并返回其字符串值（JSON 对象起始必须是 {）
static std::string findStringField(const std::string& json, const std::string& key)
{
    size_t pos = 0;
    skipWs(json, pos);
    if (pos < json.size() && json[pos] == '{') ++pos; // 跳过开头的 {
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
    if (pos < json.size() && json[pos] == '{') ++pos; // 跳过开头的 {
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

// ── 序列化: ProjectMetadata ───────────────────────────────────────

static std::string serializeMetadata(const huayan::domain::engineering::ProjectMetadata& m)
{
    std::ostringstream oss;
    oss << "{"
        << "\"id\":\"" << ProjectRepository::escapeJson(m.id.value) << "\","
        << "\"name\":\"" << ProjectRepository::escapeJson(m.name) << "\","
        << "\"description\":\"" << ProjectRepository::escapeJson(m.description) << "\","
        << "\"version\":\"" << ProjectRepository::escapeJson(m.version) << "\","
        << "\"status\":" << static_cast<int>(m.status) << ","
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
    m.status = static_cast<huayan::domain::engineering::ProjectStatus>(findIntField(json, "status"));
    m.createdBy = findStringField(json, "createdBy");
    m.createdAt = findIntField(json, "createdAt");
    m.updatedBy = findStringField(json, "updatedBy");
    m.updatedAt = findIntField(json, "updatedAt");
    m.industry = findStringField(json, "industry");
    m.scenario = findStringField(json, "scenario");
    return m;
}

// ── 序列化: ProjectModel ─────────────────────────────────────────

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

static std::string serializeModel(const huayan::domain::engineering::ProjectModel& model)
{
    std::ostringstream oss;
    // objects
    oss << "{\"objects\":[";
    for (size_t i = 0; i < model.objects.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeModelObject(model.objects[i]);
    }
    oss << "],\"tagBindings\":[";
    for (size_t i = 0; i < model.tagBindings.size(); ++i) {
        if (i > 0) oss << ",";
        const auto& b = model.tagBindings[i];
        oss << "{"
            << "\"tagId\":\"" << ProjectRepository::escapeJson(b.tagId) << "\","
            << "\"objectId\":\"" << ProjectRepository::escapeJson(b.objectId) << "\","
            << "\"propertyName\":\"" << ProjectRepository::escapeJson(b.propertyName) << "\","
            << "\"adapterId\":\"" << ProjectRepository::escapeJson(b.adapterId) << "\""
            << "}";
    }
    // 简化：pages, actions, rules, alarms, trendConfigs, adapterMappings 序列化为空数组
    // 完整的双向序列化会大幅增加代码量，当前最小实现确保可持久化必要字段
    oss << "],\"pages\":[],\"actions\":[],\"rules\":[],\"alarms\":[],";
    oss << "\"trendConfigs\":[],\"adapterMappings\":[]}";
    return oss.str();
}

// ── 序列化: AssetReferenceItem ───────────────────────────────────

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

// ── 序列化: ProjectRevision ──────────────────────────────────────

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

// ── 序列化: DeploymentProfileRef ─────────────────────────────────

static std::string serializeDeployRef(const huayan::domain::engineering::DeploymentProfileRef& d)
{
    std::ostringstream oss;
    oss << "{"
        << "\"profileId\":\"" << ProjectRepository::escapeJson(d.profileId) << "\","
        << "\"profileVersion\":\"" << ProjectRepository::escapeJson(d.profileVersion) << "\""
        << "}";
    return oss.str();
}

// ── 序列化顶层: ProjectDocument ──────────────────────────────────

std::string ProjectRepository::serializeProject(const domain::engineering::ProjectDocument& doc)
{
    std::ostringstream oss;
    oss << "{"
        << "\"metadata\":" << serializeMetadata(doc.metadata) << ","
        << "\"model\":" << serializeModel(doc.model) << ","
        << "\"assetReferences\":[";
    for (size_t i = 0; i < doc.assetReferences.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeAssetRef(doc.assetReferences[i]);
    }
    oss << "],"
        << "\"deploymentProfileRef\":" << serializeDeployRef(doc.deploymentProfileRef) << ","
        << "\"revisions\":[";
    for (size_t i = 0; i < doc.revisions.size(); ++i) {
        if (i > 0) oss << ",";
        oss << serializeRevision(doc.revisions[i]);
    }
    oss << "],"
        << "\"revisionNumber\":" << doc.revisionNumber
        << "}";
    return oss.str();
}

// ── 反序列化顶层: ProjectDocument ────────────────────────────────

domain::engineering::ProjectDocument ProjectRepository::deserializeProject(const std::string& json)
{
    domain::engineering::ProjectDocument doc;
    size_t pos = 0;
    skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return doc;
    ++pos; // skip {

    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto key = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);

        if (key == "metadata") {
            // 提取大括号内的内容
            if (pos < json.size() && json[pos] == '{') {
                size_t start = pos;
                int depth = 1; ++pos;
                while (pos < json.size() && depth > 0) {
                    if (json[pos] == '{') ++depth;
                    else if (json[pos] == '}') --depth;
                    else if (json[pos] == '"') { ++pos; ProjectRepository::unescapeJson(json, pos); continue; }
                    ++pos;
                }
                doc.metadata = deserializeMetadata(json.substr(start, pos - start));
            }
        } else if (key == "assetReferences") {
            if (pos < json.size() && json[pos] == '[') {
                ++pos;
                while (pos < json.size()) {
                    skipWs(json, pos);
                    if (pos >= json.size() || json[pos] == ']') break;
                    if (json[pos] == '{') {
                        size_t start = pos;
                        int depth = 1; ++pos;
                        while (pos < json.size() && depth > 0) {
                            if (json[pos] == '{') ++depth;
                            else if (json[pos] == '}') --depth;
                            else if (json[pos] == '"') { ++pos; ProjectRepository::unescapeJson(json, pos); continue; }
                            ++pos;
                        }
                        auto sub = json.substr(start, pos - start);
                        domain::engineering::AssetReferenceItem ref;
                        ref.assetId = findStringField(sub, "assetId");
                        ref.assetVersion = findStringField(sub, "assetVersion");
                        ref.packageId = findStringField(sub, "packageId");
                        doc.assetReferences.push_back(std::move(ref));
                    }
                    skipWs(json, pos);
                    if (pos < json.size() && json[pos] == ',') ++pos;
                }
                if (pos < json.size() && json[pos] == ']') ++pos;
            }
        } else if (key == "revisions") {
            if (pos < json.size() && json[pos] == '[') {
                ++pos;
                while (pos < json.size()) {
                    skipWs(json, pos);
                    if (pos >= json.size() || json[pos] == ']') break;
                    if (json[pos] == '{') {
                        size_t start = pos;
                        int depth = 1; ++pos;
                        while (pos < json.size() && depth > 0) {
                            if (json[pos] == '{') ++depth;
                            else if (json[pos] == '}') --depth;
                            else if (json[pos] == '"') { ++pos; ProjectRepository::unescapeJson(json, pos); continue; }
                            ++pos;
                        }
                        auto sub = json.substr(start, pos - start);
                        domain::engineering::ProjectRevision rev;
                        rev.revision = findIntField(sub, "revision");
                        rev.createdBy = findStringField(sub, "createdBy");
                        rev.createdAt = findIntField(sub, "createdAt");
                        rev.changeSummary = findStringField(sub, "changeSummary");
                        rev.preChangeRevision = findIntField(sub, "preChangeRevision");
                        doc.revisions.push_back(std::move(rev));
                    }
                    skipWs(json, pos);
                    if (pos < json.size() && json[pos] == ',') ++pos;
                }
                if (pos < json.size() && json[pos] == ']') ++pos;
            }
        } else if (key == "revisionNumber") {
            doc.revisionNumber = parseInt(json, pos);
        } else {
            skipValue(json, pos);
        }

        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }

    // 从 json 中独立解析 metadata 中的字段（因为前面的 parser 已经解析了 metadata 块）
    // 但 metadata 已经在上面被 deserializeMetadata 处理了
    // 还需要从 root level 解析 model
    doc.model = domain::engineering::ProjectModel{}; // empty for now, minimal deserialization

    return doc;
}

// ── 序列化 ValidationResult ──────────────────────────────────────

std::string ProjectRepository::serializeValidation(const domain::engineering::ModelValidationResult& r)
{
    std::ostringstream oss;
    oss << "{"
        << "\"projectId\":\"" << escapeJson(r.projectId) << "\","
        << "\"revision\":" << r.revision << ","
        << "\"blockers\":[],\"errors\":[],\"warnings\":[],\"suggestions\":[],"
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
    return r;
}

// ── 序列化 Snapshot ──────────────────────────────────────────────

std::string ProjectRepository::serializeSnapshot(const domain::engineering::ProjectSnapshot& s)
{
    std::ostringstream oss;
    oss << "{"
        << "\"snapshotId\":\"" << escapeJson(s.snapshotId) << "\","
        << "\"projectId\":\"" << escapeJson(s.projectId) << "\","
        << "\"revision\":" << s.revision << ","
        << "\"createdAt\":" << s.createdAt
        << "}";
    return oss.str();
}

domain::engineering::ProjectSnapshot ProjectRepository::deserializeSnapshot(const std::string& json)
{
    domain::engineering::ProjectSnapshot snap;
    snap.snapshotId = findStringField(json, "snapshotId");
    snap.projectId = findStringField(json, "projectId");
    snap.revision = findIntField(json, "revision");
    snap.createdAt = findIntField(json, "createdAt");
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

        auto doc = deserializeProject(content);
        if (!doc.metadata.id.value.empty()) {
            m_projects[doc.metadata.id.value] = std::move(doc);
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

    stored.metadata.createdAt = now;
    stored.metadata.updatedAt = now;
    stored.metadata.status = domain::engineering::ProjectStatus::Draft;
    stored.revisionNumber = 0;

    domain::engineering::ProjectRevision initialRev;
    initialRev.revision = 0;
    initialRev.createdBy = stored.metadata.createdBy;
    initialRev.createdAt = now;
    initialRev.changeSummary = "工程创建";
    initialRev.preChangeRevision = -1;
    stored.revisions.push_back(std::move(initialRev));

    const auto id = stored.metadata.id.value;
    // 落盘
    auto dir = projectDir(id);
    std::filesystem::create_directories(dir);
    atomicWrite(projectJsonPath(id), serializeProject(stored));

    // 更新内存索引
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

    // 乐观锁冲突检测
    if (doc.revisionNumber != baseRevision) {
        throw std::runtime_error(
            "PROJECT_VERSION_CONFLICT: project=" + key
            + " expected=" + std::to_string(baseRevision)
            + " actual=" + std::to_string(doc.revisionNumber));
    }

    const auto now = nowSec();
    const int64_t newRev = doc.revisionNumber + 1;

    // 更新模型
    doc.model = model;
    doc.revisionNumber = newRev;
    doc.metadata.updatedAt = now;
    doc.metadata.updatedBy = std::string(changedBy);
    doc.metadata.status = domain::engineering::ProjectStatus::Active;

    // 追加修订记录
    domain::engineering::ProjectRevision rev;
    rev.revision = newRev;
    rev.createdBy = std::string(changedBy);
    rev.createdAt = now;
    rev.changeSummary = std::string(changeSummary);
    rev.preChangeRevision = baseRevision;
    doc.revisions.push_back(std::move(rev));

    // 落盘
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

    // 落盘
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

    // 落盘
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

    // 落盘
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
