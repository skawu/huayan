#include "AssetCatalogProvider.h"

#include <QTest>
#include <QDir>

class TestAssetCatalogProvider : public QObject {
    Q_OBJECT

private slots:
    void initTestCase() {
        // locate the industrial-assets directory from the test binary location
        m_catalogDir = "assets/resources/industrial-assets";
        if (!QDir(m_catalogDir).exists()) {
            // try relative from build dir (tests/unit → ../../)
            m_catalogDir = "../../assets/resources/industrial-assets";
        }
    }

    void testLoadCatalog() {
        AssetCatalogProvider provider(m_catalogDir);
        QVERIFY(provider.load());
        QVERIFY(provider.isValid());
        QCOMPARE(provider.catalogId(), "catalog.huayan.industrial-assets");
        QCOMPARE(provider.catalogName(), "Huayan Industrial Asset Catalog");
        QCOMPARE(provider.catalogVersion(), "0.1.0");
    }

    void testComponents() {
        AssetCatalogProvider provider(m_catalogDir);
        QVERIFY(provider.load());
        QCOMPARE(provider.componentCount(), 2);

        QSet<QString> ids;
        for (const auto &c : provider.components()) {
            ids.insert(c.id);
            QVERIFY(!c.type.isEmpty());
            QVERIFY(!c.name.isEmpty());
            QVERIFY(!c.category.isEmpty());
            QVERIFY(c.defaultWidth > 0);
            QVERIFY(c.defaultHeight > 0);
        }
        QVERIFY(ids.contains("component.industrial.pump"));
        QVERIFY(ids.contains("component.industrial.metric-card"));
    }

    void testTemplates() {
        AssetCatalogProvider provider(m_catalogDir);
        QVERIFY(provider.load());
        QVERIFY(provider.templateCount() >= 1);

        bool foundPump = false;
        for (const auto &tpl : provider.templates()) {
            QVERIFY(!tpl.id.isEmpty());
            QVERIFY(!tpl.name.isEmpty());
            QVERIFY(!tpl.kind.isEmpty());
            if (tpl.id == "template.pump-station.overview") {
                foundPump = true;
                QCOMPARE(tpl.kind, "project");
                QCOMPARE(tpl.pageCount, 1);
            }
        }
        QVERIFY(foundPump);
    }

    void testKits() {
        AssetCatalogProvider provider(m_catalogDir);
        QVERIFY(provider.load());
        QVERIFY(provider.kitCount() >= 1);

        bool foundKit = false;
        for (const auto &k : provider.kits()) {
            QVERIFY(!k.id.isEmpty());
            QVERIFY(!k.name.isEmpty());
            if (k.id == "kit.pump-station.monitoring")
                foundKit = true;
        }
        QVERIFY(foundKit);
    }

    void testMissingCatalog() {
        AssetCatalogProvider provider("/nonexistent/path");
        QVERIFY(!provider.load());
        QVERIFY(!provider.isValid());
        QVERIFY(!provider.lastError().isEmpty());
        QCOMPARE(provider.componentCount(), 0);
        QCOMPARE(provider.templateCount(), 0);
        QCOMPARE(provider.kitCount(), 0);
    }

private:
    QString m_catalogDir;
};

QTEST_MAIN(TestAssetCatalogProvider)
#include "test_asset_catalog_provider.moc"
