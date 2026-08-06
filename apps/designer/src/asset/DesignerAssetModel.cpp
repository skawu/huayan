#include "DesignerAssetModel.h"

#include <QFile>
#include <QFileInfo>
#include <QDir>
#include <QUrl>
#include <QVariantMap>
#include <QVariantList>

#include <huayan/infrastructure/assets/AssetPackageReader.h>
#include <huayan/infrastructure/assets/AssetPackageSource.h>

#include <functional>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace {

using huayan::application::assets::AssetKind;
using huayan::application::assets::AssetPackageProjection;
using huayan::application::assets::AssetPackageReadOptions;
using huayan::application::assets::AssetPackageSource;
using huayan::application::assets::AssetProjection;

// 从 qrc 读取单文件字节（生产消费链的唯一磁盘/资源字节入口）
std::optional<std::string> readQrcFile(const QString& absoluteQrcPath)
{
    QFile f(absoluteQrcPath);
    if (!f.exists() || !f.open(QIODevice::ReadOnly)) return std::nullopt;
    const QByteArray data = f.readAll();
    return std::string(data.constData(), static_cast<size_t>(data.size()));
}

// QRC AssetPackageSource：实现 application 端口，从 qrc 前缀提供只读字节。
class QrcAssetPackageSource final : public AssetPackageSource {
public:
    explicit QrcAssetPackageSource(QString prefix)
        : prefix_(std::move(prefix))
    {
        if (prefix_.isEmpty()) {
            prefix_ = QStringLiteral(":/assets/primitives/industrial-assets");
        }
        // 归一化：允许 "qrc:/..."、":/..."、"/..."；统一为 ":/.../" 结尾
        if (prefix_.startsWith(QStringLiteral("qrc:/"))) prefix_ = prefix_.mid(4);  // qrc:/ -> :/
        if (!prefix_.startsWith(QLatin1Char(':'))) prefix_.prepend(QLatin1Char(':'));
        if (!prefix_.endsWith(QLatin1Char('/'))) prefix_.append(QLatin1Char('/'));
    }

    [[nodiscard]] std::vector<std::string> listFiles() const override
    {
        // 遍历 qrc 资源（完整递归，含多级子目录如 components/svg/）。
        // qrc 资源必须用 :/ 前缀路径才能被 QDir 识别。
        std::vector<std::string> out;
        std::function<void(const QString&, QString)> walk = [&](const QString& absDir, QString rel) {
            QDir dir(absDir);
            if (!dir.exists()) return;
            const auto subdirs = dir.entryList(QDir::Dirs | QDir::NoDotAndDotDot, QDir::Name);
            for (const auto& sub : subdirs) {
                walk(absDir + QLatin1Char('/') + sub,
                     rel.isEmpty() ? sub : rel + QLatin1Char('/') + sub);
            }
            const auto files = dir.entryList(QDir::Files | QDir::Readable, QDir::Name);
            for (const auto& f : files) {
                out.push_back((rel.isEmpty() ? f : rel + QLatin1Char('/') + f).toStdString());
            }
        };
        walk(prefix_, QString());
        std::sort(out.begin(), out.end());
        return out;
    }

    [[nodiscard]] std::optional<std::string> readFile(std::string_view relativePath) const override
    {
        const QString rel = QString::fromUtf8(relativePath.data(), static_cast<int>(relativePath.size()));
        return readQrcFile(prefix_ + rel);
    }

    [[nodiscard]] bool exists(std::string_view relativePath) const override
    {
        const QString rel = QString::fromUtf8(relativePath.data(), static_cast<int>(relativePath.size()));
        return QFileInfo::exists(prefix_ + rel);
    }

private:
    QString prefix_;
};

QVariantMap anchorToMap(const huayan::application::assets::AssetAnchor& a)
{
    QVariantMap m;
    m.insert(QStringLiteral("name"), QString::fromStdString(a.name));
    m.insert(QStringLiteral("x"), a.x);
    m.insert(QStringLiteral("y"), a.y);
    m.insert(QStringLiteral("direction"), QString::fromStdString(a.direction));
    m.insert(QStringLiteral("purpose"), QString::fromStdString(a.purpose));
    return m;
}

