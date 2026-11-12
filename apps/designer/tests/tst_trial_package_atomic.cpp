// #1177 P23 / CLI trial-export safety: never truncate the source .hy or prior package.
// This verifies the shared header-only Qt exporter without invoking Designer QML.
#include "runtimepackageexporter.h"

#include <QCoreApplication>
#include <QCryptographicHash>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QTemporaryDir>
#include <QString>
#include <iostream>

namespace {
int failures = 0;

void check(bool ok, const char* label)
{
    std::cout << (ok ? "[PASS] " : "[FAIL] ") << label << '\n';
    if (!ok) ++failures;
}

bool writeBytes(const QString& path, const QByteArray& data)
{
    QFile file(path);
    return file.open(QIODevice::WriteOnly | QIODevice::Truncate)
        && file.write(data) == data.size();
}

QByteArray readBytes(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) return {};
    return file.readAll();
}

QByteArray projectJson(const QString& id)
{
    const QJsonObject obj{
        {QStringLiteral("schemaVersion"), QStringLiteral("1.0.0")},
        {QStringLiteral("metadata"), QJsonObject{
            {QStringLiteral("id"), id},
            {QStringLiteral("name"), QStringLiteral("Atomic Trial Test")}
        }},
        {QStringLiteral("revision"), QJsonObject{
            {QStringLiteral("revisionId"), QStringLiteral("87654321-4321-4234-8234-123456789abc")},
            {QStringLiteral("sequence"), 0},
            {QStringLiteral("parentRevision"), QJsonValue(QJsonValue::Null)},
            {QStringLiteral("committedAt"), QStringLiteral("2026-11-12T00:00:00Z")},
            {QStringLiteral("committedBy"), QStringLiteral("unit-test")},
            {QStringLiteral("changeSummary"), QStringLiteral("fixture")}
        }},
        {QStringLiteral("content"), QJsonObject{}}
    };
    return QJsonDocument(obj).toJson(QJsonDocument::Compact);
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir tmp;
    check(tmp.isValid(), "temporary working directory exists");
    if (!tmp.isValid()) return 1;

    const QString source = tmp.filePath(QStringLiteral("source.hy"));
    const QString dest = tmp.filePath(QStringLiteral("trial-runtime-package.json"));
    const QString dest2 = tmp.filePath(QStringLiteral("trial-2.json"));
    const QByteArray input = projectJson(
        QStringLiteral("12345678-1234-4234-8234-123456789abc"));
    check(writeBytes(source, input), "source canonical fixture stored");
    if (!QFileInfo::exists(source)) return 1;

    // A valid trial export has stable bytes and validates its real model digest.
    const auto good = huayan::designer::buildRuntimePackage(input, dest, source);
    check(good.ok, "valid trial package exported");
    const QByteArray saved = readBytes(dest);
    const auto pkg = QJsonDocument::fromJson(saved).object();
    check(!saved.isEmpty() && good.size == saved.size(), "output size exact");
    check(pkg.value(QStringLiteral("projectId")).toString()
              == QStringLiteral("12345678-1234-4234-8234-123456789abc"),
          "project identity preserved");
    const QByteArray bundle = pkg.value(QStringLiteral("modelBundleJson"))
                                  .toString().toUtf8();
    check(pkg.value(QStringLiteral("contentHash")).toString()
              == QString::fromLatin1(
                  QCryptographicHash::hash(bundle, QCryptographicHash::Sha256).toHex()),
          "trial modelBundle SHA-256 authentic");
    const auto again = huayan::designer::buildRuntimePackage(input, dest2, source);
    check(again.ok && readBytes(dest2) == saved, "same input gives exact same trial bytes");

    // Both P23 and CLI pass the source path: direct overwrite must be rejected.
    const auto overwrite = huayan::designer::buildRuntimePackage(input, source, source);
    check(!overwrite.ok, "cannot overwrite source .hy with trial package");
    check(readBytes(source) == input, "source .hy unchanged after rejected overwrite");

    // An export name ending in .hy must never become a trial JSON output, even
    // when it is another existing project rather than the currently open source.
    const QString otherProject = tmp.filePath(QStringLiteral("other-project.HY"));
    check(writeBytes(otherProject, QByteArrayLiteral("OTHER_PROJECT_SENTINEL")),
          "second project fixture stored");
    const auto badExtension = huayan::designer::buildRuntimePackage(
        input, otherProject, source);
    check(!badExtension.ok, "trial export refuses any .hy extension");
    check(readBytes(otherProject) == QByteArrayLiteral("OTHER_PROJECT_SENTINEL"),
          "unrelated .hy project preserved");

    const auto missingSource = huayan::designer::buildRuntimePackage(
        input, dest, tmp.filePath(QStringLiteral("missing.hy")));
    check(!missingSource.ok, "trial exporter requires existing source project path");
    check(readBytes(dest) == saved, "existing trial preserved when source missing");

    // An invalid source must not truncate an existing valid trial package.
    const auto invalid = huayan::designer::buildRuntimePackage(
        QByteArrayLiteral("{truncated"), dest, source);
    check(!invalid.ok, "invalid JSON rejected");
    check(readBytes(dest) == saved, "existing package preserved on invalid input");

    // JSON objects with no identity must not produce pkg--1.0.0.
    const QByteArray noIdentity = projectJson(QString());
    const auto missingId = huayan::designer::buildRuntimePackage(noIdentity, dest, source);
    check(!missingId.ok, "missing canonical metadata.id rejected");
    check(readBytes(dest) == saved, "existing package preserved on missing identity");

    // Failed destination creation must never delete an already valid source.
    const auto badTarget = huayan::designer::buildRuntimePackage(
        input, tmp.path(), source); // directory, not file
    check(!badTarget.ok, "destination directory rejected");
    check(readBytes(source) == input, "source unchanged on destination failure");
    check(readBytes(dest) == saved, "existing package unchanged on destination failure");

    std::cout << (failures == 0 ? "TRIAL_EXPORT_ATOMIC_PASS\n" : "TRIAL_EXPORT_ATOMIC_FAIL\n");
    return failures == 0 ? 0 : 1;
}
