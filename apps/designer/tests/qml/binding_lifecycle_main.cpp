// #1177 P15 Binding 生命周期回归：以生产 ProjectDocumentController 与真实画布验证
// 新增/修改/解除的落盘与重开、跨页保存、类型保真、资产继承优先级与缓存归属守卫。
//
// 设计意图：断言集中在「磁盘 canonical 事实」而非内存态，避免内存投影变化造成假 PASS；
// 每个反例都使用当前工程自身的真实路径，避免被 fail-closed 身份检查兜底掩盖。
//
// 证据边界：offscreen headless、同一进程内重新打开；不等价真实桌面 GUI、跨进程退出重启、
// 非实现者试用或真实设备运行。断言通过只证明上述范围内的工程事实。
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QObject>
#include <QVariant>
#include <QVariantList>
#include <QVariantMap>
#include <QMetaObject>
#include <QMetaType>
#include <QTest>
#include <QStandardPaths>
#include <QFile>
#include <QDir>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJsonValue>
#include <QString>
#include <QTemporaryDir>
#include <cstdio>

#include "projectdocumentcontroller.h"

// P19 多页 Binding 校验：受控 mock ITagService 充当「工程数据源真实权威」(tagManager)，替代固定演示 tagCatalog。
// hasTag/getAllTags/getTagValue 由测试按场景调整，验证 runValidation 的跨页扫描与悬空判定。
class TestTagService : public QObject {
    Q_OBJECT
public:
    explicit TestTagService(QObject* parent = nullptr) : QObject(parent) {
        m_tags << "pump.current" << "tank.level" << "motor.status"
               << "valve.position" << "flow.rate" << "pump.vibration";
    }
    Q_INVOKABLE bool hasTag(const QString& ref) const { return m_tags.contains(ref); }
    Q_INVOKABLE QStringList getAllTags() const { return m_tags; }
    Q_INVOKABLE QVariant getTagValue(const QString& ref) const { Q_UNUSED(ref); return QVariant(); }
    void setTags(const QStringList& t) { m_tags = t; }
private:
    QStringList m_tags;
};
static TestTagService* g_tagService = nullptr;

namespace {
int g_failures = 0;
void check(bool ok, const QString& msg)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", msg.toUtf8().constData());
    if (!ok) ++g_failures;
}

QObject* findCanvas(QObject* root)
{
    if (!root) return nullptr;
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    QObject* it = loader->property("item").value<QObject*>();
    // 仿 engineering_helpers.h::canvasItem：等待 Loader 实例化画布页（pageHost.item 异步就绪）。
    for (int i = 0; i < 80 && it == nullptr; ++i) {
        QTest::qWait(50);
        QCoreApplication::processEvents();
        it = loader->property("item").value<QObject*>();
    }
    return it;
}
// 确保 P11 激活且画布真正载入（重开 / 停留 P15 后画布可能未激活、canvasWidgets 为空）。
// 仿 engineering_helpers.h::openAndLoad + canvasItem：activatePage("P11") → ensureCanvasLoaded →
// 循环等待 canvasWidgets 非空（最长 ~4s），消除「列表空」假阳性。
void ensureCanvasLoaded(QObject* root)
{
    if (!root) return;
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    for (int i = 0; i < 80; ++i) {
        QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
        QTest::qWait(50);
        QCoreApplication::processEvents();
        QObject* c = findCanvas(root);
        if (c && !c->property("canvasWidgets").value<QVariantList>().isEmpty()) return;
    }
}
QVariantMap findWidget(QObject* canvas, const QString& id)
{
    if (!canvas) return QVariantMap();
    const QVariantList ws = canvas->property("canvasWidgets").value<QVariantList>();
    for (const QVariant& w : ws)
        if (w.toMap().value(QStringLiteral("id")).toString() == id) return w.toMap();
    return QVariantMap();
}
QVariantList bindingsOf(QObject* canvas, const QString& id)
{
    return findWidget(canvas, id).value(QStringLiteral("bindingModels")).toList();
}
bool hasBinding(const QVariantList& bms, const QString& tp, const QString& srcRef)
{
    for (const QVariant& b : bms) {
        const QVariantMap m = b.toMap();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp &&
            (srcRef.isEmpty() || m.value(QStringLiteral("sourceRef")).toString() == srcRef))
            return true;
    }
    return false;
}
bool hasBindingId(const QVariantList& bms, const QString& tp, const QString& id)
{
    for (const QVariant& b : bms) {
        const QVariantMap m = b.toMap();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp &&
            (id.isEmpty() || m.value(QStringLiteral("id")).toString() == id))
            return true;
    }
    return false;
}
void bind(QObject* root, const QString& oid, const QString& srcRef, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    // #1177 P0-2：传入 4 个参数，第 4 个为 undefined（未修改 fallback），使 bindTagToSelectedObject
    // 保留既有数值 fallback，不写入空字符串覆盖。
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(srcRef)),
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant()));
}
void unbind(QObject* root, const QString& oid, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    QMetaObject::invokeMethod(root, "unbindTagFromSelectedObject",
        Q_ARG(QVariant, QVariant(tp)));
}

// P0-2：从 P15 实际编辑路径（bindTagToSelectedObject）验证「仅改 sourceRef 保留数值 fallback」
// 三种情况（未修改/明确清空/设新值），并落盘往返确认。
// 说明：直接调用真实 QML 函数、读写真实 root.objectBindings 属性（非构造 QVariant 参数），
// 避免 QVariant→JS 复杂嵌套对象传参的 marshaling 不确定性。
void testP02FallbackFidelity(QObject* root)
{
    auto makeOb = [&]() -> QVariantMap {
        QVariantMap entry;
        entry[QStringLiteral("targetProperty")] = QStringLiteral("value");
        entry[QStringLiteral("sourceRef")] = QStringLiteral("motor.status");
        entry[QStringLiteral("fallbackValue")] = 12;   // 数值回退（JSON number）
        QVariantList list; list << entry;
        QVariantMap ob = root->property("objectBindings").toMap();
        ob[QStringLiteral("metric-pressure")] = list;
        return ob;
    };
    auto readFb = [&](QString* outSrc) -> QVariant {
        QVariantMap ob = root->property("objectBindings").toMap();
        QVariantList bms = ob[QStringLiteral("metric-pressure")].toList();
        for (const QVariant& b : bms) {
            QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) {
                if (outSrc) *outSrc = m.value(QStringLiteral("sourceRef")).toString();
                return m.value(QStringLiteral("fallbackValue"));
            }
        }
        return QVariant();
    };

    // 情况 A：仅改 sourceRef（fallback 传 undefined）→ 保留数值 12
    root->setProperty("objectBindings", makeOb());
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("tank.level"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant()));   // undefined：未修改 fallback
    {
        QString src; QVariant fb = readFb(&src);
        const bool srcOk = (src == QStringLiteral("tank.level"));
        const bool fbOk = fb.isValid() && (fb.toDouble() == 12.0)
            && (fb.typeId() != QMetaType::QString);
        check(srcOk, "P0-2(A): sourceRef updated when only sourceRef edited");
        check(fbOk, "P0-2(A): numeric fallbackValue (12) preserved (not overwritten by empty string)");
    }

    // 情况 B：用户明确清空（fallback 传 ""）→ 写入空串
    root->setProperty("objectBindings", makeOb());
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("tank.level"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral(""))));   // 明确清空
    {
        QString src; QVariant fb = readFb(&src);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString().isEmpty(),
              "P0-2(B): explicit clear writes empty fallback");
    }

    // 情况 C：用户设置新值（fallback 传 "5"）→ 写入新值
    root->setProperty("objectBindings", makeOb());
    root->setProperty("selectedObjectId", QStringLiteral("metric-pressure"));
    QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
        Q_ARG(QVariant, QVariant(QStringLiteral("tank.level"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("5"))));   // 设新值
    {
        QString src; QVariant fb = readFb(&src);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString() == QStringLiteral("5"),
              "P0-2(C): explicit new value (5) written");
    }
}
bool saveActivePage(QObject* root)
{
    // 注意：QML 函数经元对象返回值为 QVariant，用 Q_RETURN_ARG(bool) 会因类型不匹配导致
    // invokeMethod 返回 false 且【方法体不执行】。改用 QVariant 接收再转 bool，确保真正调用。
    QVariant vret;
    const bool invoked = QMetaObject::invokeMethod(root, "saveActivePage", Q_RETURN_ARG(QVariant, vret));
    return invoked && vret.toBool();
}

// #3073 R2 质量门：从磁盘读回真实 canonical（不从内存态读），供 before/after 与字段保真断言。
QJsonObject readCanonicalFromDisk(const QString& path, bool* ok = nullptr)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) {
        if (ok) *ok = false;
        return QJsonObject();
    }
    const QJsonDocument d = QJsonDocument::fromJson(f.readAll());
    if (ok) *ok = !d.isNull() && d.isObject();
    return d.object();
}

// 正式 canonical 的页面在 content.presentation.pages（不是顶层 pages）。
struct CanonicalAudit {
    int pageCount = 0;
    int itemCount = 0;
    int internalHits = 0;
    QJsonObject meta;
    QJsonArray pages;
};
CanonicalAudit auditCanonicalPages(const QJsonObject& doc)
{
    CanonicalAudit a;
    a.meta = doc.value(QStringLiteral("metadata")).toObject();
    const QJsonObject content = doc.value(QStringLiteral("content")).toObject();
    const QJsonObject presentation = content.value(QStringLiteral("presentation")).toObject();
    a.pages = presentation.value(QStringLiteral("pages")).toArray();
    a.pageCount = a.pages.size();
    for (const QJsonValue& pv : a.pages) {
        const QJsonArray items = pv.toObject().value(QStringLiteral("items")).toArray();
        a.itemCount += items.size();
        for (const QJsonValue& iv : items) {
            const QJsonObject o = iv.toObject();
            if (o.contains(QStringLiteral("loadedBoundTps"))
                    || o.contains(QStringLiteral("loadedBindingModels"))
                    || o.contains(QStringLiteral("_loadedBoundTps")))
                ++a.internalHits;
        }
    }
    return a;
}

QJsonObject findCanonicalItem(const QJsonObject& doc, const QString& itemId)
{
    const QJsonArray pages = doc.value(QStringLiteral("content")).toObject()
        .value(QStringLiteral("presentation")).toObject()
        .value(QStringLiteral("pages")).toArray();
    for (const QJsonValue& pv : pages) {
        for (const QJsonValue& iv : pv.toObject().value(QStringLiteral("items")).toArray()) {
            const QJsonObject o = iv.toObject();
            if (o.value(QStringLiteral("id")).toString() == itemId) return o;
        }
    }
    return QJsonObject();
}

// 同名 objectId 跨页时，必须按工程页精确取项，否则 findCanonicalItem 只会返回第一处匹配。
QJsonObject findCanonicalItemOnPage(const QJsonObject& doc, const QString& pageId, const QString& itemId)
{
    const QJsonArray pages = doc.value(QStringLiteral("content")).toObject()
        .value(QStringLiteral("presentation")).toObject()
        .value(QStringLiteral("pages")).toArray();
    for (const QJsonValue& pv : pages) {
        const QJsonObject pg = pv.toObject();
        if (pg.value(QStringLiteral("id")).toString() != pageId) continue;
        for (const QJsonValue& iv : pg.value(QStringLiteral("items")).toArray()) {
            const QJsonObject o = iv.toObject();
            if (o.value(QStringLiteral("id")).toString() == itemId) return o;
        }
    }
    return QJsonObject();
}

QJsonObject canonicalBindingModel(const QJsonObject& item, const QString& tp)
{
    for (const QJsonValue& v : item.value(QStringLiteral("bindingModels")).toArray()) {
        const QJsonObject m = v.toObject();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp) return m;
    }
    return QJsonObject();
}

// 在 objectBindings 中预置一条用户绑定投影（用于 P15 编辑前的基线）。
void seedObjectBinding(QObject* root, const QString& oid, const QString& tp,
                       const QString& srcRef, const QVariant& fallback)
{
    QVariantMap entry;
    entry[QStringLiteral("targetProperty")] = tp;
    entry[QStringLiteral("sourceRef")] = srcRef;
    entry[QStringLiteral("sourcePath")] = QStringLiteral("value");
    if (fallback.isValid()) entry[QStringLiteral("fallbackValue")] = fallback;
    QVariantList list; list << entry;
    QVariantMap ob = root->property("objectBindings").toMap();
    ob[oid] = list;
    root->setProperty("objectBindings", ob);
}

QVariant fallbackOf(QObject* root, const QString& oid, const QString& tp)
{
    const QVariantMap ob = root->property("objectBindings").toMap();
    for (const QVariant& b : ob.value(oid).toList()) {
        const QVariantMap m = b.toMap();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp)
            return m.value(QStringLiteral("fallbackValue"));
    }
    return QVariant();
}

// P15 面板经 Loader 异步实例化；找到含真实控件的面板对象。
QObject* findP15Panel(QObject* root)
{
    QObject* loader = root->findChild<QObject*>(QStringLiteral("pageHost"));
    if (!loader) return nullptr;
    for (int i = 0; i < 80; ++i) {
        QObject* it = loader->property("item").value<QObject*>();
        if (it && it->findChild<QObject*>(QStringLiteral("bindingFallbackField"))) return it;
        QTest::qWait(50);
        QCoreApplication::processEvents();
    }
    return nullptr;
}
bool clickQmlButton(QObject* btn)
{
    if (!btn) return false;
    if (QMetaObject::invokeMethod(btn, "click", Qt::DirectConnection)) return true;
    return QMetaObject::invokeMethod(btn, "clicked", Qt::DirectConnection);
}

// #3073 R2 质量门：逐次断言保存返回值、磁盘文件、mtime、打开返回值与重开工程身份。
bool saveAndReopen(QObject* root, const QString& tmpPath)
{
    root->setProperty("projectSourcePath", tmpPath);
    root->setProperty("currentProjectFilePath", tmpPath);
    bool beforeOk = false;
    const QJsonObject beforeDoc = readCanonicalFromDisk(tmpPath, &beforeOk);
    const int beforeSeq = beforeDoc.value(QStringLiteral("revision")).toObject()
        .value(QStringLiteral("sequence")).toInt(-1);
    const QByteArray beforeBytes = [&]() {
        QFile f(tmpPath);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }();
    const QString pidBefore = root->property("currentProject").toMap()
        .value(QStringLiteral("projectId")).toString();
    const bool saveOk = saveActivePage(root);
    check(saveOk, "saveAndReopen: saveActivePage returned true");
    QTest::qWait(80);
    // 修订必须严格递增（种子文件已存在，`>=` 会允许「完全没写盘」的假 PASS）。
    QJsonParseError parseErr{};
    const QByteArray afterBytes = [&]() {
        QFile f(tmpPath);
        return f.open(QIODevice::ReadOnly) ? f.readAll() : QByteArray();
    }();
    const QJsonDocument afterParsed = QJsonDocument::fromJson(afterBytes, &parseErr);
    const bool afterOk = (parseErr.error == QJsonParseError::NoError) && afterParsed.isObject();
    const QJsonObject afterDoc = afterParsed.object();
    const int afterSeq = afterDoc.value(QStringLiteral("revision")).toObject()
        .value(QStringLiteral("sequence")).toInt(-1);
    const bool revisionOk = beforeOk && afterOk && beforeSeq >= 0 && afterSeq > beforeSeq;
    check(revisionOk,
          QStringLiteral("saveAndReopen: revision.sequence strictly advanced (%1 -> %2)")
              .arg(beforeSeq).arg(afterSeq));
    const bool bytesOk = !afterBytes.isEmpty() && afterBytes != beforeBytes;
    check(bytesOk, "saveAndReopen: disk canonical bytes actually rewritten");
    root->setProperty("selectedObjectId", QString());
    QVariant openRet;
    const bool openInvoked = QMetaObject::invokeMethod(root, "openProjectAt",
        Q_RETURN_ARG(QVariant, openRet), Q_ARG(QVariant, QVariant(tmpPath)));
    const bool openOk = openInvoked && openRet.toBool();
    check(openOk, "saveAndReopen: openProjectAt returned true");
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    const QString pidAfter = root->property("currentProject").toMap()
        .value(QStringLiteral("projectId")).toString();
    check(!pidAfter.isEmpty() && pidAfter == pidBefore,
          "saveAndReopen: reopened project identity preserved");
    bool diskOk = false;
    const QJsonObject disk = readCanonicalFromDisk(tmpPath, &diskOk);
    check(diskOk && disk.value(QStringLiteral("metadata")).toObject()
              .value(QStringLiteral("id")).toString() == pidAfter,
          "saveAndReopen: disk metadata.id == reopened currentProject.projectId");
    return saveOk && revisionOk && bytesOk && openOk && diskOk;
}
}

// P0-4：同一 targetProperty 下「类型默认 Binding」与「用户实例 Binding」的优先级。
// 通过真实 mergeBindingsForSave（JSON-IO 辅助，避免 C++↔QML 嵌套对象 marshaling 不确定性）验证：
//   基线含 [类型默认, 实例] 同 tp → 无用户编辑时实例胜出；有用户编辑时用户胜出。
void testP04InheritancePriority(QObject* root)
{
    // 基线：同 targetProperty("value") 下，先类型默认、后实例覆盖。
    const QString baseJson = QStringLiteral(
        "[{\"id\":\"def\",\"targetProperty\":\"value\",\"sourceRef\":\"default.tag\",\"fromAssetCatalog\":true},"
        "{\"id\":\"inst\",\"targetProperty\":\"value\",\"sourceRef\":\"instance.tag\",\"inherit\":true}]");

    // 情况 1：无用户编辑 → 实例（inst，last）应胜出。
    QVariant res1;
    QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
        Q_RETURN_ARG(QVariant, res1),
        Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(QStringLiteral("{}"))));
    const QJsonArray out1 = QJsonDocument::fromJson(res1.toString().toUtf8()).array();
    bool p4a = false;
    for (const QJsonValue& v : out1) {
        const QJsonObject m = v.toObject();
        if (m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value")
                && m[QStringLiteral("sourceRef")].toString() == QStringLiteral("instance.tag")
                && m[QStringLiteral("id")].toString() == QStringLiteral("inst"))
            p4a = true;
    }
    check(p4a, "P0-4(A): 同 tp 下实例绑定优先于类型默认（无用户编辑时实例胜出）");

    // 情况 2：用户实例编辑 → 用户编辑覆盖实例。
    const QString obJson = QStringLiteral(
        "{\"obj-p4\":[{\"targetProperty\":\"value\",\"sourceRef\":\"user.edit.tag\"}]}");
    QVariant res2;
    QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
        Q_RETURN_ARG(QVariant, res2),
        Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(obJson)));
    const QJsonArray out2 = QJsonDocument::fromJson(res2.toString().toUtf8()).array();
    bool p4b = false;
    for (const QJsonValue& v : out2) {
        const QJsonObject m = v.toObject();
        if (m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value")
                && m[QStringLiteral("sourceRef")].toString() == QStringLiteral("user.edit.tag"))
            p4b = true;
    }
    check(p4b, "P0-4(B): 同 tp 下用户实例编辑优先于类型默认/实例基线");
}

