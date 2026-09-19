#include <huayan/infrastructure/governance/VersionRepository.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace huayan::infrastructure::governance {

namespace {

std::string readFile(const std::filesystem::path& path) {
    std::ifstream input(path);
    if (!input.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(input)),
                        std::istreambuf_iterator<char>());
}

std::string quote(const std::string& value) {
    return "\"" + VersionRepository::escapeJson(value) + "\"";
}

void skipWs(const std::string& s, size_t& pos) {
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos;
}

std::string parseString(const std::string& s, size_t& pos) {
    if (pos >= s.size() || s[pos] != '"') return {};
    ++pos; std::string out;
    while (pos < s.size()) { char c = s[pos++]; if (c == '"') break; if (c == '\\' && pos < s.size()) { char e = s[pos++]; switch(e) { case '"': out+='"'; break; case '\\': out+='\\'; break; case 'n': out+='\n'; break; case 'r': out+='\r'; break; case 't': out+='\t'; break; default: out+=e; } } else out+=c; }
    return out;
}

std::int64_t parseInt(const std::string& s, size_t& pos) {
    skipWs(s, pos); bool neg = false;
    if (pos < s.size() && s[pos] == '-') { neg = true; ++pos; }
    std::int64_t val = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') { val = val * 10 + (s[pos] - '0'); ++pos; }
    return neg ? -val : val;
}

void skipValue(const std::string& s, size_t& pos) {
    skipWs(s, pos); if (pos >= s.size()) return; char c = s[pos];
    if (c == '"') { ++pos; while (pos < s.size()) { char c2 = s[pos++]; if (c2 == '"') break; if (c2 == '\\' && pos < s.size()) ++pos; } }
    else if (c == '{' || c == '[') { int depth = 1; char close = (c == '{') ? '}' : ']'; ++pos; while (pos < s.size() && depth > 0) { char c2 = s[pos++]; if (c2 == close) --depth; else if (c2 == c) ++depth; else if (c2 == '"') { while (pos < s.size()) { char c3 = s[pos++]; if (c3 == '"') break; if (c3 == '\\' && pos < s.size()) ++pos; } } } }
    else { while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos; }
}

std::string findString(const std::string& json, const std::string& key) {
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {}; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == '}') break; auto k = parseString(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ':') ++pos; skipWs(json, pos); if (k == key) { if (pos < json.size() && json[pos] == '"') return parseString(json, pos); return {}; } skipValue(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return {};
}

std::int64_t findInt(const std::string& json, const std::string& key) {
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return 0; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == '}') break; auto k = parseString(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ':') ++pos; skipWs(json, pos); if (k == key) return parseInt(json, pos); skipValue(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return 0;
}

std::string findRaw(const std::string& json, const std::string& key) {
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {}; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == '}') break; auto k = parseString(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ':') ++pos; skipWs(json, pos); if (k == key) { size_t start = pos; skipValue(json, pos); return json.substr(start, pos - start); } skipValue(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return {};
}

bool findBool(const std::string& json, const std::string& key) {
    return findRaw(json, key) == "true";
}

std::vector<std::string> parseObjectArray(const std::string& json) {
    std::vector<std::string> items;
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] == '{') { size_t start = pos; int depth = 1; ++pos; while (pos < json.size() && depth > 0) { char c = json[pos++]; if (c == '{') ++depth; else if (c == '}') --depth; else if (c == '"') { while (pos < json.size()) { char c2 = json[pos++]; if (c2 == '"') break; if (c2 == '\\' && pos < json.size()) ++pos; } } } items.push_back(json.substr(start, pos - start)); }
        else { ++pos; } skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return items;
}

std::vector<std::string> parseStringArray(const std::string& json) {
    std::vector<std::string> items;
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == ']') break; auto s = parseString(json, pos); items.push_back(std::move(s)); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return items;
}

std::string serializeStringArray(const std::vector<std::string>& items) {
    std::ostringstream oss; oss << '[';
    for (size_t i = 0; i < items.size(); ++i) { if (i) oss << ','; oss << quote(items[i]); }
    oss << ']'; return oss.str();
}

