// P0 工程保存可靠性：首次保存不得把 behavior 等非四 slot 域丢在 fallback 路径。
#include "engineering_helpers.h"

#include <QGuiApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QVariantMap>
#include <cstdio>

#include "projectdocumentcontroller.h"

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    QTemporaryDir dir;
    const QString path = dir.filePath(QStringLiteral("first-save-behavior.hy"));
    const QString behavior = QStringLiteral(
        "{\"actions\":[{\"id\":\"act-1\",\"name\":\"启动延时\",\"kind\":\"command\"}],"
        "\"rules\":[{\"id\":\"rule-1\",\"name\":\"高液位告警\"}]}");
    const QString monitoring = QStringLiteral(
        "{\"alarmRules\":[{\"id\":\"alarm-1\",\"name\":\"液位高\"}]}");

    {
        ProjectDocumentController c;
        const QVariantMap created = c.createProject(QStringLiteral("首次保存行为工程"),
            QStringLiteral("验证 behavior 不被四 slot fallback 丢失"), QStringLiteral("designer"));
        const QVariantMap seed{
            {QStringLiteral("project"), QVariantMap{
                {QStringLiteral("projectId"), created.value(QStringLiteral("projectId")).toString()},
                {QStringLiteral("name"), QStringLiteral("首次保存行为工程")},
                {QStringLiteral("status"), QStringLiteral("Draft")},
                {QStringLiteral("entryPageId"), QStringLiteral("page-1")},
                {QStringLiteral("pages"), QVariantList{
                    QVariantMap{{QStringLiteral("id"), QStringLiteral("page-1")},
                        {QStringLiteral("title"), QStringLiteral("画面 1")},
                        {QStringLiteral("width"), 1920}, {QStringLiteral("height"), 1080},
                        {QStringLiteral("items"), QVariantList{}}}}}}},
            {QStringLiteral("canonicalContent"), QVariantMap{
                {QStringLiteral("behavior"), behavior},
                {QStringLiteral("monitoring"), monitoring}}}
        };
        eng::check(c.beginEditing(seed), "first-save fixture editing authority");
        eng::check(c.saveEditingProject(path), "first save of a new project succeeds");
    }

    {
        ProjectDocumentController reopened;
        const QVariantMap doc = reopened.loadProject(path);
        const QVariantMap content = doc.value(QStringLiteral("canonicalContent")).toMap();
        Q_UNUSED(content)
        QFile disk(path);
        disk.open(QIODevice::ReadOnly);
        const QJsonObject diskDoc = QJsonDocument::fromJson(disk.readAll()).object();
        const QJsonObject diskContent = diskDoc.value(QStringLiteral("content")).toObject();
        const QString behaviorAfter = QString::fromUtf8(
            QJsonDocument(diskContent.value(QStringLiteral("behavior")).toObject())
                .toJson(QJsonDocument::Compact));
        const QString monitoringAfter = QString::fromUtf8(
            QJsonDocument(diskContent.value(QStringLiteral("monitoring")).toObject())
                .toJson(QJsonDocument::Compact));
        eng::check(reopened.beginEditing(doc), "reopened project restores editing authority");
        const QJsonObject parsed = QJsonDocument::fromJson(behaviorAfter.toUtf8()).object();
        const QString behaviorInMemory = reopened.editingDocument()
            .value(QStringLiteral("canonicalContent")).toMap()
            .value(QStringLiteral("behavior")).toString();
        const QJsonObject parsedMemory = QJsonDocument::fromJson(behaviorInMemory.toUtf8()).object();
        eng::check(parsed.contains(QStringLiteral("actions")) && parsed.contains(QStringLiteral("rules")),
            "first save preserves the full behavior slot on disk");
        eng::check(parsedMemory.contains(QStringLiteral("actions"))
                && parsedMemory.contains(QStringLiteral("rules")),
            "reopened editing authority preserves the behavior slot in memory");
    }

    std::printf(eng::g_failures == 0 ? "FIRST-SAVE-BEHAVIOR PASS\n" : "FIRST-SAVE-BEHAVIOR FAIL (%d)\n",
                eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
