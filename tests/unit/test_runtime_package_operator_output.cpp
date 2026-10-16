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

    void onlyRequestedOperationCanSucceed()
    {
        using huayan::runtime::operator_ui::isAcceptedCliOperationStatus;
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("environment"), QStringLiteral("environment_selected")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("environment"), QStringLiteral("no_environment")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("configure-mqtt"), QStringLiteral("environment_saved")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("activate"), QStringLiteral("activated")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("reactivate"), QStringLiteral("activated")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("recover"), QStringLiteral("active_recovered")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("recover"), QStringLiteral("no_active")));
        QVERIFY(isAcceptedCliOperationStatus(
            QStringLiteral("run-plan"), QStringLiteral("plan_ready")));

        // Wrong but individually successful statuses must never complete
        // another operation's UI lifecycle or advance quick-start.
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("activate"), QStringLiteral("environment_selected")));
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("configure-mqtt"), QStringLiteral("activated")));
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("recover"), QStringLiteral("plan_ready")));
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("run-plan"), QStringLiteral("active_recovered")));
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("environment"), QStringLiteral("environment_saved")));
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("activate"), QStringLiteral("recovery_required")));
        QVERIFY(!isAcceptedCliOperationStatus(
            QStringLiteral("unknown-operation"), QStringLiteral("activated")));
    }

    void acceptedStatusesStillRequireCompleteOwnedIdentity()
    {
        using huayan::runtime::operator_ui::isCompleteCliOperationResult;
        const QString env = QStringLiteral(
            "status=environment_selected profile=local-runtime revision=3 "
            "endpoint=tcp://site:1883 path_kind=local_config");
        QVERIFY(isCompleteCliOperationResult(
            QStringLiteral("environment"),
            QStringLiteral("environment_selected"), env));
        QVERIFY(isCompleteCliOperationResult(
            QStringLiteral("configure-mqtt"),
            QStringLiteral("environment_saved"),
            QStringLiteral("status=environment_saved revision=4 endpoint=tcp://site:1883")));
        QVERIFY(isCompleteCliOperationResult(
            QStringLiteral("environment"), QStringLiteral("no_environment"),
            QStringLiteral("status=no_environment profile=local-runtime")));
        QVERIFY(isCompleteCliOperationResult(
            QStringLiteral("recover"), QStringLiteral("no_active"),
            QStringLiteral("status=no_active")));

        const QString activated = QStringLiteral(
            "status=activated packageId=s0-reference-pump packageDigest=")
            + QString(64, QLatin1Char('a'));
        const QString recovered = QStringLiteral(
            "status=active_recovered packageId=s0-reference-pump packageDigest=")
            + QString(64, QLatin1Char('a'));
        QVERIFY(isCompleteCliOperationResult(
            QStringLiteral("activate"), QStringLiteral("activated"), activated));
        QVERIFY(isCompleteCliOperationResult(
            QStringLiteral("recover"), QStringLiteral("active_recovered"), recovered));

        // Even exit code 0 and a recognized success status do not establish
        // site configuration or package identity when the CLI record is empty.
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("environment"),
            QStringLiteral("environment_selected"),
            QStringLiteral("status=environment_selected profile=local-runtime")));
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("configure-mqtt"), QStringLiteral("environment_saved"),
            QStringLiteral("status=environment_saved revision=0 endpoint=tcp://site:1883")));
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("configure-mqtt"), QStringLiteral("environment_saved"),
            QStringLiteral("status=environment_saved revision=4")));
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("activate"), QStringLiteral("activated"),
            QStringLiteral("status=activated packageId=s0-reference-pump")));
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("recover"), QStringLiteral("active_recovered"),
            QStringLiteral("status=active_recovered packageId=s0-reference-pump packageDigest=BAD")));
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("activate"), QStringLiteral("activated"),
            QStringLiteral("status=environment_selected revision=3 endpoint=tcp://site:1883")));
        QVERIFY(!isCompleteCliOperationResult(
            QStringLiteral("activate"), QStringLiteral("environment_selected"), env));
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
