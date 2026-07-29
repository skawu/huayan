#ifndef HUAYAN_CORE_SERVICES_ITAGSERVICE_H
#define HUAYAN_CORE_SERVICES_ITAGSERVICE_H

#include "huayanshared_export.h"

#include <QObject>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

#include "tagquality.h"

class HUAYANSHARED_EXPORT ITagService : public QObject
{
    Q_OBJECT

public:
    explicit ITagService(QObject *parent = nullptr);
    ~ITagService() override;

    Q_INVOKABLE virtual bool registerTag(const QString &name, const QString &dataType = "double") = 0;
    Q_INVOKABLE virtual bool updateTagValue(const QString &name, const QVariant &value) = 0;

    /// @brief 更新 tag 值并指定质量状态
    /// @param name  tag 名称
    /// @param value tag 值
    /// @param quality 数据质量
    /// @return true 更新成功
    Q_INVOKABLE virtual bool updateTagValueWithQuality(const QString &name, const QVariant &value, TagQuality quality);

    /// @brief 更新 tag 质量状态（不改变值）
    /// @param name    tag 名称
    /// @param quality 数据质量
    /// @return true 更新成功
    Q_INVOKABLE virtual bool updateTagQuality(const QString &name, TagQuality quality);

    Q_INVOKABLE virtual QVariant getTagValue(const QString &name) const = 0;

    /// @brief 获取 tag 质量状态
    /// @param name tag 名称
    /// @return 质量状态字符串（good/stale/bad/unknown/disconnected），空字符串表示不支持
    Q_INVOKABLE virtual QString getTagQuality(const QString &name) const;

    Q_INVOKABLE virtual QVariantMap getTagInfo(const QString &name) const = 0;
    Q_INVOKABLE virtual bool hasTag(const QString &name) const = 0;
    Q_INVOKABLE virtual QStringList getAllTags() const = 0;

signals:
    void tagValueChanged(const QString &name, const QVariant &newValue);

    /// @brief tag 质量状态变化信号
    /// @param name        tag 名称
    /// @param quality     质量状态
    /// @param qualityStr  质量状态字符串描述
    void tagQualityChanged(const QString &name, TagQuality quality, const QString &qualityStr);

    void tagAdded(const QString &name);
    void tagRemoved(const QString &name);
};

#endif // HUAYAN_CORE_SERVICES_ITAGSERVICE_H
