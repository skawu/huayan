// #3102 / PR #3097：真实 Runtime QML 的连接设置按钮点击回归。
//
// 用 QTest 在真实 qrc:/apps/runtime/qml/app/HyRuntimeWindow.qml 上点击
// runtimeConnectionSettingsButton，并断言 Dialog 打开、受控正式包 URL 只读、
// 未授权时连接按钮禁用。这里只模拟 mqttDataBridge 的只读合同属性，不建立
// 生产签名信任根，也不把该测试当作正式环境连线。

#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickItem>
#include <QQuickStyle>
#include <QQuickWindow>
#include <QSignalSpy>
#include <QTest>

#include <QVariantMap>

namespace {

class BridgeStub : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool connected READ connected CONSTANT)
    Q_PROPERTY(QString brokerUrl READ brokerUrl CONSTANT)
    Q_PROPERTY(bool packageBrokerGuardEnabled READ packageBrokerGuardEnabled CONSTANT)
    Q_PROPERTY(bool approvedBrokerConfigured READ approvedBrokerConfigured CONSTANT)
    Q_PROPERTY(bool mockMode READ mockMode CONSTANT)
    Q_PROPERTY(int sourceConnectivity READ sourceConnectivity CONSTANT)

public:
    bool connected() const { return false; }
    QString brokerUrl() const { return QStringLiteral("tcp://approved.example:1883"); }
    bool packageBrokerGuardEnabled() const { return true; }
    bool approvedBrokerConfigured() const { return false; }
    bool mockMode() const { return false; }
    int sourceConnectivity() const { return 0; }
    Q_INVOKABLE QVariantMap getTagInfo(const QString&) const { return {}; }
};

class TagStub : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE QStringList getAllTags() const
    {
        return {QStringLiteral("flow_rate"), QStringLiteral("pressure")};
    }
    Q_INVOKABLE QVariantMap getTagInfo(const QString&) const { return {}; }
};

class BindingStub : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE QStringList bindingIds() const { return {}; }
};

class ProjectLoaderStub : public QObject
{
    Q_OBJECT
    Q_PROPERTY(bool ok READ ok CONSTANT)
    Q_PROPERTY(QString loadMessage READ loadMessage CONSTANT)
    Q_PROPERTY(QString loadDetail READ loadDetail CONSTANT)

public:
    bool ok() const { return true; }
    QString loadMessage() const { return {}; }
    QString loadDetail() const { return {}; }
};

class BrokerSettingsTest : public QObject
{
    Q_OBJECT

private slots:
    void formalPackageRequiresAuthorization();
};