// ── VersionRef serialization ────────────────────────────

std::string serializeRef(const huayan::domain::governance::VersionRef& r) {
    std::ostringstream oss;
    oss << "{\"componentType\":" << quote(r.componentType) << ",\"componentName\":" << quote(r.componentName)
        << ",\"version\":" << quote(r.version) << ",\"contractVersion\":" << quote(r.contractVersion) << "}";
    return oss.str();
}

huayan::domain::governance::VersionRef deserializeRef(const std::string& json) {
    huayan::domain::governance::VersionRef r;
    r.componentType = findString(json, "componentType");
    r.componentName = findString(json, "componentName");
    r.version = findString(json, "version");
    r.contractVersion = findString(json, "contractVersion");
    return r;
}

}  // anonymous namespace

// ═══════════════════════════════════════════════════════════════════

std::string VersionRepository::escapeJson(const std::string& value) {
    std::string out; out.reserve(value.size() + 4);
    for (char c : value) {
        switch (c) {
        case '"': out += "\\\""; break; case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break; case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break; default: out += c; break;
        }
    }
    return out;
}

VersionRepository::VersionRepository(std::filesystem::path recordRoot,
                                       std::filesystem::path constraintRoot,
                                       std::filesystem::path ruleRoot,
                                       std::filesystem::path matrixRoot,
                                       std::filesystem::path auditRoot,
                                       std::filesystem::path archiveRoot)
    : m_recordRoot(std::move(recordRoot))
    , m_constraintRoot(std::move(constraintRoot))
    , m_ruleRoot(std::move(ruleRoot))
    , m_matrixRoot(std::move(matrixRoot))
    , m_auditRoot(std::move(auditRoot))
    , m_archiveRoot(std::move(archiveRoot)) {
    std::filesystem::create_directories(m_recordRoot);
    std::filesystem::create_directories(m_constraintRoot);
    std::filesystem::create_directories(m_ruleRoot);
    std::filesystem::create_directories(m_matrixRoot);
    std::filesystem::create_directories(m_auditRoot);
    std::filesystem::create_directories(m_archiveRoot);
    loadFromDisk();
}

void VersionRepository::validateId(std::string_view id, const char* label) {
    if (id.empty()) throw std::runtime_error(std::string("VERSION_PARAM_ERROR: ") + label + " is empty");
    if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("VERSION_PARAM_ERROR: ") + label + " contains '/'");
    if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("VERSION_PARAM_ERROR: ") + label + " contains '\\'");
    if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("VERSION_PARAM_ERROR: ") + label + " contains '..'");
}

std::filesystem::path VersionRepository::recordPath(std::string_view versionId) const
{ validateId(versionId, "versionId"); return m_recordRoot / (std::string(versionId) + ".json"); }

std::filesystem::path VersionRepository::constraintPath(std::string_view constraintId) const
{ validateId(constraintId, "constraintId"); return m_constraintRoot / (std::string(constraintId) + ".json"); }

std::filesystem::path VersionRepository::rulePath(std::string_view ruleId) const
{ validateId(ruleId, "ruleId"); return m_ruleRoot / (std::string(ruleId) + ".json"); }

std::filesystem::path VersionRepository::matrixPath(std::string_view scenario) const
{ validateId(scenario, "scenario"); return m_matrixRoot / (std::string(scenario) + ".json"); }

std::filesystem::path VersionRepository::auditPath(std::string_view auditId) const
{ validateId(auditId, "auditId"); return m_auditRoot / (std::string(auditId) + ".json"); }

std::filesystem::path VersionRepository::archivePath(std::string_view archiveId) const
{ validateId(archiveId, "archiveId"); return m_archiveRoot / (std::string(archiveId) + ".json"); }

void VersionRepository::atomicWrite(const std::filesystem::path& path, const std::string& content) const {
    std::filesystem::create_directories(path.parent_path());
    auto tmp = path.string() + ".tmp";
    { std::ofstream ofs(tmp, std::ios::trunc); if (!ofs.is_open()) throw std::runtime_error("VERSION_STORAGE_ERROR: write failed"); ofs << content; }
    std::filesystem::rename(tmp, path);
}

