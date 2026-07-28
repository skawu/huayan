#include <huayan/infrastructure/engineering/DeploymentRepository.h>

#include <algorithm>
#include <chrono>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <thread>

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
    return "\"" + DeploymentRepository::escapeJson(value) + "\"";
}

void skipWs(const std::string& s, size_t& pos)
{
    while (pos < s.size() && (s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r'))
        ++pos;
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
        } else {
            out += c;
        }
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
    if (c == '"') {
        ++pos;
        while (pos < s.size()) { char c2 = s[pos++]; if (c2 == '"') break; if (c2 == '\\' && pos < s.size()) ++pos; }
    } else if (c == '{' || c == '[') {
        int depth = 1; char close = (c == '{') ? '}' : ']'; ++pos;
        while (pos < s.size() && depth > 0) {
            char c2 = s[pos++];
            if (c2 == close) --depth;
            else if (c2 == c) ++depth;
            else if (c2 == '"') { while (pos < s.size()) { char c3 = s[pos++]; if (c3 == '"') break; if (c3 == '\\' && pos < s.size()) ++pos; } }
        }
    } else {
        while (pos < s.size() && s[pos] != ',' && s[pos] != '}' && s[pos] != ']'
               && !(s[pos] == ' ' || s[pos] == '\t' || s[pos] == '\n' || s[pos] == '\r')) ++pos;
    }
}

std::string findString(const std::string& json, const std::string& key)
{
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {}; ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) { if (pos < json.size() && json[pos] == '"') return parseString(json, pos); return {}; }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return {};
}

std::int64_t findInt(const std::string& json, const std::string& key)
{
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return 0; ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) return parseInt(json, pos);
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return 0;
}

std::string findRaw(const std::string& json, const std::string& key)
{
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '{') return {}; ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == '}') break;
        auto k = parseString(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ':') ++pos;
        skipWs(json, pos);
        if (k == key) { size_t start = pos; skipValue(json, pos); return json.substr(start, pos - start); }
        skipValue(json, pos);
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return {};
}

std::vector<std::string> parseObjectArray(const std::string& json)
{
    std::vector<std::string> items;
    size_t pos = 0; skipWs(json, pos);
    if (pos >= json.size() || json[pos] != '[') return items; ++pos;
    while (pos < json.size()) {
        skipWs(json, pos);
        if (pos >= json.size() || json[pos] == ']') break;
        if (json[pos] == '{') {
            size_t start = pos; int depth = 1; ++pos;
            while (pos < json.size() && depth > 0) {
                char c = json[pos++];
                if (c == '{') ++depth; else if (c == '}') --depth;
                else if (c == '"') { while (pos < json.size()) { char c2 = json[pos++]; if (c2 == '"') break; if (c2 == '\\' && pos < json.size()) ++pos; } }
            }
            items.push_back(json.substr(start, pos - start));
        } else { ++pos; }
        skipWs(json, pos);
        if (pos < json.size() && json[pos] == ',') ++pos;
    }
    return items;
}

// ── 序列化: DeploymentNode ─────────────────────────────

std::string serializeNode(const huayan::domain::engineering::DeploymentNode& n)
{
    std::ostringstream oss;
    oss << "{\"nodeId\":" << quote(n.nodeId) << ",\"nodeName\":" << quote(n.nodeName)
        << ",\"nodeType\":" << quote(n.nodeType) << ",\"runtimeVersion\":" << quote(n.runtimeVersion)
        << ",\"platform\":" << quote(n.platform) << ",\"status\":" << quote(n.status) << "}";
    return oss.str();
}

huayan::domain::engineering::DeploymentNode deserializeNode(const std::string& json)
{
    huayan::domain::engineering::DeploymentNode n;
    n.nodeId = findString(json, "nodeId");
    n.nodeName = findString(json, "nodeName");
    n.nodeType = findString(json, "nodeType");
    n.runtimeVersion = findString(json, "runtimeVersion");
    n.platform = findString(json, "platform");
    n.status = findString(json, "status");
    return n;
}

std::string serializeNodes(const std::vector<huayan::domain::engineering::DeploymentNode>& nodes)
{
    std::ostringstream oss; oss << '[';
    for (size_t i = 0; i < nodes.size(); ++i) { if (i) oss << ','; oss << serializeNode(nodes[i]); }
    oss << ']'; return oss.str();
}

std::vector<huayan::domain::engineering::DeploymentNode> deserializeNodes(const std::string& json)
{
    std::vector<huayan::domain::engineering::DeploymentNode> nodes;
    for (const auto& obj : parseObjectArray(json)) nodes.push_back(deserializeNode(obj));
    return nodes;
}

// ── 序列化: DeploymentTargetRef ────────────────────────

