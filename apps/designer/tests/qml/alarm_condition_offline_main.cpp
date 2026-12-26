#include "engineering_helpers.h"
#include "projectdocumentcontroller.h"

#include <QFile>
#include <QGuiApplication>
#include <QQuickItem>
#include <QQuickWindow>
#include <QTemporaryDir>
#include <QTest>
#include <QSGRendererInterface>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QJSValue>
#include <limits>

namespace {
QQuickItem* namedItem(QQuickItem* parent, const QString& name)
{
    if (!parent) return nullptr;
    if (parent->objectName() == name && parent->isVisible()) return parent;
    for (auto* child : parent->childItems())
        if (auto* found = namedItem(child, name)) return found;
    return nullptr;
}
QQuickItem* item(QQuickWindow* win, const QString& name)
{
    return namedItem(win->contentItem(), name);
}
bool click(QQuickWindow* win, const QString& name)
{
    auto* button = item(win, name);
    if (!button || !button->isEnabled()) return false;
    const QPoint point = button->mapToItem(win->contentItem(),
        QPointF(button->width()/2, button->height()/2)).toPoint();
    QTest::mouseClick(win, Qt::LeftButton, Qt::NoModifier, point);
    QTest::qWait(100);
    return true;
}
bool choose(QQuickWindow* win, const QString& name, int index)
{
    if (!click(win, name)) return false;
    QTest::keyClick(win, Qt::Key_Home);
    for (int i = 0; i < index; ++i) QTest::keyClick(win, Qt::Key_Down);
    QTest::keyClick(win, Qt::Key_Return);
    QTest::qWait(100);
    return item(win,name)->property("currentIndex").toInt() == index;
}
bool typeText(QQuickWindow* win, const QString& name, const QString& value)
{
    if (!click(win,name)) return false;
    QTest::keyClick(win, Qt::Key_A, Qt::ControlModifier);
    QTest::keyClick(win, Qt::Key_Backspace);
    for (QChar c : value) QTest::keyClick(win, c.toLatin1());
    QTest::qWait(40);
    return item(win,name)->property("text").toString() == value;
}
QByteArray bytes(const QString& path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}
QString resultText(QQuickWindow* win)
{
    const auto* r = item(win, QStringLiteral("alarmConditionResult"));
    return r ? r->property("text").toString() : QString();
}
}

