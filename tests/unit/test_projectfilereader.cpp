#include <QFile>
#include <QTemporaryDir>
#include <QTest>

#include "core/project/projectdocument.h"
#include "core/project/projectfilereader.h"
#include "core/project/projectmodel.h"

class TestProjectFileReader : public QObject
{
    Q_OBJECT

private slots:
    void testReadProjectRejectsMalformedJson()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QString filePath = tempDir.filePath(QStringLiteral("broken-project.huayan.json"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("{\"project\": ");
        file.close();

        ProjectModel project;
        QString errorMessage;
        QVERIFY(!ProjectFileReader::readProject(filePath, &project, &errorMessage));
        QCOMPARE(errorMessage, QStringLiteral("The project file is not a valid JSON object."));
    }

    void testReadProjectDocumentRejectsMalformedJson()
    {
        QTemporaryDir tempDir;
        QVERIFY(tempDir.isValid());

        const QString filePath = tempDir.filePath(QStringLiteral("broken-document.huayan.json"));
        QFile file(filePath);
        QVERIFY(file.open(QIODevice::WriteOnly | QIODevice::Truncate));
        file.write("[");
        file.close();

        ProjectDocument document;
        QString errorMessage;
        QVERIFY(!ProjectFileReader::readProjectDocument(filePath, &document, &errorMessage));
        QCOMPARE(errorMessage, QStringLiteral("The project file is not a valid JSON object."));
    }
};

QTEST_MAIN(TestProjectFileReader)
#include "test_projectfilereader.moc"
