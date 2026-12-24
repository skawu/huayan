#include <QByteArray>
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QGuiApplication>
#include <QImage>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMetaObject>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QSGRendererInterface>
#include <QSet>
#include <QSize>
#include <QString>
#include <QTimer>
#include <QVariant>
#include <QVariantList>
#include <functional>

namespace {

struct PageSpec {
    QString pageId;
    QString workspaceId;
};

// 固定页面 → 工作区映射（与 HyDesignerShell.workspaceIdForPage 一致）。
// 权威来源为已冻结 IA 基线 HY-UX-DES-002 v1.2：数据=dataSources–tags、逻辑=bindings–actionEditor、
// 运行配置=alarmRules–diagnostics（不得把历史 QML 导航反向提升为批准基线，#2991）。
const QVector<PageSpec> kPages = {
    { QStringLiteral("projectOverview"), QStringLiteral("project") },
    { QStringLiteral("modelDefinition"), QStringLiteral("model") },
    { QStringLiteral("canvas"), QStringLiteral("screen") },
    { QStringLiteral("bindings"), QStringLiteral("logic") },
    { QStringLiteral("alarmRules"), QStringLiteral("run") },
    { QStringLiteral("historyTrend"), QStringLiteral("run") },
    { QStringLiteral("validation"), QStringLiteral("run") },
    { QStringLiteral("diagnostics"), QStringLiteral("run") },
    { QStringLiteral("publish"), QStringLiteral("publish") },
};

QString sha256OfFile(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly))
        return QString();
    QCryptographicHash hash(QCryptographicHash::Sha256);
    if (!hash.addData(&f))
        return QString();
    return QString::fromLatin1(hash.result().toHex());
}

} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    // 平台插件直接复用 Qt SDK 目录（HUAYAN_QT_OFFSCREEN_PLUGIN_DIR 由 CMake 注入），不手工复制。
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    const QString primaryOutput = argc > 1
        ? QString::fromLocal8Bit(argv[1])
        : QDir::tempPath() + QStringLiteral("/designer-at02-shell-1920x1080.png");
    const QString outDir = QFileInfo(primaryOutput).absoluteDir().absolutePath();
    QDir().mkpath(outDir);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    if (window == nullptr) {
        return 1;
    }
    window->setWidth(1920);
    window->setHeight(1080);
    window->show();

    QJsonArray pagesJson;
    QStringList hashes;
    bool overallOk = true;
    int step = 0;

    // 顺序驱动：每个页面先真实路由，稳定等待后截图，再进入下一页。
    std::function<void()> driveNext = [&]() {
        if (step >= kPages.size()) {
            // 收尾。
            const QString overviewPath = outDir + QStringLiteral("/at02-overview-1920x1080.png");
            if (QFile::exists(overviewPath)) {
                QFile::remove(primaryOutput);
                QFile::copy(overviewPath, primaryOutput);
            }

            const QString manifestPath = outDir + QStringLiteral("/at02-visual-evidence.json");
            const int pageCount = pagesJson.size();
            QSet<QString> uniqueIds;
            bool manifestOk = (pageCount == 9);
            for (int i = 0; i < pagesJson.size(); ++i) {
                const QJsonObject o = pagesJson[i].toObject();
                uniqueIds.insert(o[QStringLiteral("pageId")].toString());
                const QString p = outDir + QLatin1Char('/') + o[QStringLiteral("path")].toString();
                const bool fileOk = QFile::exists(p)
                    && QImage(p).size() == QSize(1920, 1080)
                    && QFileInfo(p).size() > 0;
                if (!fileOk) manifestOk = false;
            }
            if (uniqueIds.size() != 9) manifestOk = false;
            QSet<QString> uniqueHashes(hashes.begin(), hashes.end());
            if (uniqueHashes.size() < 2) manifestOk = false;

            if (manifestOk) {
                QJsonObject root;
                root[QStringLiteral("head")] =
                    QString::fromLocal8Bit(qgetenv("AT02_EVIDENCE_HEAD"));
                root[QStringLiteral("width")] = 1920;
                root[QStringLiteral("height")] = 1080;
                root[QStringLiteral("pages")] = pagesJson;
                QJsonDocument doc(root);
                QFile mf(manifestPath);
                if (mf.open(QIODevice::WriteOnly)) {
                    mf.write(doc.toJson(QJsonDocument::Indented));
                    mf.close();
                } else {
                    manifestOk = false;
                }
            }

            app.exit((overallOk && manifestOk) ? 0 : 1);
            return;
        }

        const PageSpec& spec = kPages[step];
        const QString pageId = spec.pageId;

        // 固定页签状态：仅保留当前页面，避免九页连续累积导致截图不确定。
        window->setProperty("openTabs", QVariantList{QVariant(pageId)});

        // 通过真实路由切换，不得 setProperty 绕过。
        QVariant result;
        const bool invoked = QMetaObject::invokeMethod(
            window,
            "activatePage",
            Qt::DirectConnection,
            Q_RETURN_ARG(QVariant, result),
            Q_ARG(QVariant, QVariant(pageId)));

        const bool activated = invoked && result.toBool();
        const QString activePage = window->property("activePageId").toString();
        const QString activeWorkspace = window->property("activeWorkspaceId").toString();
        const bool routeOk = activated
            && activePage == pageId
            && activeWorkspace == spec.workspaceId;
        if (!routeOk)
            overallOk = false;

        // 路由后稳定等待，确保 Binding/Layout/字体/Shape/Image/Repeater/ListView 完成。
        QTimer::singleShot(450, window, [&, pageId, spec, routeOk]() {
            QImage image = window->grabWindow();
            const bool validSize = !image.isNull() && image.size() == QSize(1920, 1080);
            if (!validSize)
                overallOk = false;

            const QString fileName = QStringLiteral("at02-%1-1920x1080.png").arg(pageId);
            const QString filePath = outDir + QLatin1Char('/') + fileName;
            const bool saved = validSize && image.save(filePath, "PNG");
            const bool exists = QFile::exists(filePath);
            const qint64 bytes = exists ? QFileInfo(filePath).size() : 0;
            const bool sizeOk = bytes > 0;
            if (!saved || !exists || !sizeOk)
                overallOk = false;

            const QString hash = sha256OfFile(filePath);
            hashes.append(hash);

            QJsonObject entry;
            entry[QStringLiteral("pageId")] = pageId;
            entry[QStringLiteral("workspaceId")] = spec.workspaceId;
            entry[QStringLiteral("path")] = fileName;
            entry[QStringLiteral("width")] = 1920;
            entry[QStringLiteral("height")] = 1080;
            entry[QStringLiteral("bytes")] = static_cast<qint64>(bytes);
            entry[QStringLiteral("sha256")] = hash;
            entry[QStringLiteral("routeOk")] = routeOk;
            pagesJson.append(entry);

            ++step;
            QTimer::singleShot(100, window, driveNext);
        });
    };

    // 首帧渲染稳定等待后启动顺序驱动。
    QTimer::singleShot(600, window, driveNext);

    return app.exec();
}
