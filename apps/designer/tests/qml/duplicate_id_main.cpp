// #1177 缺陷回归：画布「再制（Ctrl+D）」在删除图元后不得生成重复 objectId。
// 复现：再制一个图元生成首个 wN id 并保留 → 删除另一个图元使数组长度缩小 →
// 再制该 wN 图元；修复前按数组长度生成 "wN" 会与现存 wN 碰撞，破坏 objectId 唯一性
// （选中与逐对象 Binding 存储依赖此契约）。修复后走单调唯一 id 生成器，永不碰撞。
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
    auto allIdsUnique = [canvas]() -> bool {
        const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
        QStringList ids;
        for (const QVariant& w : ws) ids.append(w.toMap().value(QStringLiteral("id")).toString());
        for (int i = 0; i < ids.size(); ++i)
            for (int j = i + 1; j < ids.size(); ++j)
                if (ids.at(i) == ids.at(j)) return false;
        return true;
    };

    const int baseCount = canvas->property("canvasWidgets").value<QVariantList>().size();
    check(baseCount >= 2, QStringLiteral("sample has >=2 widgets to exercise duplicate/delete: %1").arg(baseCount));

    // 1) 选一个非 metric-pressure 图元再制（生成首个 wN id 并保留）。
    QVariantList pre = canvas->property("canvasWidgets").value<QVariantList>();
    QString victim;
    for (const QVariant& w : pre)
        if (w.toMap().value(QStringLiteral("id")).toString() != QStringLiteral("metric-pressure")) {
            victim = w.toMap().value(QStringLiteral("id")).toString(); break;
        }
    canvas->setProperty("selectedWidgetIndex", QVariant(idxOfId(victim)));
    QMetaObject::invokeMethod(canvas, "duplicateSelectedWidget");
    QTest::qWait(20);
    check(allIdsUnique(), QStringLiteral("after first duplicate ids unique"));
    QVariantList mid = canvas->property("canvasWidgets").value<QVariantList>();
    QString dupId;
    for (const QVariant& w : mid)
        if (w.toMap().value(QStringLiteral("id")).toString().startsWith(QStringLiteral("w"))) {
            dupId = w.toMap().value(QStringLiteral("id")).toString(); break;
        }
    check(!dupId.isEmpty(), QStringLiteral("first duplicate produced a wN id: %1").arg(dupId));

    // 2) 再选另一个非 metric-pressure、非 wN 图元并删除，使数组长度缩小。
    QString del;
    for (const QVariant& w : mid) {
        const QString id = w.toMap().value(QStringLiteral("id")).toString();
        if (id != QStringLiteral("metric-pressure") && !id.startsWith(QStringLiteral("w"))) { del = id; break; }
    }
    check(!del.isEmpty(), QStringLiteral("found a second non-metric widget to delete"));
    canvas->setProperty("selectedWidgetIndex", QVariant(idxOfId(del)));
    QMetaObject::invokeMethod(canvas, "removeSelectedWidget");
    QTest::qWait(20);

    // 3) 再制第 1 步生成的 wN 图元：修复前按数组长度生成 id 会与现存 wN 碰撞。
    canvas->setProperty("selectedWidgetIndex", QVariant(idxOfId(dupId)));
    QMetaObject::invokeMethod(canvas, "duplicateSelectedWidget");
    QTest::qWait(20);
    check(allIdsUnique(), QStringLiteral("duplicate-after-delete yields unique objectIds"));

    // 4) 多次连续再制也必须保持唯一（长度法在每次删除后都会与历史 wN 碰撞）。
    for (int k = 0; k < 3; ++k) {
        const QVariantList ws2 = canvas->property("canvasWidgets").value<QVariantList>();
        QString anyId;
        for (const QVariant& w : ws2) {
            const QString id = w.toMap().value(QStringLiteral("id")).toString();
            if (!id.startsWith(QStringLiteral("w")) && id != QStringLiteral("metric-pressure")) { anyId = id; break; }
        }
        if (anyId.isEmpty()) break;
        canvas->setProperty("selectedWidgetIndex", QVariant(idxOfId(anyId)));
        QMetaObject::invokeMethod(canvas, "duplicateSelectedWidget");
        QTest::qWait(10);
        check(allIdsUnique(), QStringLiteral("iterative duplicate %1 keeps ids unique").arg(k + 1));
    }

    std::printf(g_failures == 0 ? "DUPLICATE-ID PASS\n" : "DUPLICATE-ID FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