// ============================================================================
// #3073 R2 BLOCKER 1：经 P15 真实控件提交路径验证「未修改 / 主动清空 / 输入新值」
// 与回退值正式数据类型（number / bool / string / 零值 / 非法输入）的落盘保真。
// 不再直接调用 Shell 的 bindTagToSelectedObject；一律设置真实 TextField.text、
// 点击真实 Button.clicked，走 DesignerBindingsActionsPanel.commitBinding()。
// ============================================================================
void testP15FallbackUserPaths(QObject* root, const QString& tmpPath)
{
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "R2-P15: real P15 panel instantiated (not a stub)");
    if (!panel) return;
    QObject* field = panel->findChild<QObject*>(QStringLiteral("bindingFallbackField"));
    QObject* apply = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    QObject* clearFb = panel->findChild<QObject*>(QStringLiteral("clearFallbackButton"));
    QObject* typeCombo = panel->findChild<QObject*>(QStringLiteral("bindingFallbackTypeCombo"));
    check(field && apply && clearFb && typeCombo,
          "R2-P15: real fallback field / apply button / clear button / type combo found");

    const QString oid = QStringLiteral("metric-pressure");
    const QString tp = QStringLiteral("value");
    // 面板级编辑上下文（等价于用户在属性/标签下拉里选择）。
    root->setProperty("selectedObjectId", oid);
    panel->setProperty("bindingProperty", tp);
    panel->setProperty("bindingTag", QStringLiteral("pump.current"));

    auto submitViaUi = [&]() -> bool {
        // 由真实「更新绑定」按钮发出 clicked，触发 commitBinding。
        return clickQmlButton(apply);
    };
    auto resetEditor = [&](const QString& valueType) {
        // 模拟用户点击列表项：回填编辑器并把三态复位为「未修改」；
        // 同时按该场景的正式数据类型约束回填 valueType。
        QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
            Q_ARG(QVariant, QVariant(tp)),
            Q_ARG(QVariant, QVariant(QStringLiteral("pump.current"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant(12)),
            Q_ARG(QVariant, QVariant(valueType)));
        panel->setProperty("bindingFallbackValueType", valueType);
        // F1 反例：真实控件的可见文本必须被程序化回填（否则声明式绑定被用户键入解除后失效）。
        check(field->property("text").toString() == QStringLiteral("12"),
              "R2-P15(回填): real TextField text is backfilled by loadBindingIntoEditor");
        QObject* spField = panel->findChild<QObject*>(QStringLiteral("bindingSourcePathField"));
        check(spField && spField->property("text").toString() == QStringLiteral("value"),
              "R2-P15(回填): real SourcePath TextField text is backfilled");
    };
    auto sourceRefOf = [&]() -> QString {
        const QVariantMap ob = root->property("objectBindings").toMap();
        for (const QVariant& b : ob.value(oid).toList()) {
            const QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == tp)
                return m.value(QStringLiteral("sourceRef")).toString();
        }
        return QString();
    };

    // 场景 1：未修改（仅改 tag，不触碰 fallback）→ 既有数值 12 原样保留。
    // 同时断言 sourceRef 真的变成提交值，证明 commitBinding 确实执行（否则断言会空跑）。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    check(submitViaUi(), "R2-P15(未修改): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.toDouble() == 12.0 && fb.typeId() != QMetaType::QString,
              "R2-P15(未修改): numeric fallback 12 preserved with JSON number type");
        check(sourceRefOf() == QStringLiteral("pump.current"),
              "R2-P15(未修改): sourceRef changed by real commitBinding (no no-op PASS)");
    }

    // 场景 2：主动清空 —— 点击真实「清空默认值」按钮 → 明确写入空串。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    check(clickQmlButton(clearFb), "R2-P15(主动清空): clear-fallback button clicked");
    check(panel->property("bindingFallbackEditState").toInt() == 1,
          "R2-P15(主动清空): UI state = explicit clear, distinct from unmodified");
    check(submitViaUi(), "R2-P15(主动清空): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString().isEmpty(),
              "R2-P15(主动清空): fallback explicitly cleared to empty string");
    }

    // 场景 3：输入新数值（double 约束）→ 落盘必须是 JSON number，不是字符串 "5"。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("5"));
    check(panel->property("bindingFallbackEditState").toInt() == 2,
          "R2-P15(新值): UI state = typed new value");
    check(submitViaUi(), "R2-P15(新值): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.toDouble() == 5.0 && fb.typeId() != QMetaType::QString,
              "R2-P15(新值): new numeric input 5 stored as JSON number (not string \"5\")");
    }
    // 磁盘 canonical 断言：options.fallback 是 JSON number 5。
    // 停留在 P15：saveActivePage 走 commitProject（不切页，不销毁面板）。
    root->setProperty("projectSourcePath", tmpPath);
    root->setProperty("currentProjectFilePath", tmpPath);
    check(saveActivePage(root), "R2-P15(新值): saveActivePage(P15 commitProject) returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject item = findCanonicalItem(doc, oid);
        const QJsonObject model = canonicalBindingModel(item, tp);
        const QJsonValue fb = model.value(QStringLiteral("options")).toObject().value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && fb.isDouble() && fb.toDouble() == 5.0,
              "R2-P15(新值): disk canonical options.fallback is JSON number 5");
    }

    // 场景 4：零值 "0" 必须是合法数值 0，不能被当成空值/未修改。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("0"));
    check(submitViaUi(), "R2-P15(零值): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.toDouble() == 0.0 && fb.typeId() != QMetaType::QString,
              "R2-P15(零值): fallback 0 stored as JSON number (not dropped/empty)");
    }
    // 场景 4b：浮点 3.5 保持数值（必须同时排除字符串 "3.5"，其 toDouble() 也是 3.5）。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("3.5"));
    check(submitViaUi(), "R2-P15(浮点): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 3.5,
              "R2-P15(浮点): fallback 3.5 stored as JSON number (not string \"3.5\")");
    }

    // 场景 5：布尔值（bool 约束）true / false → JSON bool。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("true"));
    check(submitViaUi(), "R2-P15(布尔): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::Bool && fb.toBool(),
              "R2-P15(布尔): fallback true stored as JSON bool");
    }
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("false"));
    check(submitViaUi(), "R2-P15(布尔 false): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::Bool && !fb.toBool(),
              "R2-P15(布尔 false): fallback false stored as JSON bool");
    }
    // 场景 5b：bool 约束下非法输入被拒绝，不覆盖既有值。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("maybe"));
    check(submitViaUi(), "R2-P15(非法布尔): apply button clicked");
    check(!panel->property("bindingFallbackError").toString().isEmpty(),
          "R2-P15(非法布尔): invalid input rejected with visible error");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 12.0,
              "R2-P15(非法布尔): existing numeric fallback 12 preserved after rejected input");
    }

    // 场景 6：字符串约束下 "5" 与 "good" 必须保持合法字符串，不能被误转数值。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), QStringLiteral("good"));
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("string"));
    field->setProperty("text", QStringLiteral("5"));
    check(submitViaUi(), "R2-P15(字符串): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString() == QStringLiteral("5"),
              "R2-P15(字符串): legal string \"5\" NOT coerced into number");
    }
    // 场景 6b（#3073 R3 正式契约）：正式 valueType=double 的绑定上，用户经真实类型下拉
    // 选择「文本」属于类型不兼容，必须被拒绝并给出可见错误；且不得落盘
    //「valueType=double + fallback="5"」这类矛盾组合。
    // 注：「合法数字字符串不被误转数值」的价值由场景 6（正式 string 约束）与 R3 反例 A 覆盖。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    typeCombo->setProperty("currentIndex", 3);
    const bool comboActivated =
        QMetaObject::invokeMethod(typeCombo, "activated", Q_ARG(int, 3))
        || QMetaObject::invokeMethod(typeCombo, "activated", Q_ARG(QVariant, QVariant(3)));
    check(comboActivated, "R3-P15(double/文本下拉): real type ComboBox onActivated fired");
    check(panel->property("bindingFallbackTypeMode").toString() == QStringLiteral("string"),
          "R3-P15(double/文本下拉): type mode actually switched to string");
    field->setProperty("text", QStringLiteral("5"));
    check(submitViaUi(), "R3-P15(double/文本下拉): apply button clicked");
    check(!panel->property("bindingFallbackError").toString().isEmpty(),
          "R3-P15(double/文本下拉): incompatible type rejected with visible error");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 12.0,
              "R3-P15(double/文本下拉): existing numeric fallback 12 preserved after rejection");
    }
    check(saveActivePage(root), "R3-P15(double/文本下拉): saveActivePage returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const CanonicalAudit audit = auditCanonicalPages(doc);
        const QJsonObject item = findCanonicalItem(doc, oid);
        // 有效反例：旧逻辑会把被拒绝的「文本 "5"」写进正式 double 绑定，形成矛盾组合。
        // 修复后磁盘该 item 的 canonical 文本中不得出现任何字符串型 "5" 的 fallback。
        // 零扫描守卫：磁盘可读、真实页面/项 >0、item 非空且确实含绑定容器（bindings 或
        // bindingModels）——本场景前序编辑可能清空 bindingModels，故不假设其形态。
        // 严格的三类正式 valueType 一致性由 testFormalValueTypeConsistency 在 pristine 工程覆盖。
        const QString itemText = QString::fromUtf8(QJsonDocument(item).toJson(QJsonDocument::Compact));
        const bool hasBindingContainer = item.contains(QStringLiteral("bindingModels"))
            || item.contains(QStringLiteral("bindings"));
        const bool rejectedStringLeaked = itemText.contains(QStringLiteral("\"fallback\":\"5\""))
            || itemText.contains(QStringLiteral("\"fallbackValue\":\"5\""));
        check(ok && audit.pageCount > 0 && audit.itemCount > 0 && !item.isEmpty()
                  && hasBindingContainer && !rejectedStringLeaked,
              QStringLiteral("R3-P15(double/文本下拉/disk): rejected incompatible string \"5\" NOT persisted (pages=%1 items=%2 container=%3 leaked=%4)")
                  .arg(audit.pageCount).arg(audit.itemCount).arg(hasBindingContainer).arg(rejectedStringLeaked));
    }
    typeCombo->setProperty("currentIndex", 0);
    panel->setProperty("bindingFallbackTypeMode", QStringLiteral("auto"));

    // 场景 6c：不注入任何类型，走生产 resolveFallbackContract 从画布正式模型读取
    // options.valueType（泵站样例 metric-pressure 是 "double"），验证新数字仍落盘为 number。
    {
        seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
        // 先清空，确保断言的 valueType 只能来自 resolveFallbackContract，而非上一场景遗留。
        panel->setProperty("bindingFallbackValueType", QString());
        QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
            Q_ARG(QVariant, QVariant(tp)),
            Q_ARG(QVariant, QVariant(QStringLiteral("pump.current"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant(12)),
            Q_ARG(QVariant, QVariant(QString())));   // 显式不传类型
        const QString resolved = panel->property("bindingFallbackValueType").toString();
        check(resolved == QStringLiteral("double"),
              QStringLiteral("R2-P15(正式类型源): resolveFallbackContract read valueType from canonical model (got '%1')")
                  .arg(resolved));
        field->setProperty("text", QStringLiteral("6"));
        check(submitViaUi(), "R2-P15(正式类型源): apply button clicked");
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 6.0,
              "R2-P15(正式类型源): new value typed by real canonical valueType, not C++ injection");
    }
    // 场景 6c-2：显式选「数值」模式 + 无正式 valueType → 仍必须严格校验（F6 反例）。
    {
        seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
        resetEditor(QStringLiteral("double"));
        panel->setProperty("bindingFallbackValueType", QString());   // 清掉正式类型
        typeCombo->setProperty("currentIndex", 1);
        const bool numActivated =
            QMetaObject::invokeMethod(typeCombo, "activated", Q_ARG(int, 1))
            || QMetaObject::invokeMethod(typeCombo, "activated", Q_ARG(QVariant, QVariant(1)));
        check(numActivated, "R2-P15(显式数值模式): real ComboBox onActivated(1) fired");
        check(panel->property("bindingFallbackTypeMode").toString() == QStringLiteral("number"),
              "R2-P15(显式数值模式): type mode switched to number without formal valueType");
        field->setProperty("text", QStringLiteral("abc"));
        check(submitViaUi(), "R2-P15(显式数值模式): apply button clicked");
        check(!panel->property("bindingFallbackError").toString().isEmpty(),
              "R2-P15(显式数值模式): invalid text rejected even without formal valueType");
        // 同一模式下合法数值仍应解析成 number。
        field->setProperty("text", QStringLiteral("7"));
        check(submitViaUi(), "R2-P15(显式数值模式): valid numeric apply clicked");
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 7.0,
              "R2-P15(显式数值模式): valid 7 stored as JSON number without formal valueType");
        typeCombo->setProperty("currentIndex", 0);
        panel->setProperty("bindingFallbackTypeMode", QStringLiteral("auto"));
    }

    // 场景 6d：auto + 无正式类型 + 数值原值输入合法字符串 → 必须保留字符串，不得拒收或误转。
    {
        seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
        QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
            Q_ARG(QVariant, QVariant(tp)),
            Q_ARG(QVariant, QVariant(QStringLiteral("pump.current"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant(12)),
            Q_ARG(QVariant, QVariant(QString())));
        panel->setProperty("bindingFallbackValueType", QString());   // 无正式类型
        field->setProperty("text", QStringLiteral("good"));
        check(submitViaUi(), "R2-P15(auto 弱推断): apply button clicked");
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString() == QStringLiteral("good"),
              "R2-P15(auto 弱推断): legal string not rejected/coerced when no formal valueType");
        check(panel->property("bindingFallbackError").toString().isEmpty(),
              "R2-P15(auto 弱推断): no false validation error");
    }

    // 场景 7：double 约束下非法输入 "abc" 被拒绝。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("abc"));
    check(submitViaUi(), "R2-P15(非法数值): apply button clicked");
    check(!panel->property("bindingFallbackError").toString().isEmpty(),
          "R2-P15(非法数值): invalid numeric input rejected with visible error");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 12.0,
              "R2-P15(非法数值): existing numeric fallback 12 preserved after rejection");
    }

    // 场景 8：磁盘 canonical 的 boolean 类型保真（bool 输入 → 保存）。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("true"));
    check(submitViaUi(), "R2-P15(磁盘布尔): apply button clicked");
    check(saveActivePage(root), "R2-P15(磁盘布尔): saveActivePage returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject model = canonicalBindingModel(findCanonicalItem(doc, oid), tp);
        const QJsonValue fb = model.value(QStringLiteral("options")).toObject().value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && fb.isBool() && fb.toBool(),
              "R2-P15(磁盘布尔): disk canonical options.fallback is JSON bool true");
    }
    // 场景 9：磁盘 canonical 的 string 类型保真（合法字符串不被改写）。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), QStringLiteral("normal"));
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("string"));
    field->setProperty("text", QStringLiteral("normal"));
    check(submitViaUi(), "R2-P15(磁盘字符串): apply button clicked");
    check(saveActivePage(root), "R2-P15(磁盘字符串): saveActivePage returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject model = canonicalBindingModel(findCanonicalItem(doc, oid), tp);
        const QJsonValue fb = model.value(QStringLiteral("options")).toObject().value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && fb.isString() && fb.toString() == QStringLiteral("normal"),
              "R2-P15(磁盘字符串): disk canonical options.fallback stays JSON string \"normal\"");
    }
    // 清理本函数注入的类型状态，避免污染后续 canonical 审计/资产场景。
    panel->setProperty("bindingFallbackValueType", QString());
    panel->setProperty("bindingFallbackTypeMode", QStringLiteral("auto"));

    // 完整 save+reopen 一次（补齐保存/打开结果检查），再回到 P11。
    check(saveAndReopen(root, tmpPath), "R2-P15(saveAndReopen): full save+reopen roundtrip checks passed");

    // 回到 P11，避免影响后续测试。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    QTest::qWait(80);
    ensureCanvasLoaded(root);
}

// ============================================================================
// #3073 R2 BLOCKER 2：canonical 审计按真实形状 content.presentation.pages，
// 非空守卫 + metadata 精确一致 + 修订与未知字段保真。禁止扫描零个对象输出 PASS。
// ============================================================================
void testCanonicalDiskAudit(QObject* root, const QString& tmpPath)
{
    bool beforeOk = false;
    const QJsonObject before = readCanonicalFromDisk(tmpPath, &beforeOk);
    check(beforeOk, "R2-CANON: before .hy readable from disk");
    const int beforeSeq = before.value(QStringLiteral("revision")).toObject()
        .value(QStringLiteral("sequence")).toInt();

    // 保存一次，推进 revision；然后严格审计 after。
    check(saveAndReopen(root, tmpPath), "R2-CANON: save+reopen succeeded");
    bool afterOk = false;
    const QJsonObject after = readCanonicalFromDisk(tmpPath, &afterOk);
    check(afterOk, "R2-CANON: after .hy readable from disk");
    const CanonicalAudit a = auditCanonicalPages(after);
    // 关键：绝不允许「空数组导致零扫描 PASS」。
    check(a.pageCount > 0, "R2-CANON: content.presentation.pages is NON-EMPTY (no empty-scan PASS)");
    check(a.itemCount > 0, "R2-CANON: pages[*].items is NON-EMPTY (no empty-scan PASS)");
    check(a.internalHits == 0,
          QStringLiteral("R2-CANON: all %1 real items free of loadedBoundTps/loadedBindingModels/_loadedBoundTps")
              .arg(a.itemCount));
    // 顶层 pages 在正式 canonical 中不存在 —— 证明旧版检查确实空跑。
    check(!after.contains(QStringLiteral("pages")),
          "R2-CANON: legacy top-level 'pages' absent (old check was a false PASS)");

    // metadata 精确一致（不是「非空」）。
    const QVariantMap cur = root->property("currentProject").toMap();
    const QString pid = cur.value(QStringLiteral("projectId")).toString();
    const QString pname = cur.value(QStringLiteral("name")).toString();
    check(!pid.isEmpty() && a.meta.value(QStringLiteral("id")).toString() == pid,
          "R2-CANON: metadata.id == opened currentProject.projectId (exact)");
    check(!pname.isEmpty() && a.meta.value(QStringLiteral("name")).toString() == pname,
          "R2-CANON: metadata.name == opened currentProject.name (exact, not merely non-empty)");

    // 修订与 schemaVersion 保真。
    check(after.value(QStringLiteral("schemaVersion")).toString() == QStringLiteral("1.0.0"),
          "R2-CANON: schemaVersion preserved");
    const QJsonObject rev = after.value(QStringLiteral("revision")).toObject();
    check(!rev.isEmpty() && !rev.value(QStringLiteral("revisionId")).toString().isEmpty(),
          "R2-CANON: revision block preserved with revisionId");
    check(rev.value(QStringLiteral("sequence")).toInt() > beforeSeq,
          "R2-CANON: revision.sequence strictly advanced by save");

    // 未知（opaque）字段不被「清洗」误删：metadata 描述、page 背景、item 属性/自定义扩展。
    const QJsonObject page0 = a.pages.isEmpty() ? QJsonObject() : a.pages.first().toObject();
    check(!a.meta.value(QStringLiteral("description")).toString().isEmpty(),
          "R2-CANON: opaque metadata.description preserved");
    check(page0.contains(QStringLiteral("background")),
          "R2-CANON: opaque page-level background preserved");
    QJsonObject firstItem;
    if (!page0.value(QStringLiteral("items")).toArray().isEmpty())
        firstItem = page0.value(QStringLiteral("items")).toArray().first().toObject();
    check(firstItem.contains(QStringLiteral("properties")),
          "R2-CANON: opaque item properties preserved");
    check(firstItem.contains(QStringLiteral("x-review-opaque")),
          "R2-CANON: unknown item extension x-review-opaque preserved");
    check(after.value(QStringLiteral("extensions")).toObject()
              .value(QStringLiteral("review.opaque")).toString() == QStringLiteral("keep-root"),
          "R2-CANON: unknown namespaced extension preserved");
}

