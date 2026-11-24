// engineering_helpers.h — P0-B 阻断项测试共享辅助（真实 Controller + Shell/Canvas 驱动）。
// 这些辅助仅用于自动化测试，不进入产品代码。
#pragma once
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QMetaObject>
#include <QMetaType>
#include <QObject>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QString>
#include <QTest>
#include <QVariant>
#include <QVariantMap>
#include <QVariantList>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <QFile>
#include <QDir>
#include <QSaveFile>
#include <QTemporaryDir>
#include <QUuid>
#include <cstdio>

#include "projectdocumentcontroller.h"

namespace eng {

// Windows 上 qWarning 默认只写 OutputDebugString，CTest 因此看不到 QML 加载错误，
// 曾导致 "Button is not a type" 被长时间误判。所有 Designer QML 测试经由本公共头
// 自动把 Qt 消息镜像到 stdout，加载失败时 --output-on-failure 可直接看到根因。
namespace detail {
inline void qmlDiagnosticsHandler(QtMsgType type, const QMessageLogContext &, const QString &msg)
{
    const char* tag = "QT";
    switch (type) {
    case QtDebugMsg: tag = "QT-DEBUG"; break;
    case QtInfoMsg: tag = "QT-INFO"; break;
    case QtWarningMsg: tag = "QT-WARN"; break;
    case QtCriticalMsg: tag = "QT-CRIT"; break;
    case QtFatalMsg: tag = "QT-FATAL"; break;
    }
    std::printf("%s: %s\n", tag, msg.toLocal8Bit().constData());
    std::fflush(stdout);
}
struct QmlDiagnosticsInstaller {
    QmlDiagnosticsInstaller() { qInstallMessageHandler(&qmlDiagnosticsHandler); }
};
static QmlDiagnosticsInstaller s_qmlDiagnosticsInstaller;
} // namespace detail

inline int g_failures = 0;

inline void check(bool ok, const char* what)
{
    if (!ok) {
        ++g_failures;
        std::printf("FAIL: %s\n", what);
    } else {
        std::printf("PASS: %s\n", what);
    }
    std::fflush(stdout);
}

inline bool invokeBool(QObject* obj, const char* method, const QVariant& arg)
{
    QVariant result;
    QMetaObject::invokeMethod(obj, method, Qt::DirectConnection,
        Q_RETURN_ARG(QVariant, result), Q_ARG(QVariant, arg));
    return result.toBool();
}

inline bool invokeVoid0(QObject* obj, const char* method)
{
    return obj != nullptr && QMetaObject::invokeMethod(obj, method);
}

inline bool invokeVoid1s(QObject* obj, const char* method, const QString& a0)
{
    return obj != nullptr
        && QMetaObject::invokeMethod(obj, method, Q_ARG(QVariant, QVariant(a0)));
}

// 多参 QML 调用（QML 函数形参为 QVariant）。用于 updateWidgetPos/resizeWidget/
// updateWidgetProperties/updateWidgetBindings 等真实画布编辑入口。
inline bool invokeVoidArgs(QObject* obj, const char* method, const QVariantList& args)
{
    const int n = args.size();
    QVariant copy[8];
    QGenericArgument ga[8];
    for (int i = 0; i < 8; ++i) {
        if (i < n) {
            copy[i] = args[i];
            ga[i] = QGenericArgument(QMetaType::fromType<QVariant>().name(), &copy[i]);
        } else {
            ga[i] = QGenericArgument();
        }
    }
    return obj != nullptr && QMetaObject::invokeMethod(obj, method, Qt::DirectConnection,
        ga[0], ga[1], ga[2], ga[3], ga[4], ga[5], ga[6], ga[7]);
}

// 多参 QML 调用并返回 bool（如 confirmOpenSave）。
inline bool invokeBoolArgs(QObject* obj, const char* method, const QVariantList& args)
{
    const int n = args.size();
    QVariant copy[8];
    QGenericArgument ga[8];
    for (int i = 0; i < 8; ++i) {
        if (i < n) {
            copy[i] = args[i];
            ga[i] = QGenericArgument(QMetaType::fromType<QVariant>().name(), &copy[i]);
        } else {
            ga[i] = QGenericArgument();
        }
    }
    QVariant result;
    const bool invoked = obj != nullptr && QMetaObject::invokeMethod(obj, method, Qt::DirectConnection,
        Q_RETURN_ARG(QVariant, result), ga[0], ga[1], ga[2], ga[3], ga[4], ga[5], ga[6], ga[7]);
    Q_UNUSED(invoked);
    return result.toBool();
}

inline QObject* pageHost(QObject* window)
{
    return window ? window->findChild<QObject*>(QStringLiteral("pageHost")) : nullptr;
}

// 返回当前 P11 画布实例（等待 Loader 实例化）。
inline QObject* canvasItem(QObject* window)
{
    QObject* ph = pageHost(window);
    if (ph == nullptr) return nullptr;
    QObject* it = ph->property("item").value<QObject*>();
    for (int i = 0; i < 12 && it == nullptr; ++i) {
        QTest::qWait(30);
        QCoreApplication::processEvents();
        it = ph->property("item").value<QObject*>();
    }
    return it;
}

// 切换并等待 P11 画布就绪。
inline void activateP11(QObject* window)
{
    invokeBool(window, "activatePage", QVariant(QStringLiteral("P11")));
    for (int i = 0; i < 12; ++i) {
        QTest::qWait(40);
        QCoreApplication::processEvents();
        if (canvasItem(window) != nullptr) break;
    }
}

inline QVariantList canvasWidgets(QObject* window)
{
    QObject* p11 = canvasItem(window);
    return p11 ? p11->property("canvasWidgets").value<QVariantList>() : QVariantList();
}

// 打开工程并强制画布重新载入。
// openProjectAt 按产品设计落在 P04 工程概览，ensureCanvasLoaded 有 canvasActive 守卫，
// 因此必须先显式进入 P11 才能载入画布——否则测试会读到空画布并误判为数据保真缺陷。
inline void openAndLoad(QObject* window, const QString& path)
{
    invokeBool(window, "openProjectAt", QVariant(path));
    QTest::qWait(60);
    activateP11(window);
    invokeVoid0(window, "ensureCanvasLoaded");
    QTest::qWait(180);
}

// 读取 .hy 原始 canonical JSON（文件级保真校验用）。
inline QVariantMap readRaw(const QString& path)
{
    QFile f(path);
    if (!f.open(QIODevice::ReadOnly)) return QVariantMap();
    QJsonDocument d = QJsonDocument::fromJson(f.readAll());
    f.close();
    return d.isObject() ? d.object().toVariantMap() : QVariantMap();
}

// 构造一个 canonical 构件（用于生成 A/B 测试工程）。
inline QVariantMap buildItem(const QString& id, double x, double y, double w, double h, const QString& title)
{
    QVariantMap it;
    it[QStringLiteral("id")] = id;
    it[QStringLiteral("type")] = QStringLiteral("IndustrialMetricCard");
    it[QStringLiteral("x")] = x;
    it[QStringLiteral("y")] = y;
    it[QStringLiteral("width")] = w;
    it[QStringLiteral("height")] = h;
    QVariantMap props;
    props[QStringLiteral("title")] = title;
    it[QStringLiteral("properties")] = props;
    QVariantList bms;
    QVariantMap bm;
    bm[QStringLiteral("id")] = QStringLiteral("bm.") + id;
    bm[QStringLiteral("sourceType")] = QStringLiteral("tag");
    bm[QStringLiteral("sourceRef")] = QStringLiteral("pressure");
    bm[QStringLiteral("targetProperty")] = QStringLiteral("value");
    bms << bm;
    it[QStringLiteral("bindingModels")] = bms;
    return it;
}

inline QVariantMap buildDoc(const QString& pid, const QString& name, const QVariantList& items)
{
    QVariantMap page;
    page[QStringLiteral("id")] = QStringLiteral("page-1");
    page[QStringLiteral("title")] = QStringLiteral("画面");
    page[QStringLiteral("items")] = items;
    QVariantMap proj;
    proj[QStringLiteral("projectId")] = pid;
    proj[QStringLiteral("name")] = name;
    proj[QStringLiteral("pages")] = QVariantList() << page;
    QVariantMap doc;
    doc[QStringLiteral("project")] = proj;
    return doc;
}

// 用真实 Controller 落盘一个测试工程（first-save 路径）。
inline bool writeProject(ProjectDocumentController* ctl, const QString& path, const QVariantMap& doc)
{
    QVariant ok = ctl->saveProject(path, doc);
    return ok.toBool();
}

} // namespace eng
