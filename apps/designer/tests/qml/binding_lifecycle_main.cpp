// #1177 bindings Binding 生命周期回归：以生产 ProjectDocumentController 与真实画布验证
// 新增/修改/解除的落盘与重开、跨页保存、类型保真、资产继承优先级与缓存归属守卫。
//
// 设计意图：断言集中在「磁盘 canonical 事实」而非内存态，避免内存投影变化造成假 PASS；
// 每个反例都使用当前工程自身的真实路径，避免被 fail-closed 身份检查兜底掩盖。
//
// 证据边界：offscreen headless、同一进程内重新打开；不等价真实桌面 GUI、跨进程退出重启、
// 非实现者试用或真实设备运行。断言通过只证明上述范围内的工程事实。
#include <QCoreApplication>
#include <QCryptographicHash>
#include <QJSValue>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QQuickItem>
#include <QImage>
#include <QClipboard>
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
#include <QSet>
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
// 确保 canvas 激活且画布真正载入（重开 / 停留 bindings 后画布可能未激活、canvasWidgets 为空）。
// 仿 engineering_helpers.h::openAndLoad + canvasItem：activatePage("canvas") → ensureCanvasLoaded →
// 循环等待 canvasWidgets 非空（最长 ~4s），消除「列表空」假阳性。
void ensureCanvasLoaded(QObject* root)
{
    if (!root) return;
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    for (int i = 0; i < 80; ++i) {
        QMetaObject::invokeMethod(root, "ensureCanvasLoaded");
        QTest::qWait(50);
        QCoreApplication::processEvents();
        QObject* c = findCanvas(root);
        if (c && !c->property("canvasWidgets").value<QVariantList>().isEmpty()) return;
    }
}
// Explicit binding-editor navigation follows the same stable target command
// as the actual canvas inspector. A bare collection navigation is not a selection.
bool openBindingForWidget(QObject* root, const QString& id)
{
    ensureCanvasLoaded(root);
    QVariant selected, opened;
    const bool selectOk = QMetaObject::invokeMethod(root, "selectWidgetById",
        Q_RETURN_ARG(QVariant, selected), Q_ARG(QVariant, QVariant(id))) && selected.toBool();
    if (!selectOk) return false;
    const bool openOk = QMetaObject::invokeMethod(root, "openCanvasBindingEditor",
        Q_RETURN_ARG(QVariant, opened), Q_ARG(QVariant, QVariant(id))) && opened.toBool();
    QTest::qWait(120);
    return openOk;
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
QVariant bindingIdentity(QObject* root, const QString& id)
{
    QVariant result;
    QMetaObject::invokeMethod(root, "bindingIdentityForWidget",
        Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, QVariant(id)));
    return result;
}
void bind(QObject* root, const QString& oid, const QString& srcRef, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    // #1177 P0-2：传入 4 个参数，第 4 个为 undefined（未修改 fallback），使 bindTagToSelectedObject
    // 保留既有数值 fallback，不写入空字符串覆盖。
    QMetaObject::invokeMethod(root, "bindTagToWidget",
        Q_ARG(QVariant, bindingIdentity(root, oid)),
        Q_ARG(QVariant, QVariant(srcRef)),
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant()));
}
void unbind(QObject* root, const QString& oid, const QString& tp)
{
    root->setProperty("selectedObjectId", oid);
    QMetaObject::invokeMethod(root, "unbindTagFromWidget",
        Q_ARG(QVariant, bindingIdentity(root, oid)),
        Q_ARG(QVariant, QVariant(tp)));
}

