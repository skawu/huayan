#include <QSignalSpy>
#include <QTest>

#include "uibridge/actionexecutor.h"
#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"

class RuntimeTargetObject : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString text READ text WRITE setText)
    Q_PROPERTY(bool visible READ isVisible WRITE setVisible)

public:
    QString text() const { return m_text; }
    void setText(const QString &text) { m_text = text; }

    bool isVisible() const { return m_visible; }
    void setVisible(bool visible) { m_visible = visible; }

private:
    QString m_text;
    bool m_visible = true;
};

class RuntimeSceneRoot : public QObject
{
    Q_OBJECT

public:
    QString selectedPageId() const { return m_selectedPageId; }

    Q_INVOKABLE bool selectPage(const QString &pageId)
    {
        if (pageId != QStringLiteral("detail-page")) return false;
        m_selectedPageId = pageId;
        return true;
    }

private:
    QString m_selectedPageId;
};

class TestActionExecutor : public QObject
{
    Q_OBJECT

private slots:
    void testWriteTagUsesSignalValue()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        tagService.registerTag(QStringLiteral("operator.command"), QStringLiteral("string"));
        RuntimeDataBridge dataBridge(&tagService);
        ActionExecutor executor;
        RuntimeTargetObject source;

        executor.setDataBridge(&dataBridge);

        QVariantMap params;
        params.insert(QStringLiteral("tag"), QStringLiteral("operator.command"));
        params.insert(QStringLiteral("useSignalValue"), true);

        QVariantMap action;
        action.insert(QStringLiteral("id"), QStringLiteral("write-command"));
        action.insert(QStringLiteral("type"), QStringLiteral("writeTag"));
        action.insert(QStringLiteral("parameters"), params);

        QSignalSpy executedSpy(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failedSpy(&executor, &ActionExecutor::actionFailed);

        executor.registerActions({action}, &source);
        executor.executeAction(QStringLiteral("write-command"), QStringLiteral("start"));

        QCOMPARE(tagService.getTagValue(QStringLiteral("operator.command")).toString(), QStringLiteral("start"));
        QCOMPARE(executedSpy.count(), 1);
        QCOMPARE(failedSpy.count(), 0);
    }

