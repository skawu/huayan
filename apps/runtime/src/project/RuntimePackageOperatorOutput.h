#pragma once

#include <QRegularExpression>
#include <QString>

namespace huayan::runtime::operator_ui {

// The Runtime engine emits status and its scalar attributes on ONE line:
// status=environment_selected profile=... revision=... endpoint=...
// Only that status line is an authority for scalar CLI fields; diagnostics
// and subsequent executionPlanJson lines must not supply replacement tokens.
inline QString extractCliOutputToken(const QString& output, const QString& key)
{
    if (key.isEmpty()) return {};
    const QString line = output.section(QLatin1Char('\n'), 0, 0).trimmed();
    if (!line.startsWith(QStringLiteral("status="))) return {};
    const QRegularExpression token(
        QStringLiteral("(?:^|\\s)") + QRegularExpression::escape(key)
        + QStringLiteral("=([^\\s]+)"));
    return token.match(line).captured(1);
}

// A process exit code alone is not successful admission: a CLI action must
// return its own well-defined success state. In particular, environment query
// results must never be interpreted as successful package activation.
inline bool isAcceptedCliOperationStatus(const QString& operation,
                                         const QString& status)
{
    if (operation == QStringLiteral("environment"))
        return status == QStringLiteral("environment_selected")
            || status == QStringLiteral("no_environment");
    if (operation == QStringLiteral("configure-mqtt"))
        return status == QStringLiteral("environment_saved");
    if (operation == QStringLiteral("activate")
        || operation == QStringLiteral("reactivate"))
        return status == QStringLiteral("activated");
    if (operation == QStringLiteral("recover"))
        return status == QStringLiteral("active_recovered")
            || status == QStringLiteral("no_active");
    if (operation == QStringLiteral("run-plan"))
        return status == QStringLiteral("plan_ready");
    return false;
}

} // namespace huayan::runtime::operator_ui
