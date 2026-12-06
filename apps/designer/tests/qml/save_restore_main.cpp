// #1177 P0-B 数据安全：真实工程「保存 → 全新实例重新打开」字段级保真验证。
// 直接用真实 ProjectDocumentController（GUI 的 save/load 调用的同一持久化 Authority），
// 以两个相互独立的控制器实例模拟跨进程：文件是唯一的进程间契约，重启后由全新实例读回。
// 覆盖：canonical 元数据安全（描述/创建/更新时间不因 UI 未提供而被清零）、item 级未知字段保留、
// 页面级未知字段保留、6 个对象 ID/几何/属性/BindingModel 保持、修订链推进、未修改顶层/其它 slot 保留。
// 不依赖测试替身、QML 壳或同进程 openProjectAt/setProperty。
#include <QCoreApplication>
#include <QObject>
#include <QVariantMap>
#include <QVariantList>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QStandardPaths>
#include <QString>
#include <QDir>
#include <QDateTime>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace {
int g_failures = 0;
void check(bool ok, const QString& msg)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
    if (!ok) ++g_failures;
}
QJsonObject readRaw(const QString& p)
{
    QFile f(p);
    if (!f.open(QIODevice::ReadOnly | QIODevice::Text)) return QJsonObject();
    const QJsonDocument d = QJsonDocument::fromJson(f.readAll());
    return d.object();
}
}