// ============================================================================
// #3073 R2 BLOCKER 3：真实可复用资产实例，走 loadCanvasLayout → mapItems 重新物化
// → P11 预览 → P15 编辑 → 保存 → 重开，验证优先级与对象身份一致。
// ============================================================================
void writeAssetScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("b2c3d4e5-0000-4000-8000-000000000002");
    meta[QStringLiteral("name")] = QStringLiteral("资产继承优先级工程");
    meta[QStringLiteral("description")] = QStringLiteral("类型默认/实例覆盖/用户覆盖优先级验证");
    meta[QStringLiteral("industry")] = QStringLiteral("water-treatment");
    meta[QStringLiteral("scenario")] = QStringLiteral("asset-inheritance");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject ext;
    ext[QStringLiteral("review.opaque")] = QStringLiteral("keep-root");
    doc[QStringLiteral("extensions")] = ext;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("a1b2c3d4-0000-4000-8000-000000000001");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-04T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("asset inheritance scenario");
    doc[QStringLiteral("revision")] = rev;

    const QString entry = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
    auto model = [](const QString& id, const QString& src, const QString& tpName,
                    const QJsonValue& fallback, const QString& valueType) {
        QJsonObject m;
        m[QStringLiteral("id")] = id;
        m[QStringLiteral("sourceType")] = QStringLiteral("tag");
        m[QStringLiteral("sourceRef")] = src;
        m[QStringLiteral("sourcePath")] = QStringLiteral("value");
        m[QStringLiteral("targetProperty")] = tpName;
        m[QStringLiteral("enabled")] = true;
        m[QStringLiteral("transformExpression")] = QStringLiteral("");
        QJsonObject opts;
        opts[QStringLiteral("fallback")] = fallback;
        opts[QStringLiteral("valueType")] = valueType;
        m[QStringLiteral("options")] = opts;
        return m;
    };
    auto assetItem = [&](const QString& id, bool inherit, const QJsonArray& bms,
                         const QJsonArray& bindings) {
        QJsonObject it;
        it[QStringLiteral("id")] = id;
        it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("label")] = id;
        it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
        it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
        QJsonObject props; props[QStringLiteral("title")] = QStringLiteral("压力");
        it[QStringLiteral("properties")] = props;
        it[QStringLiteral("assetId")] = QStringLiteral("component.industrial.metric-card");
        it[QStringLiteral("componentType")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("fromAssetCatalog")] = true;
        it[QStringLiteral("inherit")] = inherit;
        it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
        it[QStringLiteral("designerEntryUri")] = entry;
        it[QStringLiteral("runtimeEntryUri")] = entry;
        it[QStringLiteral("bindingModels")] = bms;
        it[QStringLiteral("bindings")] = bindings;
        it[QStringLiteral("x-review-opaque")] = QStringLiteral("keep-item");
        return it;
    };

    // 实例 A：磁盘已有「实例覆盖」(value<-instance.tag, id=bm.inst.value) 与实例专有 quality。
    // 类型默认来自 catalog：value<-pressure, motorStatus<-motor_status。
    QJsonArray bmsA;
    bmsA << model(QStringLiteral("bm.inst.value"), QStringLiteral("instance.tag"),
                  QStringLiteral("value"), 7.5, QStringLiteral("double"));
    bmsA << model(QStringLiteral("bm.inst.quality"), QStringLiteral("quality.tag"),
                  QStringLiteral("quality"), QStringLiteral("good"), QStringLiteral("string"));
    QJsonArray bindA;
    QJsonObject bA;
    bA[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bA[QStringLiteral("sourceRef")] = QStringLiteral("instance.tag");
    bA[QStringLiteral("sourcePath")] = QStringLiteral("value");
    bindA << bA;
    // 冻结实例 B：inherit=false，磁盘覆盖不得被类型默认重新物化冲掉。
    QJsonArray bmsB;
    bmsB << model(QStringLiteral("bm.frozen.value"), QStringLiteral("frozen.tag"),
                  QStringLiteral("value"), 1.0, QStringLiteral("double"));
    QJsonArray bindB;
    QJsonObject bB;
    bB[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bB[QStringLiteral("sourceRef")] = QStringLiteral("frozen.tag");
    bB[QStringLiteral("sourcePath")] = QStringLiteral("value");
    bindB << bB;

    QJsonArray items;
    items << assetItem(QStringLiteral("asset-inst-1"), true, bmsA, bindA);
    items << assetItem(QStringLiteral("asset-frozen-1"), false, bmsB, bindB);
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("page-asset");
    page[QStringLiteral("title")] = QStringLiteral("资产优先级页");
    page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
    QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220");
    page[QStringLiteral("background")] = bg;
    page[QStringLiteral("items")] = items;
    QJsonArray pages; pages << page;
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-asset");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

void testAssetInheritanceEndToEnd(QObject* root, ProjectDocumentController* controller,
                                  const QString& assetPath)
{
    check(QFile::exists(assetPath), "R2-ASSET: real .hy asset scenario written to isolated temp dir");
    // 前置条件：资产包必须真的解析出 metric-card 的类型默认 bindingModels，
    // 否则 hasDefaultOnly 的失败只是环境缺包，不能说明继承优先级实现有误。
    const QVariantMap catalog = controller->assetCatalog();
    check(!catalog.isEmpty(), "R2-ASSET(precondition): assetCatalog() returned a catalog");
    const QVariantList comps = catalog.value(QStringLiteral("components")).toList();
    bool metricCardWithDefaults = false;
    for (const QVariant& c : comps) {
        const QVariantMap cm = c.toMap();
        if (cm.value(QStringLiteral("id")).toString() != QStringLiteral("component.industrial.metric-card"))
            continue;
        for (const QVariant& b : cm.value(QStringLiteral("bindingModels")).toList()) {
            const QVariantMap bm = b.toMap();
            if (bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("motorStatus"))
                metricCardWithDefaults = true;
        }
    }
    check(metricCardWithDefaults,
          "R2-ASSET(precondition): assetCatalog resolved metric-card type-default bindingModels");

    QVariant openRet;
    const bool invoked = QMetaObject::invokeMethod(root, "openProjectAt",
        Q_RETURN_ARG(QVariant, openRet), Q_ARG(QVariant, QVariant(assetPath)));
    check(invoked && openRet.toBool(), "R2-ASSET: openProjectAt real asset project succeeded");
    QTest::qWait(80);
    ensureCanvasLoaded(root);
    // 真实 pageModel / canvasWidgets 的 item 计数（不只靠某个字段）。
    QObject* canvas = findCanvas(root);
    const QVariantList ws = canvas ? canvas->property("canvasWidgets").value<QVariantList>() : QVariantList();
    check(ws.size() == 2, "R2-ASSET: canvasWidgets has exactly 2 real asset instances");
    const QVariantList pm = canvas ? canvas->property("pageModel").value<QVariantList>() : QVariantList();
    check(pm.size() > 0, "R2-ASSET: pageModel non-empty (real page loaded)");

    const QString instId = QStringLiteral("asset-inst-1");
    const QString frozenId = QStringLiteral("asset-frozen-1");
    // 1) 加载后 mapItems 重新物化不得丢弃实例覆盖与稳定 id/options。
    {
        const QVariantList bms = bindingsOf(canvas, instId);
        const QVariantMap m = [&]() -> QVariantMap {
            for (const QVariant& v : bms) {
                QVariantMap x = v.toMap();
                if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) return x;
            }
            return QVariantMap();
        }();
        check(m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("instance.tag"),
              "R2-ASSET(load): instance override value<-instance.tag survived re-materialization");
        check(m.value(QStringLiteral("id")).toString() == QStringLiteral("bm.inst.value"),
              "R2-ASSET(load): stable binding id bm.inst.value preserved");
        const QVariant loadedFb = m.value(QStringLiteral("options")).toMap().value(QStringLiteral("fallback"));
        check(loadedFb.isValid() && loadedFb.typeId() != QMetaType::QString
                  && loadedFb.toDouble() == 7.5,
              "R2-ASSET(load): instance options.fallback 7.5 preserved as JSON number");
        bool hasDefaultOnly = false, hasInstanceQuality = false, defaultHasId = false;
        for (const QVariant& v : bms) {
            const QVariantMap x = v.toMap();
            if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("motorStatus")
                    && x.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("motor_status")) {
                hasDefaultOnly = true;
                defaultHasId = !x.value(QStringLiteral("id")).toString().isEmpty()
                    && !x.value(QStringLiteral("sourceType")).toString().isEmpty();
            }
            if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("quality"))
                hasInstanceQuality = true;
        }
        check(hasDefaultOnly, "R2-ASSET(load): new type-default motorStatus propagated into instance");
        check(defaultHasId, "R2-ASSET(load): propagated type-default has formal id/sourceType (no id-less canonical model)");
        check(hasInstanceQuality, "R2-ASSET(load): instance-only quality binding NOT dropped");
        const QVariantList fbs = bindingsOf(canvas, frozenId);
        bool frozenOk = false;
        for (const QVariant& v : fbs) {
            const QVariantMap x = v.toMap();
            if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                    && x.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("frozen.tag"))
                frozenOk = true;
        }
        check(frozenOk, "R2-ASSET(load): frozen instance (inherit=false) keeps frozen.tag");
    }

    // 2) P11 预览优先级：用户绑定必须优于类型默认/实例基线。
    // 预览注入 preview.tag；第 3 步 P15 会改成 user.edit.tag，从而证明 P15 步骤确实生效（不空跑）。
    QVariant previewJson;
    {
        root->setProperty("selectedObjectId", instId);
        QMetaObject::invokeMethod(root, "bindTagToSelectedObject",
            Q_ARG(QVariant, QVariant(QStringLiteral("preview.tag"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant()));
        QMetaObject::invokeMethod(canvas, "previewBindingModelsForJson",
            Q_RETURN_ARG(QVariant, previewJson), Q_ARG(QVariant, QVariant(instId)));
        check(!previewJson.toString().isEmpty() && previewJson.toString() != QStringLiteral("[]"),
              "R2-ASSET(preview): real canvas widget found, preview JSON non-empty");
        const QJsonArray arr = QJsonDocument::fromJson(previewJson.toString().toUtf8()).array();
        bool userFirst = false;
        for (const QJsonValue& v : arr) {
            const QJsonObject m = v.toObject();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) {
                userFirst = (m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("preview.tag"));
                break;
            }
        }
        check(userFirst, "R2-ASSET(preview): user override wins over type default in P11 preview");
    }

    // 3) 真正激活 P15，经真实控件提交用户覆盖（不是直调 Shell 函数）→ 保存 → 重开。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    QObject* assetPanel = findP15Panel(root);
    check(assetPanel != nullptr, "R2-ASSET(P15): real P15 panel instantiated for asset edit");
    if (!assetPanel) return;
    root->setProperty("selectedObjectId", instId);
    // 经真实「点列表项回填」把编辑器复位到「未修改」，再只改 tag。
    QMetaObject::invokeMethod(assetPanel, "loadBindingIntoEditor",
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("user.edit.tag"))),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(7.5)),
        Q_ARG(QVariant, QVariant(QStringLiteral("double"))));
    check(assetPanel->property("bindingFallbackEditState").toInt() == 0,
          "R2-ASSET(P15): editor reset to unmodified by real list-item backfill");
    QObject* assetApply = assetPanel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    check(clickQmlButton(assetApply), "R2-ASSET(P15): real apply button clicked (commitBinding)");
    {
        const QVariantMap ob = root->property("objectBindings").toMap();
        bool p15Wrote = false;
        for (const QVariant& b : ob.value(instId).toList()) {
            const QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                    && m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("user.edit.tag"))
                p15Wrote = true;
        }
        check(p15Wrote, "R2-ASSET(P15): commitBinding actually changed preview.tag -> user.edit.tag");
    }
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    QTest::qWait(80);
    root->setProperty("projectSourcePath", assetPath);
    root->setProperty("currentProjectFilePath", assetPath);
    check(saveActivePage(root), "R2-ASSET(save): saveActivePage returned true");
    QTest::qWait(80);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(assetPath, &ok);
        const CanonicalAudit a = auditCanonicalPages(doc);
        check(ok && a.pageCount > 0 && a.itemCount == 2,
              "R2-ASSET(disk): real content.presentation.pages with 2 items on disk");
        check(a.internalHits == 0, "R2-ASSET(disk): no internal helper fields leaked into canonical");
        const QJsonObject m = canonicalBindingModel(findCanonicalItem(doc, instId), QStringLiteral("value"));
        check(m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("user.edit.tag"),
              "R2-ASSET(disk): final sourceRef = user.edit.tag (user > instance > type default)");
        check(m.value(QStringLiteral("id")).toString() == QStringLiteral("bm.inst.value"),
              "R2-ASSET(disk): object/binding identity bm.inst.value unchanged after save");
        const QJsonValue diskFb = m.value(QStringLiteral("options")).toObject().value(QStringLiteral("fallback"));
        check(diskFb.isDouble() && diskFb.toDouble() == 7.5,
              "R2-ASSET(disk): instance options.fallback preserved as JSON number 7.5 after save");
        const QJsonObject frozen = canonicalBindingModel(findCanonicalItem(doc, frozenId), QStringLiteral("value"));
        check(frozen.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("frozen.tag"),
              "R2-ASSET(disk): frozen instance still frozen.tag after save");
        check(doc.value(QStringLiteral("metadata")).toObject().value(QStringLiteral("name")).toString()
                  == QStringLiteral("资产继承优先级工程"),
              "R2-ASSET(disk): metadata.name exact after save");
        check(findCanonicalItem(doc, instId).contains(QStringLiteral("x-review-opaque")),
              "R2-ASSET(disk): unknown item extension preserved after save");
    }

    // 4) 重开核对：优先级与身份仍然一致。
    QVariant reopenRet;
    const bool reopenInvoked = QMetaObject::invokeMethod(root, "openProjectAt",
        Q_RETURN_ARG(QVariant, reopenRet), Q_ARG(QVariant, QVariant(assetPath)));
    check(reopenInvoked && reopenRet.toBool(), "R2-ASSET(reopen): openProjectAt returned true");
    QTest::qWait(80);
    ensureCanvasLoaded(root);
    QObject* canvas2 = findCanvas(root);
    const QVariantList bms2 = bindingsOf(canvas2, instId);
    bool reopenOk = false;
    for (const QVariant& v : bms2) {
        const QVariantMap x = v.toMap();
        if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                && x.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("user.edit.tag")
                && x.value(QStringLiteral("id")).toString() == QStringLiteral("bm.inst.value"))
            reopenOk = true;
    }
    check(reopenOk, "R2-ASSET(reopen): user override + stable id survive full reopen");
}

