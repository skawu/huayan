#include <QGuiApplication>
#include <QQuickView>
#include <QQuickItem>
#include <QCoreApplication>
#include <QQmlEngine>
#include <QQmlError>
#include <QImage>
#include <QFile>
#include <QDir>
#include <cstdio>

// AT-03 视觉证据渲染（offscreen）。
// 生成 6 张截图：泵站板 1920x1080、三档缩放、锚点管道细节、状态矩阵。
// 截图来自真实 Qt/QML 渲染，非人工拼图。

int main(int argc, char** argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(QStringLiteral("HuayanDesigner.At03.Evidence"));

    const QString outDir = (argc > 1) ? QString::fromUtf8(argv[1]) : QDir::currentPath();
    QDir().mkpath(outDir);

    auto render = [&](const QString& qmlPath, const QString& outName, int w, int h, qreal dpr,
                      const QVariantMap& props = {}) {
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
        for (auto it = props.begin(); it != props.end(); ++it)
            root->setProperty(it.key().toUtf8().constData(), it.value());
        view.resize(w, h);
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

    // 1) 泵站板 1920x1080
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/PumpStationBoard.qml"),
                    QStringLiteral("at03-pump-station-1920x1080.png"), 1920, 1080, 1.0,
                    {{"scalePct", 100}});
    // 2) 缩放 100%
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/PumpStationBoard.qml"),
                    QStringLiteral("at03-pump-station-scale-100.png"), 960, 540, 1.0,
                    {{"scalePct", 100}});
    // 3) 缩放 75%
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/PumpStationBoard.qml"),
                    QStringLiteral("at03-pump-station-scale-75.png"), 720, 405, 1.0,
                    {{"scalePct", 75}});
    // 4) 缩放 50%
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/PumpStationBoard.qml"),
                    QStringLiteral("at03-pump-station-scale-50.png"), 480, 270, 1.0,
                    {{"scalePct", 50}});
    // 5) 锚点/管道细节（放大泵+管道）
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/PumpStationBoard.qml"),
                    QStringLiteral("at03-anchor-pipeline-detail.png"), 640, 360, 1.0,
                    {{"scalePct", 150}});
    // 6) 状态矩阵
    allOk &= render(QStringLiteral("qrc:/Huayan/Designer/Assets/SemanticStateMatrix.qml"),
                    QStringLiteral("at03-semantic-state-matrix.png"), 1920, 1080, 1.0);

    return allOk ? 0 : 1;
}
