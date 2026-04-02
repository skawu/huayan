#ifndef HUAYAN_CORE_SERVICES_ITAGSERVICE_H
#define HUAYAN_CORE_SERVICES_ITAGSERVICE_H

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

class ITagService : public QObject
{
    Q_OBJECT

public:
    explicit ITagService(QObject *parent = nullptr);
    ~ITagService() override;

    Q_INVOKABLE virtual bool registerTag(const QString &name, const QString &dataType = "double") = 0;
    Q_INVOKABLE virtual bool updateTagValue(const QString &name, const QVariant &value) = 0;
    Q_INVOKABLE virtual QVariant getTagValue(const QString &name) const = 0;
    Q_INVOKABLE virtual QVariantMap getTagInfo(const QString &name) const = 0;
    Q_INVOKABLE virtual bool hasTag(const QString &name) const = 0;
    Q_INVOKABLE virtual QStringList getAllTags() const = 0;

signals:
    void tagValueChanged(const QString &name, const QVariant &newValue);
    void tagAdded(const QString &name);
    void tagRemoved(const QString &name);
};

#endif // HUAYAN_CORE_SERVICES_ITAGSERVICE_H
