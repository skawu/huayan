// inspector_stale_selection_main.cpp — #1177 G1 回归：选中 A 编辑 → 切到 B/删除 →
// A 的迟到提交（syncLayer）不得写错对象。修复前 syncLayer 按 selectedWidgetIndex 写回，
// 切换选中后迟到提交会把 A 的编辑误写到 B；修复后按稳定 w.id 定位并拒绝已删除对象。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QMetaObject>
#include <QObject>
#include <QVariant>
#include <QVariantMap>
#include <QVariantList>
#include <QJSEngine>
#include <QJSValue>
#include <QTest>
#include <QFile>
#include <QTemporaryDir>
#include <cstdio>

#include "engineering_helpers.h"

namespace {
// 选中画布第 index 个图元并刷新 proxy（等价于鼠标点选）。
void selectIndex(QObject* canvas, int index) {
    canvas->setProperty("selectedWidgetIndex", QVariant(index));
    QMetaObject::invokeMethod(canvas, "applyWidgetSelection", Qt::DirectConnection);
}
// 取当前 selectedItem 的 QJSValue 代理（D-2 的“活的” proxy，挂在画布面板上）。
QJSValue currentProxy(QObject* canvas) {
    return canvas->property("selectedItem").value<QJSValue>();
}
// 改写 proxy.nodeData.properties[value] 为哨兵，并触发其 syncLayer()。
void editAndSync(QJSValue proxy, double sentinel) {
    QJSValue nd = proxy.property("nodeData");
    QJSValue props = nd.property("properties");
    props.setProperty(QStringLiteral("value"), QJSValue(sentinel));
    nd.setProperty(QStringLiteral("properties"), props);
    proxy.setProperty(QStringLiteral("nodeData"), nd);
    QJSValue sync = proxy.property(QStringLiteral("syncLayer"));
    sync.callWithInstance(proxy);
}
// 读画布所有图元（id → componentProperties 快照）。
QVariantMap widgetProps(QObject* window, const QString& id) {
    const QVariantList ws = eng::canvasWidgets(window);
    for (const QVariant& w : ws)
        if (w.toMap().value(QStringLiteral("id")).toString() == id)
            return w.toMap().value(QStringLiteral("componentProperties")).toMap();
    return QVariantMap();
}
QString widgetIdAt(QObject* window, int index) {
    const QVariantList ws = eng::canvasWidgets(window);
    if (index < 0 || index >= ws.size()) return QString();
    return ws.at(index).toMap().value(QStringLiteral("id")).toString();
}
}

