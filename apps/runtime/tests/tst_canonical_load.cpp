// #983：Runtime canonical 工程加载链的确定性回归。
//
// 证明目标（Issue #983 验收标准 + comment 5658667939 §HR-05）：
//   * canonical 是 Runtime 唯一 Authority（唯一成功态 = CanonicalLoaded）；
//   * legacy/unmigrated 输入**不能**形成 runnable candidate，只报 migration-required；
//   * unsupported / invalid / 校验阻断 / I-O 失败都有确定性分类与技术诊断；
//   * Runtime 生产加载链机械上不存在旧 `ProjectFileReader` fallback 入口。
//
// 本测试不依赖 Qt/GUI：直接驱动 Runtime 生产加载入口与 canonical codec。

#include "project/runtimecanonicalload.h"
#include "project/runtimeprojectloader.h"
#include "huayan/infrastructure/engineering/CanonicalProjectReader.h"
#include "huayan/infrastructure/engineering/ProjectRepository.h"
#include "project/S0MonitorModel.h"
#include "project/S0RuntimePackage.h"
#include "project/S0MonitorSession.h"
#include "project/S0PackageAdmission.h"
#include "project/S0TrialBundleMonitor.h"
#include "project/S0TrialBundleRuntimeLink.h"

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include <QCoreApplication>
#include <QUrl>
#include <QVariantMap>
#include <QVariantList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaType>

#ifndef HUAYAN_RUNTIME_SOURCE_DIR
#error "HUAYAN_RUNTIME_SOURCE_DIR must be defined by the build"
#endif
#ifndef HUAYAN_RUNTIME_FIXTURE_DIR
#error "HUAYAN_RUNTIME_FIXTURE_DIR must be defined by the build"
#endif

namespace {

int g_checks = 0;
int g_failures = 0;

void check(bool condition, const std::string& description)
{
    ++g_checks;
    if (!condition) {
        ++g_failures;
        std::cout << "FAIL: " << description << "\n";
    } else {
        std::cout << "ok  : " << description << "\n";
    }
}

std::filesystem::path fixture(const std::string& name)
{
    return std::filesystem::path(HUAYAN_RUNTIME_FIXTURE_DIR) / name;
}

/// #1177 端到端：定位仓库内真实 Designer 导出的 canonical 样例工程（examples/projects）。
std::filesystem::path exampleProject(const std::string& name)
{
    return std::filesystem::path(HUAYAN_RUNTIME_SOURCE_DIR) / "../../examples/projects" / name;
}

bool contains(const std::vector<std::string>& lines, const std::string& needle)
{
    return std::any_of(lines.begin(), lines.end(), [&needle](const std::string& line) {
        return line.find(needle) != std::string::npos;
    });
}

using huayan::runtime::RuntimeProjectLoadResult;
using huayan::runtime::RuntimeProjectLoadState;

RuntimeProjectLoadResult loadFixture(const std::string& name)
{
    return huayan::runtime::loadRuntimeProjectFromCanonicalPath(fixture(name));
}

/// 所有失败态的共同契约：fail-closed + 稳定 token + 非空用户说明 + 日志可核对。
void checkFailureContract(const RuntimeProjectLoadResult& result,
                          RuntimeProjectLoadState expected,
                          const std::string& expectedToken,
                          const std::string& caseName)
{
    check(result.state == expected, caseName + ": exact state");
    if (result.state != expected) {
        std::cout << "      actual state=" << huayan::runtime::runtimeProjectLoadStateToken(result.state)
                  << " detail=" << result.detail << "\n";
    }
    check(!result.ok(), caseName + ": not ok (fail-closed)");
    check(huayan::runtime::runtimeProjectLoadFailsClosed(result.state),
          caseName + ": failsClosed=true");
    check(std::string(huayan::runtime::runtimeProjectLoadStateToken(result.state)) == expectedToken,
          caseName + ": stable token = " + expectedToken);
    check(std::string(huayan::runtime::runtimeProjectPrimaryMessage(result.state)).size() > 0,
          caseName + ": non-empty primary user message");
    check(!result.detail.empty(), caseName + ": technical detail present");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) != 0,
          caseName + ": CLI exit code is non-zero");

    const auto lines = huayan::runtime::runtimeProjectLoadLogLines(result);
    check(contains(lines, "state=" + expectedToken), caseName + ": log carries state token");
    check(contains(lines, "failClosed=true"), caseName + ": log marks fail-closed");
    check(!contains(lines, "authority="), caseName + ": log never claims Authority on failure");
}

void canonicalSuccessCase()
{
    const auto result = loadFixture("canonical-valid.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded, "canonical: loaded state");
    check(result.ok(), "canonical: ok()");
    check(result.authority == "huayan::domain::engineering::ProjectDocument",
          "canonical: authority is engineering ProjectDocument");
    check(result.document.metadata.id.value == "5f0f2b1e-0f6a-4a3f-9f18-8a5c1b2d3e4f",
          "canonical: identity comes from canonical metadata.id");
    check(result.document.metadata.name == "Fictional Runtime Fixture Project",
          "canonical: name comes from canonical metadata.name");
    check(result.document.model.pages.size() == 1,
          "canonical: canonical content.presentation decoded into derived model mirror");
    check(result.document.content.presentation.find("page-fictional-overview") != std::string::npos,
          "canonical: opaque presentation slot preserved verbatim");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 0, "canonical: exit code 0");
    check(!huayan::runtime::runtimeProjectLoadFailsClosed(result.state),
          "canonical: failsClosed=false");

    const auto lines = huayan::runtime::runtimeProjectLoadLogLines(result);
    check(contains(lines, "state=canonical-project-loaded"), "canonical: log state token");
    check(contains(lines, "authority=huayan::domain::engineering::ProjectDocument"),
          "canonical: log authority line");
    check(!contains(lines, "failClosed=true"), "canonical: log has no fail-closed marker");
}