QVariantMap toMap(const AssetProjection& p)
{
    QVariantMap m;
    m.insert(QStringLiteral("id"), QString::fromStdString(p.id));
    m.insert(QStringLiteral("version"), QString::fromStdString(p.version));
    m.insert(QStringLiteral("kind"), QString::fromStdString(
                huayan::application::assets::toString(p.kind).data()));
    m.insert(QStringLiteral("type"), QString::fromStdString(p.type));
    m.insert(QStringLiteral("name"), QString::fromStdString(p.name));
    m.insert(QStringLiteral("category"), QString::fromStdString(p.category));
    m.insert(QStringLiteral("source"), QString::fromStdString(p.source));
    m.insert(QStringLiteral("readOnly"), p.readOnly);
    m.insert(QStringLiteral("offline"), p.offline);
    m.insert(QStringLiteral("compatible"), p.compatible);
    m.insert(QStringLiteral("compatibilityReason"), QString::fromStdString(p.compatibilityReason));
    m.insert(QStringLiteral("contentDigest"), QString::fromStdString(p.contentDigest));
    m.insert(QStringLiteral("designerEntryUri"), QString::fromStdString(p.designerEntryUri));
    m.insert(QStringLiteral("runtimeEntryUri"), QString::fromStdString(p.runtimeEntryUri));
    m.insert(QStringLiteral("defaultWidth"), p.defaultWidth);
    m.insert(QStringLiteral("defaultHeight"), p.defaultHeight);
    m.insert(QStringLiteral("loadState"),
             QString::fromStdString(huayan::application::assets::toString(p.loadState).data()));
    m.insert(QStringLiteral("errorCode"), QString::fromStdString(
                huayan::application::assets::toString(p.errorCode).data()));
    m.insert(QStringLiteral("errorMessage"), QString::fromStdString(p.errorMessage));

    // 结构化锚点（不再是字符串数组）
    QVariantList anchors;
    for (const auto& a : p.anchors) anchors.append(anchorToMap(a));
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
    QrcAssetPackageSource source(qrcDir);

    // 探测 catalog 顶层 id/version（QRC 读取 + 正式 JSON 解析）
    auto catalogBytes = source.readFile("catalog.json");
    if (!catalogBytes.has_value()) {
        emit packageChanged();
        emit readyChanged();
        return false;
    }
    std::string pkgId = "huayan-industrial-assets";
    std::string pkgVersion = "1.0.0";
    try {
        auto cat = huayan::infrastructure::assets::json::parseJson(*catalogBytes);
        if (cat.isObject()) {
            if (auto* v = cat.find("id"); v != nullptr && v->isString()) pkgId = v->asString();
            if (auto* v = cat.find("version"); v != nullptr && v->isString()) pkgVersion = v->asString();
        }
    } catch (const std::exception&) {
        // catalog 解析失败将走 readAssetPackage 的统一错误报告
    }

    const AssetPackageProjection proj = huayan::infrastructure::assets::readAssetPackage(
        pkgId, pkgVersion, source, AssetPackageReadOptions{});
    query_->assign(proj);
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
    AssetKind k = AssetKind::Unknown;
    if (kind == QStringLiteral("component")) k = AssetKind::Component;
    else if (kind == QStringLiteral("kit")) k = AssetKind::Kit;
    else if (kind == QStringLiteral("template")) k = AssetKind::Template;
    else if (kind == QStringLiteral("resource")) k = AssetKind::Resource;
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

QVariantList DesignerAssetModel::anchorsOf(const QString& id, const QString& version) const
{
    QVariantList out;
    if (!query_) return out;
    auto p = query_->find(id.toStdString(), version.toStdString());
    if (!p) return out;
    for (const auto& a : p->anchors) out.append(anchorToMap(a));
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
    m.insert(QStringLiteral("primaryColorToken"), QString::fromStdString(v.primaryColorToken()));
    m.insert(QStringLiteral("quality"), QString::fromStdString(v.qualityToken()));
    m.insert(QStringLiteral("severity"), QString::fromStdString(v.severityToken()));
    m.insert(QStringLiteral("freshness"), QString::fromStdString(v.freshnessToken()));
    m.insert(QStringLiteral("simulation"), QString::fromStdString(v.simulationToken()));
    m.insert(QStringLiteral("online"), QString::fromStdString(v.onlineToken()));
    m.insert(QStringLiteral("textLabel"), QString::fromStdString(v.textLabel()));
    m.insert(QStringLiteral("accessibleDescription"), QString::fromStdString(v.accessibleDescription()));
    m.insert(QStringLiteral("shapeToken"), QString::fromStdString(v.shapeToken()));
    m.insert(QStringLiteral("iconToken"), QString::fromStdString(v.iconToken()));
    m.insert(QStringLiteral("lineStyle"), QString::fromStdString(v.lineStyle()));
    m.insert(QStringLiteral("textureToken"), QString::fromStdString(v.textureToken()));
    m.insert(QStringLiteral("primary"), QString::fromStdString(
                toString(v.primary()).data()));
    QStringList badges;
    for (const auto& b : v.overlayBadges()) badges.append(QString::fromStdString(b));
    m.insert(QStringLiteral("overlayBadges"), badges);
    m.insert(QStringLiteral("requiresAttention"), v.requiresAttention());
    return m;
}

QString DesignerAssetModel::entryUri(const QString& id, const QString& version) const
{
    if (!query_) return {};
    auto p = query_->find(id.toStdString(), version.toStdString());
    if (!p) return {};
    const QString uri = QString::fromStdString(p->designerEntryUri);
    // 仅接受受控 qrc:/；拒绝 file:// http https 与裸磁盘路径
    if (!uri.startsWith(QStringLiteral("qrc:/"))) return {};
    return uri;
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
                huayan::application::assets::toString(query_->projection().errorCode).data())
                  : QStringLiteral("none");
}
QString DesignerAssetModel::errorMessage() const
{
    return query_ ? QString::fromStdString(query_->projection().errorMessage) : QString();
}
