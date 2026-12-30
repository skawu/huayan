// #1177 bindings 闭环回归：验证生产 Designer Shell 的「创建/加载 → 画布编辑 → 保存 → 重新打开」链路。
// 证据边界：offscreen headless、同一进程内重新打开；不代表真实桌面 GUI、跨进程退出重启或真实设备运行。
#include <QByteArray>
#include <QCoreApplication>
#include <QDir>
#include <QEventLoop>
#include <QFile>
#include <QCryptographicHash>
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

#include "projectdocumentcontroller.h"
#include <QTimer>

namespace {
// 等待 QML 异步载入（画布 ensureCanvasLoaded 经 Qt.callLater/onLoaded 完成）。
void huayanSpinEvents(int ms)
{
    QEventLoop loop;
    QTimer::singleShot(ms, &loop, &QEventLoop::quit);
    loop.exec();
}
}  // namespace
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <iostream>

namespace {

bool invokeVoid(QObject* t, const char* m)
{
    return QMetaObject::invokeMethod(t, m);
}

bool invoke1(QObject* t, const char* m, const QVariant& a)
{
    return QMetaObject::invokeMethod(t, m, Q_ARG(QVariant, a));
}

QObject* findCanvas(QObject* root)
{
    if (!root) return nullptr;
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    return loader->property("item").value<QObject*>();
}

struct Result {
    bool ok = true;
    QJsonObject evidence;
};

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    // 平台插件直接复用 Qt SDK 目录（HUAYAN_QT_OFFSCREEN_PLUGIN_DIR 由 CMake 注入），不手工复制。
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    // 注入真实工程控制器（生产壳的 projectDocumentController 接线依赖该上下文属性；
    // 测试基座须自行注入，使 create/save/open 走真实 .hy 持久化而非占位）。
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty())
        return 1;

    QObject* root = engine.rootObjects().constFirst();
    if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell"))
        return 1;

    Result res;
    const QString outPath = QDir::tempPath() + QStringLiteral("/closed_loop_evidence.json");
    QJsonArray steps;
    auto record = [&](const QString& name, bool ok, const QString& detail) {
        QJsonObject o;
        o[QStringLiteral("step")] = name;
        o[QStringLiteral("ok")] = ok;
        o[QStringLiteral("detail")] = detail;
        steps.append(o);
        if (!ok) {
            res.ok = false;
            std::cerr << "CLOSED_LOOP_STEP_FAIL: " << name.toStdString()
                      << " | " << detail.toStdString() << std::endl;
        }
    };

    // 阶段 A：真实「新建工程」——经 ProjectDocumentController.createProject 创建 canonical 工程身份。
    const QString projectName = QStringLiteral("闭环验证工程");
    if (!invoke1(root, "createAndOpenNewProject", QVariant(projectName))) {
        record(QStringLiteral("create-project"), false, QStringLiteral("createAndOpenNewProject 调用失败"));
        res.evidence[QStringLiteral("steps")] = steps;
        QFile f(outPath); if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(res.evidence).toJson());
        return 1;
    }
    record(QStringLiteral("create-project"), true,
           QStringLiteral("已调用 createAndOpenNewProject，按基线导航至 projectOverview（项目驾驶舱）"));

    // HY-UX-DES-002：新建工程先进入 projectOverview；本闭环验证需要画布，故显式进入 canvas
    // （等价于驾驶舱上的「进入画面编辑」），并等待画布异步载入完成。
    invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
    huayanSpinEvents(300);

    // #1177 模型创作 UI（C 切片）真实运行证据：经控制器定义可复用类型 → 进入目录 → 实例化继承。
    // 不走 UI 页面，直接在真实 ProjectDocumentController 上证明「定义端」语义闭环。
    {
        QVariantMap def;
        def[QStringLiteral("id")] = QStringLiteral("user.test.pump");
        def[QStringLiteral("type")] = QStringLiteral("CustomPump");
        def[QStringLiteral("name")] = QStringLiteral("测试泵");
        def[QStringLiteral("category")] = QStringLiteral("用户组件");
        def[QStringLiteral("defaultWidth")] = 160;
        def[QStringLiteral("defaultHeight")] = 100;
        QVariantMap defaults;
        defaults[QStringLiteral("title")] = QStringLiteral("泵");
        defaults[QStringLiteral("unitName")] = QStringLiteral("P-99");
        def[QStringLiteral("defaultProperties")] = defaults;
        QVariantList bindings;
        QVariantMap b1; b1[QStringLiteral("sourceRef")] = QStringLiteral("pressure"); b1[QStringLiteral("targetProperty")] = QStringLiteral("pressure"); bindings.append(b1);
        QVariantMap b2; b2[QStringLiteral("sourceRef")] = QStringLiteral("flow"); b2[QStringLiteral("targetProperty")] = QStringLiteral("flow"); bindings.append(b2);
        def[QStringLiteral("bindingModels")] = bindings;

        const bool saved = controller.saveUserComponentType(def);
        record(QStringLiteral("model-define-type"), saved,
               saved ? QStringLiteral("已定义可复用类型 user.test.pump（2 默认绑定）")
                     : QStringLiteral("saveUserComponentType 失败"));

        const QVariantMap cat = controller.userComponentCatalog();
        const QVariantList comps = cat.value(QStringLiteral("components")).value<QVariantList>();
        bool found = false;
        for (const QVariant& c : comps) {
            if (c.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("user.test.pump")) {
                found = c.toMap().value(QStringLiteral("bindingModels")).value<QVariantList>().size() == 2;
                break;
            }
        }
        record(QStringLiteral("model-catalog-shows-type"), found,
               found ? QStringLiteral("userComponentCatalog 含该类型且默认绑定=2")
                     : QStringLiteral("目录未含该类型或绑定数不符"));

        // 实例化继承：实例不携带任何覆盖 → 有效绑定 = 类型默认全集（证明继承，非 copy-paste）。
        const QVariantMap mat = controller.materializeComponentInstance(
            def.value(QStringLiteral("defaultProperties")).value<QVariantMap>(),
            bindings, QVariantMap(), QVariantList());
        const QVariantList eff = mat.value(QStringLiteral("bindingModels")).value<QVariantList>();
        record(QStringLiteral("model-inherit-bindings"), eff.size() == 2,
               (eff.size() == 2) ? QStringLiteral("实例继承类型默认 2 条绑定（差异化·继承端）")
                                 : QStringLiteral("实例未继承类型默认绑定"));

        // 差异化覆盖：override 命中的属性/绑定以实例值生效，未命中的仍继承类型默认。
        // 这是「复用差异化」的第三块证据（继承✓ 升版✓ 差异化覆盖←本断言）。
        QVariantMap propOv;
        propOv[QStringLiteral("title")] = QStringLiteral("泵B");
        QVariantList bindOv;
        QVariantMap bo; bo[QStringLiteral("sourceRef")] = QStringLiteral("temp");
        bo[QStringLiteral("targetProperty")] = QStringLiteral("pressure"); bindOv.append(bo);
        const QVariantMap matOv = controller.materializeComponentInstance(
            def.value(QStringLiteral("defaultProperties")).value<QVariantMap>(),
            bindings, propOv, bindOv);
        const QVariantMap effProps = matOv.value(QStringLiteral("editableProperties")).value<QVariantMap>();
        const QVariantList effB = matOv.value(QStringLiteral("bindingModels")).value<QVariantList>();
        const bool ovPropsOk = effProps.value(QStringLiteral("title")).toString() == QStringLiteral("泵B")
            && effProps.value(QStringLiteral("unitName")).toString() == QStringLiteral("P-99");
        QString ovPressureSrc, ovFlowSrc;
        for (const QVariant& bv : effB) {
            const QVariantMap bm = bv.toMap();
            if (bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("pressure"))
                ovPressureSrc = bm.value(QStringLiteral("sourceRef")).toString();
            if (bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("flow"))
                ovFlowSrc = bm.value(QStringLiteral("sourceRef")).toString();
        }
        const bool ovBindOk = ovPressureSrc == QStringLiteral("temp")
            && ovFlowSrc == QStringLiteral("flow") && effB.size() == 2;
        record(QStringLiteral("model-differentiate-override"), ovPropsOk && ovBindOk,
               (ovPropsOk && ovBindOk)
                   ? QStringLiteral("差异化覆盖生效：title=泵B(覆盖) unitName=P-99(继承)；pressure→temp(覆盖) flow→flow(继承)")
                   : QStringLiteral("差异化覆盖未按语义生效"));
    }

    // #1177 模型创作 UI 打磨：导出 / 导入 / 拖拽排序 经真实控制器验证（不走 UI）。
    {
        const QString exported = controller.exportUserComponentTypes();
        const bool expOk = !exported.isEmpty() && exported.contains(QStringLiteral("user.test.pump"));
        record(QStringLiteral("model-export-json"), expOk,
               expOk ? QStringLiteral("exportUserComponentTypes 含 user.test.pump")
                     : QStringLiteral("导出 JSON 缺失类型"));

        const bool impOk = controller.importUserComponentTypes(exported);
        const int nAfterImport = controller.userComponentCatalog().value(QStringLiteral("components")).value<QVariantList>().size();
        record(QStringLiteral("model-import-json"), impOk && nAfterImport == 1,
               (impOk && nAfterImport == 1) ? QStringLiteral("importUserComponentTypes 往返成功且类型保留")
                                            : QStringLiteral("导入往返失败或类型数不符"));

        QVariantMap def2;
        def2[QStringLiteral("id")] = QStringLiteral("user.test.valve");
        def2[QStringLiteral("type")] = QStringLiteral("CustomValve");
        def2[QStringLiteral("name")] = QStringLiteral("测试阀");
        def2[QStringLiteral("category")] = QStringLiteral("用户组件");
        def2[QStringLiteral("defaultWidth")] = 120;
        def2[QStringLiteral("defaultHeight")] = 80;
        def2[QStringLiteral("bindingModels")] = QVariantList();
        def2[QStringLiteral("defaultProperties")] = QVariantMap();
        controller.saveUserComponentType(def2);
        const bool reordOk = controller.reorderUserComponentTypes(1, 0); // 第 2 个 → 首位
        const QVariantList after = controller.userComponentCatalog().value(QStringLiteral("components")).value<QVariantList>();
        const bool moved = reordOk && after.size() == 2
            && after.first().toMap().value(QStringLiteral("id")).toString() == QStringLiteral("user.test.valve");
        record(QStringLiteral("model-reorder-types"), moved,
               moved ? QStringLiteral("reorderUserComponentTypes 将 valve 移到首位")
                     : QStringLiteral("拖拽排序失败或顺序不符"));
    }

    // #1177 版本化模板：类型定义变更自动升级补丁号（独立类型，不影响其它相位）。
    {
        auto findVer = [&](const QString& id) -> QString {
            const QVariantList cs = controller.userComponentCatalog().value(QStringLiteral("components")).value<QVariantList>();
            for (const QVariant& c : cs)
                if (c.toMap().value(QStringLiteral("id")).toString() == id)
                    return c.toMap().value(QStringLiteral("version")).toString();
            return QString();
        };
        QVariantMap vd;
        vd[QStringLiteral("id")] = QStringLiteral("user.test.versioned");
        vd[QStringLiteral("type")] = QStringLiteral("CustomVer");
        vd[QStringLiteral("name")] = QStringLiteral("版本测试");
        vd[QStringLiteral("category")] = QStringLiteral("用户组件");
        vd[QStringLiteral("defaultWidth")] = 120;
        vd[QStringLiteral("defaultHeight")] = 80;
        QVariantMap vdef; vdef[QStringLiteral("title")] = QStringLiteral("T");
        vd[QStringLiteral("defaultProperties")] = vdef;
        QVariantList vb; QVariantMap vb1; vb1[QStringLiteral("sourceRef")] = QStringLiteral("a");
        vb1[QStringLiteral("targetProperty")] = QStringLiteral("a"); vb.append(vb1);
        vd[QStringLiteral("bindingModels")] = vb;
        controller.saveUserComponentType(vd);
        const QString v1 = findVer(QStringLiteral("user.test.versioned"));
        // 增加一条绑定 → 定义内容变化 → 自动升到 1.0.1
        QVariantList vb2 = vb; QVariantMap vb3; vb3[QStringLiteral("sourceRef")] = QStringLiteral("b");
        vb3[QStringLiteral("targetProperty")] = QStringLiteral("b"); vb2.append(vb3);
        vd[QStringLiteral("bindingModels")] = vb2;
        controller.saveUserComponentType(vd);
        const QString v2 = findVer(QStringLiteral("user.test.versioned"));
        const bool verOk = v1 == QStringLiteral("1.0.0") && v2 == QStringLiteral("1.0.1");
        record(QStringLiteral("model-version-bump"), verOk,
               verOk ? QStringLiteral("saveUserComponentType 定义变更自动升版本 1.0.0→1.0.1")
                     : QStringLiteral("版本未自动升级（v1=") + v1 + QStringLiteral(" v2=") + v2 + QStringLiteral(")"));
    }

    // 等待画布 Loader 加载 + ensureCanvasLoaded(Qt.callLater) 完成。
    QTimer::singleShot(800, &app, [&]() {
        QObject* canvas = findCanvas(root);
        if (canvas == nullptr) {
            record(QStringLiteral("canvas-ready"), false, QStringLiteral("pageHost.item 未就绪"));
            res.evidence[QStringLiteral("steps")] = steps;
            QFile f(outPath); if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(res.evidence).toJson());
            app.exit(1); return;
        }
        record(QStringLiteral("canvas-ready"), true, QStringLiteral("画布已加载"));

        // 阶段 B：向画布落位一个图元（id=obj-loop-1）。走生产 addCanvasWidget（写入画布真实
        // canvasWidgets，作为载入态与保存的同源真相；直接 setProperty 覆盖会被画布载入态重置、
        // 且不被 syncWidgetBindingsToCanvas/saveActivePage 同源消费，导致绑定不落盘——测试桩缺陷）。
        QMetaObject::invokeMethod(canvas, "addCanvasWidget",
            Q_ARG(QVariant, QVariant(QStringLiteral("泵电流"))),
            Q_ARG(QVariant, QVariant(10)),
            Q_ARG(QVariant, QVariant(20)),
            Q_ARG(QVariant, QVariant(QStringLiteral("obj-loop-1"))),
            Q_ARG(QVariant, QVariant()));
        const bool added = canvas->property("canvasWidgets").value<QVariantList>().size() == 1;
        if (!added) {
            record(QStringLiteral("add-widget"), false, QStringLiteral("画布 widgets 注入失败"));
            res.evidence[QStringLiteral("steps")] = steps;
            QFile f(outPath); if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(res.evidence).toJson());
            app.exit(1); return;
        }

        // 阶段 B 绑定：先经生产路径 addProjectTag 建立点位，再走 bindTagToSelectedObject。
        // bindTagToSelectedObject 有守卫：绑定源必须是当前工程的已定义点位；新建工程默认无点位，
        // 若跳过建点直接绑定会被正确拒绝，导致「保存后无绑定可落盘、重开断言失败」的假断点。
        // 建点与绑定后用属性快照断言两处真实状态，任一步失败都让该步骤 FAIL，
        // 避免无条件报成功掩盖真实缺陷。
        QVariantMap tagDef;
        tagDef[QStringLiteral("name")] = QStringLiteral("pump.current");
        tagDef[QStringLiteral("dataType")] = QStringLiteral("double");
        tagDef[QStringLiteral("unit")] = QStringLiteral("A");
        QMetaObject::invokeMethod(root, "addProjectTag",
                                  Q_ARG(QVariant, QVariant(tagDef)));
        // QML JS 函数的 bool 返回值经 Q_RETURN_ARG 不可靠；按既有模式用属性快照断言真实状态。
        const auto hasTag = [&]() {
            const QVariantList tags = root->property("projectTags").value<QVariantList>();
            for (const QVariant& t : tags)
                if (t.toMap().value(QStringLiteral("name")).toString()
                        == QStringLiteral("pump.current"))
                    return true;
            return false;
        };
        const bool tagAdded = hasTag();
        QVariant identity;
        QMetaObject::invokeMethod(root, "bindingIdentityForWidget", Q_RETURN_ARG(QVariant, identity),
            Q_ARG(QVariant, QVariant(QStringLiteral("obj-loop-1"))));
        QMetaObject::invokeMethod(root, "bindTagToWidget",
            Q_ARG(QVariant, identity),
            Q_ARG(QVariant, QVariant(QStringLiteral("pump.current"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("tag(pump).current"))),
            Q_ARG(QVariant, QVariant()));
        const auto hasBinding = [&]() {
            const QVariantMap ob = root->property("objectBindings").toMap();
            const QVariantList entries = ob.value(QStringLiteral("obj-loop-1")).toList();
            for (const QVariant& e : entries)
                if (e.toMap().value(QStringLiteral("sourceRef")).toString()
                        == QStringLiteral("pump.current"))
                    return true;
            return false;
        };
        const bool bound = hasBinding();
        record(QStringLiteral("add-widget"), tagAdded && bound,
               tagAdded && bound
                   ? QStringLiteral("已建点位 pump.current 并绑定到图元 obj-loop-1.value")
                   : QStringLiteral("建点或绑定失败：tagAdded=%1 bound=%2")
                         .arg(tagAdded).arg(bound));

        // 阶段 C：保存（经画布 saveCanvasLayout 落盘 .hy）。
        invokeVoid(root, "saveActivePage");
        const QString projectPath = canvas->property("canvasProjectPath").toString();
        const bool saved = !projectPath.isEmpty() && QFile::exists(projectPath);
        record(QStringLiteral("save"), saved,
               saved ? (QStringLiteral("已保存：") + projectPath)
                     : QStringLiteral("canvasProjectPath 为空或文件不存在"));
        if (!saved) {
            res.evidence[QStringLiteral("steps")] = steps;
            QFile f(outPath); if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(res.evidence).toJson());
            app.exit(1); return;
        }

        // #1177/#3077 阶段 C-publish：publish 正式发布链——经真实 ProjectDocumentController 导出
        // RuntimePackage（与 CLI --export-runtime-package 共用 buildRuntimePackage，逐字节一致），
        // 并独立校验产物结构 + 内容寻址哈希自洽（Runtime --package 摄取的同款契约）。
        {
            const QString pkgPath = QDir::tempPath() + QStringLiteral("/closed_loop_publish_package.json");
            const QVariantMap pub = controller.exportRuntimePackage(projectPath, pkgPath);
            const bool pubOk = pub.value(QStringLiteral("ok")).toBool();
            const QString contentHash = pub.value(QStringLiteral("contentHash")).toString();
            record(QStringLiteral("p23-publish-package"), pubOk && !contentHash.isEmpty(),
                   pubOk ? (QStringLiteral("publish 发布运行包成功：") + pkgPath
                            + QStringLiteral(" contentHash=") + contentHash)
                         : (QStringLiteral("发布失败：") + pub.value(QStringLiteral("error")).toString()));
            if (pubOk) {
                QFile pf(pkgPath);
                bool structuralOk = false;
                QString structDetail;
                if (pf.open(QIODevice::ReadOnly)) {
                    const QJsonDocument pd = QJsonDocument::fromJson(pf.readAll());
                    pf.close();
                    const QJsonObject p = pd.object();
                    const bool hasSchema = p.value(QStringLiteral("schemaVersion")).toString()
                        == QStringLiteral("huayan-runtime-package/1.0");
                    const bool hasHash = p.contains(QStringLiteral("contentHash"))
                        && !p.value(QStringLiteral("contentHash")).toString().isEmpty();
                    const bool hasBundle = p.contains(QStringLiteral("modelBundleJson"))
                        && p.value(QStringLiteral("modelBundleJson")).toString().size() > 0;
                    const bool hasManifest = p.contains(QStringLiteral("manifestJson"));
                    const QString recomputed = QString::fromLatin1(QCryptographicHash::hash(
                        p.value(QStringLiteral("modelBundleJson")).toString().toUtf8(),
                        QCryptographicHash::Sha256).toHex());
                    const bool hashMatch = recomputed == contentHash;
                    structuralOk = hasSchema && hasHash && hasBundle && hasManifest && hashMatch;
                    structDetail = QStringLiteral("schema=%1 hash=%2 bundle=%3 manifest=%4 hashMatch=%5")
                        .arg(hasSchema).arg(hasHash).arg(hasBundle).arg(hasManifest).arg(hashMatch);
                } else {
                    structDetail = QStringLiteral("无法读取产物文件");
                }
                record(QStringLiteral("p23-package-structure"), structuralOk, structDetail);
            }
        }

        // 阶段 D：重新打开（loadProject 在打开层敲定会话并落 projectOverview，显式进主画面投影画布）。
        invoke1(root, "openProjectAt", QVariant(projectPath));
        invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
        QTimer::singleShot(800, &app, [&, projectPath]() {
            QObject* canvas2 = findCanvas(root);
            if (canvas2 == nullptr) {
                record(QStringLiteral("reopen-load"), false, QStringLiteral("重开后画布未就绪"));
                res.evidence[QStringLiteral("steps")] = steps;
                QFile f(outPath); if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(res.evidence).toJson());
                app.exit(1); return;
            }

            const QVariant widgets = canvas2->property("canvasWidgets");
            const QVariantList wlist = widgets.value<QVariantList>();
            bool foundWidget = false;
            for (const QVariant& v : wlist) {
                const QVariantMap w = v.toMap();
                if (w[QStringLiteral("id")].toString() == QStringLiteral("obj-loop-1")) {
                    foundWidget = (w[QStringLiteral("type")].toString() == QStringLiteral("Button")
                                  && w[QStringLiteral("x")].toInt() == 10
                                  && w[QStringLiteral("y")].toInt() == 20);
                    break;
                }
            }
            record(QStringLiteral("reopen-widget"), foundWidget,
                   foundWidget ? QStringLiteral("重开后图元几何(x=10,y=20,type=Button)已恢复")
                               : QStringLiteral("重开后未找到 obj-loop-1 或几何不符"));

            // 阶段 D-绑定：从画布 widget 真实 bindingModels 读取。C++ 对 QML `var` 属性 objectBindings
            // 的 property() 快照不可靠（QML 内部重置后 C++ 读到陈旧值），而 canvasWidgets 由引擎跟踪、
            // marshaling 可靠（与 BindingLifecycle 的 bindingsOf 一致），更能反映重开后的真实运行态。
            bool foundBinding = false;
            for (const QVariant& v : wlist) {
                const QVariantMap w = v.toMap();
                if (w[QStringLiteral("id")].toString() == QStringLiteral("obj-loop-1")) {
                    const auto matchBm = [&](const QVariantList& lst) {
                        for (const QVariant& b : lst) {
                            const QVariantMap m = b.toMap();
                            if (m[QStringLiteral("sourceRef")].toString() == QStringLiteral("pump.current")
                                    && m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value"))
                                return true;
                        }
                        return false;
                    };
                    if (matchBm(w[QStringLiteral("bindingModels")].toList())
                            || matchBm(w[QStringLiteral("bindings")].toList()))
                        foundBinding = true;
                    break;
                }
            }
            record(QStringLiteral("reopen-binding"), foundBinding,
                   foundBinding ? QStringLiteral("重开后 Tag 绑定 pump.current→value 已恢复（画布 widget bindingModels）")
                                : QStringLiteral("重开后未恢复 obj-loop-1 绑定"));

            // 阶段 E0：回到 canvas，运行时断言「Insert」打开构件库选择器覆盖层
            // （资产复用垂直打通切片：onInsertRequested → libraryOverlay.visible=true）。
            invoke1(root, "activatePage", QVariant(QStringLiteral("canvas")));
            QTimer::singleShot(800, &app, [&, projectPath]() {
                QObject* p11 = findCanvas(root);
                QObject* overlay = p11 ? p11->findChild<QObject*>(QStringLiteral("libraryOverlay")) : nullptr;
                QObject* toolbar = p11 ? p11->findChild<QObject*>(QStringLiteral("canvasToolbar")) : nullptr;
                auto gotoP20 = [&, projectPath]() {
                    // 阶段 E：重开后进入画布会重新标脏；按产品规则先保存，再运行真实校验，
                    // 否则测试自身的顺序错误会被伪装成产品门控失败。
                    invokeVoid(root, "saveActivePage");
                    invokeVoid(root, "runValidation");
                    // 导航到 preview（预览与仿真），运行时断言修订投影反映真实当前工程
                    // 且绑定门控生效（预览模拟就绪切片：修订投影=当前工程本身）。
                    invoke1(root, "activatePage", QVariant(QStringLiteral("preview")));
                    QTimer::singleShot(800, &app, [&, projectPath]() {
                        QObject* p20 = findCanvas(root);
                        const QVariant curProj = root->property("currentProject");
                        const QString curProjId = curProj.toMap().value(QStringLiteral("projectId")).toString();
                        bool projOk = !curProjId.isEmpty() && p20 != nullptr;
                        bool revOk = false;
                        QString revDetail;
                        if (projOk) {
                            const QVariantList revs = p20->property("revisions").value<QVariantList>();
                            if (revs.size() == 1) {
                                const QVariantMap r0 = revs.first().toMap();
                                // The frozen preview identity is a four-part validated revision,
                                // not just projectId. Compare independently recorded authority.
                                const QString revisionId = r0.value(QStringLiteral("id")).toString();
                                const QJsonArray key = QJsonDocument::fromJson(revisionId.toUtf8()).array();
                                const QString authorityPath = root->property("currentProjectFilePath").toString();
                                const QString validationKey = root->property("validationFactKey").toString();
                                const bool idMatch = key.size() == 4 && key.at(0).toString() == curProjId
                                    && !authorityPath.isEmpty() && key.at(1).toString() == authorityPath
                                    && key.at(2).toInt(-1) == controller.editingRevision()
                                    && !validationKey.isEmpty() && key.at(3).toString() == validationKey
                                    && key.at(3).toString() == p20->property("validationFactKey").toString()
                                    && revisionId == p20->property("selectedRevision").toString();
                                const bool stateOk = r0.value(QStringLiteral("state")).toString() == QStringLiteral("validated")
                                    && root->property("validationRan").toBool() && !root->property("validationStale").toBool();
                                revOk = idMatch && stateOk;
                                revDetail = idMatch
                                    ? (stateOk ? QStringLiteral("修订投影与工程/路径/实际修订/有效校验事实完全吻合")
                                               : QStringLiteral("修订身份吻合但有效校验状态不满足"))
                                    : QStringLiteral("修订身份与权威工程/路径/修订/校验事实不符：") + revisionId;
                            } else {
                                revDetail = QStringLiteral("revisions 数量=%1(期望 1)").arg(revs.size());
                            }
                        } else {
                            revDetail = QStringLiteral("preview 未就绪或当前工程为空");
                        }
                        record(QStringLiteral("p20-sim-projection"), projOk && revOk, revDetail);

                        res.evidence[QStringLiteral("steps")] = steps;
                        res.evidence[QStringLiteral("projectPath")] = projectPath;
                        QFile f(outPath);
                        if (f.open(QIODevice::WriteOnly)) f.write(QJsonDocument(res.evidence).toJson());
                        if (res.ok) std::cout << "CLOSED_LOOP_PASS\n";
                        else std::cout << "CLOSED_LOOP_FAIL\n";
                        app.exit(res.ok ? 0 : 1);
                    });
                };
                if (overlay && toolbar) {
                    // 按钮 onClicked: root.insertRequested() 中 root=工具栏本身，发射的是工具栏的
                    // insertRequested 信号（与画布根 line 98 的同名信号是不同的对象）；故此处对工具栏发射，
                    // 以真实复刻「Insert 按钮 → 打开构件库选择器」的产品链路。
                    const bool invoked = invokeVoid(toolbar, "insertRequested");
                    // onInsertRequested 同步置 visible=true，200ms 足够。
                    QTimer::singleShot(200, &app, [&, overlay, p11, projectPath, gotoP20, invoked]() {
                        const bool vis = overlay->property("visible").toBool();
                        const bool ok = vis && invoked;
                        record(QStringLiteral("insert-open-library"), ok,
                               ok ? QStringLiteral("Insert 已打开构件库选择器覆盖层(libraryOverlay.visible=true)")
                                  : QStringLiteral("invoked=%1, visible=%2").arg(invoked).arg(vis));
                        if (ok) {
                            // 阶段 E0b：运行时断言「双击构件 → 落位画布」（资产复用闭环收口）。
                            QObject* panel = p11->findChild<QObject*>(QStringLiteral("libraryPanelContent"));
                            if (panel) {
                                const int before = p11->property("canvasWidgets").value<QVariantList>().size();
                                QVariantMap info;
                                info[QStringLiteral("fromAssetCatalog")] = false;
                                 // Double-click must supply the selected canonical type.
                                 // Omitting it is invalid under the real insertion contract.
                                 info[QStringLiteral("type")] = QStringLiteral("Button");
                                const bool dbl = QMetaObject::invokeMethod(
                                    panel, "doubleClicked",
                                    Q_ARG(QString, QStringLiteral("Button")),
                                    Q_ARG(QString, QStringLiteral("泵电流")),
                                    Q_ARG(QVariant, QVariant::fromValue(info)));
                                QTimer::singleShot(200, &app, [&, p11, before, gotoP20, dbl]() {
                                    const int after = p11->property("canvasWidgets").value<QVariantList>().size();
                                    const bool inserted = dbl && after == before + 1;
                                    record(QStringLiteral("insert-doubleclick-drop"), inserted,
                                           inserted ? QStringLiteral("双击构件已落位画布(canvasWidgets %1→%2)").arg(before).arg(after)
                                                    : QStringLiteral("dbl=%1, before=%2, after=%3").arg(dbl).arg(before).arg(after));
                                    gotoP20();
                                });
                            } else {
                                record(QStringLiteral("insert-doubleclick-drop"), false, QStringLiteral("libraryPanelContent 未找到"));
                                gotoP20();
                            }
                        } else {
                            gotoP20();
                        }
                    });
                } else {
                    QString why = p11 ? QStringLiteral("") : QStringLiteral("canvas 未就绪; ");
                    if (p11) {
                        if (!overlay) why += QStringLiteral("libraryOverlay 未找到; ");
                        if (!toolbar) why += QStringLiteral("canvasToolbar 未找到; ");
                    }
                    record(QStringLiteral("insert-open-library"), false, why);
                    gotoP20();
                }
            });
        });
    });

    return app.exec();
}
