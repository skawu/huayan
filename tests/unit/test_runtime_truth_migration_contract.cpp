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
