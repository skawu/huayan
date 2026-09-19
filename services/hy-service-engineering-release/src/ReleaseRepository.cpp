#include <huayan/infrastructure/engineering/ReleaseRepository.h>

#include <algorithm>
#include <fstream>
#include <sstream>
#include <stdexcept>

namespace huayan::infrastructure::engineering {

namespace {

std::string readFile(const std::filesystem::path& path)
{
    std::ifstream input(path);
    if (!input.is_open()) return {};
    return std::string((std::istreambuf_iterator<char>(input)),
                        std::istreambuf_iterator<char>());
}

std::string quote(const std::string& value)
{
    return "\"" + ReleaseRepository::escapeJson(value) + "\"";
}

void skipWs(const std::string& s, size_t& pos)
{
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos;
}

std::string parseString(const std::string& s, size_t& pos)
{
    if (pos >= s.size() || s[pos] != '"') return {};
    ++pos;
    std::string out;
    while (pos < s.size()) {
        char c = s[pos++];
        if (c == '"') break;
        if (c == '\\' && pos < s.size()) {
            char e = s[pos++];
            switch (e) {
            case '"': out += '"'; break;
            case '\\': out += '\\'; break;
            case 'n': out += '\n'; break;
            case 'r': out += '\r'; break;
            case 't': out += '\t'; break;
            default: out += e; break;
            }
        } else { out += c; }
    }
    return out;
}

std::int64_t parseInt(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    bool neg = false;
    if (pos < s.size() && s[pos] == '-') { neg = true; ++pos; }
    std::int64_t val = 0;
    while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9') {
        val = val * 10 + (s[pos] - '0');
        ++pos;
    }
    return neg ? -val : val;
}

void skipValue(const std::string& s, size_t& pos)
{
    skipWs(s, pos);
    if (pos >= s.size()) return;
    char c = s[pos];
    if (c == '"') { ++pos; while (pos < s.size()) { char c2 = s[pos++]; if (c2 == '"') break; if (c2 == '\\' && pos < s.size()) ++pos; } }
    else if (c == '{' || c == '[') { int depth = 1; char close = (c == '{') ? '}' : ']'; ++pos; while (pos < s.size() && depth > 0) { char c2 = s[pos++]; if (c2 == close) --depth; else if (c2 == c) ++depth; else if (c2 == '"') { while (pos < s.size()) { char c3 = s[pos++]; if (c3 == '"') break; if (c3 == '\\' && pos < s.size()) ++pos; } } } }
    else { while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']' && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos; }
}

std::string findString(const std::string& json, const std::string& key)
{
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {}; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == '}') break; auto k = parseString(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ':') ++pos; skipWs(json, pos); if (k == key) { if (pos < json.size() && json[pos] == '"') return parseString(json, pos); return {}; } skipValue(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return {};
}

std::int64_t findInt(const std::string& json, const std::string& key)
{
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return 0; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == '}') break; auto k = parseString(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ':') ++pos; skipWs(json, pos); if (k == key) return parseInt(json, pos); skipValue(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return 0;
}

std::string findRaw(const std::string& json, const std::string& key)
{
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {}; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == '}') break; auto k = parseString(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ':') ++pos; skipWs(json, pos); if (k == key) { size_t start = pos; skipValue(json, pos); return json.substr(start, pos - start); } skipValue(json, pos); skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return {};
}

std::vector<std::string> parseObjectArray(const std::string& json)
{
    std::vector<std::string> items;
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] == '{') { size_t start = pos; int depth = 1; ++pos; while (pos < json.size() && depth > 0) { char c = json[pos++]; if (c == '{') ++depth; else if (c == '}') --depth; else if (c == '"') { while (pos < json.size()) { char c2 = json[pos++]; if (c2 == '"') break; if (c2 == '\\' && pos < json.size()) ++pos; } } } items.push_back(json.substr(start, pos - start)); }
        else { ++pos; } skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return items;
}

bool findBool(const std::string& json, const std::string& key)
{
    auto raw = findRaw(json, key);
    return raw == "true";
}

