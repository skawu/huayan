#ifndef HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H
#define HUAYAN_CORE_SERVICES_MOCKTAGSERVICE_H

#include "huayanshared_export.h"

#include "itagservice.h"

#include <QDateTime>
#include <QMap>
#include <QTimer>

class HUAYANSHARED_EXPORT MockTagService : public ITagService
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
        TagQuality quality = TagQuality::Unknown;
        QString source = QStringLiteral("mock");
        quint64 sequence = 0;
    };

    explicit MockTagService(QObject *parent = nullptr);
    ~MockTagService() override;

    bool registerTag(const QString &name, const QString &dataType = "double") override;
    bool updateTagValue(const QString &name, const QVariant &value) override;
    bool updateTagValueWithQuality(const QString &name, const QVariant &value, TagQuality quality) override;
    bool updateTagSample(const QString &name, const QVariant &value, TagQuality quality,
                         qint64 timestampMs, const QString &source) override;
    bool updateTagQuality(const QString &name, TagQuality quality) override;
    QString getTagQuality(const QString &name) const override;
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
