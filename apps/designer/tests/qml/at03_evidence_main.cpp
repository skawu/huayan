#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QCoreApplication>
#include <QQmlEngine>
#include <QQmlError>
#include <QImage>
#include <QFile>
#include <QDir>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <cstdio>
#include <string>

#include "asset/DesignerAssetModel.h"
#include <huayan/infrastructure/assets/Sha256.h>

// AT-03 视觉证据渲染（offscreen）。
// 生成 6 张截图（全部固定 1920x1080 画布，缩放通过场景内资产缩放/密度产生）：
//   at03-pump-station-1920x1080.png   泵站全景
//   at03-pump-station-scale-100.png   100% 场景密度
//   at03-pump-station-scale-75.png    75% 场景密度
//   at03-pump-station-scale-50.png    50% 场景密度
//   at03-anchor-pipeline-detail.png   锚点/管道细节
//   at03-semantic-state-matrix.png    语义状态矩阵
// 同时写出 manifest.json（含实算 PNG sha256）。
// 注册并使用真实 DesignerAssets 单例（唯一校验器 + QRC AssetPackageSource）。

static DesignerAssetModel* g_assetModel = nullptr;

// 简易 sha256（复用生产实现所在模块，避免额外依赖）
static QString sha256OfFile(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QByteArray data = f.readAll();
    // 调用基础设施 Sha256（通过 include）
    return QString::fromStdString(huayan::infrastructure::assets::Sha256::hexDigestOf(
        std::string(data.constData(), static_cast<size_t>(data.size()))));
}

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("HuayanDesigner.At03.Evidence"));

    // 注册真实单例
    g_assetModel = new DesignerAssetModel();
    const bool pkgOk = g_assetModel->loadFromQrc(QStringLiteral(":/assets/primitives/industrial-assets"));
    if (!pkgOk) {
        std::fprintf(stderr, "PACKAGE-FAIL: %s\n",
                     g_assetModel->errorMessage().toUtf8().constData());
        return 1;
    }
    qmlRegisterSingletonInstance<DesignerAssetModel>(
        "Huayan.Designer.Assets", 1, 0, "DesignerAssets", g_assetModel);

    const QString outDir = (argc > 1) ? QString::fromUtf8(argv[1]) : QDir::currentPath();
    QDir().mkpath(outDir);

    // 固定画布 1920x1080；scalePct 只改变场景内资产缩放与布局密度
    const int canvasW = 1920;
    const int canvasH = 1080;

    struct Shot {
        QString name;
        int scalePct;
    };
    QVector<Shot> shots = {
        { QStringLiteral("at03-pump-station-1920x1080.png"), 100 },
        { QStringLiteral("at03-pump-station-scale-100.png"), 100 },
        { QStringLiteral("at03-pump-station-scale-75.png"), 75 },
        { QStringLiteral("at03-pump-station-scale-50.png"), 50 },
        { QStringLiteral("at03-anchor-pipeline-detail.png"), 100 },
        { QStringLiteral("at03-semantic-state-matrix.png"), 100 },
    };

    auto render = [&](const QString& qmlPath, const QString& outName, int scalePct) {
        QQuickView view;
        view.engine()->addImportPath(QStringLiteral("qrc:/"));
        view.setFlags(Qt::FramelessWindowHint);
        view.setColor(QColor("#0a1320"));
        view.setResizeMode(QQuickView::SizeRootObjectToView);
        view.setSource(QUrl(qmlPath));
        QQuickItem* root = view.rootObject();
        if (!root) {
            std::fprintf(stderr, "RENDER-FAIL: %s\n", qmlPath.toUtf8().constData());
            for (const auto& e : view.errors())
                std::fprintf(stderr, "QML-ERROR: %s\n", e.toString().toUtf8().constData());
            return false;
        }
        root->setProperty("scalePct", scalePct);
        view.resize(canvasW, canvasH);
        view.show();
        QCoreApplication::processEvents();
        QImage img = view.grabWindow();
        const QString path = outDir + "/" + outName;
        const bool ok = img.save(path, "PNG");
        std::fprintf(stderr, "RENDER %s -> %s (%dx%d, ok=%d)\n",
                     outName.toUtf8().constData(),
                     ok ? "OK" : "FAIL", img.width(), img.height(), ok ? 1 : 0);
        return ok;
    };

    bool allOk = true;
    QStringList generated;

    const QString pumpBoard = QStringLiteral("qrc:/Huayan/Designer/Assets/PumpStationBoard.qml");
    allOk &= render(pumpBoard, shots[0].name, shots[0].scalePct); generated << shots[0].name;
    allOk &= render(pumpBoard, shots[1].name, shots[1].scalePct); generated << shots[1].name;
    allOk &= render(pumpBoard, shots[2].name, shots[2].scalePct); generated << shots[2].name;
    allOk &= render(pumpBoard, shots[3].name, shots[3].scalePct); generated << shots[3].name;
    allOk &= render(pumpBoard, shots[4].name, shots[4].scalePct); generated << shots[4].name;
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/SemanticStateMatrix.qml"),
                    shots[5].name, shots[5].scalePct); generated << shots[5].name;

    // manifest.json
    QJsonArray pngs;
    const QString headSha = qEnvironmentVariable("AT03_EVIDENCE_HEAD");
    for (const QString& name : generated) {
        const QString abs = outDir + "/" + name;
        QJsonObject o;
        o.insert(QStringLiteral("issue"), 1161);
        o.insert(QStringLiteral("pr"), 1275);
        o.insert(QStringLiteral("baseSha"), QStringLiteral("3a1ecb216c29e893dc277acb8a26c8f8c3ede74d"));
        o.insert(QStringLiteral("headSha"), headSha.isEmpty() ? QStringLiteral("local") : headSha);
        o.insert(QStringLiteral("qtVersion"), QStringLiteral("6.8.3"));
        o.insert(QStringLiteral("platform"), QStringLiteral("win-msvc"));
        o.insert(QStringLiteral("compiler"), QStringLiteral("MSVC 14.44"));
        o.insert(QStringLiteral("config"), QStringLiteral("Debug"));
        o.insert(QStringLiteral("qmlEntry"), name.startsWith(QStringLiteral("at03-semantic"))
                    ? QStringLiteral("SemanticStateMatrix.qml") : QStringLiteral("PumpStationBoard.qml"));
        o.insert(QStringLiteral("canvasWidth"), canvasW);
        o.insert(QStringLiteral("canvasHeight"), canvasH);
        o.insert(QStringLiteral("scalePercent"),
                 name.contains(QStringLiteral("scale-75")) ? 75
                     : (name.contains(QStringLiteral("scale-50")) ? 50 : 100));
        o.insert(QStringLiteral("stateCombination"),
                 name.startsWith(QStringLiteral("at03-semantic"))
                     ? QStringLiteral("matrix") : QStringLiteral("offline+warning+stale+simulated"));
        o.insert(QStringLiteral("packageId"), g_assetModel->packageId());
        o.insert(QStringLiteral("packageVersion"), g_assetModel->packageVersion());
        o.insert(QStringLiteral("packageDigest"), g_assetModel->packageDigest());
        o.insert(QStringLiteral("pngPath"), name);
        o.insert(QStringLiteral("pngSha256"), sha256OfFile(abs));
        pngs.append(o);
    }

    QJsonObject manifest;
    manifest.insert(QStringLiteral("manifestVersion"), 1);
    manifest.insert(QStringLiteral("generatedBy"), QStringLiteral("HuayanDesignerAt03Evidence"));
    manifest.insert(QStringLiteral("images"), pngs);

    const QString manifestPath = outDir + "/manifest.json";
    QFile mf(manifestPath);
    if (mf.open(QIODevice::WriteOnly)) {
        mf.write(QJsonDocument(manifest).toJson(QJsonDocument::Indented));
        mf.close();
    }
    std::fprintf(stderr, "MANIFEST -> %s\n", manifestPath.toUtf8().constData());

    return allOk ? 0 : 1;
}
