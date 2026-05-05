#include <QTest>

#include "core/services/runtimedatabridge.h"
#include "core/services/statictagservice.h"

class TestRuntimeDataBridge : public QObject
{
    Q_OBJECT

private:
    static RuntimeDataBridge createBridge(StaticTagService &tagService)
    {
        const QVariantList tags = {
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("overview.header")},
                {QStringLiteral("dataType"), QStringLiteral("object")},
                {QStringLiteral("value"), QVariantMap{
                     {QStringLiteral("title"), QStringLiteral("V1 Overview")},
                     {QStringLiteral("subtitle"), QStringLiteral("Bridge Driven")}
                 }}
            },
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("video.rows")},
                {QStringLiteral("dataType"), QStringLiteral("array")},
                {QStringLiteral("value"), QVariantList{
                     QVariantMap{
                         {QStringLiteral("time"), QStringLiteral("18:24")},
                         {QStringLiteral("state"), QStringLiteral("alarm")}
                     },
                     QVariantMap{
                         {QStringLiteral("time"), QStringLiteral("18:25")},
                         {QStringLiteral("state"), QStringLiteral("warning")}
                     }
                 }}
            },
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("pump.running")},
                {QStringLiteral("dataType"), QStringLiteral("bool")},
                {QStringLiteral("value"), true}
            }
        };

        QString errorMessage;
        const bool loaded = tagService.loadFromVariantList(tags, &errorMessage);
        Q_ASSERT_X(loaded, "TestRuntimeDataBridge::createBridge", qPrintable(errorMessage));
        return RuntimeDataBridge(&tagService);
    }

private slots:
    void testReadTagValueWithValidSourcePath()
    {
        StaticTagService tagService;
        RuntimeDataBridge bridge = createBridge(tagService);

        QCOMPARE(bridge.readTagValue(QStringLiteral("overview.header"), QStringLiteral("value.title")).toString(),
                 QStringLiteral("V1 Overview"));
        QCOMPARE(bridge.readTagValue(QStringLiteral("pump.running"), QStringLiteral("value")).toBool(), true);
        QCOMPARE(bridge.readTagValue(QStringLiteral("video.rows"), QStringLiteral("value.1.state")).toString(),
                 QStringLiteral("warning"));
    }

    void testReadTagValueRejectsInvalidSourcePath()
    {
        StaticTagService tagService;
        RuntimeDataBridge bridge = createBridge(tagService);

        QCOMPARE(
            bridge.readTagValue(QStringLiteral("video.rows"),
                                QStringLiteral("value.invalid.state"),
                                QStringLiteral("bad-index")).toString(),
            QStringLiteral("bad-index"));

        QCOMPARE(
            bridge.readTagValue(QStringLiteral("video.rows"),
                                QStringLiteral("value.4.state"),
                                QStringLiteral("out-of-range")).toString(),
            QStringLiteral("out-of-range"));

        QCOMPARE(
            bridge.readTagValue(QStringLiteral("overview.header"),
                                QStringLiteral("value.title.extra"),
                                QStringLiteral("scalar-traversal")).toString(),
            QStringLiteral("scalar-traversal"));
    }

    void testReadTagValueRejectsMissingTagOrField()
    {
        StaticTagService tagService;
        RuntimeDataBridge bridge = createBridge(tagService);

        QCOMPARE(
            bridge.readTagValue(QStringLiteral("overview.header"),
                                QStringLiteral("value.notFound"),
                                QStringLiteral("field-missing")).toString(),
            QStringLiteral("field-missing"));

        QCOMPARE(
            bridge.readTagValue(QStringLiteral("missing.tag"),
                                QStringLiteral("value.title"),
                                QStringLiteral("tag-missing")).toString(),
            QStringLiteral("tag-missing"));
    }
};

QTEST_MAIN(TestRuntimeDataBridge)
#include "test_runtimedatabridge.moc"
