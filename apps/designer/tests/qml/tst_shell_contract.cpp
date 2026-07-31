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
    // 上面的 P01~P23 遍历结束后，项目工作区最近打开的页面是它的最后一页 P06，
    // 模型工作区是 P09；随后显式激活 P08 使模型工作区的最近页变为 P08。
    if (!require(invokeBool(root, "activatePage", QStringLiteral("P08")),
                 "failed to activate model page")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("project")),
                 "failed to return to project workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("P06"),
                 "project workspace did not restore its most recent page P06")) {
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

    // 页签路由：直接跳到其它工作区的页面时，被离开工作区的上下文不得丢失。
    if (!require(invokeBool(root, "activatePage", QStringLiteral("P02")),
                 "failed to jump to a project page from the model workspace")) {
        return 1;
    }
    if (!require(root->property("activeWorkspaceId").toString() == QStringLiteral("project"),
                 "cross-workspace page jump did not switch the active workspace")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("model")),
                 "failed to switch back to the model workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("P08"),
                 "model workspace lost its context after a cross-workspace page jump")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("project")),
                 "failed to switch back to the project workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("P02"),
                 "project workspace did not restore the page opened via tab routing")) {
        return 1;
    }

    return 0;
}
