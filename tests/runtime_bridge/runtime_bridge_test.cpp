#include "../../apps/runtime/src/bridge/HyRuntimeBridge.h"

#include <QSignalSpy>
#include <QTest>

class HyRuntimeBridgeTest : public QObject {
    Q_OBJECT

private slots:
    void emitsQtPropertyUpdateFromCoreBindingUpdate()
    {
        huayan::Runtime::HyRuntimeBridge bridge;
        QSignalSpy spy(&bridge, SIGNAL(propertyUpdateRequested(QString,QString,QString,QVariant)));

        huayan::Binding::HyBindingUpdate update;
        update.pageId = "main";
        update.componentId = "motorCurrentText";
        update.propertyName = "text";
        update.value = 12.5;

        bridge.onBindingUpdated(update);

        QCOMPARE(spy.count(), 1);
        const auto args = spy.takeFirst();
        QCOMPARE(args.at(0).toString(), QStringLiteral("main"));
        QCOMPARE(args.at(1).toString(), QStringLiteral("motorCurrentText"));
        QCOMPARE(args.at(2).toString(), QStringLiteral("text"));
        QCOMPARE(args.at(3).toDouble(), 12.5);
    }
};

QTEST_MAIN(HyRuntimeBridgeTest)
#include "runtime_bridge_test.moc"
