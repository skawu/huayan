// 首次使用闭环（任务 A-D）offscreen 驱动验证：
// 打开工程落 P04 + 概览真实事实 → 打开默认画面 → 校验结果随事实失效 → 复制画面 → 保存 → 重开 .hy 保真。
// 证据边界：offscreen、真实生产壳 + 真实 ProjectDocumentController；非人工可见 GUI。
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QGuiApplication>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QTimer>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <iostream>

#include "projectdocumentcontroller.h"

namespace {
void spin(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}

bool invoke1(QObject *t, const char *m, const QVariant &a)
{
    return QMetaObject::invokeMethod(t, m, Q_ARG(QVariant, a));
}

bool okStep(bool cond, const QString &name, const QString &detail)
{
    std::printf("%s %s :: %s\n", cond ? "[PASS]" : "[FAIL]",
                name.toUtf8().constData(), detail.toUtf8().constData());
    return cond;
}
} // namespace

int main(int argc, char *argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        std::printf("FAIL: shell did not load\n");
        return 1;
    }
    QObject *root = engine.rootObjects().constFirst();
    if (!root || root->objectName() != QStringLiteral("HyDesignerShell")) {
        std::printf("FAIL: root not HyDesignerShell\n");
        return 1;
    }

    bool all = true;
    const QString src = QStringLiteral(PUMP_SAMPLE_PATH);
    const QString work = QDir::tempPath() + QStringLiteral("/firstuse-copy.hy");
    QFile::remove(work);
    if (!QFile::copy(src, work)) {
        std::printf("FAIL: cannot copy sample project\n");
        return 1;
    }

    // A/B：打开工程落 P04，会话就绪，概览统计来自权威。
    const bool opened = invoke1(root, "openProjectAt", QVariant(work));
    spin(200);
    all &= okStep(opened && root->property("activePageId").toString() == QStringLiteral("P04")
                      && root->property("projectReady").toBool(),
                  "A: open lands on P04 and project ready without canvas",
                  QString("opened=%1 page=%2 ready=%3").arg(opened)
                      .arg(root->property("activePageId").toString())
                      .arg(root->property("projectReady").toBool()));
    const int pages = root->property("overviewPageCount").toInt();
    const int elements = root->property("overviewElementCount").toInt();
    const int tags = root->property("overviewTagCount").toInt();
    const QString entry = root->property("overviewEntryPageId").toString();
    all &= okStep(pages == 1 && elements == 6 && tags == 3 && !entry.isEmpty(),
                  "B: overview facts from ProjectDocument",
                  QString("pages=%1 elements=%2 tags=%3 entry=%4").arg(pages).arg(elements).arg(tags).arg(entry));

    // A.3：从概览打开默认画面 → P11 且默认页。
    invoke1(root, "openCanvasScreen", QVariant(entry));
    spin(300);
    QObject *canvas = root->findChild<QObject *>(QStringLiteral("pageHost"));
    QObject *canvasItem = canvas ? canvas->property("item").value<QObject *>() : nullptr;
    const QString loadedPage = canvasItem
        ? canvasItem->property("pageModel").value<QVariantList>().value(0).toMap()
              .value(QStringLiteral("templateName")).toString()
        : QString();
    all &= okStep(root->property("activePageId").toString() == QStringLiteral("P11")
                      && loadedPage == entry,
                  "A3: open default screen enters P11 on entry page",
                  QString("page=%1 loaded=%2 entry=%3")
                      .arg(root->property("activePageId").toString()).arg(loadedPage).arg(entry));

    // C：校验后结果有效；修改工程事实后自动过期；保存不等于重新验证。
    QMetaObject::invokeMethod(root, "runValidation");
    spin(120);
    const bool ranOk = root->property("validationRan").toBool()
        && !root->property("validationStale").toBool()
        && !root->property("validationTime").toString().isEmpty();
    all &= okStep(ranOk, "C1: validation records fact key and time",
                  QString("ran=%1 stale=%2 time=%3").arg(root->property("validationRan").toBool())
                      .arg(root->property("validationStale").toBool())
                      .arg(root->property("validationTime").toString()));
    QVariantMap tagDef;
    tagDef[QStringLiteral("name")] = QStringLiteral("firstuse.newtag");
    tagDef[QStringLiteral("dataType")] = QStringLiteral("double");
    invoke1(root, "addProjectTag", QVariant(tagDef));
    spin(80);
    all &= okStep(root->property("validationStale").toBool(),
                  "C2: fact edit invalidates validation",
                  QString("stale=%1 dirty=%2").arg(root->property("validationStale").toBool())
                      .arg(root->property("projectDirty").toBool()));
    const bool savedAfterEdit = controller.saveEditingProject(work);
    spin(80);
    all &= okStep(savedAfterEdit && root->property("validationStale").toBool()
                      && root->property("validationRan").toBool(),
                  "C3: save does not re-validate, result stays stale",
                  QString("saved=%1 stale=%2 ran=%3").arg(savedAfterEdit)
                      .arg(root->property("validationStale").toBool())
                      .arg(root->property("validationRan").toBool()));

    // D：复制画面——新 id、图元重分配身份、entry 不变、Binding 来源保留。
    const int revBefore = controller.property("editingRevision").toInt();
    QVariantMap dupPage;
    const bool dupInvoked = QMetaObject::invokeMethod(
        &controller, "duplicateEditingPage", Q_RETURN_ARG(QVariantMap, dupPage),
        Q_ARG(QString, entry), Q_ARG(int, revBefore));
    const QString dupId = dupPage.value(QStringLiteral("id")).toString();
    const QVariantList dupItems = dupPage.value(QStringLiteral("items")).toList();
    all &= okStep(dupInvoked && !dupId.isEmpty() && dupId != entry && dupItems.size() == 6,
                  "D1: duplicate page returns new id with items",
                  QString("invoked=%1 dupId=%2 items=%3").arg(dupInvoked).arg(dupId).arg(dupItems.size()));
    const QVariantMap projectAfter = controller.editingDocument().value(QStringLiteral("project")).toMap();
    all &= okStep(projectAfter.value(QStringLiteral("entryPageId")).toString() == entry
                      && projectAfter.value(QStringLiteral("pages")).toList().size() == 2,
                  "D2: duplicate does not change entry page",
                  QString("entry=%1 pages=%2").arg(projectAfter.value(QStringLiteral("entryPageId")).toString())
                      .arg(projectAfter.value(QStringLiteral("pages")).toList().size()));
    // 绑定来源保留（复制页至少一条 bindingModel 指向参考泵点位）。
    bool bindingKept = false;
    for (const QVariant &iv : dupItems) {
        for (const QVariant &bv : iv.toMap().value(QStringLiteral("bindingModels")).toList()) {
            if (!bv.toMap().value(QStringLiteral("sourceRef")).toString().isEmpty())
                bindingKept = true;
        }
    }
    all &= okStep(bindingKept, "D3: binding sources preserved on duplicated items",
                  QString("bindingKept=%1").arg(bindingKept));
    // 图元身份不与源页冲突。
    const QVariantList srcPages = projectAfter.value(QStringLiteral("pages")).toList();
    QString srcIds, dupIds;
    for (const QVariant &pv : srcPages) {
        const QVariantMap pm = pv.toMap();
        const bool isDup = pm.value(QStringLiteral("id")).toString() == dupId;
        for (const QVariant &iv : pm.value(QStringLiteral("items")).toList()) {
            const QString iid = iv.toMap().value(QStringLiteral("id")).toString();
            if (isDup) dupIds += iid + ","; else srcIds += iid + ",";
        }
    }
    bool idsDistinct = !dupIds.isEmpty();
    for (const QString &sid : srcIds.split(',', Qt::SkipEmptyParts))
        if (dupIds.contains(sid + QLatin1Char(','))) idsDistinct = false;
    all &= okStep(idsDistinct, "D4: duplicated item ids are freshly assigned",
                  QString("distinct=%1").arg(idsDistinct));

    // 保存 → 重开：.hy 保真。
    const bool saved = controller.saveEditingProject(work);
    spin(100);
    QFile f(work);
    bool fileOk = f.open(QIODevice::ReadOnly);
    QJsonObject doc = fileOk ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
    if (fileOk) f.close();
    const QJsonObject content = doc.value(QStringLiteral("content")).toObject();
    const QJsonObject pres = content.value(QStringLiteral("presentation")).toObject();
    const int reopenedPages = static_cast<int>(pres.value(QStringLiteral("pages")).toArray().size());
    // 真实 UI 保存按钮会清 dirty；本测试直接调 C++ saveEditingProject，故手动对齐会话状态。
    root->setProperty("projectDirty", false);
    const bool reopened = invoke1(root, "openProjectAt", QVariant(work));
    spin(250);
    all &= okStep(saved && reopenedPages == 2 && reopened
                      && root->property("overviewPageCount").toInt() == 2
                      && root->property("activePageId").toString() == QStringLiteral("P04"),
                  "D5: saved .hy keeps duplicated page across reopen",
                  QString("saved=%1 hyPages=%2 reopened=%3 overviewPages=%4 page=%5 err=%6")
                      .arg(saved).arg(reopenedPages).arg(reopened)
                      .arg(root->property("overviewPageCount").toInt())
                      .arg(root->property("activePageId").toString())
                      .arg(root->property("lastOpenError").toString()));

    std::printf("%s FIRSTUSE-FLOW\n", all ? "PASS" : "FAIL");
    return all ? 0 : 1;
}