/// S0 Reference Pump Runner (#2917 / #2908)：最薄的首个用户可用阶段，必须能真实加载一个
/// 已批准的参考泵工程，使非实现用户可监测 running/fault/pressure/flow（含断线/重连前的告警基础）。
void referencePumpCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "reference-pump: loaded state");
    check(result.ok(), "reference-pump: ok()");
    check(result.authority == "huayan::domain::engineering::ProjectDocument",
          "reference-pump: authority is engineering ProjectDocument");
    check(result.document.metadata.id.value == "f1234567-89ab-4cde-8f01-23456789abcd",
          "reference-pump: identity from metadata.id");
    check(result.document.metadata.name == "Reference Pump Runner (S0)",
          "reference-pump: name from metadata.name");
    check(result.document.model.pages.size() == 1,
          "reference-pump: one presentation page derived");

    const auto& presentation = result.document.content.presentation;
    const auto pumpPos = presentation.find("IndustrialPump");
    const auto cardFirst = presentation.find("IndustrialMetricCard");
    const auto cardSecond = presentation.find("IndustrialMetricCard", cardFirst + 1);
    check(pumpPos != std::string::npos,
          "reference-pump: presentation carries IndustrialPump");
    check(cardFirst != std::string::npos && cardSecond != std::string::npos,
          "reference-pump: presentation carries >=2 IndustrialMetricCards (pressure+flow)");

    const auto& data = result.document.content.data;
    check(data.find("pump.running") != std::string::npos,
          "reference-pump: data carries running tag");
    check(data.find("pump.fault") != std::string::npos,
          "reference-pump: data carries fault tag");
    check(data.find("pump.pressure") != std::string::npos,
          "reference-pump: data carries pressure tag");
    check(data.find("pump.flow") != std::string::npos,
          "reference-pump: data carries flow tag");

    const auto& monitoring = result.document.content.monitoring;
    check(monitoring.find("alarmRules") != std::string::npos,
          "reference-pump: monitoring carries alarmRules");
    check(monitoring.find("pump.pressure") != std::string::npos,
          "reference-pump: overpressure alarm references pressure tag");
    check(monitoring.find("pump.fault") != std::string::npos,
          "reference-pump: fault alarm references fault tag");

    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 0,
          "reference-pump: exit code 0");
}

/// S0 Reference Pump Runner (#2917 / #2908)：由已加载的 canonical 参考泵文档确定性
/// 派生监测模型（4 指标 + 2 告警），证明非实现用户可真实监测 running/fault/pressure/flow。
void s0MonitorModelCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-monitor: reference pump loaded before derivation");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    const auto model = huayan::runtime::s0::deriveS0MonitorModel(result.document);

    check(model.metrics.size() == 4, "s0-monitor: 4 monitored metrics derived");
    check(model.alarms.size() == 2, "s0-monitor: 2 alarms derived");

    const auto findMetric = [&](const std::string& n) -> const huayan::runtime::s0::S0Metric* {
        for (const auto& m : model.metrics) if (m.name == n) return &m;
        return nullptr;
    };
    const auto* running = findMetric("pump.running");
    const auto* fault = findMetric("pump.fault");
    const auto* pressure = findMetric("pump.pressure");
    const auto* flow = findMetric("pump.flow");
    check(running != nullptr && running->dataType == "bool", "s0-monitor: running is bool metric");
    check(fault != nullptr && fault->dataType == "bool", "s0-monitor: fault is bool metric");
    check(pressure != nullptr && pressure->dataType == "double", "s0-monitor: pressure is double metric");
    check(flow != nullptr && flow->dataType == "double", "s0-monitor: flow is double metric");
    check(pressure && !pressure->unit.empty(), "s0-monitor: pressure carries a unit");
    check(flow && !flow->unit.empty(), "s0-monitor: flow carries a unit");

    const auto findAlarm = [&](const std::string& tag) -> const huayan::runtime::s0::S0Alarm* {
        for (const auto& a : model.alarms) if (a.tagName == tag) return &a;
        return nullptr;
    };
    const auto* faultAlarm = findAlarm("pump.fault");
    const auto* pressureAlarm = findAlarm("pump.pressure");
    check(faultAlarm != nullptr, "s0-monitor: fault alarm present");
    check(faultAlarm && faultAlarm->condition == "greaterThan" && faultAlarm->threshold == 0.5
              && faultAlarm->priority == "critical",
          "s0-monitor: fault alarm is critical >0.5");
    check(pressureAlarm != nullptr, "s0-monitor: overpressure alarm present");
    check(pressureAlarm && pressureAlarm->condition == "greaterThan"
              && pressureAlarm->threshold == 1.5 && pressureAlarm->priority == "high",
          "s0-monitor: overpressure alarm is high >1.5");
}

/// S0 Reference Pump Runner (#2917 / #2908)：把监测模型确定性绑定到 Local Runtime
/// MQTT（topic 方案 `huayan/v1/tags/<tagPath>`，与运行时 wire 约定对齐），证明非实现用户
/// 可订阅真实 topic 真实监测 running/fault/pressure/flow。
void s0MqttBindingCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-mqtt: reference pump loaded before binding");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    const auto model = huayan::runtime::s0::deriveS0MonitorModel(result.document);
    const auto bindings = huayan::runtime::s0::deriveS0MqttBindings(model);

    check(bindings.size() == model.metrics.size(),
          "s0-mqtt: one binding per monitored metric");
    check(bindings.size() == 4, "s0-mqtt: 4 MQTT bindings derived");

    const auto findBinding = [&](const std::string& tag) -> const huayan::runtime::s0::S0MqttBinding* {
        for (const auto& b : bindings) if (b.tagName == tag) return &b;
        return nullptr;
    };
    const auto* running = findBinding("pump.running");
    const auto* fault = findBinding("pump.fault");
    const auto* pressure = findBinding("pump.pressure");
    const auto* flow = findBinding("pump.flow");
    check(running && running->topic == "huayan/v1/tags/pump.running",
          "s0-mqtt: running topic = huayan/v1/tags/pump.running");
    check(fault && fault->topic == "huayan/v1/tags/pump.fault",
          "s0-mqtt: fault topic = huayan/v1/tags/pump.fault");
    check(pressure && pressure->topic == "huayan/v1/tags/pump.pressure",
          "s0-mqtt: pressure topic = huayan/v1/tags/pump.pressure");
    check(flow && flow->topic == "huayan/v1/tags/pump.flow",
          "s0-mqtt: flow topic = huayan/v1/tags/pump.flow");
    bool allSubscribe = running && fault && pressure && flow &&
                        running->direction == "subscribe" && fault->direction == "subscribe" &&
                        pressure->direction == "subscribe" && flow->direction == "subscribe";
    check(allSubscribe, "s0-mqtt: all bindings subscribe to Local Runtime MQTT");
    bool allQos1 = running && fault && pressure && flow &&
                   running->qos == 1 && fault->qos == 1 && pressure->qos == 1 && flow->qos == 1;
    check(allQos1, "s0-mqtt: all bindings use QoS 1");
}