std::string serializeTargetRef(const huayan::domain::engineering::DeploymentTargetRef& r)
{
    std::ostringstream oss;
    oss << "{\"targetId\":" << quote(r.targetId) << ",\"nodeId\":" << quote(r.nodeId)
        << ",\"instanceId\":" << quote(r.instanceId) << ",\"serviceName\":" << quote(r.serviceName)
        << ",\"role\":" << quote(r.role) << "}";
    return oss.str();
}

huayan::domain::engineering::DeploymentTargetRef deserializeTargetRef(const std::string& json)
{
    huayan::domain::engineering::DeploymentTargetRef r;
    r.targetId = findString(json, "targetId");
    r.nodeId = findString(json, "nodeId");
    r.instanceId = findString(json, "instanceId");
    r.serviceName = findString(json, "serviceName");
    r.role = findString(json, "role");
    return r;
}

std::string serializeTargetRefs(const std::vector<huayan::domain::engineering::DeploymentTargetRef>& refs)
{
    std::ostringstream oss; oss << '[';
    for (size_t i = 0; i < refs.size(); ++i) { if (i) oss << ','; oss << serializeTargetRef(refs[i]); }
    oss << ']'; return oss.str();
}

std::vector<huayan::domain::engineering::DeploymentTargetRef> deserializeTargetRefs(const std::string& json)
{
    std::vector<huayan::domain::engineering::DeploymentTargetRef> refs;
    for (const auto& obj : parseObjectArray(json)) refs.push_back(deserializeTargetRef(obj));
    return refs;
}

// ── 序列化: DeploymentStep ─────────────────────────────

std::string serializeStep(const huayan::domain::engineering::DeploymentStep& s)
{
    std::ostringstream oss;
    oss << "{\"stepId\":" << quote(s.stepId) << ",\"stepType\":" << quote(s.stepType)
        << ",\"nodeId\":" << quote(s.nodeId) << ",\"instanceId\":" << quote(s.instanceId)
        << ",\"packageId\":" << quote(s.packageId) << ",\"targetPath\":" << quote(s.targetPath)
        << ",\"timeoutSec\":" << s.timeoutSec << "}";
    return oss.str();
}

huayan::domain::engineering::DeploymentStep deserializeStep(const std::string& json)
{
    huayan::domain::engineering::DeploymentStep s;
    s.stepId = findString(json, "stepId");
    s.stepType = findString(json, "stepType");
    s.nodeId = findString(json, "nodeId");
    s.instanceId = findString(json, "instanceId");
    s.packageId = findString(json, "packageId");
    s.targetPath = findString(json, "targetPath");
    s.timeoutSec = findInt(json, "timeoutSec");
    return s;
}

std::string serializeSteps(const std::vector<huayan::domain::engineering::DeploymentStep>& steps)
{
    std::ostringstream oss; oss << '[';
    for (size_t i = 0; i < steps.size(); ++i) { if (i) oss << ','; oss << serializeStep(steps[i]); }
    oss << ']'; return oss.str();
}

std::vector<huayan::domain::engineering::DeploymentStep> deserializeSteps(const std::string& json)
{
    std::vector<huayan::domain::engineering::DeploymentStep> steps;
    for (const auto& obj : parseObjectArray(json)) steps.push_back(deserializeStep(obj));
    return steps;
}

// ── 序列化: DeploymentStepRecord ───────────────────────

std::string serializeStepRecord(const huayan::domain::engineering::DeploymentStepRecord& r)
{
    std::ostringstream oss;
    oss << "{\"stepId\":" << quote(r.stepId) << ",\"stepType\":" << quote(r.stepType)
        << ",\"nodeId\":" << quote(r.nodeId) << ",\"instanceId\":" << quote(r.instanceId)
        << ",\"status\":" << quote(r.status) << ",\"errorCode\":" << quote(r.errorCode)
        << ",\"message\":" << quote(r.message) << ",\"startedAt\":" << r.startedAt
        << ",\"finishedAt\":" << r.finishedAt << "}";
    return oss.str();
}

huayan::domain::engineering::DeploymentStepRecord deserializeStepRecord(const std::string& json)
{
    huayan::domain::engineering::DeploymentStepRecord r;
    r.stepId = findString(json, "stepId");
    r.stepType = findString(json, "stepType");
    r.nodeId = findString(json, "nodeId");
    r.instanceId = findString(json, "instanceId");
    r.status = findString(json, "status");
    r.errorCode = findString(json, "errorCode");
    r.message = findString(json, "message");
    r.startedAt = findInt(json, "startedAt");
    r.finishedAt = findInt(json, "finishedAt");
    return r;
}

}  // anonymous namespace

// ═══════════════════════════════════════════════════════════════════

std::string DeploymentRepository::escapeJson(const std::string& value)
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