void BrokerSettingsTest::formalPackageRequiresAuthorization()
{
    BridgeStub bridge;
    TagStub tags;
    BindingStub bindings;
    ProjectLoaderStub projectLoader;

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperty(QStringLiteral("mqttDataBridge"), &bridge);
    engine.rootContext()->setContextProperty(QStringLiteral("runtimeDataBridge"), &bridge);
    engine.rootContext()->setContextProperty(QStringLiteral("tagManager"), &tags);
    engine.rootContext()->setContextProperty(QStringLiteral("bindingEngine"), &bindings);
    engine.rootContext()->setContextProperty(QStringLiteral("runtimeProjectLoader"), &projectLoader);
    engine.rootContext()->setContextProperty(QStringLiteral("runtimeMockTagBackendActive"), false);
    engine.rootContext()->setContextProperty(QStringLiteral("runtimeProjectLoadState"),
                                             QStringLiteral("canonical-project-loaded"));
    engine.rootContext()->setContextProperty(QStringLiteral("huayanProductVersion"),
                                             QStringLiteral("0.0.0-test"));

    const QByteArray harness = R"QML(
import QtQuick
import QtQuick.Controls
ApplicationWindow {
    id: harness
    width: 1366
    height: 768
    visible: true
    color: "#0B1220"
    Loader {
        id: productionWindowLoader
        anchors.fill: parent
        source: "qrc:/apps/runtime/qml/app/HyRuntimeWindow.qml"
        onLoaded: {
            item.runtimeState = "running"
            item.projectDocument = ({
                name: "QTest Project",
                entryPageId: "p1",
                designResolution: { width: 1366, height: 768 },
                pages: [{
                    id: "p1",
                    title: "QTest Page",
                    templateType: "overview",
                    width: 1366,
                    height: 768,
                    items: []
                }]
            })
        }
    }
}
)QML";

    engine.loadData(harness);
    QVERIFY2(!engine.rootObjects().isEmpty(), "test harness failed to load");
    QQuickWindow* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    QVERIFY2(window, "test harness root is not a QQuickWindow");
    window->requestActivate();
    QTest::qWait(200);

    QObject* buttonObject =
        window->findChild<QObject*>(QStringLiteral("runtimeConnectionSettingsButton"));
    QVERIFY2(buttonObject, "production connection settings button not found");
    QQuickItem* buttonItem = qobject_cast<QQuickItem*>(buttonObject);
    QVERIFY2(buttonItem, "connection settings button is not a QQuickItem");
    QVERIFY2(window->isVisible(), "test window must be visible");
    QVERIFY2(buttonItem->isVisible(), "connection settings button must remain visible");
    QVERIFY2(buttonItem->isEnabled(), "connection settings button must be enabled");
    QTRY_VERIFY_WITH_TIMEOUT(buttonItem->width() > 0 && buttonItem->height() > 0, 2000);

    QSignalSpy clickedSpy(buttonObject, SIGNAL(clicked()));
    QVERIFY2(clickedSpy.isValid(), "connection settings clicked() signal missing");
    QTest::qWait(1200);
    const QPointF center = buttonItem->mapToScene(
        QPointF(buttonItem->width() / 2.0, buttonItem->height() / 2.0));
    qInfo() << "clicking connection settings at" << center
            << "button size" << buttonItem->size();
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, center.toPoint());
    QTRY_COMPARE_WITH_TIMEOUT(clickedSpy.count(), 1, 2000);
    QTest::qWait(100);

    QObject* dialog =
        window->findChild<QObject*>(QStringLiteral("runtimeConnectionSettingsDialog"));
    QVERIFY2(dialog, "production connection settings Dialog not found");
    QTRY_VERIFY_WITH_TIMEOUT(dialog->property("visible").toBool(), 2000);
    QCOMPARE(dialog->property("packageRestricted").toBool(), true);
    QCOMPARE(dialog->property("brokerAuthorized").toBool(), false);

    QObject* urlField = window->findChild<QObject*>(QStringLiteral("runtimeBrokerUrlField"));
    QVERIFY2(urlField, "broker URL field not found");
    QCOMPARE(urlField->property("readOnly").toBool(), true);
    QCOMPARE(urlField->property("text").toString(),
             QStringLiteral("tcp://approved.example:1883"));

    QObject* connectButton =
        window->findChild<QObject*>(QStringLiteral("runtimeBrokerConnectButton"));
    QVERIFY2(connectButton, "broker connect button not found");
    QCOMPARE(connectButton->property("enabled").toBool(), false);
    QCOMPARE(connectButton->property("text").toString(), QString::fromUtf8("待授权"));

    // Closing the real Dialog must not mutate the approved URL or its guard flags.
    dialog->setProperty("visible", false);
    QTest::qWait(50);
    QCOMPARE(urlField->property("text").toString(),
             QStringLiteral("tcp://approved.example:1883"));
    QCOMPARE(dialog->property("packageRestricted").toBool(), true);
    QCOMPARE(dialog->property("brokerAuthorized").toBool(), false);
}

} // namespace

int main(int argc, char** argv)
{
    qputenv("QT_QPA_PLATFORM", "offscreen");
    QGuiApplication app(argc, argv);
    QQuickStyle::setStyle(QStringLiteral("Basic"));
    BrokerSettingsTest test;
    return QTest::qExec(&test, argc, argv);
}

#include "tst_runtime_broker_settings.moc"
