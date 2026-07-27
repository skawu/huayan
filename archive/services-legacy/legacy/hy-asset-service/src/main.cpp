// hy-asset-service — CLI 入口，委托 AssetCatalogProvider 完成数据读取与输出

#include <QCoreApplication>
#include <QTextStream>
#include "AssetCatalogProvider.h"

static void printComponents(const AssetCatalogProvider &provider, QTextStream &out) {
    out << "--- Components (" << provider.componentCount() << ") ---" << Qt::endl;
    for (const auto &c : provider.components()) {
        out << "  [COMPONENT] " << c.id
            << " type=" << c.type
            << " name=" << c.name
            << " category=" << c.category;
        if (c.defaultWidth > 0)
            out << " size=" << c.defaultWidth << "x" << c.defaultHeight;
        out << " runtimeUri=" << c.runtimeEntryUri << Qt::endl;
    }
    out << Qt::endl;
}

static void printTemplates(const AssetCatalogProvider &provider, QTextStream &out) {
    out << "--- Templates (" << provider.templateCount() << ") ---" << Qt::endl;
    for (const auto &t : provider.templates()) {
        out << "  [TEMPLATE] " << t.id
            << " name=" << t.name
            << " kind=" << t.kind
            << " industry=" << t.industry
            << " pages=" << t.pageCount << Qt::endl;
    }
    out << Qt::endl;
}

static void printKits(const AssetCatalogProvider &provider, QTextStream &out) {
    out << "--- Kits (" << provider.kitCount() << ") ---" << Qt::endl;
    for (const auto &k : provider.kits())
        out << "  [KIT] " << k.id << " name=" << k.name << Qt::endl;
    out << Qt::endl;
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    QString catalogDir = "assets/resources/industrial-assets";
    if (argc > 1)
        catalogDir = QString::fromLocal8Bit(argv[1]);

    AssetCatalogProvider provider(catalogDir);
    if (!provider.load()) {
        qCritical() << provider.lastError();
        return 1;
    }

    out << "=== Huayan Asset Catalog ===" << Qt::endl;
    out << "id:      " << provider.catalogId() << Qt::endl;
    out << "name:    " << provider.catalogName() << Qt::endl;
    out << "version: " << provider.catalogVersion() << Qt::endl;
    out << Qt::endl;

    printComponents(provider, out);
    printTemplates(provider, out);
    printKits(provider, out);

    out << "Done." << Qt::endl;
    return 0;
}