void DeploymentRepository::validateId(std::string_view id, const char* label)
{
    if (id.empty())
        throw std::runtime_error(std::string("DEPLOYMENT_PARAM_ERROR: ") + label + " is empty");
    if (id.find('/') != std::string::npos)
        throw std::runtime_error(std::string("DEPLOYMENT_PARAM_ERROR: ") + label + " contains '/'");
    if (id.find('\\') != std::string::npos)
        throw std::runtime_error(std::string("DEPLOYMENT_PARAM_ERROR: ") + label + " contains '\\'");
    if (id.find("..") != std::string::npos)
        throw std::runtime_error(std::string("DEPLOYMENT_PARAM_ERROR: ") + label + " contains '..'");
}

DeploymentRepository::DeploymentRepository(std::filesystem::path profileRoot,
                                             std::filesystem::path planRoot,
                                             std::filesystem::path recordRoot,
                                             std::filesystem::path instanceRoot)
    : m_profileRoot(std::move(profileRoot))
    , m_planRoot(std::move(planRoot))
    , m_recordRoot(std::move(recordRoot))
    , m_instanceRoot(std::move(instanceRoot))
{
    std::filesystem::create_directories(m_profileRoot);
    std::filesystem::create_directories(m_planRoot);
    std::filesystem::create_directories(m_recordRoot);
    std::filesystem::create_directories(m_instanceRoot);
    loadFromDisk();
}

// ── 文件路径工具（带 ID 校验）─────────────────────────────

std::filesystem::path DeploymentRepository::profilePath(std::string_view profileId) const
{ validateId(profileId, "profileId"); return m_profileRoot / (std::string(profileId) + ".json"); }

std::filesystem::path DeploymentRepository::planDir(std::string_view planId) const
{ validateId(planId, "planId"); return m_planRoot / std::string(planId); }

std::filesystem::path DeploymentRepository::planJsonPath(std::string_view planId) const
{ return planDir(planId) / "plan.json"; }

std::filesystem::path DeploymentRepository::rollbackPlanPath(std::string_view planId) const
{ return planDir(planId) / "rollback-plan.json"; }

std::filesystem::path DeploymentRepository::validationPath(std::string_view planId) const
{ return planDir(planId) / "validation.json"; }

std::filesystem::path DeploymentRepository::recordDir(std::string_view deploymentId) const
{ validateId(deploymentId, "deploymentId"); return m_recordRoot / std::string(deploymentId); }

std::filesystem::path DeploymentRepository::recordJsonPath(std::string_view deploymentId) const
{ return recordDir(deploymentId) / "deployment-record.json"; }

std::filesystem::path DeploymentRepository::stepRecordsPath(std::string_view deploymentId) const
{ return recordDir(deploymentId) / "step-records.json"; }

std::filesystem::path DeploymentRepository::instancePath(std::string_view instanceId) const
{ validateId(instanceId, "instanceId"); return m_instanceRoot / (std::string(instanceId) + ".json"); }

std::filesystem::path DeploymentRepository::rollbackDir(std::string_view rollbackId) const
{ validateId(rollbackId, "rollbackId"); return m_recordRoot / "rollbacks" / std::string(rollbackId); }

std::filesystem::path DeploymentRepository::rollbackJsonPath(std::string_view rollbackId) const
{ return rollbackDir(rollbackId) / "rollback-record.json"; }

std::filesystem::path DeploymentRepository::rollbackStepRecordsPath(std::string_view rollbackId) const
{ return rollbackDir(rollbackId) / "step-records.json"; }

// ── 原子写入 ────────────────────────────────────────────

void DeploymentRepository::atomicWrite(const std::filesystem::path& path,
                                        const std::string& content) const
{
    std::filesystem::create_directories(path.parent_path(), std::error_code{});
    auto tmp = path.string() + ".tmp";

    // 写临时文件，带打开重试（应对杀软/索引器对新建文件的瞬时锁定）。
    bool tmpWritten = false;
    for (int attempt = 0; attempt < 8 && !tmpWritten; ++attempt) {
        {
            std::ofstream ofs(tmp, std::ios::trunc);
            if (ofs.is_open()) { ofs << content; tmpWritten = static_cast<bool>(ofs); }
        }
        if (!tmpWritten) std::this_thread::sleep_for(std::chrono::milliseconds(15 * (attempt + 1)));
    }
    if (!tmpWritten) throw std::runtime_error("DEPLOYMENT_STORAGE_ERROR: cannot write temp file");

    // 原子替换：目标文件被杀软/索引器瞬时锁定时 rename 可能失败。
    // 策略：① rename；② 失败则先删除目标再 rename；③ 仍失败则直接覆盖写目标文件。
    // 每步都带退避重试，吸收 Windows 下常见的毫秒级文件锁。
    std::error_code ec;
    for (int attempt = 0; attempt < 8; ++attempt) {
        std::filesystem::rename(tmp, path, ec);
        if (!ec) return;
        if (attempt == 3) std::filesystem::remove(path, std::error_code{});  // 中期尝试清锁
        std::this_thread::sleep_for(std::chrono::milliseconds(15 * (attempt + 1)));
    }

    for (int attempt = 0; attempt < 8; ++attempt) {
        {
            std::ofstream ofs(path, std::ios::trunc);
            if (ofs.is_open()) { ofs << content; if (static_cast<bool>(ofs)) return; }
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(15 * (attempt + 1)));
    }
    throw std::runtime_error("DEPLOYMENT_STORAGE_ERROR: atomic write failed: " + ec.message());
}

