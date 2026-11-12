// #1177 ENG-P0 首份真工程闭环：Designer 加载「参考泵」canonical 样例保真回归。
//
// 与运行时 tst_canonical_load.cpp 互补：运行时走 `loadRuntimeProjectFromCanonicalPath`
// 投影；本用例走 **Designer 专属**入口 `ProjectDocumentController::loadProject` →
// `canonicalDocumentToQt`，断言 Designer 控制器加载真实样例时：
//   ① 工程以 canonical-opened 进入（确定性分类，不回落 legacy）；
//   ② 权威 content.presentation 被原样投影（canonicalContent.presentation 字符串），
//      其中 item 级正式 bindingModels 携带 sourceRef 与 **非空的 transformExpression**
//      （如 `value === 1`、`Number(value).toFixed(2)`）—— 这正是 ENG-P0「正式 Binding」
//      的事实，且是 Designer 投影/后续保存可能丢失的回归点；
//   ③ 权威 content.data.tags 含 pressure/flow_rate/motor_status，且
//      motor_status 为数值（int，0=停止/1=运行/2=故障）而非字符串。
//
// 只读断言，不改产品行为；经 Designer 测试树（build.cmd verify）执行。

#include "projectdocumentcontroller.h"
#include "core/metadata/componentmetadata.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QVariantMap>

