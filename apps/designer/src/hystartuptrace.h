#pragma once

#include <QCoreApplication>
#include <QDateTime>
#include <QDir>
#include <QElapsedTimer>
#include <QFile>
#include <QFileInfo>
#include <QTemporaryFile>

// Process-local diagnostic trace. Construct before the application to include
// Qt initialization; launch-to-main time is measured separately by the caller.
class HyStartupTrace final
{
public:
    HyStartupTrace() { m_clock.start(); }

    bool open()
    {
        if (!m_path.isEmpty()) return true;
        QTemporaryFile file(QDir::temp().filePath(
            QStringLiteral("huayan-designer-startup-%1-XXXXXX.log")
                .arg(QCoreApplication::applicationPid())));
        if (!file.open()) return false;
        file.setAutoRemove(false);
        m_path = file.fileName();
        return true;
    }

    QString path() const { return m_path; }

    bool append(const QString &message) const
    {
        if (m_path.isEmpty()) return false;
        QFile file(m_path);
        if (!file.open(QIODevice::Append | QIODevice::Text)) return false;
        // One append write avoids splitting an event when the existing crash
        // diagnostic handler also appends to this same process-owned file.
        const QByteArray bytes = QStringLiteral("%1 pid=%2 run_id=%3 elapsed_ns=%4 %5\n")
            .arg(QDateTime::currentDateTimeUtc().toString(Qt::ISODateWithMs))
            .arg(QCoreApplication::applicationPid())
            .arg(QFileInfo(m_path).fileName())
            .arg(m_clock.nsecsElapsed())
            .arg(message).toUtf8();
        return file.write(bytes) == bytes.size() && file.flush();
    }

private:
    QElapsedTimer m_clock;
    QString m_path;
};
