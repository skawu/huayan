// #1177 — 真实 Qt 控件事件驱动的设计师用户旅程（回应云端复审 6909509364）。
//
// 与 closed_loop_main.cpp（QMetaObject::invokeMethod / 直接调用 Controller）互补：
// 本测试把"用户点按钮、点画布、在 TextField 键入文字、提交"改为对真实 QQuickItem
// 派发 QTest::mouseClick / QKeyEvent，断言生产页面真的执行了命令、C++ 权威状态改变、
// 保存落盘与界面一致、独立进程重启后恢复、无效输入/无凭证正确拒绝。
//
// 证据等级（严格区分，不互相替代）：
//  * [FILE-BOUNDARY-STUB] 文件选择对话框在 offscreen 无法自动操作：仅"选文件"这一步
//      用 openProjectAt(userCopy) 作为可控替身；其余业务按钮/校验/保存/发布均为真实事件。
//  * [REAL-MOUSE]   QTest::mouseClick(QWindow*, QPoint) 命中真实 Button/Canvas。
//  * [REAL-KEY]     forceActiveFocus + QTest::keyClick / postEvent(QKeyEvent) 到真实 TextField。
//  * [C++-AUTHORITY] 断言来自 ProjectDocumentController / 落盘 .hy / 独立进程重开。
//  * [INDEPENDENT-PROCESS-RELOAD] QProcess 派生新 OS 进程重开 .hy（非同进程内存态）。
//  * [REAL-GUI / MANUAL] NOT VERIFIED（offscreen，不抢占 Human console）。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQmlComponent>
#include <memory>
#include <QQmlProperty>
#include <QObject>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QMetaObject>
#include <QTest>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include <QSet>
#include <QMap>
#include <QCryptographicHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QProcess>
#include <QString>
#include <QPointF>
#include <cstdio>
#include "hytestprocessexit.h"

#include "projectdocumentcontroller.h"

namespace {
int g_failures = 0;
void check(bool ok, const QString& msg)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
    std::fflush(stdout); // preserve the exact completed step if a runner times out
    if (!ok) ++g_failures;
}
QObject* findCanvas(QObject* root)
{
    if (!root) return nullptr;
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    return loader->property("item").value<QObject*>();
}
QVariantMap findWidget(QObject* canvas, const QString& id)
{
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    for (const QVariant& w : ws)
        if (w.toMap().value(QStringLiteral("id")).toString() == id) return w.toMap();
    return QVariantMap();
}
QQuickItem* findItem(QObject* root, const QString& objectName)
{
    return root ? qobject_cast<QQuickItem*>(root->findChild<QObject*>(objectName)) : nullptr;
}
// ApplicationWindow 的 header 是 QML 属性，QQuickWindow::property("header") 读不到，
// 必须用 QQmlProperty 读 QML 作用域；顶栏 Repeater delegate 只挂在这棵树上。
QList<QObject*> windowScopes(QQuickWindow* window, QObject* root)
{
    QList<QObject*> scopes;
    scopes << root << qobject_cast<QObject*>(window->contentItem());
    for (const char* name : {"header", "footer"}) {
        QObject* o = QQmlProperty::read(window, name).value<QObject*>();
        if (o && !scopes.contains(o)) scopes << o;
    }
    return scopes;
}

// [REAL-MOUSE] 真实鼠标点击一个按 objectName 定位的可见、enabled 控件本身。
// 只有控件真实可见、可交互且有有效几何时才算一次真实 GUI 点击；否则返回 false，
// 由调用方明确标注为命令测试，绝不把不可见控件的合成事件伪装成 GUI 点击 PASS。
bool clickButton(QQuickWindow* window, QObject* scope, const QString& objectName)
{
    QQuickItem* item = nullptr;
    for (QObject* s : windowScopes(window, scope)) {
        item = findItem(s, objectName);
        if (item) break;
    }
    if (!item) {
        std::printf("INFO clickButton(%s): not found\n", objectName.toUtf8().constData());
        return false;
    }
    const QQuickItem* ci = qobject_cast<QQuickItem*>(item);
    const bool enabled = item->property("enabled").isValid()
        ? item->property("enabled").toBool() : true;
    if (!ci || !ci->isVisible() || !enabled || ci->width() < 1 || ci->height() < 1) {
        std::printf("INFO clickButton(%s): not clickable (visible=%d enabled=%d w=%.0f h=%.0f)\n",
                    objectName.toUtf8().constData(), ci && ci->isVisible() ? 1 : 0,
                    enabled ? 1 : 0, ci ? ci->width() : 0.0, ci ? ci->height() : 0.0);
        return false;
    }
    // 点击控件自身中心（不是 parent），确保事件命中按钮的 MouseArea/onClicked。
    const QPointF scene = item->mapToItem(window->contentItem(),
                                          QPointF(item->width() / 2, item->height() / 2));
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, scene.toPoint());
    QTest::qWait(150);
    return true;
}
// [REAL-KEY] 真实键盘输入：焦点 + 全选/删除 + 逐字符 KeyEvent + 回车提交。
void typeInto(QQuickWindow* window, QQuickItem* field, const QString& text)
{
    if (!field) return;
    field->forceActiveFocus();
    QTest::qWait(60);
    QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(window, Qt::Key_Delete);
    QTest::qWait(20);
    for (const QChar& c : text) {
        QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyPress, Qt::Key_unknown,
                                                          Qt::NoModifier, QString(c)));
        QCoreApplication::postEvent(window, new QKeyEvent(QEvent::KeyRelease, Qt::Key_unknown,
                                                          Qt::NoModifier, QString(c)));
        QCoreApplication::processEvents();
    }
    QTest::qWait(20);
    QTest::keyClick(window, Qt::Key_Return);
    QTest::qWait(100);
}
const QString kJourneyLabel = QStringLiteral("出口压力(真实UI旅程)");
const QString kBindingTarget = QStringLiteral("journey-binding-target");
const QString kBindingLabel = QStringLiteral("真实新增绑定目标");
const QString kBindingId = QStringLiteral("journey-binding-target-binding-value");
}  // namespace