// P0-2：从 bindings 实际编辑路径（bindTagToSelectedObject）验证「仅改 sourceRef 保留数值 fallback」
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
    QMetaObject::invokeMethod(root, "bindTagToWidget",
        Q_ARG(QVariant, bindingIdentity(root, "metric-pressure")),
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
    QMetaObject::invokeMethod(root, "bindTagToWidget",
        Q_ARG(QVariant, bindingIdentity(root, "metric-pressure")),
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
    QMetaObject::invokeMethod(root, "bindTagToWidget",
        Q_ARG(QVariant, bindingIdentity(root, "metric-pressure")),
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

// 绑定写入现在要求 sourceRef 必须是当前工程的真实点位（fail-closed）。
// 历史夹具使用这些稳定点位名作为测试输入，必须在 canonical data.tags 中显式存在；
// 这是补真实工程事实，不是放宽产品绑定规则。
void ensureBindingTestTags(QJsonObject &seed)
{
    static const char* names[] = {
        "motor.status", "motor.vibration", "valve.position", "pump.temperature", "tank.level", "flow.rate",
        "extra.src", "p1.extra", "p2.edited", "pump.current", "p1.tag", "p2.tag",
        "user.edit.tag", "frozen.tag", "instance.tag", "preview.tag", "quality.tag",
        "user.override.tag", "bm.pressure"
    };
    QJsonObject content = seed.value(QStringLiteral("content")).toObject();
    QJsonObject data = content.value(QStringLiteral("data")).toObject();
    QJsonArray tags = data.value(QStringLiteral("tags")).toArray();
    QSet<QString> existing;
    for (const QJsonValue &v : tags)
        existing.insert(v.toObject().value(QStringLiteral("name")).toString());
    for (const char* name : names) {
        if (existing.contains(QString::fromLatin1(name))) continue;
        QJsonObject tag;
        tag[QStringLiteral("name")] = QString::fromLatin1(name);
        tag[QStringLiteral("dataType")] = QStringLiteral("double");
        tag[QStringLiteral("value")] = 0.0;
        tag[QStringLiteral("unit")] = QStringLiteral("");
        tags.append(tag);
    }
    data[QStringLiteral("tags")] = tags;
    content[QStringLiteral("data")] = data;
    seed[QStringLiteral("content")] = content;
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

QJsonObject canonicalBindingModel(const QJsonObject& item, const QString& tp)
{
    for (const QJsonValue& v : item.value(QStringLiteral("bindingModels")).toArray()) {
        const QJsonObject m = v.toObject();
        if (m.value(QStringLiteral("targetProperty")).toString() == tp) return m;
    }
    return QJsonObject();
}

// 在 objectBindings 中预置一条用户绑定投影（用于 bindings 编辑前的基线）。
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

// bindings 面板经 Loader 异步实例化；找到含真实控件的面板对象。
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
    bool stageA = false;
    for (const QJsonValue& v : out1) {
        const QJsonObject m = v.toObject();
        if (m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value")
                && m[QStringLiteral("sourceRef")].toString() == QStringLiteral("instance.tag")
                && m[QStringLiteral("id")].toString() == QStringLiteral("inst"))
            stageA = true;
    }
    check(stageA, "P0-4(A): 同 tp 下实例绑定优先于类型默认（无用户编辑时实例胜出）");

    // 情况 2：用户实例编辑 → 用户编辑覆盖实例。
    const QString obJson = QStringLiteral(
        "{\"obj-p4\":[{\"targetProperty\":\"value\",\"sourceRef\":\"user.edit.tag\"}]}");
    QVariant res2;
    QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
        Q_RETURN_ARG(QVariant, res2),
        Q_ARG(QVariant, QVariant(baseJson)), Q_ARG(QVariant, QVariant(obJson)));
    const QJsonArray out2 = QJsonDocument::fromJson(res2.toString().toUtf8()).array();
    bool stageB = false;
    for (const QJsonValue& v : out2) {
        const QJsonObject m = v.toObject();
        if (m[QStringLiteral("targetProperty")].toString() == QStringLiteral("value")
                && m[QStringLiteral("sourceRef")].toString() == QStringLiteral("user.edit.tag"))
            stageB = true;
    }
    check(stageB, "P0-4(B): 同 tp 下用户实例编辑优先于类型默认/实例基线");
}

// ============================================================================
// #3073 R2 BLOCKER 1：经 bindings 真实控件提交路径验证「未修改 / 主动清空 / 输入新值」
// 与回退值正式数据类型（number / bool / string / 零值 / 非法输入）的落盘保真。
// 不再直接调用 Shell 的 bindTagToSelectedObject；一律设置真实 TextField.text、
// 点击真实 Button.clicked，走 HyBindingsActionsPanel.commitBinding()。
// ============================================================================
void testP15FallbackUserPaths(QObject* root, const QString& tmpPath)
{
    check(openBindingForWidget(root, QStringLiteral("metric-pressure")), "explicit canvas binding target opened");
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "R2-bindings: real bindings panel instantiated (not a stub)");
    if (!panel) return;
    QObject* field = panel->findChild<QObject*>(QStringLiteral("bindingFallbackField"));
    QObject* apply = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    QObject* clearFb = panel->findChild<QObject*>(QStringLiteral("clearFallbackButton"));
    QObject* typeCombo = panel->findChild<QObject*>(QStringLiteral("bindingFallbackTypeCombo"));
    check(field && apply && clearFb && typeCombo,
          "R2-bindings: real fallback field / apply button / clear button / type combo found");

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
              "R2-bindings(回填): real TextField text is backfilled by loadBindingIntoEditor");
        QObject* spField = panel->findChild<QObject*>(QStringLiteral("bindingSourcePathField"));
        check(spField && spField->property("text").toString() == QStringLiteral("value"),
              "R2-bindings(回填): real SourcePath TextField text is backfilled");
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
    check(submitViaUi(), "R2-bindings(未修改): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.toDouble() == 12.0 && fb.typeId() != QMetaType::QString,
              "R2-bindings(未修改): numeric fallback 12 preserved with JSON number type");
        check(sourceRefOf() == QStringLiteral("pump.current"),
              "R2-bindings(未修改): sourceRef changed by real commitBinding (no no-op PASS)");
    }

    // 场景 2：主动清空 —— 点击真实「清空默认值」按钮 → 明确写入空串。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    check(clickQmlButton(clearFb), "R2-bindings(主动清空): clear-fallback button clicked");
    check(panel->property("bindingFallbackEditState").toInt() == 1,
          "R2-bindings(主动清空): UI state = explicit clear, distinct from unmodified");
    check(submitViaUi(), "R2-bindings(主动清空): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString().isEmpty(),
              "R2-bindings(主动清空): fallback explicitly cleared to empty string");
    }

    // 场景 3：输入新数值（double 约束）→ 落盘必须是 JSON number，不是字符串 "5"。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("5"));
    check(panel->property("bindingFallbackEditState").toInt() == 2,
          "R2-bindings(新值): UI state = typed new value");
    check(submitViaUi(), "R2-bindings(新值): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.toDouble() == 5.0 && fb.typeId() != QMetaType::QString,
              "R2-bindings(新值): new numeric input 5 stored as JSON number (not string \"5\")");
    }
    // 磁盘 canonical 断言：options.fallback 是 JSON number 5。
    // 停留在 bindings：saveActivePage 走 commitProject（不切页，不销毁面板）。
    root->setProperty("projectSourcePath", tmpPath);
    root->setProperty("currentProjectFilePath", tmpPath);
    check(saveActivePage(root), "R2-bindings(新值): saveActivePage(bindings commitProject) returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject item = findCanonicalItem(doc, oid);
        const QJsonObject model = canonicalBindingModel(item, tp);
        const QJsonValue fb = model.value(QStringLiteral("options")).toObject().value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && fb.isDouble() && fb.toDouble() == 5.0,
              "R2-bindings(新值): disk canonical options.fallback is JSON number 5");
    }

    // 场景 4：零值 "0" 必须是合法数值 0，不能被当成空值/未修改。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("0"));
    check(submitViaUi(), "R2-bindings(零值): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.toDouble() == 0.0 && fb.typeId() != QMetaType::QString,
              "R2-bindings(零值): fallback 0 stored as JSON number (not dropped/empty)");
    }
    // 场景 4b：浮点 3.5 保持数值（必须同时排除字符串 "3.5"，其 toDouble() 也是 3.5）。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("3.5"));
    check(submitViaUi(), "R2-bindings(浮点): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 3.5,
              "R2-bindings(浮点): fallback 3.5 stored as JSON number (not string \"3.5\")");
    }

    // 场景 5：布尔值（bool 约束）true / false → JSON bool。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("true"));
    check(submitViaUi(), "R2-bindings(布尔): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::Bool && fb.toBool(),
              "R2-bindings(布尔): fallback true stored as JSON bool");
    }
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("false"));
    check(submitViaUi(), "R2-bindings(布尔 false): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::Bool && !fb.toBool(),
              "R2-bindings(布尔 false): fallback false stored as JSON bool");
    }
    // 场景 5b：bool 约束下非法输入被拒绝，不覆盖既有值。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("maybe"));
    check(submitViaUi(), "R2-bindings(非法布尔): apply button clicked");
    check(!panel->property("bindingFallbackError").toString().isEmpty(),
          "R2-bindings(非法布尔): invalid input rejected with visible error");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 12.0,
              "R2-bindings(非法布尔): existing numeric fallback 12 preserved after rejected input");
    }

    // 场景 6：字符串约束下 "5" 与 "good" 必须保持合法字符串，不能被误转数值。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), QStringLiteral("good"));
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("string"));
    field->setProperty("text", QStringLiteral("5"));
    check(submitViaUi(), "R2-bindings(字符串): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString() == QStringLiteral("5"),
              "R2-bindings(字符串): legal string \"5\" NOT coerced into number");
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
    check(comboActivated, "R3-bindings(double/文本下拉): real type ComboBox onActivated fired");
    check(panel->property("bindingFallbackTypeMode").toString() == QStringLiteral("string"),
          "R3-bindings(double/文本下拉): type mode actually switched to string");
    field->setProperty("text", QStringLiteral("5"));
    check(submitViaUi(), "R3-bindings(double/文本下拉): apply button clicked");
    check(!panel->property("bindingFallbackError").toString().isEmpty(),
          "R3-bindings(double/文本下拉): incompatible type rejected with visible error");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 12.0,
              "R3-bindings(double/文本下拉): existing numeric fallback 12 preserved after rejection");
    }
    check(saveActivePage(root), "R3-bindings(double/文本下拉): saveActivePage returned true");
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
              QStringLiteral("R3-bindings(double/文本下拉/disk): rejected incompatible string \"5\" NOT persisted (pages=%1 items=%2 container=%3 leaked=%4)")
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
              QStringLiteral("R2-bindings(正式类型源): resolveFallbackContract read valueType from canonical model (got '%1')")
                  .arg(resolved));
        field->setProperty("text", QStringLiteral("6"));
        check(submitViaUi(), "R2-bindings(正式类型源): apply button clicked");
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 6.0,
              "R2-bindings(正式类型源): new value typed by real canonical valueType, not C++ injection");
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
        check(numActivated, "R2-bindings(显式数值模式): real ComboBox onActivated(1) fired");
        check(panel->property("bindingFallbackTypeMode").toString() == QStringLiteral("number"),
              "R2-bindings(显式数值模式): type mode switched to number without formal valueType");
        field->setProperty("text", QStringLiteral("abc"));
        check(submitViaUi(), "R2-bindings(显式数值模式): apply button clicked");
        check(!panel->property("bindingFallbackError").toString().isEmpty(),
              "R2-bindings(显式数值模式): invalid text rejected even without formal valueType");
        // 同一模式下合法数值仍应解析成 number。
        field->setProperty("text", QStringLiteral("7"));
        check(submitViaUi(), "R2-bindings(显式数值模式): valid numeric apply clicked");
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 7.0,
              "R2-bindings(显式数值模式): valid 7 stored as JSON number without formal valueType");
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
        check(submitViaUi(), "R2-bindings(auto 弱推断): apply button clicked");
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString() == QStringLiteral("good"),
              "R2-bindings(auto 弱推断): legal string not rejected/coerced when no formal valueType");
        check(panel->property("bindingFallbackError").toString().isEmpty(),
              "R2-bindings(auto 弱推断): no false validation error");
    }

    // 场景 7：double 约束下非法输入 "abc" 被拒绝。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("double"));
    field->setProperty("text", QStringLiteral("abc"));
    check(submitViaUi(), "R2-bindings(非法数值): apply button clicked");
    check(!panel->property("bindingFallbackError").toString().isEmpty(),
          "R2-bindings(非法数值): invalid numeric input rejected with visible error");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() != QMetaType::QString && fb.toDouble() == 12.0,
              "R2-bindings(非法数值): existing numeric fallback 12 preserved after rejection");
    }

    // 场景 8：正式 valueType=double 的对象上，绕过式 bool fallback 必须被持久化层拒绝，
    // 磁盘保留原数值 fallback，不落盘「double + bool」矛盾 canonical。
    // 真实 UI 路径下 ComboBox 选择不兼容类型同样被 parseFallbackValue 拒绝（见 R3-TYPE 阶段1）；
    // 这里用 setProperty 绕过 UI 直接构造矛盾态，验证保存层这道防线仍成立。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("bool"));
    field->setProperty("text", QStringLiteral("true"));
    check(submitViaUi(), "R2-bindings(磁盘布尔): apply button clicked");
    check(saveActivePage(root), "R2-bindings(磁盘布尔): saveActivePage returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject model = canonicalBindingModel(findCanonicalItem(doc, oid), tp);
        const QJsonObject opts = model.value(QStringLiteral("options")).toObject();
        const QJsonValue fb = opts.value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && opts.value(QStringLiteral("valueType")).toString() == QStringLiteral("double")
              && fb.isDouble() && fb.toDouble() == 12.0,
              "R2-bindings(磁盘布尔): inconsistent bool fallback rejected, disk keeps double fallback 12");
    }
    // 场景 9：同样地，正式 valueType=double 的对象上绕过式 string fallback 被拒绝，
    // 磁盘保留原数值 fallback；合法字符串类型的磁盘保真由 R3-TYPE 阶段2 用真实下拉覆盖。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    panel->setProperty("bindingFallbackValueType", QStringLiteral("string"));
    field->setProperty("text", QStringLiteral("normal"));
    check(submitViaUi(), "R2-bindings(磁盘字符串): apply button clicked");
    check(saveActivePage(root), "R2-bindings(磁盘字符串): saveActivePage returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject model = canonicalBindingModel(findCanonicalItem(doc, oid), tp);
        const QJsonObject opts = model.value(QStringLiteral("options")).toObject();
        const QJsonValue fb = opts.value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && opts.value(QStringLiteral("valueType")).toString() == QStringLiteral("double")
              && fb.isDouble() && fb.toDouble() == 12.0,
              "R2-bindings(磁盘字符串): inconsistent string fallback rejected, disk keeps double fallback 12");
    }
    // 清理本函数注入的类型状态，避免污染后续 canonical 审计/资产场景。
    panel->setProperty("bindingFallbackValueType", QString());
    panel->setProperty("bindingFallbackTypeMode", QStringLiteral("auto"));

    // 完整 save+reopen 一次（补齐保存/打开结果检查），再回到 canvas。
    check(saveAndReopen(root, tmpPath), "R2-bindings(saveAndReopen): full save+reopen roundtrip checks passed");

    // 回到 canvas，避免影响后续测试。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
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
// → canvas 预览 → bindings 编辑 → 保存 → 重开，验证优先级与对象身份一致。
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

    const QString entry = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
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
    // 类型默认来自 catalog：value<-pressure, status<-motor_status。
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
    ensureBindingTestTags(doc);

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
            if (bm.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("status"))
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
            if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("status")
                    && x.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("motor_status")) {
                hasDefaultOnly = true;
                defaultHasId = !x.value(QStringLiteral("id")).toString().isEmpty()
                    && !x.value(QStringLiteral("sourceType")).toString().isEmpty();
            }
            if (x.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("quality"))
                hasInstanceQuality = true;
        }
        check(hasDefaultOnly, "R2-ASSET(load): new type-default status propagated into instance");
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

    // 2) canvas 预览优先级：用户绑定必须优于类型默认/实例基线。
    // 预览注入 preview.tag；第 3 步 bindings 会改成 user.edit.tag，从而证明 bindings 步骤确实生效（不空跑）。
    QVariant previewJson;
    {
        root->setProperty("selectedObjectId", instId);
        QMetaObject::invokeMethod(root, "bindTagToWidget",
            Q_ARG(QVariant, bindingIdentity(root, instId)),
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
        check(userFirst, "R2-ASSET(preview): user override wins over type default in canvas preview");
    }

    // 3) 真正激活 bindings，经真实控件提交用户覆盖（不是直调 Shell 函数）→ 保存 → 重开。
    check(openBindingForWidget(root, instId), "explicit canvas binding target opened");
    QTest::qWait(120);
    QObject* assetPanel = findP15Panel(root);
    check(assetPanel != nullptr, "R2-ASSET(bindings): real bindings panel instantiated for asset edit");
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
          "R2-ASSET(bindings): editor reset to unmodified by real list-item backfill");
    QObject* assetApply = assetPanel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    check(clickQmlButton(assetApply), "R2-ASSET(bindings): real apply button clicked (commitBinding)");
    {
        const QVariantMap ob = root->property("objectBindings").toMap();
        bool bindingsWrote = false;
        for (const QVariant& b : ob.value(instId).toList()) {
            const QVariantMap m = b.toMap();
            if (m.value(QStringLiteral("targetProperty")).toString() == QStringLiteral("value")
                    && m.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("user.edit.tag"))
                bindingsWrote = true;
        }
        check(bindingsWrote, "R2-ASSET(bindings): commitBinding actually changed preview.tag -> user.edit.tag");
    }
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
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
// 类型事实源由 bindings 的 resolveFallbackContract 从真实画布正式模型读取，不注入假类型。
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
    check(openBindingForWidget(root, QStringLiteral("metric-pressure")), "R3-TYPE: explicit initial target");
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "R3-TYPE: real bindings panel instantiated");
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
        if (!openBindingForWidget(root, c.oid)) return false;
        panel = findP15Panel(root);
        field = panel ? panel->findChild<QObject*>(QStringLiteral("bindingFallbackField")) : nullptr;
        apply = panel ? panel->findChild<QObject*>(QStringLiteral("applyBindingButton")) : nullptr;
        combo = panel ? panel->findChild<QObject*>(QStringLiteral("bindingFallbackTypeCombo")) : nullptr;
        if (!field || !apply || !combo) return false;
        return QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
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
        if (!loadReal(c)) { check(false, "R3-TYPE: explicit target unavailable"); return; }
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
        if (!loadReal(c)) { check(false, "R3-TYPE: explicit target unavailable"); return; }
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

    const QString entry = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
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
    ensureBindingTestTags(doc);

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

    // 2) 用户覆盖 → 真实 bindings 控件提交 → 保存。
    check(openBindingForWidget(root, instId), "explicit canvas binding target opened");
    QTest::qWait(120);
    QObject* panel = findP15Panel(root);
    check(panel != nullptr, "R3-ASSET-UNBIND(bindings): real bindings panel instantiated");
    if (!panel) return;
    root->setProperty("selectedObjectId", instId);
    QMetaObject::invokeMethod(panel, "loadBindingIntoEditor",
        Q_ARG(QVariant, QVariant(tp)),
        Q_ARG(QVariant, QVariant(userRef)),
        Q_ARG(QVariant, QVariant(QStringLiteral("value"))),
        Q_ARG(QVariant, QVariant(0.0)),
        Q_ARG(QVariant, QVariant(QStringLiteral("double"))));
    QObject* apply = panel->findChild<QObject*>(QStringLiteral("applyBindingButton"));
    check(clickQmlButton(apply), "R3-ASSET-UNBIND(bindings): real apply button clicked (user override)");
    {
        bool wrote = false;
        const QVariantMap ob = root->property("objectBindings").toMap();
        for (const QVariant& b : ob.value(instId).toList())
            if (b.toMap().value(QStringLiteral("sourceRef")).toString() == userRef) wrote = true;
        check(wrote, "R3-ASSET-UNBIND(bindings): user override actually entered edit projection");
    }
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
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
// 任务一：跨页 Binding 保真——bindings 保存时不得把未访问页面 / 未初始化编辑投影误当显式解绑。
// 任务二：同会话解绑不复活——canvas 新增 Binding 后缓存与已载入目标索引同步，bindings 解绑后不得复活。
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
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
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
    ensureBindingTestTags(doc);

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// 反例一：编辑 page1 → 经 commitProject（bindings 激活路径，重合并全部页面）→ 重开，
// page2（未访问）的 Binding 之 id / sourceRef / options / 未知字段必须原样不变。
static void testCrossPageBindingFidelity(QObject* root, const QString& path)
{
    check(QFile::exists(path), "XPG: two-page scenario written");
    if (!reopenProject(root, path)) { check(false, "XPG: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // 编辑 page1：给 page1-widget 新增一个 tp（canvas 新增），触发跨页保存。
    root->setProperty("selectedObjectId", QStringLiteral("page1-widget"));
    bind(root, QStringLiteral("page1-widget"), QStringLiteral("p1.extra"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 切到 bindings 并以 commitProject 直接保存：该路径重合并全部 _loadedPages，
    // 未访问页面的既有 binding 不得被误判为解绑。
    root->setProperty("currentPage", QStringLiteral("bindings"));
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
// 用于验证 canvas 新增一个「无类型默认」的 tp 后，同会话解绑不得复活，且资产回退语义不退化。
static void writeP11AddScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("e5f6a7b8-0000-4000-8000-000000000020");
    meta[QStringLiteral("name")] = QStringLiteral("canvas 新增解绑工程");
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
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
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
    page[QStringLiteral("title")] = QStringLiteral("canvas 页");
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
    ensureBindingTestTags(doc);

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// 反例二：canvas 新增 Binding → 保存 → bindings 解绑 → 保存 → 重开，绑定不得复活；
// 既有资产继承回退语义不得退化。
static void testP11AddThenP15UnbindNoRevive(QObject* root, const QString& path)
{
    check(QFile::exists(path), "canvasNeg: scenario written");
    if (!reopenProject(root, path)) { check(false, "canvasNeg: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // canvas 新增一个「无类型默认」的 tp（extra），模拟在画布上新增 Binding。
    root->setProperty("selectedObjectId", QStringLiteral("p11-card"));
    bind(root, QStringLiteral("p11-card"), QStringLiteral("extra.src"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 第一次保存（canvas 激活 → 经画布同步到 _loadedPages）。
    check(saveActivePage(root), "canvasNeg: first save (canvas add) succeeded");
    QTest::qWait(60);
    // bindings 解绑：移除 extra。
    root->setProperty("currentPage", QStringLiteral("bindings"));
    QTest::qWait(20);
    unbind(root, QStringLiteral("p11-card"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 第二次保存（bindings 激活 → commitProject，重合并 _loadedPages）。
    check(saveActivePage(root), "canvasNeg: second save (bindings unbind) succeeded");
    QTest::qWait(60);
    // 重开核对：extra 不得复活；既有 value<-pressure 类型默认回退语义保持。
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &ok);
    check(ok, "canvasNeg: reopened document parsed");
    const QJsonObject it = findCanonicalItem(doc, QStringLiteral("p11-card"));
    check(!it.isEmpty(), "canvasNeg: p11-card present after reopen");
    const QJsonObject extraBm = canonicalBindingModel(it, QStringLiteral("extra"));
    check(extraBm.isEmpty(), "canvasNeg: canvas-added binding NOT revived after bindings unbind + reopen");
    const QJsonObject valBm = canonicalBindingModel(it, QStringLiteral("value"));
    check(!valBm.isEmpty(), "canvasNeg: canonical value binding still present after reopen");
    check(valBm.value(QStringLiteral("id")).toString() == QStringLiteral("bm.pressure"),
          "canvasNeg: inherited binding stable id preserved");
    check(valBm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")
              && valBm.value(QStringLiteral("options")).toObject().value(QStringLiteral("valueType")).toString() == QStringLiteral("double"),
          "canvasNeg: inherited binding sourceRef/valueType preserved (rollback semantics intact)");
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

// 单页 + 一个可继承资产卡（fromAssetCatalog=true，value<-pressure）；用于 bindings 独立新增反例。
// metadata.id / revisionId 必须为合法 RFC9562 UUIDv4 CanonicalId，否则 saveProject 在 pre-commit 校验失败。
static void writeP15AddScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("f1a2b3c4-0000-4000-8000-000000000030");
    meta[QStringLiteral("name")] = QStringLiteral("bindings 独立新增工程");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("f1a2b3c4-0000-4000-8000-000000000031");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-11-05T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("bindingsPage independent add");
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
        it[QStringLiteral("designerEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
        it[QStringLiteral("runtimeEntryUri")] = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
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
    QJsonArray items; items << card(QStringLiteral("bindingsPage-card"), bms, bindings);
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("page-bindingsPage");
    page[QStringLiteral("title")] = QStringLiteral("bindings 页");
    page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
    QJsonObject bg; bg[QStringLiteral("color")] = QStringLiteral("#0b1220");
    page[QStringLiteral("background")] = bg;
    page[QStringLiteral("items")] = items;
    QJsonArray pages; pages << page;
    QJsonObject presentation;
    presentation[QStringLiteral("entryPageId")] = QStringLiteral("page-bindingsPage");
    presentation[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = presentation;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;
    ensureBindingTestTags(doc);

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

// 任务二反例（真实工作区切换卸载 canvas 画布）：进入 canvas 并载入画布 → 真实切到 bindings（Loader 销毁 canvas 画布）
// → 以 bindings 路径独立新增 Binding → 保存 → 同会话 bindings 解绑 → 再保存 → 重开。
// 重点：切到 bindings 后画布被真实销毁（pageHost.item 不再是画布 widget，无 canvasWidgets），
// bindTagToSelectedObject 的 Fix C 走 _loadedPages 缓存分支；该分支须正确处理 Qt 嵌套 QVariantList 的
// array-like 结构（旧版 Array.isArray 对 array-like 返回 false 会跳过项），把本次 tp 同步进 loadedBoundTps，
// 否则同会话解绑后该绑定会被误判复活。这是 reviewer 要求的「真实工作区切换卸载 canvas 画布」反例，
// 直接验证 Qt 类数组缓存分支是否实际执行，而非仅模拟画布未激活态。
static void testP15IndependentAddThenUnbind(QObject* root, const QString& path)
{
    check(QFile::exists(path), "bindingsAffirm: scenario written");
    if (!reopenProject(root, path)) { check(false, "bindingsAffirm: open failed"); return; }
    QTest::qWait(60);
    // 真实工作区切换：进入 canvas 并载入画布（_loadedPages 由画布 mapItems 初始化，items 为 Qt array-like）。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("canvas"))));
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // 真实工作区切换：切到 bindings —— Loader 销毁 canvas 画布（pageHost.item 换成 bindings 面板，无 canvasWidgets）。
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("bindings"))));
    QTest::qWait(150);
    QObject* ph = root->findChild<QObject*>(QStringLiteral("pageHost"));
    QObject* after = ph ? ph->property("item").value<QObject*>() : nullptr;
    const bool canvasDestroyed = (after != nullptr)
        && after->property("canvasWidgets").value<QVariantList>().isEmpty();
    check(canvasDestroyed, "bindingsAffirm: real workspace switch unloaded canvas canvas (pageHost.item no longer canvas widget)");
    // 以 bindings 路径独立新增一个 tp（extra）：Fix C 走 _loadedPages 缓存分支（画布已真实销毁）。
    root->setProperty("selectedObjectId", QStringLiteral("bindingsPage-card"));
    bind(root, QStringLiteral("bindingsPage-card"), QStringLiteral("extra.src"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 核实 Qt 类数组缓存分支实际执行：绑定后 _loadedPages 中 bindingsPage-card 的 loadedBoundTps 必须包含 extra。
    // 旧版 Array.isArray(items[j].loadedBoundTps) 对 Qt array-like 返回 false → 跳过 → 不同步（红→绿）。
    QVariant bindingsPageltVar;
    const bool gotLt = QMetaObject::invokeMethod(root, "loadedBoundTpsForItem",
        Q_RETURN_ARG(QVariant, bindingsPageltVar), Q_ARG(QVariant, QVariant(QStringLiteral("bindingsPage-card"))));
    const QVariantList bindingsPagelt = (gotLt ? bindingsPageltVar : QVariant()).toList();
    bool synced = false;
    for (const QVariant& t : bindingsPagelt) if (t.toString() == QStringLiteral("extra")) synced = true;
    check(synced, "bindingsAffirm: Fix C _loadedPages array-like branch synced loadedBoundTps on real canvas-unload (old version FAILS)");
    // 第一次保存（bindings 激活 → commitProject）。
    check(saveActivePage(root), "bindingsAffirm: first save (bindings add) succeeded");
    QTest::qWait(60);
    // 同会话解绑 extra（bindings）。
    unbind(root, QStringLiteral("bindingsPage-card"), QStringLiteral("extra"));
    QTest::qWait(20);
    // 第二次保存（bindings 激活 → commitProject）。
    check(saveActivePage(root), "bindingsAffirm: second save (bindings unbind) succeeded");
    QTest::qWait(60);
    // 重开核对：extra 不得复活；既有 value<-pressure 类型默认回退语义保持。
    reopenProject(root, path);
    QTest::qWait(60);
    bool ok = false;
    const QJsonObject doc = readCanonicalFromDisk(path, &ok);
    check(ok, "bindingsAffirm: reopened document parsed");
    const QJsonObject it = findCanonicalItem(doc, QStringLiteral("bindingsPage-card"));
    check(!it.isEmpty(), "bindingsAffirm: bindingsPage-card present after reopen");
    const QJsonObject extraBm = canonicalBindingModel(it, QStringLiteral("extra"));
    check(extraBm.isEmpty(), "bindingsAffirm: bindings-added binding NOT revived after unbind + reopen (reopen disk assertion)");
    const QJsonObject valBm = canonicalBindingModel(it, QStringLiteral("value"));
    check(!valBm.isEmpty(), "bindingsAffirm: canonical value binding still present after reopen");
    check(valBm.value(QStringLiteral("id")).toString() == QStringLiteral("bm.pressure")
              && valBm.value(QStringLiteral("sourceRef")).toString() == QStringLiteral("pressure")
              && valBm.value(QStringLiteral("options")).toObject().value(QStringLiteral("valueType")).toString() == QStringLiteral("double"),
          "bindingsAffirm: inherited value binding (rollback semantics) preserved");
}

// 任务一：未访问页面投影保真——commitProject 不得将未访问/未编辑对象保存成 bindings:[]；
// 须同时保留正式 bindingModels 与简单 bindings，且重新访问该页时 bindings 可显示/编辑/解除原绑定。
static void testUnvisitedPageProjectionFidelity(QObject* root, const QString& path)
{
    check(QFile::exists(path), "UPPF: scenario written");
    if (!reopenProject(root, path)) { check(false, "UPPF: open failed"); return; }
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    QTest::qWait(60);
    // 编辑 page1（新增 extra），切 bindings 以 commitProject 保存全部页面（含未访问的 page2）。
    root->setProperty("selectedObjectId", QStringLiteral("page1-widget"));
    bind(root, QStringLiteral("page1-widget"), QStringLiteral("p1.extra"), QStringLiteral("extra"));
    QTest::qWait(20);
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("bindings"))));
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
    // Without visiting page2, resolve its real bindings in the binding workspace.
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("bindings"))));
    QTest::qWait(120);
    root->setProperty("selectedObjectId", QStringLiteral("page2-widget"));
    QVariant rows;
    check(QMetaObject::invokeMethod(root, "bindingRowsForItem", Q_RETURN_ARG(QVariant, rows),
        Q_ARG(QVariant, QVariant(QStringLiteral("page2-widget")))), "UPPF: live cross-page binding rows available");
    bool unvisitedVisible = false;
    for (const QVariant& v : rows.toList()) {
        const auto row = v.toMap();
        if (row.value(QStringLiteral("propertyName")).toString() == QStringLiteral("value") &&
            row.value(QStringLiteral("tag")).toString() == QStringLiteral("p2.tag"))
            unvisitedVisible = true;
    }
    check(unvisitedVisible, "UPPF: unvisited page2 binding is visible without canvas hydration");
    bind(root, QStringLiteral("page2-widget"), QStringLiteral("p2.edited"), QStringLiteral("value"));
    check(saveActivePage(root), "UPPF: direct edit on unvisited page saves");
    reopenProject(root, path);
    QTest::qWait(60);
    bool directOk = false;
    const QJsonObject directDoc = readCanonicalFromDisk(path, &directOk);
    check(directOk && canonicalBindingModel(findCanonicalItem(directDoc, QStringLiteral("page2-widget")),
        QStringLiteral("value")).value(QStringLiteral("sourceRef")).toString() == QStringLiteral("p2.edited"),
        "UPPF: unvisited page edit is persisted");
    // Restore the original source before running the existing revisit checks.
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("bindings"))));
    QTest::qWait(120);
    bind(root, QStringLiteral("page2-widget"), QStringLiteral("p2.tag"), QStringLiteral("value"));
    check(saveActivePage(root), "UPPF: restore original page2 binding");
    reopenProject(root, path);
    QTest::qWait(60);
    // 重新访问 page2：切到 canvas 画布并切到 page2 索引，验证 bindings 可显示原绑定（objectBindings 被填充）。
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
    check(displayOk, "UPPF: bindings displays original page2 binding after revisiting");
    // 编辑：经 bindings 修改 value 的 sourceRef，保存重开后应持久化。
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
    root->setProperty("currentPage", QStringLiteral("canvas"));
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

// #3109 云端 2026-12-04 数据一致性反例：画布「升级」按钮真实可达。升级把 bindingModels
// 换成当前类型默认，但 mergeBindingsForSave 以 loadedBindingModels 为基线；若基线未同步，
// 新增 targetProperty 不会进入即时保存投影，重开却又按类型默认物化出来。
static void writeExplicitUpgradeScenario(const QString& path)
{
    QJsonObject doc;
    doc[QStringLiteral("schemaVersion")] = QStringLiteral("1.0.0");
    QJsonObject meta;
    meta[QStringLiteral("id")] = QStringLiteral("b2c3d4e5-0000-4000-8000-000000000009");
    meta[QStringLiteral("name")] = QStringLiteral("显式升级基线工程");
    meta[QStringLiteral("description")] = QStringLiteral("版本升级后即时态与重开态绑定一致性");
    meta[QStringLiteral("industry")] = QStringLiteral("water-treatment");
    meta[QStringLiteral("scenario")] = QStringLiteral("asset-upgrade");
    doc[QStringLiteral("metadata")] = meta;
    QJsonObject rev;
    rev[QStringLiteral("revisionId")] = QStringLiteral("a1b2c3d4-0000-4000-8000-000000000009");
    rev[QStringLiteral("sequence")] = 0;
    rev[QStringLiteral("parentRevision")] = QJsonValue::Null;
    rev[QStringLiteral("committedAt")] = QStringLiteral("2026-12-04T00:00:00Z");
    rev[QStringLiteral("committedBy")] = QStringLiteral("huayan-test");
    rev[QStringLiteral("changeSummary")] = QStringLiteral("asset upgrade baseline scenario");
    doc[QStringLiteral("revision")] = rev;

    const QString entry = QStringLiteral("qrc:/huayan/designer/components/HyIndustrialMetricCardPreview.qml");
    QJsonObject bm;
    bm[QStringLiteral("id")] = QStringLiteral("bm.upgrade.value");
    bm[QStringLiteral("sourceType")] = QStringLiteral("tag");
    bm[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
    bm[QStringLiteral("sourcePath")] = QStringLiteral("value");
    bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bm[QStringLiteral("enabled")] = true;
    QJsonObject opts;
    opts[QStringLiteral("valueType")] = QStringLiteral("double");
    opts[QStringLiteral("fallback")] = 5;
    bm[QStringLiteral("options")] = opts;

    QJsonObject it;
    it[QStringLiteral("id")] = QStringLiteral("upgrade-metric");
    it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
    it[QStringLiteral("label")] = QStringLiteral("升级指标");
    it[QStringLiteral("x")] = 10; it[QStringLiteral("y")] = 10;
    it[QStringLiteral("width")] = 240; it[QStringLiteral("height")] = 120;
    QJsonObject props; props[QStringLiteral("title")] = QStringLiteral("压力");
    it[QStringLiteral("properties")] = props;
    it[QStringLiteral("assetId")] = QStringLiteral("component.industrial.metric-card");
    it[QStringLiteral("componentType")] = QStringLiteral("IndustrialMetricCard");
    it[QStringLiteral("fromAssetCatalog")] = true;
    it[QStringLiteral("inherit")] = true;
    // 未解析的旧版本：升级按钮可见，载入态只携带 value 绑定。
    it[QStringLiteral("sourceVersion")] = QStringLiteral("0.0.0");
    it[QStringLiteral("designerEntryUri")] = entry;
    it[QStringLiteral("runtimeEntryUri")] = entry;
    QJsonArray bms; bms << bm;
    it[QStringLiteral("bindingModels")] = bms;
    // 显式空投影：u0=[]，命中 mergeBindingsForSave 以 loadedBindingModels 为基线的分支。
    it[QStringLiteral("bindings")] = QJsonArray();

    QJsonArray items; items << it;
    QJsonObject page;
    page[QStringLiteral("id")] = QStringLiteral("page-upgrade");
    page[QStringLiteral("title")] = QStringLiteral("升级基线页");
    page[QStringLiteral("width")] = 1920; page[QStringLiteral("height")] = 1080;
    page[QStringLiteral("items")] = items;
    QJsonArray pages; pages << page;
    QJsonObject pres;
    pres[QStringLiteral("entryPageId")] = QStringLiteral("page-upgrade");
    pres[QStringLiteral("pages")] = pages;
    QJsonObject content;
    content[QStringLiteral("presentation")] = pres;
    QJsonObject data; data[QStringLiteral("tags")] = QJsonArray();
    content[QStringLiteral("data")] = data;
    doc[QStringLiteral("content")] = content;
    ensureBindingTestTags(doc);

    QFile f(path);
    if (f.open(QIODevice::WriteOnly | QIODevice::Truncate))
        f.write(QJsonDocument(doc).toJson(QJsonDocument::Indented));
}

static QStringList upgradeTargetProps(const QVariant& bindings)
{
    QStringList out;
    for (const QVariant& b : bindings.toList()) {
        const QString tp = b.toMap().value(QStringLiteral("targetProperty")).toString();
        if (!tp.isEmpty()) out << tp;
    }
    out.sort();
    return out;
}

static void testExplicitUpgradeBaseline(QObject* root, const QString& path)
{
    QVariant openRet;
    QMetaObject::invokeMethod(root, "openProjectAt", Q_RETURN_ARG(QVariant, openRet),
        Q_ARG(QVariant, QVariant(path)));
    check(openRet.toBool(), "UPG(pre): drifted asset project opened through real openProjectAt");
    ensureCanvasLoaded(root);
    QObject* canvas = findCanvas(root);
    check(canvas != nullptr, "UPG(pre): canvas loaded");
    const QVariantMap before = findWidget(canvas, QStringLiteral("upgrade-metric"));
    const QStringList beforeProps = upgradeTargetProps(before.value(QStringLiteral("bindingModels")));
    check(before.value(QStringLiteral("sourceVersion")).toString() == QStringLiteral("0.0.0")
          && beforeProps == QStringList(QStringLiteral("value")),
          QStringLiteral("UPG(pre): drifted instance carries only value binding (%1)")
              .arg(beforeProps.join(QLatin1Char(','))));

    // C06 数据保护（#3109/7608333404）：该旧实例带有用户显式 value 绑定覆盖
    // （sourceRef=pressure，与当前类型默认不同），无法证明保真时升级必须保守拒绝，
    // 保留原版本与原绑定；完整迁移属 WP03/04，不在当前批次隐式执行。
    QVariant upgRet;
    const bool invoked = QMetaObject::invokeMethod(canvas, "upgradeWidgetToCurrentType",
        Q_RETURN_ARG(QVariant, upgRet), Q_ARG(QVariant, QVariant(QStringLiteral("upgrade-metric"))));
    QTest::qWait(200);
    QCoreApplication::processEvents();
    const QVariantMap after = findWidget(canvas, QStringLiteral("upgrade-metric"));
    const QStringList immediateProps = upgradeTargetProps(after.value(QStringLiteral("bindingModels")));
    Q_UNUSED(upgRet)
    check(invoked && after.value(QStringLiteral("sourceVersion")).toString() == QStringLiteral("0.0.0")
          && immediateProps == QStringList(QStringLiteral("value")),
          QStringLiteral("UPG(immediate): user-overridden upgrade is refused, original binding kept (%1)")
              .arg(immediateProps.join(QLatin1Char(','))));
    const QStringList baselineProps = upgradeTargetProps(after.value(QStringLiteral("loadedBindingModels")));
    check(baselineProps.isEmpty() || baselineProps == QStringList(QStringLiteral("value")),
          QStringLiteral("UPG(baseline): refused upgrade leaves save baseline unchanged (%1)")
              .arg(baselineProps.join(QLatin1Char(','))));

    check(saveActivePage(root), "UPG(save): saveActivePage succeeded after refused upgrade");
    QTest::qWait(80);
    bool diskOk = false;
    const QJsonObject disk = readCanonicalFromDisk(path, &diskOk);
    const QJsonArray items = disk.value(QStringLiteral("content")).toObject()
        .value(QStringLiteral("presentation")).toObject().value(QStringLiteral("pages")).toArray()
        .at(0).toObject().value(QStringLiteral("items")).toArray();
    QStringList diskProps;
    QString diskVersion;
    for (const QJsonValue& v : items) {
        const QJsonObject io = v.toObject();
        if (io.value(QStringLiteral("id")).toString() != QStringLiteral("upgrade-metric")) continue;
        diskVersion = io.value(QStringLiteral("sourceVersion")).toString();
        for (const QJsonValue& b : io.value(QStringLiteral("bindingModels")).toArray())
            diskProps << b.toObject().value(QStringLiteral("targetProperty")).toString();
    }
    diskProps.sort();
    check(diskOk && diskVersion == QStringLiteral("0.0.0")
          && diskProps == QStringList(QStringLiteral("value")),
          QStringLiteral("UPG(disk): refused upgrade persists original binding, no type-default overwrite (ver=%1 props=%2)")
              .arg(diskVersion, diskProps.join(QLatin1Char(','))));

    QVariant reopenRet;
    QMetaObject::invokeMethod(root, "openProjectAt", Q_RETURN_ARG(QVariant, reopenRet),
        Q_ARG(QVariant, QVariant(path)));
    ensureCanvasLoaded(root);
    const QStringList reopenProps = upgradeTargetProps(
        findWidget(findCanvas(root), QStringLiteral("upgrade-metric")).value(QStringLiteral("bindingModels")));
    check(reopenRet.toBool() && reopenProps == QStringList(QStringLiteral("value")),
          QStringLiteral("UPG(reopen): reopened canvas keeps original binding after refused upgrade (%1)")
              .arg(reopenProps.join(QLatin1Char(','))));
    check(diskProps == reopenProps,
          QStringLiteral("UPG(consistency): saved bindings equal reopened bindings (disk=%1 reopen=%2)")
              .arg(diskProps.join(QLatin1Char(',')), reopenProps.join(QLatin1Char(','))));
}


// #92: real formal shell with an isolated file. The ordinary navigation entry
// must expose no object, but an explicitly selected canvas target must work.
bool checkWorkspaceBindingIdentity(QObject* root, const QString& path, const QString& copyPath)
{
    auto* window = qobject_cast<QQuickWindow*>(root);
    if (!window || !QFile::copy(path, copyPath)) return false;
    QVariant opened;
    if (!QMetaObject::invokeMethod(root, "openProjectAt", Q_RETURN_ARG(QVariant, opened),
            Q_ARG(QVariant, QVariant(copyPath))) || !opened.toBool()) return false;
    window->resize(1280, 720);
    ensureCanvasLoaded(root);
    auto findItem = [](auto&& self, QQuickItem* item, const QString& name) -> QQuickItem* {
        if (!item) return nullptr;
        if (item->objectName() == name && item->isVisible()) return item;
        for (auto* child : item->childItems())
            if (auto* found = self(self, child, name)) return found;
        return nullptr;
    };
    auto capture = [&](const QString& name) {
        const QString dir = qEnvironmentVariable("HUAYAN_WORKSPACE_EVIDENCE_DIR");
        if (!dir.isEmpty()) check(window->grabWindow().save(QDir(dir).filePath(name)),
                                  "formal shell rendered screenshot: " + name);
    };
    auto navigate = [&](const QString& route) {
        QVariant answer;
        return QMetaObject::invokeMethod(root, "activatePage", Q_RETURN_ARG(QVariant, answer),
               Q_ARG(QVariant, QVariant(route))) && answer.toBool();
    };
    auto select = [&](const QString& id) {
        ensureCanvasLoaded(root);
        auto* widget = findItem(findItem, window->contentItem(), "canvasWidget_" + id);
        if (!widget) return false;
        const QPoint mapped = widget->mapToScene(QPointF(widget->width()/2, widget->height()/2)).toPoint();
        QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier, mapped);
        QTest::qWait(100);
        return root->property("selectedObjectId").toString() == id;
    };
    const QString a = "metric-pressure", b = "metric-flow";
    if (!select(a)) return false;
    const QVariantMap beforeOverlay = root->property("objectBindings").toMap();
    check(navigate("bindings"), "ZT92 ordinary bindings entry reached after actual canvas mouse selection");
    QTest::qWait(150);
    QObject* empty = findP15Panel(root);
    if (!empty) return false;
    auto* apply = empty->findChild<QObject*>("applyBindingButton");
    check(!empty->property("hasSelectedObject").toBool()
         && empty->property("bindingProperty").toString().isEmpty()
         && empty->property("bindingTag").toString().isEmpty()
         && empty->property("bindingList").toList().isEmpty()
         && apply && !apply->property("enabled").toBool()
         && root->property("selectedObjectId").toString().isEmpty(),
         "ZT92 no stale pressure/label/list or enabled write in ordinary binding collection");
    capture("binding-empty.png");
    // Ordinary data navigation must be just as inert as ordinary Binding navigation.
    check(navigate("tags"), "ZT92 ordinary point navigation");
    QTest::qWait(120);
    auto* noPointBind = root->findChild<QObject*>("pointManagerBindButton");
    check(noPointBind && !noPointBind->property("enabled").toBool(),
        "ZT92 ordinary point view cannot quick-bind a prior canvas target");
    if (!select(a)) return false;
    root->setProperty("activeInspectorTab", "binding");
    QTest::qWait(100);
    auto* quick = findItem(findItem, window->contentItem(), "openSelectedPointBinding");
    if (!quick) return false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
        quick->mapToScene(QPointF(quick->width()/2, quick->height()/2)).toPoint());
    QTest::qWait(150);
    auto* quickInput = root->findChild<QObject*>("pointManagerBindingInput");
    auto* quickBind = root->findChild<QObject*>("pointManagerBindButton");
    check(root->property("activePageId").toString() == "tags"
        && quickInput && quickInput->property("enabled").toBool()
        && quickBind && root->property("selectedObjectId").toString() == a,
        "ZT92 actual Inspector command opens explicit point shortcut for A");
    if (!quickInput || !quickBind) return false;
    auto* quickText = qobject_cast<QQuickItem*>(quickInput);
    if (!quickText) return false;
    quickText->forceActiveFocus();
    QGuiApplication::clipboard()->setText("pressure");
    QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
    QTest::qWait(60);
    check(quickInput->property("text").toString() == "pressure" && quickBind->property("enabled").toBool(),
        "ZT92 actual quick bind entry enabled only with target and point");
    capture("point-binding-target.png");
    // Return via Ctrl+W rather than mutating the engineering project. No unapplied
    // form can be converted into a binding by closing its editor.
    auto* pointTitle = findItem(findItem, window->contentItem(), "editorTabTitle-page|tags");
    if (!pointTitle) return false;
    pointTitle->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier);
    QTest::qWait(120);
    check(root->property("activePageId").toString() != "tags"
         && !findItem(findItem, window->contentItem(), "editorTabTitle-page|tags")
         && !root->property("projectDirty").toBool(),
         "ZT92 Ctrl+W closes point page without writing engineering");
    check(navigate("bindings"), "ZT92 return to ordinary Binding collection");
    QTest::qWait(100);
    root->setProperty("selectedObjectId", a);
    QVariant rejectedWrite;
    check(QMetaObject::invokeMethod(root, "bindTagToSelectedObject", Q_RETURN_ARG(QVariant, rejectedWrite),
        Q_ARG(QVariant, QVariant("pump.current")), Q_ARG(QVariant, QVariant("value")),
        Q_ARG(QVariant, QVariant("value")), Q_ARG(QVariant, QVariant())) && !rejectedWrite.toBool(),
        "ZT92 root mutation rejects bare stale selection ID");
    // Opening the editor via the actual Inspector command retains the selected target.
    if (!select(a)) return false;
    root->setProperty("activeInspectorTab", "binding");
    QTest::qWait(100);
    auto* open = findItem(findItem, window->contentItem(), "openSelectedBindingEditor");
    if (!open) return false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
        open->mapToScene(QPointF(open->width()/2, open->height()/2)).toPoint());
    QTest::qWait(150);
    QObject* first = findP15Panel(root);
    if (!first || root->property("activePageId").toString() != "bindings") return false;
    const QString keyA = first->property("bindingTargetKey").toString();
    check(!keyA.isEmpty() && first->property("bindingWidgetId").toString() == a
        && first->property("hasSelectedObject").toBool(), "ZT92 actual Inspector command opens exact target A");
    capture("binding-target-a.png");
    // An unapplied form must never write through a new object selection.
    auto* fallback = first->findChild<QObject*>("bindingFallbackField");
    if (!fallback) return false;
    fallback->setProperty("text", "999");
    check(first->property("bindingFallbackEditState").toInt() == 2,
          "ZT92 unapplied form is actually modified");
    if (!select(b)) return false;
    QVariant openB;
    if (!QMetaObject::invokeMethod(root, "openCanvasBindingEditor", Q_RETURN_ARG(QVariant, openB),
        Q_ARG(QVariant, QVariant(b))) || !openB.toBool()) return false;
    QTest::qWait(150);
    QObject* second = findP15Panel(root);
    if (!second) return false;
    QVariant staleAccepted;
    const bool staleInvoked = QMetaObject::invokeMethod(root, "validateBindingEditorTarget",
        Q_RETURN_ARG(QVariant, staleAccepted), Q_ARG(QVariant, QVariant(keyA)));
    check(second->property("bindingWidgetId").toString() == b
        && second->property("bindingTargetKey").toString() != keyA
        && second->property("bindingFallback").toString() != "999"
        && staleInvoked && !staleAccepted.toBool()
        && root->property("objectBindings").toMap() == beforeOverlay,
        "ZT92 switching to independent B rejects stale A without committing its form");
    const QString keyB = second->property("bindingTargetKey").toString();
    capture("binding-target-b.png");
    check(openBindingForWidget(root, a), "ZT92 return to A explicit target");
    QObject* restoredA = findP15Panel(root);
    if (!restoredA) return false;
    check(restoredA->property("bindingFallback").toString() == "999"
        && restoredA->property("bindingFallbackEditState").toInt() == 2,
        "ZT92 A unapplied draft restored, never written to B");
    capture("binding-draft-restored.png");
    QMetaObject::invokeMethod(restoredA, "resetBindingEditor");
    check(openBindingForWidget(root, b), "ZT92 return to independent B");
    second = findP15Panel(root);
    if (!second) return false;
    // Commit real B then close page: the project remains dirty, proof at disk after save.
    second->setProperty("bindingProperty", "value");
    second->setProperty("bindingTag", "pump.current");
    auto* applyB = second->findChild<QObject*>("applyBindingButton");
    if (!clickQmlButton(applyB)) return false;
    check(root->property("projectDirty").toBool(), "ZT92 actual applied binding marks engineering dirty");
    auto* title = findItem(findItem, window->contentItem(), "editorTabTitle-page|bindings");
    auto* close = findItem(findItem, window->contentItem(), "editorTabClose-page|bindings");
    if (!title || !close) return false;
    title->forceActiveFocus(); QTest::qWait(40);
    QTest::keyClick(window, Qt::Key_Tab); QTest::qWait(40);
    check(window->activeFocusItem() == close, "ZT92 page title and close have independent keyboard focus");
    QTest::keyClick(window, Qt::Key_Space); QTest::qWait(120);
    check(root->property("activePageId").toString() != "bindings"
        && !findItem(findItem, window->contentItem(), "editorTabTitle-page|bindings")
        && root->property("projectDirty").toBool(),
        "ZT92 page close activates real successor and preserves engineering dirty");
    capture("page-closed.png");
    check(saveActivePage(root), "ZT92 save after page close succeeded");
    bool readOk = false;
    const QJsonObject saved = readCanonicalFromDisk(copyPath, &readOk);
    check(readOk && canonicalBindingModel(findCanonicalItem(saved,b),"value")
        .value("sourceRef").toString() == "pump.current"
        && canonicalBindingModel(findCanonicalItem(saved,a),"value")
        .value("sourceRef").toString() == "pressure",
        "ZT92 saved B change and A unchanged after page close");
    // Restore the separate PointManager draft, then exercise the actual shortcut command.
    if (!select(a)) return false;
    QVariant openedPoint;
    if (!QMetaObject::invokeMethod(root, "openCanvasPointBinding", Q_RETURN_ARG(QVariant, openedPoint),
        Q_ARG(QVariant, QVariant(a))) || !openedPoint.toBool()) return false;
    QTest::qWait(150);
    auto* pointText = findItem(findItem, window->contentItem(), "pointManagerBindingInput");
    auto* pointApply = findItem(findItem, window->contentItem(), "pointManagerBindButton");
    if (!pointText || !pointApply) return false;
    check(pointText->property("text").toString() == "pressure",
        "ZT92 unapplied quick point draft restored for A after close");
    pointText->forceActiveFocus();
    QTest::keyClick(window, Qt::Key_A, Qt::ControlModifier);
    QGuiApplication::clipboard()->setText("tank.level");
    QTest::keyClick(window, Qt::Key_V, Qt::ControlModifier);
    QTest::qWait(60);
    if (pointText->property("text").toString() != "tank.level") return false;
    QTest::mouseClick(window, Qt::LeftButton, Qt::NoModifier,
        pointApply->mapToScene(QPointF(pointApply->width()/2, pointApply->height()/2)).toPoint());
    QTest::qWait(120);
    check(root->property("projectDirty").toBool(), "ZT92 actual point shortcut commits to selected A");
    check(saveActivePage(root), "ZT92 save after explicit point shortcut");
    QVariant sameFile;
    check(QMetaObject::invokeMethod(root, "openProjectAt", Q_RETURN_ARG(QVariant, sameFile),
        Q_ARG(QVariant, QVariant(copyPath))) && sameFile.toBool(), "ZT92 actual edited project reopened");
    QTest::qWait(150);
    check(openBindingForWidget(root, a), "ZT92 reopen explicit A");
    QObject* reopenedA = findP15Panel(root);
    bool aStored = false;
    for (const QVariant& row : reopenedA ? reopenedA->property("bindingList").toList() : QVariantList{}) {
        const QVariantMap fields = row.toMap();
        if (fields.value("propertyName").toString() == "value"
            && fields.value("tag").toString() == "tank.level") aStored = true;
    }
    bool actualReadOk = false;
    const QJsonObject finalDisk = readCanonicalFromDisk(copyPath, &actualReadOk);
    check(aStored && actualReadOk && canonicalBindingModel(findCanonicalItem(finalDisk,b),"value")
        .value("sourceRef").toString() == "pump.current",
        "ZT92 reopening preserves explicit quick binding A and independent B");
    // The same formal shell must retain actual object sessions, scroll
    // to the active overflowed tab and close it via Ctrl+W at a narrow window.
    window->resize(640, 480);
    const auto tags = root->property("projectTags").toList();
    if (tags.size() < 8) return false;
    for (int i=0; i<8; ++i) {
        const QVariantMap tag = tags[i].toMap();
        const QVariant name = tag.value("name");
        const QVariant id = tag.value("id", name);
        QMetaObject::invokeMethod(root, "activateObjectTab",
            Q_ARG(QVariant, QVariant("point")), Q_ARG(QVariant, id),
            Q_ARG(QVariant, QVariant("tags")), Q_ARG(QVariant, name),
            Q_ARG(QVariant, QVariant("")));
    }
    QTest::qWait(150);
    const QString overflowKey = root->property("activeSessionKey").toString();
    auto* overflowTitle = findItem(findItem, window->contentItem(), "editorTabTitle-" + overflowKey);
    const int count = root->property("objectTabs").toList().size();
    if (!overflowTitle) { check(false, "ZT92 actual overflow title missing"); return false; }
    overflowTitle->forceActiveFocus(); QTest::qWait(100);
    auto* overflowClose = findItem(findItem, window->contentItem(), "editorTabClose-" + overflowKey);
    if (!overflowClose) {
        check(false, "ZT92 focus on actual title did not reveal close");
        capture("overflow-focus-fail.png");
        return false;
    }
    auto* viewport = findItem(findItem, window->contentItem(), "editorTabsViewport");
    if (!viewport) return false;
    const auto closePoint = overflowClose->mapToItem(viewport, QPointF(overflowClose->width()/2, overflowClose->height()/2));
    int visibleCloseCount = 0;
    bool allClosesContained = true;
    const auto checkCloses = [&](auto&& self, QQuickItem* item) -> void {
        if (!item) return;
        if (item->isVisible() && item->objectName().startsWith("editorTabClose-")) {
            ++visibleCloseCount;
            const auto left = item->mapToItem(viewport, QPointF(0, 0)).x();
            const auto right = item->mapToItem(viewport, QPointF(item->width(), 0)).x();
            allClosesContained = allClosesContained && left >= -0.5 && right <= viewport->width() + 0.5;
        }
        for (auto* child : item->childItems()) self(self, child);
    };
    checkCloses(checkCloses, viewport);
    check(count == 8 && closePoint.x() >= 0 && closePoint.x() < viewport->width()
        && allClosesContained && visibleCloseCount > 0 && visibleCloseCount < count,
          "ZT92 overflowed active close reachable, offscreen vector close controls hidden at 640");
    capture("overflow-active.png");
    QTest::keyClick(window, Qt::Key_Tab); QTest::qWait(60);
    check(window->activeFocusItem() == overflowClose,
        "ZT92 narrow focused tab title reaches visible independent close by Tab");
    QTest::keyClick(window, Qt::Key_Space); QTest::qWait(120);
    auto* successor = findItem(findItem, window->contentItem(),
        "editorTabTitle-" + root->property("activeSessionKey").toString());
    check(root->property("objectTabs").toList().size() == count-1
        && root->property("activeSessionKey").toString() != overflowKey
        && successor && window->activeFocusItem() == successor,
        "ZT92 narrow Space closes only active object, restores successor focus");
    capture("overflow-closed.png");
    QTest::keyClick(window, Qt::Key_W, Qt::ControlModifier); QTest::qWait(120);
    check(root->property("objectTabs").toList().size() == count-2,
        "ZT92 narrow Ctrl+W uses same object close command");
    window->resize(1280, 720);
    // Same project ID, different canonical path: old target must not reappear.
    QVariant reopened;
    if (!QMetaObject::invokeMethod(root, "openProjectAt", Q_RETURN_ARG(QVariant, reopened),
        Q_ARG(QVariant, QVariant(path))) || !reopened.toBool()) return false;
    QTest::qWait(150);
    QVariant oldTarget;
    const bool rejected = QMetaObject::invokeMethod(root, "validateBindingEditorTarget",
        Q_RETURN_ARG(QVariant, oldTarget), Q_ARG(QVariant, QVariant(keyB))) && !oldTarget.toBool();
    check(root->property("objectTabs").toList().isEmpty()
        && root->property("openTabs").toList().size() == 1 && rejected,
        "ZT92 project switch resets old sessions and binding identity");
    ensureCanvasLoaded(root);
    return true;
}


// An uncommitted form may outlive a successful close/reopen in this application
// session. Real engineering facts can change between generations: such a form
// is visible for recovery but must not silently target a vanished attribute/Tag.
bool checkStaleBindingDraft(QObject* root, const QString& source, const QString& copy)
{
    auto* window = qobject_cast<QQuickWindow*>(root);
    if (!window || !QFile::copy(source, copy)) return false;
    auto open = [&](const QString& path) {
        QVariant result;
        const bool ok = QMetaObject::invokeMethod(root, "openProjectAt", Q_RETURN_ARG(QVariant, result),
            Q_ARG(QVariant, QVariant(path))) && result.toBool();
        QTest::qWait(150);
        return ok;
    };
    if (!open(copy)) return false;
    QVariant added;
    const QVariantMap tagDef{{"name", "draft.removed"}, {"dataType", "double"}};
    if (!QMetaObject::invokeMethod(root, "addProjectTag", Q_RETURN_ARG(QVariant, added),
            Q_ARG(QVariant, QVariant(tagDef))) || !added.toBool() || !saveActivePage(root)) return false;
    if (!openBindingForWidget(root, "metric-pressure")) return false;
    QObject* panel = findP15Panel(root);
    if (!panel) return false;
    panel->setProperty("tagSearch", "");
    panel->setProperty("bindingProperty", "status");
    panel->setProperty("bindingTag", "draft.removed");
    auto* fallback = panel->findChild<QObject*>("bindingFallbackField");
    if (!fallback) return false;
    fallback->setProperty("text", "obsolete user draft");
    const QString draftKey = panel->property("activeFormDraftKey").toString();
    check(panel->property("bindingCommitReady").toBool() && !draftKey.isEmpty(),
        "ZT92 stale-draft fixture started with a real valid property and Tag");
    if (!open(source)) return false;
    // Emulate a legitimate external edit of this isolated engineering file:
    // the same widget ID now represents another asset and the old Tag is gone.
    bool parsed = false;
    QJsonObject document = readCanonicalFromDisk(copy, &parsed);
    if (!parsed) return false;
    QJsonObject content = document.value("content").toObject();
    QJsonObject presentation = content.value("presentation").toObject();
    QJsonArray pages = presentation.value("pages").toArray();
    bool changed = false;
    for (int pi=0; pi<pages.size(); ++pi) {
        QJsonObject page = pages.at(pi).toObject();
        QJsonArray items = page.value("items").toArray();
        for (int i=0; i<items.size(); ++i) {
            QJsonObject item = items.at(i).toObject();
            if (item.value("id").toString() != "metric-pressure") continue;
            item["assetId"] = "component.industrial.tank";
            item["type"] = "IndustrialTank";
            item["componentType"] = "IndustrialTank";
            item["sourceVersion"] = "0.1.0";
            item["assetSource"] = "installed";
            item["designerEntryUri"] = "qrc:/huayan/designer/components/HyIndustrialTankPreview.qml";
            item["bindableProperties"] = QJsonArray{"level","temperature","capacity","hasAlarm"};
            QJsonArray retained;
            for (const auto& binding : item.value("bindingModels").toArray())
                if (binding.toObject().value("targetProperty").toString() != "status") retained.append(binding);
            item["bindingModels"] = retained;
            items[i] = item;
            changed = true;
        }
        page["items"] = items; pages[pi] = page;
    }
    presentation["pages"] = pages; content["presentation"] = presentation;
    QJsonObject data = content.value("data").toObject();
    QJsonArray tags;
    for (const auto& tag : data.value("tags").toArray())
        if (tag.toObject().value("name").toString() != "draft.removed") tags.append(tag);
    data["tags"] = tags; content["data"] = data; document["content"] = content;
    QFile file(copy);
    if (!changed || !file.open(QIODevice::WriteOnly | QIODevice::Truncate)
            || file.write(QJsonDocument(document).toJson()) <= 0) return false;
    file.close();
    if (!open(copy) || !openBindingForWidget(root, "metric-pressure")) return false;
    panel = findP15Panel(root);
    if (!panel) return false;
    auto* apply = panel->findChild<QObject*>("applyBindingButton");
    const auto before = root->property("objectBindings").toMap();
    check(panel->property("activeFormDraftKey").toString() == draftKey
        && panel->property("bindingProperty").toString() == "status"
        && panel->property("bindingTag").toString() == "draft.removed"
        && !panel->property("bindingPropertyValid").toBool()
        && !panel->property("bindingTagValid").toBool()
        && apply && !apply->property("enabled").toBool()
        && panel->property("bindingStatusMessage").toString().contains("旧草稿"),
        "ZT92 reopened invalid old property/Tag shown as unapplied, never defaulted or enabled");
    QVariant rejected;
    check(QMetaObject::invokeMethod(root, "bindTagToSelectedObject", Q_RETURN_ARG(QVariant, rejected),
        Q_ARG(QVariant, QVariant("tank.level")), Q_ARG(QVariant, QVariant("status")),
        Q_ARG(QVariant, QVariant("value")), Q_ARG(QVariant, QVariant())) && !rejected.toBool()
        && QMetaObject::invokeMethod(panel, "commitBinding")
        && root->property("objectBindings").toMap() == before,
        "ZT92 both root and panel reject vanished property without any engineering write");
    const QString dir = qEnvironmentVariable("HUAYAN_WORKSPACE_EVIDENCE_DIR");
    if (!dir.isEmpty()) check(window->grabWindow().save(QDir(dir).filePath("invalid-draft.png")),
                              "formal shell invalid draft screenshot");
    // The explicit discard action clears forms for the originating project only.
    QVariant dirtyTag;
    const QVariantMap dirtyDef{{"name", "discard.only"}, {"dataType", "double"}};
    if (!QMetaObject::invokeMethod(root, "addProjectTag", Q_RETURN_ARG(QVariant, dirtyTag),
            Q_ARG(QVariant, QVariant(dirtyDef))) || !dirtyTag.toBool()) return false;
    check(root->property("projectDirty").toBool(), "ZT92 discard fixture has actual unapplied engineering change");
    check(!open(source), "ZT92 dirty project requires explicit discard confirmation");
    auto* discard = root->findChild<QObject*>("openConfirmDiscard");
    if (!clickQmlButton(discard)) return false;
    QTest::qWait(150);
    if (!open(copy) || !openBindingForWidget(root, "metric-pressure")) return false;
    panel = findP15Panel(root);
    check(panel && panel->property("bindingProperty").toString() != "status"
         && panel->property("bindingTag").toString() != "draft.removed"
         && !root->property("bindingFormDrafts").toMap().contains(draftKey)
         && !root->property("projectDirty").toBool(),
         "ZT92 explicit discard does not resurrect old form on reopening the same project");
    return open(source) && (ensureCanvasLoaded(root), true);
}

// Qualification prototype only: record actual independently established
// cross-group fixture facts without changing any original assertion or wait.
static void recordPartitionBoundary(QObject* root, const QString& tmpPath, const QString& scope)
{
    const QString localRoot = QFileInfo(tmpPath).absolutePath();
    QVariantMap state;
    const QStringList keys = {"currentProject","currentProjectFilePath","projectReady","projectDirty",
        "selectedObjectId","activePageId","activeInspectorTab","objectBindings","lastCanvasWidgets",
        "_loadedPagesProjectId","_canvasLoadedProjectId","bindingEditorContext","bindingFormDrafts",
        "openTabs","objectTabs","lastSessionByPage","activeSessionKey","editorSessions"};
    for (const auto& key : keys) {
        auto value = root->property(key.toUtf8().constData());
        if (value.metaType().id() == qMetaTypeId<QJSValue>())
            value = value.value<QJSValue>().toVariant();
        state.insert(key,value);
    }
    auto* window = qobject_cast<QQuickWindow*>(root);
    if (window) state.insert("windowSize",QVariantList{window->width(),window->height()});
    auto* canvas = findCanvas(root);
    if (canvas) {
        for (auto key : {"canvasWidgets","_loadedPages","selectedWidgetId","currentPageId"}) {
            auto value = canvas->property(key);
            if (value.metaType().id() == qMetaTypeId<QJSValue>())
                value = value.value<QJSValue>().toVariant();
            state.insert(QStringLiteral("canvas.")+QString::fromLatin1(key),value);
        }
    }
    QFile f(tmpPath);
    if (f.open(QIODevice::ReadOnly)) state.insert("canonicalBytesSha256",
        QString::fromLatin1(QCryptographicHash::hash(f.readAll(),QCryptographicHash::Sha256).toHex()));
    auto text = QString::fromUtf8(QJsonDocument::fromVariant(state).toJson(QJsonDocument::Compact));
    text.replace(localRoot,QStringLiteral("$TESTDIR"));
    std::printf("PARTITION_BOUNDARY %s %s\n",qPrintable(scope),qPrintable(text));
}
int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    int group=0;
    for(const auto& arg: app.arguments()) if(arg.startsWith("--qualification-group=")) {
        bool ok=false;group=arg.mid(22).toInt(&ok);
        if(!ok || group<1 || group>7) return 2;
    }
    const auto finish=[&](int actual) {
        std::printf("PARTITION_GROUP %d %s (%d failures)\n",actual,g_failures?"FAIL":"PASS",g_failures);
        return g_failures?1:0;
    };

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

    // 正式类型夹具同样需要测试点位，否则新的 fail-closed 绑定规则会先于类型断言拒绝写入。
    {
        bool typedOk = false;
        QJsonObject typed = readCanonicalFromDisk(typedPath, &typedOk);
        check(typedOk, "R3-QA: formal-value-type fixture readable");
        ensureBindingTestTags(typed);
        QFile typedFile(typedPath);
        check(typedFile.open(QIODevice::WriteOnly | QIODevice::Truncate),
              "R3-QA: formal-value-type fixture writable");
        typedFile.write(QJsonDocument(typed).toJson(QJsonDocument::Indented));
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
        ensureBindingTestTags(seed);
        QFile sf(tmpPath);
        check(sf.open(QIODevice::WriteOnly | QIODevice::Truncate), "R2-QA: seeded temp .hy writable");
        sf.write(QJsonDocument(seed).toJson(QJsonDocument::Indented));
    }

    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    ProjectDocumentController controller;
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &controller);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) { check(false, "shell root did not load"); return 1; }
    QObject* root = engine.rootObjects().constFirst();
    if (root == nullptr || root->objectName() != QStringLiteral("HyDesignerShell")) {
        check(false, "root not HyDesignerShell"); return 1;
    }

    // 载入现存 canonical 工程（metric-pressure 既有 bm.pressure，targetProperty="value"）。
    check(QFile::exists(hyPath), "canonical .hy exists");
    // 打开注入真实测试点位的副本；原始样例保持只读，不改产品仓库资产。
    QMetaObject::invokeMethod(root, "openProjectAt", Q_ARG(QVariant, QVariant(tmpPath)));
    QTest::qWait(60);
    ensureCanvasLoaded(root);
    if (group == 0 || group == 1 || group == 5 || group == 6) {
    const bool workspaceIdentityOk = checkWorkspaceBindingIdentity(root, tmpPath, testDir.filePath("workspace-identity.hy"));
    check(workspaceIdentityOk, "ZT92 formal shell workspace/binding identity journey");
    // On a failed journey the active document/page is not guaranteed to be
    // tmpPath; subsequent legacy fixture assertions would be misleading.
    if (!workspaceIdentityOk) return 1;
    const bool staleDraftOk = checkStaleBindingDraft(root, tmpPath, testDir.filePath("stale-draft.hy"));
    check(staleDraftOk, "ZT92 stale draft revalidation and explicit discard journey");
    if (!staleDraftOk) return 1;
    if (app.arguments().contains("--workspace-identity-only")) {
        std::printf("ZT92 WORKSPACE IDENTITY %s (%d failures)\n", g_failures ? "FAIL" : "PASS", g_failures);
        return g_failures ? 1 : 0;
    }

        recordPartitionBoundary(root,tmpPath,"G1_TO_G2");
        if (group == 1) return finish(1);
    }
    if (group == 0 || group == 2 || group == 5 || group == 6) {
        recordPartitionBoundary(root,tmpPath,"G2_START");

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
              "bindings add: in-memory binding present (alarmState<-motor.status)");
        check(root->property("projectDirty").toBool(), "bindings add marks projectDirty");
        check(hasBinding(bms, QStringLiteral("value"), QString()), "bindings add: pre-existing value binding intact in memory");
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

    // 4) 停留在 bindings 时主工具栏保存也能持久化（跨页保存，#5）
    QMetaObject::invokeMethod(root, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("bindings"))));
    QTest::qWait(120);
    bind(root, QStringLiteral("metric-pressure"), QStringLiteral("pump.temperature"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    check(root->property("projectDirty").toBool(), "bindings bind marks projectDirty while on bindings");
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(hasBinding(bms, QStringLiteral("alarmState"), QStringLiteral("pump.temperature")),
              "bindings-stay save->reopen: binding from bindings persisted (alarmState<-pump.temperature)");
    }
    unbind(root, QStringLiteral("metric-pressure"), QStringLiteral("alarmState"));
    QTest::qWait(20);
    saveAndReopen(root, tmpPath);
    {
        QObject* canvas = findCanvas(root);
        const QVariantList bms = bindingsOf(canvas, QStringLiteral("metric-pressure"));
        check(!hasBinding(bms, QStringLiteral("alarmState"), QString()),
              "bindings-stay unbind->reopen: still not resurrected");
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
        // bindings 仅改 sourceRef（不传 fallback → 保留）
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

    // P0-1 / P0-3：工程身份保真（bindings commitProject 路径 + canvas 画布路径）+ 内部字段不进入 canonical
    {
        // P0-1：工程身份保真（bindings commitProject 路径 + canvas 画布路径）。
        // 不使用注入身份：验证修复后保存写出「当前已加载工程」的真实身份（修复前误用未定义的 root.projectId）。
        const QString curPid = root->property("currentProject").toMap().value(QStringLiteral("projectId")).toString();
        // bindings 路径：commitProject 用 currentProject 身份写出
        QVariant vret;
        QMetaObject::invokeMethod(root, "commitProject",
            Q_RETURN_ARG(QVariant, vret), Q_ARG(QVariant, QVariant(tmpPath)));
        check(vret.toBool(), "P0-1: commitProject saved with currentProject identity");
        QTest::qWait(40);
        // canvas 路径：主工具栏保存（当前停留在画布页）也写出正确身份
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
    // 1) bindings 真实控件提交路径 + 回退值类型保真
    testP15FallbackUserPaths(root, tmpPath);
    // 2) 真实 canonical 形状审计（before/after、修订与未知字段）
    testCanonicalDiskAudit(root, tmpPath);
        if (group == 6) return finish(6);
    }
    if (group == 0 || group == 2 || group == 5 || group == 7) {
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

        if (group == 2 || group == 5 || group == 7) return finish(group);
    }
    if (group == 0 || group == 3) {
    // ===== #3073 R3：云端 Owner 审查决定的两个剩余反例 =====
    // A) 正式 valueType 与下拉类型一致性（真实 bindings 控件 → 保存 → 磁盘 → 重开）。
    testFormalValueTypeConsistency(root, typedPath);
    // A') 绕过 UI 的 QML 保存层守卫独立反例（直接注入矛盾 valueType/fallback 对）。
    testQmlMergeTypeGuard(root);
    // Ordinary Tag path semantics: absence preserves a formal quality path;
    // an explicit empty editor path means the actual value, not an invalid /1 path.
    {
        const QString base = QStringLiteral(
            "[{\"id\":\"bm.path\","
            "\"targetProperty\":\"value\",\"sourceType\":\"tag\",\"sourceRef\":\"pressure\","
            "\"sourcePath\":\"quality\",\"enabled\":true}]");
        const auto checkPath = [&](const QString& overlay, const QString& expected) {
            QVariant returned;
            const bool invoked = QMetaObject::invokeMethod(root, "mergeBindingsForSaveFromJson",
                Q_RETURN_ARG(QVariant, returned), Q_ARG(QVariant, QVariant(base)),
                Q_ARG(QVariant, QVariant(overlay)));
            const QVariantList models = QJsonDocument::fromJson(returned.toString().toUtf8()).array().toVariantList();
            check(invoked && models.size() == 1
                && models.first().toMap().value(QStringLiteral("sourcePath")).toString() == expected,
                "binding merge preserves omitted path and normalizes explicit value-path selection");
        };
        checkPath(QStringLiteral("{\"obj-p4\":[{\"targetProperty\":\"value\",\"sourceRef\":\"pressure\"}]}"),
                  QStringLiteral("quality"));
        checkPath(QStringLiteral("{\"obj-p4\":[{\"targetProperty\":\"value\",\"sourceRef\":\"pressure\",\"sourcePath\":\"\"}]}"),
                  QStringLiteral("value"));
    }
        if (group == 3) return finish(3);
    }
    if (group == 0 || group == 4) {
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
    // #3109 显式升级入口的即时保存/重开一致性（云端 2026-12-04 数据保护反例）。
    const QString upgradePath = testDir.filePath(QStringLiteral("asset-explicit-upgrade.hy"));
    writeExplicitUpgradeScenario(upgradePath);
    testExplicitUpgradeBaseline(root, upgradePath);
    // #3073 最新整改（未访问页投影保真 + bindings 独立新增，红→绿）。
    const QString uppfPath = testDir.filePath(QStringLiteral("uppf-twopage.hy"));
    writeTwoPageScenario(uppfPath);
    testUnvisitedPageProjectionFidelity(root, uppfPath);
    const QString bindingsPageAddPath = testDir.filePath(QStringLiteral("bindingsPage-add-unbind.hy"));
    writeP15AddScenario(bindingsPageAddPath);
    testP15IndependentAddThenUnbind(root, bindingsPageAddPath);

        if (group == 4) return finish(4);
    }
    if (g_failures == 0)
        std::printf("BINDING-LIFECYCLE PASS\n");
    else
        std::printf("BINDING-LIFECYCLE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