// ============================================================================
// #3073 R3 BLOCKER A：正式 options.valueType 与用户下拉类型的一致性。
// 三类正式绑定（数值/布尔/文本）各验证：不兼容下拉输入被拒绝、磁盘 valueType 与
// fallback 类型始终一致、兼容输入被接受、保存与重开后仍一致。
// 类型事实源由 P15 的 resolveFallbackContract 从真实画布正式模型读取，不注入假类型。
// ============================================================================
void testFormalValueTypeConsistency(QObject* root, const QString& typePath)
{
    // 独立工程事实源：前序用例改写的 tmpPath 与当前工程身份无关，直接复用会被
    // C++ 身份 fail-closed 拒绝打开，lastCanvasWidgets 也会停留在上一个工程。
    QVariant openRet;
    const bool opened = QMetaObject::invokeMethod(root, "openProjectAt",
        Q_RETURN_ARG(QVariant, openRet), Q_ARG(QVariant, QVariant(typePath)));
    check(opened && openRet.toBool(), "R3-TYPE: independent typed-value project opened");
    QTest::qWait(80);
    ensureCanvasLoaded(root);
    check(saveAndReopen(root, typePath), "R3-TYPE: typed-value project roundtrip established lastCanvasWidgets");
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "R3-TYPE: real P15 panel instantiated");
    if (!panel) return;
    QObject* field = panel->findChild<QObject*>(QStringLiteral("bindingFallbackField"));
    QObject* apply = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    QObject* combo = panel->findChild<QObject*>(QStringLiteral("bindingFallbackTypeCombo"));
    check(field && apply && combo, "R3-TYPE: real fallback field / apply button / type combo found");
    if (!field || !apply || !combo) return;

    struct TypeCase {
        QString oid, tp, formal;
        int badMode, okMode;
        QString badText, okText;
    };
    const QList<TypeCase> cases = {
        { QStringLiteral("metric-pressure"), QStringLiteral("value"),
          QStringLiteral("double"), 3, 1, QStringLiteral("oops"), QStringLiteral("7") },
        { QStringLiteral("pump-01"), QStringLiteral("isRunning"),
          QStringLiteral("bool"), 3, 2, QStringLiteral("7"), QStringLiteral("false") },
        { QStringLiteral("status-motor"), QStringLiteral("state"),
          QStringLiteral("string"), 1, 3, QStringLiteral("7"), QStringLiteral("alarm") },
    };

    auto activateCombo = [&](int idx) {
        combo->setProperty("currentIndex", idx);
        return QMetaObject::invokeMethod(combo, "activated", Q_ARG(int, idx))
            || QMetaObject::invokeMethod(combo, "activated", Q_ARG(QVariant, QVariant(idx)));
    };
    auto loadReal = [&](const TypeCase& c) {
        root->setProperty("selectedObjectId", c.oid);
        QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
            Q_ARG(QVariant, QVariant(c.tp)),
            Q_ARG(QVariant, QVariant(QStringLiteral("pump.current"))),
            Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
            Q_ARG(QVariant, QVariant()),                 // 不注入原始值
            Q_ARG(QVariant, QVariant(QString())));       // 不注入类型：强制走 resolveFallbackContract
    };
    auto diskContract = [&](const TypeCase& c, QJsonValue* outFallback, QString* outType) {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(typePath, &ok);
        const QJsonObject m = canonicalBindingModel(findCanonicalItem(doc, c.oid), c.tp);
        const QJsonObject opts = m.value(QStringLiteral("options")).toObject();
        if (outFallback) *outFallback = opts.value(QStringLiteral("fallback"));
        if (outType) *outType = opts.value(QStringLiteral("valueType")).toString();
        return ok && !m.isEmpty() && !opts.isEmpty();
    };
    auto fallbackKindMatches = [&](const QString& vt, const QJsonValue& fb) {
        if (vt == QStringLiteral("double")) return fb.isDouble();
        if (vt == QStringLiteral("bool")) return fb.isBool();
        if (vt == QStringLiteral("string")) return fb.isString();
        return false;
    };

    // 阶段 1：正式类型事实源 + 不兼容下拉输入被拒绝。
    for (const TypeCase& c : cases) {
        loadReal(c);
        const QString resolved = panel->property("bindingFallbackValueType").toString();
        check(resolved == c.formal,
              QStringLiteral("R3-TYPE(%1/%2): resolveFallbackContract read formal valueType=%3 (got %4)")
                  .arg(c.oid, c.tp, c.formal, resolved));
        check(activateCombo(c.badMode),
              QStringLiteral("R3-TYPE(%1): real type ComboBox onActivated(%2) fired").arg(c.oid).arg(c.badMode));
        field->setProperty("text", c.badText);
        check(clickQmlButton(apply),
              QStringLiteral("R3-TYPE(%1): real apply button clicked").arg(c.oid));
        const QString err = panel->property("bindingFallbackError").toString();
        check(!err.isEmpty(),
              QStringLiteral("R3-TYPE(%1/%2): incompatible dropdown input rejected with visible error: %3")
                  .arg(c.oid, c.tp, err));
        check(panel->property("bindingFallbackEditState").toInt() == 2,
              QStringLiteral("R3-TYPE(%1): rejected edit keeps UI in 'typed new value' state (not silently committed)").arg(c.oid));
    }

    // 阶段 2：拒绝后保存，磁盘三类绑定仍是「正式 valueType 与 fallback 类型一致」的原始值。
    check(saveActivePage(root), "R3-TYPE(reject-save): saveActivePage returned true");
    QTest::qWait(80);
    {
        const QJsonValue expected[3] = { QJsonValue(1.28), QJsonValue(true), QJsonValue(QStringLiteral("normal")) };
        for (int i = 0; i < cases.size(); ++i) {
            const TypeCase& c = cases.at(i);
            QJsonValue fb; QString vt;
            const bool readOk = diskContract(c, &fb, &vt);
            check(readOk && vt == c.formal && fallbackKindMatches(vt, fb) && fb == expected[i],
                  QStringLiteral("R3-TYPE(%1/disk-after-reject): valueType=%2 and fallback type+value unchanged (no contradictory pair)")
                      .arg(c.oid, vt));
        }
    }

    // 阶段 3：兼容下拉输入被接受，且磁盘类型仍与正式 valueType 一致。
    for (const TypeCase& c : cases) {
        loadReal(c);
        check(activateCombo(c.okMode),
              QStringLiteral("R3-TYPE(%1): compatible ComboBox onActivated(%2) fired").arg(c.oid).arg(c.okMode));
        field->setProperty("text", c.okText);
        check(clickQmlButton(apply), QStringLiteral("R3-TYPE(%1): compatible apply clicked").arg(c.oid));
        check(panel->property("bindingFallbackError").toString().isEmpty(),
              QStringLiteral("R3-TYPE(%1): compatible input accepted without error").arg(c.oid));
        const QVariant inMemory = fallbackOf(root, c.oid, c.tp);
        const QString wantKind = (c.formal == QStringLiteral("double")) ? QStringLiteral("number")
            : (c.formal == QStringLiteral("bool")) ? QStringLiteral("bool") : QStringLiteral("string");
        const QString gotKind = (inMemory.typeId() == QMetaType::Bool) ? QStringLiteral("bool")
            : (inMemory.typeId() == QMetaType::QString) ? QStringLiteral("string") : QStringLiteral("number");
        check(inMemory.isValid() && gotKind == wantKind,
              QStringLiteral("R3-TYPE(%1/memory): accepted value typed as formal kind %2 (got %3)")
                  .arg(c.oid, wantKind, gotKind));
    }
    check(saveActivePage(root), "R3-TYPE(accept-save): saveActivePage returned true");
    QTest::qWait(80);
    {
        const QJsonValue expected[3] = { QJsonValue(7.0), QJsonValue(false), QJsonValue(QStringLiteral("alarm")) };
        for (int i = 0; i < cases.size(); ++i) {
            const TypeCase& c = cases.at(i);
            QJsonValue fb; QString vt;
            const bool readOk = diskContract(c, &fb, &vt);
            check(readOk && vt == c.formal && fallbackKindMatches(vt, fb) && fb == expected[i],
                  QStringLiteral("R3-TYPE(%1/disk-after-accept): valueType=%2 matches JSON fallback type (no contradiction)")
                      .arg(c.oid, vt));
        }
    }

    // 阶段 4：重开后磁盘契约不变（正式类型与值一致，且值持久化）。
    check(saveAndReopen(root, typePath), "R3-TYPE(reopen): full save+reopen roundtrip passed");
    {
        const QJsonValue expected[3] = { QJsonValue(7.0), QJsonValue(false), QJsonValue(QStringLiteral("alarm")) };
        for (int i = 0; i < cases.size(); ++i) {
            const TypeCase& c = cases.at(i);
            QJsonValue fb; QString vt;
            const bool readOk = diskContract(c, &fb, &vt);
            check(readOk && vt == c.formal && fallbackKindMatches(vt, fb) && fb == expected[i],
                  QStringLiteral("R3-TYPE(%1/reopen): typed fallback persisted with consistent formal valueType")
                      .arg(c.oid));
        }
    }
}

// #3073 R3：QML 保存层守卫的独立反例。UI 层会拒绝不兼容下拉输入，因此必须
// 绕过 UI、直接向 mergeBindingsForSave 注入矛盾的 (valueType, fallback) 投影，
// 证明 mergeBindingsForSave 自身不会写出自相矛盾的 canonical 数据。
// 删掉 HyDesignerShell.fallbackTypeCompatible 或其调用点，下面的断言就会 FAIL。
void testQmlMergeTypeGuard(QObject* root)
{
    const QString baseJson = QStringLiteral(
        "[{\"id\":\"bm.numeric\",\"targetProperty\":\"value\",\"sourceRef\":\"pressure\","
        "\"options\":{\"fallback\":1.28,\"fallbackValue\":1.28,\"valueType\":\"double\"}}]");
    struct GuardCase { QString label; QString injected; };
    const QList<GuardCase> cases = {
        { QStringLiteral("string-into-double"), QStringLiteral("\"oops\"") },
        { QStringLiteral("bool-into-double"), QStringLiteral("true") },
        { QStringLiteral("explicit-wrong-valueType"), QStringLiteral("7") },
    };
    for (int i = 0; i < cases.size(); ++i) {
        const GuardCase& c = cases.at(i);
        // 第三例：显式把 valueType 改成 string 却传 number 7，验证「生效类型」判定。
        const QString extra = (i == 2) ? QStringLiteral(",\"valueType\":\"string\"") : QString();
        const QString obJson = QStringLiteral("{\"obj-p4\":[{\"targetProperty\":\"value\","
            "\"sourceRef\":\"pressure\",\"fallbackValue\":") + c.injected + extra + QStringLiteral("}]}");
        QVariant merged;
        const bool called = QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
            Q_RETURN_ARG(QVariant, merged),
            Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(obJson)));
        const QJsonArray arr = QJsonDocument::fromJson(merged.toString().toUtf8()).array();
        QJsonObject model;
        for (const QJsonValue& v : arr) {
            const QJsonObject m = v.toObject();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) {
                model = m; break;
            }
        }
        const QJsonObject opts = model.value(QStringLiteral("options")).toObject();
        const QJsonValue fb = opts.value(QStringLiteral("fallback"));
        const QString vt = opts.value(QStringLiteral("valueType")).toString();
        // 三例都必须保持基线（正式 double + 数值 1.28）：坏值不得写入，
        // 且显式 valueType=string 也不得单独生效留下矛盾组合。
        const bool baselinePreserved = vt == QStringLiteral("double") && fb.isDouble()
            && qAbs(fb.toDouble() - 1.28) < 1e-9;
        check(called && !model.isEmpty() && baselinePreserved,
              QStringLiteral("R3-QML-GUARD(%1): contradictory (valueType,fallback) pair rejected atomically (vt=%2 fbIsNumber=%3 fbIsString=%4)")
                  .arg(c.label, vt).arg(fb.isDouble()).arg(fb.isString()));
    }
}

// ============================================================================
// #3073 R3 BLOCKER B：真实资产工程中「类型默认 → 用户覆盖 → 保存重开 → 解除覆盖
// → 立即预览 → 保存 → 再次重开」的即时态/重开态一致性。
// 纯类型默认资产实例（磁盘 bindingModels/bindings 均为空），避免与 R2 实例覆盖场景串扰。
// ============================================================================
void writePureInheritanceScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("c3d4e5f6-0000-4000-8000-000000000003");
    meta[QStringLiteral("name")] = QStringLiteral("纯继承解除覆盖工程");
    meta[QStringLiteral("description")] = QStringLiteral("解除用户覆盖后即时态与重开态一致性验证");
    meta[QStringLiteral("industry")] = QStringLiteral("water-treatment");
    meta[QStringLiteral("scenario")] = QStringLiteral("asset-inheritance-unbind");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("b2c3d4e5-0000-4000-8000-000000000002");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-04T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("pure inheritance scenario");
    doc[QStringLiteral("revision")] = rev;

    const QString entry = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
    QJsonObject it;
    it[QStringLiteral("id")] = QStringLiteral("asset-pure-1");
    it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
    it[QStringLiteral("label")] = QStringLiteral("asset-pure-1");
    it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
    it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
    it[QStringLiteral("properties")] = QJsonObject();
    it[QStringLiteral("assetId")] = QStringLiteral("component.industrial.metric-card");
    it[QStringLiteral("componentType")] = QStringLiteral("IndustrialMetricCard");
    it[QStringLiteral("fromAssetCatalog")] = true;
    it[QStringLiteral("inherit")] = true;
    it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
    it[QStringLiteral("designerEntryUri")] = entry;
    it[QStringLiteral("runtimeEntryUri")] = entry;
    // 纯类型默认：只落盘一条带正式类型契约的 value 模型（无实例覆盖 sourceRef 差异）。
    // 解除用户覆盖后回退类型默认时，options.valueType / transformExpression 必须原样保真。
    QJsonObject formal;
    formal[QStringLiteral("id")] = QStringLiteral("bm.pure.value");
    formal[QStringLiteral("sourceType")] = QStringLiteral("tag");
    formal[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
    formal[QStringLiteral("sourcePath")] = QStringLiteral("value");
    formal[QStringLiteral("targetProperty")] = QStringLiteral("value");
    formal[QStringLiteral("enabled")] = true;
    formal[QStringLiteral("transformExpression")] = QStringLiteral("value * 1");
    QJsonObject formalOpts;
    formalOpts[QStringLiteral("fallback")] = 2.5;
    formalOpts[QStringLiteral("valueType")] = QStringLiteral("double");
    formal[QStringLiteral("options")] = formalOpts;
    QJsonArray pureBms; pureBms << formal;
    it[QStringLiteral("bindingModels")] = pureBms;
    it[QStringLiteral("bindings")] = QJsonArray();
    QJsonArray items; items << it;
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("page-pure");
    page[QStringLiteral("title")] = QStringLiteral("纯继承页");
    page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
    page[QStringLiteral("items")] = items;
    QJsonArray pages; pages << page;
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-pure");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    content[QStringLiteral("data")] = QJsonObject({{QStringLiteral("tags"), QJsonArray()}});
    doc[QStringLiteral("content")] = content;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

void testAssetUnbindOverrideConsistency(QObject* root, const QString& path)
{
    const QString instId = QStringLiteral("asset-pure-1");
    const QString tp = QStringLiteral("value");
    const QString typeDefaultRef = QStringLiteral("pressure");
    const QString userRef = QStringLiteral("user.override.tag");

    check(QFile::exists(path), "R3-ASSET-UNBIND: pure-inheritance .hy written to isolated temp dir");
    QVariant openRet;
    const bool invoked = QMetaObject::invokeMethod(root, "openProjectAt",
        Q_RETURN_ARG(QVariant, openRet), Q_ARG(QVariant, QVariant(path)));
    check(invoked && openRet.toBool(), "R3-ASSET-UNBIND: openProjectAt pure-asset project succeeded");
    QTest::qWait(80);
    ensureCanvasLoaded(root);
    QObject* canvas = findCanvas(root);
    check(canvas != nullptr, "R3-ASSET-UNBIND: real canvas available");

    // 1) 加载后类型默认 value<-pressure 必须存在，且正式类型契约已就位。
    {
        const QVariantList bms = bindingsOf(canvas, instId);
        bool hasDefault = false, hasFormalType = false;
        for (const QVariant& v : bms) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == tp
                    && m.value(QStringLiteral("sourceRef")).toString() == typeDefaultRef) {
                hasDefault = true;
                hasFormalType = m.value(QStringLiteral("options")).toMap()
                    .value(QStringLiteral("valueType")).toString() == QStringLiteral("double");
            }
        }
        check(hasDefault, "R3-ASSET-UNBIND(load): type default value<-pressure present");
        check(hasFormalType, "R3-ASSET-UNBIND(load): formal options.valueType=double present before unbind");
    }

    // 2) 用户覆盖 → 真实 P15 控件提交 → 保存。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "R3-ASSET-UNBIND(P15): real P15 panel instantiated");
    if (!panel) return;
    root->setProperty("selectedObjectId", instId);
    QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(userRef)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(0.0)),
        Q_ARG(QVariant, QVariant(QStringLiteral("double"))));
    QObject* apply = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    check(clickQmlButton(apply), "R3-ASSET-UNBIND(P15): real apply button clicked (user override)");
    {
        bool wrote = false;
        const QVariantMap ob = root->property("objectBindings").toMap();
        for (const QVariant& b : ob.value(instId).toList())
            if (b.toMap().value(QStringLiteral("sourceRef")).toString() == userRef) wrote = true;
        check(wrote, "R3-ASSET-UNBIND(P15): user override actually entered edit projection");
    }
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    QTest::qWait(80);
    root->setProperty("projectSourcePath", path);
    root->setProperty("currentProjectFilePath", path);
    check(saveActivePage(root), "R3-ASSET-UNBIND(save-override): saveActivePage returned true");
    QTest::qWait(80);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(path, &ok);
        const QJsonObject m = canonicalBindingModel(findCanonicalItem(doc, instId), tp);
        check(ok && m.value(QStringLiteral("sourceRef")).toString() == userRef,
              "R3-ASSET-UNBIND(disk-after-override): user override persisted to canonical");
    }

    // 3) 重开 → 覆盖仍在（用户覆盖必须持久）。
    QVariant reopen1;
    check(QMetaObject::invokeMethod(root, "openProjectAt",
              Q_RETURN_ARG(QVariant, reopen1), Q_ARG(QVariant, QVariant(path))) && reopen1.toBool(),
          "R3-ASSET-UNBIND(reopen-1): openProjectAt returned true");
    QTest::qWait(80);
    ensureCanvasLoaded(root);
    canvas = findCanvas(root);
    {
        bool overridePresent = false;
        for (const QVariant& v : bindingsOf(canvas, instId)) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == tp
                    && m.value(QStringLiteral("sourceRef")).toString() == userRef)
                overridePresent = true;
        }
        check(overridePresent, "R3-ASSET-UNBIND(reopen-1): user override survives reopen");
    }

    // 4) 解除覆盖 → **立即**预览：绑定不能在编辑器当前态暂时丢失。
    unbind(root, instId, tp);
    QTest::qWait(40);
    QString immediateRef;
    {
        QVariant previewJson;
        const bool called = QMetaObject::invokeMethod(canvas, "previewBindingModelsForJson",
            Q_RETURN_ARG(QVariant, previewJson), Q_ARG(QVariant, QVariant(instId)));
        const QJsonArray arr = QJsonDocument::fromJson(previewJson.toString().toUtf8()).array();
        bool hasTp = false;
        for (const QJsonValue& v : arr) {
            const QJsonObject m = v.toObject();
            if (m.value(QStringLiteral("targetProperty")).toString() == tp) {
                hasTp = true;
                immediateRef = m.value(QStringLiteral("sourceRef")).toString();
                break;
            }
        }
        check(called && hasTp,
              "R3-ASSET-UNBIND(immediate-preview): binding still present right after unbind (no transient loss)");
        check(immediateRef == typeDefaultRef && immediateRef != userRef,
              QStringLiteral("R3-ASSET-UNBIND(immediate-preview): immediately falls back to type default %1 (got %2)")
                  .arg(typeDefaultRef, immediateRef));
    }

    // 5) 保存解除态 → 磁盘必须持久表达类型默认（不能留用户覆盖，也不能靠重开补默认）。
    check(saveActivePage(root), "R3-ASSET-UNBIND(save-unbound): saveActivePage returned true");
    QTest::qWait(80);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(path, &ok);
        const QJsonObject m = canonicalBindingModel(findCanonicalItem(doc, instId), tp);
        const CanonicalAudit a = auditCanonicalPages(doc);
        check(ok && !m.isEmpty() && m.value(QStringLiteral("sourceRef")).toString() == typeDefaultRef,
              "R3-ASSET-UNBIND(disk-after-unbind): type default persisted in canonical (unbind expressed durably)");
        check(!m.value(QStringLiteral("id")).toString().isEmpty()
                  && !m.value(QStringLiteral("sourceType")).toString().isEmpty(),
              "R3-ASSET-UNBIND(disk-after-unbind): reinstated default is a formal bindingModel with id/sourceType");
        const QJsonObject reinstatedOpts = m.value(QStringLiteral("options")).toObject();
        check(reinstatedOpts.value(QStringLiteral("valueType")).toString() == QStringLiteral("double")
                  && reinstatedOpts.value(QStringLiteral("fallback")).isDouble()
                  && m.value(QStringLiteral("transformExpression")).toString() == QStringLiteral("value * 1"),
              "R3-ASSET-UNBIND(disk-after-unbind): formal options.valueType/fallback/transform preserved through unbind");
        check(a.internalHits == 0, "R3-ASSET-UNBIND(disk-after-unbind): no internal helper fields leaked");
    }

    // 6) 再次重开 → 与即时态一致，且用户覆盖没有自动恢复。
    QVariant reopen2;
    check(QMetaObject::invokeMethod(root, "openProjectAt",
              Q_RETURN_ARG(QVariant, reopen2), Q_ARG(QVariant, QVariant(path))) && reopen2.toBool(),
          "R3-ASSET-UNBIND(reopen-2): openProjectAt returned true");
    QTest::qWait(80);
    ensureCanvasLoaded(root);
    QObject* canvas3 = findCanvas(root);
    QString reopenedRef;
    {
        bool hasTp = false;
        for (const QVariant& v : bindingsOf(canvas3, instId)) {
            const QVariantMap m = v.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == tp) {
                hasTp = true;
                reopenedRef = m.value(QStringLiteral("sourceRef")).toString();
                break;
            }
        }
        check(hasTp, "R3-ASSET-UNBIND(reopen-2): binding present after second reopen");
    }
    check(reopenedRef == typeDefaultRef,
          QStringLiteral("R3-ASSET-UNBIND(reopen-2): no automatic restore of user override (got %1)").arg(reopenedRef));
    check(!immediateRef.isEmpty() && immediateRef == reopenedRef,
          QStringLiteral("R3-ASSET-UNBIND(consistency): immediate preview (%1) equals reopened state (%2)")
              .arg(immediateRef, reopenedRef));
}