// ── loadFromDisk ───────────────────────────────────────

void VersionRepository::loadFromDisk() {
    m_records.clear(); m_constraints.clear(); m_rules.clear(); m_matrices.clear(); m_audits.clear(); m_archives.clear();

    auto loadJson = [](const std::filesystem::path& dir, auto& map, auto deserialize) {
        if (!std::filesystem::exists(dir)) return;
        for (const auto& entry : std::filesystem::directory_iterator(dir)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto content = readFile(entry.path());
            if (content.empty()) continue;
            auto obj = deserialize(content);
            if (!obj.first.empty()) map[obj.first] = std::move(obj.second);
        }
    };

    loadJson(m_recordRoot, m_records, [](const std::string& json) -> std::pair<std::string, domain::governance::VersionRecord> {
        auto r = deserializeRecord(json); return {r.versionId, std::move(r)};
    });
    loadJson(m_constraintRoot, m_constraints, [](const std::string& json) -> std::pair<std::string, domain::governance::VersionConstraint> {
        auto c = deserializeConstraint(json); return {c.constraintId, std::move(c)};
    });
    loadJson(m_ruleRoot, m_rules, [](const std::string& json) -> std::pair<std::string, domain::governance::CompatibilityRule> {
        auto r = deserializeRule(json); return {r.ruleId, std::move(r)};
    });
    loadJson(m_matrixRoot, m_matrices, [](const std::string& json) -> std::pair<std::string, domain::governance::CompatibilityMatrix> {
        auto m = deserializeMatrix(json); return {m.scenario, std::move(m)}; // key by scenario
    });

    // audits are stored as a list, not a map
    if (std::filesystem::exists(m_auditRoot)) {
        std::vector<std::pair<std::string, domain::governance::VersionAuditRecord>> temp;
        for (const auto& entry : std::filesystem::directory_iterator(m_auditRoot)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto content = readFile(entry.path());
            if (content.empty()) continue;
            auto a = deserializeAudit(content);
            if (!a.auditId.empty()) m_audits.push_back(std::move(a));
        }
    }
    std::sort(m_audits.begin(), m_audits.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });

    loadJson(m_archiveRoot, m_archives, [](const std::string& json) -> std::pair<std::string, domain::governance::VersionArchiveRecord> {
        auto a = deserializeArchive(json); return {a.archiveId, std::move(a)};
    });
}

// ═══════════════════════════════════════════════════════════════════
//  序列化/反序列化
// ═══════════════════════════════════════════════════════════════════

std::string VersionRepository::serializeRecord(const domain::governance::VersionRecord& r) {
    std::ostringstream oss;
    oss << "{\"versionId\":" << quote(r.versionId)
        << ",\"componentType\":" << quote(r.componentType)
        << ",\"componentName\":" << quote(r.componentName)
        << ",\"version\":" << quote(r.version)
        << ",\"versionScheme\":" << quote(r.versionScheme)
        << ",\"contractVersion\":" << quote(r.contractVersion)
        << ",\"buildId\":" << quote(r.buildId)
        << ",\"source\":" << quote(r.source)
        << ",\"status\":" << quote(r.status)
        << ",\"idempotencyKey\":" << quote(r.idempotencyKey)
        << ",\"createdBy\":" << quote(r.createdBy)
        << ",\"createdAt\":" << r.createdAt << ",\"updatedAt\":" << r.updatedAt;
    // metadata: {"key1":"val1","key2":"val2"}
    oss << ",\"metadata\":{";
    bool first = true;
    for (const auto& [k, v] : r.metadata) {
        if (!first) oss << ",";
        oss << quote(k) << ":" << quote(v);
        first = false;
    }
    oss << "}}";
    return oss.str();
}

