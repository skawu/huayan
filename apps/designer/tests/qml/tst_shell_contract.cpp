#include <QByteArray>
#include <QGuiApplication>
#include <QJsonDocument>
#include <QMetaObject>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QString>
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

QStringList invokeStringList(QObject* target, const char* method)
{
    QVariant result;
    const bool invoked = QMetaObject::invokeMethod(
        target,
        method,
        Q_RETURN_ARG(QVariant, result));
    if (!invoked)
        return QStringList{};
    return result.toStringList();
}

// lastPageByWorkspace / openTabs 为 QML var 属性，持有 JS 引用类型。
// 判断“调用非法路由后未变化”必须按值快照，不能持有引用。
QString snapshotVariant(const QVariant& value)
{
    return QString::fromUtf8(
        QJsonDocument::fromVariant(value).toJson(QJsonDocument::Compact));
}

QString invokeObjectTabKey(QObject* root, const QString& kind,
                           const QString& objectId, const QString& pageId)
{
    QVariant result;
    const bool ok = QMetaObject::invokeMethod(
        root, "objectTabKey", Q_RETURN_ARG(QVariant, result),
        Q_ARG(QVariant, QVariant{kind}), Q_ARG(QVariant, QVariant{objectId}),
        Q_ARG(QVariant, QVariant{pageId}), Q_ARG(QVariant, QVariant{QString{}}));
    return ok ? result.toString() : QString{};
}

bool invokeActivateObjectTab(QObject* root, const QString& kind,
                             const QString& objectId, const QString& pageId,
                             const QString& title)
{
    return QMetaObject::invokeMethod(
        root, "activateObjectTab",
        Q_ARG(QVariant, QVariant{kind}), Q_ARG(QVariant, QVariant{objectId}),
        Q_ARG(QVariant, QVariant{pageId}), Q_ARG(QVariant, QVariant{title}),
        Q_ARG(QVariant, QVariant{QString{}}));
}

bool invokeCloseObjectTab(QObject* root, const QString& key)
{
    return QMetaObject::invokeMethod(
        root, "closeObjectTab", Q_ARG(QVariant, QVariant{key}));
}

}  // namespace

