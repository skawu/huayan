// #1177 validation 真实分级校验：Designer 工程校验规则回归。
//
// 直接驱动 ProjectDocumentController::validateDesignerDocument（纯 C++，只读工程投影，
// 不读 repository 缓存、不写状态），覆盖：
//   * BINDING_SOURCE_NOT_FOUND —— 绑定的 sourceRef 在工程点位定义中不存在（静默失效/
//     能力伪装），必须阻断（error），不得放行发布；
//   * 既有分级规则不退化：DUPLICATE_ITEM_ID / ITEM_OUT_OF_BOUNDS / ENTRY_PAGE_MISSING /
//     TAG_WITHOUT_UNIT 仍按预期分级；
//   * 合法文档 ok == true 且无 BINDING_SOURCE_NOT_FOUND。
//
// 与 real_page_behavior PROBE(validation) 互补：后者在真实 QML 壳路径下验证，本用例在
// 纯 C++ 投影层隔离验证规则本身，便于快速回归且不与 GUI 耦合。

#include "projectdocumentcontroller.h"

#include <QVariantList>
#include <QVariantMap>
#include <QString>
#include <iostream>
#include <string>

namespace {

int g_failures = 0;

void check(bool cond, const std::string& what)
{
    if (cond) {
        std::cout << "  [PASS] " << what << "\n";
    } else {
        std::cout << "  [FAIL] " << what << "\n";
        ++g_failures;
    }
}

// 构造最小工程投影：project.{ pages[].items[].bindingModels[].sourceRef, tags[].name,
// entryPageId }，与 saveProject / validateDesignerDocument 同一形状。
QVariantMap makeDocument(bool dangling, bool duplicateItem, bool outOfBounds,
                        bool entryMissing, bool tagNoUnit)
{
    QVariantMap tag;
    tag[QStringLiteral("name")] = QStringLiteral("tank.pressure");
    if (!tagNoUnit)
        tag[QStringLiteral("unit")] = QStringLiteral("kPa");
    QVariantList tags;
    tags.append(tag);

    QVariantMap bm;
    bm[QStringLiteral("id")] = QStringLiteral("w-binding-pressure");
    bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bm[QStringLiteral("sourceRef")] =
        dangling ? QStringLiteral("ghost.tag") : QStringLiteral("tank.pressure");
    bm[QStringLiteral("enabled")] = true;
    QVariantList bindingModels;
    bindingModels.append(bm);

    QVariantMap item;
    item[QStringLiteral("id")] = QStringLiteral("widget-a");
    item[QStringLiteral("label")] = QStringLiteral("进气压力表");
    item[QStringLiteral("type")] = QStringLiteral("widget");
    item[QStringLiteral("x")] = 10;
    item[QStringLiteral("y")] = 10;
    item[QStringLiteral("width")] = 100;
    item[QStringLiteral("height")] = 50;
    item[QStringLiteral("bindingModels")] = bindingModels;

    QVariantMap item2;
    item2[QStringLiteral("id")] =
        duplicateItem ? QStringLiteral("widget-a") : QStringLiteral("widget-b");
    item2[QStringLiteral("label")] = QStringLiteral("轴承温度表");
    item2[QStringLiteral("type")] = QStringLiteral("widget");
    item2[QStringLiteral("x")] = outOfBounds ? -5 : 200;
    item2[QStringLiteral("y")] = 10;
    item2[QStringLiteral("width")] = 100;
    item2[QStringLiteral("height")] = 50;
    item2[QStringLiteral("bindingModels")] = QVariantList();

    QVariantList items;
    items.append(item);
    items.append(item2);

    QVariantMap page;
    page[QStringLiteral("id")] = QStringLiteral("page-1");
    page[QStringLiteral("title")] = QStringLiteral("泵站总览");
    page[QStringLiteral("width")] = 1920;
    page[QStringLiteral("height")] = 1080;
    page[QStringLiteral("items")] = items;

    QVariantList pages;
    pages.append(page);

    QVariantMap proj;
    proj[QStringLiteral("projectId")] = QStringLiteral("validation-probe");
    proj[QStringLiteral("entryPageId")] =
        entryMissing ? QStringLiteral("missing") : QStringLiteral("page-1");
    proj[QStringLiteral("pages")] = pages;
    proj[QStringLiteral("tags")] = tags;

    QVariantMap doc;
    doc[QStringLiteral("project")] = proj;
    return doc;
}

bool hasCode(const QVariantList& issues, const QString& code)
{
    for (const QVariant& v : issues) {
        if (v.toMap().value(QStringLiteral("code")).toString() == code)
            return true;
    }
    return false;
}

// 按 code 取问题文案；用于断言「用户语言」——文案不得暴露内部 ID。
QString messageOf(const QVariantList& issues, const QString& code)
{
    for (const QVariant& v : issues) {
        const QVariantMap m = v.toMap();
        if (m.value(QStringLiteral("code")).toString() == code)
            return m.value(QStringLiteral("message")).toString();
    }
    return QString();
}

}  // namespace