// ============================================================================
// #3073 云端 Owner 合并前数据安全整改：两个独立反例。
// 任务一：跨页 Binding 保真——P15 保存时不得把未访问页面 / 未初始化编辑投影误当显式解绑。
// 任务二：同会话解绑不复活——P11 新增 Binding 后缓存与已载入目标索引同步，P15 解绑后不得复活。
// ============================================================================

// openProjectAt 在 QML 壳上是方法，C++ 侧须经 QMetaObject 调用；这里包一层便于反例复用。
static bool reopenProject(QObject* root, const QString& path)
{
    QVariant r;
    return QMetaObject::invokeMethod(root, "openProjectAt",
               Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant(path))) && r.toBool();
}


// 双页工程：page2 全程不访问 / 不编辑，用于验证跨页保真。
static void writeTwoPageScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("a0b1c2d3-0000-4000-8000-000000000010");
    meta[QStringLiteral("name")] = QStringLiteral("跨页保真工程");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject ext;
    ext[QStringLiteral("x-review-opaque")] = QStringLiteral("keep-root");   // 未知根字段，必须保留
    doc[QStringLiteral("extensions")] = ext;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("a0b1c2d3-0000-4000-8000-000000000011");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-04T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("cross-page fidelity scenario");
    doc[QStringLiteral("revision")] = rev;

    auto model = [](const QString& id, const QString& src, const QString& tpName,
                    const QJsonValue& fallback, const QString& valueType) {
        QJsonObject m;
        m[QStringLiteral("id")] = id;
        m[QStringLiteral("sourceType")] = QStringLiteral("tag");
        m[QStringLiteral("sourceRef")] = src;
        m[QStringLiteral("sourcePath")] = QStringLiteral("value");
        m[QStringLiteral("targetProperty")] = tpName;
        m[QStringLiteral("enabled")] = true;
        m[QStringLiteral("transformExpression")] = QStringLiteral("");
        QJsonObject opts;
        opts[QStringLiteral("fallback")] = fallback;
        opts[QStringLiteral("valueType")] = valueType;
        m[QStringLiteral("options")] = opts;
        return m;
    };
    auto item = [&](const QString& id, const QJsonArray& bms, const QJsonArray& bindings) {
        QJsonObject it;
        it[QStringLiteral("id")] = id;
        it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("label")] = id;
        it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
        it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
        QJsonObject props; props[QStringLiteral("title")] = id;
        it[QStringLiteral("properties")] = props;
        it[QStringLiteral("fromAssetCatalog")] = false;   // 非继承：走丢弃分支而非回退分支
        it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("bindingModels")] = bms;
        it[QStringLiteral("bindings")] = bindings;
        it[QStringLiteral("x-review-opaque")] = QStringLiteral("keep-item");   // 未知项字段，必须保留
        return it;
    };
    auto mkPage = [](const QString& id, const QJsonArray& items) {
        QJsonObject p;
        p[QStringLiteral("id")] = id;
        p[QStringLiteral("title")] = id;
        p[QStringLiteral("width")] = 1920; p[QStringLiteral("height")] = 1080;
        QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220");
        p[QStringLiteral("background")] = bg;
        p[QStringLiteral("items")] = items;
        return p;
    };

    QJsonArray bms1;
    bms1 << model(QStringLiteral("bm.p1.value"), QStringLiteral("p1.tag"), QStringLiteral("value"), 1.0, QStringLiteral("double"));
    QJsonArray bind1;
    bind1 << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")},
                         {QStringLiteral("sourceRef"), QStringLiteral("p1.tag")},
                         {QStringLiteral("sourcePath"), QStringLiteral("value")}};
    QJsonArray bms2;
    bms2 << model(QStringLiteral("bm.p2.value"), QStringLiteral("p2.tag"), QStringLiteral("value"), 2.0, QStringLiteral("double"));
    QJsonArray bind2;
    bind2 << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")},
                         {QStringLiteral("sourceRef"), QStringLiteral("p2.tag")},
                         {QStringLiteral("sourcePath"), QStringLiteral("value")}};

    QJsonArray items1; items1 << item(QStringLiteral("page1-widget"), bms1, bind1);
    QJsonArray items2; items2 << item(QStringLiteral("page2-widget"), bms2, bind2);
    QJsonArray pages;
    pages << mkPage(QStringLiteral("page-1"), items1) << mkPage(QStringLiteral("page-2"), items2);
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-1");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// P19 多页校验：page-a（访问）含合法绑定（tank.level，tagManager 中存在）；page-b（全程不访问）含悬空绑定
// （boiler.temp，tagManager 中不存在）。用于验证 runValidation 跨页扫描未访问页、并以真实 ITagService 为权威。
static void writeP19Scenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("a0b1c2d3-0000-4000-8000-000000000019");
    meta[QStringLiteral("name")] = QStringLiteral("P19 多页校验工程");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("a0b1c2d3-0000-4000-8000-00000000001a");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-05T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("P19 multi-page validation scenario");
    doc[QStringLiteral("revision")] = rev;

    auto model = [](const QString& id, const QString& src, const QString& tpName,
                    const QJsonValue& fallback, const QString& valueType) {
        QJsonObject m;
        m[QStringLiteral("id")] = id;
        m[QStringLiteral("sourceType")] = QStringLiteral("tag");
        m[QStringLiteral("sourceRef")] = src;
        m[QStringLiteral("sourcePath")] = QStringLiteral("value");
        m[QStringLiteral("targetProperty")] = tpName;
        m[QStringLiteral("enabled")] = true;
        m[QStringLiteral("transformExpression")] = QStringLiteral("");
        QJsonObject opts;
        opts[QStringLiteral("fallback")] = fallback;
        opts[QStringLiteral("valueType")] = valueType;
        m[QStringLiteral("options")] = opts;
        return m;
    };
    auto item = [&](const QString& id, const QJsonArray& bms, const QJsonArray& bindings) {
        QJsonObject it;
        it[QStringLiteral("id")] = id;
        it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("label")] = id;
        it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
        it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
        QJsonObject props; props[QStringLiteral("title")] = id;
        it[QStringLiteral("properties")] = props;
        it[QStringLiteral("fromAssetCatalog")] = false;
        it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("bindingModels")] = bms;
        it[QStringLiteral("bindings")] = bindings;
        return it;
    };
    auto mkPage = [](const QString& id, const QJsonArray& items) {
        QJsonObject p;
        p[QStringLiteral("id")] = id;
        p[QStringLiteral("title")] = id;
        p[QStringLiteral("width")] = 1920; p[QStringLiteral("height")] = 1080;
        QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220");
        p[QStringLiteral("background")] = bg;
        p[QStringLiteral("items")] = items;
        return p;
    };

    QJsonArray bmsA;
    bmsA << model(QStringLiteral("bm.tank"), QStringLiteral("tank.level"), QStringLiteral("value"), 1.0, QStringLiteral("double"));
    QJsonArray bindA;
    bindA << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")},
                         {QStringLiteral("sourceRef"), QStringLiteral("tank.level")},
                         {QStringLiteral("sourcePath"), QStringLiteral("value")}};
    QJsonArray bmsB;
    bmsB << model(QStringLiteral("bm.boiler"), QStringLiteral("boiler.temp"), QStringLiteral("value"), 0.0, QStringLiteral("double"));
    QJsonArray bindB;
    bindB << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")},
                         {QStringLiteral("sourceRef"), QStringLiteral("boiler.temp")},
                         {QStringLiteral("sourcePath"), QStringLiteral("value")}};

    QJsonArray itemsA; itemsA << item(QStringLiteral("a-card"), bmsA, bindA);
    QJsonArray itemsB; itemsB << item(QStringLiteral("b-card"), bmsB, bindB);
    QJsonArray pages;
    pages << mkPage(QStringLiteral("page-a"), itemsA) << mkPage(QStringLiteral("page-b"), itemsB);
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-a");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// P19 多页 Binding 校验与定位（修订）：未访问页 page-b 的悬空绑定（boiler.temp）必须被检出（旧版仅扫描已访问页
// 编辑投影 objectBindings，漏报）；定位须用真实工程页路由（applyPageIndex/currentPageIndex）而非编辑器
// activatePage；服务不可用时不臆断存在（unknown/warning，非 error，也不靠固定 tagCatalog 证明存在）。
// 合法绑定（a-card/tank.level）不得误报；修复后 P19 不再报错，且 A 页不变、磁盘不丢数据。
static void testP19MultiPageMissingSource(QObject* root, const QString& path)
{
    check(QFile::exists(path), "P19: scenario written");
    if (!reopenProject(root, path)) { check(false, "P19: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);   // 仅载入 entry page-a；page-b 全程不访问
    QTest::qWait(60);

    // 前置断言：_loadedPages 已包含未访问的 page-b 及其悬空绑定（跨页扫描的数据前提）；并记录 page-b 索引。
    const QVariantList pages = root->property("_loadedPages").toList();
    bool pageBFound = false, bCardDanglingCached = false;
    int idxPageB = -1;
    for (int pi = 0; pi < pages.size(); ++pi) {
        const QVariantMap pg = pages[pi].toMap();
        if (pg.value(QStringLiteral("id")).toString() != QStringLiteral("page-b")) continue;
        pageBFound = true; idxPageB = pi;
        const QVariantList its = pg.value(QStringLiteral("items")).toList();
        for (const QVariant& iv : its) {
            const QVariantMap it = iv.toMap();
            if (it.value(QStringLiteral("id")).toString() != QStringLiteral("b-card")) continue;
            QVariantList bms = it.value(QStringLiteral("bindingModels")).toList();
            if (bms.isEmpty()) bms = it.value(QStringLiteral("loadedBindingModels")).toList();
            for (const QVariant& bv : bms) {
                const QVariantMap bm = bv.toMap();
                if (bm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("boiler.temp")) bCardDanglingCached = true;
            }
        }
    }
    check(pageBFound, "P19: unvisited page-b present in _loadedPages");
    check(bCardDanglingCached, "P19: unvisited b-card dangling binding present in _loadedPages cache");
    check(idxPageB >= 0, "P19: page-b index resolved");

    // 运行校验：应检出 page-b/b-card/boiler.temp 的悬空绑定（dangling/error）。
    QVariant valVar;
    const bool okVal = QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, valVar));
    check(okVal, "P19: runValidation invoked");
    const QVariantList errs = valVar.toList();

    bool foundDangling = false, falsePositive = false;
    for (const QVariant& ev : errs) {
        const QVariantMap e = ev.toMap();
        const QString oid = e.value(QStringLiteral("objectId")).toString();
        const QString ref = e.value(QStringLiteral("sourceFb")).toString();
        const QString pg = e.value(QStringLiteral("pageId")).toString();
        const QString sev = e.value(QStringLiteral("severity")).toString();
        if (oid == QStringLiteral("b-card") && ref == QStringLiteral("boiler.temp")
                && pg == QStringLiteral("page-b") && sev == QStringLiteral("dangling"))
            foundDangling = true;
        if (oid == QStringLiteral("a-card")) falsePositive = true;   // 合法绑定不得误报
    }
    check(foundDangling, "P19: unvisited page-b dangling binding DETECTED (old version FAILS)");
    check(!falsePositive, "P19: valid a-card/tank.level NOT falsely flagged");

    // 幂等：再次运行结果一致。
    QVariant valVar2;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, valVar2));
    check(valVar2.toList().size() == errs.size(), "P19: validation idempotent (same error count)");

    // 可定位：点击问题须用真实工程页路由（currentPageIndex=page-b），且选定正确对象（不丢对象、不因同名 id 跨页误定位）。
    check(!errs.isEmpty(), "P19: errs non-empty before jumpToIssue (guard against no-hit crash)");
    if (!errs.isEmpty())
        QMetaObject::invokeMethod(root, "jumpToIssue", Q_ARG(QVariant, errs.first()));
    check(root->property("currentPageIndex").toInt() == idxPageB,
          "P19: jumpToIssue routes to REAL engineering page (currentPageIndex == page-b, not editor Pxx)");
    check(root->property("selectedObjectId").toString() == QStringLiteral("b-card"),
          "P19: jumpToIssue selects correct object (no object loss)");

    // 未知数据源告警：服务不可用时，缺失项归 unknown/warning（validationWarnings），不得误判 error，
    // 也不得靠固定 tagCatalog 臆断为存在——即便 ref 在固定 catalog（tank.level）中亦然。
    root->setProperty("dataSourceServiceDisabled", true);
    QVariant valVarU;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, valVarU));
    const QVariantList errsU = valVarU.toList();
    const QVariantList warnsU = root->property("validationWarnings").toList();
    check(errsU.isEmpty(), "P19-unknown: service unavailable -> NO dangling/error (tagCatalog must not prove existence)");
    bool boilerUnknown = false, tankUnknown = false;
    for (const QVariant& wv : warnsU) {
        const QVariantMap w = wv.toMap();
        if (w.value(QStringLiteral("severity")).toString() != QStringLiteral("unknown")) continue;
        const QString ref = w.value(QStringLiteral("sourceFb")).toString();
        if (ref == QStringLiteral("boiler.temp")) boilerUnknown = true;   // 不在固定 catalog
        if (ref == QStringLiteral("tank.level")) tankUnknown = true;     // 在固定 catalog，仍不得臆断为存在
    }
    check(boilerUnknown, "P19-unknown: boiler.temp (not in catalog) -> unknown/warning");
    check(tankUnknown, "P19-unknown: tank.level (in catalog) -> still unknown/warning, NOT proven-exists");
    root->setProperty("dataSourceServiceDisabled", false);

    // 修复（恢复数据源）：把 boiler.temp 加入真实 ITagService → 悬空错误消失。
    if (g_tagService) g_tagService->setTags(QStringList() << QStringLiteral("pump.current")
        << QStringLiteral("tank.level") << QStringLiteral("motor.status") << QStringLiteral("valve.position")
        << QStringLiteral("flow.rate") << QStringLiteral("pump.vibration") << QStringLiteral("boiler.temp"));
    QVariant valVar3;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, valVar3));
    const QVariantList errs3 = valVar3.toList();
    check(errs3.isEmpty(), "P19: after restoring data source, dangling error cleared");

    // 保存 + 重开 + 再校验：不再报错，且 b-card(boiler.temp)/a-card(tank.level) 在磁盘 canonical 保留（A 页不变、不丢数据）。
    // 定位后落在 P11 画布；切到 P15 走 commitProject 全页合并路径（与本用例原验证路径一致）。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(80);
    check(saveActivePage(root), "P19: save after restore succeeded");
    QTest::qWait(60);
    reopenProject(root, path);
    QTest::qWait(60);
    QVariant valVar4;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, valVar4));
    check(valVar4.toList().isEmpty(), "P19: after save+reopen, no dangling error (no revival)");
    bool okDoc = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &okDoc);
    check(okDoc, "P19: reopened document parsed");
    const QJsonObject itB = findCanonicalItem(doc, QStringLiteral("b-card"));
    check(!itB.isEmpty(), "P19: b-card present after reopen");
    const QJsonObject bmB = canonicalBindingModel(itB, QStringLiteral("value"));
    check(!bmB.isEmpty() && bmB.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("boiler.temp"),
          "P19: b-card binding (boiler.temp) retained on disk (no data loss)");
    const QJsonObject itA = findCanonicalItem(doc, QStringLiteral("a-card"));
    const QJsonObject bmA = canonicalBindingModel(itA, QStringLiteral("value"));
    check(!bmA.isEmpty() && bmA.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("tank.level"),
          "P19: a-card binding (tank.level) retained, A page unchanged");

    // 复位 tagManager 与 service 开关为默认（本用例为最后执行，避免影响其它用例）。
    if (g_tagService) g_tagService->setTags(QStringList() << QStringLiteral("pump.current")
        << QStringLiteral("tank.level") << QStringLiteral("motor.status") << QStringLiteral("valve.position")
        << QStringLiteral("flow.rate") << QStringLiteral("pump.vibration"));
    root->setProperty("dataSourceServiceDisabled", false);
}

// P19 同名 id 跨页定位：page-a 与 page-b 均有对象 "dup"，page-b 的 dup 绑定 boiler.temp（悬空）、page-a 的 dup 绑定
// tank.level（合法）。定位 page-b/dup 的问题时，必须切到 page-b（currentPageIndex），不因同名 id 误定位到 page-a。
static void writeP19SameNameScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("a0b1c2d3-0000-4000-8000-00000000001b");
    meta[QStringLiteral("name")] = QStringLiteral("P19 同名id跨页定位工程");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("a0b1c2d3-0000-4000-8000-00000000001c");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-05T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("P19 same-name cross-page location");
    doc[QStringLiteral("revision")] = rev;
    auto model = [](const QString& id, const QString& src, const QString& tpName, const QJsonValue& fb, const QString& vt) {
        QJsonObject m; m[QStringLiteral("id")] = id; m[QStringLiteral("sourceType")] = QStringLiteral("tag");
        m[QStringLiteral("sourceRef")] = src; m[QStringLiteral("sourcePath")] = QStringLiteral("value");
        m[QStringLiteral("targetProperty")] = tpName; m[QStringLiteral("enabled")] = true;
        m[QStringLiteral("transformExpression")] = QStringLiteral("");
        QJsonObject opts; opts[QStringLiteral("fallback")] = fb; opts[QStringLiteral("valueType")] = vt;
        m[QStringLiteral("options")] = opts; return m;
    };
    auto item = [&](const QString& id, const QJsonArray& bms, const QJsonArray& binds) {
        QJsonObject it; it[QStringLiteral("id")] = id; it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("label")] = id; it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
        it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
        QJsonObject props; props[QStringLiteral("title")] = id; it[QStringLiteral("properties")] = props;
        it[QStringLiteral("fromAssetCatalog")] = false; it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("bindingModels")] = bms; it[QStringLiteral("bindings")] = binds; return it;
    };
    auto mkPage = [](const QString& id, const QJsonArray& items) {
        QJsonObject p; p[QStringLiteral("id")] = id; p[QStringLiteral("title")] = id;
        p[QStringLiteral("width")] = 1920; p[QStringLiteral("height")] = 1080;
        QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220"); p[QStringLiteral("background")] = bg;
        p[QStringLiteral("items")] = items; return p;
    };
    // page-a/dup 用与 page-b 不同的合法点位 pump.current：修复 B 后可严格断言 A 未被改动。
    QJsonArray bmsA; bmsA << model(QStringLiteral("bm.dup.a"), QStringLiteral("pump.current"), QStringLiteral("value"), 1.0, QStringLiteral("double"));
    QJsonArray bindA; bindA << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")}, {QStringLiteral("sourceRef"), QStringLiteral("pump.current")}, {QStringLiteral("sourcePath"), QStringLiteral("value")}};
    QJsonArray bmsB; bmsB << model(QStringLiteral("bm.dup.b"), QStringLiteral("boiler.temp"), QStringLiteral("value"), 0.0, QStringLiteral("double"));
    QJsonArray bindB; bindB << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")}, {QStringLiteral("sourceRef"), QStringLiteral("boiler.temp")}, {QStringLiteral("sourcePath"), QStringLiteral("value")}};
    QJsonArray itemsA; itemsA << item(QStringLiteral("dup"), bmsA, bindA);
    QJsonArray itemsB; itemsB << item(QStringLiteral("dup"), bmsB, bindB);
    QJsonArray pages; pages << mkPage(QStringLiteral("page-a"), itemsA) << mkPage(QStringLiteral("page-b"), itemsB);
    QJsonObject presentation; presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-a");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content; content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray(); content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;
    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