std::vector<std::string> parseStringArray(const std::string& json)
{
    std::vector<std::string> items;
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items; ++pos;
    while (pos < json.size()) { skipWs(json, pos); if (pos >= json.size() || json[pos] == ']') break;
        auto s = parseString(json, pos); if (!s.empty()) items.push_back(std::move(s));
        skipWs(json, pos); if (pos < json.size() && json[pos] == ',') ++pos; }
    return items;
}

std::string serializeStringArray(const std::vector<std::string>& items)
{
    std::ostringstream oss; oss << '[';
    for (size_t i = 0; i < items.size(); ++i) { if (i) oss << ','; oss << quote(items[i]); }
    oss << ']'; return oss.str();
}

// ── ReleaseWindow serialize/deserialize ─────────────────

std::string serializeWindow(const huayan::domain::engineering::ReleaseWindow& w)
{
    std::ostringstream oss;
    oss << "{\"windowId\":" << quote(w.windowId) << ",\"startAt\":" << w.startAt
        << ",\"endAt\":" << w.endAt << ",\"timezone\":" << quote(w.timezone)
        << ",\"policy\":" << quote(w.policy) << "}";
    return oss.str();
}

huayan::domain::engineering::ReleaseWindow deserializeWindow(const std::string& json)
{
    huayan::domain::engineering::ReleaseWindow w;
    w.windowId = findString(json, "windowId");
    w.startAt = findInt(json, "startAt");
    w.endAt = findInt(json, "endAt");
    w.timezone = findString(json, "timezone");
    w.policy = findString(json, "policy");
    return w;
}

// ── ReleaseStrategy serialize/deserialize ───────────────

std::string serializeStrategy(const huayan::domain::engineering::ReleaseStrategy& s)
{
    std::ostringstream oss;
    oss << "{\"strategyType\":" << quote(s.strategyType) << ",\"batchMode\":" << quote(s.batchMode)
        << ",\"failurePolicy\":" << quote(s.failurePolicy)
        << ",\"approvalRequired\":" << (s.approvalRequired ? "true" : "false")
        << ",\"rollbackRequired\":" << (s.rollbackRequired ? "true" : "false") << "}";
    return oss.str();
}

huayan::domain::engineering::ReleaseStrategy deserializeStrategy(const std::string& json)
{
    huayan::domain::engineering::ReleaseStrategy s;
    s.strategyType = findString(json, "strategyType");
    s.batchMode = findString(json, "batchMode");
    s.failurePolicy = findString(json, "failurePolicy");
    s.approvalRequired = findBool(json, "approvalRequired");
    s.rollbackRequired = findBool(json, "rollbackRequired");
    return s;
}

// ── BatchResult serialize/deserialize ───────────────────

std::string serializeBatchResult(const huayan::domain::engineering::ReleaseBatchResult& r)
{
    std::ostringstream oss;
    oss << "{\"batchId\":" << quote(r.batchId) << ",\"status\":" << quote(r.status)
        << ",\"executionId\":" << quote(r.executionId)
        << ",\"errorCode\":" << quote(r.errorCode) << ",\"message\":" << quote(r.message) << "}";
    return oss.str();
}

huayan::domain::engineering::ReleaseBatchResult deserializeBatchResult(const std::string& json)
{
    huayan::domain::engineering::ReleaseBatchResult r;
    r.batchId = findString(json, "batchId");
    r.status = findString(json, "status");
    r.executionId = findString(json, "executionId");
    r.errorCode = findString(json, "errorCode");
    r.message = findString(json, "message");
    return r;
}

}  // anonymous namespace

// ═══════════════════════════════════════════════════════════════════

std::string ReleaseRepository::escapeJson(const std::string& value)
{
    std::string out;
    out.reserve(value.size() + 4);
    for (char c : value) {
        switch (c) {
        case '"': out += "\\\""; break;
        case '\\': out += "\\\\"; break;
        case '\n': out += "\\n"; break;
        case '\r': out += "\\r"; break;
        case '\t': out += "\\t"; break;
        default: out += c; break;
        }
    }
    return out;
}