domain::governance::VersionRecord VersionRepository::deserializeRecord(const std::string& json) {
    domain::governance::VersionRecord r;
    r.versionId = findString(json, "versionId");
    r.componentType = findString(json, "componentType");
    r.componentName = findString(json, "componentName");
    r.version = findString(json, "version");
    r.versionScheme = findString(json, "versionScheme");
    r.contractVersion = findString(json, "contractVersion");
    r.buildId = findString(json, "buildId");
    r.source = findString(json, "source");
    r.status = findString(json, "status");
    r.idempotencyKey = findString(json, "idempotencyKey");
    r.createdBy = findString(json, "createdBy");
    r.createdAt = findInt(json, "createdAt");
    r.updatedAt = findInt(json, "updatedAt");
    // Parse metadata: {"key1":"val1","key2":"val2"}
    {
        auto raw = findRaw(json, "metadata");
        if (!raw.empty() && raw.front() == '{') {
            size_t pos = 1;
            while (pos < raw.size()) {
                auto k = parseString(raw, pos);
                if (k.empty()) break;
                skipWs(raw, pos);
                if (pos < raw.size() && raw[pos] == ':') ++pos;
                skipWs(raw, pos);
                auto v = parseString(raw, pos);
                skipWs(raw, pos);
                if (pos < raw.size() && raw[pos] == ',') ++pos;
                if (!k.empty()) r.metadata[k] = v;
            }
        }
    }
    return r;
}

std::string VersionRepository::serializeConstraint(const domain::governance::VersionConstraint& c) {
    std::ostringstream oss;
    oss << "{\"constraintId\":" << quote(c.constraintId)
        << ",\"componentName\":" << quote(c.componentName)
        << ",\"minVersion\":" << quote(c.minVersion)
        << ",\"maxVersion\":" << quote(c.maxVersion)
        << ",\"allowedRange\":" << quote(c.allowedRange)
        << ",\"blockedRange\":" << quote(c.blockedRange)
        << ",\"status\":" << quote(c.status)
        << ",\"createdBy\":" << quote(c.createdBy)
        << ",\"createdAt\":" << c.createdAt << "}";
    return oss.str();
}

domain::governance::VersionConstraint VersionRepository::deserializeConstraint(const std::string& json) {
    domain::governance::VersionConstraint c;
    c.constraintId = findString(json, "constraintId");
    c.componentName = findString(json, "componentName");
    c.minVersion = findString(json, "minVersion");
    c.maxVersion = findString(json, "maxVersion");
    c.allowedRange = findString(json, "allowedRange");
    c.blockedRange = findString(json, "blockedRange");
    c.status = findString(json, "status");
    c.createdBy = findString(json, "createdBy");
    c.createdAt = findInt(json, "createdAt");
    return c;
}

std::string VersionRepository::serializeRule(const domain::governance::CompatibilityRule& r) {
    std::ostringstream oss;
    oss << "{\"ruleId\":" << quote(r.ruleId)
        << ",\"sourceRef\":" << serializeRef(r.sourceRef)
        << ",\"targetRef\":" << serializeRef(r.targetRef)
        << ",\"scenario\":" << quote(r.scenario)
        << ",\"level\":" << quote(r.level)
        << ",\"priority\":" << r.priority
        << ",\"message\":" << quote(r.message)
        << ",\"status\":" << quote(r.status)
        << ",\"createdBy\":" << quote(r.createdBy)
        << ",\"createdAt\":" << r.createdAt << ",\"updatedAt\":" << r.updatedAt << "}";
    return oss.str();
}

domain::governance::CompatibilityRule VersionRepository::deserializeRule(const std::string& json) {
    domain::governance::CompatibilityRule r;
    r.ruleId = findString(json, "ruleId");
    { auto raw = findRaw(json, "sourceRef"); r.sourceRef = deserializeRef(raw); }
    { auto raw = findRaw(json, "targetRef"); r.targetRef = deserializeRef(raw); }
    r.scenario = findString(json, "scenario");
    r.level = findString(json, "level");
    r.priority = static_cast<int>(findInt(json, "priority"));
    r.message = findString(json, "message");
    r.status = findString(json, "status");
    r.createdBy = findString(json, "createdBy");
    r.createdAt = findInt(json, "createdAt");
    r.updatedAt = findInt(json, "updatedAt");
    return r;
}

