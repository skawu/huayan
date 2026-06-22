#pragma once

#include <QObject>
#include <QVariantMap>

class ProjectDocumentController : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString lastError READ lastError NOTIFY lastErrorChanged)

public:
    explicit ProjectDocumentController(QObject *parent = nullptr);

    Q_INVOKABLE bool saveProject(const QString &filePath, const QVariantMap &document);
    Q_INVOKABLE bool exportProject(const QString &filePath, const QVariantMap &document);
    Q_INVOKABLE QVariantMap loadProject(const QString &filePath);
    Q_INVOKABLE QVariantList componentMetadataCatalog() const;
    Q_INVOKABLE QVariantMap componentMetadataFor(const QString &type) const;

    QString lastError() const;

signals:
    void lastErrorChanged();

private:
    void setLastError(const QString &message);

    QString m_lastError;
};
