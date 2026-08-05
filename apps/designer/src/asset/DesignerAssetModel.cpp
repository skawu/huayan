#include "DesignerAssetModel.h"

#include <QFile>
#include <QResource>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QVariantMap>

#include <huayan/infrastructure/assets/AssetPackageReader.h>

#include <optional>
#include <sstream>

namespace {

// 从 qrc 读取目录内所有 resource 字节（生产消费链的唯一磁盘/资源入口）
std::optional<std::string> readQrcFile(const QString& absoluteQrcPath)
{
    QFile f(absoluteQrcPath);
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return std::nullopt;
    const QByteArray data = f.readAll();
    return std::string(data.constData(), static_cast<size_t>(data.size()));
}

QVariantMap toMap(const huayan::infrastructure::assets::AssetProjection& p)
{
    QVariantMap m;
    m.insert(QStringLiteral("id"), QString::fromStdString(p.id));
    m.insert(QStringLiteral("version"), QString::fromStdString(p.version));
    m.insert(QStringLiteral("kind"), QString::fromStdString(
                huayan::infrastructure::assets::toString(p.kind).data()));
    m.insert(QStringLiteral("source"), QString::fromStdString(p.source));
    m.insert(QStringLiteral("readOnly"), p.readOnly);
    m.insert(QStringLiteral("offline"), p.offline);
    m.insert(QStringLiteral("compatible"), p.compatible);
    m.insert(QStringLiteral("compatibilityReason"), QString::fromStdString(p.compatibilityReason));
    m.insert(QStringLiteral("contentDigest"), QString::fromStdString(p.contentDigest));
    m.insert(QStringLiteral("designerEntryUri"), QString::fromStdString(p.designerEntryUri));
    m.insert(QStringLiteral("defaultWidth"), p.defaultWidth);
    m.insert(QStringLiteral("defaultHeight"), p.defaultHeight);
    m.insert(QStringLiteral("loadState"), QStringLiteral("ready"));
    m.insert(QStringLiteral("errorCode"), QString::fromStdString(
                huayan::infrastructure::assets::toString(p.errorCode).data()));
    m.insert(QStringLiteral("errorMessage"), QString::fromStdString(p.errorMessage));
    QStringList anchors;
    for (const auto& a : p.anchors) anchors.append(QString::fromStdString(a));
    m.insert(QStringLiteral("anchors"), anchors);
    QStringList states;
    for (const auto& s : p.supportedStates) states.append(QString::fromStdString(s));
    m.insert(QStringLiteral("supportedStates"), states);
    return m;
}

huayan::application::assets::QualityState toQuality(const QString& s)
{
    if (s == QStringLiteral("uncertain")) return huayan::application::assets::QualityState::Uncertain;
    if (s == QStringLiteral("bad")) return huayan::application::assets::QualityState::Bad;
    return huayan::application::assets::QualityState::Good;
}
huayan::application::assets::AlarmSeverity toSeverity(const QString& s)
{
    if (s == QStringLiteral("critical")) return huayan::application::assets::AlarmSeverity::Critical;
    if (s == QStringLiteral("warning")) return huayan::application::assets::AlarmSeverity::Warning;
    return huayan::application::assets::AlarmSeverity::None;
}
huayan::application::assets::Freshness toFreshness(const QString& s)
{
    if (s == QStringLiteral("stale")) return huayan::application::assets::Freshness::Stale;
    return huayan::application::assets::Freshness::Live;
}
huayan::application::assets::Simulation toSimulation(const QString& s)
{
    if (s == QStringLiteral("simulated")) return huayan::application::assets::Simulation::Simulated;
    return huayan::application::assets::Simulation::Real;
}
huayan::application::assets::OnlineState toOnline(const QString& s)
{
    if (s == QStringLiteral("offline")) return huayan::application::assets::OnlineState::Offline;
    return huayan::application::assets::OnlineState::Online;
}

}  // namespace

DesignerAssetModel::DesignerAssetModel(QObject* parent)
    : QObject(parent), query_(std::make_unique<huayan::application::assets::AssetPackageQuery>())
{
}