/// S0 Reference Pump Runner (#2917 / #2908)：由 canonical 文档确定性构建可移植的
/// RuntimePackage，其 manifest 携带 4 指标 + 2 告警 + MQTT 绑定，证明 Trial Bundle
/// 可解包并真实监测 running/fault/pressure/flow（无需手工修复）。
void s0RuntimePackageCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-package: reference pump loaded before package build");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    const auto pkg = huayan::runtime::s0::buildS0RuntimePackage(result.document);

    check(pkg.status == "built", "s0-package: status built");
    check(pkg.packageId.rfind("s0-", 0) == 0, "s0-package: packageId prefixed s0-");
    check(pkg.packageVersion == "1.0.0", "s0-package: version 1.0.0");
    check(pkg.projectId == result.document.metadata.id.value,
          "s0-package: projectId matches canonical doc id");
    check(!pkg.manifestJson.empty(), "s0-package: manifestJson non-empty");
    check(!pkg.modelBundleJson.empty(), "s0-package: modelBundleJson non-empty");

    rapidjson::Document m;
    m.Parse(pkg.manifestJson.c_str(), pkg.manifestJson.size());
    const bool manifestValid = !m.HasParseError() && m.IsObject();
    check(manifestValid, "s0-package: manifestJson is valid JSON object");
    if (!manifestValid) return;

    const auto hasMemberArray = [&](const char* k, std::size_t n) {
        return m.HasMember(k) && m[k].IsArray() && m[k].GetArray().Size() == n;
    };
    check(m.HasMember("schema") && m["schema"].IsString() &&
              std::string(m["schema"].GetString(), m["schema"].GetStringLength()) == "s0-runtime-package/1.0",
          "s0-package: manifest schema is s0-runtime-package/1.0");
    check(hasMemberArray("metrics", 4), "s0-package: manifest carries 4 metrics");
    check(hasMemberArray("alarms", 2), "s0-package: manifest carries 2 alarms");
    check(hasMemberArray("mqttBindings", 4), "s0-package: manifest carries 4 mqtt bindings");

    bool pressureIsDouble = false;
    if (m.HasMember("metrics") && m["metrics"].IsArray()) {
        for (const auto& v : m["metrics"].GetArray()) {
            const bool valid = v.IsObject() && v.HasMember("name") && v["name"].IsString()
                && v.HasMember("dataType") && v["dataType"].IsString();
            check(valid, "s0-package: metric has string name and dataType");
            if (valid && std::string(v["name"].GetString()) == "pump.pressure") {
                pressureIsDouble = (std::string(v["dataType"].GetString()) == "double");
            }
        }
    }
    check(pressureIsDouble, "s0-package: pump.pressure metric is double in manifest");
}

/// S0 Reference Pump Runner (#2917 / #2908)：断线/重连韧性。真实监测语义——
/// 断线期间 last-known 值保留并标 stale、且忽略断线期样本；重连后须新样本才转 good。
void s0DisconnectReconnectCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-session: reference pump loaded before session");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    huayan::runtime::s0::S0MonitorSession session;

    // 初始连接态下喂入样本
    huayan::runtime::s0::s0ApplySample(session, "pump.running", "bool", "true");
    huayan::runtime::s0::s0ApplySample(session, "pump.fault", "bool", "false");
    huayan::runtime::s0::s0ApplySample(session, "pump.pressure", "double", "1.2");
    huayan::runtime::s0::s0ApplySample(session, "pump.flow", "double", "3.4");

    const auto findIn = [](const std::vector<huayan::runtime::s0::S0MetricView>& view,
                           const std::string& tag) -> const huayan::runtime::s0::S0MetricView* {
        for (const auto& v : view) if (v.tagName == tag) return &v;
        return nullptr;
    };

    const auto viewC = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(viewC.size() == 4, "s0-session: view has 4 metrics while connected");
    check(findIn(viewC, "pump.pressure") && findIn(viewC, "pump.pressure")->freshness == "good"
              && findIn(viewC, "pump.pressure")->value == "1.2",
          "s0-session: connected -> pressure good=1.2");

    // 断线：值保留但 stale
    huayan::runtime::s0::s0SetConnection(session,
        huayan::runtime::s0::S0ConnectionState::Disconnected);
    const auto viewD = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(viewD, "pump.pressure") && findIn(viewD, "pump.pressure")->freshness == "stale"
              && findIn(viewD, "pump.pressure")->value == "1.2",
          "s0-session: disconnected -> pressure stale but retained 1.2");

    // 断线期间样本被忽略
    huayan::runtime::s0::s0ApplySample(session, "pump.pressure", "double", "9.9");
    const auto viewD2 = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(viewD2, "pump.pressure") && findIn(viewD2, "pump.pressure")->value == "1.2",
          "s0-session: sample during disconnect ignored");

    // 重连：尚无新样本 -> 仍 stale
    huayan::runtime::s0::s0SetConnection(session,
        huayan::runtime::s0::S0ConnectionState::Connected);
    const auto viewR = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(viewR, "pump.pressure") && findIn(viewR, "pump.pressure")->freshness == "stale",
          "s0-session: reconnect without fresh sample stays stale");

    // 新样本到达 -> good
    huayan::runtime::s0::s0ApplySample(session, "pump.pressure", "double", "0.8");
    const auto viewF = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(viewF, "pump.pressure") && findIn(viewF, "pump.pressure")->freshness == "good"
              && findIn(viewF, "pump.pressure")->value == "0.8",
          "s0-session: fresh sample after reconnect -> good=0.8");
}

