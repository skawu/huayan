// ─────────────────────────────────────────────────────────────────────────────
// CLASSIFICATION: prototype-review / non-production
//   TD-05 / #2717（HR-06 Authority 冻结）：本入口仅用于原型评审证据采集，
//   **不是** Designer 生产入口，不得进入产品出厂路径。
// ─────────────────────────────────────────────────────────────────────────────
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QDebug>
#include <QDir>
#include <QWindow>

int main(int argc, char *argv[]) {
    QGuiApplication app(argc, argv);
    app.setApplicationName("Huayan Designer");
    // #2825 ②：版本必须取自构建期唯一权威（`HUAYAN_PRODUCT_VERSION`），不得硬编码。
    app.setApplicationVersion(QStringLiteral(HUAYAN_PRODUCT_VERSION));

    QQmlApplicationEngine engine;

    // 设置 import 路径，使 QML 中相对路径 import 能通过 qrc 解析
    // 与生产入口 `apps/designer/src/main.cpp` 的 import 路径设置保持一致
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.addImportPath(QStringLiteral(":/"));

    const QString appDir = QCoreApplication::applicationDirPath();
    engine.addImportPath(appDir);
    engine.addImportPath(appDir + QStringLiteral("/qml"));
    engine.addImportPath(QDir(appDir).filePath(QStringLiteral("../qml")));

    // 收集 QML 警告
    QObject::connect(
        &engine, &QQmlApplicationEngine::warnings, &app,
        [](const QList<QQmlError> &warnings) {
            for (const QQmlError &w : warnings)
                qWarning() << "QML warning:" << w.toString();
        });

    const QUrl url(QStringLiteral("qrc:/apps/designer/qml/app/HyPrototypeReviewApp.qml"));

    QObject::connect(
        &engine, &QQmlApplicationEngine::objectCreated, &app,
        [url](QObject *obj, const QUrl &objUrl) {
            if (!obj && objUrl == url) {
                qCritical() << "Failed to create root object:" << url;
                QCoreApplication::exit(-1);
            }
        },
        Qt::DirectConnection);

    qInfo() << "Launching prototype review app from" << url;
    engine.load(url);

    if (engine.rootObjects().isEmpty()) {
        qCritical() << "No root objects after loading" << url;
        return -1;
    }

    // 显示窗口
    QObject *root = engine.rootObjects().constFirst();
    QWindow *window = qobject_cast<QWindow *>(root);
    if (window) {
        window->show();
        qInfo() << "Prototype review window shown";
    } else if (QMetaObject::invokeMethod(root, "show")) {
        qInfo() << "Prototype review window shown via show()";
    }

    return app.exec();
}
