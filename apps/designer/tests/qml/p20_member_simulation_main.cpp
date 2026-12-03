// S2 P20 真实页面证据：生产 Shell 注入解析后的成员表现引用，同点位共享模拟样本键。
#include "engineering_helpers.h"

#include <QGuiApplication>
#include <QMetaObject>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTest>
#include <QTemporaryDir>
#include <QVariantList>
#include <QVariantMap>
#include <QSet>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
QQuickItem* visibleItemNamed(QQuickItem* root, const QString& name)
{
    if (!root || !root->isVisible()) return nullptr;
    if (root->objectName() == name && root->width() > 1 && root->height() > 1) return root;
    for (auto* child : root->childItems()) {
        if (auto* found = visibleItemNamed(child, name)) return found;
    }
    return nullptr;
}
QVariantList callRows(QObject* page)
{
    QVariant result;
    QMetaObject::invokeMethod(page, "bindingRows", Qt::DirectConnection,
        Q_RETURN_ARG(QVariant, result));
    return result.toList();
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QTemporaryDir tmp;
    const QString source = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString userCopy = tmp.filePath(QStringLiteral("dual-pump-p20.hy"));
    eng::check(QFile::copy(source, userCopy), "writable dual-pump fixture for P20");

    ProjectDocumentController controller;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { eng::check(false, "production shell loaded"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::openAndLoad(window, userCopy);

    const QVariantMap preview = window->property("workbench").toMap()
        .value(QStringLiteral("preview")).toMap();
    // 资格还要求已执行校验；这里验证本轮修复的核心：成员引用计入绑定计数。
    eng::check(preview.value(QStringLiteral("bindingCount")).toInt() == 3,
        "member presentation refs count toward preview binding count");

    QMetaObject::invokeMethod(window, "activatePage",
        Q_ARG(QVariant, QVariant(QStringLiteral("preview"))));
    QTest::qWait(700);
    auto* host = window->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* page = host ? host->property("item").value<QObject*>() : nullptr;
    eng::check(page != nullptr, "production P20 page is loaded");

    const QVariantList refs = page ? page->property("memberPresentationRefs").toList() : QVariantList();
    eng::check(refs.size() == 3, "P20 receives three resolved member refs from the Shell");
    QSet<QString> pointIds;
    bool resolved = !refs.isEmpty();
    for (const QVariant& v : refs) {
        const QString pointId = v.toMap().value(QStringLiteral("pointId")).toString();
        if (pointId.isEmpty()) resolved = false;
        pointIds.insert(pointId);
    }
    eng::check(resolved && pointIds.size() == 2,
        "every resolved ref carries pointId; two distinct points in the dual-pump fixture");

    const QVariantList rows = page ? callRows(page) : QVariantList();
    int memberRows = 0;
    QSet<QString> memberKeys;
    for (const QVariant& v : rows) {
        const QString key = v.toMap().value(QStringLiteral("key")).toString();
        if (key.startsWith(QStringLiteral("point::"))) {
            ++memberRows;
            memberKeys.insert(key);
        }
    }
    eng::check(memberRows == 3 && memberKeys.size() == 2,
        "simulation rows share one sample key per point across both widgets");

    // 生产门禁：未通过 P19 校验时启动控制不可用，不能绕过校验进入模拟。
    auto* startButton = visibleItemNamed(window->contentItem(),
        QStringLiteral("previewSimulationStartButton"));
    eng::check(startButton && startButton->isVisible()
            && !startButton->property("enabled").toBool(),
        "production simulation start is visible but gated before validation");
    int propertiesWithValue = 0;
    for (const QVariant& v : refs) {
        const QVariantMap ref = v.toMap();
        const QString widgetId = ref.value(QStringLiteral("widgetId")).toString();
        const QString target = ref.value(QStringLiteral("targetProperty")).toString();
        if (widgetId.isEmpty() || target.isEmpty()) continue;
        QVariant result;
        QMetaObject::invokeMethod(page, "simulatedComponentProperties", Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, result),
            Q_ARG(QVariant, QVariant(QVariantMap{{QStringLiteral("id"), widgetId}})));
        if (result.toMap().value(target).isValid()) ++propertiesWithValue;
    }
    eng::check(propertiesWithValue == refs.size(),
        "every member presentation ref reads a valid simulated property value");

    // 工程切换/重开后 Shell 投影必须重新解析，不残留旧工程的引用。
    eng::openAndLoad(window, userCopy);
    QTest::qWait(500);
    const QVariantList refsAfterReopen = window->property("memberPresentationRefs").toList();
    eng::check(refsAfterReopen.size() == 3,
        "reopening the project leaves exactly three resolved refs, no residue");

    std::printf(eng::g_failures == 0 ? "P20-MEMBER-SIM PASS\n" : "P20-MEMBER-SIM FAIL (%d)\n",
                eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