/// S0 Reference Pump Runner (#2917 / #2908)：Trial Bundle 准入评估。由已构建的
/// RuntimePackage 确定性判定可解包/可监测；不合规包被拒。
void s0PackageAdmissionCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-admit: reference pump loaded before admission");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    const auto pkg = huayan::runtime::s0::buildS0RuntimePackage(result.document);
    const auto admit = huayan::runtime::s0::s0AssessPackageAdmission(pkg);
    check(admit.admissible, "s0-admit: reference pump package is admissible");
    check(admit.violations.empty(), "s0-admit: no admission violations");

    // 负例：空包不可准入
    ::huayan::domain::engineering::RuntimePackage emptyPkg;
    const auto reject = huayan::runtime::s0::s0AssessPackageAdmission(emptyPkg);
    check(!reject.admissible, "s0-admit: empty package is NOT admissible");
    check(!reject.violations.empty(), "s0-admit: empty package reports violations");
}

/// S0 Reference Pump Runner (#2917 / #2908)：wire→view 闭环。模拟 Local Runtime
/// MQTT 值流（topic `huayan/v1/tags/<tagPath>` + 值）经绑定路由进监测会话，证明
/// "运行时真实发布什么，Trial Bundle 就真实显示什么"。
void s0MqttIngestCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-ingest: reference pump loaded before ingest");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    const auto model = huayan::runtime::s0::deriveS0MonitorModel(result.document);
    const auto bindings = huayan::runtime::s0::deriveS0MqttBindings(model);
    huayan::runtime::s0::S0MonitorSession session;  // Connected by default

    const auto findIn = [](const std::vector<huayan::runtime::s0::S0MetricView>& view,
                           const std::string& tag) -> const huayan::runtime::s0::S0MetricView* {
        for (const auto& v : view) if (v.tagName == tag) return &v;
        return nullptr;
    };

    // 运行时真实发布值 -> 会话真实更新
    huayan::runtime::s0::s0IngestMqttMessage(session, bindings,
        "huayan/v1/tags/pump.running", "true");
    huayan::runtime::s0::s0IngestMqttMessage(session, bindings,
        "huayan/v1/tags/pump.pressure", "1.2");
    const auto view1 = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(view1, "pump.running") && findIn(view1, "pump.running")->freshness == "good"
              && findIn(view1, "pump.running")->value == "true",
          "s0-ingest: running good=true from mqtt");
    check(findIn(view1, "pump.pressure") && findIn(view1, "pump.pressure")->freshness == "good"
              && findIn(view1, "pump.pressure")->value == "1.2",
          "s0-ingest: pressure good=1.2 from mqtt");

    // 未知/外来 topic 被忽略
    huayan::runtime::s0::s0IngestMqttMessage(session, bindings,
        "huayan/v1/tags/foreign.tag", "9.9");
    const auto view2 = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(view2, "foreign.tag") == nullptr,
          "s0-ingest: foreign topic ignored (no new entry)");

    // 断线期间消息被忽略
    huayan::runtime::s0::s0SetConnection(session,
        huayan::runtime::s0::S0ConnectionState::Disconnected);
    huayan::runtime::s0::s0IngestMqttMessage(session, bindings,
        "huayan/v1/tags/pump.fault", "true");
    const auto view3 = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(view3, "pump.fault") == nullptr,
          "s0-ingest: message during disconnect ignored");

    // 重连后消息生效
    huayan::runtime::s0::s0SetConnection(session,
        huayan::runtime::s0::S0ConnectionState::Connected);
    huayan::runtime::s0::s0IngestMqttMessage(session, bindings,
        "huayan/v1/tags/pump.fault", "true");
    const auto view4 = huayan::runtime::s0::s0DeriveMonitorView(session);
    check(findIn(view4, "pump.fault") && findIn(view4, "pump.fault")->freshness == "good"
              && findIn(view4, "pump.fault")->value == "true",
          "s0-ingest: fresh message after reconnect -> good=true");
}

/// S0 Reference Pump Runner (#2917 / #2908)：端到端编排。S0TrialBundleMonitor 由
/// canonical 文档实例化，准入后接入 Local Runtime MQTT 值流，真实渲染 4 指标。
void s0TrialBundleMonitorCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-monitor: reference pump loaded before orchestrator");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    auto m = huayan::runtime::s0::S0TrialBundleMonitor::fromDocument(result.document);
    check(m.admissible(), "s0-monitor: orchestrator admits reference pump");
    check(m.model.metrics.size() == 4, "s0-monitor: orchestrator model has 4 metrics");
    check(m.bindings.size() == 4, "s0-monitor: orchestrator has 4 mqtt bindings");
    check(!m.package.manifestJson.empty(), "s0-monitor: orchestrator built package");

    m.setConnection(huayan::runtime::s0::S0ConnectionState::Connected);
    m.ingest("huayan/v1/tags/pump.running", "true");
    m.ingest("huayan/v1/tags/pump.fault", "false");
    m.ingest("huayan/v1/tags/pump.pressure", "1.2");
    m.ingest("huayan/v1/tags/pump.flow", "3.4");

    const auto view = m.view();
    const auto findIn = [](const std::vector<huayan::runtime::s0::S0MetricView>& v,
                           const std::string& t) -> const huayan::runtime::s0::S0MetricView* {
        for (const auto& x : v) if (x.tagName == t) return &x;
        return nullptr;
    };
    check(view.size() == 4, "s0-monitor: orchestrator view has 4 metrics");
    check(findIn(view, "pump.running") && findIn(view, "pump.running")->freshness == "good"
              && findIn(view, "pump.running")->value == "true",
          "s0-monitor: running good=true");
    check(findIn(view, "pump.fault") && findIn(view, "pump.fault")->freshness == "good"
              && findIn(view, "pump.fault")->value == "false",
          "s0-monitor: fault good=false");
    check(findIn(view, "pump.pressure") && findIn(view, "pump.pressure")->freshness == "good"
              && findIn(view, "pump.pressure")->value == "1.2",
          "s0-monitor: pressure good=1.2");
    check(findIn(view, "pump.flow") && findIn(view, "pump.flow")->freshness == "good"
              && findIn(view, "pump.flow")->value == "3.4",
          "s0-monitor: flow good=3.4");
}

