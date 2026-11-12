#pragma once

// RuntimePackage 导出助手（头文件内联，命令行与 ProjectDocumentController 共用，保证
// CLI --export-runtime-package 与 P23 导出 UI 产出的试验包逐字节一致）。
//
// 输入：canonical 工程文档原始字节（与 Runtime --project 摄取的内容完全一致）。
// 处理：严格 JSON 解析校验 -> Compact 重序列化（确定性字节，用于内容寻址哈希）-> SHA-256。
// 产物：试验格式 huayan-runtime-package/1.0（packageId / projectId / contentHash / manifestJson /
//       modelBundleJson）。任何校验失败一律 fail-closed，绝不产出残包。
//
// 说明：JSON 序列化本身会正确转义字符串内换行，外层包与内层 modelBundle 都是合法 JSON；
// 所谓"裸换行导致非法 JSON"并不成立，不属于缺陷。
// 注意：这是供简化 Runtime --package 验证的试验包，不是正式 RuntimeSnapshot/发布链。
// 使用 QSaveFile 原子提交；写盘失败不得截断旧文件或覆盖源工程。

#include <QByteArray>
#include <QFileInfo>
#include <QSaveFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonParseError>
#include <QCryptographicHash>
#include <QString>

namespace huayan::designer {

struct RuntimePackageBuildResult {
    bool ok = false;
    QString error;
    QString contentHash;   // SHA-256(modelBundleCompact)
    qint64 size = 0;       // 落盘字节数
};

inline RuntimePackageBuildResult buildRuntimePackage(
    const QByteArray& canonicalSourceJson, const QString& outPath,
    const QString& sourcePath)
{
    RuntimePackageBuildResult r;

    // 试验包只能由已落盘工程导出；不允许任何调用方绕过源文件防覆盖检查。
    const QString sourceCanonical = QFileInfo(sourcePath).canonicalFilePath();
    if (sourceCanonical.isEmpty()) {
        r.error = QStringLiteral("trial export requires an existing source project");
        return r;
    }
    // 任何 .hy 目标都属于工程文档命名空间；绝不允许用试验 JSON 包覆盖。
    if (QFileInfo(outPath).suffix().compare(QStringLiteral("hy"), Qt::CaseInsensitive) == 0) {
        r.error = QStringLiteral("refusing to write trial package to a .hy project path");
        return r;
    }
    const QString targetCanonical = QFileInfo(outPath).canonicalFilePath();
    if (!targetCanonical.isEmpty() && sourceCanonical == targetCanonical) {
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

    // 5) QSaveFile 在目标同目录生成临时文件并原子提交；失败保留旧目标内容。
    // 禁止 direct write fallback，避免无法创建临时文件时退化成截断源/旧包。
    QSaveFile out(outPath);
    out.setDirectWriteFallback(false);
    if (!out.open(QIODevice::WriteOnly)) {
        r.error = QStringLiteral("cannot open output: ") + outPath
                + QStringLiteral(" (") + out.errorString() + QStringLiteral(")");
        return r;
    }
    const QByteArray pkgBytes = QJsonDocument(pkg).toJson(QJsonDocument::Compact);
    const qint64 written = out.write(pkgBytes);
    if (written < 0 || written != pkgBytes.size()) {
        out.cancelWriting();
        r.error = QStringLiteral("incomplete write to: ") + outPath;
        return r;
    }
    if (!out.commit()) {
        r.error = QStringLiteral("cannot commit output: ") + outPath
                + QStringLiteral(" (") + out.errorString() + QStringLiteral(")");
        return r;
    }

    r.ok = true;
    r.contentHash = contentHash;
    r.size = written;
    return r;
}

}  // namespace huayan::designer
