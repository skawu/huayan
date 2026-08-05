#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QJsonObject>

#include <huayan/application/assets/AssetPackageQuery.h>
#include <huayan/application/assets/SemanticState.h>

#include <map>
#include <memory>

// Designer 侧 Qt 适配器：从 qrc 加载安装态只读 AssetPackage，
// 把基础设施/应用层只读投影暴露给 QML。
//
// 边界（AT-03 / ADR-HY-012）：
//   - QML 不读磁盘、不解析 JSON、不持有可写仓库对象；
//   - 本适配器是「唯一生产消费链」的 Qt 末端，向上层 QML 提供只读快照。
class DesignerAssetModel : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool ready READ ready NOTIFY readyChanged)
    Q_PROPERTY(QString packageId READ packageId NOTIFY packageChanged)
    Q_PROPERTY(QString packageVersion READ packageVersion NOTIFY packageChanged)
    Q_PROPERTY(QString packageDigest READ packageDigest NOTIFY packageChanged)
    Q_PROPERTY(bool compatible READ compatible NOTIFY packageChanged)
    Q_PROPERTY(QString compatibilityReason READ compatibilityReason NOTIFY packageChanged)
    Q_PROPERTY(QString errorCode READ errorCode NOTIFY packageChanged)
    Q_PROPERTY(QString errorMessage READ errorMessage NOTIFY packageChanged)

public:
    explicit DesignerAssetModel(QObject* parent = nullptr);

    // 从 qrc 前缀加载工业资产包（默认 :/assets/primitives/industrial-assets）
    Q_INVOKABLE bool loadFromQrc(const QString& qrcDir = QStringLiteral(":/assets/primitives/industrial-assets"));

    Q_INVOKABLE QVariantMap asset(const QString& id, const QString& version = QString()) const;
    Q_INVOKABLE QVariantList assetsByKind(const QString& kind) const;
    Q_INVOKABLE QStringList assetIds() const;
    Q_INVOKABLE QStringList anchorsOf(const QString& id, const QString& version = QString()) const;

    // 状态合成：把 5 个正交维度组合成可读的语义状态视图（非颜色提示齐全）。
    Q_INVOKABLE QVariantMap composeState(
        const QString& quality = QStringLiteral("good"),
        const QString& severity = QStringLiteral("none"),
        const QString& freshness = QStringLiteral("live"),
        const QString& simulation = QStringLiteral("real"),
        const QString& online = QStringLiteral("online")) const;

    bool ready() const { return query_ && query_->ok(); }
    QString packageId() const;
    QString packageVersion() const;
    QString packageDigest() const;
    bool compatible() const;
    QString compatibilityReason() const;
    QString errorCode() const;
    QString errorMessage() const;

signals:
    void readyChanged();
    void packageChanged();

private:
    std::unique_ptr<huayan::application::assets::AssetPackageQuery> query_;
};