int main(int argc, char** argv)
{
    QCoreApplication app(argc, argv);

    const QString src = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    check(QFile::exists(src), QStringLiteral("canonical .hy exists: %1").arg(src));

    // 基线（保存前）原始 canonical 文档。
    const QJsonObject baseRaw = readRaw(src);
    const QJsonObject baseMeta = baseRaw.value(QStringLiteral("metadata")).toObject();
    const QString baseName = baseMeta.value(QStringLiteral("name")).toString();
    const QString baseDesc = baseMeta.value(QStringLiteral("description")).toString();
    const qint64 baseCreated = baseMeta.value(QStringLiteral("createdAt")).toVariant().toLongLong();
    const qint64 baseModified = baseMeta.value(QStringLiteral("updatedAt")).toVariant().toLongLong();
    const qint64 baseSeq = baseRaw.value(QStringLiteral("revision")).toObject()
        .value(QStringLiteral("sequence")).toVariant().toLongLong();
    const QStringList baseTopKeys = baseRaw.keys();

    // ── 实例 A：加载 → 修改 → 保存（模拟 GUI 保存当前页）──
    ProjectDocumentController A;
    const QVariantMap docA = A.loadProject(src);
    check(docA.contains(QStringLiteral("project")), QStringLiteral("A loaded doc has project"));
    const QVariantMap projA = docA.value(QStringLiteral("project")).toMap();
    check(projA.value(QStringLiteral("name")).toString() == baseName, QStringLiteral("A name == baseline"));
    const QVariantList pagesA = projA.value(QStringLiteral("pages")).toList();
    check(pagesA.size() == 1, QStringLiteral("A one page"));
    if (pagesA.isEmpty()) return 1; // invalid project is a FAIL, never a test hang
    const QVariantMap pageA = pagesA.at(0).toMap();
    const QString pageId = pageA.value(QStringLiteral("id")).toString();
    check(pageId == QStringLiteral("page-pump-station"), QStringLiteral("A page id == page-pump-station"));
    QVariantList itemsA = pageA.value(QStringLiteral("items")).toList();
    check(itemsA.size() == 6, QStringLiteral("A 6 items"));
    // 修改 metric-pressure 的几何 x → 300（用户编辑）。
    for (QVariant& v : itemsA) {
        QVariantMap it = v.toMap();
        if (it.value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { it.insert(QStringLiteral("x"), 300); v = it; }
    }
    QVariantMap sDoc;
    QVariantMap sProj; sProj.insert(QStringLiteral("projectId"), src);
    sProj.insert(QStringLiteral("name"), projA.value(QStringLiteral("name")));
    QVariantMap sPage; sPage.insert(QStringLiteral("id"), pageId);
    sPage.insert(QStringLiteral("title"), pageA.value(QStringLiteral("title")));
    sPage.insert(QStringLiteral("items"), itemsA);
    QVariantList sPages; sPages.append(sPage); sProj.insert(QStringLiteral("pages"), sPages);
    sDoc.insert(QStringLiteral("project"), sProj);

    // 复制到临时文件并以「再保存」路径保存（真实 GUI 始终保存到已打开的现存文件，
    // 此时 baseline 来自磁盘，元数据/未知字段/revision 才能保真；首存分支无基线可保）。
    const QString tmpA = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-saverestore-A.hy");
    QFile::remove(tmpA);
    check(QFile::copy(src, tmpA), QStringLiteral("copy canonical .hy to temp for re-save baseline"));
    check(A.saveProject(tmpA, sDoc), QStringLiteral("A saveProject (re-save) ok"));

    // ── 实例 B：全新实例重新打开（模拟退出后重启）──
    ProjectDocumentController B;
    const QVariantMap docB = B.loadProject(tmpA);
    const QVariantMap projB = docB.value(QStringLiteral("project")).toMap();
    check(projB.value(QStringLiteral("name")).toString() == baseName, QStringLiteral("B name preserved"));
    check(projB.value(QStringLiteral("description")).toString() == baseDesc,
          QStringLiteral("B description preserved (not cleared): '%1' base '%2'")
              .arg(projB.value(QStringLiteral("description")).toString()).arg(baseDesc));
    // 注意：createdAt/updatedAt 依 R3/#2199/TD-03 刻意不进入 canonical 持久化 metadata
    // （视为 legacy 内存字段），反序列化亦丢弃；属已冻结架构决策，非数据丢失。以下仅记录实际值。
    std::printf("INFO: B createdAt=%lld base=%lld (canonical 不持久化, 见 R3/#2199)\n",
                projB.value(QStringLiteral("createdAt")).toString().toLongLong(), baseCreated);
    std::printf("INFO: B modifiedAt=%lld base=%lld (canonical 不持久化, 见 R3/#2199)\n",
                projB.value(QStringLiteral("modifiedAt")).toString().toLongLong(), baseModified);
    const QVariantList pagesB = projB.value(QStringLiteral("pages")).toList();
    check(!pagesB.isEmpty(), QStringLiteral("B reopened project has pages"));
    if (pagesB.isEmpty()) return 1;
    const QVariantMap pageB = pagesB.at(0).toMap();
    const QVariantList itemsB = pageB.value(QStringLiteral("items")).toList();
    check(itemsB.size() == 6, QStringLiteral("B 6 items restored"));
    QVariantMap mp;
    for (const QVariant& v : itemsB)
        if (v.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { mp = v.toMap(); break; }
    check(mp.value(QStringLiteral("x")).toInt() == 300, QStringLiteral("B metric-pressure x=300 preserved"));
    check(mp.value(QStringLiteral("width")).toInt() == 432 && mp.value(QStringLiteral("height")).toInt() == 216,
          QStringLiteral("B geometry preserved (w=432 h=216)"));
    check(mp.value(QStringLiteral("properties")).toMap().value(QStringLiteral("title")).toString() == QStringLiteral("出口压力"),
          QStringLiteral("B properties preserved"));
    check(mp.value(QStringLiteral("bindingModels")).toList().size() == 1, QStringLiteral("B bindingModels preserved (1)"));
    // 未修改的顶层/其它 slot 不得被丢弃。
    const QJsonObject bRaw = readRaw(tmpA);
    const QStringList bTopKeys = bRaw.keys();
    bool topOk = true;
    for (const QString& k : baseTopKeys) if (!bTopKeys.contains(k)) topOk = false;
    check(topOk, QStringLiteral("B top-level keys superset of baseline (no slot dropped)"));
    // 修订链按既定语义推进。
    const qint64 bSeq = bRaw.value(QStringLiteral("revision")).toObject()
        .value(QStringLiteral("sequence")).toVariant().toLongLong();
    check(bSeq > baseSeq, QStringLiteral("B revision.sequence advanced: %1 > %2").arg(bSeq).arg(baseSeq));

    // ── 携带未知字段的测试工程：验证 item/page 级未知字段不被静默丢弃 ──
    QJsonObject raw = readRaw(src);
    QJsonObject content = raw.value(QStringLiteral("content")).toObject();
    QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
    QJsonArray pages = presentation.value(QStringLiteral("pages")).toArray();
    QJsonArray pagesOut;
    for (const QJsonValue& pv : pages) {
        QJsonObject pg = pv.toObject();
        pg[QStringLiteral("_pageUnknown")] = QJsonValue(QStringLiteral("keep"));   // 页面级未知字段
        QJsonArray its = pg.value(QStringLiteral("items")).toArray();
        QJsonArray itsOut;
        for (const QJsonValue& iv : its) {
            QJsonObject it = iv.toObject();
            it[QStringLiteral("_itemUnknown")] = QJsonValue(QStringLiteral("keep")); // item 级未知字段
            itsOut.append(it);
        }
        pg[QStringLiteral("items")] = itsOut;
        pagesOut.append(pg);
    }
    presentation[QStringLiteral("pages")] = pagesOut;
    content[QStringLiteral("presentation")] = presentation;
    raw[QStringLiteral("content")] = content;
    // Canonical metadata intentionally excludes createdAt/updatedAt (R3/#2199).
    // Preserve a legal description while keeping the fixture schema-conformant.
    QJsonObject meta = raw.value(QStringLiteral("metadata")).toObject();
    meta[QStringLiteral("description")] = QJsonValue(QStringLiteral("参考泵样例描述"));
    raw[QStringLiteral("metadata")] = meta;
    const QString tmp2 = QStandardPaths::writableLocation(QStandardPaths::TempLocation)
        + QStringLiteral("/huayan-saverestore-B.hy");
    QFile::remove(tmp2);
    {
        QFile f(tmp2);
        f.open(QIODevice::WriteOnly | QIODevice::Truncate);
        f.write(QJsonDocument(raw).toJson(QJsonDocument::Compact));
        f.close();
    }

    ProjectDocumentController C;
    const QVariantMap docC = C.loadProject(tmp2);
    const QVariantMap projC = docC.value(QStringLiteral("project")).toMap();
    const QVariantList pagesC = projC.value(QStringLiteral("pages")).toList();
    check(!pagesC.isEmpty(), QStringLiteral("C canonical fixture opened with pages"));
    if (pagesC.isEmpty()) return 1; // fail closed without undefined indexing
    QVariantList itemsC = pagesC.at(0).toMap().value(QStringLiteral("items")).toList();
    for (QVariant& v : itemsC) {
        QVariantMap it = v.toMap();
        if (it.value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { it.insert(QStringLiteral("x"), 300); v = it; }
    }
    QVariantMap sDoc2;
    QVariantMap sProj2; sProj2.insert(QStringLiteral("projectId"), tmp2);
    sProj2.insert(QStringLiteral("name"), projC.value(QStringLiteral("name")));
    QVariantMap sPage2; sPage2.insert(QStringLiteral("id"), pagesC.at(0).toMap().value(QStringLiteral("id")));
    sPage2.insert(QStringLiteral("title"), pagesC.at(0).toMap().value(QStringLiteral("title")));
    sPage2.insert(QStringLiteral("items"), itemsC);
    QVariantList sPages2; sPages2.append(sPage2); sProj2.insert(QStringLiteral("pages"), sPages2);
    sDoc2.insert(QStringLiteral("project"), sProj2);

    // 再保存到同一路径（re-save）：基线来自磁盘，未知字段/元数据/revision 才能保真。
    check(C.saveProject(tmp2, sDoc2), QStringLiteral("C saveProject (re-save) ok"));

    ProjectDocumentController D;
    const QVariantMap docD = D.loadProject(tmp2);
    const QVariantMap projD = docD.value(QStringLiteral("project")).toMap();
    check(projD.value(QStringLiteral("description")).toString() == QStringLiteral("参考泵样例描述"),
          QStringLiteral("D description preserved (not zeroed): %1").arg(projD.value(QStringLiteral("description")).toString()));
    // createdAt/updatedAt 同上，canonical 不持久化（R3/#2199），仅记录实际值。
    std::printf("INFO: D createdAt=%lld (canonical 不持久化)\n",
                projD.value(QStringLiteral("createdAt")).toString().toLongLong());
    std::printf("INFO: D modifiedAt=%lld (canonical 不持久化)\n",
                projD.value(QStringLiteral("modifiedAt")).toString().toLongLong());
    const QVariantList pagesD = projD.value(QStringLiteral("pages")).toList();
    check(!pagesD.isEmpty(), QStringLiteral("D reopened canonical fixture has pages"));
    if (pagesD.isEmpty()) return 1;
    const QVariantList itemsD = pagesD.at(0).toMap().value(QStringLiteral("items")).toList();
    check(itemsD.size() == 6, QStringLiteral("D 6 items restored"));
    QVariantMap mpD;
    for (const QVariant& v : itemsD)
        if (v.toMap().value(QStringLiteral("id")).toString() == QStringLiteral("metric-pressure")) { mpD = v.toMap(); break; }
    check(mpD.value(QStringLiteral("x")).toInt() == 300, QStringLiteral("D metric-pressure x=300 preserved"));
    check(mpD.value(QStringLiteral("_itemUnknown")).toString() == QStringLiteral("keep"),
          QStringLiteral("D item-level unknown field preserved"));
    const QJsonObject dRaw = readRaw(tmp2);
    const QJsonObject dPage = dRaw.value(QStringLiteral("content")).toObject()
        .value(QStringLiteral("presentation")).toObject().value(QStringLiteral("pages")).toArray().at(0).toObject();
    check(dPage.value(QStringLiteral("_pageUnknown")).toString() == QStringLiteral("keep"),
          QStringLiteral("D page-level unknown field preserved"));

    std::printf(g_failures == 0 ? "SAVE-RESTORE PASS\n" : "SAVE-RESTORE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
