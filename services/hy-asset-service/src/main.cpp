// hy-asset-service — V0.5 最小资产目录骨架
// 读取 assets/resources/industrial-assets/catalog.json 并遍历各条目

#include <QCoreApplication>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QTextStream>
#include <QDebug>

static QJsonObject readJsonFile(const QString &path) {
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "Failed to open:" << path;
        return {};
    }
    QJsonParseError err;
    QJsonDocument doc = QJsonDocument::fromJson(file.readAll(), &err);
    if (err.error != QJsonParseError::NoError) {
        qWarning() << "JSON parse error in" << path << ":" << err.errorString();
        return {};
    }
    return doc.object();
}

static void printComponent(const QString &catalogDir, const QString &relPath) {
    QString path = QDir(catalogDir).filePath(relPath);
    QJsonObject obj = readJsonFile(path);
    if (obj.isEmpty()) return;
    QTextStream out(stdout);
    out << "  [COMPONENT] " << obj.value("id").toString()
        << " type=" << obj.value("type").toString()
        << " name=" << obj.value("name").toString()
        << " category=" << obj.value("category").toString();
    QJsonObject sz = obj.value("defaultSize").toObject();
    if (!sz.isEmpty())
        out << " size=" << sz.value("width").toInt() << "x" << sz.value("height").toInt();
    out << " runtimeUri=" << obj.value("runtimeEntryUri").toString() << Qt::endl;
}

static void printTemplate(const QString &catalogDir, const QString &relPath) {
    QString path = QDir(catalogDir).filePath(relPath);
    QJsonObject obj = readJsonFile(path);
    if (obj.isEmpty()) return;
    QTextStream out(stdout);
    out << "  [TEMPLATE] " << obj.value("id").toString()
        << " name=" << obj.value("name").toString()
        << " kind=" << obj.value("kind").toString()
        << " industry=" << obj.value("industry").toString();
    QJsonArray pages = obj.value("pages").toArray();
    out << " pages=" << pages.size() << Qt::endl;
}

static void printKit(const QString &catalogDir, const QString &relPath) {
    QString path = QDir(catalogDir).filePath(relPath);
    QJsonObject obj = readJsonFile(path);
    if (obj.isEmpty()) return;
    QTextStream out(stdout);
    out << "  [KIT] " << obj.value("id").toString()
        << " name=" << obj.value("name").toString() << Qt::endl;
}

int main(int argc, char *argv[]) {
    QCoreApplication app(argc, argv);
    QTextStream out(stdout);

    QString catalogDir = "assets/resources/industrial-assets";
    if (argc > 1)
        catalogDir = QString::fromLocal8Bit(argv[1]);

    QString catalogPath = QDir(catalogDir).filePath("catalog.json");
    QJsonObject catalog = readJsonFile(catalogPath);
    if (catalog.isEmpty()) {
        qCritical() << "Failed to read catalog.json from" << catalogDir;
        return 1;
    }

    out << "=== Huayan Asset Catalog ===" << Qt::endl;
    out << "id:    " << catalog.value("id").toString() << Qt::endl;
    out << "name:  " << catalog.value("name").toString() << Qt::endl;
    out << "version: " << catalog.value("version").toString() << Qt::endl;
    out << Qt::endl;

    auto printList = [&](const char *label, const QString &key) {
        QJsonArray arr = catalog.value(key).toArray();
        out << "--- " << label << " (" << arr.size() << ") ---" << Qt::endl;
        for (const auto &v : arr) {
            QString relPath = v.toString();
            if (key == QLatin1String("components"))
                printComponent(catalogDir, relPath);
            else if (key == QLatin1String("templates"))
                printTemplate(catalogDir, relPath);
            else if (key == QLatin1String("kits"))
                printKit(catalogDir, relPath);
        }
        out << Qt::endl;
    };

    printList("Components", "components");
    printList("Templates",  "templates");
    printList("Kits",       "kits");

    out << "Done." << Qt::endl;
    return 0;
}
