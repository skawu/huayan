// #33 Runtime QML resource/import 回归：真实 qrc 树上的组件导入解析验证。
//
// 缺陷本质（#33）：`apps/runtime/qml/components/common/*.qml` 以
// `../../../../common/qml/components/<tree>` 引用 shared 组件，但从 qrc 的
// Runtime 位置解析得到 `/common/qml/components/<tree>`；而仓库 `resources.qrc`
// 把这些文件注册在 `/apps/common/qml/components/<tree>`。因此该相对 import
// 在 qrc 树中**不存在**，Runtime shell 无法构造。
//
// 本回归在**官方 Qt 6.8 Kit** 下、对**同一 `resources.qrc` 树**做确定性验证：
//   1. shared 组件在 qrc 中的注册别名正确（`/apps/common/...`）；
//   2. 每个被修 Runtime 组件都能从 qrc 编译就绪（import 可解析）；
//   3. shell 根文件的存在性与 import 字符串不再含错误的 shared 路径。
//
// 说明（诚实边界）：完整 `HyRuntimeApp.qml` 的**实例化**依赖 main.cpp 注册的
// 11 个 C++ context property 与 mock/static tag service 类型，这些经
// `MqttDataBridge` 依赖仓库中尚不存在的 paho.mqtt.cpp C++ wrapper（#1187 域）。
// 因此本测试不做完整 shell 实例化，只做**导入/资源映射**这一缺陷类的确定性验证，
// 并在下方以显式断言记录该边界（不伪装成已通过完整 smoke）。
//
// 只读断言，不改产品行为。

#include <QCoreApplication>
#include <QFile>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QStringList>
#include <QUrl>

#include <cstdio>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what)
{
    std::cout << "  [" << (cond ? "PASS" : "FAIL") << "] " << what << "\n";
    std::cout.flush();
    if (!cond) ++g_failures;
}