// ═══════════════════════════════════════════════════════════════════

ReleaseRepository::ReleaseRepository(std::filesystem::path ticketRoot,
                                       std::filesystem::path batchRoot,
                                       std::filesystem::path executionRoot,
                                       std::filesystem::path archiveRoot,
                                       std::filesystem::path approvalRoot)
    : m_ticketRoot(std::move(ticketRoot))
    , m_batchRoot(std::move(batchRoot))
    , m_executionRoot(std::move(executionRoot))
    , m_archiveRoot(std::move(archiveRoot))
    , m_approvalRoot(std::move(approvalRoot))
{
    std::filesystem::create_directories(m_ticketRoot);
    std::filesystem::create_directories(m_batchRoot);
    std::filesystem::create_directories(m_executionRoot);
    std::filesystem::create_directories(m_archiveRoot);
    std::filesystem::create_directories(m_approvalRoot);
    loadFromDisk();
}

void ReleaseRepository::validateId(std::string_view id, const char* label)
{
    if (id.empty()) throw std::runtime_error(std::string("RELEASE_PARAM_ERROR: ") + label + " is empty");
    if (id.find('/') != std::string::npos) throw std::runtime_error(std::string("RELEASE_PARAM_ERROR: ") + label + " contains '/'");
    if (id.find('\\') != std::string::npos) throw std::runtime_error(std::string("RELEASE_PARAM_ERROR: ") + label + " contains '\\'");
    if (id.find("..") != std::string::npos) throw std::runtime_error(std::string("RELEASE_PARAM_ERROR: ") + label + " contains '..'");
}

// ── 文件路径 ────────────────────────────────────────────

std::filesystem::path ReleaseRepository::ticketPath(std::string_view releaseId) const
{ validateId(releaseId, "releaseId"); return m_ticketRoot / (std::string(releaseId) + ".json"); }

std::filesystem::path ReleaseRepository::approvalDir(std::string_view releaseId) const
{ return approvalPath(std::string(releaseId)); }

std::filesystem::path ReleaseRepository::approvalPath(std::string_view approvalId) const
{ validateId(approvalId, "approvalId"); return m_approvalRoot / (std::string(approvalId) + ".json"); }

std::filesystem::path ReleaseRepository::batchDir(std::string_view batchId) const
{ validateId(batchId, "batchId"); return m_batchRoot / std::string(batchId); }

std::filesystem::path ReleaseRepository::batchJsonPath(std::string_view batchId) const
{ return batchDir(batchId) / "batch.json"; }

std::filesystem::path ReleaseRepository::executionDir(std::string_view executionId) const
{ validateId(executionId, "executionId"); return m_executionRoot / std::string(executionId); }

std::filesystem::path ReleaseRepository::executionJsonPath(std::string_view executionId) const
{ return executionDir(executionId) / "execution.json"; }

std::filesystem::path ReleaseRepository::resultPath(std::string_view releaseId) const
{ validateId(releaseId, "releaseId"); return m_executionRoot / std::string(releaseId) / "result.json"; }

std::filesystem::path ReleaseRepository::archivePath(std::string_view archiveId) const
{ validateId(archiveId, "archiveId"); return m_archiveRoot / (std::string(archiveId) + ".json"); }

// ── 原子写入 ────────────────────────────────────────────

void ReleaseRepository::atomicWrite(const std::filesystem::path& path,
                                     const std::string& content) const
{
    std::filesystem::create_directories(path.parent_path());
    auto tmp = path.string() + ".tmp";
    { std::ofstream ofs(tmp, std::ios::trunc); if (!ofs.is_open()) throw std::runtime_error("RELEASE_STORAGE_ERROR: write failed"); ofs << content; }
    std::filesystem::rename(tmp, path);
}

// ── 磁盘加载 ────────────────────────────────────────────