/// Fake runtime messaging port (test double, mirrors tests/unit/test_mqtt_boundary.cpp
/// FakeMessagingPort). Captures the controlled projections so the S0 link can be
/// driven without a broker.
namespace {
class FakeS0RuntimePort final : public huayan::runtime::messaging::IRuntimeMessagingPort {
public:
    bool connect(const std::string&) override { m_connected = true; return true; }
    void disconnect() override { m_connected = false; }
    bool isConnected() const override { return m_connected; }
    huayan::runtime::messaging::CommandResult publish(
        const huayan::runtime::messaging::PublishCommand&) override { return {}; }
    void setTagSink(TagSink sink) override { m_tagSink = std::move(sink); }
    void setSourceSink(SourceSink sink) override { m_sourceSink = std::move(sink); }
    void setStateSink(StateSink sink) override { m_stateSink = std::move(sink); }
    huayan::runtime::messaging::CommandResult submitAction(
        const huayan::runtime::messaging::ActionCommand&,
        huayan::runtime::messaging::CommandMode) override { return {}; }
    huayan::runtime::messaging::CommandTicket submitActionTicket(
        const huayan::runtime::messaging::ActionCommand&,
        huayan::runtime::messaging::CommandMode) override { return {}; }
    bool isMockSelected() const override { return false; }
    std::int64_t sessionGeneration() const override { return 0; }
    void setActionOutcomeSink(ActionOutcomeSink) override {}

    void pushTag(const std::string& tag, double v,
                 int q = static_cast<int>(huayan::runtime::messaging::TagQuality::Good)) {
        if (m_tagSink) m_tagSink({tag, v, q, 0});
    }
    void pushState(huayan::runtime::messaging::ConnectionState st) {
        if (m_stateSink) m_stateSink(st);
    }
private:
    bool m_connected = false;
    TagSink m_tagSink;
    SourceSink m_sourceSink;
    StateSink m_stateSink;
};
}

/// S0 Reference Pump Runner (#2917 / #2908)：接线层。Trial Bundle 通过对接受控
/// 投影端口 IRuntimeMessagingPort 真实监测（不解析 MQTT），样本携自身质量入监测
/// （三轴分离：非 Good 记录质量而非丢弃）、断线转 stale。
void s0RuntimeLinkCase()
{
    const auto result = loadFixture("reference-pump.json");
    check(result.state == RuntimeProjectLoadState::CanonicalLoaded,
          "s0-link: reference pump loaded before runtime link");
    if (!result.ok()) return;  // The required load assertion above has already failed.

    auto monitor = huayan::runtime::s0::S0TrialBundleMonitor::fromDocument(result.document);
    check(monitor.admissible(), "s0-link: monitor admissible");

    FakeS0RuntimePort port;
    huayan::runtime::s0::S0TrialBundleRuntimeLink link(monitor);
    link.attach(port);

    // 运行时受控投影：连接后推送真实标签值
    port.pushState(huayan::runtime::messaging::ConnectionState::Connected);
    port.pushTag("pump.running", 1.0);
    port.pushTag("pump.fault", 1.0);
    port.pushTag("pump.pressure", 1.2);
    port.pushTag("pump.flow", 3.4);

    const auto view = monitor.view();
    const auto findIn = [](const std::vector<huayan::runtime::s0::S0MetricView>& v,
                           const std::string& t) -> const huayan::runtime::s0::S0MetricView* {
        for (const auto& x : v) if (x.tagName == t) return &x;
        return nullptr;
    };
    check(view.size() == 4, "s0-link: 4 metrics projected");
    check(findIn(view, "pump.running") && findIn(view, "pump.running")->freshness == "good"
              && findIn(view, "pump.running")->value == "true", "s0-link: running good=true");
    check(findIn(view, "pump.fault") && findIn(view, "pump.fault")->freshness == "good"
              && findIn(view, "pump.fault")->value == "true", "s0-link: fault good=true");
    check(findIn(view, "pump.pressure") && findIn(view, "pump.pressure")->freshness == "good"
              && std::stod(findIn(view, "pump.pressure")->value) == 1.2, "s0-link: pressure good=1.2");
    check(findIn(view, "pump.flow") && findIn(view, "pump.flow")->freshness == "good"
              && std::stod(findIn(view, "pump.flow")->value) == 3.4, "s0-link: flow good=3.4");

    // 未受监测标签被忽略
    port.pushTag("pump.unmonitored", 9.9);
    check(findIn(monitor.view(), "pump.unmonitored") == nullptr,
          "s0-link: unmonitored tag ignored");

    // 三轴分离：非 Good 样本不再丢弃——值更新为样本值，但 sample-quality 标为 bad，
    // 且因刚在连接态到达，freshness 仍为 good（质量差 ≠ 不新鲜，二者独立可辨）。
    port.pushTag("pump.pressure", 0.0,
                 static_cast<int>(huayan::runtime::messaging::TagQuality::Bad));
    const auto badView = monitor.view();
    const auto* badPressure = findIn(badView, "pump.pressure");
    check(badPressure && std::stod(badPressure->value) == 0.0
              && badPressure->sampleQuality == "bad"
              && badPressure->freshness == "good",
          "s0-link: bad-quality sample recorded (value=0.0, sample-quality=bad, freshness=good)");

    // 断线 -> stale；重连 -> 新样本转 good
    port.pushState(huayan::runtime::messaging::ConnectionState::Disconnected);
    const auto staleView = monitor.view();
    const auto* staleRunning = findIn(staleView, "pump.running");
    check(staleRunning && staleRunning->freshness == "stale",
          "s0-link: disconnect flags stale");
    port.pushState(huayan::runtime::messaging::ConnectionState::Connected);
    port.pushTag("pump.running", 0.0);
    const auto recoveredView = monitor.view();
    const auto* recoveredRunning = findIn(recoveredView, "pump.running");
    check(recoveredRunning && recoveredRunning->freshness == "good"
              && recoveredRunning->value == "false",
          "s0-link: reconnect + fresh sample -> good=false");
}

