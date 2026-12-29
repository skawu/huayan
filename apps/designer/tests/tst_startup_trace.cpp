#include "../src/hystartuptrace.h"

#include <QCoreApplication>
#include <QFile>
#include <QProcess>
#include <QRegularExpression>
#include <QTextStream>

int main(int argc, char **argv)
{
    HyStartupTrace trace;
    QCoreApplication app(argc, argv);
    if (app.arguments().contains(QStringLiteral("--child"))) {
        if (!trace.open() || !trace.append(QStringLiteral("child begin")) ||
            !trace.append(QStringLiteral("child end"))) return 1;
        QTextStream(stdout) << trace.path() << Qt::endl;
        return 0;
    }

    // Two overlapping real child processes use precisely the production trace
    // implementation, not synthetic pre-written logs.
    QProcess first, second;
    QElapsedTimer launchClock;
    launchClock.start();
    first.start(app.applicationFilePath(), {QStringLiteral("--child")});
    second.start(app.applicationFilePath(), {QStringLiteral("--child")});
    if ((first.state() != QProcess::NotRunning && !first.waitForFinished(10000)) ||
        (second.state() != QProcess::NotRunning && !second.waitForFinished(10000)) ||
        first.exitStatus() != QProcess::NormalExit ||
        second.exitStatus() != QProcess::NormalExit ||
        first.exitCode() != 0 || second.exitCode() != 0) return 2;
    const QString pathA = QString::fromUtf8(first.readAllStandardOutput()).trimmed();
    const QString pathB = QString::fromUtf8(second.readAllStandardOutput()).trimmed();
    if (pathA.isEmpty() || pathB.isEmpty() || pathA == pathB) return 3;

    const QRegularExpression event(QStringLiteral("pid=(\\d+) run_id=([^ ]+) elapsed_ns=(\\d+) child (begin|end)"));
    QStringList pids;
    for (const QString &path : {pathA, pathB}) {
        QFile file(path);
        if (!file.open(QIODevice::ReadOnly | QIODevice::Text)) return 4;
        auto it = event.globalMatch(QString::fromUtf8(file.readAll()));
        file.close();
        file.remove();
        if (!it.hasNext()) return 5;
        const auto begin = it.next();
        if (!it.hasNext()) return 6;
        const auto end = it.next();
        if (it.hasNext() || begin.captured(1) != end.captured(1) ||
            begin.captured(2) != QFileInfo(path).fileName() || end.captured(2) != begin.captured(2) ||
            begin.captured(4) != QStringLiteral("begin") ||
            end.captured(4) != QStringLiteral("end") ||
            begin.captured(3).toLongLong() > end.captured(3).toLongLong()) return 7;
        pids << begin.captured(1);
    }
    if (pids[0] == pids[1]) return 8;
    QTextStream(stdout) << "PASS: two independent production-trace children; unique paths, PID identity, monotonic order; parent launch-to-exit ms="
                        << launchClock.elapsed() << ". Input/GUI NOT VERIFIED." << Qt::endl;
    return 0;
}
