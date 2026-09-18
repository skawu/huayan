#include "runtimeprojectview.h"

#include <QByteArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QString>
#include <QVariant>

namespace huayan::runtime {

namespace {

constexpr const char* kViewAuthority =
    "derived-view:huayan::domain::engineering::ProjectDocument";

/// canonical slot 的 opaque JSON 文本 → Qt 值域（视图投影；不改写、不重编码）。
/// 空文本 / 非对象 / 非法 JSON ⇒ 不产生任何键（不猜测、不回落 legacy）。
void mergeSlot(QVariantMap& view, const std::string& slotJson,
               std::initializer_list<const char*> keys)
{
    if (slotJson.empty()) {
        return;
    }
    const QByteArray raw(slotJson.data(), static_cast<int>(slotJson.size()));
    const QJsonDocument doc = QJsonDocument::fromJson(raw);
    if (!doc.isObject()) {
        return;
    }
    const QJsonObject obj = doc.object();
    for (const char* key : keys) {
        const auto it = obj.constFind(QString::fromUtf8(key));
        if (it != obj.constEnd()) {
            view.insert(QString::fromUtf8(key), it->toVariant());
        }
    }
}

}  // namespace

const char* runtimeProjectViewAuthorityToken() noexcept
{
    return kViewAuthority;
}

QVariantMap runtimeProjectView(const huayan::domain::engineering::ProjectDocument& doc)
{
    QVariantMap view;
    view.insert(QStringLiteral("schemaVersion"),
                QString::fromStdString(doc.schemaVersion));
    view.insert(QStringLiteral("projectId"),
                QString::fromStdString(doc.metadata.id.value));
    view.insert(QStringLiteral("name"),
                QString::fromStdString(doc.metadata.name));
    view.insert(QStringLiteral("description"),
                QString::fromStdString(doc.metadata.description));
    view.insert(QStringLiteral("viewAuthority"),
                QString::fromUtf8(kViewAuthority));

    mergeSlot(view, doc.content.presentation,
              {"entryPageId", "designResolution", "pages", "theme"});
    mergeSlot(view, doc.content.data, {"tags", "dataSources"});
    // `trendConfig` 为 canonical 落点；`trendConfigs` 仅作历史别名兼容读取（只读视图）。
    mergeSlot(view, doc.content.monitoring, {"alarmRules", "trendConfig", "trendConfigs"});
    return view;
}

}  // namespace huayan::runtime
