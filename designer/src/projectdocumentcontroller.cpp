#include "projectdocumentcontroller.h"
#include "core/project/projectfilereader.h"
#include "core/project/projectmodel.h"

#include <QVariant>

ProjectDocumentController::ProjectDocumentController(QObject *parent)
    : QObject(parent) {}

bool ProjectDocumentController::saveProject(const QString &filePath, const QVariantMap &document) {
    const ProjectModel project = ProjectModel::fromVariantMap(document);
    QString errorMessage;
    if (!ProjectFileReader::writeProject(filePath, project, &errorMessage)) {
        setLastError(errorMessage);
        return false;
    }

    setLastError(QString());
    return true;
}

QVariantMap ProjectDocumentController::loadProject(const QString &filePath) {
    ProjectModel project;
    QString errorMessage;
    if (!ProjectFileReader::readProject(filePath, &project, &errorMessage)) {
        setLastError(errorMessage);
        return {};
    }

    setLastError(QString());
    return project.toVariantMap();
}

QString ProjectDocumentController::lastError() const {
    return m_lastError;
}

void ProjectDocumentController::setLastError(const QString &message) {
    if (m_lastError == message) {
        return;
    }

    m_lastError = message;
    emit lastErrorChanged();
}
