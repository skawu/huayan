// #1177: reject JSON-shaped but noncanonical .hy in the P23 trial export path.
#include "projectdocumentcontroller.h"

#include <QCoreApplication>
#include <QFile>
#include <QTemporaryDir>
#include <QVariantMap>
#include <iostream>

namespace {
int failures = 0;

void check(bool cond, const char* message)
{
    std::cout << (cond ? "[PASS] " : "[FAIL] ") << message << '\n';
    if (!cond) ++failures;
}

bool writeFile(const QString& path, const QByteArray& data)
{
    QFile f(path);
    return f.open(QIODevice::WriteOnly | QIODevice::Truncate)
        && f.write(data) == data.size();
}

QByteArray readFile(const QString& path)
{
    QFile f(path);
    return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{};
}
} // namespace

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);
    QTemporaryDir dir;
    check(dir.isValid(), "temporary directory");
    if (!dir.isValid()) return 1;

    ProjectDocumentController controller;
    const QString project = dir.filePath(QStringLiteral("bad-canonical.hy"));
    const QString target = dir.filePath(QStringLiteral("old-trial.json"));
    const QByteArray previous = QByteArrayLiteral("PREEXISTING_TRIAL_PACKAGE");
    check(writeFile(target, previous), "existing output fixture");

    // Before this fix, a parseable JSON object with metadata.id passed the
    // trial header-only exporter, even if the canonical revision was invalid.
    const QByteArray badCanonical = QByteArrayLiteral(
        "{\"schemaVersion\":\"1.0.0\","
        "\"metadata\":{\"id\":\"12345678-1234-4234-8234-123456789abc\"},"
        "\"revision\":{},\"content\":{}}");
    check(writeFile(project, badCanonical), "noncanonical fixture");
    const QVariantMap r = controller.exportRuntimePackage(project, target);
    check(!r.value(QStringLiteral("ok")).toBool(), "invalid canonical project rejected");
    check(readFile(target) == previous, "existing trial package preserved");
    check(readFile(project) == badCanonical, "invalid source preserved");

    const QByteArray truncated = QByteArrayLiteral("{truncated");
    check(writeFile(project, truncated), "truncated JSON fixture");
    const QVariantMap r2 = controller.exportRuntimePackage(project, target);
    check(!r2.value(QStringLiteral("ok")).toBool(), "malformed canonical project rejected");
    check(readFile(target) == previous, "existing trial preserved after malformed input");
    check(readFile(project) == truncated, "malformed source preserved");

    std::cout << (failures ? "TRIAL_CANONICAL_FAIL\n" : "TRIAL_CANONICAL_PASS\n");
    return failures == 0 ? 0 : 1;
}
