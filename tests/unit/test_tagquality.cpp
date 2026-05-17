#include <QSignalSpy>
#include <QTest>

#include "core/services/tagquality.h"
#include "core/services/mocktagservice.h"

class TestTagQuality : public QObject
{
    Q_OBJECT

private:
    MockTagService *m_tagService = nullptr;

private slots:
    void initTestCase()
    {
        m_tagService = new MockTagService(this);
        m_tagService->registerTag("test.temp", "double");
        m_tagService->registerTag("test.pressure", "double");
    }

    void cleanupTestCase()
    {
        m_tagService = nullptr;
    }

    void testInitialQualityIsUnknown()
    {
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("unknown"));
    }

    void testUpdateValueSetsGoodQuality()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);

        m_tagService->updateTagValue("test.temp", 25.5);

        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("good"));

        // 首次更新 should emit quality change from unknown -> good
        QVERIFY(qualitySpy.count() >= 1);
    }

    void testUpdateValueWithQuality()
    {
        m_tagService->updateTagValue("test.temp", 30.0);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("good"));

        // 更新相同质量不触发信号
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);
        m_tagService->updateTagValue("test.temp", 30.0);
        QCOMPARE(qualitySpy.count(), 0);
    }

    void testUpdateTagQualityDirectly()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);

        bool ok = m_tagService->updateTagQuality("test.pressure", TagQuality::Stale);
        QVERIFY(ok);
        QCOMPARE(m_tagService->getTagQuality("test.pressure"), QStringLiteral("stale"));
        QCOMPARE(qualitySpy.count(), 1);

        // 再次设为相同值不触发信号
        ok = m_tagService->updateTagQuality("test.pressure", TagQuality::Stale);
        QVERIFY(ok);
        QCOMPARE(qualitySpy.count(), 1);
    }

    void testQualityStateTransitions()
    {
        QSignalSpy qualitySpy(m_tagService, &ITagService::tagQualityChanged);

        // Good -> Bad
        m_tagService->updateTagValueWithQuality("test.temp", 30.0, TagQuality::Bad);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("bad"));

        // Bad -> Disconnected
        m_tagService->updateTagQuality("test.temp", TagQuality::Disconnected);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("disconnected"));

        // Disconnected -> Good
        m_tagService->updateTagValueWithQuality("test.temp", 30.0, TagQuality::Good);
        QCOMPARE(m_tagService->getTagQuality("test.temp"), QStringLiteral("good"));

        QVERIFY(qualitySpy.count() >= 3);
    }

    void testStringConversions()
    {
        QCOMPARE(tagQualityToString(TagQuality::Good), QStringLiteral("good"));
        QCOMPARE(tagQualityToString(TagQuality::Bad), QStringLiteral("bad"));
        QCOMPARE(tagQualityToString(TagQuality::Stale), QStringLiteral("stale"));
        QCOMPARE(tagQualityToString(TagQuality::Unknown), QStringLiteral("unknown"));
        QCOMPARE(tagQualityToString(TagQuality::Disconnected), QStringLiteral("disconnected"));

        QCOMPARE(tagQualityFromString("good"), TagQuality::Good);
        QCOMPARE(tagQualityFromString("bad"), TagQuality::Bad);
        QCOMPARE(tagQualityFromString("stale"), TagQuality::Stale);
        QCOMPARE(tagQualityFromString("unknown"), TagQuality::Unknown);
        QCOMPARE(tagQualityFromString("disconnected"), TagQuality::Disconnected);
        QCOMPARE(tagQualityFromString("invalid"), TagQuality::Unknown);
    }

    void testGetTagInfoIncludesQuality()
    {
        m_tagService->updateTagValue("test.pressure", 101.3);
        QVariantMap info = m_tagService->getTagInfo("test.pressure");

        QVERIFY(info.contains("quality"));
        QCOMPARE(info.value("quality").toString(), QStringLiteral("good"));
    }

    void testQualityForNonexistentTag()
    {
        QCOMPARE(m_tagService->getTagQuality("nonexistent"), QString());
        bool ok = m_tagService->updateTagQuality("nonexistent", TagQuality::Good);
        QVERIFY(!ok);
    }

    void testTagQualityEventStructure()
    {
        TagQualityEvent event;
        event.tagName = QStringLiteral("test.event");
        event.oldQuality = TagQuality::Unknown;
        event.newQuality = TagQuality::Good;
        event.source = QStringLiteral("modbus");

        QCOMPARE(event.tagName, QStringLiteral("test.event"));
        QCOMPARE(event.oldQuality, TagQuality::Unknown);
        QCOMPARE(event.newQuality, TagQuality::Good);
        QCOMPARE(event.source, QStringLiteral("modbus"));
    }
};

QTEST_MAIN(TestTagQuality)
#include "test_tagquality.moc"
