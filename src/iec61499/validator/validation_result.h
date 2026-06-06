#ifndef HUAYAN_IEC61499_VALIDATOR_VALIDATION_RESULT_H
#define HUAYAN_IEC61499_VALIDATOR_VALIDATION_RESULT_H

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QString>

/// @brief 单个验证问题
///
/// 描述 FB 网络静态验证过程中发现的一个问题。
/// 包含严重级别、消息和关联的 FB 名称。
struct ValidationIssue
{
    enum class Severity {
        ERROR,   ///< 阻止执行的结构性问题
        WARNING, ///< 可能出错但不会阻止执行的潜在问题
        INFO     ///< 建议性信息
    };

    Severity severity = Severity::INFO;
    QString message;     ///< 简短问题描述
    QString sourceFb;    ///< 关联的功能块名称（可为空）
    QString detail;      ///< 详细说明

    static QString severityToString(Severity s)
    {
        switch (s) {
        case Severity::ERROR:   return QStringLiteral("ERROR");
        case Severity::WARNING: return QStringLiteral("WARNING");
        case Severity::INFO:    return QStringLiteral("INFO");
        }
        return QStringLiteral("UNKNOWN");
    }

    static Severity severityFromString(const QString &s)
    {
        if (s == QStringLiteral("ERROR"))   return Severity::ERROR;
        if (s == QStringLiteral("WARNING")) return Severity::WARNING;
        return Severity::INFO;
    }

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("severity")]  = severityToString(severity);
        obj[QStringLiteral("message")]   = message;
        obj[QStringLiteral("sourceFb")]  = sourceFb;
        obj[QStringLiteral("detail")]    = detail;
        return obj;
    }
};

/// @brief 验证结果集合
///
/// 包含一次验证运行中收集的所有问题。
/// 支持人类可读文本输出和机器可读 JSON 输出。
struct ValidationResult
{
    QList<ValidationIssue> issues;

    bool hasErrors() const
    {
        for (const auto &i : issues) {
            if (i.severity == ValidationIssue::Severity::ERROR)
                return true;
        }
        return false;
    }

    bool hasWarnings() const
    {
        for (const auto &i : issues) {
            if (i.severity == ValidationIssue::Severity::WARNING)
                return true;
        }
        return false;
    }

    int countBySeverity(ValidationIssue::Severity s) const
    {
        int c = 0;
        for (const auto &i : issues) {
            if (i.severity == s) ++c;
        }
        return c;
    }

    void addError(const QString &msg, const QString &fb = {},
                  const QString &detail = {})
    {
        issues.append({ValidationIssue::Severity::ERROR, msg, fb, detail});
    }

    void addWarning(const QString &msg, const QString &fb = {},
                    const QString &detail = {})
    {
        issues.append({ValidationIssue::Severity::WARNING, msg, fb, detail});
    }

    void addInfo(const QString &msg, const QString &fb = {},
                 const QString &detail = {})
    {
        issues.append({ValidationIssue::Severity::INFO, msg, fb, detail});
    }

    void merge(const ValidationResult &other)
    {
        issues.append(other.issues);
    }

    /// @brief 人类可读的文本输出
    QString toText() const
    {
        QString out;
        const int nErr = countBySeverity(ValidationIssue::Severity::ERROR);
        const int nWarn = countBySeverity(ValidationIssue::Severity::WARNING);
        const int nInfo = countBySeverity(ValidationIssue::Severity::INFO);

        out += QStringLiteral("Validation Result:\n");
        out += QStringLiteral("  Errors:   %1\n").arg(nErr);
        out += QStringLiteral("  Warnings: %1\n").arg(nWarn);
        out += QStringLiteral("  Infos:    %1\n").arg(nInfo);
        out += QStringLiteral("----------------------------------------\n");

        for (const auto &i : issues) {
            QString line = QStringLiteral("[%1]").arg(ValidationIssue::severityToString(i.severity));
            if (!i.sourceFb.isEmpty())
                line += QStringLiteral(" [%1]").arg(i.sourceFb);
            line += QStringLiteral(" %1").arg(i.message);
            if (!i.detail.isEmpty())
                line += QStringLiteral(" (%1)").arg(i.detail);
            out += line + QStringLiteral("\n");
        }

        if (issues.isEmpty())
            out += QStringLiteral("No issues found.\n");

        return out;
    }

    /// @brief JSON 格式输出
    QJsonObject toJson() const
    {
        QJsonObject obj;
        QJsonArray arr;
        for (const auto &i : issues)
            arr.append(i.toJson());
        obj[QStringLiteral("issues")] = arr;
        obj[QStringLiteral("errorCount")] =
            countBySeverity(ValidationIssue::Severity::ERROR);
        obj[QStringLiteral("warningCount")] =
            countBySeverity(ValidationIssue::Severity::WARNING);
        obj[QStringLiteral("infoCount")] =
            countBySeverity(ValidationIssue::Severity::INFO);
        return obj;
    }
};

#endif // HUAYAN_IEC61499_VALIDATOR_VALIDATION_RESULT_H
