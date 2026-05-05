#include <QTest>

#include "core/services/statictagservice.h"

class TestStaticTagService : public QObject
{
    Q_OBJECT

private slots:
    void testLoadFromVariantListRejectsDuplicateTags()
    {
        StaticTagService service;
        const QVariantList tags = {
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("shared.flow.rate")},
                {QStringLiteral("dataType"), QStringLiteral("number")},
                {QStringLiteral("value"), 42.5}
            },
            QVariantMap{
                {QStringLiteral("name"), QStringLiteral("shared.flow.rate")},
                {QStringLiteral("dataType"), QStringLiteral("number")},
                {QStringLiteral("value"), 43.0}
            }
        };

        QString errorMessage;
        QVERIFY(!service.loadFromVariantList(tags, &errorMessage));
        QCOMPARE(errorMessage, QStringLiteral("Tag source contains duplicate tag names."));
        QVERIFY(!service.hasTag(QStringLiteral("shared.flow.rate")));
        QCOMPARE(service.getAllTags().size(), 0);
    }
};

QTEST_MAIN(TestStaticTagService)
#include "test_statictagservice.moc"