void ReleaseRepository::loadFromDisk()
{
    m_tickets.clear(); m_approvals.clear(); m_batches.clear(); m_executions.clear(); m_results.clear(); m_archives.clear();

    if (std::filesystem::exists(m_ticketRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_ticketRoot)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto content = readFile(entry.path());
            if (!content.empty()) { auto t = deserializeTicket(content); if (!t.releaseId.empty()) m_tickets[t.releaseId] = std::move(t); }
        }
    }

    // 从独立的 approvalRoot 加载审批记录
    if (std::filesystem::exists(m_approvalRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_approvalRoot)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto ac = readFile(entry.path());
            if (!ac.empty()) { auto a = deserializeApproval(ac); if (!a.approvalId.empty()) m_approvals[a.approvalId] = std::move(a); }
        }
    }

    if (std::filesystem::exists(m_batchRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_batchRoot)) {
            if (!entry.is_directory()) continue;
            auto bp = entry.path() / "batch.json";
            if (std::filesystem::exists(bp)) {
                auto bc = readFile(bp);
                if (!bc.empty()) { auto b = deserializeBatch(bc); if (!b.batchId.empty()) m_batches[b.batchId] = std::move(b); }
            }
        }
    }

    if (std::filesystem::exists(m_executionRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_executionRoot)) {
            if (!entry.is_directory()) continue;
            auto ep = entry.path() / "execution.json";
            if (std::filesystem::exists(ep)) {
                auto ec = readFile(ep);
                if (!ec.empty()) { auto e = deserializeExecution(ec); if (!e.executionId.empty()) m_executions[e.executionId] = std::move(e); }
            }
            // 加载该目录下的结果文件
            auto rp = entry.path() / "result.json";
            if (std::filesystem::exists(rp)) {
                auto rc = readFile(rp);
                if (!rc.empty()) { auto r = deserializeResult(rc); if (!r.releaseId.empty()) m_results[r.releaseId] = std::move(r); }
            }
        }
    }

    if (std::filesystem::exists(m_archiveRoot)) {
        for (const auto& entry : std::filesystem::directory_iterator(m_archiveRoot)) {
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto ac = readFile(entry.path());
            if (!ac.empty()) { auto a = deserializeArchiveRecord(ac); if (!a.archiveId.empty()) m_archives[a.archiveId] = std::move(a); }
        }
    }
}

// ═══════════════════════════════════════════════════════════════════
//  序列化/反序列化
// ═══════════════════════════════════════════════════════════════════

std::string ReleaseRepository::serializeTicket(const domain::engineering::ReleaseTicket& t)
{
    std::ostringstream oss;
    oss << "{\"releaseId\":" << quote(t.releaseId) << ",\"releaseName\":" << quote(t.releaseName)
        << ",\"packageId\":" << quote(t.packageId) << ",\"packageVersion\":" << quote(t.packageVersion)
        << ",\"profileId\":" << quote(t.profileId)
        << ",\"targetRefs\":" << serializeStringArray(t.targetRefs)
        << ",\"releaseWindow\":" << serializeWindow(t.releaseWindow)
        << ",\"strategy\":" << serializeStrategy(t.strategy)
        << ",\"status\":" << quote(t.status) << ",\"requestedBy\":" << quote(t.requestedBy)
        << ",\"reason\":" << quote(t.reason) << ",\"idempotencyKey\":" << quote(t.idempotencyKey)
        << ",\"createdAt\":" << t.createdAt << ",\"updatedAt\":" << t.updatedAt << "}";
    return oss.str();
}