// ── 磁盘加载 ────────────────────────────────────────────

void DeploymentRepository::loadFromDisk()
{
    m_profiles.clear(); m_plans.clear(); m_rollbackPlans.clear();
    m_validations.clear(); m_records.clear(); m_rollbackRecords.clear(); m_instances.clear();

    if (std::filesystem::exists(m_profileRoot)) {
        std::error_code ec;
        for (auto it = std::filesystem::directory_iterator(m_profileRoot, ec);
             it != std::filesystem::directory_iterator(); it.increment(ec)) {
            if (ec) break;  // 目录不可访问（权限/锁定）时跳过，避免构造期崩溃
            const auto& entry = *it;
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto content = readFile(entry.path());
            if (content.empty()) continue;
            auto p = deserializeProfile(content);
            if (!p.profileId.empty()) m_profiles[p.profileId] = std::move(p);
        }
    }

    if (std::filesystem::exists(m_planRoot)) {
        std::error_code ec;
        for (auto it = std::filesystem::directory_iterator(m_planRoot, ec);
             it != std::filesystem::directory_iterator(); it.increment(ec)) {
            if (ec) break;
            const auto& entry = *it;
            if (!entry.is_directory()) continue;
            const auto planPath = entry.path() / "plan.json";
            if (!std::filesystem::exists(planPath)) continue;
            auto content = readFile(planPath);
            if (content.empty()) continue;
            auto plan = deserializePlan(content);
            if (!plan.planId.empty()) {
                m_plans[plan.planId] = std::move(plan);
                // Load rollback plan
                auto rbp = entry.path() / "rollback-plan.json";
                if (std::filesystem::exists(rbp)) {
                    auto rc = readFile(rbp);
                    if (!rc.empty()) { auto rp = deserializeRollbackPlan(rc); if (!rp.rollbackPlanId.empty()) m_rollbackPlans[rp.rollbackPlanId] = std::move(rp); }
                }
                // Load validation
                auto vp = entry.path() / "validation.json";
                if (std::filesystem::exists(vp)) {
                    auto vc = readFile(vp);
                    if (!vc.empty()) { auto vr = deserializeValidation(vc); m_validations[vr.planId] = std::move(vr); }
                }
            }
        }
    }

    if (std::filesystem::exists(m_recordRoot)) {
        std::error_code ec;
        for (auto it = std::filesystem::directory_iterator(m_recordRoot, ec);
             it != std::filesystem::directory_iterator(); it.increment(ec)) {
            if (ec) break;
            const auto& entry = *it;
            if (!entry.is_directory()) continue;
            const auto rp = entry.path() / "deployment-record.json";
            if (!std::filesystem::exists(rp)) continue;
            auto rc = readFile(rp);
            if (!rc.empty()) {
                auto rec = deserializeRecord(rc);
                if (!rec.deploymentId.empty()) {
                    // Load step records
                    auto srp = entry.path() / "step-records.json";
                    if (std::filesystem::exists(srp)) {
                        auto src = readFile(srp);
                        if (!src.empty()) rec.stepRecords = deserializeStepRecords(src);
                    }
                    m_records[rec.deploymentId] = std::move(rec);
                }
            }
        }
        // rollbacks subdirectory
        auto rbRoot = m_recordRoot / "rollbacks";
        if (std::filesystem::exists(rbRoot)) {
            std::error_code ec2;
            for (auto it = std::filesystem::directory_iterator(rbRoot, ec2);
                 it != std::filesystem::directory_iterator(); it.increment(ec2)) {
                if (ec2) break;
                const auto& entry = *it;
                if (!entry.is_directory()) continue;
                const auto rrp = entry.path() / "rollback-record.json";
                if (!std::filesystem::exists(rrp)) continue;
                auto rc = readFile(rrp);
                if (!rc.empty()) {
                    auto rec = deserializeRollbackRecord(rc);
                    if (!rec.rollbackId.empty()) m_rollbackRecords[rec.rollbackId] = std::move(rec);
                }
            }
        }
    }

    if (std::filesystem::exists(m_instanceRoot)) {
        std::error_code ec;
        for (auto it = std::filesystem::directory_iterator(m_instanceRoot, ec);
             it != std::filesystem::directory_iterator(); it.increment(ec)) {
            if (ec) break;
            const auto& entry = *it;
            if (!entry.is_regular_file() || entry.path().extension() != ".json") continue;
            auto content = readFile(entry.path());
            if (content.empty()) continue;
            auto inst = deserializeInstance(content);
            if (!inst.instanceId.empty()) m_instances[inst.instanceId] = std::move(inst);
        }
    }
}

