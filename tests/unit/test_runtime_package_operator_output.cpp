#include <QObject>
#include <QTest>

#include "project/RuntimePackageOperatorOutput.h"

class TestRuntimePackageOperatorOutput final : public QObject
{
    Q_OBJECT

private slots:
    void readsInlineEnvironmentSelectionTokens()
    {
        const QString output = QStringLiteral(
            "status=environment_selected profile=local-runtime revision=7 "
            "endpoint=tcp://site-broker:1883 path_kind=local_config "
            "secretValuesDisplayed=false\n");
        using huayan::runtime::operator_ui::extractCliOutputToken;
        QCOMPARE(extractCliOutputToken(output, QStringLiteral("revision")),
                 QStringLiteral("7"));
        QCOMPARE(extractCliOutputToken(output, QStringLiteral("endpoint")),
                 QStringLiteral("tcp://site-broker:1883"));
        QCOMPARE(extractCliOutputToken(output, QStringLiteral("profile")),
                 QStringLiteral("local-runtime"));
    }

    void readsInlineSavedEnvironmentAndActivationTokens()
    {
        using huayan::runtime::operator_ui::extractCliOutputToken;
        const QString saved = QStringLiteral(
            "status=environment_saved profile=local-runtime bindingSetId=pump "
            "revision=8 endpoint=tcp://new-broker:1884 activePackageUnchanged=true\n");
        QCOMPARE(extractCliOutputToken(saved, QStringLiteral("revision")),
                 QStringLiteral("8"));
        QCOMPARE(extractCliOutputToken(saved, QStringLiteral("endpoint")),
                 QStringLiteral("tcp://new-broker:1884"));

        const QString activated = QStringLiteral(
            "status=activated packageId=s0-reference-pump "
            "packageDigest=abc applicationExecutionStarted=false\n");
        QCOMPARE(extractCliOutputToken(activated, QStringLiteral("packageId")),
                 QStringLiteral("s0-reference-pump"));
    }

    void statusMustComeFromTheFirstStdoutRecord()
    {
        using huayan::runtime::operator_ui::extractCliOutputToken;
        QCOMPARE(extractCliOutputToken(
                     QStringLiteral("status=active_recovered packageId=s0-reference-pump\n"),
                     QStringLiteral("status")),
                 QStringLiteral("active_recovered"));
        // An error detail, a forged later status, or an empty stdout must
        // never manufacture an accepted Runtime operation.
        QVERIFY(extractCliOutputToken(
                    QStringLiteral("detail=failed\nstatus=activated packageId=forged"),
                    QStringLiteral("status")).isEmpty());
        QVERIFY(extractCliOutputToken(
                    QStringLiteral(""), QStringLiteral("status")).isEmpty());
        QVERIFY(extractCliOutputToken(
                    QStringLiteral("output=none\nstatus=plan_ready"),
                    QStringLiteral("status")).isEmpty());
    }

    void rejectsMissingPrefixedAndNonStatusFields()
    {
        using huayan::runtime::operator_ui::extractCliOutputToken;
        const QString output = QStringLiteral(
            "status=no_environment profile=local-runtime nonrevision=123\n"
            "revision=999 endpoint=tcp://untrusted:1883\n");
        QVERIFY(extractCliOutputToken(output, QStringLiteral("revision")).isEmpty());
        QVERIFY(extractCliOutputToken(output, QStringLiteral("endpoint")).isEmpty());
        QVERIFY(extractCliOutputToken(output, QStringLiteral("")).isEmpty());
        QVERIFY(extractCliOutputToken(
            QStringLiteral("diagnostic=failed revision=3"), QStringLiteral("revision"))
                    .isEmpty());
    }
};

QTEST_APPLESS_MAIN(TestRuntimePackageOperatorOutput)
#include "test_runtime_package_operator_output.moc"