domain::engineering::ReleaseTicket ReleaseRepository::deserializeTicket(const std::string& json)
{
    domain::engineering::ReleaseTicket t;
    t.releaseId = findString(json, "releaseId");
    t.releaseName = findString(json, "releaseName");
    t.packageId = findString(json, "packageId");
    t.packageVersion = findString(json, "packageVersion");
    t.profileId = findString(json, "profileId");
    t.targetRefs = parseStringArray(findRaw(json, "targetRefs"));
    {
        auto rw = findRaw(json, "releaseWindow");
        t.releaseWindow = deserializeWindow(rw);
    }
    {
        auto rs = findRaw(json, "strategy");
        t.strategy = deserializeStrategy(rs);
    }
    t.status = findString(json, "status");
    t.requestedBy = findString(json, "requestedBy");
    t.reason = findString(json, "reason");
    t.idempotencyKey = findString(json, "idempotencyKey");
    t.createdAt = findInt(json, "createdAt");
    t.updatedAt = findInt(json, "updatedAt");
    return t;
}

std::string ReleaseRepository::serializeApproval(const domain::engineering::ReleaseApproval& a)
{
    std::ostringstream oss;
    oss << "{\"approvalId\":" << quote(a.approvalId) << ",\"releaseId\":" << quote(a.releaseId)
        << ",\"decision\":" << quote(a.decision) << ",\"approver\":" << quote(a.approver)
        << ",\"approvalComment\":" << quote(a.approvalComment) << ",\"createdAt\":" << a.createdAt << "}";
    return oss.str();
}

domain::engineering::ReleaseApproval ReleaseRepository::deserializeApproval(const std::string& json)
{
    domain::engineering::ReleaseApproval a;
    a.approvalId = findString(json, "approvalId");
    a.releaseId = findString(json, "releaseId");
    a.decision = findString(json, "decision");
    a.approver = findString(json, "approver");
    a.approvalComment = findString(json, "approvalComment");
    a.createdAt = findInt(json, "createdAt");
    return a;
}

std::string ReleaseRepository::serializeBatch(const domain::engineering::ReleaseBatch& b)
{
    std::ostringstream oss;
    oss << "{\"batchId\":" << quote(b.batchId) << ",\"releaseId\":" << quote(b.releaseId)
        << ",\"batchName\":" << quote(b.batchName) << ",\"deploymentPlanId\":" << quote(b.deploymentPlanId)
        << ",\"targetRefs\":" << serializeStringArray(b.targetRefs)
        << ",\"status\":" << quote(b.status) << ",\"operator_\":" << quote(b.m_operator)
        << ",\"createdAt\":" << b.createdAt << ",\"updatedAt\":" << b.updatedAt << "}";
    return oss.str();
}

domain::engineering::ReleaseBatch ReleaseRepository::deserializeBatch(const std::string& json)
{
    domain::engineering::ReleaseBatch b;
    b.batchId = findString(json, "batchId");
    b.releaseId = findString(json, "releaseId");
    b.batchName = findString(json, "batchName");
    b.deploymentPlanId = findString(json, "deploymentPlanId");
    b.targetRefs = parseStringArray(findRaw(json, "targetRefs"));
    b.status = findString(json, "status");
    b.m_operator = findString(json, "operator_");
    b.createdAt = findInt(json, "createdAt");
    b.updatedAt = findInt(json, "updatedAt");
    return b;
}

std::string ReleaseRepository::serializeExecution(const domain::engineering::ReleaseExecution& e)
{
    std::ostringstream oss;
    oss << "{\"executionId\":" << quote(e.executionId) << ",\"releaseId\":" << quote(e.releaseId)
        << ",\"batchId\":" << quote(e.batchId) << ",\"deploymentId\":" << quote(e.deploymentId)
        << ",\"status\":" << quote(e.status) << ",\"errorCode\":" << quote(e.errorCode)
        << ",\"message\":" << quote(e.message) << ",\"startedAt\":" << e.startedAt
        << ",\"finishedAt\":" << e.finishedAt << "}";
    return oss.str();
}

domain::engineering::ReleaseExecution ReleaseRepository::deserializeExecution(const std::string& json)
{
    domain::engineering::ReleaseExecution e;
    e.executionId = findString(json, "executionId");
    e.releaseId = findString(json, "releaseId");
    e.batchId = findString(json, "batchId");
    e.deploymentId = findString(json, "deploymentId");
    e.status = findString(json, "status");
    e.errorCode = findString(json, "errorCode");
    e.message = findString(json, "message");
    e.startedAt = findInt(json, "startedAt");
    e.finishedAt = findInt(json, "finishedAt");
    return e;
}