static void testP19SameNameLocation(QObject* root, const QString& path)
{
    check(QFile::exists(path), "P19-sameName: scenario written");
    if (!reopenProject(root, path)) { check(false, "P19-sameName: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    const QVariantList pages = root->property("_loadedPages").toList();
    int idxPageB = -1;
    for (int pi = 0; pi < pages.size(); ++pi)
        if (pages[pi].toMap().value(QStringLiteral("id")).toString() == QStringLiteral("page-b")) { idxPageB = pi; break; }
    check(idxPageB >= 0, "P19-sameName: page-b index resolved");
    QVariant valVar;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, valVar));
    const QVariantList errs = valVar.toList();
    QVariant dupErr;
    for (const QVariant& ev : errs) {
        const QVariantMap e = ev.toMap();
        if (e.value(QStringLiteral("objectId")).toString() == QStringLiteral("dup")
                && e.value(QStringLiteral("sourceFb")).toString() == QStringLiteral("boiler.temp")
                && e.value(QStringLiteral("pageId")).toString() == QStringLiteral("page-b")) { dupErr = ev; break; }
    }
    check(!dupErr.isNull(), "P19-sameName: page-b/dup dangling detected (carries pageId=page-b)");
    if (!dupErr.isNull()) {
        QMetaObject::invokeMethod(root, "jumpToIssue", Q_ARG(QVariant, dupErr));
        check(root->property("currentPageIndex").toInt() == idxPageB,
              "P19-sameName: jumpToIssue targets page-b (no cross-page confusion by same id)");
        check(root->property("selectedObjectId").toString() == QStringLiteral("dup"),
              "P19-sameName: jumpToIssue selects same-id object on correct page");
    }
}

// ============================================================================
// #1177 P19 云端复核两项用户闭环反例（真实画布 + 真实 P15，不读壳影子属性）：
//  A. 点击问题 → 真正落在目标工程画面（Canvas.currentPageIndex 指向 page-b），随后 P15
//     能读出 page-b/dup/boiler.temp 且不串入同名 id 的 page-a 绑定。
//  B. 在 P15 改源 / 显式解除后「未保存」重新校验错误立刻消失；保存重开不复活；A 页不变。
// ============================================================================
static void resetP19Env(QObject* root)
{
    root->setProperty("dataSourceServiceDisabled", false);
    if (g_tagService) g_tagService->setTags(QStringList()
        << QStringLiteral("pump.current") << QStringLiteral("tank.level")
        << QStringLiteral("motor.status") << QStringLiteral("valve.position")
        << QStringLiteral("flow.rate") << QStringLiteral("pump.vibration"));
}

static QStringList p15BindingTags(QObject* panel)
{
    QStringList out;
    if (!panel) return out;
    QMetaObject::invokeMethod(panel, "refreshLists");
    for (const QVariant& v : panel->property("bindingList").toList())
        out << v.toMap().value(QStringLiteral("tag")).toString();
    return out;
}

// 重新进入 P11 并等待真实画布实例与索引稳定，返回画布对象（可能为空）。
static QObject* waitForRealCanvasPage(QObject* root, int expectedIdx)
{
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    for (int i = 0; i < 80; ++i) {
        QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
        QTest::qWait(50);
        QCoreApplication::processEvents();
        QObject* c = findCanvas(root);
        if (c && c->property("currentPageIndex").toInt() == expectedIdx
                && !c->property("canvasWidgets").value<QVariantList>().isEmpty())
            return c;
    }
    return findCanvas(root);
}

static bool hasDangling(const QVariantList& errs, const QString& pageId,
                        const QString& oid, const QString& ref)
{
    for (const QVariant& ev : errs) {
        const QVariantMap e = ev.toMap();
        if (e.value(QStringLiteral("pageId")).toString() == pageId
                && e.value(QStringLiteral("objectId")).toString() == oid
                && e.value(QStringLiteral("sourceFb")).toString() == ref
                && e.value(QStringLiteral("severity")).toString() == QStringLiteral("dangling"))
            return true;
    }
    return false;
}

// 打开同名 id 场景 → 检出问题 → 点击定位 → 等待画布 → 进入 P15，返回真实 P15 面板。
static QObject* prepareP19IssueOnP15(QObject* root, const QString& path, int idxPageB)
{
    resetP19Env(root);
    if (!reopenProject(root, path)) return nullptr;
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    QVariant v;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, v));
    QVariant issue;
    for (const QVariant& ev : v.toList()) {
        const QVariantMap e = ev.toMap();
        if (e.value(QStringLiteral("pageId")).toString() == QStringLiteral("page-b")
                && e.value(QStringLiteral("objectId")).toString() == QStringLiteral("dup")
                && e.value(QStringLiteral("sourceFb")).toString() == QStringLiteral("boiler.temp")) {
            issue = ev;
            break;
        }
    }
    if (issue.isNull()) return nullptr;
    QMetaObject::invokeMethod(root, "jumpToIssue", Q_ARG(QVariant, issue));
    QTest::qWait(120);
    waitForRealCanvasPage(root, idxPageB);
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    return findP15Panel(root);
}

// 反例 A：真实工程画面定位 + P15 对象（同 ID 不误读 A 页）。
static void testP19LocateRealCanvasAndP15(QObject* root, const QString& path)
{
    resetP19Env(root);
    if (!reopenProject(root, path)) { check(false, "P19-LOC: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    const QVariantList pages = root->property("_loadedPages").toList();
    int idxPageB = -1;
    for (int i = 0; i < pages.size(); ++i)
        if (pages[i].toMap().value(QStringLiteral("id")).toString() == QStringLiteral("page-b")) { idxPageB = i; break; }
    check(idxPageB > 0, "P19-LOC: page-b index resolved");

    QVariant v;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, v));
    QVariant issue;
    for (const QVariant& ev : v.toList()) {
        const QVariantMap e = ev.toMap();
        if (e.value(QStringLiteral("pageId")).toString() == QStringLiteral("page-b")
                && e.value(QStringLiteral("objectId")).toString() == QStringLiteral("dup")
                && e.value(QStringLiteral("sourceFb")).toString() == QStringLiteral("boiler.temp")) {
            issue = ev;
            break;
        }
    }
    check(!issue.isNull(), "P19-LOC: dangling issue page-b/dup/boiler.temp found");
    if (issue.isNull()) return;

    QMetaObject::invokeMethod(root, "jumpToIssue", Q_ARG(QVariant, issue));
    QTest::qWait(120);
    QObject* canvas = waitForRealCanvasPage(root, idxPageB);
    check(canvas != nullptr, "P19-LOC: real canvas instantiated");
    if (canvas) {
        check(canvas->property("currentPageIndex").toInt() == idxPageB,
              "P19-LOC: REAL Canvas.currentPageIndex points to page-b (OLD: loadCanvasLayout resets to entry page-a)");
        const QVariantList pl = root->property("_loadedPages").toList();
        const QString idAt = (idxPageB < pl.size())
            ? pl[idxPageB].toMap().value(QStringLiteral("id")).toString() : QString();
        check(idAt == QStringLiteral("page-b"),
              "P19-LOC: presentation.pages[Canvas.currentPageIndex].id == page-b");
        bool canvasShowsB = false;
        for (const QVariant& wv : canvas->property("canvasWidgets").value<QVariantList>()) {
            const QVariantMap w = wv.toMap();
            if (w.value(QStringLiteral("id")).toString() == QStringLiteral("dup")
                    && hasBinding(w.value(QStringLiteral("bindingModels")).toList(),
                                  QStringLiteral("value"), QStringLiteral("boiler.temp")))
                canvasShowsB = true;
        }
        check(canvasShowsB, "P19-LOC: canvas really shows page-b/dup/boiler.temp widget");
    }
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "P19-LOC: real P15 panel instantiated");
    if (panel) {
        const QStringList tags = p15BindingTags(panel);
        check(tags.contains(QStringLiteral("boiler.temp")),
              "P19-LOC: P15 bindingList shows page-b/dup/boiler.temp (OLD: empty/page-a projection)");
        check(!tags.contains(QStringLiteral("pump.current")),
              "P19-LOC: same-ID page-a binding NOT leaked into P15");
    }
    check(root->property("selectedObjectId").toString() == QStringLiteral("dup"),
          "P19-LOC: located object id retained");
}

// 反例 B：改源 / 解绑后未保存重新校验立即消除错误；保存重开不复活；A 页不变。
static void testP19UnsavedFixClearsError(QObject* root, const QString& path)
{
    // 案例 1：P15 把悬空源改为存在的 tank.level（未保存）。
    QObject* panel = prepareP19IssueOnP15(root, path, 1);
    check(panel != nullptr, "P19-FIX(modify): located to real P15");
    if (!panel) return;
    root->setProperty("selectedObjectId", QStringLiteral("dup"));
    panel->setProperty("bindingProperty", QStringLiteral("value"));
    panel->setProperty("bindingTag", QStringLiteral("tank.level"));
    QObject* apply = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    check(apply != nullptr, "P19-FIX(modify): real P15 apply button found");
    if (apply) clickQmlButton(apply);
    QTest::qWait(80);
    const QStringList tags1 = p15BindingTags(panel);
    check(tags1.contains(QStringLiteral("tank.level")) && !tags1.contains(QStringLiteral("boiler.temp")),
          "P19-FIX(modify): P15 list shows tank.level after real commitBinding");
    QVariant v1;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, v1));
    check(!hasDangling(v1.toList(), QStringLiteral("page-b"), QStringLiteral("dup"), QStringLiteral("boiler.temp")),
          "P19-FIX(modify): UNSAVED source change clears dangling error immediately (OLD: ghost error)");
    check(saveActivePage(root), "P19-FIX(modify): save succeeded");
    QTest::qWait(80);
    reopenProject(root, path);
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QVariant v2;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, v2));
    check(!hasDangling(v2.toList(), QStringLiteral("page-b"), QStringLiteral("dup"), QStringLiteral("boiler.temp")),
          "P19-FIX(modify): no revival after save+reopen");
    bool docOk = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &docOk);
    check(docOk, "P19-FIX(modify): disk parsed");
    check(canonicalBindingModel(findCanonicalItemOnPage(doc, QStringLiteral("page-b"), QStringLiteral("dup")),
                                QStringLiteral("value")).value(QStringLiteral("sourceRef")).toString()
              == QStringLiteral("tank.level"),
          "P19-FIX(modify): page-b/dup changed to tank.level on disk");
    check(canonicalBindingModel(findCanonicalItemOnPage(doc, QStringLiteral("page-a"), QStringLiteral("dup")),
                                QStringLiteral("value")).value(QStringLiteral("sourceRef")).toString()
              == QStringLiteral("pump.current"),
          "P19-FIX(modify): page-a/dup binding unchanged (same id isolation)");

    // 案例 2：重建原始场景，P15 显式解除 value 绑定（未保存）。
    writeP19SameNameScenario(path);
    QObject* panel2 = prepareP19IssueOnP15(root, path, 1);
    check(panel2 != nullptr, "P19-FIX(unbind): located to real P15");
    if (!panel2) return;
    root->setProperty("selectedObjectId", QStringLiteral("dup"));
    QMetaObject::invokeMethod(panel2, "removeBinding",
                              Q_ARG(QVariant, QVariant(QStringLiteral("value"))));
    QTest::qWait(80);
    check(!p15BindingTags(panel2).contains(QStringLiteral("boiler.temp")),
          "P19-FIX(unbind): P15 list cleared by real removeBinding");
    QVariant v3;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, v3));
    check(!hasDangling(v3.toList(), QStringLiteral("page-b"), QStringLiteral("dup"), QStringLiteral("boiler.temp")),
          "P19-FIX(unbind): UNSAVED unbind clears dangling error immediately (OLD: ghost error)");
    check(saveActivePage(root), "P19-FIX(unbind): save succeeded");
    QTest::qWait(80);
    reopenProject(root, path);
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QVariant v4;
    QMetaObject::invokeMethod(root, "runValidation", Q_RETURN_ARG(QVariant, v4));
    check(!hasDangling(v4.toList(), QStringLiteral("page-b"), QStringLiteral("dup"), QStringLiteral("boiler.temp")),
          "P19-FIX(unbind): no revival after save+reopen");
    bool docOk2 = false;
    const QJsonObject doc2 = readCanonicalFromDisk(path, &docOk2);
    check(docOk2, "P19-FIX(unbind): disk parsed");
    const QString bRef = canonicalBindingModel(
        findCanonicalItemOnPage(doc2, QStringLiteral("page-b"), QStringLiteral("dup")),
        QStringLiteral("value")).value(QStringLiteral("sourceRef")).toString();
    check(bRef != QStringLiteral("boiler.temp"),
          "P19-FIX(unbind): page-b/dup no longer binds boiler.temp on disk");
    check(canonicalBindingModel(findCanonicalItemOnPage(doc2, QStringLiteral("page-a"), QStringLiteral("dup")),
                                QStringLiteral("value")).value(QStringLiteral("sourceRef")).toString()
              == QStringLiteral("pump.current"),
          "P19-FIX(unbind): page-a/dup binding unchanged (same id isolation)");
    resetP19Env(root);
}

