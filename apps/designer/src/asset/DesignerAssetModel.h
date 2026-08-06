#pragma once

#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QVariantList>

#include <huayan/application/assets/AssetPackageQuery.h>
#include <huayan/application/assets/SemanticState.h>

#include <memory>

// Designer 侧 Qt 适配器：从 qrc 加载安装态只读 AssetPackage，
// 装配 infrastructure 校验器 + application 投影，暴露给 QML 只读快照。
//
// 边界（AT-03 / ADR-HY-012 最终整改）：
//   - QML 不读磁盘、不解析 JSON、不遍历目录、不持有可写仓库对象；
//   - 本适配器是「唯一生产消费链」的 Qt 末端，向上层 QML 提供只读投影；
//   - DTO 与错误分类由 application 拥有，校验由 infrastructure 实现。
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

    // 从 qrc 前缀加载工业资产包（默认 :/assets/primitives/industrial-assets）。
    // 走唯一正式 readAssetPackage 校验器 + QRC AssetPackageSource。
    Q_INVOKABLE bool loadFromQrc(
        const QString& qrcDir = QStringLiteral(":/assets/primitives/industrial-assets"));

    // 单资产只读投影（含结构化 anchors 与 supportedStates）。
    Q_INVOKABLE QVariantMap asset(const QString& id, const QString& version = QString()) const;
    Q_INVOKABLE QVariantList assetsByKind(const QString& kind) const;
    Q_INVOKABLE QStringList assetIds() const;

    // 结构化锚点：返回 [{name,x,y,direction,purpose}, ...]，不再是字符串数组。
    Q_INVOKABLE QVariantList anchorsOf(const QString& id, const QString& version = QString()) const;

    // 状态合成：把 5 个正交维度组合成只读语义状态投影（application 唯一事实源）。
    Q_INVOKABLE QVariantMap composeState(
        const QString& quality = QStringLiteral("good"),
        const QString& severity = QStringLiteral("none"),
        const QString& freshness = QStringLiteral("live"),
        const QString& simulation = QStringLiteral("real"),
        const QString& online = QStringLiteral("online")) const;

    // 入口解析：仅接受受控 qrc:/，返回设计器入口 URL；非法返回空。
    Q_INVOKABLE QString entryUri(const QString& id, const QString& version = QString()) const;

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
