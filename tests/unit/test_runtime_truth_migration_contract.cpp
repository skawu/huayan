#include <QtTest/QtTest>

#include <QFile>
#include <QString>

namespace {

QString readSource(const QString& relativePath)
{
    const QString path = QStringLiteral(HUAYAN_SOURCE_ROOT) + QLatin1Char('/') + relativePath;
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        return {};
    }
    return QString::fromUtf8(file.readAll());
}

QString functionSlice(const QString& source,
                      const QString& signature,
                      const QString& nextSignature)
{
    const qsizetype begin = source.indexOf(signature);
    if (begin < 0) return {};
    const qsizetype end = source.indexOf(nextSignature, begin + signature.size());
    return end < 0 ? source.mid(begin) : source.mid(begin, end - begin);
}

} // namespace

class RuntimeTruthMigrationContractTest : public QObject
{
    Q_OBJECT

private slots:
    void realMqttProjectionDoesNotOwnCurrentState()
    {
        const QString source = readSource(
            QStringLiteral("apps/runtime/src/dashboard/MqttDataBridge.cpp"));
        QVERIFY2(!source.isEmpty(), "MqttDataBridge.cpp must be readable");

        const QString body = functionSlice(
            source,
            QStringLiteral("void MqttDataBridge::onPortTagUpdate"),
            QStringLiteral("void MqttDataBridge::onPortSourceUpdate"));
        QVERIFY2(!body.isEmpty(), "onPortTagUpdate must remain an explicit seam");
        QVERIFY2(body.contains(QStringLiteral("emit tagUpdated")),
                 "real adapter sample must be projected toward Runtime authority");
        QVERIFY2(!body.contains(QStringLiteral("m_tagData")),
                 "real adapter sample must not populate MqttDataBridge local current-state cache");
    }

    void s0ConnectionIndicatorReadsOnlyTheCanonicalCurrentState()
    {
        // This is a source-wiring regression. Runtime/Qt/MQTT behavior still
        // requires real build and executable test evidence at the exact head.
        const QString source = readSource(QStringLiteral("apps/runtime/src/main.cpp"));
        QVERIFY2(!source.isEmpty(), "Runtime composition root must be readable");
        const QString callback = functionSlice(
            source,
            QStringLiteral("QObject::connect(tagService, &ITagService::tagRuntimeStateChanged"),
            QStringLiteral("QObject::connect(mqttDataBridge, &huayan::dashboard::MqttDataBridge::tagUpdated"));
        QVERIFY2(callback.contains(QStringLiteral("getTagCurrentState(tagPath)")),
                 "S0 must read canonical TagService current-state");
        QVERIFY2(callback.contains(QStringLiteral("state.value(QStringLiteral(\"connectivity\"))")),
                 "S0 connection indicator must project canonical connectivity");

        const QString transportConnection = functionSlice(
            source,
            QStringLiteral("// #1438 finding 3"),
            QStringLiteral("engine.rootContext()->setContextProperty(QStringLiteral(\"s0TrialBundle\")"));
        QVERIFY2(!transportConnection.isEmpty(), "Runtime source-connectivity seam missing");
        QVERIFY2(transportConnection.contains(QStringLiteral("applySourceConnectivity")),
                 "MQTT state must still flow into the canonical authority");
        QVERIFY2(!transportConnection.contains(QStringLiteral("s0Bridge->setConnected")),
                 "MQTT state must not directly update a second S0 connection source");
    }

    void rejectedRunPlanAndReinspectionRevokePreviousS0Session()
    {
        const QString source = readSource(QStringLiteral(
            "apps/runtime/qml/trialbundle/TrialBundleMonitorPage.qml"));
        QVERIFY2(!source.isEmpty(), "S0 monitoring page must be readable");

        const QString failureBranch = functionSlice(
            source, QStringLiteral("operation === \"run-plan\" && !succeeded"),
            QStringLiteral("if (operation === \"recover\""));
        QVERIFY2(failureBranch.contains(QStringLiteral("root.stopConnection(false)")),
                 "a rejected run-plan must disarm the previous live session");

        const QString refresh = functionSlice(
            source, QStringLiteral("function refreshLocalState(startupCheck)"),
            QStringLiteral("function beginActivePlan()"));
        QVERIFY2(refresh.contains(QStringLiteral(
            "if (selectedPackageMonitoring || connectRequested)")),
            "durable-state reinspection must check for an old active session");
        QVERIFY2(refresh.contains(QStringLiteral("stopConnection(false)")),
                 "reinspection cannot leave old MQTT monitoring active");
    }

    void bindingWithoutRuntimeAuthorityFailsClosed()
    {
        const QString source = readSource(
            QStringLiteral("src/common/core/services/impl/bindingengine.cpp"));
        QVERIFY2(!source.isEmpty(), "bindingengine.cpp must be readable");

        const qsizetype guard = source.indexOf(QStringLiteral("if (!m_dataBridge)"));
        QVERIFY2(guard >= 0, "BindingEngine must explicitly guard missing Runtime authority");
        const qsizetype nextGuard = source.indexOf(
            QStringLiteral("if (tagName.isEmpty())"), guard + 1);
        QVERIFY(nextGuard > guard);
        const QString body = source.mid(guard, nextGuard - guard);
        QVERIFY2(body.contains(QStringLiteral("RuntimeDataAuthorityUnavailable")),
                 "missing Runtime authority must have stable diagnostic semantics");
        QVERIFY2(body.contains(QStringLiteral("emit bindingFailed")),
                 "missing Runtime authority must emit bindingFailed");
        QVERIFY2(body.contains(QStringLiteral("return;")),
                 "missing Runtime authority must stop before target mutation");
        QVERIFY2(!body.contains(QStringLiteral("__mock__")),
                 "BindingEngine must never mint a mock value when Runtime authority is absent");
        QVERIFY2(!body.contains(QStringLiteral("setProperty")),
                 "BindingEngine must not mutate target property when Runtime authority is absent");
    }
};

QTEST_MAIN(RuntimeTruthMigrationContractTest)
#include "test_runtime_truth_migration_contract.moc"
