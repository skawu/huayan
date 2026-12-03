// P0 工程保存可靠性：首次保存 → 完全退出 → 独立新进程重开，behavior 与内存投影一致。
// 用法：HuayanDesignerFirstSaveProcess [selftest|save <path>|load <path>]
#include <QCoreApplication>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QProcess>
#include <QTemporaryDir>
#include <QVariantMap>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
const QString kProjectName = QStringLiteral("首次保存行为工程");
const QString kBehavior = QStringLiteral(
    "{\"actions\":[{\"id\":\"act-1\",\"name\":\"启动延时\",\"kind\":\"command\"}],"
    "\"rules\":[{\"id\":\"rule-1\",\"name\":\"高液位告警\"}]}");

QVariantMap seedDocument(const QString& projectId)
{
    QVariantMap project;
    project[QStringLiteral("projectId")] = projectId;
    project[QStringLiteral("name")] = kProjectName;
    project[QStringLiteral("status")] = QStringLiteral("Draft");
    project[QStringLiteral("entryPageId")] = QStringLiteral("page-1");
    project[QStringLiteral("pages")] = QVariantList{
        QVariantMap{{QStringLiteral("id"), QStringLiteral("page-1")},
            {QStringLiteral("title"), QStringLiteral("画面 1")},
            {QStringLiteral("width"), 1920}, {QStringLiteral("height"), 1080},
            {QStringLiteral("items"), QVariantList{}}}};
    QVariantMap doc;
    doc[QStringLiteral("project")] = project;
    doc[QStringLiteral("canonicalContent")] = QVariantMap{
        {QStringLiteral("behavior"), kBehavior}};
    return doc;
}

bool hasExactBehavior(const QVariantMap& doc)
{
    const QString raw = doc.value(QStringLiteral("canonicalContent")).toMap()
        .value(QStringLiteral("behavior")).toString();
    return QJsonDocument::fromJson(raw.toUtf8()).object()
        == QJsonDocument::fromJson(kBehavior.toUtf8()).object();
}

bool diskHasExactBehavior(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return false;
    const QJsonObject root = QJsonDocument::fromJson(f.readAll()).object();
    const QJsonObject raw = root.value(QStringLiteral("content")).toObject()
        .value(QStringLiteral("behavior")).toObject();
    return raw == QJsonDocument::fromJson(kBehavior.toUtf8()).object();
}

int runChild(const QString& self, const QStringList& args)
{
    QProcess proc;
    QProcessEnvironment env = QProcessEnvironment::systemEnvironment();
    env.insert(QStringLiteral("QT_QPA_PLATFORM"), QStringLiteral("offscreen"));
    proc.setProgram(self);
    proc.setArguments(args);
    proc.setProcessEnvironment(env);
    proc.start();
    if (!proc.waitForStarted(30000)) return -1;
    if (!proc.waitForFinished(30000)) return -2;
    if (proc.exitStatus() != QProcess::NormalExit) return -3;
    return proc.exitCode();
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication app(argc, argv);
    const QStringList args = app.arguments();
    if (args.size() >= 3 && args.at(1) == QStringLiteral("save")) {
        ProjectDocumentController c;
        const QVariantMap created = c.createProject(kProjectName,
            QStringLiteral("进程级首次保存"), QStringLiteral("designer"));
        if (!c.beginEditing(seedDocument(created.value(QStringLiteral("projectId")).toString()))) {
            std::fprintf(stderr, "FS-PROC save beginEditing failed\n");
            return 1;
        }
        if (!c.saveEditingProject(args.at(2))) {
            std::fprintf(stderr, "FS-PROC save failed: %s\n", qPrintable(c.lastError()));
            return 1;
        }
        return 0;
    }
    if (args.size() >= 3 && args.at(1) == QStringLiteral("load")) {
        ProjectDocumentController c;
        const QVariantMap doc = c.loadProject(args.at(2));
        if (doc.isEmpty() || !c.beginEditing(doc)) {
            std::fprintf(stderr, "FS-PROC load/beginEditing failed: %s\n",
                qPrintable(c.lastError()));
            return 1;
        }
        if (doc.value(QStringLiteral("project")).toMap()
                .value(QStringLiteral("name")).toString() != kProjectName) {
            std::fprintf(stderr, "FS-PROC identity mismatch\n");
            return 1;
        }
        if (!hasExactBehavior(doc) || !hasExactBehavior(c.editingDocument())
                || !diskHasExactBehavior(args.at(2))) {
            std::fprintf(stderr, "FS-PROC behavior not exact on reopen\n");
            return 1;
        }
        // 现有 load 子进程执行一次普通保存，再读回确认内容不被二次写入覆盖。
        if (!c.saveEditingProject(args.at(2)) || !diskHasExactBehavior(args.at(2))) {
            std::fprintf(stderr, "FS-PROC ordinary save changed behavior\n");
            return 1;
        }
        return 0;
    }

    QTemporaryDir dir;
    if (!dir.isValid()) return 1;
    const QString hy = dir.filePath(QStringLiteral("first-save-process.hy"));
    const int saveRc = runChild(app.applicationFilePath(),
        QStringList{QStringLiteral("save"), hy});
    if (saveRc != 0) {
        std::printf("FS-PROC FAIL save child rc=%d\n", saveRc);
        return 1;
    }
    const int loadRc = runChild(app.applicationFilePath(),
        QStringList{QStringLiteral("load"), hy});
    if (loadRc != 0) {
        std::printf("FS-PROC FAIL load child rc=%d\n", loadRc);
        return 1;
    }
    std::printf("FS-PROC PASS save->exit->reopen preserves behavior and identity\n");
    return 0;
}
