// #1177 P19 真实分级校验：Designer 工程校验规则回归。
//
// 直接驱动 ProjectDocumentController::validateDesignerDocument（纯 C++，只读工程投影，
// 不读 repository 缓存、不写状态），覆盖：
//   * BINDING_SOURCE_NOT_FOUND —— 绑定的 sourceRef 在工程点位定义中不存在（静默失效/
//     能力伪装），必须阻断（error），不得放行发布；
//   * 既有分级规则不退化：DUPLICATE_ITEM_ID / ITEM_OUT_OF_BOUNDS / ENTRY_PAGE_MISSING /
//     TAG_WITHOUT_UNIT 仍按预期分级；
//   * 合法文档 ok == true 且无 BINDING_SOURCE_NOT_FOUND。
//
// 与 real_page_behavior PROBE(P19) 互补：后者在真实 QML 壳路径下验证，本用例在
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
    item[QStringLiteral("type")] = QStringLiteral("widget");
    item[QStringLiteral("x")] = 10;
    item[QStringLiteral("y")] = 10;
    item[QStringLiteral("width")] = 100;
    item[QStringLiteral("height")] = 50;
    item[QStringLiteral("bindingModels")] = bindingModels;

    QVariantMap item2;
    item2[QStringLiteral("id")] =
        duplicateItem ? QStringLiteral("widget-a") : QStringLiteral("widget-b");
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

}  // namespace

int main()
{
    std::cout << "== #1177 P19 Designer validation graded rules ==\n";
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

    // 3) Runtime resolves the raw sourceRef; P19 must not silently trim a bad identity.
    {
        QVariantMap doc = makeDocument(false, false, false, false, false);
        QVariantMap project = doc.value(QStringLiteral("project")).toMap();
        QVariantList pages = project.value(QStringLiteral("pages")).toList();
        QVariantMap page = pages.at(0).toMap();
        QVariantList items = page.value(QStringLiteral("items")).toList();
        QVariantMap item = items.at(0).toMap();
        QVariantList bindings = item.value(QStringLiteral("bindingModels")).toList();
        QVariantMap binding = bindings.at(0).toMap();
        binding.insert(QStringLiteral("sourceRef"), QStringLiteral(" tank.pressure "));
        bindings[0] = binding;
        item.insert(QStringLiteral("bindingModels"), bindings);
        items[0] = item;
        page.insert(QStringLiteral("items"), items);
        pages[0] = page;
        project.insert(QStringLiteral("pages"), pages);
        doc.insert(QStringLiteral("project"), project);

        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errors = res.value(QStringLiteral("errors")).toList();
        check(!res.value(QStringLiteral("ok")).toBool(),
              "padded sourceRef: raw identity must be rejected");
        check(hasCode(errors, QStringLiteral("BINDING_SOURCE_NOT_FOUND")),
              "padded sourceRef: BINDING_SOURCE_NOT_FOUND raised");
    }

    // 4) 未访问的第二个工程画面仍必须扫描；不能只看当前画面或选中对象。
    {
        QVariantMap doc = makeDocument(false, false, false, false, false);
        QVariantMap project = doc.value(QStringLiteral("project")).toMap();
        QVariantList pages = project.value(QStringLiteral("pages")).toList();
        QVariantMap hiddenPage = pages.at(0).toMap();
        hiddenPage[QStringLiteral("id")] = QStringLiteral("page-unvisited");
        QVariantList items = hiddenPage.value(QStringLiteral("items")).toList();
        QVariantMap item = items.at(0).toMap();
        item[QStringLiteral("id")] = QStringLiteral("hidden-widget");
        QVariantList models = item.value(QStringLiteral("bindingModels")).toList();
        QVariantMap binding = models.at(0).toMap();
        binding[QStringLiteral("sourceRef")] = QStringLiteral("missing.on.hidden.page");
        models[0] = binding;
        item[QStringLiteral("bindingModels")] = models;
        items.clear();
        items.append(item);
        hiddenPage[QStringLiteral("items")] = items;
        pages.append(hiddenPage);
        project[QStringLiteral("pages")] = pages;
        doc[QStringLiteral("project")] = project;

        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errors = res.value(QStringLiteral("errors")).toList();
        bool locatedOnUnvisitedPage = false;
        for (const QVariant& value : errors) {
            const QVariantMap e = value.toMap();
            if (e.value(QStringLiteral("code")).toString() == QStringLiteral("BINDING_SOURCE_NOT_FOUND")
                && e.value(QStringLiteral("pageId")).toString() == QStringLiteral("page-unvisited")
                && e.value(QStringLiteral("objectId")).toString() == QStringLiteral("hidden-widget")) {
                locatedOnUnvisitedPage = true;
            }
        }
        check(!res.value(QStringLiteral("ok")).toBool(),
              "unvisited page: dangling Binding blocks validation");
        check(locatedOnUnvisitedPage,
              "unvisited page: problem carries exact pageId and objectId");
    }

    // 5) 既有分级规则不退化（与 real_page_behavior PROBE(P19) 负例一致）。
    {
        const QVariantMap doc = makeDocument(false, true, true, true, true);
        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        const QVariantList warns = res.value(QStringLiteral("warnings")).toList();
        check(hasCode(errs, QStringLiteral("DUPLICATE_ITEM_ID")), "graded: DUPLICATE_ITEM_ID");
        check(hasCode(errs, QStringLiteral("ITEM_OUT_OF_BOUNDS")), "graded: ITEM_OUT_OF_BOUNDS");
        check(hasCode(errs, QStringLiteral("ENTRY_PAGE_MISSING")), "graded: ENTRY_PAGE_MISSING");
        check(hasCode(warns, QStringLiteral("TAG_WITHOUT_UNIT")), "graded: TAG_WITHOUT_UNIT warning");
    }

    std::cout << (g_failures == 0 ? "RESULT: PASSED\n" : "RESULT: FAILED\n");
    return g_failures == 0 ? 0 : 1;
}
