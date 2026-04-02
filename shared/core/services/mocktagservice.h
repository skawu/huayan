#ifndef HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H
#define HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H

#include "itagservice.h"

#include <QDateTime>
#include <QMap>
#include <QTimer>

class MockTagService : public ITagService
{
    Q_OBJECT

public:
    struct TagInfo {
        QString name;
        QVariant value;
        QString dataType;
        QDateTime lastUpdate;
        bool isValid;
        QString description;
    };

    explicit MockTagService(QObject *parent = nullptr);
    ~MockTagService() override;

    bool registerTag(const QString &name, const QString &dataType = "double") override;
    bool updateTagValue(const QString &name, const QVariant &value) override;
    QVariant getTagValue(const QString &name) const override;
    QVariantMap getTagInfo(const QString &name) const override;
    bool hasTag(const QString &name) const override;
    QStringList getAllTags() const override;

private slots:
    void simulateDataUpdate();

private:
    QMap<QString, TagInfo> m_tags;
    QTimer *m_simulationTimer;
};

#endif // HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H