void legacyCases()
{
    for (const char* name : {"legacy-bare.json", "legacy-qt-wrapper.json"}) {
        const std::string caseName = std::string("legacy [") + name + "]";
        const auto result = loadFixture(name);
        checkFailureContract(result, RuntimeProjectLoadState::LegacyMigrationRequired,
                             "legacy-migration-required", caseName);
        check(std::string(huayan::runtime::runtimeProjectLoadStateReadStatus(result.state))
                  == "legacy-unmigrated",
              caseName + ": canonical read classification = legacy-unmigrated");
        // legacy 输入绝不产生可运行 candidate（没有身份、没有模型事实）。
        check(result.document.metadata.id.value.empty(), caseName + ": no canonical identity");
        check(result.document.model.pages.empty(), caseName + ": no derived model facts");
        check(huayan::runtime::runtimeProjectLoadExitCode(result) == 3,
              caseName + ": exit code 3 (migration required)");
    }
}

void unsupportedVersionCase()
{
    const auto result = loadFixture("canonical-unsupported-version.json");
    checkFailureContract(result, RuntimeProjectLoadState::UnsupportedCanonicalVersion,
                         "unsupported-canonical-version", "unsupported-version");
    check(result.schemaVersion == "2.0.0", "unsupported-version: schemaVersion reported");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 4,
          "unsupported-version: exit code 4");
}

void invalidCanonicalCase()
{
    const auto result = loadFixture("canonical-invalid.json");
    checkFailureContract(result, RuntimeProjectLoadState::InvalidCanonicalProject,
                         "invalid-canonical-project", "invalid-canonical");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 5,
          "invalid-canonical: exit code 5");
}

void canonicalValidationFailureCase()
{
    const auto result = loadFixture("canonical-validation-blocker.json");
    checkFailureContract(result, RuntimeProjectLoadState::CanonicalValidationFailure,
                         "canonical-validation-failure", "canonical-validation-failure");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 5,
          "canonical-validation-failure: exit code 5");
}

void notAProjectCase()
{
    const auto result = loadFixture("not-a-project.json");
    checkFailureContract(result, RuntimeProjectLoadState::NotACanonicalProject,
                         "not-a-canonical-project", "not-a-project");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 6,
          "not-a-project: exit code 6");
}

void ioFailureCase()
{
    const auto missing = std::filesystem::path(HUAYAN_RUNTIME_FIXTURE_DIR)
        / "fictional-does-not-exist-983.json";
    const auto result = huayan::runtime::loadRuntimeProjectFromCanonicalPath(missing);
    checkFailureContract(result, RuntimeProjectLoadState::FileIOFailure,
                         "project-file-io-failure", "io-failure");
    check(huayan::runtime::runtimeProjectLoadExitCode(result) == 2, "io-failure: exit code 2");
}

void emptyFileCase()
{
    const auto path = std::filesystem::temp_directory_path()
        / "huayan-983-empty-fictional.json";
    {
        std::ofstream out(path, std::ios::binary | std::ios::trunc);
        out << "";
    }
    const auto result = huayan::runtime::loadRuntimeProjectFromCanonicalPath(path);
    check(result.state == RuntimeProjectLoadState::FileIOFailure,
          "empty-file: empty canonical target reports file I/O failure");
    std::error_code ec;
    std::filesystem::remove(path, ec);
}

/// 去掉行注释与块注释（扫描只针对**代码**，注释中的历史说明不算 fallback 入口）。
std::string stripComments(const std::string& text)
{
    std::string out;
    out.reserve(text.size());
    bool inBlock = false;
    for (std::size_t i = 0; i < text.size(); ++i) {
        const char c = text[i];
        const char next = (i + 1 < text.size()) ? text[i + 1] : '\0';
        if (inBlock) {
            if (c == '*' && next == '/') {
                inBlock = false;
                ++i;
            } else if (c == '\n') {
                out.push_back('\n');
            }
            continue;
        }
        if (c == '/' && next == '*') {
            inBlock = true;
            ++i;
            continue;
        }
        if (c == '/' && next == '/') {
            while (i < text.size() && text[i] != '\n') {
                ++i;
            }
            out.push_back('\n');
            continue;
        }
        out.push_back(c);
    }
    return out;
}