// 反例一：编辑 page1 → 经 commitProject（P15 激活路径，重合并全部页面）→ 重开，
// page2（未访问）的 Binding 之 id / sourceRef / options / 未知字段必须原样不变。
static void testCrossPageBindingFidelity(QObject* root, const QString& path)
{
    check(QFile::exists(path), "XPG: two-page scenario written");
    if (!reopenProject(root, path)) { check(false, "XPG: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // 编辑 page1：给 page1-widget 新增一个 tp（P11 新增），触发跨页保存。
    root->setProperty("selectedObjectId", QStringLiteral("page1-widget"));
    bind(root, QStringLiteral("page1-widget"), QStringLiteral("p1.extra"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 切到 P15 并以 commitProject 直接保存：该路径重合并全部 _loadedPages，
    // 未访问页面的既有 binding 不得被误判为解绑。
    root->setProperty("currentPage", QStringLiteral("P15"));
    QTest::qWait(20);
    QVariant r;
    QMetaObject::invokeMethod(root, "commitProject",
        Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant(path)));
    check(r.toBool(), "XPG: commitProject save succeeded");
    QTest::qWait(60);
    // 重开并审计 page2 保真度。
    check(reopenProject(root, path), "XPG: reopen after commit succeeded");
    QTest::qWait(60);
    bool ok = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &ok);
    check(ok, "XPG: reopened document parsed");
    const QJsonObject it = findCanonicalItem(doc, QStringLiteral("page2-widget"));
    check(!it.isEmpty(), "XPG: page2-widget present after reopen");
    const QJsonObject bm = canonicalBindingModel(it, QStringLiteral("value"));
    check(!bm.isEmpty(), "XPG: page2 binding NOT dropped by cross-page save");
    check(bm.value(QStringLiteral("id")).toString() == QStringLiteral("bm.p2.value"),
          "XPG: page2 binding stable id unchanged");
    check(bm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.tag"),
          "XPG: page2 binding sourceRef unchanged");
    const QJsonObject opts = bm.value(QStringLiteral("options")).toObject();
    check(opts.value(QStringLiteral("valueType")).toString() == QStringLiteral("double"),
          "XPG: page2 binding valueType unchanged");
    check(opts.value(QStringLiteral("fallback")).isDouble() && opts.value(QStringLiteral("fallback")).toDouble() == 2.0,
          "XPG: page2 binding fallback preserved as JSON number 2.0");
    check(it.contains(QStringLiteral("x-review-opaque")) && it.value(QStringLiteral("x-review-opaque")).toString() == QStringLiteral("keep-item"),
          "XPG: page2 unknown item field preserved");
    check(doc.value(QStringLiteral("extensions")).toObject().value(QStringLiteral("x-review-opaque")).toString() == QStringLiteral("keep-root"),
          "XPG: root unknown extension preserved");
}

// 单页 + 一个可继承资产卡（fromAssetCatalog=true）；其类型默认绑定 value<-pressure。
// 用于验证 P11 新增一个「无类型默认」的 tp 后，同会话解绑不得复活，且资产回退语义不退化。
static void writeP11AddScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("e5f6a7b8-0000-4000-8000-000000000020");
    meta[QStringLiteral("name")] = QStringLiteral("P11 新增解绑工程");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("e5f6a7b8-0000-4000-8000-000000000021");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-04T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("p11 add unbinds no-revive");
    doc[QStringLiteral("revision")] = rev;

    auto model = [](const QString& id, const QString& src, const QString& tpName,
                    const QJsonValue& fallback, const QString& valueType) {
        QJsonObject m;
        m[QStringLiteral("id")] = id;
        m[QStringLiteral("sourceType")] = QStringLiteral("tag");
        m[QStringLiteral("sourceRef")] = src;
        m[QStringLiteral("sourcePath")] = QStringLiteral("value");
        m[QStringLiteral("targetProperty")] = tpName;
        m[QStringLiteral("enabled")] = true;
        m[QStringLiteral("transformExpression")] = QStringLiteral("");
        QJsonObject opts;
        opts[QStringLiteral("fallback")] = fallback;
        opts[QStringLiteral("valueType")] = valueType;
        m[QStringLiteral("options")] = opts;
        return m;
    };
    auto card = [&](const QString& id, const QJsonArray& bms, const QJsonArray& bindings) {
        QJsonObject it;
        it[QStringLiteral("id")] = id;
        it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("label")] = id;
        it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
        it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
        QJsonObject props; props[QStringLiteral("title")] = id;
        it[QStringLiteral("properties")] = props;
        it[QStringLiteral("assetId")] = QStringLiteral("component.industrial.metric-card");
        it[QStringLiteral("componentType")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("fromAssetCatalog")] = true;
        it[QStringLiteral("inherit")] = true;
        it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("bindingModels")] = bms;
        it[QStringLiteral("bindings")] = bindings;
        return it;
    };

    // 类型默认绑定 value<-pressure（double）。用于验证解绑后回退语义不退化。
    QJsonArray bms;
    bms << model(QStringLiteral("bm.pressure"), QStringLiteral("pressure"), QStringLiteral("value"), 5.0, QStringLiteral("double"));
    QJsonArray bindings;
    bindings << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")},
                            {QStringLiteral("sourceRef"), QStringLiteral("pressure")},
                            {QStringLiteral("sourcePath"), QStringLiteral("value")}};
    QJsonArray items; items << card(QStringLiteral("p11-card"), bms, bindings);
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("page-p11");
    page[QStringLiteral("title")] = QStringLiteral("P11 页");
    page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
    QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220");
    page[QStringLiteral("background")] = bg;
    page[QStringLiteral("items")] = items;
    QJsonArray pages; pages << page;
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-p11");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// 反例二：P11 新增 Binding → 保存 → P15 解绑 → 保存 → 重开，绑定不得复活；
// 既有资产继承回退语义不得退化。
static void testP11AddThenP15UnbindNoRevive(QObject* root, const QString& path)
{
    check(QFile::exists(path), "P11N: scenario written");
    if (!reopenProject(root, path)) { check(false, "P11N: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // P11 新增一个「无类型默认」的 tp（extra），模拟在画布上新增 Binding。
    root->setProperty("selectedObjectId", QStringLiteral("p11-card"));
    bind(root, QStringLiteral("p11-card"), QStringLiteral("extra.src"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 第一次保存（P11 激活 → 经画布同步到 _loadedPages）。
    check(saveActivePage(root), "P11N: first save (P11 add) succeeded");
    QTest::qWait(60);
    // P15 解绑：移除 extra。
    root->setProperty("currentPage", QStringLiteral("P15"));
    QTest::qWait(20);
    unbind(root, QStringLiteral("p11-card"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 第二次保存（P15 激活 → commitProject，重合并 _loadedPages）。
    check(saveActivePage(root), "P11N: second save (P15 unbind) succeeded");
    QTest::qWait(60);
    // 重开核对：extra 不得复活；既有 value<-pressure 类型默认回退语义保持。
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &ok);
    check(ok, "P11N: reopened document parsed");
    const QJsonObject it = findCanonicalItem(doc, QStringLiteral("p11-card"));
    check(!it.isEmpty(), "P11N: p11-card present after reopen");
    const QJsonObject extraBm = canonicalBindingModel(it, QStringLiteral("extra"));
    check(extraBm.isEmpty(), "P11N: P11-added binding NOT revived after P15 unbind + reopen");
    const QJsonObject valBm = canonicalBindingModel(it, QStringLiteral("value"));
    check(!valBm.isEmpty(), "P11N: canonical value binding still present after reopen");
    check(valBm.value(QStringLiteral("id")).toString() == QStringLiteral("bm.pressure"),
          "P11N: inherited binding stable id preserved");
    check(valBm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")
              && valBm.value(QStringLiteral("options")).toObject().value(QStringLiteral("valueType")).toString() == QStringLiteral("double"),
          "P11N: inherited binding sourceRef/valueType preserved (rollback semantics intact)");
}

// 任务一红→绿反例（函数级，原生数组精确复现审查点触发条件）：编辑投影未初始化(u0===undefined)
// 且 item.bindings 为原生数组时，旧版会以 persisted bindings 反推 unbind 集合，把既有绑定丢弃；
// 新版在 u0===undefined 时原样保留持久化绑定（含 id/sourceRef/options/未知字段）。
static void testCrossPageBindingFidelityMerge(QObject* root)
{
    const QString baseJson = QStringLiteral("[{\"id\":\"bm.p2.value\",\"targetProperty\":\"value\","
        "\"sourceRef\":\"p2.tag\",\"options\":{\"valueType\":\"double\",\"fallback\":2.0},"
        "\"x-review-opaque\":\"keep-item\"}]");
    const QString obJson = QStringLiteral("{}");   // 无该对象条目 → u0===undefined（编辑投影未初始化）
    const QString bindingsJson = QStringLiteral("[{\"targetProperty\":\"value\",\"sourceRef\":\"p2.tag\"}]");
    QVariant res;
    const bool called = QMetaObject::invokeMethod(root, "mergeBindingsForSaveWithBindingsFromJson",
        Q_RETURN_ARG(QVariant, res),
        Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(obJson)), Q_ARG(QVariant, QVariant(bindingsJson)));
    check(called, "XPG-MERGE: helper invoked");
    const QJsonArray arr = QJsonDocument::fromJson(res.toString().toUtf8()).array();
    check(!arr.isEmpty(), "XPG-MERGE: persisted binding NOT dropped when projection uninitialized (old version FAILS here)");
    bool found = false;
    for (const QJsonValue& v : arr) {
        const QJsonObject m = v.toObject();
        if (m.value(QStringLiteral("id")).toString() == QStringLiteral("bm.p2.value")) {
            found = true;
            check(m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.tag"), "XPG-MERGE: sourceRef preserved");
            check(m.value(QStringLiteral("options")).toObject().value(QStringLiteral("valueType")).toString() == QStringLiteral("double"),
                  "XPG-MERGE: valueType preserved");
            check(m.contains(QStringLiteral("x-review-opaque")), "XPG-MERGE: unknown extension preserved");
        }
    }
    check(found, "XPG-MERGE: bm.p2.value present in merged result");
}

// 单页 + 一个可继承资产卡（fromAssetCatalog=true，value<-pressure）；用于 P15 独立新增反例。
// metadata.id / revisionId 必须为合法 RFC9562 UUIDv4 CanonicalId，否则 saveProject 在 pre-commit 校验失败。
static void writeP15AddScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("f1a2b3c4-0000-4000-8000-000000000030");
    meta[QStringLiteral("name")] = QStringLiteral("P15 独立新增工程");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("f1a2b3c4-0000-4000-8000-000000000031");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-05T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("p15 independent add");
    doc[QStringLiteral("revision")] = rev;

    auto model = [](const QString& id, const QString& src, const QString& tpName,
                    const QJsonValue& fallback, const QString& valueType) {
        QJsonObject m;
        m[QStringLiteral("id")] = id;
        m[QStringLiteral("sourceType")] = QStringLiteral("tag");
        m[QStringLiteral("sourceRef")] = src;
        m[QStringLiteral("sourcePath")] = QStringLiteral("value");
        m[QStringLiteral("targetProperty")] = tpName;
        m[QStringLiteral("enabled")] = true;
        m[QStringLiteral("transformExpression")] = QStringLiteral("");
        QJsonObject opts;
        opts[QStringLiteral("fallback")] = fallback;
        opts[QStringLiteral("valueType")] = valueType;
        m[QStringLiteral("options")] = opts;
        return m;
    };
    auto card = [&](const QString& id, const QJsonArray& bms, const QJsonArray& bindings) {
        QJsonObject it;
        it[QStringLiteral("id")] = id;
        it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("label")] = id;
        it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
        it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
        QJsonObject props; props[QStringLiteral("title")] = id;
        it[QStringLiteral("properties")] = props;
        it[QStringLiteral("assetId")] = QStringLiteral("component.industrial.metric-card");
        it[QStringLiteral("componentType")] = QStringLiteral("IndustrialMetricCard");
        it[QStringLiteral("fromAssetCatalog")] = true;
        it[QStringLiteral("inherit")] = true;
        it[QStringLiteral("sourceVersion")] = QStringLiteral("0.1.0");
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/IndustrialMetricCardPreview.qml");
        it[QStringLiteral("bindingModels")] = bms;
        it[QStringLiteral("bindings")] = bindings;
        return it;
    };
    QJsonArray bms;
    bms << model(QStringLiteral("bm.pressure"), QStringLiteral("pressure"), QStringLiteral("value"), 5.0, QStringLiteral("double"));
    QJsonArray bindings;
    bindings << QJsonObject{{QStringLiteral("targetProperty"), QStringLiteral("value")},
                            {QStringLiteral("sourceRef"), QStringLiteral("pressure")},
                            {QStringLiteral("sourcePath"), QStringLiteral("value")}};
    QJsonArray items; items << card(QStringLiteral("p15-card"), bms, bindings);
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("page-p15");
    page[QStringLiteral("title")] = QStringLiteral("P15 页");
    page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
    QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220");
    page[QStringLiteral("background")] = bg;
    page[QStringLiteral("items")] = items;
    QJsonArray pages; pages << page;
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-p15");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// 任务二反例（真实工作区切换卸载 P11 画布）：进入 P11 并载入画布 → 真实切到 P15（Loader 销毁 P11 画布）
// → 以 P15 路径独立新增 Binding → 保存 → 同会话 P15 解绑 → 再保存 → 重开。
// 重点：切到 P15 后画布被真实销毁（pageHost.item 不再是画布 widget，无 canvasWidgets），
// bindTagToSelectedObject 的 Fix C 走 _loadedPages 缓存分支；该分支须正确处理 Qt 嵌套 QVariantList 的
// array-like 结构（旧版 Array.isArray 对 array-like 返回 false 会跳过项），把本次 tp 同步进 loadedBoundTps，
// 否则同会话解绑后该绑定会被误判复活。这是 reviewer 要求的「真实工作区切换卸载 P11 画布」反例，
// 直接验证 Qt 类数组缓存分支是否实际执行，而非仅模拟画布未激活态。
static void testP15IndependentAddThenUnbind(QObject* root, const QString& path)
{
    check(QFile::exists(path), "P15A: scenario written");
    if (!reopenProject(root, path)) { check(false, "P15A: open failed"); return; }
    QTest::qWait(60);
    // 真实工作区切换：进入 P11 并载入画布（_loadedPages 由画布 mapItems 初始化，items 为 Qt array-like）。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P11"))));
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // 真实工作区切换：切到 P15 —— Loader 销毁 P11 画布（pageHost.item 换成 P15 面板，无 canvasWidgets）。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(150);
    QObject* ph = root->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* after = ph ? ph->property("item").value<QObject*>() : nullptr;
    const bool canvasDestroyed = (after != nullptr)
        && after->property("canvasWidgets").value<QVariantList>().isEmpty();
    check(canvasDestroyed, "P15A: real workspace switch unloaded P11 canvas (pageHost.item no longer canvas widget)");
    // 以 P15 路径独立新增一个 tp（extra）：Fix C 走 _loadedPages 缓存分支（画布已真实销毁）。
    root->setProperty("selectedObjectId", QStringLiteral("p15-card"));
    bind(root, QStringLiteral("p15-card"), QStringLiteral("extra.src"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 核实 Qt 类数组缓存分支实际执行：绑定后 _loadedPages 中 p15-card 的 loadedBoundTps 必须包含 extra。
    // 旧版 Array.isArray(items[j].loadedBoundTps) 对 Qt array-like 返回 false → 跳过 → 不同步（红→绿）。
    QVariant p15ltVar;
    const bool gotLt = QMetaObject::invokeMethod(root, "loadedBoundTpsForItem",
        Q_RETURN_ARG(QVariant, p15ltVar), Q_ARG(QVariant, QVariant(QStringLiteral("p15-card"))));
    const QVariantList p15lt = (gotLt ? p15ltVar : QVariant()).toList();
    bool synced = false;
    for (const QVariant& t : p15lt) if (t.toString() == QStringLiteral("extra")) synced = true;
    check(synced, "P15A: Fix C _loadedPages array-like branch synced loadedBoundTps on real canvas-unload (old version FAILS)");
    // 第一次保存（P15 激活 → commitProject）。
    check(saveActivePage(root), "P15A: first save (P15 add) succeeded");
    QTest::qWait(60);
    // 同会话解绑 extra（P15）。
    unbind(root, QStringLiteral("p15-card"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 第二次保存（P15 激活 → commitProject）。
    check(saveActivePage(root), "P15A: second save (P15 unbind) succeeded");
    QTest::qWait(60);
    // 重开核对：extra 不得复活；既有 value<-pressure 类型默认回退语义保持。
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &ok);
    check(ok, "P15A: reopened document parsed");
    const QJsonObject it = findCanonicalItem(doc, QStringLiteral("p15-card"));
    check(!it.isEmpty(), "P15A: p15-card present after reopen");
    const QJsonObject extraBm = canonicalBindingModel(it, QStringLiteral("extra"));
    check(extraBm.isEmpty(), "P15A: P15-added binding NOT revived after unbind + reopen (reopen disk assertion)");
    const QJsonObject valBm = canonicalBindingModel(it, QStringLiteral("value"));
    check(!valBm.isEmpty(), "P15A: canonical value binding still present after reopen");
    check(valBm.value(QStringLiteral("id")).toString() == QStringLiteral("bm.pressure")
              && valBm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")
              && valBm.value(QStringLiteral("options")).toObject().value(QStringLiteral("valueType")).toString() == QStringLiteral("double"),
          "P15A: inherited value binding (rollback semantics) preserved");
}

// 任务一：未访问页面投影保真——commitProject 不得将未访问/未编辑对象保存成 bindings:[]；
// 须同时保留正式 bindingModels 与简单 bindings，且重新访问该页时 P15 可显示/编辑/解除原绑定。
static void testUnvisitedPageProjectionFidelity(QObject* root, const QString& path)
{
    check(QFile::exists(path), "UPPF: scenario written");
    if (!reopenProject(root, path)) { check(false, "UPPF: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // 编辑 page1（新增 extra），切 P15 以 commitProject 保存全部页面（含未访问的 page2）。
    root->setProperty("selectedObjectId", QStringLiteral("page1-widget"));
    bind(root, QStringLiteral("page1-widget"), QStringLiteral("p1.extra"), QStringLiteral("extra"));
    QTest::qWait(20);
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    QVariant r;
    QMetaObject::invokeMethod(root, "commitProject", Q_RETURN_ARG(QVariant, r), Q_ARG(QVariant, QVariant(path)));
    check(r.toBool(), "UPPF: commitProject save succeeded");
    QTest::qWait(60);
    // 重开审计 page2（未访问）：bindingModels 与简单 bindings 都必须原样保留，不得为 []。
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &ok);
    check(ok, "UPPF: reopened document parsed");
    const QJsonObject it = findCanonicalItem(doc, QStringLiteral("page2-widget"));
    check(!it.isEmpty(), "UPPF: page2-widget present after reopen");
    const QJsonObject bm = canonicalBindingModel(it, QStringLiteral("value"));
    check(!bm.isEmpty(), "UPPF: page2 binding NOT dropped by cross-page save");
    check(bm.value(QStringLiteral("id")).toString() == QStringLiteral("bm.p2.value"), "UPPF: page2 stable id unchanged");
    check(bm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.tag"), "UPPF: page2 sourceRef unchanged");
    // 简单 bindings 投影必须保留（不得被写成 []）。
    const QJsonArray simpleB = it.value(QStringLiteral("bindings")).toArray();
    check(!simpleB.isEmpty(), "UPPF: page2 simple bindings preserved (NOT empty [])");
    bool hasValue = false;
    for (const QJsonValue& v : simpleB) {
        const QJsonObject o = v.toObject();
        if (o.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                && o.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.tag")) hasValue = true;
    }
    check(hasValue, "UPPF: page2 simple bindings retains original value binding");
    check(it.contains(QStringLiteral("x-review-opaque")) && it.value(QStringLiteral("x-review-opaque")).toString() == QStringLiteral("keep-item"),
          "UPPF: page2 unknown item field preserved");
    // 重新访问 page2：切到 P11 画布并切到 page2 索引，验证 P15 可显示原绑定（objectBindings 被填充）。
    ensureCanvasLoaded(root);
    QObject* canvas = findCanvas(root);
    check(canvas != nullptr, "UPPF: canvas present for revisit");
    if (canvas) {
        QMetaObject::invokeMethod(canvas, "applyPageIndex", Q_ARG(QVariant, QVariant(1)));
        QTest::qWait(60);
    }
    const QVariant ob = root->property("objectBindings");
    const QVariantMap obMap = ob.toMap();
    const QVariantList p2binds = obMap.value(QStringLiteral("page2-widget")).toList();
    bool displayOk = false;
    for (const QVariant& v : p2binds) {
        const QVariantMap o = v.toMap();
        if (o.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                && o.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.tag")) displayOk = true;
    }
    check(displayOk, "UPPF: P15 displays original page2 binding after revisiting");
    // 编辑：经 P15 修改 value 的 sourceRef，保存重开后应持久化。
    root->setProperty("selectedObjectId", QStringLiteral("page2-widget"));
    bind(root, QStringLiteral("page2-widget"), QStringLiteral("p2.edited"), QStringLiteral("value"));
    QTest::qWait(20);
    check(saveActivePage(root), "UPPF: edit save succeeded");
    QTest::qWait(60);
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok2 = false;
    const QJsonObject doc2 = readCanonicalFromDisk(path, &ok2);
    const QJsonObject it2 = findCanonicalItem(doc2, QStringLiteral("page2-widget"));
    const QJsonObject bm2 = canonicalBindingModel(it2, QStringLiteral("value"));
    check(bm2.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.edited"), "UPPF: page2 binding edit persisted after reopen");
    // 解除原绑定：重新访问 page2 并解绑 value，保存重开后绑定应消失。
    root->setProperty("currentPage", QStringLiteral("P11"));
    QTest::qWait(30);
    ensureCanvasLoaded(root);
    QObject* canvas2 = findCanvas(root);
    if (canvas2) {
        QMetaObject::invokeMethod(canvas2, "applyPageIndex", Q_ARG(QVariant, QVariant(1)));
        QTest::qWait(60);
    }
    unbind(root, QStringLiteral("page2-widget"), QStringLiteral("value"));
    QTest::qWait(20);
    check(saveActivePage(root), "UPPF: unbind save succeeded");
    QTest::qWait(60);
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok3 = false;
    const QJsonObject doc3 = readCanonicalFromDisk(path, &ok3);
    const QJsonObject it3 = findCanonicalItem(doc3, QStringLiteral("page2-widget"));
    const QJsonObject bm3 = canonicalBindingModel(it3, QStringLiteral("value"));
    check(bm3.isEmpty(), "UPPF: page2 binding removed after unbind + reopen (P15解除原绑定)");
}

int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);

    const QString hyPath = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/pump-station-monitoring-canonical.hy");
    // #3073 R2 质量门：独立 QTemporaryDir，避免固定共享临时路径掩盖失败/串扰。
    QTemporaryDir testDir;
    check(testDir.isValid(), "R2-QA: isolated QTemporaryDir created");
    const QString tmpPath = testDir.filePath(QStringLiteral("binding-lifecycle.hy"));
    const QString assetPath = testDir.filePath(QStringLiteral("asset-inheritance.hy"));
    const QString pureAssetPath = testDir.filePath(QStringLiteral("asset-pure-inheritance.hy"));
    const QString typedPath = testDir.filePath(QStringLiteral("formal-value-types.hy"));
    const QString wfailDir = testDir.filePath(QStringLiteral("huayan_wfail"));
    // R3 反例 A 的独立事实源：直接复制原始 canonical 样例（含 double/bool/string 三类
    // 正式 options.valueType），不受后续 tmpPath 编辑影响。
    {
        QFile src(hyPath);
        QFile dst(typedPath);
        check(src.open(QIODevice::ReadOnly) && dst.open(QIODevice::WriteOnly | QIODevice::Truncate)
                  && dst.write(src.readAll()) > 0,
              "R3-QA: independent formal-value-type .hy seeded from pristine sample");
    }

    // 以真实样例为基线预置 tmpPath，并注入契约内 extensions opaque 与项级未知扩展。
    // 注意：canonical 根级只允许 7 个 envelope，任意根键会被 fail-closed 拒绝；
    // 未知扩展必须走 namespaced extensions 槽（opaque-preserve 契约）。
    {
        bool seedOk = false;
        QJsonObject seed = readCanonicalFromDisk(hyPath, &seedOk);
        check(seedOk, "R2-QA: canonical sample .hy readable as JSON");
        QJsonObject ext;
        ext[QStringLiteral("review.opaque")] = QStringLiteral("keep-root");
        seed[QStringLiteral("extensions")] = ext;
        QJsonObject content = seed.value(QStringLiteral("content")).toObject();
        QJsonObject pres = content.value(QStringLiteral("presentation")).toObject();
        QJsonArray pages = pres.value(QStringLiteral("pages")).toArray();
        for (int i = 0; i < pages.size(); ++i) {
            QJsonObject pg = pages.at(i).toObject();
            QJsonArray items = pg.value(QStringLiteral("items")).toArray();
            for (int j = 0; j < items.size(); ++j) {
                QJsonObject it = items.at(j).toObject();
                it[QStringLiteral("x-review-opaque")] = QStringLiteral("keep-item");
                items[j] = it;
            }
            pg[QStringLiteral("items")] = items;
            pages[i] = pg;
        }
        pres[QStringLiteral("pages")] = pages;
        content[QStringLiteral("presentation")] = pres;
        seed[QStringLiteral("content")] = content;
        QFile sf(tmpPath);
        check(sf.open(QIODevice::WriteOnly | QIODevice::Truncate), "R2-QA: seeded temp .hy writable");
        sf.write(QJsonDocument(seed).toJson(QJsonDocument::Indented));
    }

    TestTagService tagService;
    g_tagService = &tagService;

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.rootContext()->setContextProperty(QStringLiteral("tagManager"), &tagService);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { check(false, "shell root did not load"); return 1; }
    QObject* root = engine.rootObjects().constFirst();
    if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
        check(false, "root not HyDesignerShell"); return 1;
    }

    // 载入现存 canonical 工程（metric-pressure 既有 bm.pressure，targetProperty="value"）。
    check(QFile::exists(hyPath), "canonical .hy exists");
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(hyPath)));
    QTest::qWait(60);
    ensureCanvasLoaded(root);

    {
        QObject* canvas = findCanvas(root);
        const QVariantMap w = findWidget(canvas, QStringLiteral("metric-pressure"));
        check(!w.isEmpty(), "loaded metric-pressure widget");
        // #6 修正前置断言：canonical 中既有绑定的 targetProperty 是 "value"（id 为 bm.pressure）。
        const QVariantList bms = w.value(QStringLiteral("bindingModels")).toList();
        check(hasBinding(bms, QStringLiteral("value"), QString()), "pre-existing binding targetProperty=value retained after load");
        check(hasBindingId(bms, QStringLiteral("value"), QStringLiteral("bm.pressure")), "pre-existing binding id=bm.pressure retained after load");
    }

    // 1) 新增绑定：motor.status → alarmState（独立 tp，避免覆盖既有 value 绑定）
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.status"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.status")),
              "P15 add: in-memory binding present (alarmState<-motor.status)");
        check(root->property("projectDirty").toBool(), "P15 add marks projectDirty");
        check(hasBinding(bms, QStringLiteral("value"), QString()), "P15 add: pre-existing value binding intact in memory");
    }
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.status")),
              "add->save->reopen: binding restored (alarmState<-motor.status)");
        check(hasBinding(bms, QStringLiteral("value"), QString()),
              "add->save->reopen: pre-existing value binding still present");
    }

    // 2) 修改 sourceRef：alarmState <- valve.position
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("valve.position"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("valve.position")),
              "modify->save->reopen: sourceRef updated (alarmState<-valve.position)");
        check(!hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.status")),
              "modify: old sourceRef gone");
    }

    // 3) 解除绑定：unbind alarmState
    unbind(root, QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(!hasBinding(bms, QStringLiteral("alarmState"), QString()),
              "unbind->save->reopen: binding NOT resurrected (alarmState absent)");
        check(hasBinding(bms, QStringLiteral("value"), QString()),
              "unbind: other binding (value) intact");
    }

    // 4) 停留在 P15 时主工具栏保存也能持久化（跨页保存，#5）
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("P15"))));
    QTest::qWait(120);
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("pump.temperature"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    check(root->property("projectDirty").toBool(), "P15 bind marks projectDirty while on P15");
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("pump.temperature")),
              "P15-stay save->reopen: binding from P15 persisted (alarmState<-pump.temperature)");
    }
    unbind(root, QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(!hasBinding(bms, QStringLiteral("alarmState"), QString()),
              "P15-stay unbind->reopen: still not resurrected");
    }

    // 5) 两个对象分别绑定同一 targetProperty（value），互不串台
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("tank.level"), QStringLiteral("value"));
    bind(root, QStringLiteral("metric-flow"), QStringLiteral("flow.rate"), QStringLiteral("value"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bmA = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        const QVariantList bmB = bindingsOf(canvas, QStringLiteral("metric-flow"));
        check(hasBinding(bmA, QStringLiteral("value"), QStringLiteral("tank.level")),
              "two-objects: metric-pressure value<-tank.level");
        check(hasBinding(bmB, QStringLiteral("value"), QStringLiteral("flow.rate")),
              "two-objects: metric-flow value<-flow.rate (no cross-talk)");
        check(!hasBinding(bmA, QStringLiteral("value"), QStringLiteral("flow.rate")),
              "two-objects negative: metric-pressure value not flow.rate");
        check(!hasBinding(bmB, QStringLiteral("value"), QStringLiteral("tank.level")),
              "two-objects negative: metric-flow value not tank.level");
    }

    // 6) 已有 BindingModel 稳定 id 保真（bm.pressure 跨保存不变）
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBindingId(bms, QStringLiteral("value"), QStringLiteral("bm.pressure")),
              "existing binding id preserved (bm.pressure) across save/reopen");
    }

    // 7) 写入失败保护：写入路径为目录时应失败，且不清除 dirty、不丢编辑
    {
        QDir().mkpath(wfailDir);
        bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.vibration"), QStringLiteral("alarmState"));
        QTest::qWait(20);
        const bool dirtyBefore = root->property("projectDirty").toBool();
        root->setProperty("projectSourcePath", wfailDir);   // 目录 → 保存失败
        root->setProperty("currentProjectFilePath", wfailDir);
        const bool saveOk = saveActivePage(root);
        QTest::qWait(80);
        check(!saveOk, "write-failure: saveActivePage returns false on unwritable path");
        check(root->property("projectDirty").toBool(), "write-failure: projectDirty preserved (not cleared on failure)");
        check(dirtyBefore, "write-failure: dirty was set by edit before failed save");
        // 恢复有效路径后再次保存应成功，且编辑被保留
        root->setProperty("projectSourcePath", tmpPath);
        root->setProperty("currentProjectFilePath", tmpPath);
        const bool saveOk2 = saveActivePage(root);
        QTest::qWait(80);
        check(saveOk2, "write-failure: recover save to valid path succeeds");
        QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(tmpPath)));
        QTest::qWait(60);
        ensureCanvasLoaded(root);
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.vibration")),
              "write-failure: edit preserved after recover save");
    }

    // 8) 连续保存幂等：再次保存同一编辑后重开仍保真
    {
        bind(root, QStringLiteral("metric-pressure"), QStringLiteral("motor.vibration"), QStringLiteral("alarmState"));
        QTest::qWait(20);
        saveAndReopen(root, tmpPath);   // 第一次保存+重开
        saveAndReopen(root, tmpPath);   // 连续第二次保存+重开
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("motor.vibration")),
              "consecutive-save: binding idempotent across repeated save/reopen");
    }

    // P0-2 内存态三情况（未修改/清空/设新值）验证
    testP02FallbackFidelity(root);

    // P0-4：同 tp 下类型默认 vs 用户实例 Binding 优先级
    testP04InheritancePriority(root);

    // P0-2 落盘往返：仅改 sourceRef 保留数值 fallback（真实保存→重开）
    {
        QVariantMap entry;
        entry[QStringLiteral("targetProperty")] = QStringLiteral("value");
        entry[QStringLiteral("sourceRef")] = QStringLiteral("motor.status");
        entry[QStringLiteral("fallbackValue")] = 12;   // 数值回退
        QVariantList list; list << entry;
        QVariantMap ob = root->property("objectBindings").toMap();
        ob[QStringLiteral("metric-pressure")] = list;
        root->setProperty("objectBindings", ob);
        // P15 仅改 sourceRef（不传 fallback → 保留）
        bind(root, QStringLiteral("metric-pressure"), QStringLiteral("tank.level"), QStringLiteral("value"));
        saveAndReopen(root, tmpPath);
        QObject* canvas = findCanvas(root);
        const QVariantList rbms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        bool rbSrc = false, rbFb = false;
        for (const QVariant& b : rbms) {
            QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")) {
                rbSrc = (m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("tank.level"));
                QVariant fb = m.value(QStringLiteral("options")).toMap().value(QStringLiteral("fallbackValue"));
                if (!fb.isValid()) fb = m.value(QStringLiteral("fallbackValue"));
                rbFb = fb.isValid() && (fb.toDouble() == 12.0)
                    && (fb.typeId() != QMetaType::QString);
            }
        }
        check(rbSrc, "P0-2(reopen): sourceRef persisted after save+reopen");
        check(rbFb, "P0-2(reopen): numeric fallbackValue (12) preserved after save+reopen");
    }

    // P0-1 / P0-3：工程身份保真（P15 commitProject 路径 + P11 画布路径）+ 内部字段不进入 canonical
    {
        // P0-1：工程身份保真（P15 commitProject 路径 + P11 画布路径）。
        // 不使用注入身份：验证修复后保存写出「当前已加载工程」的真实身份（修复前误用未定义的 root.projectId）。
        const QString curPid = root->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        // P15 路径：commitProject 用 currentProject 身份写出
        QVariant vret;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, vret), Q_ARG(QVariant, QVariant(tmpPath)));
        check(vret.toBool(), "P0-1: commitProject saved with currentProject identity");
        QTest::qWait(40);
        // P11 路径：主工具栏保存（当前停留在画布页）也写出正确身份
        saveActivePage(root);
        QTest::qWait(60);
        // #3073 R2 BLOCKER 2：旧版读取顶层 pages，正式 shape 是
        // content.presentation.pages，导致零扫描假 PASS。改为真实路径 + 非空守卫。
        bool docOk = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &docOk);
        check(docOk, "P0-1/3: saved .hy readable and parses as JSON");
        const QJsonObject meta = doc.value(QStringLiteral("metadata")).toObject();
        const QString savedPid = meta.value(QStringLiteral("id")).toString();
        check(!savedPid.isEmpty(), "P0-1: saved .hy metadata.id non-empty (fix: not lost via root.projectId/Name)");
        check(savedPid == curPid, "P0-1: saved projectId matches current project identity");
        const QString curName = root->property("currentProject").toMap().value(QStringLiteral("name")).toString();
        check(!curName.isEmpty() && meta.value(QStringLiteral("name")).toString() == curName,
              "P0-1: saved project name EXACTLY equals opened currentProject.name");
        const CanonicalAudit audit = auditCanonicalPages(doc);
        check(audit.pageCount > 0, "P0-3: content.presentation.pages non-empty (no zero-scan PASS)");
        check(audit.itemCount > 0, "P0-3: real items scanned > 0 (no zero-scan PASS)");
        check(audit.internalHits == 0,
              QStringLiteral("P0-3: no internal helper fields across %1 real canonical items").arg(audit.itemCount));
    }

    // ===== #3073 R2：云端 Owner Review 的三个功能/覆盖缺口 =====
    // 1) P15 真实控件提交路径 + 回退值类型保真
    testP15FallbackUserPaths(root, tmpPath);
    // 2) 真实 canonical 形状审计（before/after、修订与未知字段）
    testCanonicalDiskAudit(root, tmpPath);
    // 3) 真实资产实例：加载 → 预览 → 编辑 → 保存 → 重开 的继承优先级
    writeAssetScenario(assetPath);
    testAssetInheritanceEndToEnd(root, &controller, assetPath);

    // 质量门：缓存归属/就绪/路径守卫（fail-closed）。
    // 关键：所有反例都用【当前工程自己的真实路径 assetPath】，只扰动一个守卫变量。
    // 若用异工程的 tmpPath，会被 C++ 身份 fail-closed 兜底，删掉新守卫也照样 PASS（假反例）。
    {
        QObject* canvasAfter = findCanvas(root);
        check(canvasAfter != nullptr, "R2-QA: canvas available for cache-guard checks");
        const QString realOwner = root->property("_loadedPagesProjectId").toString();
        const QString curPid = root->property("currentProject").toMap()
            .value(QStringLiteral("projectId")).toString();
        check(!realOwner.isEmpty() && realOwner == curPid,
              "R2-QA: _loadedPagesProjectId established and matches current project");
        // 先证明「同一路径 + 全部守卫有效」确实能保存（反例的对照组）。
        QVariant baseline;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, baseline), Q_ARG(QVariant, QVariant(assetPath)));
        check(baseline.toBool(), "R2-QA(guard control): same-path save with valid guards SUCCEEDS");

        root->setProperty("_loadedPagesProjectId", QStringLiteral("foreign-project-A"));
        QVariant guardRet;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, guardRet), Q_ARG(QVariant, QVariant(assetPath)));
        check(!guardRet.toBool(), "R2-QA(guard A->B): foreign page cache rejected on same path");
        root->setProperty("_loadedPagesProjectId", QString());
        QVariant guardRet2;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, guardRet2), Q_ARG(QVariant, QVariant(assetPath)));
        check(!guardRet2.toBool(), "R2-QA(guard empty owner): empty cache ownership rejected on same path");
        root->setProperty("_loadedPagesProjectId", realOwner);
        root->setProperty("projectReady", false);
        QVariant guardRet3;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, guardRet3), Q_ARG(QVariant, QVariant(assetPath)));
        check(!guardRet3.toBool(), "R2-QA(guard not-ready): projectReady=false rejected on same path");
        root->setProperty("projectReady", true);
        // 路径归属守卫：把当前工程页面缓存写到一个全新的异路径文件，必须拒绝。
        const QString foreignPath = testDir.filePath(QStringLiteral("foreign-new-file.hy"));
        QVariant guardRet5;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, guardRet5), Q_ARG(QVariant, QVariant(foreignPath)));
        check(!guardRet5.toBool(), "R2-QA(guard foreign path): writing to a foreign new path rejected");
        check(!QFile::exists(foreignPath), "R2-QA(guard foreign path): no stray file created");
        // 空 ownerPath 也不得 fail-open：清空后任意路径都必须被拒绝。
        root->setProperty("currentProjectFilePath", QString());
        QVariant guardRet6;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, guardRet6), Q_ARG(QVariant, QVariant(assetPath)));
        check(!guardRet6.toBool(), "R2-QA(guard empty ownerPath): empty currentProjectFilePath rejected");
        root->setProperty("currentProjectFilePath", assetPath);
        QVariant guardRet4;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, guardRet4), Q_ARG(QVariant, QVariant(assetPath)));
        check(guardRet4.toBool(), "R2-QA(guard restored): valid owner + ready can save again");
    }

    // ===== #3073 R3：云端 Owner 审查决定的两个剩余反例 =====
    // A) 正式 valueType 与下拉类型一致性（真实 P15 控件 → 保存 → 磁盘 → 重开）。
    testFormalValueTypeConsistency(root, typedPath);
    // A') 绕过 UI 的 QML 保存层守卫独立反例（直接注入矛盾 valueType/fallback 对）。
    testQmlMergeTypeGuard(root);
    // B) 纯继承资产：解除覆盖后即时态与重开态一致（独立工程，不扰动 R2 场景）。
    writePureInheritanceScenario(pureAssetPath);
    testAssetUnbindOverrideConsistency(root, pureAssetPath);
    // #3073 合并前数据安全整改：两个独立反例（旧版失败 / 新版通过）。
    const QString twoPagePath = testDir.filePath(QStringLiteral("xpg-twopage.hy"));
    writeTwoPageScenario(twoPagePath);
    testCrossPageBindingFidelity(root, twoPagePath);
    const QString p11AddPath = testDir.filePath(QStringLiteral("p11-add-unbind.hy"));
    writeP11AddScenario(p11AddPath);
    testP11AddThenP15UnbindNoRevive(root, p11AddPath);
    // #3073 任务一红→绿：函数级精确复现审查点触发条件（原生 persisted bindings + 未初始化投影）。
    testCrossPageBindingFidelityMerge(root);
    // #3073 最新整改（未访问页投影保真 + P15 独立新增，红→绿）。
    const QString uppfPath = testDir.filePath(QStringLiteral("uppf-twopage.hy"));
    writeTwoPageScenario(uppfPath);
    testUnvisitedPageProjectionFidelity(root, uppfPath);
    const QString p15AddPath = testDir.filePath(QStringLiteral("p15-add-unbind.hy"));
    writeP15AddScenario(p15AddPath);
    testP15IndependentAddThenUnbind(root, p15AddPath);
    // #1177 P19 多页 Binding 校验与定位：未访问页悬空绑定检出 + 真实 ITagService 权威 + 页面感知定位。
    const QString p19Path = testDir.filePath(QStringLiteral("p19-multpage.hy"));
    writeP19Scenario(p19Path);
    testP19MultiPageMissingSource(root, p19Path);
    // P19 同名 id 跨页定位：对象 "dup" 在 page-a/page-b 同名，page-b/dup 悬空 → 定位须切到 page-b（不误定位 page-a）。
    const QString p19SamePath = testDir.filePath(QStringLiteral("p19-samename.hy"));
    writeP19SameNameScenario(p19SamePath);
    testP19SameNameLocation(root, p19SamePath);
    // #1177 P19 云端复核两项用户闭环反例：真实画布/P15 定位 + 未保存修复即时消除错误。
    writeP19SameNameScenario(p19SamePath);
    testP19LocateRealCanvasAndP15(root, p19SamePath);
    writeP19SameNameScenario(p19SamePath);
    testP19UnsavedFixClearsError(root, p19SamePath);

    if (g_failures == 0)
        std::printf("BINDING-LIFECYCLE PASS\n");
    else
        std::printf("BINDING-LIFECYCLE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}

#include "binding_lifecycle_main.moc"
