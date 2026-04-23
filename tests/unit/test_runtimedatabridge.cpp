#include <QTest>
#include <QCoreApplication>

#include "core/services/mocktagservice.h"
#include "core/services/runtimedatabridge.h"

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
        // 创建 MockTagService
        MockTagService tagService;
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 测试不存在的 tag
        QVERIFY(!bridge.hasTag("non_existent_tag"));

        // 添加一个 tag
        tagService.updateTagValue("test_tag", 123);
        // 测试存在的 tag
        QVERIFY(bridge.hasTag("test_tag"));
    }

    void testGetTagValue()
    {
        // 创建 MockTagService
        MockTagService tagService;
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 添加一个 tag
        tagService.updateTagValue("test_tag", 123);
        // 测试获取 tag 值
        QCOMPARE(bridge.getTagValue("test_tag"), QVariant(123));

        // 测试获取不存在的 tag 值
        QCOMPARE(bridge.getTagValue("non_existent_tag"), QVariant());
    }

    void testUpdateTagValue()
    {
        // 创建 MockTagService
        MockTagService tagService;
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 更新 tag 值
        QVERIFY(bridge.updateTagValue("test_tag", 456));
        // 测试 tag 值是否更新
        QCOMPARE(bridge.getTagValue("test_tag"), QVariant(456));
    }

    void testGetAllTags()
    {
        // 创建 MockTagService
        MockTagService tagService;
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 添加几个 tag
        tagService.updateTagValue("tag1", 1);
        tagService.updateTagValue("tag2", 2);
        tagService.updateTagValue("tag3", 3);

        // 测试获取所有 tag
        QStringList tags = bridge.getAllTags();
        QVERIFY(tags.contains("tag1"));
        QVERIFY(tags.contains("tag2"));
        QVERIFY(tags.contains("tag3"));
        QCOMPARE(tags.size(), 3);
    }

    void testSnapshot()
    {
        // 创建 MockTagService
        MockTagService tagService;
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 添加几个 tag
        tagService.updateTagValue("tag1", 1);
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
        // 创建 MockTagService
        MockTagService tagService;
        // 创建 RuntimeDataBridge
        RuntimeDataBridge bridge(&tagService);

        // 连接信号
        QString changedTag;
        QVariant changedValue;
        connect(&bridge, &RuntimeDataBridge::tagValueChanged, this, [&](const QString &name, const QVariant &value) {
            changedTag = name;
            changedValue = value;
        });

        // 更新 tag 值
        tagService.updateTagValue("test_tag", 789);

        // 测试信号是否触发
        QCOMPARE(changedTag, QString("test_tag"));
        QCOMPARE(changedValue, QVariant(789));
    }
};

QTEST_MAIN(TestRuntimeDataBridge)
#include "test_runtimedatabridge.moc"