std::string ReleaseRepository::serializeResult(const domain::engineering::ReleaseResult& r)
{
    std::ostringstream oss;
    oss << "{\"releaseId\":" << quote(r.releaseId) << ",\"status\":" << quote(r.status)
        << ",\"summary\":" << quote(r.summary) << ",\"finishedAt\":" << r.finishedAt
        << ",\"batchResults\":[";
    for (size_t i = 0; i < r.batchResults.size(); ++i) {
        if (i) oss << ',';
        oss << serializeBatchResult(r.batchResults[i]);
    }
    oss << "]}";
    return oss.str();
}

domain::engineering::ReleaseResult ReleaseRepository::deserializeResult(const std::string& json)
{
    domain::engineering::ReleaseResult r;
    r.releaseId = findString(json, "releaseId");
    r.status = findString(json, "status");
    r.summary = findString(json, "summary");
    r.finishedAt = findInt(json, "finishedAt");
    {
        auto raw = findRaw(json, "batchResults");
        if (!raw.empty()) {
            auto items = parseObjectArray(raw);
            for (const auto& item : items) {
                r.batchResults.push_back(deserializeBatchResult(item));
            }
        }
    }
    return r;
}

std::string ReleaseRepository::serializeArchiveRecord(const domain::engineering::ReleaseArchiveRecord& r)
{
    std::ostringstream oss;
    oss << "{\"archiveId\":" << quote(r.archiveId) << ",\"releaseId\":" << quote(r.releaseId)
        << ",\"archivedBy\":" << quote(r.archivedBy) << ",\"archivedAt\":" << r.archivedAt
        << ",\"success\":" << (r.success ? "true" : "false") << "}";
    return oss.str();
}

domain::engineering::ReleaseArchiveRecord ReleaseRepository::deserializeArchiveRecord(const std::string& json)
{
    domain::engineering::ReleaseArchiveRecord r;
    r.archiveId = findString(json, "archiveId");
    r.releaseId = findString(json, "releaseId");
    r.archivedBy = findString(json, "archivedBy");
    r.archivedAt = findInt(json, "archivedAt");
    r.success = findBool(json, "success");
    return r;
}

// ═══════════════════════════════════════════════════════════════════
//  IReleaseRepository 实现
// ═══════════════════════════════════════════════════════════════════

void ReleaseRepository::saveReleaseTicket(const domain::engineering::ReleaseTicket& ticket)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (ticket.releaseId.empty()) throw std::runtime_error("RELEASE_PARAM_ERROR: releaseId empty");
    m_tickets[ticket.releaseId] = ticket;
    atomicWrite(ticketPath(ticket.releaseId), serializeTicket(ticket));
}

std::optional<domain::engineering::ReleaseTicket> ReleaseRepository::getReleaseTicket(
    std::string_view releaseId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(releaseId, "releaseId");
    auto it = m_tickets.find(std::string(releaseId));
    if (it == m_tickets.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::ReleaseTicket> ReleaseRepository::listReleaseTickets() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::ReleaseTicket> result;
    for (const auto& [_, t] : m_tickets) result.push_back(t);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return result;
}

std::optional<domain::engineering::ReleaseTicket> ReleaseRepository::findTicketByIdempotencyKey(
    std::string_view idempotencyKey) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [_, t] : m_tickets) {
        if (t.idempotencyKey == idempotencyKey) return t;
    }
    return std::nullopt;
}

void ReleaseRepository::saveReleaseApproval(const domain::engineering::ReleaseApproval& approval)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (approval.approvalId.empty()) throw std::runtime_error("RELEASE_PARAM_ERROR: approvalId empty");
    m_approvals[approval.approvalId] = approval;
    atomicWrite(approvalPath(approval.approvalId), serializeApproval(approval));
}

