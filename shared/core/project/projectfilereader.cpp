#include "projectfilereader.h"

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>

namespace {
void assignError(QString *errorMessage, const QString &message)
{
    if (errorMessage) {
        *errorMessage = message;
    }
}
}

bool ProjectFileReader::readProject(const QString &filePath, ProjectModel *project, QString *errorMessage)
{
    if (filePath.isEmpty()) {
        assignError(errorMessage, QStringLiteral("No file path provided."));
        return false;
    }

    if (!project) {
        assignError(errorMessage, QStringLiteral("No project output target provided."));
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        assignError(errorMessage, QStringLiteral("Failed to open the file for reading."));
        return false;
    }

    const QJsonDocument json = QJsonDocument::fromJson(file.readAll());
    if (!json.isObject()) {
        assignError(errorMessage, QStringLiteral("The project file is not a valid JSON object."));
        return false;
    }

    *project = ProjectModel::fromJson(json.object());
    assignError(errorMessage, QString());
    return true;
}

bool ProjectFileReader::writeProject(const QString &filePath, const ProjectModel &project, QString *errorMessage)
{
    if (filePath.isEmpty()) {
        assignError(errorMessage, QStringLiteral("No file path provided."));
        return false;
    }

    QFile file(filePath);
    QFileInfo info(file);
    if (!info.dir().exists() && !info.dir().mkpath(QStringLiteral("."))) {
        assignError(errorMessage, QStringLiteral("Failed to create the target directory."));
        return false;
    }

    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        assignError(errorMessage, QStringLiteral("Failed to open the file for writing."));
        return false;
    }

    const QJsonDocument json(project.toJson());
    if (file.write(json.toJson(QJsonDocument::Indented)) < 0) {
        assignError(errorMessage, QStringLiteral("Failed to write the project file."));
        return false;
    }

    assignError(errorMessage, QString());
    return true;
}
