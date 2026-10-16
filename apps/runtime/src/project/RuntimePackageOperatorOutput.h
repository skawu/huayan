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

} // namespace huayan::runtime::operator_ui