// ═══════════════════════════════════════════════════════════════════
//  序列化/反序列化
// ═══════════════════════════════════════════════════════════════════

std::string DeploymentRepository::serializeProfile(const domain::engineering::DeploymentProfile& p)
{
    std::ostringstream oss;
    oss << "{\"profileId\":" << quote(p.profileId) << ",\"profileName\":" << quote(p.profileName)
        << ",\"nodes\":" << serializeNodes(p.nodes)
        << ",\"serviceInstances\":" << serializeTargetRefs(p.serviceInstances)
        << ",\"directories\":{\"runtimeRoot\":" << quote(p.directories.runtimeRoot)
        << ",\"packageRoot\":" << quote(p.directories.packageRoot)
        << ",\"logRoot\":" << quote(p.directories.logRoot)
        << ",\"tempRoot\":" << quote(p.directories.tempRoot) << "}"
        << ",\"ports\":{\"servicePortRange\":" << quote(p.ports.servicePortRange)
        << ",\"adminPortRange\":" << quote(p.ports.adminPortRange) << "}"
        << ",\"resourceLimits\":{\"maxCpu\":" << quote(p.resourceLimits.maxCpu)
        << ",\"maxMemoryMb\":" << quote(p.resourceLimits.maxMemoryMb)
        << ",\"maxDiskMb\":" << quote(p.resourceLimits.maxDiskMb)
        << ",\"maxProcesses\":" << quote(p.resourceLimits.maxProcesses) << "}"
        << ",\"createdBy\":" << quote(p.createdBy)
        << ",\"createdAt\":" << p.createdAt << ",\"updatedAt\":" << p.updatedAt << "}";
    return oss.str();
}

domain::engineering::DeploymentProfile DeploymentRepository::deserializeProfile(const std::string& json)
{
    domain::engineering::DeploymentProfile p;
    p.profileId = findString(json, "profileId");
    p.profileName = findString(json, "profileName");
    p.nodes = deserializeNodes(findRaw(json, "nodes"));
    p.serviceInstances = deserializeTargetRefs(findRaw(json, "serviceInstances"));
    {
        auto dir = findRaw(json, "directories");
        p.directories.runtimeRoot = findString(dir, "runtimeRoot");
        p.directories.packageRoot = findString(dir, "packageRoot");
        p.directories.logRoot = findString(dir, "logRoot");
        p.directories.tempRoot = findString(dir, "tempRoot");
    }
    {
        auto prt = findRaw(json, "ports");
        p.ports.servicePortRange = findString(prt, "servicePortRange");
        p.ports.adminPortRange = findString(prt, "adminPortRange");
    }
    {
        auto rl = findRaw(json, "resourceLimits");
        p.resourceLimits.maxCpu = findString(rl, "maxCpu");
        p.resourceLimits.maxMemoryMb = findString(rl, "maxMemoryMb");
        p.resourceLimits.maxDiskMb = findString(rl, "maxDiskMb");
        p.resourceLimits.maxProcesses = findString(rl, "maxProcesses");
    }
    p.createdBy = findString(json, "createdBy");
    p.createdAt = findInt(json, "createdAt");
    p.updatedAt = findInt(json, "updatedAt");
    return p;
}

std::string DeploymentRepository::serializePlan(const domain::engineering::DeploymentPlan& p)
{
    std::ostringstream oss;
    oss << "{\"planId\":" << quote(p.planId) << ",\"packageId\":" << quote(p.packageId)
        << ",\"packageVersion\":" << quote(p.packageVersion) << ",\"profileId\":" << quote(p.profileId)
        << ",\"targetRefs\":" << serializeTargetRefs(p.targetRefs)
        << ",\"steps\":" << serializeSteps(p.steps)
        << ",\"rollbackPlanId\":" << quote(p.rollbackPlanId)
        << ",\"planHash\":" << quote(p.planHash) << ",\"idempotencyKey\":" << quote(p.idempotencyKey)
        << ",\"status\":" << quote(p.status) << ",\"createdBy\":" << quote(p.createdBy)
        << ",\"createdAt\":" << p.createdAt << "}";
    return oss.str();
}