/// 机械证明：Runtime 生产加载链**不存在**旧 fallback 入口（#983 验收标准 4/8）。
void legacyFallbackMechanicallyAbsent()
{
    const std::filesystem::path srcRoot =
        std::filesystem::path(HUAYAN_RUNTIME_SOURCE_DIR) / "src";
    std::vector<std::filesystem::path> files;
    for (const auto& entry : std::filesystem::recursive_directory_iterator(srcRoot)) {
        if (!entry.is_regular_file()) {
            continue;
        }
        const auto ext = entry.path().extension().string();
        if (ext == ".cpp" || ext == ".h" || ext == ".hpp") {
            files.push_back(entry.path());
        }
    }
    check(!files.empty(), "fallback-scan: runtime production sources discovered");

    const std::vector<std::string> forbidden = {
        "ProjectFileReader", "readProjectDocument", "readProject("};
    std::size_t scanned = 0;
    std::size_t violations = 0;
    for (const auto& file : files) {
        std::ifstream in(file, std::ios::binary);
        std::stringstream buffer;
        buffer << in.rdbuf();
        const std::string code = stripComments(buffer.str());
        ++scanned;
        for (const auto& token : forbidden) {
            if (code.find(token) != std::string::npos) {
                ++violations;
                check(false, "fallback-scan: " + file.string() + " still references " + token);
            }
        }
    }
    check(scanned == files.size(),
          "fallback-scan: scanned " + std::to_string(scanned) + " runtime source files");
    // 真实契约断言（TD-16 / #2719）：旧实现为恒真占位断言，在**扫描集合为空**时
    // 也会谎报"无遗留回退入口"（假绿）。这里断言：扫描非空且违规计数为 0。
    check(!files.empty() && violations == 0,
          "fallback-scan: no ProjectFileReader/legacy fallback entry remains");
}

// #1177 阶段②：QML「打开工程」摄取薄壳（RuntimeProjectLoader）的确定性回归。
// 仅复用 #983 canonical 加载链，不引入第二读取入口；fail-closed 语义由被复用函数保证。
void runtimeProjectLoaderCase()
{
    huayan::runtime::RuntimeProjectLoader loader;
    const QString path = QString::fromStdString(fixture("canonical-valid.json").string());
    const QVariantMap doc = loader.loadFromPath(path);
    check(loader.ok(), "loader: accepts canonical fixture via QML facade");
    check(std::string("canonical-project-loaded") == loader.loadState().toStdString(),
          "loader: state token is canonical-project-loaded");
    check(!doc.isEmpty(), "loader: returns non-empty derived view map");
    check(doc.value(QStringLiteral("projectId")).toString().toStdString()
              == "5f0f2b1e-0f6a-4a3f-9f18-8a5c1b2d3e4f",
          "loader: view projectId projected from canonical metadata.id");
    // #3102 R18: QML FileDialog facade must fail closed when its
    // PRODUCTION caller forbids unsigned canonical project preview.
    huayan::runtime::RuntimeProjectLoader productionLocked(nullptr, false);
    const QVariantMap denied = productionLocked.loadFromPath(path);
    check(!productionLocked.ok() && denied.isEmpty()
              && productionLocked.projectDocument().isEmpty(),
          "loader: production caller refuses raw canonical .hy without any view");
    check(productionLocked.loadState() == QStringLiteral("package-admission-required"),
          "loader: production denial has stable package-admission-required state");
    check(!productionLocked.loadMessage().isEmpty(),
          "loader: production denial has a user-visible explanation");
    const QVariantList pages = doc.value(QStringLiteral("pages")).toList();
    check(pages.size() == 1, "loader: view projects exactly 1 page");
    const QVariantMap propDoc = loader.projectDocument();
    check(propDoc.value(QStringLiteral("projectId")).toString()
              == doc.value(QStringLiteral("projectId")).toString(),
          "loader: projectDocument() property mirrors returned view");

    // A real Qt Quick FileDialog returns a URL, not a native filesystem path.
    // Test percent-encoded spaces/% at the same production QML loader boundary.
    const auto tempDir = std::filesystem::temp_directory_path() / "huayan url path with spaces";
    std::error_code ec;
    std::filesystem::create_directories(tempDir, ec);
    check(!ec, "loader: create URL-path fixture directory");
    const auto target = tempDir / "valid sample % fixture.hy";
    std::filesystem::copy_file(fixture("canonical-valid.json"), target,
                               std::filesystem::copy_options::overwrite_existing, ec);
    check(!ec, "loader: copy a canonical fixture into URL-path test location");
    if (!ec) {
        const QString fileUrl = QUrl::fromLocalFile(QString::fromStdString(target.string()))
                                    .toString(QUrl::FullyEncoded);
        const QVariantMap viaDialogUrl = loader.loadFromPath(fileUrl);
        check(loader.ok() && !viaDialogUrl.isEmpty(),
              "loader: FileDialog file URL with encoded spaces/% is accepted");
        check(viaDialogUrl.value(QStringLiteral("projectId")).toString()
                  == doc.value(QStringLiteral("projectId")).toString(),
              "loader: URL and native path resolve identical canonical authority");
    }
    loader.loadFromPath(QStringLiteral("https://untrusted.invalid/project.hy"));
    check(!loader.ok() && loader.projectDocument().isEmpty(),
          "loader: non-local URI is rejected without fallback");
    std::filesystem::remove_all(tempDir, ec);
}