    void testSetPropertyUpdatesTarget()
    {
        ActionExecutor executor;
        RuntimeTargetObject target;
        target.setObjectName(QStringLiteral("target-card"));

        QVariantMap params;
        params.insert(QStringLiteral("targetId"), QStringLiteral("target-card"));
        params.insert(QStringLiteral("property"), QStringLiteral("text"));
        params.insert(QStringLiteral("value"), QStringLiteral("acknowledged"));

        QVariantMap action;
        action.insert(QStringLiteral("id"), QStringLiteral("set-card-text"));
        action.insert(QStringLiteral("type"), QStringLiteral("setProperty"));
        action.insert(QStringLiteral("params"), params);

        QSignalSpy executedSpy(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failedSpy(&executor, &ActionExecutor::actionFailed);

        executor.registerActions({action}, &target);
        executor.executeAction(QStringLiteral("set-card-text"));

        QCOMPARE(target.text(), QStringLiteral("acknowledged"));
        QCOMPARE(executedSpy.count(), 1);
        QCOMPARE(failedSpy.count(), 0);
    }

    void testSwitchPageInvokesRuntimeScene()
    {
        ActionExecutor executor;
        RuntimeSceneRoot sceneRoot;
        RuntimeTargetObject source;
        sceneRoot.setObjectName(QStringLiteral("sceneRoot"));
        source.setParent(&sceneRoot);

        QVariantMap params;
        params.insert(QStringLiteral("pageId"), QStringLiteral("detail-page"));

        QVariantMap action;
        action.insert(QStringLiteral("id"), QStringLiteral("switch-detail"));
        action.insert(QStringLiteral("type"), QStringLiteral("switchPage"));
        action.insert(QStringLiteral("params"), params);

        QSignalSpy executedSpy(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failedSpy(&executor, &ActionExecutor::actionFailed);

        executor.registerActions({action}, &source);
        executor.executeAction(QStringLiteral("switch-detail"));

        QCOMPARE(sceneRoot.selectedPageId(), QStringLiteral("detail-page"));
        QCOMPARE(executedSpy.count(), 1);
        QCOMPARE(failedSpy.count(), 0);
        params.insert(QStringLiteral("pageId"), QStringLiteral("unknown-page"));
        action.insert(QStringLiteral("id"), QStringLiteral("switch-unknown"));
        action.insert(QStringLiteral("params"), params);
        executor.registerActions({action}, &source);
        executor.executeAction(QStringLiteral("switch-unknown"));
        QCOMPARE(sceneRoot.selectedPageId(), QStringLiteral("detail-page"));
        QCOMPARE(executedSpy.count(), 1);
        QCOMPARE(failedSpy.count(), 1);
    }

    void testFailureDoesNotEmitExecuted()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        RuntimeDataBridge dataBridge(&tagService);
        ActionExecutor executor;
        RuntimeTargetObject source;

        executor.setDataBridge(&dataBridge);

        QVariantMap params;
        params.insert(QStringLiteral("tagName"), QStringLiteral("missing.tag"));
        params.insert(QStringLiteral("value"), 1);

        QVariantMap action;
        action.insert(QStringLiteral("id"), QStringLiteral("write-missing"));
        action.insert(QStringLiteral("type"), QStringLiteral("writeTag"));
        action.insert(QStringLiteral("params"), params);

        QSignalSpy executedSpy(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failedSpy(&executor, &ActionExecutor::actionFailed);

        executor.registerActions({action}, &source);
        executor.executeAction(QStringLiteral("write-missing"));

        QCOMPARE(executedSpy.count(), 0);
        QCOMPARE(failedSpy.count(), 1);
    }

    void testWriteTagRejectsStaleInputTag()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        QVERIFY(tagService.registerTag(QStringLiteral("operator.command"), QStringLiteral("string")));
        QVERIFY(tagService.registerTag(QStringLiteral("sensor.input"), QStringLiteral("double")));
        QVERIFY(tagService.updateTagValueWithQuality(QStringLiteral("sensor.input"), 42.0, TagQuality::Stale));

        RuntimeDataBridge dataBridge(&tagService);
        ActionExecutor executor;
        RuntimeTargetObject source;
        executor.setDataBridge(&dataBridge);

        QVariantMap params;
        params.insert(QStringLiteral("tag"), QStringLiteral("operator.command"));
        params.insert(QStringLiteral("inputTag"), QStringLiteral("sensor.input"));
        params.insert(QStringLiteral("value"), QStringLiteral("start"));

        QVariantMap action;
        action.insert(QStringLiteral("id"), QStringLiteral("write-from-stale-input"));
        action.insert(QStringLiteral("type"), QStringLiteral("writeTag"));
        action.insert(QStringLiteral("params"), params);

        QSignalSpy executedSpy(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failedSpy(&executor, &ActionExecutor::actionFailed);

        executor.registerActions({action}, &source);
        executor.executeAction(QStringLiteral("write-from-stale-input"));

        QCOMPARE(tagService.getTagValue(QStringLiteral("operator.command")).toString(), QString());
        QCOMPARE(executedSpy.count(), 0);
        QCOMPARE(failedSpy.count(), 1);
        QVERIFY(failedSpy.takeFirst().at(1).toString().contains(QStringLiteral("stale")));
    }

    void testWriteTagRejectsUnsafeInputTagAfterBridgeCacheWasCreated_data()
    {
        QTest::addColumn<int>("quality");
        QTest::addColumn<QString>("expectedState");

        QTest::newRow("stale") << static_cast<int>(TagQuality::Stale) << QStringLiteral("freshness=stale");
        QTest::newRow("bad") << static_cast<int>(TagQuality::Bad) << QStringLiteral("quality=bad");
        QTest::newRow("disconnected") << static_cast<int>(TagQuality::Disconnected) << QStringLiteral("connectivity=disconnected");
    }

    void testWriteTagRejectsUnsafeInputTagAfterBridgeCacheWasCreated()
    {
        QFETCH(int, quality);
        QFETCH(QString, expectedState);

        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        QVERIFY(tagService.registerTag(QStringLiteral("operator.command"), QStringLiteral("string")));
        QVERIFY(tagService.registerTag(QStringLiteral("sensor.input"), QStringLiteral("double")));
        QVERIFY(tagService.updateTagValueWithQuality(QStringLiteral("sensor.input"), 42.0, TagQuality::Good));

        RuntimeDataBridge dataBridge(&tagService);
        QVERIFY(tagService.updateTagQuality(QStringLiteral("sensor.input"), static_cast<TagQuality>(quality)));

        ActionExecutor executor;
        RuntimeTargetObject source;
        executor.setDataBridge(&dataBridge);

        QVariantMap params;
        params.insert(QStringLiteral("tag"), QStringLiteral("operator.command"));
        params.insert(QStringLiteral("inputTag"), QStringLiteral("sensor.input"));
        params.insert(QStringLiteral("value"), QStringLiteral("start"));

        QVariantMap action;
        action.insert(QStringLiteral("id"), QStringLiteral("write-from-unsafe-input"));
        action.insert(QStringLiteral("type"), QStringLiteral("writeTag"));
        action.insert(QStringLiteral("params"), params);

        QSignalSpy executedSpy(&executor, &ActionExecutor::actionExecuted);
        QSignalSpy failedSpy(&executor, &ActionExecutor::actionFailed);

        executor.registerActions({action}, &source);
        executor.executeAction(QStringLiteral("write-from-unsafe-input"));

        QCOMPARE(tagService.getTagValue(QStringLiteral("operator.command")).toString(), QString());
        QCOMPARE(executedSpy.count(), 0);
        QCOMPARE(failedSpy.count(), 1);
        const QString failure = failedSpy.takeFirst().at(1).toString();
        QVERIFY2(failure.contains(QStringLiteral("is not confirmed live")), qPrintable(failure));
        QVERIFY2(failure.contains(expectedState), qPrintable(failure));
    }
};

QTEST_MAIN(TestActionExecutor)

#include "test_actionexecutor.moc"