int main(int argc, char* argv[])
{
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    // offscreen 平台插件直接复用 Qt SDK 目录（HUAYAN_QT_OFFSCREEN_PLUGIN_DIR 由 CMake 注入），
    // 不依赖手工复制 qoffscreen DLL，也不将其加入正式产品安装包。
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));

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

    // 遍历生产壳的语义 pageIds()（不再动态拼接原型编号）。
    const QStringList allSemanticPages = invokeStringList(root, "pageIds");
    if (!require(allSemanticPages.size() == 23,
                 "semantic pageIds() must expose 23 official pages")) return 1;
    for (const QString& pageId : allSemanticPages) {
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
    // 上面的 welcome~publish 遍历结束后，项目工作区最近打开的页面是它的最后一页 projectSettings，
    // 模型工作区是 modelInstances；随后显式激活 modelDefinition 使模型工作区的最近页变为 modelDefinition。
    if (!require(invokeBool(root, "activatePage", QStringLiteral("modelDefinition")),
                 "failed to activate model page")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("project")),
                 "failed to return to project workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("projectSettings"),
                 "project workspace did not restore its most recent page projectSettings")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("model")),
                 "failed to restore model workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("modelDefinition"),
                 "model workspace did not restore modelDefinition")) {
        return 1;
    }

    // 页签路由：直接跳到其它工作区的页面时，被离开工作区的上下文不得丢失。
    if (!require(invokeBool(root, "activatePage", QStringLiteral("projectNew")),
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
    if (!require(root->property("activePageId").toString() == QStringLiteral("modelDefinition"),
                 "model workspace lost its context after a cross-workspace page jump")) {
        return 1;
    }
    if (!require(invokeBool(root, "activateWorkspace", QStringLiteral("project")),
                 "failed to switch back to the project workspace")) {
        return 1;
    }
    if (!require(root->property("activePageId").toString() == QStringLiteral("projectNew"),
                 "project workspace did not restore the page opened via tab routing")) {
        return 1;
    }

    // Visiting ordinary workspace views repeatedly must not create permanent tabs.
    // Home and drawing can remain open; only the current collection is transient.
    for (int pass = 0; pass < 2; ++pass) {
        for (const auto& workspace : QStringList{"project", "model", "screen", "data", "logic", "run", "publish"}) {
            const bool moved = invokeBool(root, "activateWorkspace", workspace);
            if (!require(moved, "workspace navigation must remain reachable")) return 1;
        }
        if (!require(root->property("openTabs").toList().size() <= 3,
                     "ordinary navigation must not accumulate document tabs")) return 1;
    }
    // Collection page closure uses the same command as title/close and Ctrl+W.
    if (!require(invokeBool(root, "closeEditorSession", root->property("activeSessionKey").toString()),
                 "ordinary page must have a close command")) return 1;

    // ---- unassigned fallback 契约：仅无有效页面时的 UI 占位，不是正式路由。----
    // 运行时验证，不得用源码字符串搜索代替。
    const QStringList officialPages = invokeStringList(root, "pageIds");
    if (!require(officialPages.size() == 23,
                 "pageIds() must return exactly 23 official pages")) {
        return 1;
    }
    if (!require(!officialPages.contains(QStringLiteral("unassigned")),
                 "pageIds() must not contain the unassigned fallback")) {
        return 1;
    }

    {
        const QString beforeWorkspace = root->property("activeWorkspaceId").toString();
        const QString beforePage = root->property("activePageId").toString();
        const QString beforeTabs = snapshotVariant(root->property("openTabs"));

        if (!require(!invokeBool(root, "activatePage", QStringLiteral("unassigned")),
                     "activatePage(\"unassigned\") must return false")) {
            return 1;
        }
        if (!require(root->property("activeWorkspaceId").toString() == beforeWorkspace,
                     "activatePage(\"unassigned\") must not change activeWorkspaceId")) {
            return 1;
        }
        if (!require(root->property("activePageId").toString() == beforePage,
                     "activatePage(\"unassigned\") must not change activePageId")) {
            return 1;
        }
        if (!require(snapshotVariant(root->property("openTabs")) == beforeTabs,
                     "activatePage(\"unassigned\") must not add a fallback tab")) {
            return 1;
        }
    }

    // ---- 非法路由无污染契约：不存在的工作区/页面不得产生任何伪状态。----
    // 放在合法路由与上下文恢复验证之后，确保比对的是被填充过的真实状态而非初始状态。
    {
        const QString beforeWorkspace = root->property("activeWorkspaceId").toString();
        const QString beforePage = root->property("activePageId").toString();
        const QString beforeLastByWs = snapshotVariant(root->property("lastPageByWorkspace"));
        const QString beforeTabs = snapshotVariant(root->property("openTabs"));

        if (!require(!invokeBool(root, "activateWorkspace", QStringLiteral("nonexistent")),
                     "activateWorkspace(\"nonexistent\") must return false")) {
            return 1;
        }
        if (!require(root->property("activeWorkspaceId").toString() == beforeWorkspace &&
                         root->property("activePageId").toString() == beforePage &&
                         snapshotVariant(root->property("lastPageByWorkspace")) == beforeLastByWs &&
                         snapshotVariant(root->property("openTabs")) == beforeTabs,
                     "activateWorkspace(\"nonexistent\") must not mutate any routing state")) {
            return 1;
        }

        if (!require(!invokeBool(root, "activatePage", QStringLiteral("P99")),
                     "activatePage(\"P99\") must return false")) {
            return 1;
        }
        if (!require(root->property("activeWorkspaceId").toString() == beforeWorkspace &&
                         root->property("activePageId").toString() == beforePage &&
                         snapshotVariant(root->property("lastPageByWorkspace")) == beforeLastByWs &&
                         snapshotVariant(root->property("openTabs")) == beforeTabs,
                     "activatePage(\"P99\") must not mutate any routing state")) {
            return 1;
        }
    }

    // ---- 对象编辑会话：同名异类消歧、唯一活动身份、关闭后继 ----
    {
        const QString kindObject = QStringLiteral("industrialObject");
        const QString kindApp = QStringLiteral("industrialApp");
        const QString sameId = QStringLiteral("session-dual-identity");
        const QString page = QStringLiteral("modelInstances");

        const QString keyObject = invokeObjectTabKey(root, kindObject, sameId, page);
        const QString keyApp = invokeObjectTabKey(root, kindApp, sameId, page);
        if (!require(keyObject != keyApp,
                     "same ID across kinds must produce distinct object tab keys")) return 1;

        if (!require(invokeActivateObjectTab(root, kindObject, sameId, page,
                                             QStringLiteral("对象实例")),
                     "activate first object tab")) return 1;
        if (!require(invokeActivateObjectTab(root, kindApp, sameId, page,
                                             QStringLiteral("应用实例")),
                     "activate second object tab")) return 1;

        const QVariantList tabs = root->property("objectTabs").toList();
        if (!require(tabs.size() == 2,
                     "same ID across kinds must open two distinct object tabs")) return 1;

        const QString activeKey = root->property("activeSessionKey").toString();
        if (!require(activeKey == keyApp,
                     "exactly one active editor session identity must be exposed")) return 1;
        if (!require(root->property("duplicateEditorSessionCount").toInt() == 0,
                     "one page must not show both collection and object sessions")) return 1;

        if (!require(invokeCloseObjectTab(root, keyApp),
                     "close active object tab")) return 1;
        if (!require(root->property("activeSessionKey").toString() == keyObject,
                     "closing active tab must activate the unique successor")) return 1;
        if (!require(root->property("duplicateEditorSessionCount").toInt() == 0,
                     "successor must keep only one visible session per page")) return 1;
        if (!require(invokeCloseObjectTab(root, keyObject),
                     "close remaining object tab")) return 1;
        if (!require(root->property("activeSessionKey").toString() == "page|" + page,
                     "closing last object tab must return to the collection session")) return 1;

        // A/B 双对象：集合导航与跨页返回必须保持可见活动页签指向同一对象会话。
        const QString objectA = QStringLiteral("object-A");
        const QString objectB = QStringLiteral("object-B");
        const QString keyA = invokeObjectTabKey(root, kindObject, objectA, page);
        const QString keyB = invokeObjectTabKey(root, kindObject, objectB, page);
        if (!require(keyA != keyB, "distinct object ids must have distinct session keys")) return 1;
        if (!require(invokeActivateObjectTab(root, kindObject, objectA, page,
                                             QStringLiteral("A")),
                     "open object A session")) return 1;
        if (!require(invokeActivateObjectTab(root, kindObject, objectB, page,
                                             QStringLiteral("B")),
                     "open object B session")) return 1;
        if (!require(root->property("activeSessionKey").toString() == keyB &&
                         root->property("activeSessionVisible").toBool() &&
                         root->property("activeSessionMatchesSelection").toBool(),
                     "active tab must be the visible B session matching the edited object")) return 1;
        if (!require(invokeBool(root, "activatePage", page),
                     "same-page collection navigation")) return 1;
        if (!require(root->property("activeSessionVisible").toBool() &&
                         root->property("activeSessionKey").toString() == keyB &&
                         root->property("activeSessionMatchesSelection").toBool(),
                     "same-page collection navigation must keep B tab and B object in sync")) return 1;
        if (!require(invokeBool(root, "activatePage", QStringLiteral("dataSources")),
                     "navigate to another page")) return 1;
        if (!require(invokeBool(root, "activatePage", page),
                     "cross-page return")) return 1;
        if (!require(root->property("activeSessionVisible").toBool() &&
                         root->property("activeSessionKey").toString() == keyB &&
                         root->property("activeSessionMatchesSelection").toBool(),
                     "cross-page return must restore B tab and B object in sync")) return 1;
    }

    return 0;
}
