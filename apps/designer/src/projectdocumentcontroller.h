#pragma once

#include <QObject>
#include <QVariantMap>

class ProjectDocumentController : public QObject {
    Q_OBJECT

public:
    explicit ProjectDocumentController(QObject *parent = nullptr);

    Q_INVOKABLE QVariantMap newProject(const QString &templateKey = QString());
    Q_INVOKABLE QVariantMap loadProject(const QString &path);
    Q_INVOKABLE bool saveProject(const QString &path, const QVariantMap &document);
    Q_INVOKABLE QString lastError() const;
    Q_INVOKABLE QVariantMap componentMetadataFor(const QString &componentKind) const;

private:
    QString m_lastError;
};