QString errorsToString(const QList<QQmlError>& errors)
{
    QStringList parts;
    for (const QQmlError& e : errors)
        parts << e.toString();
    return parts.join(QStringLiteral(" | "));
}

}  // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    std::cout << "== #33 Runtime qrc import/resource regression ==\n";

    // ── 证据 1：qrc 注册别名正确（缺陷的根因面）──
    check(QFile::exists(QStringLiteral(
              ":/apps/common/qml/components/display/HyPageHeader.qml")),
          "shared tree registered at /apps/common/qml/components/display");
    check(!QFile::exists(QStringLiteral(
              ":/common/qml/components/display/HyPageHeader.qml")),
          "no /common/qml/components/display alias (confirms root cause)");
    check(QFile::exists(QStringLiteral(":/apps/runtime/qml/app/HyRuntimeApp.qml")),
          "shell entry qrc:/apps/runtime/qml/app/HyRuntimeApp.qml exists");
    check(QFile::exists(QStringLiteral(
              ":/apps/runtime/qml/components/common/HyPageHeader.qml")),
          "runtime HyPageHeader registered at apps/runtime/qml/components/common");
    // qrc 与文件系统**同一约定**（`/apps/...`）：旧的 `/runtime/...` 别名不得再存在，
    // 否则又会出现"qrc 与 fs 各一套路径"的双约定（本测试即为其回归门禁）。
    check(!QFile::exists(QStringLiteral(":/runtime/qml/app/HyRuntimeApp.qml")),
          "no legacy /runtime/qml alias (single qrc<->fs convention)");

    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    // ── 证据 2：每个被修组件都能从 qrc 编译就绪（import 可解析）──
    // 这些正是本提交修复的 14 个组件（shared 组件导入面）。
    const char* kFixedComponents[] = {
        "qrc:/apps/runtime/qml/components/common/HyPageHeader.qml",
        "qrc:/apps/runtime/qml/components/common/HyLabeledValue.qml",
        "qrc:/apps/runtime/qml/components/common/HyMetricCard.qml",
        "qrc:/apps/runtime/qml/components/common/HySummaryStrip.qml",
        "qrc:/apps/runtime/qml/components/common/HyPanelSurface.qml",
        "qrc:/apps/runtime/qml/components/common/HyStatusCard.qml",
        "qrc:/apps/runtime/qml/components/common/HyStatusLight.qml",
        "qrc:/apps/runtime/qml/components/common/HyAlarmTable.qml",
        "qrc:/apps/runtime/qml/components/common/HyActionEntry.qml",
        "qrc:/apps/runtime/qml/components/process/HyIndustrialConveyorSegment.qml",
        "qrc:/apps/runtime/qml/components/process/HyIndustrialEquipmentBlock.qml",
        "qrc:/apps/runtime/qml/components/process/HyIndustrialFlowConnector.qml",
        "qrc:/apps/runtime/qml/components/process/HyIndustrialSiloUnit.qml",
        "qrc:/apps/runtime/qml/components/video/HyIndustrialVideoTile.qml",
    };

    for (const char* path : kFixedComponents) {
        const QString urlStr = QString::fromLatin1(path);          // qrc:/...
        const QString fsPath = QStringLiteral(":")
            + urlStr.mid(4);                                        // :/...
        if (!QFile::exists(fsPath)) {
            check(false, std::string("missing in qrc: ") + path);
            continue;
        }
        QQmlComponent comp(&engine, QUrl(urlStr));
        const bool ready = comp.isReady();
        check(ready, std::string("imports resolve: ") + path);
        if (!ready) {
            std::cout << "     " << errorsToString(comp.errors()).toStdString()
                      << "\n";
            std::cout.flush();
        }
    }

    // ── 证据 3：shared display 组件本身可从 qrc 路径编译（修复的落点）──
    {
        QQmlComponent comp(&engine, QUrl(QStringLiteral(
            "qrc:/apps/common/qml/components/display/HyPageHeader.qml")));
        check(comp.isReady(),
              "shared display HyPageHeader compiles via /apps/common qrc path");
    }

    // ── 证据 4：shell 根文件已**越过** qrc import 失败（Owner 验收第 2 条）──
    // 编译 HyRuntimeApp.qml 并检查其错误集合：
    //   - 该文件引用的 shared 组件（已修 import）若解析失败，会报
    //     "no such directory" / "is not a type" 指向 components/*；
    //   - 越过 import 阶段后，剩余错误应只与 **运行期 C++ 上下文**（context
    //     property / 注册类型）或普通属性绑定有关，而非 qrc 资源路径。
    // 因此断言：不得存在指向 Runtime/修后路径的 "no such directory" 错误。
    {
        QQmlComponent shellComp(&engine, QUrl(QStringLiteral(
            "qrc:/apps/runtime/qml/app/HyRuntimeApp.qml")));
        const QString errs = errorsToString(shellComp.errors());

        const bool hasNoSuchDir =
            errs.contains(QStringLiteral("no such directory"),
                          Qt::CaseInsensitive);
        check(!hasNoSuchDir,
              "HyRuntimeApp.qml has no 'no such directory' qrc import error"
              + (hasNoSuchDir ? (" -> " + errs.toStdString()) : std::string()));

        // 缺陷特征文本：修复前的原始错误包含该 shared 路径片段。
        const bool hasBrokenSharedPath =
            errs.contains(QStringLiteral("common/qml/components"));
        check(!hasBrokenSharedPath,
              "HyRuntimeApp.qml reports no missing common/qml/components path"
              + (hasBrokenSharedPath ? (" -> " + errs.toStdString())
                                     : std::string()));

        std::cout << "  [INFO] shell compile status="
                  << (shellComp.isReady() ? "Ready" : "Error (non-import)")
                  << "\n";
        std::cout.flush();
    }

    // ── 证据 5：R26/R27/R28 源码契约（防止诊断/假值回流）──
    {
        auto readQrc = [](const char* path) -> QString {
            QFile file(QString::fromLatin1(path));
            if (!file.open(QIODevice::ReadOnly | QIODevice::Text))
                return QString();
            return QString::fromUtf8(file.readAll());
        };
        const QString pump = readQrc(
            ":/apps/common/qml/components/equipment/HyPump.qml");
        check(!pump.contains(QStringLiteral("text: root.flowRate.toFixed"))
                  && pump.contains(QStringLiteral("__valueText"))
                  && pump.contains(QStringLiteral("boundProperties")),
              "pump display uses binding-aware value text, not unconditional design defaults");
        const QString runtimeWindow = readQrc(
            ":/apps/runtime/qml/app/HyRuntimeWindow.qml");
        check(!runtimeWindow.contains(QStringLiteral("tagName: \"temperature\""))
                  && runtimeWindow.contains(QStringLiteral("runtimeConnectionSettingsButton"))
                  && runtimeWindow.contains(QStringLiteral("runtimeConnectionSettingsDialog"))
                  && runtimeWindow.contains(QStringLiteral("selectedDiagnosticTag")),
              "runtime diagnostics are on-demand and broker settings remain reachable");
        const QString runtimeApp = readQrc(
            ":/apps/runtime/qml/app/HyRuntimeApp.qml");
        check(runtimeApp.contains(QStringLiteral(
                  "width: Math.min(1920, Math.max(1366, Screen.width))"))
                  && runtimeApp.contains(QStringLiteral(
                      "height: Math.min(1080, Math.max(768, Screen.height))")),
              "runtime normal startup follows screen size, not a fixed screenshot size");
    }

    // ── 证据 6：显式记录完整 shell 实例化的诚实边界 ──
    // 不做 HyRuntimeApp.qml 的**实例化**：它需要 main.cpp 的 11 个 C++ context
    // property + MockTagService/StaticTagService 注册 + flowRuntime 等，其构建链
    // 依赖仓库中缺失的 paho.mqtt.cpp（#1187 域）。此处以 NOTE 记录，
    // 不产生伪造的 PASS。
    std::cout << "  [NOTE] full HyRuntimeApp instantiation NOT-RUN: requires\n"
                 "         main.cpp C++ context properties (11) + registered\n"
                 "         tag-service types; its build chain needs the absent\n"
                 "         paho.mqtt.cpp wrapper (#1187 domain).\n";
    std::cout.flush();

    std::cout << (g_failures == 0 ? "ALL PASS" : "FAILURES") << ": "
              << g_failures << " failure(s)\n";
    std::cout.flush();
    return g_failures == 0 ? 0 : 1;
}
