// #1177 ENG-P0 失败反例 + 修复验证：P15 Binding 完整生命周期。
// 经真实 ProjectDocumentController + 真实 P11 画布（非测试替身）走通：
//   新增 → 保存 → 重开（同进程模拟重开，等价真实 .hy 往返）
//   修改 sourceRef → 保存 → 重开
//   解除绑定 → 保存 → 重开（必须不恢复已解除实例绑定）
//   停留在 P15 时主工具栏保存也能持久化（跨页保存）
//   两个对象分别绑定同一 targetProperty（互不串台）
//   已有 BindingModel 稳定 id 保真（bm.pressure 跨保存不变）
//   写入失败保护（失败不清除 dirty、不丢编辑）、连续保存幂等、跨对象负例
// 注意：本测试为 offscreen headless（QT_QPA_PLATFORM=offscreen），属「同进程模拟重开」，
// 不等于「实际进程退出→新进程打开」或「真实 GUI 操作」；后两者需真实窗口环境，本环境未验证。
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
    // 场景 6b：经真实类型下拉的 onActivated 选择「文本」，即使正式模型是 double，也保留字符串。
    seedObjectBinding(root, oid, tp, QStringLiteral("motor.status"), 12);
    resetEditor(QStringLiteral("double"));
    typeCombo->setProperty("currentIndex", 3);
    const bool comboActivated =
        QMetaObject::invokeMethod(typeCombo, "activated", Q_ARG(int, 3))
        || QMetaObject::invokeMethod(typeCombo, "activated", Q_ARG(QVariant, QVariant(3)));
    check(comboActivated, "R2-P15(强制文本): real type ComboBox onActivated fired");
    check(panel->property("bindingFallbackTypeMode").toString() == QStringLiteral("string"),
          "R2-P15(强制文本): type mode actually switched to string");
    field->setProperty("text", QStringLiteral("5"));
    check(submitViaUi(), "R2-P15(强制文本): apply button clicked");
    {
        const QVariant fb = fallbackOf(root, oid, tp);
        check(fb.isValid() && fb.typeId() == QMetaType::QString && fb.toString() == QStringLiteral("5"),
              "R2-P15(强制文本): explicit text type keeps \"5\" as string");
    }
    // 磁盘反例：合法数字字符串 "5" 保存后必须仍是 JSON string。
    // 旧版 mergeBindingsForSave 的「数字字符串猜测」会把它转回数值 5；此断言能检出该退化。
    check(saveActivePage(root), "R2-P15(强制文本): saveActivePage returned true");
    QTest::qWait(60);
    {
        bool ok = false;
        const QJsonObject doc = readCanonicalFromDisk(tmpPath, &ok);
        const QJsonObject model = canonicalBindingModel(findCanonicalItem(doc, oid), tp);
        const QJsonValue fb = model.value(QStringLiteral("options")).toObject().value(QStringLiteral("fallback"));
        check(ok && !model.isEmpty() && fb.isString() && fb.toString() == QStringLiteral("5"),
              "R2-P15(强制文本/disk): legal numeric-looking string \"5\" stays JSON string (no numeric guessing)");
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
    const QString wfailDir = testDir.filePath(QStringLiteral("huayan_wfail"));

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

    if (g_failures == 0)
        std::printf("BINDING-LIFECYCLE PASS\n");
    else
        std::printf("BINDING-LIFECYCLE FAIL (%d)\n", g_failures);
    return g_failures == 0 ? 0 : 1;
}