std::string VersionRepository::serializeMatrix(const domain::governance::CompatibilityMatrix& m) {
    std::ostringstream oss;
    oss << "{\"matrixId\":" << quote(m.matrixId)
        << ",\"scenario\":" << quote(m.scenario)
        << ",\"updatedAt\":" << m.updatedAt << "}";
    return oss.str();
}

domain::governance::CompatibilityMatrix VersionRepository::deserializeMatrix(const std::string& json) {
    domain::governance::CompatibilityMatrix m;
    m.matrixId = findString(json, "matrixId");
    m.scenario = findString(json, "scenario");
    m.updatedAt = findInt(json, "updatedAt");
    return m;
}

std::string VersionRepository::serializeAudit(const domain::governance::VersionAuditRecord& a) {
    std::ostringstream oss;
    oss << "{\"auditId\":" << quote(a.auditId)
        << ",\"action\":" << quote(a.action)
        << ",\"componentName\":" << quote(a.componentName)
        << ",\"version\":" << quote(a.version)
        << ",\"scenario\":" << quote(a.scenario)
        << ",\"result\":" << quote(a.result)
        << ",\"operator_\":" << quote(a.m_operator)
        << ",\"createdAt\":" << a.createdAt << "}";
    return oss.str();
}

domain::governance::VersionAuditRecord VersionRepository::deserializeAudit(const std::string& json) {
    domain::governance::VersionAuditRecord a;
    a.auditId = findString(json, "auditId");
    a.action = findString(json, "action");
    a.componentName = findString(json, "componentName");
    a.version = findString(json, "version");
    a.scenario = findString(json, "scenario");
    a.result = findString(json, "result");
    a.m_operator = findString(json, "operator_");
    a.createdAt = findInt(json, "createdAt");
    return a;
}

std::string VersionRepository::serializeArchive(const domain::governance::VersionArchiveRecord& a) {
    std::ostringstream oss;
    oss << "{\"archiveId\":" << quote(a.archiveId)
        << ",\"versionId\":" << quote(a.versionId)
        << ",\"archivedBy\":" << quote(a.archivedBy)
        << ",\"archivedAt\":" << a.archivedAt
        << ",\"success\":" << (a.success ? "true" : "false") << "}";
    return oss.str();
}

domain::governance::VersionArchiveRecord VersionRepository::deserializeArchive(const std::string& json) {
    domain::governance::VersionArchiveRecord a;
    a.archiveId = findString(json, "archiveId");
    a.versionId = findString(json, "versionId");
    a.archivedBy = findString(json, "archivedBy");
    a.archivedAt = findInt(json, "archivedAt");
    a.success = findBool(json, "success");
    return a;
}

// ═══════════════════════════════════════════════════════════════════
//  IRepository 实现
// ═══════════════════════════════════════════════════════════════════

void VersionRepository::saveVersionRecord(const domain::governance::VersionRecord& record) {
    if (record.versionId.empty()) throw std::runtime_error("VERSION_PARAM_ERROR: versionId empty");
    m_records[record.versionId] = record;
    atomicWrite(recordPath(record.versionId), serializeRecord(record));
}