#include <filesystem>
#include <functional>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what)
{
    if (cond) {
        std::cout << "  [PASS] " << what << "\n";
    } else {
        std::cout << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

// 定位仓库内真实 Designer 导出的 canonical 样例工程（examples/projects）。
std::filesystem::path exampleProject(const std::string& name)
{
    return std::filesystem::path(HUAYAN_DESIGNER_SOURCE_DIR)
           / "../../examples/projects" / name;
}

// 递归收集 presentation 内所有 bindingModels 的 sourceRef / transformExpression。
void collectBindingFacts(const QJsonValue& v, std::vector<std::string>& sourceRefs,
                        std::vector<std::string>& transforms)
{
    if (v.isObject()) {
        const QJsonObject obj = v.toObject();
        if (obj.contains("bindingModels") && obj["bindingModels"].isArray()) {
            for (const QJsonValue& b : obj["bindingModels"].toArray()) {
                const QJsonObject bo = b.toObject();
                const QString sr = bo.value(QStringLiteral("sourceRef")).toString();
                const QString te = bo.value(QStringLiteral("transformExpression")).toString();
                if (!sr.isEmpty())
                    sourceRefs.push_back(sr.toStdString());
                if (!te.isEmpty())
                    transforms.push_back(te.toStdString());
            }
        }
        for (auto it = obj.constBegin(); it != obj.constEnd(); ++it)
            collectBindingFacts(it.value(), sourceRefs, transforms);
    } else if (v.isArray()) {
        for (const QJsonValue& e : v.toArray())
            collectBindingFacts(e, sourceRefs, transforms);
    }
}

bool hasSourceRef(const std::vector<std::string>& refs, const std::string& want)
{
    for (const auto& r : refs)
        if (r == want)
            return true;
    return false;
}

}  // namespace

int main()
{
    std::cout << "== #1177 ENG-P0 Designer pump-sample load fidelity ==\n";

    // 镜像真实 Designer 启动：构造 QCoreApplication 并把内置资产包载入
    // ComponentMetadataRegistry（否则 componentMetadataFor 只返回 C++ 回退注册表，
    // 其中泵的 bindableProperties 为空，会误判参考泵样例绑定为“非规范”）。
    int argc = 1;
    char arg0[] = "pump-sample-fidelity";
    char* argv[] = { arg0, nullptr };
    QCoreApplication app(argc, argv);
    ComponentMetadataRegistry::loadBuiltinAssetCatalog();

    const auto path = exampleProject("pump-station-monitoring-canonical.hy");
    check(std::filesystem::exists(path),
          "pump sample exists at " + path.string());

    ProjectDocumentController controller;
    const QVariantMap out = controller.loadProject(QString::fromStdString(path.string()));
    check(!out.isEmpty(), "controller loads pump sample (non-empty document)");
    check(controller.persistenceState() == QStringLiteral("canonical-opened"),
          "pump sample enters at canonical-opened (no legacy fallback)");

    // ① 权威 content 被原样投影
    const QVariantMap content = out.value(QStringLiteral("canonicalContent")).toMap();
    const QString presentationJson = content.value(QStringLiteral("presentation")).toString();
    const QString dataJson = content.value(QStringLiteral("data")).toString();
    check(!presentationJson.isEmpty(), "canonicalContent.presentation projected verbatim");
    check(!dataJson.isEmpty(), "canonicalContent.data projected verbatim");

    // ② 正式 bindingModels：sourceRef 覆盖三参考泵标签 + 含非空 transformExpression
    std::vector<std::string> sourceRefs;
    std::vector<std::string> transforms;
    collectBindingFacts(QJsonDocument::fromJson(presentationJson.toUtf8()).object(),
                        sourceRefs, transforms);
    check(hasSourceRef(sourceRefs, "pressure"),
          "binding sourceRef 'pressure' present (formal Binding)");
    check(hasSourceRef(sourceRefs, "flow_rate"),
          "binding sourceRef 'flow_rate' present (formal Binding)");
    check(hasSourceRef(sourceRefs, "motor_status"),
          "binding sourceRef 'motor_status' present (formal Binding)");
    check(transforms.size() >= 3,
          "at least 3 formal bindingModels carry a transformExpression");
    bool hasMotorRunning = false;
    bool hasToFixed = false;
    for (const auto& t : transforms) {
        if (t.find("value === 1") != std::string::npos)
            hasMotorRunning = true;
        if (t.find("toFixed") != std::string::npos)
            hasToFixed = true;
    }
    check(hasMotorRunning,
          "motor_status running transform 'value === 1' preserved through Designer load");
    check(hasToFixed,
          "labeled-value transform 'Number(value).toFixed(2)' preserved through Designer load");

    // ③ tags：pressure/flow_rate 双精度、motor_status 数值（int）
    const QJsonObject dataObj = QJsonDocument::fromJson(dataJson.toUtf8()).object();
    const QJsonArray tags = dataObj.value(QStringLiteral("tags")).toArray();
    bool pressureDouble = false, flowDouble = false, motorInt = false;
    for (const QJsonValue& t : tags) {
        const QJsonObject to = t.toObject();
        const QString name = to.value(QStringLiteral("name")).toString();
        const QString dt = to.value(QStringLiteral("dataType")).toString();
        if (name == QStringLiteral("pressure") && dt == QStringLiteral("double"))
            pressureDouble = true;
        if (name == QStringLiteral("flow_rate") && dt == QStringLiteral("double"))
            flowDouble = true;
        if (name == QStringLiteral("motor_status") && dt == QStringLiteral("int"))
            motorInt = true;
    }
    check(pressureDouble, "tag pressure is double");
    check(flowDouble, "tag flow_rate is double");
    check(motorInt, "tag motor_status is int (0=停止/1=运行/2=故障; numeric, MQTT-drivable)");

    // ③b 参考泵样例「真实可用」硬保证：每个图元的正式 binding 的 targetProperty
    // 必须属于该组件类型的规范可绑属性（bindableProperties），否则在运行时因控件
    // 无此属性被 applyBindingValue 静默丢弃（找不到属性即 continue）。这与 #1177
    // 已修的资产默认绑定契约同源——此处锁住「工程自带绑定」同样不指向预览侧/旧名。
    std::function<void(const QJsonValue&)> walkItems = [&](const QJsonValue& v) {
        if (v.isObject()) {
            const QJsonObject o = v.toObject();
            const QString t = o.value(QStringLiteral("type")).toString();
            if (o.contains(QStringLiteral("bindingModels")) && o["bindingModels"].isArray()
                && !t.isEmpty()) {
                const QVariantMap meta = controller.componentMetadataFor(t);
                const QVariantMap bps = meta.value(QStringLiteral("bindableProperties")).toMap();
                const bool metaOk = !bps.isEmpty();
                for (const QJsonValue& b : o["bindingModels"].toArray()) {
                    const QJsonObject bo = b.toObject();
                    const QString tp = bo.value(QStringLiteral("targetProperty")).toString();
                    if (!tp.isEmpty()) {
                        const bool ok = metaOk && bps.contains(tp);
                        check(ok, std::string("参考泵样例绑定 targetProperty '") + tp.toStdString()
                                      + "' on " + t.toStdString()
                                      + "' 是规范可绑属性（运行时可消费，非静默丢弃）");
                    }
                }
            }
            for (auto it = o.constBegin(); it != o.constEnd(); ++it)
                walkItems(it.value());
        } else if (v.isArray()) {
            for (const QJsonValue& e : v.toArray())
                walkItems(e);
        }
    };
    walkItems(QJsonDocument::fromJson(presentationJson.toUtf8()).object());

    // ④ ENG-P0「保存 → 完全退出 → 重开核对」：经 Designer 专属 ordinary-save 路径
    //    （toCanonicalModel + mergeUiEditsIntoCanonicalPresentation）落地后再读回，
    //    断言 item 级正式 bindingModels（含 transformExpression 与 sourceRef）与 tags
    //    仍完整——这是 Designer 持久化 Authority 闭环回归（运行时侧已由 codec 级
    //    canonicalRoundTripFidelityCase 证明；此处锁 Designer 控制器写路径）。
    const QString tmpTarget =
        QDir::tempPath() + QStringLiteral("/huayan_pump_sample_roundtrip.hy");
    QFile::remove(tmpTarget);
    const bool saved = controller.saveProject(tmpTarget, out);
    check(saved, "controller ordinary-saves pump sample (Designer persistence path)");
    if (saved) {
        const QVariantMap reopened = controller.loadProject(tmpTarget);
        const QVariantMap rc = reopened.value(QStringLiteral("canonicalContent")).toMap();
        const QString rp = rc.value(QStringLiteral("presentation")).toString();
        const QString rd = rc.value(QStringLiteral("data")).toString();
        std::vector<std::string> refs2, trans2;
        collectBindingFacts(QJsonDocument::fromJson(rp.toUtf8()).object(),
                            refs2, trans2);
        check(hasSourceRef(refs2, "pressure")
                  && hasSourceRef(refs2, "flow_rate")
                  && hasSourceRef(refs2, "motor_status"),
              "after save->reopen: binding sourceRefs intact (pressure/flow_rate/motor_status)");
        check(trans2.size() >= 3,
              "after save->reopen: >=3 formal bindingModels keep transformExpression");
        bool hasToFixed2 = false, hasMotorRunning2 = false;
        for (const auto& t : trans2) {
            if (t.find("toFixed") != std::string::npos)
                hasToFixed2 = true;
            if (t.find("value === 1") != std::string::npos)
                hasMotorRunning2 = true;
        }
        check(hasToFixed2,
              "after save->reopen: 'Number(value).toFixed(2)' transformExpression preserved");
        check(hasMotorRunning2,
              "after save->reopen: 'value === 1' transformExpression preserved");
        const QJsonObject rdObj = QJsonDocument::fromJson(rd.toUtf8()).object();
        const QJsonArray rTags = rdObj.value(QStringLiteral("tags")).toArray();
        bool motorInt2 = false;
        for (const QJsonValue& t : rTags) {
            const QJsonObject to = t.toObject();
            if (to.value(QStringLiteral("name")).toString() == QStringLiteral("motor_status")
                && to.value(QStringLiteral("dataType")).toString() == QStringLiteral("int"))
                motorInt2 = true;
        }
        check(motorInt2, "after save->reopen: motor_status tag stays int");
        // pump 数据一致性：保存→重开 后 pressure 标签仍携带 quality（pressure.quality 绑定不悬空）。
        bool pressureQ2 = false;
        for (const QJsonValue& t : rTags) {
            const QJsonObject to = t.toObject();
            if (to.value(QStringLiteral("name")).toString() == QStringLiteral("pressure")
                && to.contains(QStringLiteral("quality")))
                pressureQ2 = true;
        }
        check(pressureQ2,
              "after save->reopen: pressure tag keeps 'quality' (pressure.quality binding intact)");
        // ③b 闭环回归：保存→重开后，绑定 targetProperty 仍须为规范可绑属性。
        // 若 Designer 写路径用预览侧/旧词汇重写 targetProperty，落盘 .hy 会在
        // Runtime 因控件无此属性被 applyBindingValue 静默丢弃。复用 walkItems。
        walkItems(QJsonDocument::fromJson(rp.toUtf8()).object());
        QFile::remove(tmpTarget);
    }

    // ④c 数据一致性（设计态）：参考泵「自带绑定」不得悬空——每个 binding 的 sourceRef
    // 必须解析到 data.tags 中真实存在的标签；被绑定 sourcePath(quality/value/...) 的标签
    // 必须暴露该路径。此前 pressure 标签缺失 quality 字段，导致 bm.quality.value 绑定到
    // pressure.quality 悬空、「压力数据质量」恒显 fallback；现锁住 pressure 必须携带 quality。
    {
        const QJsonObject pObj = QJsonDocument::fromJson(presentationJson.toUtf8()).object();
        const QJsonArray dTags = dataObj.value(QStringLiteral("tags")).toArray();
        QStringList tagNames;
        bool pressureHasQuality = false;
        for (const QJsonValue& t : dTags) {
            const QJsonObject to = t.toObject();
            const QString nm = to.value(QStringLiteral("name")).toString();
            tagNames.append(nm);
            if (nm == QStringLiteral("pressure") && to.contains(QStringLiteral("quality")))
                pressureHasQuality = true;
        }
        std::vector<std::string> allRefs, dummy;
        collectBindingFacts(pObj, allRefs, dummy);
        for (const auto& r : allRefs) {
            check(tagNames.contains(QString::fromStdString(r)),
                  std::string("pump binding sourceRef '") + r
                      + "' resolves to a real tag in data.tags");
        }
        check(pressureHasQuality,
              "pump sample: pressure tag carries 'quality' (binding pressure.quality must resolve)");
    }

    std::cout << (g_failures == 0 ? "RESULT: PASSED\n" : "RESULT: FAILED\n");
    return g_failures == 0 ? 0 : 1;
}