/// #1177 端到端闭环：Designer 导出的 canonical 样例（examples/projects/
/// pump-station-monitoring-canonical.hy）携带 content.data.tags，Runtime 在未按
/// --tag-backend 时以工程自带静态标签集为权威（main.cpp project-tag 路径）。本用例断言
/// 该样例被正确摄取且 tags 的名称/类型/值齐全，使主看板绑定解析为 live 值（而非 fallback）。
void pumpStationCanonicalSampleCase()
{
    const auto path = exampleProject("pump-station-monitoring-canonical.hy");
    const auto result = huayan::runtime::loadRuntimeProjectFromCanonicalPath(path);
    check(result.state == huayan::runtime::RuntimeProjectLoadState::CanonicalLoaded,
          "pump-station: canonical sample loads as canonical (not legacy fail-closed)");
    check(result.ok(), "pump-station: ok()");

    const auto tags = huayan::infrastructure::engineering::extractTags(result.document);
    check(tags.size() == 3, "pump-station: 3 project tags extracted");

    const auto find = [&](const std::string& n)
            -> const huayan::infrastructure::engineering::CanonicalProjectTag* {
        for (const auto& t : tags) if (t.name == n) return &t;
        return nullptr;
    };
    const auto* pressure = find("pressure");
    const auto* flow = find("flow_rate");
    const auto* motor = find("motor_status");
    check(pressure && pressure->dataType == "double", "pump-station: pressure is double");
    check(flow && flow->dataType == "double", "pump-station: flow_rate is double");
    check(motor && motor->dataType == "int", "pump-station: motor_status is int (0=停止/1=运行/2=故障)");

    // valueJson 是标量 JSON 文本；包成 {"v":<value>} 后取标量，复刻 main.cpp 的 project-tag
    // 值解析（已修复裸标量丢失），断言样例设计值能被解析为 live 值。
    const auto valueVariant = [](const huayan::infrastructure::engineering::CanonicalProjectTag* t)
            -> QVariant {
        if (!t || t->valueJson.empty()) return QVariant();
        const std::string wrapped = std::string("{\"v\":") + t->valueJson + "}";
        const auto doc = QJsonDocument::fromJson(QByteArray(wrapped.data(), (int)wrapped.size()));
        if (doc.isNull() || !doc.isObject()) return QVariant();
        return doc.object().value(QStringLiteral("v")).toVariant();
    };
    const QVariant pv = valueVariant(pressure);
    check(pv.isValid() && pv.typeId() == QMetaType::Double && qAbs(pv.toDouble() - 1.28) < 1e-9,
          "pump-station: pressure resolves to live 1.28");
    const QVariant fv = valueVariant(flow);
    check(fv.isValid() && fv.typeId() == QMetaType::Double && qAbs(fv.toDouble() - 86.5) < 1e-9,
          "pump-station: flow_rate resolves to live 86.5");
    const QVariant mv = valueVariant(motor);
    check(mv.isValid() && mv.typeId() != QMetaType::QString && mv.toInt() == 1,
          "pump-station: motor_status resolves to live numeric 1 (0=停止/1=运行/2=故障)");
}

/// #1177 端到端保真核对：Designer 创作 canonical 工程 → 保存 → Runtime 打开 → 退出/重开。
/// 经 Designer 与 Runtime 共用的唯一 codec（ProjectRepository）做 保存→重开 往返，断言
/// content.presentation / content.data 逐字节一致、content.data.tags 完全一致。这正是
/// "ProjectDocument 是唯一持久化 Authority" 的可度量证据：重开时整份工程态由保存的文档重建，
/// QML 无需各自留存工程/Tag/Binding 副本。
void canonicalRoundTripFidelityCase()
{
    const auto path = exampleProject("pump-station-monitoring-canonical.hy");
    const auto original = huayan::runtime::loadRuntimeProjectFromCanonicalPath(path);
    check(original.ok(), "fidelity: canonical sample loads");
    const auto& doc0 = original.document;

    // 经共享 codec 原子写回（与 Designer ordinary Save 同一条持久化路径；content 即真值）。
    const auto tmp = std::filesystem::temp_directory_path() / "huayan-fidelity-roundtrip.hy";
    const auto outcome =
        huayan::infrastructure::engineering::ProjectRepository::commitDocumentToPath(doc0, tmp);
    check(outcome == huayan::application::engineering::ProjectWriteOutcome::Committed,
          "fidelity: save committed via shared codec");
    check(std::filesystem::exists(tmp), "fidelity: saved file exists");

    // 重开（与 Runtime 摄取同一条解码路径）。
    const auto reloaded =
        huayan::infrastructure::engineering::ProjectRepository::readDocumentFromPath(tmp);
    check(reloaded.has_value(), "fidelity: reopen ok");
    if (!reloaded.has_value()) return;
    const auto& doc1 = reloaded.value();

    // 保真：用户创作内容逐字节一致（content 不被派生 model 镜像覆盖）。
    check(doc0.content.presentation == doc1.content.presentation,
          "fidelity: presentation verbatim across save/reopen");
    check(doc0.content.data == doc1.content.data,
          "fidelity: data slot verbatim across save/reopen");

    // 保真：工程自带标签集完全一致（名称/类型/值）。
    const auto t0 = huayan::infrastructure::engineering::extractTags(doc0);
    const auto t1 = huayan::infrastructure::engineering::extractTags(doc1);
    check(t0.size() == t1.size() && t0.size() == 3, "fidelity: tag count preserved (3)");
    for (std::size_t i = 0; i < t0.size() && i < t1.size(); ++i) {
        const bool same = t0[i].name == t1[i].name
                          && t0[i].dataType == t1[i].dataType
                          && t0[i].valueJson == t1[i].valueJson;
        check(same, ("fidelity: tag[" + t0[i].name + "] preserved").c_str());
    }

    std::error_code ec;
    std::filesystem::remove(tmp, ec);
}

}  // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    std::cout << std::unitbuf;
    std::cout << "== #983 Runtime canonical load chain regression ==\n";
    canonicalSuccessCase();
    referencePumpCase();
    s0MonitorModelCase();
    s0MqttBindingCase();
    s0RuntimePackageCase();
    s0DisconnectReconnectCase();
    s0PackageAdmissionCase();
    s0MqttIngestCase();
    s0TrialBundleMonitorCase();
    s0RuntimeLinkCase();
    legacyCases();
    unsupportedVersionCase();
    invalidCanonicalCase();
    canonicalValidationFailureCase();
    notAProjectCase();
    ioFailureCase();
    emptyFileCase();
    legacyFallbackMechanicallyAbsent();
    runtimeProjectLoaderCase();
    pumpStationCanonicalSampleCase();
    canonicalRoundTripFidelityCase();

    std::cout << "checks=" << g_checks << " failures=" << g_failures << "\n";
    if (g_failures != 0) {
        std::cout << "RESULT: FAILED\n";
        return 1;
    }
    std::cout << "RESULT: PASSED\n";
    return 0;
}
