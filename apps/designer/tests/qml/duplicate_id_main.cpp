// #1177 缺陷回归：画布「再制（Ctrl+D）」在删除图元后不得生成重复 objectId。
// 复现：再制一个图元并保留新身份 → 删除另一个图元使数量缩小 → 再制新图元。
// 正式 Controller 分配稳定 canonical UUID；不能按数组长度生成或依赖旧 wN 显示形式。
// 仅驱动真实画布（QML）逻辑，不依赖真实桌面；不调用内部函数，纯 UI 动作级。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QObject>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QMetaObject>
#include <QTest>
#include <QStandardPaths>
#include <QFile>
#include <QSet>
#include <QUuid>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
int g_failures = 0;
void check(bool ok, const QString& msg)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
    if (!ok) ++g_failures;
}
QObject* findCanvas(QObject* root)
{
    if (!root) return nullptr;
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    return loader->property("item").value<QObject*>();
}
}

int main(int argc, char** argv)
{
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("DUPLICATE-ID start\n"); fflush(stdout);
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    std::printf("DUPLICATE-ID app constructed\n"); fflush(stdout);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    // 安全用户副本（与产品 welcome「样例」同源：保存只写副本，安装样例 SHA 不变）。
    const QString userCopy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-duplicateid-usercopy.hy");
    QFile::remove(userCopy);
    check(QFile::copy(src, userCopy), QStringLiteral("create user copy: %1").arg(userCopy));

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("shell root did not load")); return 1; }
    QObject* root = engine.rootObjects().constFirst();
    if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
        check(false, QStringLiteral("root not HyDesignerShell")); return 1;
    }

    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(userCopy)));
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(700);
    QObject* canvas = findCanvas(root);
    check(canvas != nullptr, QStringLiteral("canvas canvas instantiated"));
    check(root->property("projectReady").toBool(), QStringLiteral("openProjectAt(userCopy) loaded project"));

    auto idxOfId = [canvas](const QString& id) -> int {
        const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
        for (int i = 0; i < ws.size(); ++i)
            if (ws.at(i).toMap().value(QStringLiteral("id")).toString() == id) return i;
        return -1;
    };
    auto idsOf = [canvas]() {
        QSet<QString> ids;
        const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
        for (const QVariant& w : ws) ids.insert(w.toMap().value(QStringLiteral("id")).toString());
        return ids;
    };
    auto allIdsUnique = [canvas, &idsOf]() {
        const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
        const QSet<QString> ids = idsOf();
        return !ids.contains(QString()) && ids.size() == ws.size();
    };
    auto duplicate = [&](const QString& id, const QString& label) -> QString {
        const auto before = idsOf();
        const int beforeCount = canvas->property("canvasWidgets").value<QVariantList>().size();
        const int index = idxOfId(id);
        check(index >= 0, label + QStringLiteral(": source exists"));
        if (index < 0) return {};
        canvas->setProperty("selectedWidgetIndex", QVariant(index));
        const bool invoked = QMetaObject::invokeMethod(canvas, "duplicateSelectedWidget");
        QTest::qWait(20);
        const auto after = idsOf();
        const auto added = after - before;
        const QString fresh = added.size() == 1 ? *added.constBegin() : QString();
        check(invoked && canvas->property("canvasWidgets").value<QVariantList>().size() == beforeCount + 1
              && (before - after).isEmpty() && allIdsUnique()
              && !fresh.isEmpty() && !QUuid(fresh).isNull(),
              label + QStringLiteral(": exactly one canonical new ID, previous IDs retained: ") + fresh);
        return fresh;
    };

    const QVariantList pre = canvas->property("canvasWidgets").value<QVariantList>();
    check(pre.size() >= 2, QStringLiteral("sample has >=2 widgets to exercise duplicate/delete: %1").arg(pre.size()));
    QString victim;
    for (const QVariant& w : pre) {
        const QString id = w.toMap().value(QStringLiteral("id")).toString();
        if (!id.isEmpty() && id != QStringLiteral("metric-pressure")) { victim = id; break; }
    }
    const QString dupId = duplicate(victim, QStringLiteral("first duplicate"));

    // 删除另一原图元，必须真正删掉目标且保留首个再制身份。
    QString del;
    for (const QVariant& w : pre) {
        const QString id = w.toMap().value(QStringLiteral("id")).toString();
        if (!id.isEmpty() && id != victim && id != QStringLiteral("metric-pressure")) { del = id; break; }
    }
    check(!del.isEmpty(), QStringLiteral("found a second non-metric widget to delete"));
    if (!del.isEmpty()) {
        const auto before = idsOf();
        canvas->setProperty("selectedWidgetIndex", QVariant(idxOfId(del)));
        const bool invoked = QMetaObject::invokeMethod(canvas, "removeSelectedWidget");
        QTest::qWait(20);
        auto expected = before; expected.remove(del);
        check(invoked && idsOf() == expected && allIdsUnique() && idsOf().contains(dupId),
              QStringLiteral("delete removes exactly selected ID while retaining first duplicate"));
    }
    duplicate(dupId, QStringLiteral("duplicate-after-delete"));
    for (int k = 0; k < 3; ++k)
        duplicate(victim, QStringLiteral("iterative duplicate %1").arg(k + 1));

    std::printf(g_failures == 0 ? "DUPLICATE-ID PASS\n" : "DUPLICATE-ID FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