bool DesignerAssetModel::loadFromQrc(const QString& qrcDir)
{
    const QString catalogPath = qrcDir + QStringLiteral("/catalog.json");
    auto catalogBytes = readQrcFile(catalogPath);
    if (!catalogBytes.has_value()) {
        emit packageChanged();
        emit readyChanged();
        return false;
    }

    // 探测包版本/兼容性：先快速解析 catalog 顶层字段
    QJsonDocument catDoc = QJsonDocument::fromJson(QByteArray::fromStdString(*catalogBytes));
    QString pkgId = QStringLiteral("huayan-industrial-assets");
    QString pkgVersion = QStringLiteral("1.0.0");
    if (catDoc.isObject()) {
        auto obj = catDoc.object();
        if (obj.contains(QStringLiteral("packageId"))) pkgId = obj.value(QStringLiteral("packageId")).toString();
        if (obj.contains(QStringLiteral("version"))) pkgVersion = obj.value(QStringLiteral("version")).toString();
    }

    // resource 字节提供器：从 qrc 读取对应相对路径
    auto provider = [qrcDir](std::string_view rel) -> std::optional<std::string> {
        QString abs = qrcDir + QStringLiteral("/") + QString::fromUtf8(rel.data(), static_cast<int>(rel.size()));
        return readQrcFile(abs);
    };

    query_->load(pkgId.toStdString(), pkgVersion.toStdString(), *catalogBytes, provider);
    emit packageChanged();
    emit readyChanged();
    return ready();
}

QVariantMap DesignerAssetModel::asset(const QString& id, const QString& version) const
{
    if (!query_) return {};
    auto p = query_->find(id.toStdString(), version.toStdString());
    if (!p) return {};
    return toMap(*p);
}

QVariantList DesignerAssetModel::assetsByKind(const QString& kind) const
{
    QVariantList out;
    if (!query_) return out;
    huayan::infrastructure::assets::AssetKind k = huayan::infrastructure::assets::AssetKind::Unknown;
    if (kind == QStringLiteral("component")) k = huayan::infrastructure::assets::AssetKind::Component;
    else if (kind == QStringLiteral("kit")) k = huayan::infrastructure::assets::AssetKind::Kit;
    else if (kind == QStringLiteral("template")) k = huayan::infrastructure::assets::AssetKind::Template;
    for (const auto& p : query_->listByKind(k)) out.append(toMap(p));
    return out;
}

QStringList DesignerAssetModel::assetIds() const
{
    QStringList out;
    if (!query_) return out;
    for (const auto& id : query_->ids()) out.append(QString::fromStdString(id));
    return out;
}

QStringList DesignerAssetModel::anchorsOf(const QString& id, const QString& version) const
{
    QStringList out;
    if (!query_) return out;
    auto p = query_->find(id.toStdString(), version.toStdString());
    if (!p) return out;
    for (const auto& a : p->anchors) out.append(QString::fromStdString(a));
    return out;
}

QVariantMap DesignerAssetModel::composeState(const QString& quality,
                                            const QString& severity,
                                            const QString& freshness,
                                            const QString& simulation,
                                            const QString& online) const
{
    using namespace huayan::application::assets;
    SemanticStateView v = huayan::application::assets::composeState(
        toQuality(quality), toSeverity(severity), toFreshness(freshness),
        toSimulation(simulation), toOnline(online));
    QVariantMap m;
    m.insert(QStringLiteral("colorToken"), QString::fromStdString(v.colorToken()));
    m.insert(QStringLiteral("textLabel"), QString::fromStdString(v.textLabel()));
    m.insert(QStringLiteral("shapeToken"), QString::fromStdString(v.shapeToken()));
    m.insert(QStringLiteral("iconName"), QString::fromStdString(v.iconName()));
    m.insert(QStringLiteral("requiresAttention"), v.requiresAttention());
    return m;
}

QString DesignerAssetModel::packageId() const
{
    return query_ ? QString::fromStdString(query_->projection().packageId) : QString();
}
QString DesignerAssetModel::packageVersion() const
{
    return query_ ? QString::fromStdString(query_->projection().packageVersion) : QString();
}
QString DesignerAssetModel::packageDigest() const
{
    return query_ ? QString::fromStdString(query_->projection().packageDigest) : QString();
}
bool DesignerAssetModel::compatible() const
{
    return query_ ? query_->projection().compatible : false;
}
QString DesignerAssetModel::compatibilityReason() const
{
    return query_ ? QString::fromStdString(query_->projection().compatibilityReason) : QString();
}
QString DesignerAssetModel::errorCode() const
{
    return query_ ? QString::fromStdString(
                huayan::infrastructure::assets::toString(query_->projection().errorCode).data())
                  : QStringLiteral("none");
}
QString DesignerAssetModel::errorMessage() const
{
    return query_ ? QString::fromStdString(query_->projection().errorMessage) : QString();
}