domain::engineering::DeploymentPlan DeploymentRepository::deserializePlan(const std::string& json)
{
    domain::engineering::DeploymentPlan p;
    p.planId = findString(json, "planId");
    p.packageId = findString(json, "packageId");
    p.packageVersion = findString(json, "packageVersion");
    p.profileId = findString(json, "profileId");
    p.targetRefs = deserializeTargetRefs(findRaw(json, "targetRefs"));
    p.steps = deserializeSteps(findRaw(json, "steps"));
    p.rollbackPlanId = findString(json, "rollbackPlanId");
    p.planHash = findString(json, "planHash");
    p.idempotencyKey = findString(json, "idempotencyKey");
    p.status = findString(json, "status");
    p.createdBy = findString(json, "createdBy");
    p.createdAt = findInt(json, "createdAt");
    return p;
}

std::string DeploymentRepository::serializeRollbackPlan(const domain::engineering::RollbackPlan& p)
{
    std::ostringstream oss;
    oss << "{\"rollbackPlanId\":" << quote(p.rollbackPlanId) << ",\"planId\":" << quote(p.planId)
        << ",\"deploymentId\":" << quote(p.deploymentId)
        << ",\"steps\":" << serializeSteps(p.steps)
        << ",\"createdAt\":" << p.createdAt << "}";
    return oss.str();
}

domain::engineering::RollbackPlan DeploymentRepository::deserializeRollbackPlan(const std::string& json)
{
    domain::engineering::RollbackPlan p;
    p.rollbackPlanId = findString(json, "rollbackPlanId");
    p.planId = findString(json, "planId");
    p.deploymentId = findString(json, "deploymentId");
    p.steps = deserializeSteps(findRaw(json, "steps"));
    p.createdAt = findInt(json, "createdAt");
    return p;
}

std::string DeploymentRepository::serializeValidation(const domain::engineering::DeploymentValidationResult& r)
{
    std::ostringstream oss;
    oss << "{\"planId\":" << quote(r.planId) << ",\"passed\":" << (r.passed ? "true" : "false")
        << ",\"summary\":" << quote(r.summary) << "}";
    return oss.str();
}

domain::engineering::DeploymentValidationResult DeploymentRepository::deserializeValidation(const std::string& json)
{
    domain::engineering::DeploymentValidationResult r;
    r.planId = findString(json, "planId");
    {
        auto raw = findRaw(json, "passed");
        r.passed = (raw == "true");
    }
    r.summary = findString(json, "summary");
    return r;
}

std::string DeploymentRepository::serializeStepRecords(const std::vector<domain::engineering::DeploymentStepRecord>& steps)
{
    std::ostringstream oss; oss << '[';
    for (size_t i = 0; i < steps.size(); ++i) { if (i) oss << ','; oss << serializeStepRecord(steps[i]); }
    oss << ']'; return oss.str();
}

std::vector<domain::engineering::DeploymentStepRecord> DeploymentRepository::deserializeStepRecords(const std::string& json)
{
    std::vector<domain::engineering::DeploymentStepRecord> steps;
    for (const auto& obj : parseObjectArray(json)) steps.push_back(deserializeStepRecord(obj));
    return steps;
}

std::string DeploymentRepository::serializeRecord(const domain::engineering::DeploymentRecord& r)
{
    std::ostringstream oss;
    oss << "{\"deploymentId\":" << quote(r.deploymentId) << ",\"planId\":" << quote(r.planId)
        << ",\"packageId\":" << quote(r.packageId) << ",\"profileId\":" << quote(r.profileId)
        << ",\"status\":" << quote(r.status) << ",\"operator_\":" << quote(r.operator_)
        << ",\"errorCode\":" << quote(r.errorCode) << ",\"message\":" << quote(r.message)
        << ",\"startedAt\":" << r.startedAt << ",\"finishedAt\":" << r.finishedAt << "}";
    return oss.str();
}

domain::engineering::DeploymentRecord DeploymentRepository::deserializeRecord(const std::string& json)
{
    domain::engineering::DeploymentRecord r;
    r.deploymentId = findString(json, "deploymentId");
    r.planId = findString(json, "planId");
    r.packageId = findString(json, "packageId");
    r.profileId = findString(json, "profileId");
    r.status = findString(json, "status");
    r.operator_ = findString(json, "operator_");
    r.errorCode = findString(json, "errorCode");
    r.message = findString(json, "message");
    r.startedAt = findInt(json, "startedAt");
    r.finishedAt = findInt(json, "finishedAt");
    return r;
}

std::string DeploymentRepository::serializeRollbackRecord(const domain::engineering::RollbackRecord& r)
{
    std::ostringstream oss;
    oss << "{\"rollbackId\":" << quote(r.rollbackId) << ",\"deploymentId\":" << quote(r.deploymentId)
        << ",\"rollbackPlanId\":" << quote(r.rollbackPlanId) << ",\"status\":" << quote(r.status)
        << ",\"operator_\":" << quote(r.operator_) << ",\"errorCode\":" << quote(r.errorCode)
        << ",\"message\":" << quote(r.message) << ",\"startedAt\":" << r.startedAt
        << ",\"finishedAt\":" << r.finishedAt << "}";
    return oss.str();
}

