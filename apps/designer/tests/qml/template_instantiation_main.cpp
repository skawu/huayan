// 真实模板实例化专项（#1177 负责人复核 7122846712）：
// 连续两次从同一只读 canonical 样例铸造独立工程：不同身份、不同可写文件、源工程不变，
// 且新文件 metadata.id 与返回身份一致。直接驱动 ProjectDocumentController 权威层，
// 不涉及 UI（UI 接线由 RealUIJourney / ProjectSession 覆盖）。
#include "engineering_helpers.h"
#include <QJsonDocument>

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    // 将工程库重定向到临时目录，避免污染真实 AppData。
    QTemporaryDir tmp;
    if (!tmp.isValid()) { std::printf("FAIL: temp dir\n"); return 1; }
    qputenv("APPDATA", tmp.path().toUtf8());
    qputenv("XDG_DATA_HOME", tmp.path().toUtf8());
    QCoreApplication app(argc, argv);

    ProjectDocumentController controller;
    const QString source = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    QFile sf(source);
    const bool sourceOpen = sf.open(QIODevice::ReadOnly);
    const QByteArray before = sourceOpen ? sf.readAll() : QByteArray();
    if (sourceOpen) sf.close();
    eng::check(!before.isEmpty(), "template source .hy exists and readable");
    if (before.isEmpty()) return 1;

    const QVariantMap m1 = controller.createProjectFromTemplate(
        source, QStringLiteral("模板实例一"), QStringLiteral("designer"));
    const QVariantMap m2 = controller.createProjectFromTemplate(
        source, QStringLiteral("模板实例二"), QStringLiteral("designer"));
    const QString id1 = m1.value(QStringLiteral("projectId")).toString();
    const QString id2 = m2.value(QStringLiteral("projectId")).toString();
    const QString path1 = m1.value(QStringLiteral("path")).toString();
    const QString path2 = m2.value(QStringLiteral("path")).toString();
    eng::check(!id1.isEmpty() && !id2.isEmpty() && id1 != id2,
        "two instantiations mint distinct project identities");
    eng::check(!path1.isEmpty() && !path2.isEmpty() && path1 != path2
        && QFile::exists(path1) && QFile::exists(path2),
        "two instantiations write distinct independent .hy files");

    QFile sf2(source);
    const QByteArray after = sf2.open(QIODevice::ReadOnly) ? sf2.readAll() : QByteArray();
    if (sf2.isOpen()) sf2.close();
    eng::check(before == after, "source template bytes unchanged");

    const QVariantMap raw1 = eng::readRaw(path1);
    const QString rawId = raw1.value(QStringLiteral("metadata")).toMap()
        .value(QStringLiteral("id")).toString();
    const QString rawName = raw1.value(QStringLiteral("metadata")).toMap()
        .value(QStringLiteral("name")).toString();
    eng::check(rawId == id1, "instantiated .hy metadata.id equals returned identity");
    eng::check(rawName == QStringLiteral("模板实例一"), "instantiated .hy carries requested name");

    // 新工程必须包含源模板的 presentation content（画面/图元），不是空壳。
    const QVariantList pages = raw1.value(QStringLiteral("content")).toMap()
        .value(QStringLiteral("presentation")).toMap().value(QStringLiteral("pages")).toList();
    int itemCount = 0;
    for (const QVariant& p : pages)
        itemCount += p.toMap().value(QStringLiteral("items")).toList().size();
    eng::check(pages.size() >= 1 && itemCount >= 6,
        "instantiated .hy preserves source screens/widgets (real content copied)");

    std::printf("TEMPLATE-INSTANTIATION %s (%d failures)\n",
                eng::g_failures == 0 ? "PASS" : "FAIL", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
