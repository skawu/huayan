#include <QTest>
#include <QCoreApplication>

#include "core/services/TagServiceAdapter.h"
#include "huayan/tagstore/InMemoryTagStore.h"
#include "core/services/runtimedatabridge.h"
#include "core/services/tagquality.h"

class TestRuntimeDataBridge : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase()
    {
        // 初始化测试环境
    }

    void cleanupTestCase()
    {
        // 清理测试环境
    }

    void testHasTag()
    {
        // 创建 canonical TagServiceAdapter
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 测试不存在的 tag
        QVERIFY(!bridge.hasTag("non_existent_tag"));

        // 注册并添加一个 tag
        tagService.registerTag("test_tag", "int");
        tagService.updateTagValue("test_tag", 123);
        // 测试存在的 tag
        QVERIFY(bridge.hasTag("test_tag"));
    }

    void testGetTagValue()
    {
        // 创建 canonical TagServiceAdapter
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 注册并添加一个 tag
        tagService.registerTag("test_tag", "int");
        tagService.updateTagValue("test_tag", 123);
        // 测试获取 tag 值
        QCOMPARE(bridge.getTagValue("test_tag").toInt(), 123);

        // 测试获取不存在的 tag 值
        QCOMPARE(bridge.getTagValue("non_existent_tag"), QVariant());
    }

    void testUpdateTagValue()
    {
        // 创建 canonical TagServiceAdapter
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 注册并更新 tag 值
        tagService.registerTag("test_tag", "int");
        QVERIFY(bridge.updateTagValue("test_tag", 456));
        // 测试 tag 值是否更新
        QCOMPARE(bridge.getTagValue("test_tag").toInt(), 456);
    }

    void testGetAllTags()
    {
        // 创建 canonical TagServiceAdapter
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 注册并添加几个 tag
        tagService.registerTag("tag1", "int");
        tagService.updateTagValue("tag1", 1);
        tagService.registerTag("tag2", "int");
        tagService.updateTagValue("tag2", 2);
        tagService.registerTag("tag3", "int");
        tagService.updateTagValue("tag3", 3);

        // 测试获取所有 tag
        // canonical store 起始为空：注册 3 个后 getAllTags 恰好包含这 3 个
        QStringList tags = bridge.getAllTags();
        QVERIFY(tags.contains("tag1"));
        QVERIFY(tags.contains("tag2"));
        QVERIFY(tags.contains("tag3"));
        QCOMPARE(tags.size(), 3);
    }

    void testSnapshot()
    {
        // 创建 canonical TagServiceAdapter
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 注册并添加几个 tag
        tagService.registerTag("tag1", "int");
        tagService.updateTagValue("tag1", 1);
        tagService.registerTag("tag2", "int");
        tagService.updateTagValue("tag2", 2);

        // 测试获取快照
        QVariantMap snapshot = bridge.snapshot();
        QVERIFY(snapshot.contains("tag1"));
        QVERIFY(snapshot.contains("tag2"));
        QCOMPARE(snapshot["tag1"].toMap()["value"], QVariant(1));
        QCOMPARE(snapshot["tag2"].toMap()["value"], QVariant(2));
    }

    void testTagValueChangedSignal()
    {
        // 创建 canonical TagServiceAdapter
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 连接信号
        QString changedTag;
        QVariant changedValue;
        connect(&bridge, &RuntimeDataBridge::tagValueChanged, this, [&](const QString &name, const QVariant &value) {
            changedTag = name;
            changedValue = value;
        });

        // 注册并更新 tag 值
        tagService.registerTag("test_tag", "int");
        tagService.updateTagValue("test_tag", 789);

        // 测试信号是否触发
        QCOMPARE(changedTag, QString("test_tag"));
        QCOMPARE(changedValue.toInt(), 789);
    }

    void testReadTagValueWithSourcePath()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        const QVariantList tags = {
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("overview_header_payload")},
                {QStringLiteral("dataType"), QStringLiteral("object")},
                {QStringLiteral("value"), QVariantMap{
                     {QStringLiteral("title"), QStringLiteral("V1 Overview")},
                     {QStringLiteral("subtitle"), QStringLiteral("Data Bridge Driven")}
                 }}
            },
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("camera_tile_visible")},
                {QStringLiteral("dataType"), QStringLiteral("bool")},
                {QStringLiteral("value"), true}
            },
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("video_alarm_rows")},
                {QStringLiteral("dataType"), QStringLiteral("array")},
                {QStringLiteral("value"), QVariantList{
                     QVariantMap{
                         {QStringLiteral("time"), QStringLiteral("18:24")},
                         {QStringLiteral("state"), QStringLiteral("alarm")}
                     }
                 }}
            }
        };
        QString loadError;
        QVERIFY2(tagService.loadFromVariantList(tags, &loadError), qPrintable(loadError));

        RuntimeDataBridge bridge(&tagService);

        QCOMPARE(bridge.readTagValue("overview_header_payload", "value.title").toString(), QString("V1 Overview"));
        QCOMPARE(bridge.readTagValue("camera_tile_visible", "value").toBool(), true);
        QCOMPARE(bridge.readTagValue("video_alarm_rows", "value.0.state").toString(), QString("alarm"));

        const QVariant fallback = bridge.readTagValue("overview_header_payload", "value.notFound", QString("fallback"));
        QCOMPARE(fallback.toString(), QString("fallback"));
    }
    void testQualityCacheSyncViaSignal()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        tagService.registerTag(QStringLiteral("quality.check"), QStringLiteral("double"));
        tagService.updateTagValue(QStringLiteral("quality.check"), 50.0);

        RuntimeDataBridge bridge(&tagService);
        QVariantMap info = bridge.getTagInfo(QStringLiteral("quality.check"));
        QVERIFY(!info.isEmpty());

        int stateNotices = 0;
        int valueNotices = 0;
        QObject::connect(&bridge, &RuntimeDataBridge::tagRuntimeStateChanged, &bridge,
            [&](const QString &name) {
                if (name == QStringLiteral("quality.check")) ++stateNotices;
            });
        QObject::connect(&bridge, &RuntimeDataBridge::tagValueChanged, &bridge,
            [&](const QString &, const QVariant &) { ++valueNotices; });

        // 通过元对象调用 quality 处理，模拟协议适配器 quality 信号。
        QMetaObject::invokeMethod(&bridge, "handleTagQualityReceived",
            Qt::DirectConnection,
            Q_ARG(QString, QStringLiteral("quality.check")),
            Q_ARG(int, static_cast<int>(TagQuality::Bad)),
            Q_ARG(QString, QString()));

        // TagService 与 RuntimeDataBridge 缓存均应保存 quality。
        QCOMPARE(tagService.getTagQuality(QStringLiteral("quality.check")), QString::number(static_cast<int>(TagQuality::Bad)));
        info = bridge.getTagInfo(QStringLiteral("quality.check"));
        QCOMPARE(info.value(QStringLiteral("quality")).toInt(), static_cast<int>(TagQuality::Bad));
        const QVariantMap snapshotInfo = bridge.snapshot().value(QStringLiteral("quality.check")).toMap();
        QCOMPARE(snapshotInfo.value(QStringLiteral("quality")).toInt(), static_cast<int>(TagQuality::Bad));
        QVERIFY(stateNotices > 0);
        QCOMPARE(valueNotices, 0);
        QCOMPARE(bridge.getTagValue(QStringLiteral("quality.check")).toDouble(), 50.0);
    }

    void testQualityWithOutOfRangeValue()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        tagService.registerTag(QStringLiteral("quality.clamp"), QStringLiteral("double"));
        RuntimeDataBridge bridge(&tagService);

        // 发送越界 quality 值（999），应被钳位为 Unknown
        QMetaObject::invokeMethod(&bridge, "handleTagQualityReceived",
            Qt::DirectConnection,
            Q_ARG(QString, QStringLiteral("quality.clamp")),
            Q_ARG(int, 999),
            Q_ARG(QString, QString()));
        QCOMPARE(tagService.getTagQuality(QStringLiteral("quality.clamp")), QString::number(static_cast<int>(TagQuality::Unknown)));
    }
    void testApplySourceConnectivityMarksStaleAndSignals()
    {
        huayan::tagstore::InMemoryTagStore tagStore;
        TagServiceAdapter tagService(tagStore, tagStore, nullptr);
        tagService.registerTag(QStringLiteral("t1"), QStringLiteral("int"));
        // 注入一个 Good 样本 → observed + Fresh
        QVERIFY(tagService.updateRuntimeSample(QStringLiteral("t1"), QVariant(42),
            SampleQuality::Good, 0, QStringLiteral("src")));

        RuntimeDataBridge bridge(&tagService);
        QVariantMap info = bridge.getTagInfo(QStringLiteral("t1"));
        QCOMPARE(info.value(QStringLiteral("freshness")).toString(), QStringLiteral("fresh"));

        // 监听连接态变更信号
        int lastConn = -1;
        int sigCount = 0;
        connect(&bridge, &RuntimeDataBridge::sourceConnectivityChanged, this,
            [&](int c) { lastConn = c; ++sigCount; });

        // 断连（Disconnected=3）→ 已观测样本应变 stale，并仅发一次信号
        bridge.applySourceConnectivity(TagConnectivity::Disconnected);
        QCOMPARE(sigCount, 1);
        QCOMPARE(lastConn, static_cast<int>(TagConnectivity::Disconnected));
        QCOMPARE(bridge.sourceConnectivity(), static_cast<int>(TagConnectivity::Disconnected));

        info = bridge.getTagInfo(QStringLiteral("t1"));
        QCOMPARE(info.value(QStringLiteral("freshness")).toString(), QStringLiteral("stale"));

        // 恢复连接（Connected=2）→ 不把 stale 改回 fresh（仅新样本可恢复）
        bridge.applySourceConnectivity(TagConnectivity::Connected);
        QCOMPARE(bridge.sourceConnectivity(), static_cast<int>(TagConnectivity::Connected));
        info = bridge.getTagInfo(QStringLiteral("t1"));
        QCOMPARE(info.value(QStringLiteral("freshness")).toString(), QStringLiteral("stale"));
    }
};

QTEST_MAIN(TestRuntimeDataBridge)
#include "test_runtimedatabridge.moc"