domain::engineering::RollbackRecord DeploymentRepository::deserializeRollbackRecord(const std::string& json)
{
    domain::engineering::RollbackRecord r;
    r.rollbackId = findString(json, "rollbackId");
    r.deploymentId = findString(json, "deploymentId");
    r.rollbackPlanId = findString(json, "rollbackPlanId");
    r.status = findString(json, "status");
    r.operator_ = findString(json, "operator_");
    r.errorCode = findString(json, "errorCode");
    r.message = findString(json, "message");
    r.startedAt = findInt(json, "startedAt");
    r.finishedAt = findInt(json, "finishedAt");
    return r;
}

std::string DeploymentRepository::serializeInstance(const domain::engineering::ServiceInstance& inst)
{
    std::ostringstream oss;
    oss << "{\"instanceId\":" << quote(inst.instanceId) << ",\"serviceName\":" << quote(inst.serviceName)
        << ",\"nodeId\":" << quote(inst.nodeId) << ",\"packageId\":" << quote(inst.packageId)
        << ",\"packageVersion\":" << quote(inst.packageVersion) << ",\"status\":" << quote(inst.status)
        << ",\"health\":" << quote(inst.health) << ",\"lastDeploymentId\":" << quote(inst.lastDeploymentId)
        << ",\"profileId\":" << quote(inst.profileId) << ",\"updatedAt\":" << inst.updatedAt << "}";
    return oss.str();
}

domain::engineering::ServiceInstance DeploymentRepository::deserializeInstance(const std::string& json)
{
    domain::engineering::ServiceInstance inst;
    inst.instanceId = findString(json, "instanceId");
    inst.serviceName = findString(json, "serviceName");
    inst.nodeId = findString(json, "nodeId");
    inst.packageId = findString(json, "packageId");
    inst.packageVersion = findString(json, "packageVersion");
    inst.status = findString(json, "status");
    inst.health = findString(json, "health");
    inst.lastDeploymentId = findString(json, "lastDeploymentId");
    inst.profileId = findString(json, "profileId");
    inst.updatedAt = findInt(json, "updatedAt");
    return inst;
}

// ═══════════════════════════════════════════════════════════════════
//  IDeploymentRepository 实现
// ═══════════════════════════════════════════════════════════════════

void DeploymentRepository::saveDeploymentProfile(const domain::engineering::DeploymentProfile& profile)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (profile.profileId.empty()) throw std::runtime_error("DEPLOYMENT_PARAM_ERROR: profileId empty");
    m_profiles[profile.profileId] = profile;
    atomicWrite(profilePath(profile.profileId), serializeProfile(profile));
}

std::optional<domain::engineering::DeploymentProfile> DeploymentRepository::getDeploymentProfile(
    std::string_view profileId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(profileId, "profileId");
    auto it = m_profiles.find(std::string(profileId));
    if (it == m_profiles.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::DeploymentProfile> DeploymentRepository::listDeploymentProfiles() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::DeploymentProfile> result;
    for (const auto& [_, p] : m_profiles) result.push_back(p);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return result;
}

void DeploymentRepository::saveDeploymentPlan(const domain::engineering::DeploymentPlan& plan)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (plan.planId.empty()) throw std::runtime_error("DEPLOYMENT_PARAM_ERROR: planId empty");
    m_plans[plan.planId] = plan;
    atomicWrite(planJsonPath(plan.planId), serializePlan(plan));
}

std::optional<domain::engineering::DeploymentPlan> DeploymentRepository::getDeploymentPlan(
    std::string_view planId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(planId, "planId");
    auto it = m_plans.find(std::string(planId));
    if (it == m_plans.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::DeploymentPlan> DeploymentRepository::listDeploymentPlans() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::DeploymentPlan> result;
    for (const auto& [_, p] : m_plans) result.push_back(p);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.createdAt > b.createdAt; });
    return result;
}

std::optional<domain::engineering::DeploymentPlan> DeploymentRepository::findPlanByIdempotencyKey(
    std::string_view idempotencyKey) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    for (const auto& [_, p] : m_plans) {
        if (p.idempotencyKey == idempotencyKey) return p;
    }
    return std::nullopt;
}

void DeploymentRepository::saveRollbackPlan(const domain::engineering::RollbackPlan& plan)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (plan.rollbackPlanId.empty()) throw std::runtime_error("DEPLOYMENT_PARAM_ERROR: rollbackPlanId empty");
    m_rollbackPlans[plan.rollbackPlanId] = plan;
    atomicWrite(rollbackPlanPath(plan.planId), serializeRollbackPlan(plan));
}

std::optional<domain::engineering::RollbackPlan> DeploymentRepository::getRollbackPlan(
    std::string_view rollbackPlanId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(rollbackPlanId, "rollbackPlanId");
    auto it = m_rollbackPlans.find(std::string(rollbackPlanId));
    if (it == m_rollbackPlans.end()) return std::nullopt;
    return it->second;
}