// [INDEPENDENT-PROCESS-RELOAD] 新 OS 进程用完整 Designer QML/Controller 重开并核对。
static int verifyReopen(const QString& path, const QString& expectedTarget = QString(),
                        int expectedThemeIndex = -1)
{
    int failures = 0;
    auto vc = [&](bool ok, const QString& m) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", m.toUtf8().constData());
        if (!ok) ++failures;
    };
    QFile f(path);
    vc(f.open(QIODevice::ReadOnly | QIODevice::Text), QStringLiteral("[INDEPENDENT] .hy readable"));
    if (!f.isOpen()) return 1;
    const QJsonObject doc = QJsonDocument::fromJson(f.readAll()).object();
    f.close();
    const QJsonObject presentation = doc.value(QStringLiteral("content")).toObject()
                                         .value(QStringLiteral("presentation")).toObject();
    const QJsonArray pages = presentation.value(QStringLiteral("pages")).toArray();
    vc(!pages.isEmpty(), QStringLiteral("[INDEPENDENT] presentation pages present"));
    if (!expectedTarget.isEmpty()) {
        const QString targetOnDisk = presentation.value(QStringLiteral("target")).toString();
        vc(targetOnDisk == expectedTarget,
           QStringLiteral("[INDEPENDENT] target '%1' persisted in presentation (got '%2')")
               .arg(expectedTarget, targetOnDisk));
    }
    if (expectedThemeIndex >= 0) {
        const QJsonObject theme = presentation.value(QStringLiteral("theme")).toObject();
        vc(theme.value(QStringLiteral("designerThemeIndex")).toInt(-1) == expectedThemeIndex,
           QStringLiteral("[INDEPENDENT] theme.designerThemeIndex == %1").arg(expectedThemeIndex));
        vc(theme.value(QStringLiteral("designerTarget")).toString() == QStringLiteral("Designer"),
           QStringLiteral("[INDEPENDENT] theme.designerTarget preserved across restart"));
        vc(theme.value(QStringLiteral("unknownPreserved")).toString() == QStringLiteral("keep-me"),
           QStringLiteral("[INDEPENDENT] unknown theme field preserved across restart"));
    }
    bool labelOk = false;
    for (const QJsonValue& pv : pages)
        for (const QJsonValue& iv : pv.toObject().value(QStringLiteral("items")).toArray()) {
            const QJsonObject item = iv.toObject();
            if (item.value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")
                && item.value(QStringLiteral("label")).toString() == kJourneyLabel)
                labelOk = true;
        }
    vc(labelOk, QStringLiteral("[INDEPENDENT] real UI journey label persisted across process restart"));
    std::printf(failures == 0 ? "REAL-UI-JOURNEY REOPEN PASS\n" : "REAL-UI-JOURNEY REOPEN FAIL\n");
    return failures == 0 ? 0 : 1;
}

// [REAL-UI LEGACY THEME] 旧工程历史 theme 形态经真实 UI 标签编辑 + 两条保存路径后必须原样保留。
// saveViaCanvas=true 走 HyCanvasPanel.saveCanvasLayout；false 走 HyDesignerShell.commitProject。
static int verifyLegacyThemeUi(const QString& src, const QString& fixtureTag,
                               const QJsonValue& seedTheme, bool saveViaCanvas)
{
    int failures = 0;
    auto lc = [&](bool ok, const QString& m) {
        std::printf("%s: %s\n", ok ? "PASS" : "FAIL", m.toUtf8().constData());
        if (!ok) ++failures;
    };
    const QString path = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-legacy-theme-") + fixtureTag + QStringLiteral(".hy");
    QFile::remove(path);
    lc(QFile::copy(src, path), QStringLiteral("[FIXTURE] legacy-theme copy %1").arg(fixtureTag));
    {
        QFile f(path);
        QJsonObject doc = f.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(f.readAll()).object() : QJsonObject();
        f.close();
        QJsonObject content = doc.value(QStringLiteral("content")).toObject();
        QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
        presentation.insert(QStringLiteral("theme"), seedTheme);
        content.insert(QStringLiteral("presentation"), presentation);
        doc.insert(QStringLiteral("content"), content);
        QFile w(path);
        lc(w.open(QIODevice::WriteOnly | QIODevice::Truncate) && w.write(QJsonDocument(doc).toJson()) >= 0,
           QStringLiteral("[FIXTURE] seeded legacy theme %1 into working copy").arg(fixtureTag));
    }
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { lc(false, QStringLiteral("legacy: production shell loaded")); return 1; }
        QObject* root = engine.rootObjects().constFirst();
        auto* window = qobject_cast<QQuickWindow*>(root);
        window->setWidth(1920); window->setHeight(1080); window->show(); window->requestActivate();
        QTest::qWait(200);
        QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(path)));
        QTest::qWait(700);
        lc(!root->property("projectThemeEditable").toBool(),
           QStringLiteral("[C++-AUTHORITY] legacy %1 theme marked read-only in shell").arg(fixtureTag));

        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("projectSettings"))));
        QTest::qWait(350);
        QQuickItem* combo = root->findChild<QQuickItem*>(QStringLiteral("projectThemeComboBox"));
        lc(combo && !combo->isEnabled(),
           QStringLiteral("[REAL-UI] legacy %1 theme ComboBox disabled (no silent migration)").arg(fixtureTag));

        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
        QTest::qWait(600);
        QObject* canvas = findCanvas(root);
        lc(canvas != nullptr, QStringLiteral("[REAL-NAV] legacy %1 canvas canvas instantiated").arg(fixtureTag));
        QMetaObject::invokeMethod(root, "selectWidgetById",
                                  Q_ARG(QVariant, QVariant(QStringLiteral("metric-pressure"))));
        QTest::qWait(100);
        QQuickItem* labelField = findItem(root, QStringLiteral("inspLabel"));
        lc(labelField != nullptr, QStringLiteral("[REAL-UI] legacy %1 Inspector label present").arg(fixtureTag));
        const QString legacyLabel = QStringLiteral("旧主题工程-仅改标签");
        typeInto(window, labelField, legacyLabel);
        lc(findWidget(canvas, QStringLiteral("metric-pressure")).value(QStringLiteral("label")).toString() == legacyLabel,
           QStringLiteral("[REAL-KEY] legacy %1 label typed into authority").arg(fixtureTag));
        lc(root->property("projectDirty").toBool(),
           QStringLiteral("[C++-AUTHORITY] legacy %1 label edit marked dirty").arg(fixtureTag));

        bool saved = false;
        if (saveViaCanvas) {
            QVariant savedValue;
            saved = QMetaObject::invokeMethod(root, "saveActivePage", Q_RETURN_ARG(QVariant, savedValue))
                && savedValue.toBool();
        } else {
            QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("projectSettings"))));
            QTest::qWait(300);
            // 保存失败负例：不存在的目录必须返回 false、保留 dirty、给出失败反馈。
            const QString badPath = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
                + QStringLiteral("/huayan-no-such-dir-") + fixtureTag
                + QStringLiteral("/missing.hy");
            QVariant badSavedValue;
            const bool badInvoked = QMetaObject::invokeMethod(
                root, "commitProject", Q_RETURN_ARG(QVariant, badSavedValue),
                Q_ARG(QVariant, QVariant(badPath)));
            QTest::qWait(150);
            lc(badInvoked && !badSavedValue.toBool(),
               QStringLiteral("[C++-AUTHORITY] legacy %1 failed save reported false (no fake success)").arg(fixtureTag));
            lc(root->property("projectDirty").toBool(),
               QStringLiteral("[C++-AUTHORITY] legacy %1 dirty retained after failed save").arg(fixtureTag));
            lc(root->property("statusMessage").toString().contains(QStringLiteral("保存失败")),
               QStringLiteral("[REAL-UI] legacy %1 showed explicit save-failure status").arg(fixtureTag));
            QVariant savedValue;
            saved = QMetaObject::invokeMethod(root, "commitProject", Q_RETURN_ARG(QVariant, savedValue),
                                              Q_ARG(QVariant, QVariant(path)))
                && savedValue.toBool();
        }
        QTest::qWait(300);
        lc(saved, QStringLiteral("[REAL-QML-COMMAND] legacy %1 saved via %2")
              .arg(fixtureTag, saveViaCanvas ? QStringLiteral("HyCanvasPanel.saveCanvasLayout")
                                             : QStringLiteral("HyDesignerShell.commitProject")));
        lc(!root->property("projectDirty").toBool(),
           QStringLiteral("[C++-AUTHORITY] legacy %1 dirty cleared after successful save").arg(fixtureTag));
    }
    QFile out(path);
    const QJsonObject doc = out.open(QIODevice::ReadOnly) ? QJsonDocument::fromJson(out.readAll()).object() : QJsonObject();
    out.close();
    const QJsonValue themeAfter = doc.value(QStringLiteral("content")).toObject()
        .value(QStringLiteral("presentation")).toObject().value(QStringLiteral("theme"));
    if (seedTheme.isString()) {
        lc(themeAfter.isString() && themeAfter.toString() == seedTheme.toString(),
           QStringLiteral("[DISK] legacy %1 theme remains STRING with original value").arg(fixtureTag));
    } else {
        lc(themeAfter.isArray() && themeAfter.toArray() == seedTheme.toArray(),
           QStringLiteral("[DISK] legacy %1 theme remains ARRAY with original content").arg(fixtureTag));
    }
    std::printf(failures == 0 ? "LEGACY-THEME-UI %s PASS\n" : "LEGACY-THEME-UI %s FAIL\n",
                fixtureTag.toUtf8().constData());
    return failures == 0 ? 0 : 1;
}

