#include <QByteArray>
#include <QGuiApplication>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QStringList>
#include <QUrl>
#include <QVariant>

#include <iostream>

namespace {

bool invokeBool(QObject* target, const char* method, const QString& argument)
{
    QVariant result;
    const bool invoked = QMetaObject::invokeMethod(
        target,
        method,
        Q_RETURN_ARG(QVariant, result),
        Q_ARG(QVariant, QVariant{argument}));
    return invoked && result.toBool();
}

bool require(bool condition, const char* message)
{
    if (!condition) {
        std::cerr << message << '\n';
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.load(QUrl(QStringLiteral("qrc:/designer/qml/app/HyDesignerApp.qml")));

    if (!require(!engine.rootObjects().isEmpty(), "AT-02 shell root failed to load")) {
        return 1;
    }

    QObject* root = engine.rootObjects().constFirst();
    if (!require(root != nullptr, "AT-02 shell root is null")) {
        return 1;
    }
    if (!require(root->objectName() == QStringLiteral("HyDesignerShell"),
                 "unexpected AT-02 root object")) {
        return 1;
    }
    if (!require(root->property("workspaceCount").toInt() == 7,
                 "workspace count must be 7")) {
        return 1;
    }
    if (!require(root->property("pageCount").toInt() == 23,
                 "page count must be 23")) {
        return 1;
    }

    const QStringList workspaces{
        QStringLiteral("project"),
        QStringLiteral("model"),
        QStringLiteral("screen"),
        QStringLiteral("data"),
        QStringLiteral("logic"),
        QStringLiteral("run"),
        QStringLiteral("publish"),
    };
    for (const QString& workspace : workspaces) {
        if (!require(invokeBool(root, "activateWorkspace", workspace),
                     "workspace route is not reachable")) {
            return 1;
        }
        if (!require(root->property("activeWorkspaceId").toString() == workspace,
                     "workspace route did not update activeWorkspaceId")) {
            return 1;
        }
    }

    for (int number = 1; number <= 23; ++number) {
        const QString pageId = QStringLiteral("P%1").arg(number, 2, 10, QLatin1Char('0'));
        if (!require(invokeBool(root, "activatePage", pageId),
                     "page route is not reachable")) {
            return 1;
        }
        if (!require(root->property("activePageId").toString() == pageId,
                     "page route did not update activePageId")) {
            return 1;
        }
    }

    // Context preservation: each workspace must restore its most recently active page.
    if (!require(invokeBool(root, "activatePage", QStringLiteral("P08")),
                 "failed to activate model page")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("project")),
                 "failed to return to project workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("P04"),
                 "project workspace did not restore P04")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("model")),
                 "failed to restore model workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("P08"),
                 "model workspace did not restore P08")) {
        return 1;
    }

    return 0;
}