std::optional<domain::governance::VersionRecord> VersionRepository::getVersionRecord(
    std::string_view versionId) const {
    validateId(versionId, "versionId");
    auto it = m_records.find(std::string(versionId));
    if (it == m_records.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::governance::VersionRecord> VersionRepository::listVersionRecords(
    std::string_view componentType, std::string_view componentName, std::string_view status) const {
    std::vector<domain::governance::VersionRecord> result;
    for (const auto& [_, r] : m_records) {
        if (!componentType.empty() && r.componentType != componentType) continue;
        if (!componentName.empty() && r.componentName != componentName) continue;
        if (!status.empty() && r.status != status) continue;
        result.push_back(r);
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return result;
}

std::optional<domain::governance::VersionRecord> VersionRepository::findRecordByIdempotencyKey(
    std::string_view idempotencyKey) const {
    for (const auto& [_, r] : m_records) {
        if (r.idempotencyKey == idempotencyKey) return r;
    }
    return std::nullopt;
}

void VersionRepository::saveVersionConstraint(const domain::governance::VersionConstraint& constraint) {
    if (constraint.constraintId.empty()) throw std::runtime_error("VERSION_PARAM_ERROR: constraintId empty");
    m_constraints[constraint.constraintId] = constraint;
    atomicWrite(constraintPath(constraint.constraintId), serializeConstraint(constraint));
}

std::optional<domain::governance::VersionConstraint> VersionRepository::getVersionConstraint(
    std::string_view constraintId) const {
    validateId(constraintId, "constraintId");
    auto it = m_constraints.find(std::string(constraintId));
    if (it == m_constraints.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::governance::VersionConstraint> VersionRepository::findConstraintsByComponent(
    std::string_view componentName) const {
    validateId(componentName, "componentName");
    std::vector<domain::governance::VersionConstraint> result;
    for (const auto& [_, c] : m_constraints) {
        if (c.componentName == componentName) result.push_back(c);
    }
    return result;
}

void VersionRepository::saveCompatibilityRule(const domain::governance::CompatibilityRule& rule) {
    if (rule.ruleId.empty()) throw std::runtime_error("VERSION_PARAM_ERROR: ruleId empty");
    m_rules[rule.ruleId] = rule;
    atomicWrite(rulePath(rule.ruleId), serializeRule(rule));
}

std::optional<domain::governance::CompatibilityRule> VersionRepository::getCompatibilityRule(
    std::string_view ruleId) const {
    validateId(ruleId, "ruleId");
    auto it = m_rules.find(std::string(ruleId));
    if (it == m_rules.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::governance::CompatibilityRule> VersionRepository::listCompatibilityRules(
    std::string_view scenario) const {
    std::vector<domain::governance::CompatibilityRule> result;
    for (const auto& [_, r] : m_rules) {
        if (!scenario.empty() && r.scenario != scenario) continue;
        result.push_back(r);
    }
    return result;
}

void VersionRepository::saveCompatibilityMatrix(const domain::governance::CompatibilityMatrix& matrix) {
    if (matrix.matrixId.empty()) throw std::runtime_error("VERSION_PARAM_ERROR: matrixId empty");
    m_matrices[matrix.scenario] = matrix; // key by scenario
    atomicWrite(matrixPath(matrix.scenario), serializeMatrix(matrix));
}

std::optional<domain::governance::CompatibilityMatrix> VersionRepository::getCompatibilityMatrix(
    std::string_view scenario) const {
    validateId(scenario, "scenario");
    auto it = m_matrices.find(std::string(scenario));
    if (it == m_matrices.end()) return std::nullopt;
    return it->second;
}

void VersionRepository::saveVersionAuditRecord(const domain::governance::VersionAuditRecord& record) {
    if (record.auditId.empty()) throw std::runtime_error("VERSION_PARAM_ERROR: auditId empty");
    m_audits.push_back(record);
    atomicWrite(auditPath(record.auditId), serializeAudit(record));
}

std::vector<domain::governance::VersionAuditRecord> VersionRepository::listVersionAuditRecords(
    std::string_view componentName, std::string_view action) const {
    std::vector<domain::governance::VersionAuditRecord> result;
    for (const auto& a : m_audits) {
        if (!componentName.empty() && a.componentName != componentName) continue;
        if (!action.empty() && a.action != action) continue;
        result.push_back(a);
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return result;
}

void VersionRepository::saveVersionArchiveRecord(const domain::governance::VersionArchiveRecord& record) {
    if (record.archiveId.empty()) throw std::runtime_error("VERSION_PARAM_ERROR: archiveId empty");
    m_archives[record.archiveId] = record;
    atomicWrite(archivePath(record.archiveId), serializeArchive(record));
}

std::optional<domain::governance::VersionArchiveRecord> VersionRepository::getVersionArchiveRecord(
    std::string_view archiveId) const {
    validateId(archiveId, "archiveId");
    auto it = m_archives.find(std::string(archiveId));
    if (it == m_archives.end()) return std::nullopt;
    return it->second;
}

}  // namespace huayan::infrastructure::governance
