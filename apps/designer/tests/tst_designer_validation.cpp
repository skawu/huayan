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
#include <QStringList>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QFile>
#include <QTemporaryDir>
#include <QObject>
#include <QSet>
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

// #2917 实证反例：同一图元既有普通点位绑定、又有成员引用，且其中一条成员引用
// 的目标属性不属于真实资产 schema。两项都必须在全局校验中暴露，不能静默留在工程里。
QVariantMap makeMemberDiagnosticDocument()
{
    QVariantMap tag;
    tag[QStringLiteral("name")] = QStringLiteral("tank.pressure");
    tag[QStringLiteral("unit")] = QStringLiteral("kPa");
    QVariantList tags;
    tags.append(tag);

    QVariantMap bm;
    bm[QStringLiteral("id")] = QStringLiteral("bm.value");
    bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bm[QStringLiteral("sourceRef")] = QStringLiteral("tank.pressure");
    bm[QStringLiteral("enabled")] = true;
    QVariantList bindingModels;
    bindingModels.append(bm);

    // 两条成员引用：value 与普通绑定冲突；pressure 不在 IndustrialMetricCard 可绑定 schema 内。
    const QString ids[2] = {
        QStringLiteral("11111111-1111-4111-8111-111111111111"),
        QStringLiteral("22222222-2222-4222-8222-222222222222")
    };
    const QString conns[2] = {
        QStringLiteral("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa"),
        QStringLiteral("bbbbbbbb-bbbb-4bbb-8bbb-bbbbbbbbbbbb")
    };
    const QString objId = QStringLiteral("cccccccc-cccc-4ccc-8ccc-cccccccccccc");
    const QString memberId = QStringLiteral("dddddddd-dddd-4ddd-8ddd-dddddddddddd");
    const QString props[2] = { QStringLiteral("value"), QStringLiteral("pressure") };
    QVariantList refs;
    QJsonArray connections;
    for (int i = 0; i < 2; ++i) {
        QVariantMap ref;
        ref[QStringLiteral("id")] = ids[i];
        ref[QStringLiteral("connectionId")] = conns[i];
        ref[QStringLiteral("objectInstanceId")] = objId;
        ref[QStringLiteral("memberId")] = memberId;
        ref[QStringLiteral("status")] = QStringLiteral("draft");
        ref[QStringLiteral("targetProperty")] = props[i];
        refs.append(ref);
        QJsonObject conn;
        conn[QStringLiteral("id")] = conns[i];
        QJsonObject target;
        target[QStringLiteral("objectInstanceId")] = objId;
        target[QStringLiteral("memberId")] = memberId;
        conn[QStringLiteral("target")] = target;
        connections.append(conn);
    }

    QVariantMap item;
    item[QStringLiteral("id")] = QStringLiteral("metric-pressure");
    item[QStringLiteral("label")] = QStringLiteral("出口压力表");
    item[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
    item[QStringLiteral("x")] = 10;
    item[QStringLiteral("y")] = 10;
    item[QStringLiteral("width")] = 200;
    item[QStringLiteral("height")] = 120;
    item[QStringLiteral("bindingModels")] = bindingModels;
    item[QStringLiteral("memberPresentationRefs")] = refs;

    QVariantMap page;
    page[QStringLiteral("id")] = QStringLiteral("page-1");
    page[QStringLiteral("title")] = QStringLiteral("泵站总览");
    page[QStringLiteral("width")] = 1920;
    page[QStringLiteral("height")] = 1080;
    QVariantList diagnosticItems;
    diagnosticItems.append(item);
    page[QStringLiteral("items")] = diagnosticItems;
    QVariantList diagnosticPages;
    diagnosticPages.append(page);

    QVariantMap proj;
    proj[QStringLiteral("projectId")] = QStringLiteral("member-diagnostic-probe");
    proj[QStringLiteral("entryPageId")] = QStringLiteral("page-1");
    proj[QStringLiteral("pages")] = diagnosticPages;
    proj[QStringLiteral("tags")] = tags;

    QVariantMap doc;
    doc[QStringLiteral("project")] = proj;
    QJsonObject data;
    data[QStringLiteral("objectMemberConnections")] = connections;
    QVariantMap content;
    content[QStringLiteral("data")] =
        QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
    // definitions/objects 为空对象是合法的（无工业对象 draft 也要能校验图元层）。
    content[QStringLiteral("definitions")] = QStringLiteral("{}");
    content[QStringLiteral("objects")] = QStringLiteral("{}");
    doc[QStringLiteral("canonicalContent")] = content;
    return doc;
}

// 读取真实双泵 canonical 工程，构造与 save/QML buildValidationDocument 同形状的投影；
// 正常样例正例及 Bug9 历史冲突负例均使用这份真实投影。
QVariantMap makeDualPumpDocument(bool* loaded)
{
    const QString path = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
    QFile f(path);
    if (loaded) *loaded = false;
    if (!f.open(QIODevice::ReadOnly)) return {};
    const QJsonDocument parsed = QJsonDocument::fromJson(f.readAll());
    f.close();
    if (!parsed.isObject()) return {};
    const QJsonObject root = parsed.object();
    const QJsonObject content = root.value(QStringLiteral("content")).toObject();

    QVariantMap canonical;
    QVariantList slotNames;
    slotNames.append(QStringLiteral("definitions"));
    slotNames.append(QStringLiteral("objects"));
    slotNames.append(QStringLiteral("applications"));
    slotNames.append(QStringLiteral("data"));
    slotNames.append(QStringLiteral("monitoring"));
    for (const QVariant& slotValue : slotNames) {
        const QString slotName = slotValue.toString();
        canonical.insert(slotName, QString::fromUtf8(
            QJsonDocument(content.value(slotName).toObject()).toJson(QJsonDocument::Compact)));
    }

    const QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
    QVariantMap proj;
    proj[QStringLiteral("projectId")] = root.value(QStringLiteral("metadata")).toObject()
        .value(QStringLiteral("id")).toString();
    proj[QStringLiteral("entryPageId")] = presentation.value(QStringLiteral("entryPageId")).toString();
    proj[QStringLiteral("pages")] =
        QJsonDocument(presentation.value(QStringLiteral("pages")).toArray()).toVariant();
    proj[QStringLiteral("tags")] =
        QJsonDocument(content.value(QStringLiteral("data")).toObject()
                          .value(QStringLiteral("tags")).toArray()).toVariant();
    proj[QStringLiteral("dataSources")] =
        QJsonDocument(content.value(QStringLiteral("data")).toObject()
                          .value(QStringLiteral("dataSources")).toArray()).toVariant();

    QVariantMap doc;
    doc[QStringLiteral("canonicalContent")] = canonical;
    doc[QStringLiteral("project")] = proj;
    if (loaded) *loaded = true;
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

    // 5) #2917 实证反例：跨表示同目标冲突 + 成员引用目标属性不属于资产 schema。
    {
        const QVariantMap res = controller.validateDesignerDocument(makeMemberDiagnosticDocument());
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        check(hasCode(errs, QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT")),
              "member diagnostics: cross-representation same-target conflict is blocked");
        check(hasCode(errs, QStringLiteral("PRESENTATION_MEMBER_PROPERTY_NOT_BINDABLE")),
              "member diagnostics: target property outside asset bindable schema is blocked");
        const QString conflictMsg = messageOf(errs, QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT"));
        check(conflictMsg.contains(QStringLiteral("出口压力表")) && !conflictMsg.contains(QStringLiteral("metric-pressure")),
              "member diagnostics: conflict message uses widget display name, hides raw id");
    }

    // 5b) 旧 map 形式 bindings 的冲突检测：legacy map 的身份是 key（targetProperty），
    //     不能只 append value 而丢失 key，否则同目标成员引用冲突无法被发现（7648608714/7664616129）。
    {
        QVariantMap doc = makeMemberDiagnosticDocument();
        QVariantMap proj = doc[QStringLiteral("project")].toMap();
        QVariantList pages = proj[QStringLiteral("pages")].toList();
        QVariantMap page = pages.first().toMap();
        QVariantList items = page[QStringLiteral("items")].toList();
        QVariantMap item = items.first().toMap();
        // 无正式 bindingModels；旧 map 形式只以 key 表达 targetProperty。
        item[QStringLiteral("bindingModels")] = QVariantList();
        QVariantMap legacyBinding;
        legacyBinding[QStringLiteral("tag")] = QStringLiteral("tank.pressure");
        QVariantMap legacy;
        legacy[QStringLiteral("value")] = legacyBinding; // 与成员引用目标 value 同目标
        item[QStringLiteral("bindings")] = legacy;
        items[0] = item;
        page[QStringLiteral("items")] = items;
        pages[0] = page;
        proj[QStringLiteral("pages")] = pages;
        doc[QStringLiteral("project")] = proj;

        const QVariantMap res = controller.validateDesignerDocument(doc);
        const QVariantList errs = res.value(QStringLiteral("errors")).toList();
        check(hasCode(errs, QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT")),
              "legacy-map binding: key is targetProperty, same-target member conflict is detected");

        // 相邻正例：改 key 为不与成员引用冲突的属性，不应再报该冲突码。
        QVariantMap legacyNoConflict;
        legacyNoConflict[QStringLiteral("unrelated")] = legacyBinding;
        item[QStringLiteral("bindings")] = legacyNoConflict;
        items[0] = item;
        page[QStringLiteral("items")] = items;
        pages[0] = page;
        proj[QStringLiteral("pages")] = pages;
        doc[QStringLiteral("project")] = proj;
        const QVariantMap res2 = controller.validateDesignerDocument(doc);
        check(!hasCode(res2.value(QStringLiteral("errors")).toList(),
                       QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT")),
              "legacy-map binding: non-conflicting key does not report cross-source conflict");
    }

    // 5c-5f) 7671064313 legacy map 可达兼容链闭环：字符串 value、删除引用保护、
    //        合法 legacy 不误报 UNBOUND、不支持类型 fail-closed。
    {
        // 构造一个仅含 legacy map bindings 的最小文档：item 无 bindingModels。
        auto legacyDoc = [](const QVariant &mapValue) {
            QVariantMap tag;
            tag[QStringLiteral("name")] = QStringLiteral("tank.pressure");
            QVariantList tags;
            tags.append(tag);
            QVariantMap item;
            item[QStringLiteral("id")] = QStringLiteral("widget-a");
            item[QStringLiteral("label")] = QStringLiteral("进气压力表");
            item[QStringLiteral("type")] = QStringLiteral("widget");
            item[QStringLiteral("x")] = 10; item[QStringLiteral("y")] = 10;
            item[QStringLiteral("width")] = 100; item[QStringLiteral("height")] = 50;
            QVariantMap legacy;
            legacy[QStringLiteral("value")] = mapValue;
            item[QStringLiteral("bindings")] = legacy;
            QVariantMap page;
            page[QStringLiteral("id")] = QStringLiteral("page-1");
            page[QStringLiteral("title")] = QStringLiteral("泵站总览");
            page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
            page[QStringLiteral("items")] = QVariantList() << item;
            QVariantMap proj;
            proj[QStringLiteral("projectId")] = QStringLiteral("legacy-map-probe");
            proj[QStringLiteral("entryPageId")] = QStringLiteral("page-1");
            proj[QStringLiteral("pages")] = QVariantList() << page;
            proj[QStringLiteral("tags")] = tags;
            QVariantMap doc;
            doc[QStringLiteral("project")] = proj;
            return doc;
        };

        // 5c) 字符串 value 且工程无该 tag → BINDING_SOURCE_NOT_FOUND（不再被空 toMap 吞掉）。
        {
            const QVariantMap res = controller.validateDesignerDocument(
                legacyDoc(QVariant(QStringLiteral("ghost.tag"))));
            check(hasCode(res.value(QStringLiteral("errors")).toList(),
                          QStringLiteral("BINDING_SOURCE_NOT_FOUND")),
                  "legacy-map string value: dangling tag is detected");
        }
        // 5d) 合法 legacy map 绑定不得误报 UNBOUND_ITEMS。
        {
            const QVariantMap res = controller.validateDesignerDocument(
                legacyDoc(QVariant(QStringLiteral("tank.pressure"))));
            const QVariantList warns = res.value(QStringLiteral("warnings")).toList();
            check(!hasCode(warns, QStringLiteral("UNBOUND_ITEMS")),
                  "legacy-map string value: valid binding is not reported unbound");
        }
        // 5e) 不支持的 value 类型 → fail-closed 报 BINDING_UNSUPPORTED_SHAPE，不清空原工程。
        {
            const QVariantMap doc = legacyDoc(QVariant::fromValue(12345));
            const QVariantMap res = controller.validateDesignerDocument(doc);
            check(hasCode(res.value(QStringLiteral("errors")).toList(),
                          QStringLiteral("BINDING_UNSUPPORTED_SHAPE")),
                  "legacy-map unsupported value: fail-closed with explicit error");
            const QVariantMap projAfter = doc[QStringLiteral("project")].toMap();
            const QVariantMap itemAfter = projAfter[QStringLiteral("pages")].toList()
                .first().toMap()[QStringLiteral("items")].toList().first().toMap();
            check(itemAfter.value(QStringLiteral("bindings")).isValid(),
                  "legacy-map unsupported value: original binding field preserved");
        }
        // 5f) 字符串 value 的 tag 由数据源供值时，删除保护必须拒绝。
        {
            QVariantMap doc = legacyDoc(QVariant(QStringLiteral("tank.pressure")));
            QVariantMap proj = doc[QStringLiteral("project")].toMap();
            QVariantMap mapping;
            mapping[QStringLiteral("tagName")] = QStringLiteral("tank.pressure");
            QVariantMap ds;
            ds[QStringLiteral("id")] = QStringLiteral("ds-legacy");
            ds[QStringLiteral("tagMappings")] = QVariantList() << mapping;
            proj[QStringLiteral("dataSources")] = QVariantList() << ds;
            doc[QStringLiteral("project")] = proj;
            ProjectDocumentController delCtl;
            check(delCtl.beginEditing(doc), "legacy-map delete protection: beginEditing");
            const int revBefore = delCtl.editingRevision();
            check(!delCtl.removeEditingDataSource(QStringLiteral("ds-legacy"), revBefore),
                  "legacy-map delete protection: source supplying string-value tag cannot be removed");
            check(delCtl.editingRevision() == revBefore,
                  "legacy-map delete protection: revision preserved on rejection");
            ds.insert(QStringLiteral("type"), QStringLiteral("mqtt"));
            ds.insert(QStringLiteral("enabled"), true);
            ds.insert(QStringLiteral("config"), QVariantMap{{QStringLiteral("host"), QStringLiteral("tank.example.invalid")},
                                                            {QStringLiteral("port"), 1883}});
            proj[QStringLiteral("dataSources")] = QVariantList() << ds;
            doc[QStringLiteral("project")] = proj;
            check(delCtl.beginEditing(doc), "SR23 ordinary mapped tag: real Controller beginEditing");
            const int mappedRev = delCtl.editingRevision();
            const auto mappedOriginal = delCtl.editingDocument();
            auto mappedChange = [](const QString &field, const QVariant &value) {
                return QVariantMap{{QStringLiteral("sourceId"), QStringLiteral("ds-legacy")},
                                   {QStringLiteral("field"), field}, {QStringLiteral("value"), value}};
            };
            const QVariantMap remove{{QStringLiteral("sourceId"), QStringLiteral("ds-legacy")},
                                      {QStringLiteral("operation"), QStringLiteral("remove")}};
            const auto mappedPreview = delCtl.previewEditingDataSourceChanges({remove}, mappedRev);
            const auto mappedImpacts = mappedPreview.value(QStringLiteral("impacts")).toList();
            const QVariantMap located = mappedImpacts.isEmpty() ? QVariantMap{} : mappedImpacts.first().toMap();
            check(!mappedPreview.value(QStringLiteral("ok")).toBool()
                      && located.value(QStringLiteral("pageId")) == QStringLiteral("page-1")
                      && located.value(QStringLiteral("objectId")) == QStringLiteral("widget-a")
                      && located.value(QStringLiteral("targetProperty")) == QStringLiteral("value")
                      && !located.contains(QStringLiteral("pointId")),
                  "SR23 ordinary mapped legacy tag: remove blocked with actual page/object/property, no invented point ID");
            const auto mappedReject = [&](const QVariantMap &edit) {
                const auto result = delCtl.commitEditingDataSourceChanges({edit}, mappedRev);
                return !result.value(QStringLiteral("ok")).toBool()
                    && result.value(QStringLiteral("code")) == QStringLiteral("SOURCE_REFERENCED")
                    && delCtl.editingRevision() == mappedRev && delCtl.editingDocument() == mappedOriginal;
            };
            check(mappedReject(remove)
                      && mappedReject(mappedChange(QStringLiteral("enabled"), false))
                      && mappedReject(mappedChange(QStringLiteral("config.host"), QString()))
                      && mappedReject(mappedChange(QStringLiteral("type"), QStringLiteral("modbusTcp"))),
                  "SR23 ordinary mapped tag: delete/disable/lost host/unproved protocol switch all rejected");
            // No protocol policy is inferred for an unreferenced new source.
            const auto added = delCtl.addEditingDataSource(mappedRev);
            const QString newId = added.value(QStringLiteral("id")).toString();
            const QVariantList safeEdits{
                QVariantMap{{QStringLiteral("sourceId"), newId}, {QStringLiteral("field"), QStringLiteral("type")},
                            {QStringLiteral("value"), QStringLiteral("modbusTcp")}},
                QVariantMap{{QStringLiteral("sourceId"), newId}, {QStringLiteral("field"), QStringLiteral("enabled")},
                            {QStringLiteral("value"), true}}};
            const auto safe = delCtl.previewEditingDataSourceChanges(safeEdits, delCtl.editingRevision());
            const auto safeDiffs = safe.value(QStringLiteral("changes")).toList();
            check(safe.value(QStringLiteral("ok")).toBool() && safeDiffs.size() == 2
                      && safeDiffs.at(0).toMap().value(QStringLiteral("before")) == QStringLiteral("mqtt")
                      && safeDiffs.at(0).toMap().value(QStringLiteral("after")) == QStringLiteral("modbusTcp")
                      && safeDiffs.at(1).toMap().value(QStringLiteral("before")).metaType().id() == QMetaType::Bool
                      && !safeDiffs.at(1).toMap().value(QStringLiteral("before")).toBool()
                      && safeDiffs.at(1).toMap().value(QStringLiteral("after")).toBool(),
                  "SR23 ordinary unreferenced source: safe type/enabled before-after diff retained");
            // A supplied tag with multiple point identities cannot be located
            // reliably; a known legacy missing point identity is not fabricated.
            QVariantMap ambiguous = doc;
            QVariantMap ap = ambiguous.value(QStringLiteral("project")).toMap();
            QVariantMap t1{{QStringLiteral("name"), QStringLiteral("tank.pressure")},
                           {QStringLiteral("id"), QStringLiteral("point-a")}};
            QVariantMap t2{{QStringLiteral("name"), QStringLiteral("tank.pressure")},
                           {QStringLiteral("id"), QStringLiteral("point-b")}};
            ap.insert(QStringLiteral("tags"), QVariantList{t1, t2});
            ambiguous.insert(QStringLiteral("project"), ap);
            check(delCtl.beginEditing(ambiguous)
                      && delCtl.previewEditingDataSourceChanges({remove}, delCtl.editingRevision())
                              .value(QStringLiteral("code")) == QStringLiteral("REFERENCE_STRUCTURE_INVALID"),
                  "SR23 ordinary mapped tag: ambiguous point identity fails closed");
        }
    }

    // 6) Bug9：正式双泵 canonical 必须无阻断；在该真实投影的独立副本中重现历史两项错误，
    //    保留双来源、非法属性及用户可见名称的原负例，不永久损坏正常交付样板。
    {
        bool loaded = false;
        const QVariantMap doc = makeDualPumpDocument(&loaded);
        check(loaded, "dual-pump fixture: real canonical project readable");
        if (loaded) {
            const QVariantMap positive = controller.validateDesignerDocument(doc);
            check(positive.value(QStringLiteral("ok")).toBool()
                      && positive.value(QStringLiteral("errors")).toList().isEmpty(),
                  "shipping dual-pump canonical: corrected revision has no blocking validation error");
            QStringList unresolvedWidgets;
            for (const QVariant& w : positive.value(QStringLiteral("warnings")).toList()) {
                const QVariantMap issue = w.toMap();
                if (issue.value(QStringLiteral("code")).toString() == QStringLiteral("PRESENTATION_MEMBER_DRAFT_UNRESOLVED"))
                    unresolvedWidgets.append(issue.value(QStringLiteral("objectId")).toString());
            }
            unresolvedWidgets.sort();
            check(unresolvedWidgets == QStringList{QStringLiteral("metric-pressure"), QStringLiteral("pump-01"), QStringLiteral("pump-02")},
                  "shipping dual-pump canonical: all three unresolved draft members remain explicitly non-live");
            QVariantMap bad = doc;
            QVariantMap project = bad.value(QStringLiteral("project")).toMap();
            QVariantList pages = project.value(QStringLiteral("pages")).toList();
            bool injectedPump = false, injectedMetric = false;
            for (QVariant& pv : pages) {
                QVariantMap page = pv.toMap();
                QVariantList items = page.value(QStringLiteral("items")).toList();
                for (QVariant& iv : items) {
                    QVariantMap item = iv.toMap();
                    const QString id = item.value(QStringLiteral("id")).toString();
                    if (id == QStringLiteral("pump-01")) {
                        QVariantList models = item.value(QStringLiteral("bindingModels")).toList();
                        QVariantMap legacy{{QStringLiteral("id"), QStringLiteral("bm.pump.pressure")},
                            {QStringLiteral("sourceType"), QStringLiteral("tag")},
                            {QStringLiteral("sourceRef"), QStringLiteral("pressure")},
                            {QStringLiteral("sourcePath"), QStringLiteral("value")},
                            {QStringLiteral("targetProperty"), QStringLiteral("dischargePressure")},
                            {QStringLiteral("enabled"), true}};
                        models.append(legacy); item.insert(QStringLiteral("bindingModels"), models);
                        injectedPump = true;
                    } else if (id == QStringLiteral("metric-pressure")) {
                        QVariantList refs = item.value(QStringLiteral("memberPresentationRefs")).toList();
                        if (refs.size() == 1) {
                            QVariantMap ref = refs.first().toMap();
                            ref.insert(QStringLiteral("targetProperty"), QStringLiteral("pressure"));
                            refs[0] = ref; item.insert(QStringLiteral("memberPresentationRefs"), refs);
                            injectedMetric = true;
                        }
                    }
                    iv = item;
                }
                page.insert(QStringLiteral("items"), items); pv = page;
            }
            project.insert(QStringLiteral("pages"), pages); bad.insert(QStringLiteral("project"), project);
            check(injectedPump && injectedMetric,
                  "historic Bug9 defects reintroduced on actual canonical projected item identities");
            const QVariantMap res = controller.validateDesignerDocument(bad);
            const QVariantList errs = res.value(QStringLiteral("errors")).toList();
            bool conflictOnPump = false;
            bool badPropOnMetric = false;
            bool pumpShownNamed = false;
            bool metricShownNamed = false;
            for (const QVariant& v : errs) {
                const QVariantMap m = v.toMap();
                const QString code = m.value(QStringLiteral("code")).toString();
                const QString oid = m.value(QStringLiteral("objectId")).toString();
                const QString msg = m.value(QStringLiteral("message")).toString();
                if (code == QStringLiteral("PRESENTATION_BINDING_SOURCE_CONFLICT")
                    && oid == QStringLiteral("pump-01")
                    && m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("dischargePressure")) {
                    conflictOnPump = true;
                    pumpShownNamed = msg.contains(QStringLiteral("1# 排水泵"))
                        && !msg.contains(QStringLiteral("未命名图元"));
                }
                if (code == QStringLiteral("PRESENTATION_MEMBER_PROPERTY_NOT_BINDABLE")
                    && oid == QStringLiteral("metric-pressure")
                    && m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")) {
                    badPropOnMetric = true;
                    metricShownNamed = msg.contains(QStringLiteral("出口压力"))
                        && !msg.contains(QStringLiteral("未命名图元"));
                }
            }
            check(conflictOnPump,
                  "real dual-pump: pump-01 dischargePressure cross-source conflict diagnosed");
            check(badPropOnMetric,
                  "real dual-pump: metric-pressure non-bindable member target diagnosed");
            check(pumpShownNamed && metricShownNamed,
                  "real dual-pump: diagnostics show properties.title display name, not '未命名图元'");
        }
    }

    // C03/C04: 绑定来源冲突的单一事务。保留其一、失败零变更、修订只推进一次。
    {
        const QString tagName = QStringLiteral("tank.pressure");
        QVariantMap tag;
        tag[QStringLiteral("name")] = tagName;
        tag[QStringLiteral("unit")] = QStringLiteral("kPa");
        QVariantList tags;
        tags.append(tag);

        QVariantMap bm;
        bm[QStringLiteral("id")] = QStringLiteral("bm-value");
        bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
        bm[QStringLiteral("sourceType")] = QStringLiteral("tag");
        bm[QStringLiteral("sourceRef")] = tagName;
        bm[QStringLiteral("enabled")] = true;
        QVariantList models;
        models.append(bm);

        // R2 保守收口后，正向冲突夹具使用空 compatible 投影（只有正式 bindingModels
        // 与设计期成员引用两个来源）；非空 simple 的裁决一律要求先保存收敛。
        QVariantList simple;

        const QString connId = QStringLiteral("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
        const QString objId = QStringLiteral("cccccccc-cccc-4ccc-8ccc-cccccccccccc");
        const QString memId = QStringLiteral("dddddddd-dddd-4ddd-8ddd-dddddddddddd");
        QVariantMap ref;
        ref[QStringLiteral("id")] = QStringLiteral("ref-value");
        ref[QStringLiteral("targetProperty")] = QStringLiteral("value");
        ref[QStringLiteral("connectionId")] = connId;
        ref[QStringLiteral("objectInstanceId")] = objId;
        ref[QStringLiteral("memberId")] = memId;
        ref[QStringLiteral("status")] = QStringLiteral("draft");
        QVariantList refs;
        refs.append(ref);

        QVariantMap item;
        item[QStringLiteral("id")] = QStringLiteral("metric-pressure");
        item[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        item[QStringLiteral("bindingModels")] = models;
        item[QStringLiteral("bindings")] = simple;
        item[QStringLiteral("memberPresentationRefs")] = refs;
        QVariantList items;
        items.append(item);
        QVariantMap page;
        page[QStringLiteral("id")] = QStringLiteral("page-1");
        page[QStringLiteral("items")] = items;
        QVariantList pages;
        pages.append(page);

        QVariantMap proj;
        proj[QStringLiteral("projectId")] = QStringLiteral("binding-conflict-tx");
        proj[QStringLiteral("entryPageId")] = QStringLiteral("page-1");
        proj[QStringLiteral("pages")] = pages;
        proj[QStringLiteral("tags")] = tags;
        QVariantMap doc;
        doc[QStringLiteral("project")] = proj;
        QJsonObject conn;
        conn[QStringLiteral("id")] = connId;
        conn[QStringLiteral("direction")] = QStringLiteral("Read");
        conn[QStringLiteral("resolution")] = QStringLiteral("Unresolved");
        conn[QStringLiteral("formation")] = QStringLiteral("Direct");
        QJsonObject target;
        target[QStringLiteral("objectInstanceId")] = objId;
        target[QStringLiteral("memberId")] = memId;
        conn[QStringLiteral("target")] = target;
        QJsonArray connections;
        connections.append(conn);
        QJsonObject data;
        data[QStringLiteral("objectMemberConnections")] = connections;
        QVariantMap content;
        content[QStringLiteral("data")] =
            QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
        content[QStringLiteral("definitions")] = QStringLiteral("{}");
        content[QStringLiteral("objects")] = QStringLiteral("{}");
        doc[QStringLiteral("canonicalContent")] = content;

        // keepTag: 移除该属性成员引用，普通绑定与共享连接/点位保持不变。
        ProjectDocumentController keepTagCtl;
        check(keepTagCtl.beginEditing(doc), "conflict tx: beginEditing for keepTag");
        const int revBefore = keepTagCtl.editingRevision();
        const QVariantMap keptTag = keepTagCtl.resolveEditingBindingSourceConflict(
            QStringLiteral("page-1"), QStringLiteral("metric-pressure"),
            QStringLiteral("value"), QStringLiteral("keepTag"),
            QStringLiteral("bm-value"), QStringLiteral("ref-value"), revBefore);
        check(keptTag.value(QStringLiteral("ok")).toBool()
              && keepTagCtl.editingRevision() == revBefore + 1,
              "conflict tx: keepTag commits once and bumps revision once");
        const QVariantMap afterKeepTag = keepTagCtl.editingItem(QStringLiteral("metric-pressure"));
        check(afterKeepTag.value(QStringLiteral("memberPresentationRefs")).toList().isEmpty(),
              "conflict tx: keepTag removes only the conflicting member reference");
        check(afterKeepTag.value(QStringLiteral("bindingModels")).toList().size() == 1
              && afterKeepTag.value(QStringLiteral("bindings")).toList().isEmpty(),
              "conflict tx: keepTag preserves ordinary formal binding and empty compatible projection");

        // keepMember: 移除该属性普通绑定（两种表示），成员引用与共享连接保持不变。
        ProjectDocumentController keepMemberCtl;
        check(keepMemberCtl.beginEditing(doc), "conflict tx: beginEditing for keepMember");
        const int revBefore2 = keepMemberCtl.editingRevision();
        const QVariantMap keptMember = keepMemberCtl.resolveEditingBindingSourceConflict(
            QStringLiteral("page-1"), QStringLiteral("metric-pressure"),
            QStringLiteral("value"), QStringLiteral("keepMember"),
            QStringLiteral("bm-value"), QStringLiteral("ref-value"), revBefore2);
        check(keptMember.value(QStringLiteral("ok")).toBool()
              && keepMemberCtl.editingRevision() == revBefore2 + 1,
              "conflict tx: keepMember commits once and bumps revision once");
        const QVariantMap afterKeepMember = keepMemberCtl.editingItem(QStringLiteral("metric-pressure"));
        check(afterKeepMember.value(QStringLiteral("bindingModels")).toList().isEmpty()
              && afterKeepMember.value(QStringLiteral("bindings")).toList().isEmpty(),
              "conflict tx: keepMember removes ordinary binding in both representations");
        check(afterKeepMember.value(QStringLiteral("memberPresentationRefs")).toList().size() == 1,
              "conflict tx: keepMember preserves the member reference");

        // 反例：过期修订、未知模式、错误来源身份、无效 mode 均零变更拒绝。
        ProjectDocumentController rejectCtl;
        check(rejectCtl.beginEditing(doc), "conflict tx: beginEditing for rejects");
        const int revReject = rejectCtl.editingRevision();
        const QVariantMap beforeReject = rejectCtl.editingItem(QStringLiteral("metric-pressure"));
        check(rejectCtl.resolveEditingBindingSourceConflict(
                QStringLiteral("page-1"), QStringLiteral("metric-pressure"),
                QStringLiteral("value"), QStringLiteral("keepTag"),
                QStringLiteral("bm-value"), QStringLiteral("ref-value"), revReject - 1).isEmpty()
              && rejectCtl.lastError() == QStringLiteral("BINDING_CONFLICT_STALE_REVISION"),
              "conflict tx: stale revision rejected with zero change");
        check(rejectCtl.resolveEditingBindingSourceConflict(
                QStringLiteral("page-1"), QStringLiteral("metric-pressure"),
                QStringLiteral("value"), QStringLiteral("auto"),
                QStringLiteral("bm-value"), QStringLiteral("ref-value"), revReject).isEmpty(),
              "conflict tx: unknown mode rejected");
        check(rejectCtl.resolveEditingBindingSourceConflict(
                QStringLiteral("page-1"), QStringLiteral("metric-pressure"),
                QStringLiteral("value"), QStringLiteral("keepTag"),
                QStringLiteral("bm-wrong"), QStringLiteral("ref-value"), revReject).isEmpty(),
              "conflict tx: wrong binding identity rejected");
        check(rejectCtl.resolveEditingBindingSourceConflict(
                QStringLiteral("page-1"), QStringLiteral("missing-widget"),
                QStringLiteral("value"), QStringLiteral("keepTag"),
                QStringLiteral("bm-value"), QStringLiteral("ref-value"), revReject).isEmpty(),
              "conflict tx: missing target rejected");
        check(rejectCtl.editingRevision() == revReject
              && rejectCtl.editingItem(QStringLiteral("metric-pressure")) == beforeReject,
              "conflict tx: all rejects leave document and revision untouched");
    }

    // R2 边界：跨页重复 widget、非兼容 simple 表示、simple 完整语义不一致、
    // 缺 inherit 的资产继承图元（keepMember）均必须拒绝，且零变更。
    {
        const QString tagName = QStringLiteral("tank.pressure");
        const QString bmId = QStringLiteral("bm-value");
        const QString refId = QStringLiteral("ref-value");
        const QString connId = QStringLiteral("aaaaaaaa-aaaa-4aaa-8aaa-aaaaaaaaaaaa");
        const QString objId = QStringLiteral("cccccccc-cccc-4ccc-8ccc-cccccccccccc");
        const QString memId = QStringLiteral("dddddddd-dddd-4ddd-8ddd-dddddddddddd");

        auto makeWidget = [&]() -> QVariantMap {
            QVariantMap bm;
            bm[QStringLiteral("id")] = bmId;
            bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
            bm[QStringLiteral("sourceType")] = QStringLiteral("tag");
            bm[QStringLiteral("sourceRef")] = tagName;
            bm[QStringLiteral("sourcePath")] = QStringLiteral("value");
            bm[QStringLiteral("enabled")] = true;
            bm[QStringLiteral("fallbackValue")] = 1.0;
            QVariantList models; models.append(bm);
            QVariantMap ref;
            ref[QStringLiteral("id")] = refId;
            ref[QStringLiteral("targetProperty")] = QStringLiteral("value");
            ref[QStringLiteral("connectionId")] = connId;
            ref[QStringLiteral("objectInstanceId")] = objId;
            ref[QStringLiteral("memberId")] = memId;
            ref[QStringLiteral("status")] = QStringLiteral("draft");
            QVariantList refs; refs.append(ref);
            QVariantMap item;
            item[QStringLiteral("id")] = QStringLiteral("metric-pressure");
            item[QStringLiteral("bindingModels")] = models;
            item[QStringLiteral("bindings")] = QVariantList();
            item[QStringLiteral("memberPresentationRefs")] = refs;
            return item;
        };
        auto makeDoc = [&](const QVariantMap &item, bool duplicateWidget,
                           const QVariant &simpleOverride = QVariant()) -> QVariantMap {
            QVariantMap tag; tag[QStringLiteral("name")] = tagName;
            QVariantList tags; tags.append(tag);
            QVariantMap page; page[QStringLiteral("id")] = QStringLiteral("page-1");
            QVariantList items; items.append(item);
            page[QStringLiteral("items")] = items;
            QVariantList pages; pages.append(page);
            if (duplicateWidget) {
                // 真正的跨页重复：同一稳定 widgetId 出现在另一页，而不是同页追加。
                QVariantMap otherPage; otherPage[QStringLiteral("id")] = QStringLiteral("page-2");
                QVariantMap second = item;
                QVariantList otherItems; otherItems.append(second);
                otherPage[QStringLiteral("items")] = otherItems;
                pages.append(otherPage);
            }
            QVariantMap proj; proj[QStringLiteral("projectId")] = QStringLiteral("r2-boundary");
            proj[QStringLiteral("entryPageId")] = QStringLiteral("page-1");
            proj[QStringLiteral("pages")] = pages; proj[QStringLiteral("tags")] = tags;
            QVariantMap doc; doc[QStringLiteral("project")] = proj;
            QJsonObject conn; conn[QStringLiteral("id")] = connId;
            conn[QStringLiteral("direction")] = QStringLiteral("Read");
            conn[QStringLiteral("resolution")] = QStringLiteral("Unresolved");
            conn[QStringLiteral("formation")] = QStringLiteral("Direct");
            QJsonObject target; target[QStringLiteral("objectInstanceId")] = objId;
            target[QStringLiteral("memberId")] = memId; conn[QStringLiteral("target")] = target;
            QJsonArray connections; connections.append(conn);
            QJsonObject data; data[QStringLiteral("objectMemberConnections")] = connections;
            QVariantMap content;
            content[QStringLiteral("data")] =
                QString::fromUtf8(QJsonDocument(data).toJson(QJsonDocument::Compact));
            content[QStringLiteral("definitions")] = QStringLiteral("{}");
            content[QStringLiteral("objects")] = QStringLiteral("{}");
            doc[QStringLiteral("canonicalContent")] = content;
            if (simpleOverride.isValid()) {
                QVariantMap it = item;
                it[QStringLiteral("bindings")] = simpleOverride;
                QVariantList its; its.append(it);
                QVariantMap pg = doc[QStringLiteral("project")].toMap()[QStringLiteral("pages")].toList().first().toMap();
                pg[QStringLiteral("items")] = its;
                QVariantList pgs; pgs.append(pg);
                QVariantMap pr = doc[QStringLiteral("project")].toMap();
                pr[QStringLiteral("pages")] = pgs;
                doc[QStringLiteral("project")] = pr;
            }
            return doc;
        };
        auto rejects = [&](const QVariantMap &d, const QString &mode, const QString &expectErr) {
            ProjectDocumentController c;
            if (!c.beginEditing(d)) return false;
            const int rev = c.editingRevision();
            const QVariantMap before = c.editingItem(QStringLiteral("metric-pressure"));
            const QVariantMap r = c.resolveEditingBindingSourceConflict(
                QStringLiteral("page-1"), QStringLiteral("metric-pressure"),
                QStringLiteral("value"), mode, bmId, refId, rev);
            return r.isEmpty() && c.lastError() == expectErr && c.editingRevision() == rev
                && c.editingItem(QStringLiteral("metric-pressure")) == before;
        };
        check(rejects(makeDoc(makeWidget(), true), QStringLiteral("keepTag"),
                      QStringLiteral("BINDING_CONFLICT_TARGET_NOT_UNIQUE")),
              "R2: duplicate widget id across pages rejected with zero change");
        check(rejects(makeDoc(makeWidget(), false, QVariant(QStringLiteral("not-a-list"))),
                      QStringLiteral("keepTag"), QStringLiteral("BINDING_CONFLICT_REPRESENTATION_INVALID")),
              "R2: non-list/map simple representation rejected");
        QVariantMap nonEmptySimple;
        nonEmptySimple[QStringLiteral("targetProperty")] = QStringLiteral("value");
        nonEmptySimple[QStringLiteral("sourceRef")] = tagName;
        nonEmptySimple[QStringLiteral("sourcePath")] = QStringLiteral("value");
        QVariantList nonEmptyList; nonEmptyList.append(nonEmptySimple);
        check(rejects(makeDoc(makeWidget(), false, nonEmptyList),
                      QStringLiteral("keepTag"), QStringLiteral("BINDING_CONFLICT_SIMPLE_PROJECTION_REQUIRES_SAVE")),
              "R2: non-empty simple projection requires save before conflict resolution");
        QVariantMap assetWidget = makeWidget();
        assetWidget[QStringLiteral("assetSource")] = QStringLiteral("builtin");
        // 缺 inherit 字段：Canvas 默认继承态，keepMember 必须保守拒绝。
        check(rejects(makeDoc(assetWidget, false), QStringLiteral("keepMember"),
                      QStringLiteral("BINDING_CONFLICT_INHERITED_DEFAULT_REQUIRES_ANALYSIS")),
              "R2: asset widget with missing inherit rejected for keepMember");
    }

    // SR23 #89: real Controller transaction and persistence, never a second
    // editor or live connection. Start from a private copy of the official
    // dual-pump canonical project and use its existing point/member identities.
    {
        QTemporaryDir dir;
        const QString fixture = QStringLiteral(HUAYAN_SOURCE_ROOT)
            + QStringLiteral("/examples/projects/dual-pump-monitoring-canonical.hy");
        const QString path = dir.filePath(QStringLiteral("batch-source-test.hy"));
        check(dir.isValid() && QFile::copy(fixture, path), "SR23: isolated canonical fixture copied");
        ProjectDocumentController batch;
        const auto opened = batch.loadProject(path);
        check(!opened.isEmpty() && batch.beginEditing(opened), "SR23: actual canonical beginEditing");
        const auto a = batch.addEditingDataSource(batch.editingRevision());
        const auto b = batch.addEditingDataSource(batch.editingRevision());
        const QString idA = a.value(QStringLiteral("id")).toString();
        const QString idB = b.value(QStringLiteral("id")).toString();
        check(!idA.isEmpty() && !idB.isEmpty() && idA != idB, "SR23: two stable source IDs");
        const auto update = [&](const QString &id, const QString &field, const QVariant &v) {
            return batch.updateEditingDataSource(id, field, v, batch.editingRevision());
        };
        check(update(idA, QStringLiteral("config.host"), QStringLiteral("pump-a.example.invalid"))
                  && update(idB, QStringLiteral("config.host"), QStringLiteral("pump-b.example.invalid"))
                  && update(idA, QStringLiteral("enabled"), true)
                  && update(idB, QStringLiteral("enabled"), true),
              "SR23: legacy single-field entry shares authority and creates only defined configuration");
        const auto connections = batch.editingMeasurementConnections();
        check(connections.size() == 2, "SR23: formal sample contains two existing member connections");
        if (connections.size() == 2) {
            const QString cA = connections.at(0).toMap().value(QStringLiteral("id")).toString();
            const QString cB = connections.at(1).toMap().value(QStringLiteral("id")).toString();
            check(!batch.configureEditingConnectionSource(cA, idA, QStringLiteral("batch.pump.a"),
                         batch.editingRevision()).isEmpty()
                      && !batch.configureEditingConnectionSource(cB, idB, QStringLiteral("batch.pump.b"),
                         batch.editingRevision()).isEmpty(),
                  "SR23: same Controller binds two independent source/point/member identities");
        }
        check(batch.saveEditingProject(path), "SR23: save prepared private baseline using existing save authority");
        const auto readBytes = [&]() {
            QFile f(path);
            return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray{};
        };
        const QByteArray originalBytes = readBytes();
        const QVariantMap originalDoc = batch.editingDocument();
        const auto originalConnections = batch.editingMeasurementConnections();
        const auto originalPresentations = batch.editingMemberPresentationRefs();
        const int rev = batch.editingRevision();
        int revSignals = 0, docSignals = 0;
        QObject::connect(&batch, &ProjectDocumentController::editingRevisionChanged, &batch,
                         [&]() { ++revSignals; });
        QObject::connect(&batch, &ProjectDocumentController::editingDocumentChanged, &batch,
                         [&]() { ++docSignals; });
        const auto change = [](const QString &id, const QString &field, const QVariant &value) {
            return QVariantMap{{QStringLiteral("sourceId"), id}, {QStringLiteral("field"), field},
                               {QStringLiteral("value"), value}};
        };
        const QVariantList legal{change(idA, QStringLiteral("config.port"), 1884),
                                 change(idB, QStringLiteral("label"), QStringLiteral("Pump B new label"))};
        const auto preview = batch.previewEditingDataSourceChanges(legal, rev);
        check(preview.value(QStringLiteral("ok")).toBool()
                  && preview.value(QStringLiteral("changed")).toBool()
                  && preview.value(QStringLiteral("changes")).toList().size() == 2
                  && batch.editingDocument() == originalDoc && batch.editingRevision() == rev
                  && revSignals == 0 && docSignals == 0 && readBytes() == originalBytes,
              "SR23: two-source preview is zero-write, zero-revision and zero-signal");
        QSet<QString> impactedIds;
        bool locatedProperty = false;
        for (const QVariant &v : preview.value(QStringLiteral("impacts")).toList()) {
            const auto impact = v.toMap();
            impactedIds.insert(impact.value(QStringLiteral("sourceId")).toString());
            locatedProperty = locatedProperty
                || (!impact.value(QStringLiteral("pointId")).toString().isEmpty()
                    && !impact.value(QStringLiteral("connectionId")).toString().isEmpty()
                    && !impact.value(QStringLiteral("pageId")).toString().isEmpty()
                    && !impact.value(QStringLiteral("objectId")).toString().isEmpty()
                    && !impact.value(QStringLiteral("targetProperty")).toString().isEmpty());
        }
        check(impactedIds.contains(idA) && impactedIds.contains(idB) && locatedProperty,
              "SR23: preview locates actual source/point/connection/page/object/property");
        const QByteArray previewJson = QJsonDocument::fromVariant(preview).toJson(QJsonDocument::Compact);
        check(!previewJson.contains("Pump B new label") && !previewJson.contains("pump-a.example.invalid"),
              "SR23: preview exposes redacted difference metadata, not arbitrary address/label values");
        const QVariantList diffs = preview.value(QStringLiteral("changes")).toList();
        check(diffs.size() == 2 && diffs.at(0).toMap().value(QStringLiteral("before")).toInt() == 1883
                  && diffs.at(0).toMap().value(QStringLiteral("after")).toInt() == 1884
                  && !diffs.at(1).toMap().contains(QStringLiteral("before"))
                  && !diffs.at(1).toMap().contains(QStringLiteral("after")),
              "SR23: safe scalar before/after diff, text still redacted");
        const auto unchanged = [&]() {
            return batch.editingDocument() == originalDoc && batch.editingRevision() == rev
                && revSignals == 0 && docSignals == 0 && readBytes() == originalBytes;
        };
        const auto reject = [&](const QVariantList &edits, int expected, const QString &code) {
            const auto result = batch.commitEditingDataSourceChanges(edits, expected);
            return !result.value(QStringLiteral("ok")).toBool()
                && result.value(QStringLiteral("code")).toString() == code && unchanged();
        };
        check(reject({legal.at(0), change(idB, QStringLiteral("config.port"), 12.5)}, rev,
                     QStringLiteral("INVALID_SOURCE_FIELD")),
              "SR23: invalid second operation rolls back whole batch and leaves file bytes/signals unchanged");
        check(reject(legal, rev - 1, QStringLiteral("STALE_REVISION")),
              "SR23: stale revision rejected without mutation");
        check(reject({legal.at(0), legal.at(0)}, rev, QStringLiteral("BATCH_CONFLICT")),
              "SR23: duplicate source/field rejected");
        const QVariantMap removeA{{QStringLiteral("sourceId"), idA},
                                  {QStringLiteral("operation"), QStringLiteral("remove")}};
        check(reject({legal.at(0), removeA}, rev, QStringLiteral("BATCH_CONFLICT")),
              "SR23: update/remove conflict rejected");
        const auto disabled = batch.previewEditingDataSourceChanges(
            {legal.at(0), change(idB, QStringLiteral("enabled"), false)}, rev);
        check(!disabled.value(QStringLiteral("ok")).toBool()
                  && disabled.value(QStringLiteral("code")) == QStringLiteral("SOURCE_REFERENCED")
                  && !disabled.value(QStringLiteral("impacts")).toList().isEmpty() && unchanged(),
              "SR23: referenced source disable preview rejected with impact locations");
        check(reject({removeA}, rev, QStringLiteral("SOURCE_REFERENCED")),
              "SR23: referenced source removal rejected");
        check(reject({legal.at(0), change(idB, QStringLiteral("enabled"), false)}, rev,
                     QStringLiteral("SOURCE_REFERENCED")),
              "SR23: referenced source disable commit rolls back entire batch");
        const auto credential = change(idB, QStringLiteral("config.host"),
            QStringLiteral("user:TEST_SECRET_SENTINEL@host.example.invalid"));
        const auto credResult = batch.previewEditingDataSourceChanges({credential}, rev);
        check(!credResult.value(QStringLiteral("ok")).toBool()
                  && !QJsonDocument::fromVariant(credResult).toJson().contains("TEST_SECRET_SENTINEL")
                  && reject({credential}, rev, QStringLiteral("INVALID_SOURCE_FIELD")),
              "SR23: credential-like address rejected; no persisted value or diagnostic echo");

        // A malformed or ambiguous impact closure is not equivalent to no refs.
        ProjectDocumentController invalid;
        QVariantMap malformed = originalDoc;
        QVariantMap content = malformed.value(QStringLiteral("canonicalContent")).toMap();
        content.insert(QStringLiteral("data"), QStringLiteral("{malformed"));
        malformed.insert(QStringLiteral("canonicalContent"), content);
        check(invalid.beginEditing(malformed)
                  && !invalid.previewEditingDataSourceChanges(legal, invalid.editingRevision())
                          .value(QStringLiteral("ok")).toBool(),
              "SR23: malformed reference data fails closed");
        QVariantMap ambiguous = originalDoc;
        QVariantMap ambiguousProject = ambiguous.value(QStringLiteral("project")).toMap();
        QVariantList sources = ambiguousProject.value(QStringLiteral("dataSources")).toList();
        if (!sources.isEmpty()) sources.append(sources.first());
        ambiguousProject.insert(QStringLiteral("dataSources"), sources);
        ambiguous.insert(QStringLiteral("project"), ambiguousProject);
        check(invalid.beginEditing(ambiguous)
                  && invalid.previewEditingDataSourceChanges(legal, invalid.editingRevision())
                          .value(QStringLiteral("code")) == QStringLiteral("SOURCE_ID_AMBIGUOUS"),
              "SR23: duplicate stored source identity rejected");
        QVariantMap orphan = originalDoc;
        QVariantMap orphanContent = orphan.value(QStringLiteral("canonicalContent")).toMap();
        auto orphanData = QJsonDocument::fromJson(orphanContent.value(QStringLiteral("data"))
                        .toString().toUtf8()).object();
        auto orphanConnections = orphanData.value(QStringLiteral("objectMemberConnections")).toArray();
        if (!orphanConnections.isEmpty()) orphanConnections.removeAt(0);
        orphanData.insert(QStringLiteral("objectMemberConnections"), orphanConnections);
        orphanContent.insert(QStringLiteral("data"), QString::fromUtf8(
            QJsonDocument(orphanData).toJson(QJsonDocument::Compact)));
        orphan.insert(QStringLiteral("canonicalContent"), orphanContent);
        check(invalid.beginEditing(orphan)
                  && invalid.previewEditingDataSourceChanges(legal, invalid.editingRevision())
                      .value(QStringLiteral("code")) == QStringLiteral("REFERENCE_STRUCTURE_INVALID"),
              "SR23: presentation orphan outside current source cannot be silently ignored");
        QVariantMap badOld = originalDoc;
        QVariantMap badOldProject = badOld.value(QStringLiteral("project")).toMap();
        QVariantList badOldSources = badOldProject.value(QStringLiteral("dataSources")).toList();
        for (int i = 0; i < badOldSources.size(); ++i) {
            QVariantMap source = badOldSources.at(i).toMap();
            if (source.value(QStringLiteral("id")) != idA) continue;
            QVariantMap cfg = source.value(QStringLiteral("config")).toMap();
            cfg.insert(QStringLiteral("port"), QStringLiteral("TEST_SECRET_SENTINEL"));
            source.insert(QStringLiteral("config"), cfg);
            badOldSources[i] = source;
        }
        badOldProject.insert(QStringLiteral("dataSources"), badOldSources);
        badOld.insert(QStringLiteral("project"), badOldProject);
        check(invalid.beginEditing(badOld), "SR23: malformed old scalar fixture ready");
        const auto repaired = invalid.previewEditingDataSourceChanges({legal.at(0)}, invalid.editingRevision());
        const auto repairedDiff = repaired.value(QStringLiteral("changes")).toList();
        check(repaired.value(QStringLiteral("ok")).toBool() && repairedDiff.size() == 1
                  && !repairedDiff.first().toMap().contains(QStringLiteral("before"))
                  && repairedDiff.first().toMap().value(QStringLiteral("after")).toInt() == 1884
                  && !QJsonDocument::fromVariant(repaired).toJson().contains("TEST_SECRET_SENTINEL"),
              "SR23: malformed old scalar never echoed in otherwise valid corrective preview");

        const auto committed = batch.commitEditingDataSourceChanges(legal, rev);
        check(committed.value(QStringLiteral("ok")).toBool()
                  && committed.value(QStringLiteral("revision")).toInt() == rev + 1
                  && batch.editingRevision() == rev + 1 && revSignals == 1 && docSignals == 1
                  && readBytes() == originalBytes
                  && batch.editingMeasurementConnections() == originalConnections
                  && batch.editingMemberPresentationRefs() == originalPresentations,
              "SR23: legal two-source commit exchanges once, preserves original identities, no implicit save");
        check(batch.saveEditingProject(path), "SR23: explicit original save route succeeds");
        ProjectDocumentController reopened;
        const auto reopenedDoc = reopened.loadProject(path);
        check(!reopenedDoc.isEmpty() && reopened.beginEditing(reopenedDoc), "SR23: independent canonical reopen");
        const QVariantList reopenedSources = reopenedDoc.value(QStringLiteral("project")).toMap()
            .value(QStringLiteral("dataSources")).toList();
        QVariantMap foundA, foundB;
        for (const QVariant &v : reopenedSources) {
            const auto source = v.toMap();
            if (source.value(QStringLiteral("id")) == idA) foundA = source;
            if (source.value(QStringLiteral("id")) == idB) foundB = source;
        }
        check(reopenedSources.size() == 2 && !foundA.isEmpty() && !foundB.isEmpty()
                  && foundA.value(QStringLiteral("config")).toMap().value(QStringLiteral("port")).toInt() == 1884
                  && foundB.value(QStringLiteral("label")) == QStringLiteral("Pump B new label")
                  && reopened.editingMeasurementConnections() == originalConnections
                  && reopened.editingMemberPresentationRefs() == originalPresentations
                  && !readBytes().contains("TEST_SECRET_SENTINEL"),
              "SR23: reopened source IDs/configs and point/member/presentation identities all persist");
    }

    std::cout << (g_failures == 0 ? "RESULT: PASSED\n" : "RESULT: FAILED\n");
    return g_failures == 0 ? 0 : 1;
}