std::optional<domain::engineering::ReleaseApproval> ReleaseRepository::getReleaseApproval(
    std::string_view approvalId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(approvalId, "approvalId");
    auto it = m_approvals.find(std::string(approvalId));
    if (it == m_approvals.end()) return std::nullopt;
    return it->second;
}

std::optional<domain::engineering::ReleaseApproval> ReleaseRepository::findApprovalByReleaseId(
    std::string_view releaseId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [_, a] : m_approvals) {
        if (a.releaseId == releaseId) return a;
    }
    return std::nullopt;
}

void ReleaseRepository::saveReleaseBatch(const domain::engineering::ReleaseBatch& batch)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (batch.batchId.empty()) throw std::runtime_error("RELEASE_PARAM_ERROR: batchId empty");
    m_batches[batch.batchId] = batch;
    atomicWrite(batchJsonPath(batch.batchId), serializeBatch(batch));
}

std::optional<domain::engineering::ReleaseBatch> ReleaseRepository::getReleaseBatch(
    std::string_view batchId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(batchId, "batchId");
    auto it = m_batches.find(std::string(batchId));
    if (it == m_batches.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::ReleaseBatch> ReleaseRepository::listBatchesByRelease(
    std::string_view releaseId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(releaseId, "releaseId");
    std::vector<domain::engineering::ReleaseBatch> result;
    for (const auto& [_, b] : m_batches) {
        if (b.releaseId == releaseId) result.push_back(b);
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return result;
}

void ReleaseRepository::saveReleaseExecution(const domain::engineering::ReleaseExecution& execution)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (execution.executionId.empty()) throw std::runtime_error("RELEASE_PARAM_ERROR: executionId empty");
    m_executions[execution.executionId] = execution;
    atomicWrite(executionJsonPath(execution.executionId), serializeExecution(execution));
}

std::optional<domain::engineering::ReleaseExecution> ReleaseRepository::getReleaseExecution(
    std::string_view executionId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(executionId, "executionId");
    auto it = m_executions.find(std::string(executionId));
    if (it == m_executions.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::ReleaseExecution> ReleaseRepository::listExecutionsByBatch(
    std::string_view batchId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(batchId, "batchId");
    std::vector<domain::engineering::ReleaseExecution> result;
    for (const auto& [_, e] : m_executions) {
        if (e.batchId == batchId) result.push_back(e);
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.startedAt > b.startedAt; });
    return result;
}

void ReleaseRepository::saveReleaseResult(const domain::engineering::ReleaseResult& result)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (result.releaseId.empty()) throw std::runtime_error("RELEASE_PARAM_ERROR: releaseId empty");
    m_results[result.releaseId] = result;
    atomicWrite(resultPath(result.releaseId), serializeResult(result));
}

std::optional<domain::engineering::ReleaseResult> ReleaseRepository::getReleaseResult(
    std::string_view releaseId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(releaseId, "releaseId");
    auto it = m_results.find(std::string(releaseId));
    if (it == m_results.end()) return std::nullopt;
    return it->second;
}

void ReleaseRepository::saveReleaseArchiveRecord(const domain::engineering::ReleaseArchiveRecord& record)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (record.archiveId.empty()) throw std::runtime_error("RELEASE_PARAM_ERROR: archiveId empty");
    m_archives[record.archiveId] = record;
    atomicWrite(archivePath(record.archiveId), serializeArchiveRecord(record));
}

std::optional<domain::engineering::ReleaseArchiveRecord> ReleaseRepository::getReleaseArchiveRecord(
    std::string_view archiveId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(archiveId, "archiveId");
    auto it = m_archives.find(std::string(archiveId));
    if (it == m_archives.end()) return std::nullopt;
    return it->second;
}

std::optional<domain::engineering::ReleaseArchiveRecord> ReleaseRepository::findArchiveByReleaseId(
    std::string_view releaseId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [_, a] : m_archives) {
        if (a.releaseId == releaseId) return a;
    }
    return std::nullopt;
}

}  // namespace huayan::infrastructure::engineering
