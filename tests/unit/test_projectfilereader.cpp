#include <QDir>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QTest>

#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"

class TestProjectFileReader : public QObject
{
    Q_OBJECT

private slots:
    void readProjectDocumentWrapper()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString filePath = dir.filePath(QStringLiteral("wrapped.hy"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "documentVersion": "1.1.0",
            "documentType": "huayan-project",
            "storageFormat": "json",
            "metadata": { "source": "unit-test" },
            "project": {
                "schemaVersion": "1.1",
                "projectId": "reader-test",
                "name": "Reader Test",
                "entryPageId": "main",
                "designResolution": { "width": 1280, "height": 720 },
                "tags": [
                    { "name": "line.speed", "dataType": "double", "value": 42.5 }
                ],
                "pages": [
                    { "id": "main", "title": "Main", "width": 1280, "height": 720, "items": [] }
                ]
            }
        })");
        file.close();

        ProjectDocument document;
        QString errorMessage;
        QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage),
                 qPrintable(errorMessage));
        QCOMPARE(document.documentVersion, QStringLiteral("1.1.0"));
        QCOMPARE(document.project.projectId, QStringLiteral("reader-test"));
        QCOMPARE(document.project.tags.size(), 1);
        QCOMPARE(document.project.pages.size(), 1);
        QCOMPARE(document.metadata.value(QStringLiteral("source")).toString(), QStringLiteral("unit-test"));
        QVERIFY(errorMessage.isEmpty());
    }

    void readLegacyProjectAsDocument()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        const QString filePath = dir.filePath(QStringLiteral("legacy.huayan.json"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write(R"({
            "schemaVersion": "1.0",
            "projectId": "legacy-project",
            "name": "Legacy Project",
            "entryPageId": "overview",
            "designResolution": { "width": 1024, "height": 768 },
            "tags": [],
            "pages": [
                { "id": "overview", "title": "Overview", "width": 1024, "height": 768, "items": [] }
            ]
        })");
        file.close();

        ProjectDocument document;
        QString errorMessage;
        QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage),
                 qPrintable(errorMessage));
        QCOMPARE(document.documentType, QStringLiteral("huayan-project"));
        QCOMPARE(document.project.projectId, QStringLiteral("legacy-project"));
        QCOMPARE(document.project.pages.first().id, QStringLiteral("overview"));
    }

    void writeAndReadProjectDocumentRoundTrip()
    {
        QTemporaryDir dir;
        QVERIFY(dir.isValid());

        ProjectDocument source;
        source.documentVersion = QStringLiteral("1.1.0");
        source.metadata.insert(QStringLiteral("author"), QStringLiteral("ctest"));
        source.project.projectId = QStringLiteral("roundtrip");
        source.project.name = QStringLiteral("Round Trip");
        source.project.entryPageId = QStringLiteral("page-1");
        source.project.designResolution = QSize(800, 600);

        PageModel page;
        page.id = QStringLiteral("page-1");
        page.title = QStringLiteral("Page 1");
        page.width = 800;
        page.height = 600;
        source.project.pages.append(page);

        ProjectTagModel tag;
        tag.name = QStringLiteral("pump.state");
        tag.dataType = QStringLiteral("string");
        tag.value = QStringLiteral("running");
        source.project.tags.append(tag);

        const QString filePath = dir.filePath(QStringLiteral("nested/output.hy"));
        QString errorMessage;
        QVERIFY2(ProjectFileReader::writeProjectDocument(filePath, source, &errorMessage),
                 qPrintable(errorMessage));

        ProjectDocument loaded;
        QVERIFY2(ProjectFileReader::readProjectDocument(filePath, &loaded, &errorMessage),
                 qPrintable(errorMessage));
        QCOMPARE(loaded.project.projectId, source.project.projectId);
        QCOMPARE(loaded.project.pages.size(), 1);
        QCOMPARE(loaded.project.tags.first().value.toString(), QStringLiteral("running"));
    }

    void invalidInputReportsError()
    {
        ProjectDocument document;
        QString errorMessage;
        QVERIFY(!ProjectFileReader::readProjectDocument(QString(), &document, &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("No file path")));

        QTemporaryDir dir;
        QVERIFY(dir.isValid());
        const QString filePath = dir.filePath(QStringLiteral("invalid.hy"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("[1, 2, 3]");
        file.close();

        QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage));
        QVERIFY(errorMessage.contains(QStringLiteral("valid JSON object")));
    }
};

QTEST_MAIN(TestProjectFileReader)

#include "test_projectfilereader.moc"