int main(int argc, char* argv[])
{
    QTemporaryDir tmp;
    const QByteArray tmpRoot = tmp.path().toLocal8Bit();
    qputenv("APPDATA", tmpRoot);
    qputenv("LOCALAPPDATA", tmpRoot);
    qputenv("USERPROFILE", tmpRoot);
    qputenv("HUAYAN_HOME_DIR", tmpRoot);
    qputenv("HOME", tmpRoot);
    qputenv("XDG_DATA_HOME", tmpRoot + "/data");
    qputenv("XDG_CONFIG_HOME", tmpRoot + "/config");
    qputenv("XDG_CACHE_HOME", tmpRoot + "/cache");

    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    ProjectDocumentController controller;
    QObject::connect(&app, &QGuiApplication::aboutToQuit, &controller, &QObject::deleteLater);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(300);

    // 新建空白工程并进入 canvas，得到可编辑画布（无预设图元）。
    const bool created = QMetaObject::invokeMethod(window, "createAndOpenNewProject", Qt::DirectConnection,
        Q_ARG(QVariant, QVariant(QStringLiteral("G1-陈旧选中回归"))));
    eng::check(created, "create new project");
    eng::activateP11(window);
    QTest::qWait(150);

    QObject* canvas = eng::canvasItem(window);
    eng::check(canvas != nullptr, "canvas canvas instantiated");

    // 添加两个真实图元 A、B（IndustrialMetricCard）。
    QVariantMap info;
    info[QStringLiteral("panelClassHint")] = QStringLiteral("IndustrialMetricCard");
    auto addWidget = [&](const QString& label) -> QString {
        QMetaObject::invokeMethod(canvas, "addCanvasWidget", Qt::DirectConnection,
            Q_ARG(QVariant, QVariant(label)),
            Q_ARG(QVariant, QVariant(200.0)),
            Q_ARG(QVariant, QVariant(160.0)),
            Q_ARG(QVariant, QVariant(QStringLiteral("w-") + label)),
            Q_ARG(QVariant, QVariant(info)));
        QTest::qWait(40);
        return label;
    };
    addWidget(QStringLiteral("A"));
    addWidget(QStringLiteral("B"));
    const QVariantList ws0 = eng::canvasWidgets(window);
    eng::check(ws0.size() == 2, QStringLiteral("two widgets added: n=%1").arg(ws0.size()).toLocal8Bit().constData());
    const QString idA = widgetIdAt(window, 0);
    const QString idB = widgetIdAt(window, 1);
    eng::check(!idA.isEmpty() && !idB.isEmpty() && idA != idB,
        QStringLiteral("distinct stable ids: A=%1 B=%2").arg(idA).arg(idB).toLocal8Bit().constData());

    // ── 正例：选中 A → 编辑 A → 切到 B → A 迟到提交 → B 不得被误写 ──
    selectIndex(canvas, 0);                 // 选中 A
    QJSValue proxyA = currentProxy(canvas); // 捕获 A 的「活」proxy
    eng::check(!proxyA.isNull() && proxyA.isObject(), "proxy A captured");
    const double sentinel = 12345.0;
    selectIndex(canvas, 1);                 // 切到 B（selectedWidgetIndex 变为 B）
    editAndSync(proxyA, sentinel);          // A 的迟到提交，此时选中是 B
    QTest::qWait(20);

    const QVariantMap aAfter = widgetProps(window, idA);
    const QVariantMap bAfter = widgetProps(window, idB);
    const double aVal = aAfter.value(QStringLiteral("value")).toDouble();
    const double bVal = bAfter.value(QStringLiteral("value")).toDouble();
    eng::check(qAbs(aVal - sentinel) < 1e-6,
        QStringLiteral("A received its own late edit: value=%1 expected=%2")
            .arg(aVal).arg(sentinel).toLocal8Bit().constData());
    eng::check(qAbs(bVal - sentinel) > 1e-6,
        QStringLiteral("B NOT corrupted by A's late submit: B.value=%1 (must != %2)")
            .arg(bVal).arg(sentinel).toLocal8Bit().constData());

    // ── 负例：选中 A 编辑 → 删除 A → 切到 B → A 迟到提交必须被拒绝（fail-closed）──
    selectIndex(canvas, 0);                 // 选中 A
    QJSValue proxyA2 = currentProxy(canvas);
    editAndSync(proxyA2, 999.0);            // 先让 A 带一个待提交值
    QMetaObject::invokeMethod(canvas, "removeSelectedWidget", Qt::DirectConnection); // 删除 A
    QTest::qWait(20);
    selectIndex(canvas, 0);                 // 现仅剩 B，选中它
    QJSValue stale = proxyA2;               // 持有已删除 A 的过期 proxy
    QJSValue syncFn = stale.property(QStringLiteral("syncLayer"));
    syncFn.callWithInstance(stale);         // 迟到提交到已不存在的 A
    QTest::qWait(20);

    const QVariantList wsFinal = eng::canvasWidgets(window);
    eng::check(wsFinal.size() == 1 && widgetIdAt(window, 0) == idB,
        QStringLiteral("deleted A stays gone; only B remains: n=%1 top=%2")
            .arg(wsFinal.size()).arg(widgetIdAt(window, 0)).toLocal8Bit().constData());
    const double bFinal = widgetProps(window, idB).value(QStringLiteral("value")).toDouble();
    eng::check(qAbs(bFinal - sentinel) > 1e-6,
        QStringLiteral("stale submit on deleted A did not corrupt B: B.value=%1 (must != %2)")
            .arg(bFinal).arg(sentinel).toLocal8Bit().constData());

    std::printf(eng::g_failures == 0
        ? "INSPECTOR-STALE-SELECTION PASS (late submit targets stable id; deleted proxy rejected)\n"
        : "INSPECTOR-STALE-SELECTION FAIL (%d failures)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