int main()
{
    std::cout << "== #1177 validation Designer validation graded rules ==\n";
    ProjectDocumentController controller;

    // 1) 合法文档：ok == true，且无 BINDING_SOURCE_NOT_FOUND。
    {
        const QVariantMap doc = makeDocument(false, false, false, false, false);
        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        check(res.value(QStringLiteral("ok")).toBool(), "valid doc: ok == true");
        check(!hasCode(errs, QStringLiteral("BINDING_SOURCE_NOT_FOUND")),
              "valid doc: no BINDING_SOURCE_NOT_FOUND");
    }

    // 2) 悬空绑定（sourceRef 不在点位定义中）：必须阻断，不得放行发布。
    {
        const QVariantMap doc = makeDocument(true, false, false, false, false);
        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        check(!res.value(QStringLiteral("ok")).toBool(), "dangling binding: ok == false");
        check(hasCode(errs, QStringLiteral("BINDING_SOURCE_NOT_FOUND")),
              "dangling binding: BINDING_SOURCE_NOT_FOUND raised");
    }

    // 2b) 反例：简单 bindings 形状（非 bindingModels）引用不存在的点位，
    // 必须同样阻断。原实现只读 bindingModels，会让此类工程静默放行。
    {
        QVariantMap doc = makeDocument(false, false, false, false, false);
        QVariantMap project = doc[QStringLiteral("project")].toMap();
        QVariantList pages = project[QStringLiteral("pages")].toList();
        QVariantMap page = pages.at(0).toMap();
        QVariantList items = page[QStringLiteral("items")].toList();
        QVariantMap item = items.at(0).toMap();
        item[QStringLiteral("bindingModels")] = QVariantList();
        QVariantMap simple;
        simple[QStringLiteral("tag")] = QStringLiteral("ghost.tag");
        QVariantList simpleBindings;
        simpleBindings.append(simple);
        item[QStringLiteral("bindings")] = simpleBindings;
        items[0] = item;
        page[QStringLiteral("items")] = items;
        pages[0] = page;
        project[QStringLiteral("pages")] = pages;
        doc[QStringLiteral("project")] = project;

        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        check(!res.value(QStringLiteral("ok")).toBool(),
              "simple bindings dangling: ok == false");
        check(hasCode(errs, QStringLiteral("BINDING_SOURCE_NOT_FOUND")),
              "simple bindings dangling: BINDING_SOURCE_NOT_FOUND raised");
    }

    // 2c) 反例：点位存在但没有任何数据源供值，必须给出可见警告（非阻断），
    // 防止"已绑定但永远取不到值"被当作通过。
    {
        const QVariantMap doc = makeDocument(false, false, false, false, false);
        QVariantMap project = doc[QStringLiteral("project")].toMap();
        QVariantMap ds;
        ds[QStringLiteral("id")] = QStringLiteral("ds-1");
        ds[QStringLiteral("tagMappings")] = QVariantList();  // 没有任何 tag 供值
        QVariantList dataSources;
        dataSources.append(ds);
        project[QStringLiteral("dataSources")] = dataSources;
        QVariantMap withDs;
        withDs[QStringLiteral("project")] = project;
        const QVariantMap res = controller.validateDesignerDocument(withDs);
        const QVariantList warns = res.value(QStringLiteral("warnings")).toList();
        check(hasCode(warns, QStringLiteral("BINDING_TAG_NO_SOURCE")),
              "tag without source supply: BINDING_TAG_NO_SOURCE warning");
    }

    // 3) 既有分级规则不退化（与 real_page_behavior PROBE(P19) 负例一致）。
    {
        const QVariantMap doc = makeDocument(false, true, true, true, true);
        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        const QVariantList warns = res.value(QStringLiteral("warnings")).toList();
        check(hasCode(errs, QStringLiteral("DUPLICATE_ITEM_ID")), "graded: DUPLICATE_ITEM_ID");
        check(hasCode(errs, QStringLiteral("ITEM_OUT_OF_BOUNDS")), "graded: ITEM_OUT_OF_BOUNDS");
        check(hasCode(errs, QStringLiteral("ENTRY_PAGE_MISSING")), "graded: ENTRY_PAGE_MISSING");
        check(hasCode(warns, QStringLiteral("TAG_WITHOUT_UNIT")), "graded: TAG_WITHOUT_UNIT warning");

        // 反例：校验文案必须使用用户可理解的名称，不得把 w1 / page-1 / missing
        // 这类内部标识直接拼进用户看到的文字。定位仍由 issue 的 canonical 字段承担。
        const QString dupMsg = messageOf(errs, QStringLiteral("DUPLICATE_ITEM_ID"));
        const QString boundsMsg = messageOf(errs, QStringLiteral("ITEM_OUT_OF_BOUNDS"));
        const QString entryMsg = messageOf(errs, QStringLiteral("ENTRY_PAGE_MISSING"));
        const QString userMessages[] = {dupMsg, boundsMsg, entryMsg};
        for (const QString& msg : userMessages) {
            check(!msg.isEmpty() && !msg.contains(QStringLiteral("widget-a"))
                      && !msg.contains(QStringLiteral("page-1"))
                      && !msg.contains(QStringLiteral("missing")),
                  "user language: no raw internal id in message (" + msg.toStdString() + ")");
        }
        check(dupMsg.contains(QStringLiteral("轴承温度表")),
              "user language: duplicate item shows widget display name");
        check(boundsMsg.contains(QStringLiteral("轴承温度表")),
              "user language: out-of-bounds shows widget display name");

        // 定位事实不被文案改动破坏：canonical objectId/pageId 原值仍在 issue 字段里。
        bool keepsCanonicalLocation = false;
        for (const QVariant& v : errs) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("code")).toString() == QStringLiteral("DUPLICATE_ITEM_ID")
                && m.value(QStringLiteral("objectId")).toString() == QStringLiteral("widget-a")
                && m.value(QStringLiteral("pageId")).toString() == QStringLiteral("page-1"))
                keepsCanonicalLocation = true;
        }
        check(keepsCanonicalLocation, "user language: canonical ids still used for jump-to-issue");
    }

    // 4) 悬空点位文案同时给出图元显示名与缺失的点位名称（用户语言）。
    {
        const QVariantMap doc = makeDocument(true, false, false, false, false);
        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        const QString msg = messageOf(errs, QStringLiteral("BINDING_SOURCE_NOT_FOUND"));
        check(msg.contains(QStringLiteral("进气压力表")) && msg.contains(QStringLiteral("ghost.tag")),
              "user language: dangling binding shows widget name and missing point name");
        check(!msg.contains(QStringLiteral("widget-a")),
              "user language: dangling binding hides raw widget id");
    }

    std::cout << (g_failures == 0 ? "RESULT: PASSED\n" : "RESULT: FAILED\n");
    return g_failures == 0 ? 0 : 1;
}
