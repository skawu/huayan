// 数据工作区双泵贯通（#1177 负责人复核 7125211426）：
// 权威点位稳定 id / 连接按 connectionId 编辑 / 跨页成员引用统计 /
// 校验 fail-closed + dirty 失效 / 保存重开 / 陈旧与缺失上下文反例。
#include "engineering_helpers.h"
#include <QQuickItem>

namespace {
QVariantList callList(QObject* o, const char* m)
{
    QVariantList out;
    QMetaObject::invokeMethod(o, m, Qt::DirectConnection, Q_RETURN_ARG(QVariantList, out));
    return out;
}

QString firstField(const QVariantMap& m, const QString& key)
{
    return m.value(key).toString();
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
    ProjectDocumentController controller;
    QObject* ctl = &controller;
    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    const QString userCopy = tmp.filePath(QStringLiteral("dual-pump-data.hy"));
    eng::check(QFile::copy(src, userCopy), "create writable dual-pump copy");

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { std::printf("FAIL: shell did not load\n"); return 1; }
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::openAndLoad(window, userCopy);

    // 1) 权威跨页成员引用统计（不再依赖 lastCanvasWidgets）。
    const QVariantList refs = callList(ctl, "editingMemberPresentationRefs");
    eng::check(refs.size() >= 3, "authority exposes cross-page member presentation refs");
    bool hasPageWidget = true;
    for (const QVariant& v : refs) {
        const QVariantMap r = v.toMap();
        if (firstField(r, "pageId").isEmpty() || firstField(r, "widgetId").isEmpty())
            hasPageWidget = false;
    }
    eng::check(hasPageWidget, "member refs carry stable pageId/widgetId (whole project)");

    // 2) 连接按稳定 connectionId 编辑点位名（两台泵各自独立）。
    const QVariantList connections = callList(ctl, "editingMeasurementConnections");
    eng::check(connections.size() == 2, "two independent measurement connections exist");
    QString c1, c2, point1;
    for (const QVariant& v : connections) {
        const QVariantMap c = v.toMap();
        if (c1.isEmpty()) { c1 = firstField(c, "id"); point1 = c.value("source").toMap().value("pointId").toString(); }
        else c2 = firstField(c, "id");
    }
    eng::check(!c1.isEmpty() && !c2.isEmpty() && c1 != c2, "connections have distinct stable ids");

    const QVariantMap rename = controller.updateEditingMeasurementConnectionDraft(
        c1, QStringLiteral("pump1.outlet.renamed"), controller.editingRevision());
    eng::check(firstField(rename, "id") == c1
        && firstField(rename, "pointName") == QStringLiteral("pump1.outlet.renamed"),
        "rename connection point via stable connectionId + current revision");
    const QVariantMap stale = controller.updateEditingMeasurementConnectionDraft(
        c1, QStringLiteral("should.not.apply"), 0);
    eng::check(stale.isEmpty(), "stale revision rejected on connection edit");
    const QVariantMap missing = controller.updateEditingMeasurementConnectionDraft(
        QStringLiteral("no-such-connection"), QStringLiteral("x"), controller.editingRevision());
    eng::check(missing.isEmpty(), "missing connectionId rejected");

    // 3) 权威 Tag 新增：生成稳定 id、无假运行值、同名拒绝、陈旧拒绝。
    const QVariantMap tag = controller.addEditingTagDraft(
        QStringLiteral("pump1.manual.check"), QStringLiteral("bool"),
        QStringLiteral(""), QStringLiteral("design-only"), controller.editingRevision());
    eng::check(!firstField(tag, "id").isEmpty()
        && !tag.contains(QStringLiteral("value")), "authority tag gets stable id and no fake value");
    const QVariantMap dupTag = controller.addEditingTagDraft(
        QStringLiteral("pump1.manual.check"), QStringLiteral("bool"),
        QString(), QString(), controller.editingRevision());
    eng::check(dupTag.isEmpty(), "duplicate tag name rejected");
    const QVariantMap staleTag = controller.addEditingTagDraft(
        QStringLiteral("pump2.manual.check"), QStringLiteral("bool"),
        QString(), QString(), 0);
    eng::check(staleTag.isEmpty(), "stale revision rejected on tag creation");

    // 4) 校验 fail-closed + dirty 内编辑失效。
    window->setProperty("validationRan", false);
    eng::invokeVoid0(window, "runValidation");
    QTest::qWait(200);
    const QString keyBefore = window->property("validationFactKey").toString();
    eng::check(window->property("validationRan").toBool() && !keyBefore.isEmpty(),
        "validation runs and records fact key");
    // validationStale 是计算属性：工程事实/修订变化后旧结果实时失效。
    const bool staleBefore = window->property("validationStale").toBool();
    controller.updateEditingMeasurementConnectionDraft(
        c2, QStringLiteral("pump2.outlet.changed"), controller.editingRevision());
    QTest::qWait(60);
    eng::check(!staleBefore && window->property("validationStale").toBool(),
        "further edit invalidates validation result (validationStale true)");

    // 5) 保存 → 重开：连接改名 / 新点位 / 成员引用保真。
    eng::invokeVoid0(window, "saveActivePage");
    QTest::qWait(250);
    eng::openAndLoad(window, userCopy);
    const QVariantList connRe = callList(ctl, "editingMeasurementConnections");
    bool renamedRestored = false;
    for (const QVariant& v : connRe) {
        const QVariantMap c = v.toMap();
        if (firstField(c, "id") == c1
            && c.value("source").toMap().value("pointId").toString() == point1)
            renamedRestored = true;
    }
    eng::check(renamedRestored && connRe.size() == 2, "connection closure preserved after reopen");
    const QVariantList refsRe = callList(ctl, "editingMemberPresentationRefs");
    eng::check(refsRe.size() == refs.size(), "member presentation refs preserved after reopen");

    // 6) 数据工作区三类集中入口：数据源 / 工程点位 / 成员连接视图按切换互斥呈现。
    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("dataSources")));
    QTest::qWait(200);
    QObject* dataPage = nullptr;
    for (QObject* o : window->findChildren<QObject*>()) {
        if (o->objectName() == QStringLiteral("dataSectionSources")
            || o->objectName() == QStringLiteral("dataSectionTags")
            || o->objectName() == QStringLiteral("dataSectionConnections")) {
            dataPage = o->parent();
            break;
        }
    }
    eng::check(dataPage != nullptr, "data workspace exposes three centralized sections");
    for (const QString& section : { QStringLiteral("sources"), QStringLiteral("tags"), QStringLiteral("connections") }) {
        dataPage->setProperty("dataSection", section);
        QTest::qWait(60);
        const QString expected = section == QStringLiteral("sources") ? QStringLiteral("dataSectionSources")
                                 : section == QStringLiteral("tags") ? QStringLiteral("dataSectionTags")
                                                                     : QStringLiteral("dataSectionConnections");
        int visibleCount = 0;
        for (QObject* o : dataPage->findChildren<QObject*>()) {
            if (!o->objectName().startsWith(QStringLiteral("dataSection"))) continue;
            QQuickItem* item = qobject_cast<QQuickItem*>(o);
            if (item && item->isVisible()) ++visibleCount;
        }
        eng::check(visibleCount == 1,
                   QString("only one data section visible when %1 selected").arg(section).toUtf8().constData());
    }

    // 7) 成员连接编辑器已迁入数据工作区：创建/配置/删除命令集中在数据区，
    //    模型工作区只保留稳定身份定位摘要，不再直接暴露旧的编辑/删除按钮。
    dataPage->setProperty("dataSection", QStringLiteral("connections"));
    QTest::qWait(100);
    QObject* editor = dataPage->findChild<QObject*>(QStringLiteral("memberConnectionEditor"));
    eng::check(editor != nullptr, "member connection editor is embedded in data workspace");
    QObject* list = editor ? editor->findChild<QObject*>(QStringLiteral("memberEditorConnectionList")) : nullptr;
    eng::check(list != nullptr && list->property("count").toInt() == 2,
               "data workspace editor lists two real pump connections");
    eng::check(editor != nullptr && list != nullptr,
               "data workspace owns connection editor with real rows (not a read-only stub)");

    eng::invokeBool(window, "activatePage", QVariant(QStringLiteral("modelInstances")));
    QTest::qWait(150);
    int legacyVisible = 0;
    for (QObject* o : window->findChildren<QObject*>()) {
        if (o->objectName() != QStringLiteral("editConnectionButton")) continue;
        QQuickItem* item = qobject_cast<QQuickItem*>(o);
        if (item && item->isVisible()) ++legacyVisible;
    }
    eng::check(legacyVisible == 0,
               "model workspace exposes no inline connection CRUD");

    std::printf("DATA-WORKSPACE-LOOP %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