int main(int argc, char** argv)
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    QTemporaryDir dir;
    const QString source = QStringLiteral(HUAYAN_SOURCE_ROOT)
        + QStringLiteral("/examples/projects/tank-level-monitoring-canonical.hy");
    const QString project = dir.filePath(QStringLiteral("condition-rule.hy"));
    eng::check(QFile::copy(source, project), "copy canonical tank project fixture");
    ProjectDocumentController ctrl;
    QQmlApplicationEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));
    engine.rootContext()->setContextProperty(QStringLiteral("projectDocumentController"), &ctrl);
    engine.load(QUrl(QStringLiteral("qrc:/apps/designer/qml/app/HyDesignerApp.qml")));
    if (engine.rootObjects().isEmpty()) return 1;
    auto* window = qobject_cast<QQuickWindow*>(engine.rootObjects().constFirst());
    window->setWidth(1920); window->setHeight(1080); window->show();
    QTest::qWait(250);
    eng::check(eng::invokeBool(window, "openProjectAt", QVariant(project)), "open through actual Designer shell");
    QTest::qWait(150);
    QMetaObject::invokeMethod(window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("alarmRules"))));
    QTest::qWait(300);
    const int before = ctrl.editingRevision();
    eng::check(click(window,"alarmConditionNew") && choose(window,"alarmConditionTag",0)
        && choose(window,"alarmConditionOperator",2)
        && typeText(window,"alarmConditionThreshold","10"), "real controls configure numeric point >= 10");
    eng::check(click(window,"alarmConditionSave"), "real Apply writes authority");
    const auto doc = ctrl.editingDocument();
    const auto p = doc.value("project").toMap();
    const auto rules = p.value("alarmRules").toList();
    eng::check(ctrl.editingRevision() == before + 1 && !rules.isEmpty() && window->property("projectDirty").toBool(), "one authoritative editing revision added");
    if (rules.isEmpty()) return 1;
    const auto rule = rules.last().toMap();
    const QString id = rule.value("id").toString();
    eng::check(!id.isEmpty() && rule.value("condition").toString() == ">="
        && rule.value("threshold").toDouble() == 10.0, "canonical rule ID and comparison exact");
    const int revision = ctrl.editingRevision();
    const auto stored = bytes(project);
    eng::check(typeText(window,"alarmConditionSample","10") && click(window,"alarmConditionTrial")
        && resultText(window).startsWith(QStringLiteral("条件满足")), "real equal boundary >= evaluates true");
    eng::check(typeText(window,"alarmConditionSample","9") && click(window,"alarmConditionTrial")
        && resultText(window).startsWith(QStringLiteral("条件不满足")), "real below boundary evaluates false");
    eng::check(typeText(window,"alarmConditionSample","") && click(window,"alarmConditionTrial")
        && resultText(window).startsWith(QStringLiteral("未知")), "missing sample remains unknown");
    eng::check(typeText(window,"alarmConditionSample","abc") && click(window,"alarmConditionTrial")
        && resultText(window).startsWith(QStringLiteral("未知")), "wrong sample type remains unknown");
    eng::check(ctrl.editingDocument() == doc && ctrl.editingRevision() == revision
        && bytes(project) == stored, "trial never mutates or writes canonical engineering data");
    eng::check(ctrl.saveEditingAlarmCondition(id, rule.value("tagName").toString(), "bogus", "10", revision).isEmpty()
        && ctrl.editingRevision() == revision, "unsupported condition rejected without mutation");
    eng::check(ctrl.trialEditingAlarmCondition(id, "10", revision-1).value("state").toString() == "unknown",
        "stale revision cannot be replayed as current");
    eng::check(typeText(window,"alarmConditionSample","10") && click(window,"alarmConditionTrial"),
        "new trial shows evidence");
    eng::check(ctrl.saveEditingAlarmCondition(id, rule.value("tagName").toString(), "<", "10", revision).value("id").toString() == id
        && ctrl.editingRevision() == revision+1, "rule edit preserves stable canonical identity");
    QTest::qWait(100);
    eng::check(resultText(window) == QStringLiteral("未试算"), "actual engineering revision clears old trial result");
    eng::check(click(window,"topbar-save") && !window->property("projectDirty").toBool(), "real normal Save commits rule and clears dirty flag");
    const auto persisted = QJsonDocument::fromJson(bytes(project)).object()
        .value("content").toObject().value("monitoring").toObject().value("alarmRules").toArray();
    eng::check(!persisted.isEmpty() && persisted.last().toObject().value("id").toString() == id
        && persisted.last().toObject().value("condition").toString() == "<", "canonical monitoring rule persisted");
    eng::check(eng::invokeBool(window, "openProjectAt", QVariant(project)), "reopen saved project through real shell");
    QTest::qWait(180);
    const auto restored = ctrl.editingDocument().value("project").toMap().value("alarmRules").toList();
    eng::check(!restored.isEmpty() && restored.last().toMap().value("id").toString() == id,
        "reopened rule retains identity");
    eng::check(ctrl.trialEditingAlarmCondition(id, "10", ctrl.editingRevision()).value("state").toString() == "false",
        "reopened rule has edited condition semantics");
    // The installed project fixture has a real Int64 tag overflow_status;
    // exercise the actual Designer input, not an invented conversion helper.
    QMetaObject::invokeMethod(window, "activatePage", Q_ARG(QVariant, QVariant(QStringLiteral("alarmRules"))));
    QTest::qWait(250);
    eng::check(click(window,"alarmConditionNew") && choose(window,"alarmConditionTag",2)
        && choose(window,"alarmConditionOperator",2) && typeText(window,"alarmConditionThreshold","0")
        && click(window,"alarmConditionSave"), "real controls configure existing Int64 overflow_status >= 0");
    const auto intRules = ctrl.editingDocument().value("project").toMap().value("alarmRules").toList();
    if (intRules.isEmpty()) return 1;
    const auto intRule = intRules.last().toMap();
    const QString intId = intRule.value("id").toString();
    eng::check(!intId.isEmpty() && intId != id && intRule.value("tagName") == "overflow_status",
        "actual Int64 rule binds the existing canonical point");
    const auto intDoc = ctrl.editingDocument();
    const int intRevision = ctrl.editingRevision();
    const auto priorBytes = bytes(project);
    auto uiSample = [&](const char* text, const QString& expected, const char* message) {
        eng::check(typeText(window,"alarmConditionSample",QString::fromLatin1(text))
            && click(window,"alarmConditionTrial") && resultText(window).startsWith(expected), message);
    };
    uiSample("9223372036854775807", QStringLiteral("条件满足"), "real UI accepts signed Int64 maximum");
    uiSample("-9223372036854775808", QStringLiteral("条件不满足"), "real UI accepts signed Int64 minimum");
    uiSample("9223372036854775808", QStringLiteral("未知"), "real UI upper overflow is unknown");
    uiSample("-9223372036854775809", QStringLiteral("未知"), "real UI lower overflow is unknown");
    uiSample("1e30", QStringLiteral("未知"), "real UI huge exponent is unknown");
    uiSample("1.5", QStringLiteral("未知"), "real UI fractional Int64 sample is unknown");
    for (const QString& invalid : {QStringLiteral("+"), QStringLiteral("-"), QStringLiteral("1.0"),
            QStringLiteral("1e3"), QStringLiteral("0x10"), QStringLiteral("1,000"), QStringLiteral("bad")}) {
        const auto result = ctrl.trialEditingAlarmCondition(intId, invalid, intRevision);
        eng::check(result.value("state") == "unknown" && result.value("reason").toString().contains("Int64")
            && !result.contains("sample"), "illegal Int64 literal gives explainable unknown, not a numeric result");
    }
    auto checkInteger = [&](const QString& literal, qint64 exact, const char* expected) {
        const auto result = ctrl.trialEditingAlarmCondition(intId, literal, intRevision);
        eng::check(result.value("state") == QString::fromLatin1(expected)
            && result.value("sampleText") == literal
            && result.value("sample").toDouble() == QVariant::fromValue(exact).toDouble(),
            "exact Int64 parse retains original evidence and matches Runtime typed conversion");
    };
    checkInteger(QStringLiteral("9223372036854775806"), std::numeric_limits<qint64>::max()-1, "true");
    checkInteger(QStringLiteral("-9223372036854775807"), std::numeric_limits<qint64>::min()+1, "false");
    checkInteger(QStringLiteral("+00017"), 17, "true");
    checkInteger(QStringLiteral("-1"), -1, "false");
    eng::check(ctrl.editingDocument() == intDoc && ctrl.editingRevision() == intRevision
        && bytes(project) == priorBytes, "Int64 UI and invalid samples never mutate project or saved bytes");

    // >2^53 is allowed when it is a valid Int64. Runtime's existing typed
    // QVariant -> double comparison may round non-exactly representable input;
    // compare *the same conversion*, not an invented integer comparator.
    eng::check(ctrl.saveEditingAlarmCondition(intId, "overflow_status", ">", "9007199254740992", intRevision)
        .value("id").toString() == intId, "update real Int64 rule comparison boundary");
    const auto r2 = ctrl.editingRevision();
    for (const qint64 exact : {qint64(9007199254740991LL), qint64(9007199254740992LL),
            qint64(9007199254740993LL), qint64(9007199254740994LL)}) {
        const QString text = QString::number(exact);
        const auto result = ctrl.trialEditingAlarmCondition(intId, text, r2);
        const double runtimeValue = QVariant::fromValue(exact).toDouble();
        const QString runtimeState = runtimeValue > 9007199254740992.0 ? "true" : "false";
        eng::check(result.value("state") == runtimeState && result.value("sampleText") == text
            && result.value("sample").toDouble() == runtimeValue,
            "above/below 2^53 valid Int64 agrees with existing Runtime double comparison");
    }
    std::printf(eng::g_failures == 0 ? "ALARM-CONDITION-OFFLINE PASS\n" : "ALARM-CONDITION-OFFLINE FAIL (%d)\n", eng::g_failures);
    return eng::g_failures == 0 ? 0 : 1;
}
