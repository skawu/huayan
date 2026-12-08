#pragma once

// RuntimePackage 导出助手（头文件内联，命令行与 ProjectDocumentController 共用，保证
// CLI --export-runtime-package 与 UI 共用试验 JSON 导出，不代表正式目录包发布）。
//
// 输入：canonical 工程文档原始字节（与 Runtime --project 摄取的内容完全一致）。
// 处理：严格 JSON 解析校验 -> Compact 重序列化（确定性字节，用于内容寻址哈希）-> SHA-256。
// 产物：huayan-runtime-package/1.0 包（packageId / projectId / contentHash / manifestJson /
//       modelBundleJson）。任何校验失败一律 fail-closed，绝不产出残包。
//
// 说明：JSON 序列化本身会正确转义字符串内换行，外层包与内层 modelBundle 都是合法 JSON；
// 所谓"裸换行导致非法 JSON"并不成立，不属于缺陷。

#include <QByteArray>
#include <QFileInfo>
#include <QSaveFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QJsonValue>
#include <QCryptographicHash>
#include <QString>

namespace huayan::designer {

struct RuntimePackageBuildResult {
    bool ok = false;
    QString error;
    QString contentHash;   // SHA-256(modelBundleCompact)
    qint64 size = 0;       // 落盘字节数
};

// A draft object has no resolved application-member/data projection. Treat a
// malformed object subkey as unresolved too. Shared by CLI and Designer export.
inline bool hasUnprojectedIndustrialObjects(const QJsonObject &root)
{
    const QJsonObject content = root.value(QStringLiteral("content")).toObject();
    const QJsonObject definitions = content.value(QStringLiteral("definitions")).toObject();
    const QJsonObject objects = content.value(QStringLiteral("objects")).toObject();
    const QJsonObject applications = content.value(QStringLiteral("applications")).toObject();
    const QJsonObject data = content.value(QStringLiteral("data")).toObject();
    const QJsonValue types = definitions.value(QStringLiteral("objectTypes"));
    const QJsonValue instances = objects.value(QStringLiteral("instances"));
    const QJsonValue appDefs = definitions.value(QStringLiteral("applicationDefinitions"));
    const QJsonValue appInstances = applications.value(QStringLiteral("applicationInstances"));
    const QJsonValue memberConnections = data.value(QStringLiteral("objectMemberConnections"));
    const auto unresolved = [](const QJsonValue &v) {
        return !v.isUndefined() && (!v.isArray() || !v.toArray().isEmpty());
    };
    return unresolved(types) || unresolved(instances)
        || unresolved(appDefs) || unresolved(appInstances) || unresolved(memberConnections);
}

inline RuntimePackageBuildResult buildRuntimePackage(
    const QByteArray& canonicalSourceJson, const QString& outPath,
    const QString& sourcePath)
{
    RuntimePackageBuildResult r;

    const QString sourceCanonical = QFileInfo(sourcePath).canonicalFilePath();
    if (sourceCanonical.isEmpty()) {
        r.error = QStringLiteral("trial export requires an existing source project");
        return r;
    }
    if (QFileInfo(outPath).suffix().compare(QStringLiteral("hy"), Qt::CaseInsensitive) == 0) {
        r.error = QStringLiteral("refusing to write trial package to a .hy project path");
        return r;
    }
    const QString targetCanonical = QFileInfo(outPath).canonicalFilePath();
#ifdef _WIN32
    constexpr auto pathCase = Qt::CaseInsensitive;
#else
    constexpr auto pathCase = Qt::CaseSensitive;
#endif
    if (!targetCanonical.isEmpty() && sourceCanonical.compare(targetCanonical, pathCase) == 0) {
        r.error = QStringLiteral("refusing to overwrite source project with trial package");
        return r;
    }

    // 1) 严格解析校验：源非合法 JSON 对象时 fail-closed。
    QJsonParseError parseErr{};
    const QJsonDocument doc = QJsonDocument::fromJson(canonicalSourceJson, &parseErr);
    if (parseErr.error != QJsonParseError::NoError) {
        r.error = QStringLiteral("invalid canonical JSON (")
            + parseErr.errorString() + QStringLiteral(" at offset ")
            + QString::number(parseErr.offset) + QStringLiteral(")");
        return r;
    }
    if (!doc.isObject()) {
        r.error = QStringLiteral("canonical JSON is not an object");
        return r;
    }
    if (hasUnprojectedIndustrialObjects(doc.object())) {
        r.error = QStringLiteral(
            "OBJECT_MODEL_DRAFT_UNPUBLISHABLE: industrial object drafts lack member resolution and RuntimeSnapshot projection");
        return r;
    }

    // 2) Compact 重序列化以获得确定性字节（用于内容寻址哈希 contentHash）。
    const QByteArray compact = doc.toJson(QJsonDocument::Compact);
    const QString contentHash = QString::fromLatin1(
        QCryptographicHash::hash(compact, QCryptographicHash::Sha256).toHex());

    // 3) 工程身份取自 canonical 文档 metadata.id（与 Runtime 接纳时读取的一致）。
    const QString projectId = doc.object()
        .value(QStringLiteral("metadata")).toObject()
        .value(QStringLiteral("id")).toString();

    if (projectId.trimmed().isEmpty()) {
        r.error = QStringLiteral("canonical project metadata.id is missing");
        return r;
    }

    // 4) 组装试验格式 huayan-runtime-package/1.0 包。
    QJsonObject manifest;
    manifest.insert(QStringLiteral("schema"), QStringLiteral("huayan-runtime-package/1.0"));
    manifest.insert(QStringLiteral("modelBundleSha256"), contentHash);
    manifest.insert(QStringLiteral("modelBundleBytes"), compact.size());

    QJsonObject pkg;
    pkg.insert(QStringLiteral("schemaVersion"), QStringLiteral("huayan-runtime-package/1.0"));
    pkg.insert(QStringLiteral("packageId"),
               QStringLiteral("pkg-") + projectId + QStringLiteral("-1.0.0"));
    pkg.insert(QStringLiteral("packageVersion"), QStringLiteral("1.0.0"));
    pkg.insert(QStringLiteral("status"), QStringLiteral("built"));
    pkg.insert(QStringLiteral("projectId"), projectId);
    pkg.insert(QStringLiteral("createdBy"), QStringLiteral("HuayanDesigner"));
    pkg.insert(QStringLiteral("contentHash"), contentHash);
    pkg.insert(QStringLiteral("modelBundleJson"), QString::fromUtf8(compact));
    pkg.insert(QStringLiteral("manifestJson"),
               QString::fromUtf8(QJsonDocument(manifest).toJson(QJsonDocument::Compact)));

    // 5) 写入 + 完整性校验：写盘失败或字节数对不上即 fail-closed。
    QSaveFile out(outPath);
    out.setDirectWriteFallback(false);
    if (!out.open(QIODevice::WriteOnly)) {
        r.error = QStringLiteral("cannot open output: ") + outPath + QStringLiteral(" (") + out.errorString() + QStringLiteral(")");
        return r;
    }
    const QByteArray pkgBytes = QJsonDocument(pkg).toJson(QJsonDocument::Compact);
    const qint64 written = out.write(pkgBytes);
    if (written != pkgBytes.size()) {
        out.cancelWriting();
        r.error = QStringLiteral("incomplete write to: ") + outPath;
        return r;
    }
    if (!out.commit()) {
        r.error = QStringLiteral("cannot commit output: ") + outPath + QStringLiteral(" (") + out.errorString() + QStringLiteral(")");
        return r;
    }

    r.ok = true;
    r.contentHash = contentHash;
    r.size = written;
    return r;
}

}  // namespace huayan::designer