void DeploymentRepository::saveValidationResult(
    std::string_view planId,
    const domain::engineering::DeploymentValidationResult& result)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    m_validations[std::string(planId)] = result;
    atomicWrite(validationPath(planId), serializeValidation(result));
}

std::optional<domain::engineering::DeploymentValidationResult> DeploymentRepository::getValidationResult(
    std::string_view planId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(planId, "planId");
    auto it = m_validations.find(std::string(planId));
    if (it == m_validations.end()) return std::nullopt;
    return it->second;
}

void DeploymentRepository::saveDeploymentRecord(const domain::engineering::DeploymentRecord& record)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (record.deploymentId.empty()) throw std::runtime_error("DEPLOYMENT_PARAM_ERROR: deploymentId empty");
    m_records[record.deploymentId] = record;
    atomicWrite(recordJsonPath(record.deploymentId), serializeRecord(record));
    if (!record.stepRecords.empty()) {
        atomicWrite(stepRecordsPath(record.deploymentId), serializeStepRecords(record.stepRecords));
    }
}

std::optional<domain::engineering::DeploymentRecord> DeploymentRepository::getDeploymentRecord(
    std::string_view deploymentId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(deploymentId, "deploymentId");
    auto it = m_records.find(std::string(deploymentId));
    if (it == m_records.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::DeploymentRecord> DeploymentRepository::listDeploymentRecords() const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::DeploymentRecord> result;
    for (const auto& [_, r] : m_records) result.push_back(r);
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.startedAt > b.startedAt; });
    return result;
}

void DeploymentRepository::archiveDeploymentRecord(std::string_view deploymentId)
{
    validateId(deploymentId, "deploymentId");
    // 注意：saveDeploymentRecord 内部会自行加锁（std::mutex 不可递归），
    // 故此处不能在持有 m_mutex 的情况下再调用 save*，否则导致递归死锁。
    // 先在锁内取出副本，释放锁后再保存。
    std::optional<domain::engineering::DeploymentRecord> copy;
    {
        std::lock_guard<std::mutex> lock(m_mutex);
        auto it = m_records.find(std::string(deploymentId));
        if (it == m_records.end()) return;
        copy = it->second;
    }
    copy->status = "archived";
    saveDeploymentRecord(*copy);
}

void DeploymentRepository::saveRollbackRecord(const domain::engineering::RollbackRecord& record)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (record.rollbackId.empty()) throw std::runtime_error("DEPLOYMENT_PARAM_ERROR: rollbackId empty");
    m_rollbackRecords[record.rollbackId] = record;
    auto dir = rollbackDir(record.rollbackId);
    std::filesystem::create_directories(dir);
    atomicWrite(rollbackJsonPath(record.rollbackId), serializeRollbackRecord(record));
    if (!record.stepRecords.empty()) {
        atomicWrite(rollbackStepRecordsPath(record.rollbackId), serializeStepRecords(record.stepRecords));
    }
}

std::optional<domain::engineering::RollbackRecord> DeploymentRepository::getRollbackRecord(
    std::string_view rollbackId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    auto it = m_rollbackRecords.find(std::string(rollbackId));
    if (it == m_rollbackRecords.end()) return std::nullopt;
    return it->second;
}

void DeploymentRepository::saveServiceInstance(const domain::engineering::ServiceInstance& instance)
{
    std::lock_guard<std::mutex> lock(m_mutex);
    if (instance.instanceId.empty()) throw std::runtime_error("DEPLOYMENT_PARAM_ERROR: instanceId empty");
    m_instances[instance.instanceId] = instance;
    atomicWrite(instancePath(instance.instanceId), serializeInstance(instance));
}

std::optional<domain::engineering::ServiceInstance> DeploymentRepository::getServiceInstance(
    std::string_view instanceId) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    validateId(instanceId, "instanceId");
    auto it = m_instances.find(std::string(instanceId));
    if (it == m_instances.end()) return std::nullopt;
    return it->second;
}

std::vector<domain::engineering::ServiceInstance> DeploymentRepository::listServiceInstances(
    std::string_view profileId,
    std::string_view nodeId,
    std::string_view serviceName,
    std::string_view status) const
{
    std::lock_guard<std::mutex> lock(m_mutex);
    std::vector<domain::engineering::ServiceInstance> result;
    for (const auto& [_, inst] : m_instances) {
        if (!profileId.empty() && inst.profileId != profileId) continue;
        if (!nodeId.empty() && inst.nodeId != nodeId) continue;
        if (!serviceName.empty() && inst.serviceName != serviceName) continue;
        if (!status.empty() && inst.status != status) continue;
        result.push_back(inst);
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.instanceId < b.instanceId; });
    return result;
}

}  // namespace huayan::infrastructure::engineering