int main(int argc, char** argv)
{
    if (argc >= 3 && QString::fromLocal8Bit(argv[1]) == QStringLiteral("--verify-reopen")) {
        QCoreApplication core(argc, argv);
        const QString expectedTarget = argc >= 4 ? QString::fromLocal8Bit(argv[3]) : QString();
        const int expectedTheme = argc >= 5 ? QString::fromLocal8Bit(argv[4]).toInt() : -1;
        const int r = verifyReopen(QString::fromLocal8Bit(argv[2]), expectedTarget, expectedTheme);
        hyExitTestProcess(r);
    }
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::printf("REAL-UI-JOURNEY start\n");
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    const QString userCopy = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-real-ui-journey.hy");
    QFile::remove(userCopy);
    check(QFile::copy(src, userCopy), QStringLiteral("copy canonical sample as user working copy"));
    // [FIXTURE] 参考样例没有 theme 对象。注入一个"旧工程已有的结构化 theme"
    // （含未知扩展字段），使真实 UI 主题编辑 + 重启能够证明字段级合并保型，
    // 而不是只验证一个凭空新建的小对象。仅改工作副本，样例源文件不动。
    {
        QFile uf(userCopy);
        const bool opened = uf.open(QIODevice::ReadOnly);
        QJsonObject doc = opened ? QJsonDocument::fromJson(uf.readAll()).object() : QJsonObject();
        uf.close();
        QJsonObject content = doc.value(QStringLiteral("content")).toObject();
        QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
        QJsonObject theme;
        theme.insert(QStringLiteral("designerTarget"), QStringLiteral("Designer"));
        theme.insert(QStringLiteral("designerThemeIndex"), 0);
        theme.insert(QStringLiteral("unknownPreserved"), QStringLiteral("keep-me"));
        presentation.insert(QStringLiteral("theme"), theme);
        // Preserve the original existing value<-pressure binding. Create only
        // a distinct unbound numeric metric in this disposable fixture.
        QJsonArray seededPages=presentation.value("pages").toArray();bool added=false;
        for(qsizetype pi=0;pi<seededPages.size()&&!added;++pi){
            auto page=seededPages.at(pi).toObject();auto rows=page.value("items").toArray();
            for(qsizetype wi=0;wi<rows.size();++wi){
                auto target=rows.at(wi).toObject();if(target.value("id").toString()!="metric-pressure")continue;
                target.insert("id",kBindingTarget);target.insert("label",kBindingLabel);
                target.insert("bindingModels",QJsonArray{});target.insert("bindings",QJsonArray{});
                target.insert("inherit",false);target.insert("x",40);target.insert("y",680);
                rows.append(target);page.insert("items",rows);seededPages[pi]=page;added=true;break;
            }
        }
        check(added,QStringLiteral("[FIXTURE] distinct unbound numeric metric seeded; original bindings preserved"));
        presentation.insert("pages",seededPages);
        content.insert(QStringLiteral("presentation"), presentation);
        doc.insert(QStringLiteral("content"), content);
        QFile wf(userCopy);
        check(wf.open(QIODevice::WriteOnly | QIODevice::Truncate)
                  && wf.write(QJsonDocument(doc).toJson()) >= 0,
              QStringLiteral("[FIXTURE] seeded structured theme into working copy"));
    }
    // 跨引擎 block 保存期望 target/theme，供独立进程 reopen 核对（默认样例工程值）。
    QString expectedTarget = QStringLiteral("Designer");
    int expectedTheme = -1;

    int failures = 0;
    {
        QQmlApplicationEngine engine;
        engine.addImportPath(QStringLiteral("qrc:/"));
        ProjectDocumentController controller;
        engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
        engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
        if (engine.rootObjects().isEmpty()) { check(false, QStringLiteral("production shell loaded")); return 1; }
        QObject* root = engine.rootObjects().constFirst();
        auto* window = qobject_cast<QQuickWindow*>(root);
        check(window && root->objectName() == QStringLiteral("HyDesignerShell"),
              QStringLiteral("root is HyDesignerShell QQuickWindow"));
        window->setWidth(1920); window->setHeight(1080); window->show(); window->requestActivate();
        QTest::qWait(200);

        // The actual published catalog must retain the template selector and
        // required kits; each designerEntryUri must instantiate a real QQuickItem.
        const QVariantMap catalog = controller.assetCatalog();
        const QVariantList templates = catalog.value(QStringLiteral("templates")).toList();
        const QVariantList components = catalog.value(QStringLiteral("components")).toList();
        // The pinned original nine and the two new presentation assets must
        // all survive the actual installation, not merely increase a count.
        const QSet<QString> componentIds{
            "component.industrial.pump", "component.industrial.metric-card", "component.industrial.status-light",
            "component.industrial.labeled-value", "component.industrial.tank", "component.industrial.valve",
            "component.industrial.pipe", "component.industrial.motor", "component.industrial.belt-conveyor",
            "component.industrial.metric-readout", "component.industrial.state-badge"};
        const QSet<QString> templateIds{"template.pump-station.overview", "template.industrial.overview-p0",
            "template.industrial.process-p0", "template.industrial.video-p0"};
        const auto readBytes=[](const QString &path) { QFile f(path); return f.open(QIODevice::ReadOnly)?f.readAll():QByteArray{}; };
        const auto sourcePackage=QStringLiteral(HUAYAN_SOURCE_ROOT)+"/assets/primitives/industrial-assets";
        const auto sourceManifest=QJsonDocument::fromJson(readBytes(sourcePackage+"/catalog.json")).object();
        const QString appDir=QCoreApplication::applicationDirPath();
        const QStringList bases{appDir,QDir(appDir).filePath(".."),QDir(appDir).filePath("../.."),QDir(appDir).filePath("../../..")};
        QSet<QString> installedRoots;
        for (const auto &base:bases) {
            const QDir package(QDir(base).filePath("assets/primitives/industrial-assets"));
            if(QFile::exists(package.filePath("catalog.json")))installedRoots.insert(package.canonicalPath());
        }
        const auto catalogExact=[&](const QString &kind,const QVariantList &rows,const QSet<QString> &ids) {
            const auto field=kind+"s";const auto paths=sourceManifest.value(field).toArray();
            QMap<QString,QJsonObject> expected;QMap<QString,QString> digests;bool valid=!installedRoots.isEmpty();
            for (const auto &ref:sourceManifest.value("resources").toArray()) {
                const auto r=ref.toObject();if(r.value("kind").toString()!=kind)continue;
                const auto path=r.value("path").toString();const auto digest=r.value("sha256").toString();
                if(path.isEmpty()||digest.size()!=64||digests.contains(path)){valid=false;continue;}
                digests.insert(path,digest);
            }
            for (const auto &p:paths) {
                const auto relative=p.toString();const auto raw=readBytes(sourcePackage+"/"+relative);
                const auto definition=QJsonDocument::fromJson(raw).object();const auto id=definition.value("id").toString();
                const auto digest=QString::fromLatin1(QCryptographicHash::hash(raw,QCryptographicHash::Sha256).toHex());
                if(raw.isEmpty()||expected.contains(id)||!ids.contains(id)||definition.value("version").toString()!="0.1.0"||digests.value(relative)!=digest){valid=false;continue;}
                expected.insert(id,definition);
                for(const auto &root:installedRoots) {
                    const auto installedManifest=QJsonDocument::fromJson(readBytes(root+"/catalog.json")).object();
                    int matches=0;for(const auto &entry:installedManifest.value("resources").toArray()){
                        const auto resource=entry.toObject();if(resource.value("path").toString()!=relative)continue;
                        ++matches;if(resource.value("kind").toString()!=kind||resource.value("sha256").toString()!=digest||resource.value("bytes").toInteger(-1)!=raw.size())valid=false;
                    }
                    if(matches!=1||readBytes(root+"/"+relative)!=raw)valid=false;
                }
            }
            if(expected.size()!=ids.size()||rows.size()!=ids.size())valid=false;
            QSet<QString> seen;
            for(const auto &value:rows) {
                const auto row=value.toMap();const auto id=row.value("id").toString();const auto definition=expected.value(id);
                if(!ids.contains(id)||seen.contains(id)||row.value("version").toString()!=definition.value("version").toString())valid=false;
                seen.insert(id);
                if(kind=="component") {
                    for(const auto &key:{QStringLiteral("type"),QStringLiteral("designerEntryUri"),QStringLiteral("runtimeEntryUri")})
                        if(row.value(key).toString()!=definition.value(key).toString())valid=false;
                } else if(row.value("key").toString()!=definition.value("key").toString()&&definition.contains("key"))valid=false;
            }
            return valid&&seen==ids;
        };
        check(catalogExact("template",templates,templateIds)&&catalogExact("component",components,componentIds),
              QStringLiteral("[C++-AUTHORITY] all 4 installed templates and 11 components (9 pinned + 2 modern) have exact identities, versions, definition hashes and renderer projection"));
        bool overviewFound = false;
        bool processFound = false;
        for (const auto& value : templates) {
            const auto t = value.toMap();
            if (t.value(QStringLiteral("id")).toString() == QStringLiteral("template.industrial.overview-p0")) {
                // This template intentionally requires no kits.
                overviewFound = t.value(QStringLiteral("key")).toString() == QStringLiteral("overview-p0")
                    && t.contains(QStringLiteral("requiredKits"))
                    && t.value(QStringLiteral("requiredKits")).toList().isEmpty();
            }
            if (t.value(QStringLiteral("id")).toString() == QStringLiteral("template.industrial.process-p0")) {
                const QVariantList kits = t.value(QStringLiteral("requiredKits")).toList();
                processFound = t.value(QStringLiteral("key")).toString() == QStringLiteral("process-p0")
                    && kits.size() == 1 && kits.first().toString() == QStringLiteral("kit.conveyor.monitoring");
            }
        }
        check(overviewFound && processFound, QStringLiteral("[C++-AUTHORITY] selector preserves explicit key and exact optional kit dependencies"));
        for (const auto& value : components) {
            const auto c = value.toMap();
            const QUrl uri(c.value(QStringLiteral("designerEntryUri")).toString());
            QQmlComponent preview(&engine, uri);
            std::unique_ptr<QObject> item(preview.isReady() ? preview.create(engine.rootContext()) : nullptr);
            check(qobject_cast<QQuickItem*>(item.get()) != nullptr,
                  QStringLiteral("[REAL-QML] installed asset preview loads %1: %2")
                      .arg(c.value(QStringLiteral("id")).toString(), preview.errorString()));
        }

        // [FILE-BOUNDARY-STUB] 仅文件选择替身：加载真实 canonical 工程。
        check(QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(userCopy))),
              QStringLiteral("[FILE-BOUNDARY-STUB] openProjectAt(real .hy)"));
        QTest::qWait(700);

        // projectOverview 工程上下文真实有效。
        const bool ready = root->property("projectReady").toBool();
        const QVariantMap cur = root->property("currentProject").toMap();
        check(ready && !cur.value(QStringLiteral("projectId")).toString().isEmpty(),
              QStringLiteral("[C++-AUTHORITY] projectOverview project context valid (projectReady + projectId)"));
        check(QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("projectOverview")))),
              QStringLiteral("[REAL-COMMAND] navigate to projectOverview"));
        QTest::qWait(200);
        QObject* overview = findCanvas(root);
        check(overview && overview->property("projectReady").toBool()
              && overview->property("projectName").toString() == cur.value(QStringLiteral("name")).toString()
              && overview->property("projectFilePath").toString() == userCopy
              && overview->property("pageCount").toInt() > 0
              && overview->property("tagCount").toInt() == root->property("overviewTagCount").toInt()
              && !overview->property("entryPageId").toString().isEmpty(),
              QStringLiteral("[REAL-QML / AUTHORITY] projectOverview renders current real project identity, pages, points and entry"));
        // Target 设置实际位于 projectSettings（工程设置页），由 projectSettingsPageComponent 提供。
        check(QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("projectSettings")))),
              QStringLiteral("[REAL-COMMAND] navigate to projectSettings project settings"));
        QTest::qWait(300);

        // projectSettings 不再持有第二套工程事实：面板必须从 Shell（唯一 Authority 投影）读工程名与 Tag，
        // 且不得保留任何可编辑的元数据/Tag TextField 伪装保存能力。
        QQuickItem* settingsPanel = root->findChild<QQuickItem*>(QStringLiteral("projectSettingsPanel"));
        check(settingsPanel != nullptr,
              QStringLiteral("[REAL-UI] projectSettings settings panel instantiated"));
        if (settingsPanel) {
            const QString panelName = settingsPanel->property("currentProjectName").toString();
            check(!panelName.isEmpty() && panelName == cur.value(QStringLiteral("name")).toString(),
                  QStringLiteral("[C++-AUTHORITY] projectSettings project name matches active .hy: %1").arg(panelName));
            const QVariantList panelTags = settingsPanel->property("projectTags").value<QVariantList>();
            const QVariantList shellTags = root->property("projectTags").value<QVariantList>();
            check(panelTags.size() == shellTags.size() && panelTags.size() > 0
                  && panelTags.first().toMap().value(QStringLiteral("name")).toString()
                     == shellTags.first().toMap().value(QStringLiteral("name")).toString(),
                  QStringLiteral("[C++-AUTHORITY] projectSettings tags are the same tags canonical tag facts (%1)").arg(panelTags.size()));
            int fakeEditors = 0;
            const QList<QQuickItem*> descendants = settingsPanel->findChildren<QQuickItem*>();
            for (QQuickItem* child : descendants) {
                if (child && QString::fromLatin1(child->metaObject()->className()).contains(QStringLiteral("TextField")))
                    ++fakeEditors;
            }
            check(fakeEditors == 0,
                  QStringLiteral("[REAL-UI] projectSettings has no fake editable metadata/tag fields (%1)").arg(fakeEditors));
        }

        // ── 真实键盘切换工程设置 Target 下拉框（Designer → Touch HMI）──
        // HyProjectPanel.Target 经 shell.projectTarget 双向绑定 canonical presentation。
        QQuickItem* targetCombo = root->findChild<QQuickItem*>(QStringLiteral("projectTargetComboBox"));
        check(targetCombo != nullptr,
              QStringLiteral("[REAL-UI] projectSettings project Target ComboBox present"));
        if (targetCombo) {
            const QString before = root->property("projectTarget").toString();
            targetCombo->forceActiveFocus();
            QTest::qWait(60);
            // Qt Controls ComboBox：Down 展开，End 选末项（Touch HMI），Return 确认提交。
            QTest::keyClick(window, Qt::Key_Down);
            QTest::qWait(80);
            QTest::keyClick(window, Qt::Key_End);
            QTest::qWait(80);
            QTest::keyClick(window, Qt::Key_Return);
            QTest::qWait(120);
            expectedTarget = root->property("projectTarget").toString();
            check(expectedTarget == QStringLiteral("Touch HMI") && expectedTarget != before,
                  QStringLiteral("[REAL-KEY] Target ComboBox changed projectTarget '%1' -> '%2'")
                      .arg(before, expectedTarget));
            check(root->property("projectDirty").toBool(),
                  QStringLiteral("[C++-AUTHORITY] Target edit marked project dirty"));
        }

        // ── 真实键盘切换工程设置 Theme 下拉框（Ocean → Slate）──
        // Theme 经 shell.projectThemeIndex 以结构化对象字段写回 canonical；
        // C++ 侧字段级合并必须保留 designerTarget / unknownPreserved。
        QQuickItem* themeCombo = root->findChild<QQuickItem*>(QStringLiteral("projectThemeComboBox"));
        check(themeCombo != nullptr,
              QStringLiteral("[REAL-UI] projectSettings project Theme ComboBox present"));
        if (themeCombo) {
            const int beforeTheme = root->property("projectThemeIndex").toInt();
            themeCombo->forceActiveFocus();
            QTest::qWait(60);
            QTest::keyClick(window, Qt::Key_Down);
            QTest::qWait(80);
            QTest::keyClick(window, Qt::Key_End);
            QTest::qWait(80);
            QTest::keyClick(window, Qt::Key_Return);
            QTest::qWait(120);
            expectedTheme = root->property("projectThemeIndex").toInt();
            check(expectedTheme == 2 && expectedTheme != beforeTheme,
                  QStringLiteral("[REAL-KEY] Theme ComboBox changed projectThemeIndex %1 -> %2")
                      .arg(beforeTheme).arg(expectedTheme));
            check(root->property("projectDirty").toBool(),
                  QStringLiteral("[C++-AUTHORITY] Theme edit marked project dirty"));
        }

        QQuickItem* openTagsButton = root->findChild<QQuickItem*>(QStringLiteral("projectOpenTagsButton"));
        check(openTagsButton != nullptr, QStringLiteral("[REAL-UI] projectSettings offers real tags tag navigation"));
        if (openTagsButton) {
            check(QMetaObject::invokeMethod(openTagsButton, "clicked"),
                  QStringLiteral("[REAL-COMMAND] projectSettings navigate to tags tag authority"));
            QTest::qWait(250);
            check(root->property("activePageId").toString() == QStringLiteral("tags"),
                  QStringLiteral("[REAL-NAV] projectSettings tag entry lands on tags"));
        }

        // canvas：进入画布，真实鼠标点选构件 + 真实键盘改 Inspector label。
        QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
        QTest::qWait(600);
        QObject* canvas = findCanvas(root);
        check(canvas != nullptr, QStringLiteral("[REAL-NAV] canvas canvas instantiated"));
        const QVariantList widgets = canvas->property("canvasWidgets").value<QVariantList>();
        int idx = -1;
        for (int i = 0; i < widgets.size(); ++i)
            if (widgets.at(i).toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) idx = i;
        check(idx >= 0, QStringLiteral("[C++-AUTHORITY] metric-pressure present in canonical project"));
        // 选中构件：用真实鼠标点击画布上该构件的 QQuickItem（若锚点可达），否则标注 METHOD 回退。
        bool mouseSelected = false;
        QQuickItem* witem = canvas->findChild<QQuickItem*>(QStringLiteral("metric-pressure"));
        if (witem && witem->isVisible()) {
            const QPointF sc = witem->mapToItem(window->contentItem(), QPointF(witem->width()/2, witem->height()/2));
            QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, sc.toPoint());
            QTest::qWait(120);
            mouseSelected = !root->property("selectedObjectId").toString().isEmpty();
        }
        if (mouseSelected) {
            check(!root->property("selectedObjectId").toString().isEmpty(),
                  QStringLiteral("[REAL-MOUSE] clicked canvas widget -> selectedObjectId set"));
        } else {
            // 画布构件是 Repeater delegate，offscreen 下不暴露可定位 objectName；
            // 用 shell 生产 API selectWidgetById（其注释明确"等同鼠标点选"），诚实标注等级。
            const bool viaApi = QMetaObject::invokeMethod(
                root, "selectWidgetById", Q_ARG(QVariant, QVariant(QStringLiteral("metric-pressure"))));
            QTest::qWait(80);
            check(viaApi && !root->property("selectedObjectId").toString().isEmpty(),
                  QStringLiteral("[REAL-QML-COMMAND] selectWidgetById (canvas delegate not addressable offscreen)"));
        }
        QQuickItem* labelField = findItem(root, QStringLiteral("inspLabel"));
        check(labelField != nullptr, QStringLiteral("[REAL-UI] Inspector label TextField present"));
        typeInto(window, labelField, kJourneyLabel);
        check(findWidget(canvas, QStringLiteral("metric-pressure")).value(QStringLiteral("label")).toString() == kJourneyLabel,
              QStringLiteral("[REAL-KEY] typed label entered the same project model (canvasWidgets)"));
        check(root->property("projectDirty").toBool(), QStringLiteral("[C++-AUTHORITY] edit marked project dirty"));

        // 顶栏校验：真实鼠标点击稳定 objectName 的可见 enabled 按钮，并观察业务后置条件
        // （validationRan=true）。不再以控件不可见 / 内部命令回退伪装点击 PASS。
        root->setProperty("validationRan", false);
        const bool clickedValidationButton = clickButton(window, root, QStringLiteral("topbar-validate"));
        check(clickedValidationButton,
              QStringLiteral("[REAL-MOUSE] clicked 校验 toolbar button (topbar-validate)"));
        QTest::qWait(400);
        check(root->property("validationRan").toBool(),
              QStringLiteral("[C++-AUTHORITY] validation validation actually ran (validationRan=true)"));
        const QVariantList verrs = root->property("validationErrors").value<QVariantList>();
        std::printf("INFO: validationErrors=%lld\n", (long long)verrs.size());
        const QVariantList vwarn = root->property("validationWarnings").value<QVariantList>();
        const QVariantList vinf = root->property("validationInfos").value<QVariantList>();

        // Existing metric-pressure already owns bm.pressure. Exercise a
        // genuine new binding on the independent unbound fixture instead.
        const auto originalBinding=controller.editingItem("metric-pressure").value("bindingModels").toList();
        const auto originalProperties=controller.editingItem("metric-pressure").value("properties");
        const bool viaSelect=QMetaObject::invokeMethod(root,"selectWidgetById",Q_ARG(QVariant,QVariant(kBindingTarget)));
        QTest::qWait(100);
        check(viaSelect&&root->property("selectedObjectId").toString()==kBindingTarget,
              QStringLiteral("[REAL-QML-COMMAND] exact new binding target selected"));
        const auto targetBefore=controller.editingItem(kBindingTarget);
        check(targetBefore.value("id").toString()==kBindingTarget&&targetBefore.value("bindingModels").toList().isEmpty()&&
              targetBefore.value("bindings").toList().isEmpty()&&originalBinding.size()==1,
              QStringLiteral("[C++-AUTHORITY] target genuinely unbound and original canonical binding exists before click"));
        root->setProperty("activeInspectorTab",QVariant(QStringLiteral("binding")));
        QTest::qWait(180);
        QObject* panel=root->findChild<QObject*>(QStringLiteral("bindingActionsPanel"));
        check(panel!=nullptr,QStringLiteral("[REAL-UI] bindings binding panel present"));
        const QVariantList tags=panel?panel->property("projectTags").toList():QVariantList{};
        const QVariantList options=panel?panel->property("bindingPropertyOptions").toList():QVariantList{};
        check(tags.contains(QStringLiteral("pressure"))&&options.contains(QStringLiteral("value")),
              QStringLiteral("[C++-AUTHORITY] exact numeric pressure source and unbound value target available"));
        if(panel&&options.contains(QStringLiteral("value"))) {
            panel->setProperty("bindingProperty",QVariant(QStringLiteral("value")));
            QMetaObject::invokeMethod(panel,"bindingPropertyChangedByUser",Q_ARG(QString,QStringLiteral("value")));
            panel->setProperty("bindingTag",QVariant(QStringLiteral("pressure")));
            QMetaObject::invokeMethod(panel,"bindingTagChangedByUser",Q_ARG(QString,QStringLiteral("pressure")));
            typeInto(window,findItem(panel,QStringLiteral("bindingSourcePathField")),QStringLiteral("value"));
            auto *button=findItem(panel,QStringLiteral("applyBindingButton"));
            check(button&&button->property("text").toString()==QStringLiteral("添加绑定")&&root->property("selectedObjectId").toString()==kBindingTarget,
                  QStringLiteral("[REAL-UI] new-add command, not existing-binding update"));
            // A visible QQuickItem may still be clipped by its two scrolling
            // ancestors. Focus invokes the product's revealFocusedControl;
            // never count a synthetic click outside the actual viewport.
            if(button)button->forceActiveFocus();
            QTest::qWait(180);
            bool clickable=button&&button->isVisible()&&button->isEnabled();
            QPointF clickPoint;
            if(clickable){
                clickPoint=button->mapToItem(window->contentItem(),QPointF(button->width()/2,button->height()/2));
                clickable=QRectF(0,0,window->contentItem()->width(),window->contentItem()->height()).contains(clickPoint);
                for(auto *ancestor=button->parentItem();ancestor;ancestor=ancestor->parentItem())if(ancestor->clip()){
                    const auto point=ancestor->mapFromItem(window->contentItem(),clickPoint);
                    const bool inside=QRectF(0,0,ancestor->width(),ancestor->height()).contains(point);
                    std::printf("INFO bind click clip %s point %.1f,%.1f viewport %.1fx%.1f inside=%d\n",ancestor->objectName().toUtf8().constData(),point.x(),point.y(),ancestor->width(),ancestor->height(),inside?1:0);
                    clickable=clickable&&inside;
                }
            }
            check(clickable,QStringLiteral("[REAL-UI] add button focused and click position within window and all clipping ancestors"));
            if(clickable){QTest::mouseClick(window,Qt::LeftButton,Qt::NoModifier,clickPoint.toPoint());QTest::qWait(180);}
            const auto receipt=root->property("objectBindings").toMap().value(kBindingTarget).toList();
            const auto receiptRow=receipt.value(0).toMap();
            std::printf("INFO binding after actual click selected=%s property=%s tag=%s path=%s receipt=%lld error=%s status=%s\n",
                root->property("selectedObjectId").toString().toUtf8().constData(),panel->property("bindingProperty").toString().toUtf8().constData(),
                panel->property("bindingTag").toString().toUtf8().constData(),panel->property("bindingSourcePath").toString().toUtf8().constData(),
                static_cast<long long>(receipt.size()),panel->property("bindingFallbackError").toString().toUtf8().constData(),root->property("statusMessage").toString().toUtf8().constData());
            check(clickable&&receipt.size()==1&&receiptRow.value("targetProperty").toString()=="value"&&receiptRow.value("sourceRef").toString()=="pressure",
                  QStringLiteral("[REAL-MOUSE] actual add click produced new editor receipt (not final authority)"));
            // Existing editor commits its pending canvas projection on the next
            // ordinary inspector command. Use the real subsequent label edit,
            // not a test-only Controller write, before the normal Save click.
            root->setProperty("activeInspectorTab",QVariant(QStringLiteral("properties")));
            QTest::qWait(150);
            const auto committedLabel=kBindingLabel+QStringLiteral("（已编辑）");
            typeInto(window,findItem(root,QStringLiteral("inspLabel")),committedLabel);
            check(controller.editingItem(kBindingTarget).value("label").toString()==committedLabel,
                  QStringLiteral("[REAL-KEY] subsequent ordinary inspector edit commits current canvas authority"));
        }
        const auto targetAfter=controller.editingItem(kBindingTarget);
        const auto newBindings=targetAfter.value("bindingModels").toList();
        const auto matchesNew=[&](const QVariantMap &b){return b.value("id").toString()==kBindingId&&b.value("targetProperty").toString()=="value"&&b.value("sourceRef").toString()=="pressure"&&b.value("sourcePath").toString()=="value";};
        check(newBindings.size()==targetBefore.value("bindingModels").toList().size()+1&&matchesNew(newBindings.value(0).toMap())&&
              controller.editingItem("metric-pressure").value("bindingModels").toList()==originalBinding&&
              controller.editingItem("metric-pressure").value("properties")==originalProperties,
              QStringLiteral("[C++-AUTHORITY] real new binding exact ID/target/source added once; original binding and properties unchanged"));

        // 真实鼠标点击顶栏「保存」按钮 -> Controller 落盘 .hy，并观察后置条件：
        // 文件存在 + dirty 清除。不允许以控件不可见 / 内部命令回退伪装点击 PASS。
        QFile::remove(userCopy);
        const bool savedByMouse = clickButton(window, root, QStringLiteral("topbar-save"));
        check(savedByMouse, QStringLiteral("[REAL-MOUSE] clicked 保存 toolbar button (topbar-save)"));
        QTest::qWait(400);
        check(QFile::exists(userCopy), QStringLiteral("[C++-AUTHORITY] save command wrote .hy to disk"));
        check(!root->property("projectDirty").toBool(),
              QStringLiteral("[C++-AUTHORITY] real 保存 click cleared projectDirty"));
        QFile savedFixture(userCopy);const bool savedOpen=savedFixture.open(QIODevice::ReadOnly);
        const auto savedDoc=QJsonDocument::fromJson(savedOpen?savedFixture.readAll():QByteArray{}).object();savedFixture.close();
        QJsonObject savedTarget,savedOriginal;
        for(const auto &pg:savedDoc.value("content").toObject().value("presentation").toObject().value("pages").toArray())
            for(const auto &v:pg.toObject().value("items").toArray()) {
                const auto item=v.toObject();if(item.value("id").toString()==kBindingTarget)savedTarget=item;
                else if(item.value("id").toString()=="metric-pressure")savedOriginal=item;
            }
        const auto persisted=savedTarget.value("bindingModels").toArray().toVariantList();
        check(savedOpen&&persisted.size()==1&&matchesNew(persisted.value(0).toMap())&&
              savedOriginal.value("bindingModels").toArray().toVariantList()==originalBinding&&
              savedOriginal.value("properties").toObject().toVariantMap()==originalProperties.toMap(),
              QStringLiteral("[C++-AUTHORITY] actual saved canonical contains one new exact binding and preserves original source"));

        // validation 空错误页引导必须在保存完成后再导航核对；保存前切离 canvas 会重建画布，
        // 使尚未落盘的 Inspector 编辑丢失，污染"真实 UI 保存→重启"闭环。
        if (verrs.isEmpty() && (!vwarn.isEmpty() || !vinf.isEmpty())) {
            const bool routed = QMetaObject::invokeMethod(
                root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("validation"))));
            QTest::qWait(200);
            QObject* hint = root->findChild<QObject*>(
                QStringLiteral("validationSeverityEmptyHint"));
            check(routed && hint && hint->property("visible").toBool(),
                  QStringLiteral("[REAL-QML] validation empty error tab guides to warnings/info"));

            // 已完成校验但三级结果均为空：必须显示"验证完成"，不得回到"尚未运行验证"。
            root->setProperty("validationRan", true);
            root->setProperty("validationErrors", QVariantList());
            root->setProperty("validationWarnings", QVariantList());
            root->setProperty("validationInfos", QVariantList());
            QTest::qWait(120);
            QObject* emptyMsg = root->findChild<QObject*>(
                QStringLiteral("validationEmptyResultMessage"));
            check(emptyMsg && emptyMsg->property("text").toString().contains(
                      QStringLiteral("验证完成")),
                  QStringLiteral("[REAL-QML] validation clean validation is not reported as never-run"));

            // Legacy object-only issue must not masquerade as a valid location.
            QMetaObject::invokeMethod(root, "runValidation");
            QTest::qWait(80);
            QVariantMap issue;
            issue.insert(QStringLiteral("level"), QStringLiteral("error"));
            issue.insert(QStringLiteral("objectId"), QStringLiteral("metric-pressure"));
            issue.insert(QStringLiteral("targetPageId"), QStringLiteral("bindings"));
            QVariant result;
            check(QMetaObject::invokeMethod(root, "jumpToIssue", Q_RETURN_ARG(QVariant, result),
                      Q_ARG(QVariant, QVariant(issue))) && !result.toBool()
                  && root->property("activePageId").toString() == QStringLiteral("validation"),
                  QStringLiteral("[REAL-QML] ambiguous legacy issue does not fake navigation"));
            // The fixture target is derived from the actual in-session document,
            // not a hard-coded routing page or guessed object name.
            QString pageId;
            int matches = 0;
            const auto pages = controller.editingDocument().value(QStringLiteral("project"))
                .toMap().value(QStringLiteral("pages")).toList();
            for (const QVariant& pv : pages) {
                const auto page = pv.toMap();
                for (const QVariant& iv : page.value(QStringLiteral("items")).toList()) {
                    if (iv.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) {
                        pageId = page.value(QStringLiteral("id")).toString();
                        ++matches;
                    }
                }
            }
            check(matches == 1 && !pageId.isEmpty(), QStringLiteral("[REAL-QML] exact widget owning page exists"));
            issue.insert(QStringLiteral("pageId"), pageId);
            const bool jumped = QMetaObject::invokeMethod(root, "jumpToIssue",
                Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, QVariant(issue)));
            // A fixed 250 ms does not establish that the Loader and page-local
            // selection have completed, particularly on MSVC debug runners.
            const bool selected = jumped && result.toBool() && QTest::qWaitFor([&]() {
                QObject* canvas = findCanvas(root);
                if (!canvas || root->property("activePageId").toString() != QStringLiteral("canvas")
                    || root->property("activeScreenId").toString() != pageId
                    || root->property("selectedObjectId").toString() != QStringLiteral("metric-pressure")
                    || root->property("activeInspectorTab").toString() != QStringLiteral("binding"))
                    return false;
                const int index = canvas->property("selectedWidgetIndex").toInt();
                const auto widgets = canvas->property("canvasWidgets").value<QVariantList>();
                return index >= 0 && index < widgets.size()
                    && widgets[index].toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure");
            }, 5000);
            check(selected, QStringLiteral("[REAL-QML] validation issue locates exact page, widget and binding inspector; invoked=%1 result=%2 stale=%3 page=%4 screen=%5 widget=%6 inspector=%7")
                  .arg(jumped).arg(result.toBool()).arg(root->property("validationStale").toBool())
                  .arg(root->property("activePageId").toString(), root->property("activeScreenId").toString(),
                       root->property("selectedObjectId").toString(), root->property("activeInspectorTab").toString()));
        }

        // publish：导航进入发布页（顶栏发布 delegate offscreen 不实例化，用导航命令），
        // 然后真实鼠标点击页内「正式发布」按钮（objectName=runPublishFormal，pageHost 树内）。
        QMetaObject::invokeMethod(root, "activatePage",
                                  Q_ARG(QVariant, QVariant(QStringLiteral("publish"))));
        QTest::qWait(400);
        QObject* p23 = root->findChild<QObject*>(QStringLiteral("buildReleasePage"));
        if (!p23) p23 = root->findChild<QObject*>(QStringLiteral("HyBuildReleasePage"));
        check(p23 != nullptr, QStringLiteral("[REAL-NAV] publish page instantiated"));
        QQuickItem* dirField = p23 ? findItem(p23, QStringLiteral("formalDirectory")) : nullptr;
        check(dirField != nullptr, QStringLiteral("[REAL-UI] publish formal directory field present"));
        if (dirField) typeInto(window, dirField, QStandardPaths::writableLocation(QStandardPaths::TempLocation) + QStringLiteral("/huayan-journey-release"));
        // 无签名凭证 -> 真实按钮点击后生产验签链路必须拒绝。
        check(p23 && clickButton(window, p23, QStringLiteral("runPublishFormal")),
              QStringLiteral("[REAL-MOUSE] clicked publish 正式发布 button (no signed bundle)"));
        QTest::qWait(300);
        const QVariantMap exportResult = p23 ? p23->property("exportResult").toMap() : QVariantMap();
        check(!exportResult.value(QStringLiteral("ok")).toBool()
              && !exportResult.value(QStringLiteral("error")).toString().isEmpty(),
              QStringLiteral("[C++-AUTHORITY] publish rejected publish without signed bundle: %1")
                  .arg(exportResult.value(QStringLiteral("error")).toString()));
    } // 首个引擎/控制器销毁 == 完整退出

    // 旧工程历史 theme 形态：真实 UI 标签编辑 + 两条保存路径均不得改写 theme。
    g_failures += verifyLegacyThemeUi(
        src, QStringLiteral("string-canvas"), QJsonValue(QStringLiteral("Ocean")), true);
    QJsonArray legacyArray;
    legacyArray.append(QStringLiteral("Ocean"));
    legacyArray.append(1);
    g_failures += verifyLegacyThemeUi(
        src, QStringLiteral("array-shell"), QJsonValue(legacyArray), false);

    // 独立 OS 进程重开核对（保存事实与界面编辑一致）。
    QProcess child;
    child.setProgram(QCoreApplication::applicationFilePath());
    child.setArguments({QStringLiteral("--verify-reopen"), userCopy, expectedTarget,
                        QString::number(expectedTheme)});
    child.start();
    const bool finished = child.waitForFinished(30000);
    const QByteArray co = child.readAllStandardOutput();
    const QByteArray ce = child.readAllStandardError();
    std::printf("%s", co.constData());
    if (!ce.isEmpty()) std::fprintf(stderr, "%s", ce.constData());
    check(finished && child.exitStatus() == QProcess::NormalExit && child.exitCode() == 0,
          QStringLiteral("[INDEPENDENT-PROCESS-RELOAD] fresh process reopened saved .hy"));

    const int f = g_failures;
    std::printf(f == 0 ? "REAL-UI-JOURNEY PASS\n" : "REAL-UI-JOURNEY FAIL (%d)\n", f);
    hyExitTestProcess(f == 0 ? 0 : 1);
}
