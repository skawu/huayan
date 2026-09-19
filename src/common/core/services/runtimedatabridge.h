#ifndef HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H
#define HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H

#include "huayanshared_export.h"
#include "tagquality.h"

#include <QObject>
#include <QHash>
#include <QPointer>
#include <QString>
#include <QStringList>
#include <QVariant>
#include <QVariantMap>

class ITagService;

class HUAYANSHARED_EXPORT RuntimeDataBridge : public QObject
{
    Q_OBJECT
    friend class IProtocolAdapter;

public:
    explicit RuntimeDataBridge(ITagService *tagService, QObject *parent = nullptr);

    Q_INVOKABLE bool hasTag(const QString &name) const;
    Q_INVOKABLE QVariant getTagValue(const QString &name) const;
    Q_INVOKABLE QVariantMap getTagInfo(const QString &name) const;
    Q_INVOKABLE QVariant readTagValue(const QString &name,
                                      const QString &sourcePath = QStringLiteral("value"),
                                      const QVariant &fallback = QVariant()) const;
    Q_INVOKABLE QStringList getAllTags() const;
    Q_INVOKABLE bool updateTagValue(const QString &name, const QVariant &value);
    Q_INVOKABLE QVariantMap snapshot() const;

    /// @brief 接收一条**真实样本**（TD-08：value + timestamp + quality + source）并落入唯一标签权威。
    ///
    /// #2715：适配器/投影层样本必须先经此入口转换为 canonical `TagQuality` 才能进入
    /// tag 状态。调用方**不得**直接把适配器质量码 `static_cast` 为 `TagQuality`——
    /// 两者数值语义不同（适配器 1=Bad，canonical 1=Stale），误转会静默损坏质量语义。
    ///
    /// @param qualityCode 适配器质量码（0=Good、1=Bad、2=Uncertain）
    /// @param timestampMs 样本时间戳（Unix 毫秒；<=0 表示未提供，取接收时刻）
    /// @param source      数据来源标识（如 "mqtt"；空表示沿用 tag 服务默认来源）
    /// @return true 表示样本已被权威 tag 状态接受（未知 tag ⇒ false 且不伪装成 Good）
    Q_INVOKABLE bool applySample(const QString &name, const QVariant &value,
                                 int qualityCode, qint64 timestampMs = 0,
                                 const QString &source = QString());

    /// @brief 适配器/投影层质量码 → canonical `TagQuality` 的**显式**映射。
    ///
    /// 契约边界（设计说明，见 `#2715`）：适配器侧沿用 OPC UA / Sparkplug 约定
    /// （Good=0、Bad=1、Uncertain=2），canonical 侧为
    /// `Good=0 / Stale=1 / Bad=2 / Unknown=3 / Disconnected=4`。两者**数值语义不同**，
    /// 故必须显式映射：0→Good、1→Bad、其它（含 Uncertain 与未知值）→Unknown。
    /// canonical 枚举当前无 `Uncertain` 档 ⇒ 不为其发明新档位（避免契约扩张）。
    static TagQuality mapAdapterQuality(int qualityCode);

    /// @brief 连接协议适配器的质量信号到 TagService
    Q_INVOKABLE void connectProtocolQuality(QObject *adapter);

signals:
    void tagValueChanged(const QString &name, const QVariant &newValue);
    void tagAdded(const QString &name);
    void tagRemoved(const QString &name);

private slots:
    void handleTagValueChanged(const QString &name, const QVariant &newValue);
    void handleTagAdded(const QString &name);
    void handleTagRemoved(const QString &name);
    void handleTagQualityReceived(const QString &tagName, int quality, const QString &description);

private:
    void syncAllTags();
    void syncSingleTag(const QString &name);
    QVariant resolveValueByPath(const QVariantMap &tagInfo,
                                const QString &sourcePath,
                                const QVariant &fallback) const;
    QVariant extractByPath(const QVariant &root,
                           const QStringList &segments,
                           const QVariant &fallback) const;
    void logTagTypeSummary() const;

    ITagService *m_tagService = nullptr;
    QHash<QString, QVariantMap> m_tagCache;
};

#endif // HUAYAN_CORE_SERVICES_RUNTIMEDATABRIDGE_H