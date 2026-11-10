#pragma once

#include <QtGlobal>
#include <QMessageLogContext>
#include <QString>
#include <QFile>
#include <QTextStream>

#ifdef Q_OS_WIN
#  include <Windows.h>
#endif

// #1177 P0 断言定位前置准备（非修复、不改写 Qt、不禁用断言）：
// 在 QtFatalMsg（Q_ASSERT 失败经 qFatal 触发）时把断言文本 + 调用栈地址写入启动日志，
// 使真实 Windows 图形环境下的 ASSERT "!isEmpty()" 等崩溃能在 huayan-*-startup.log 留下可定位轨迹。
// 配合 Debug / RelWithDebInfo 构建与 Qt PDB，可据地址符号化定位真实调用者。
//
// 说明：本函数只增强诊断，不改变任何产品行为，也不拦截崩溃（Q_ASSERT 仍会 qFatal -> abort）。
inline void installStartupCrashDiagnostics(const QString &logPath)
{
    static QString s_logPath = logPath;
    static QtMessageHandler s_old = qInstallMessageHandler(
        [](QtMsgType type, const QMessageLogContext &ctx, const QString &msg) {
            if (s_old)
                s_old(type, ctx, msg);
            if (type == QtFatalMsg || type == QtCriticalMsg) {
                QFile f(s_logPath);
                if (f.open(QIODevice::Append | QIODevice::Text)) {
                    QTextStream ts(&f);
                    ts << "[FATAL/CRITICAL] " << msg << "\n";
                    ts << "  at " << (ctx.file ? ctx.file : "?")
                       << ":" << ctx.line << "  "
                       << (ctx.function ? ctx.function : "") << "\n";
#ifdef Q_OS_WIN
                    void *frames[64] = {};
                    const USHORT n = CaptureStackBackTrace(0, 64, frames, nullptr);
                    ts << "  stack frames (" << n << "):\n";
                    for (USHORT i = 0; i < n; ++i)
                        ts << "    #" << i << "  0x"
                           << QString::number(
                                  reinterpret_cast<quintptr>(frames[i]), 16)
                           << "\n";
#endif
                    ts.flush();
                }
            }
        });
}
