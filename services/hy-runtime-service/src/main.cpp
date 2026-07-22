// hy-runtime-service —— 无界面 Runtime 服务进程（硬 seam 装配样例）
//
// 设计约束（见 architecture-blueprint/T4-runtime-service-hard-seam.md）：
//   - 仅依赖 Qt6::Core（HEADLESS）：禁止链接 Qt6::Gui / Quick / Qml / Widgets。
//   - 直接装入工程 JSON 的 deviceModel 段 → DeviceModel* → HeadlessRuntimeManager。
//   - 不依赖 HuayanShared / qt-shared（其经 actionexecutor.cpp 引入 Qt6::Gui）。
//   - 事件循环由 QCoreApplication 提供（驱动 QTimer 周期事件与 QObject 信号）。
//
// 与 apps/runtime 的关系：二者共用同一套 IEC 61499 引擎
// （huayan_iec61499_model）与同一套 headless 编排层（hy_iec61499_runtime），
// 仅部署面不同（UI app vs 无界面 service）。此为 ADR-002 / ADR-009 的硬 seam。

#include <QCoreApplication>
#include <QCommandLineParser>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>
#include <QTimer>

#include "runtime/HeadlessRuntimeManager.h"
#include "DeviceModel.h"
#include "Serializer.h"

// 块类型注册表（AIBlock/AOBlock/...）必须被链接器纳入，否则反序列化后
// qobject_cast<BasicFunctionBlock*> 全部失败。apps/runtime 亦显式调用之。
extern void forceLinkBlockRegistryInit();

int main(int argc, char *argv[])
{
    QCoreApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("Huayan Runtime Service"));
    app.setApplicationVersion(QStringLiteral("0.1.0"));

    QCommandLineParser parser;
    parser.setApplicationDescription(QStringLiteral("Huayan headless IEC 61499 runtime service"));
    parser.addHelpOption();
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("project"),
        QStringLiteral("Load a Huayan project JSON file and start its device model."),
        QStringLiteral("file")));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("cycle-ms"),
        QStringLiteral("Cycle event interval in milliseconds (0 disables)."),
        QStringLiteral("ms"),
        QStringLiteral("100")));
    parser.addOption(QCommandLineOption(
        QStringList() << QStringLiteral("run-for-ms"),
        QStringLiteral("Auto-stop after N milliseconds (0 = run until interrupted). Useful for smoke tests."),
        QStringLiteral("ms"),
        QStringLiteral("0")));
    parser.process(app);

    forceLinkBlockRegistryInit();

    HeadlessRuntimeManager mgr;
    bool loaded = false;

    if (parser.isSet(QStringLiteral("project"))) {
        const QString path = parser.value(QStringLiteral("project"));
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly)) {
            qCritical().noquote() << "hy-runtime-service: cannot open project file:" << path;
            return 1;
        }
        const QJsonDocument doc = QJsonDocument::fromJson(file.readAll());
        const QJsonObject root = doc.object();
        const QJsonObject deviceModelObj = root.value(QStringLiteral("deviceModel")).toObject();
        if (deviceModelObj.isEmpty()) {
            qWarning().noquote() << "hy-runtime-service: project has no deviceModel; starting empty runtime.";
        } else {
            DeviceModel *model = Serializer::deserialize(QJsonDocument(deviceModelObj), nullptr);
            if (!model) {
                qCritical().noquote() << "hy-runtime-service: failed to deserialize DeviceModel from" << path;
                return 1;
            }
            if (!mgr.loadFromDeviceModel(model)) {
                qCritical().noquote() << "hy-runtime-service: failed to load DeviceModel into runtime manager";
                return 1;
            }
            loaded = true;
        }
    } else {
        qInfo().noquote() << "hy-runtime-service: no --project given; starting without a device model.";
    }

    if (loaded) {
        const int cycleMs = parser.value(QStringLiteral("cycle-ms")).toInt();
        mgr.setCycleInterval(cycleMs > 0 ? cycleMs : 100);
        mgr.start();
        qInfo().noquote() << "hy-runtime-service: IEC 61499 runtime started; basic function blocks ="
                          << mgr.blockCount();
    }

    // 优雅退出：停止周期事件与引擎
    QObject::connect(&app, &QCoreApplication::aboutToQuit, [&mgr]() {
        mgr.stop();
        qInfo().noquote() << "hy-runtime-service: runtime stopped, shutting down.";
    });

    // 可选的有界运行（smoke test 用）
    const int runForMs = parser.value(QStringLiteral("run-for-ms")).toInt();
    if (runForMs > 0) {
        QTimer::singleShot(runForMs, &app, &QCoreApplication::quit);
    }

    return app.exec();
}
