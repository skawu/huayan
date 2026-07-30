// AT-01 QML 状态矩阵测试入口（QtQuickTest）。
#include <QtQuickTest/quicktest.h>
#include <QQmlEngine>
#include <QObject>
#include <QLibraryInfo>

#ifndef DS_DESIGN_SYSTEM_SRC
#define DS_DESIGN_SYSTEM_SRC ""
#endif

// QtQuickTest 通过 QUICK_TEST_MAIN_WITH_SETUP 实例化此类并调用其
// qmlEngineAvailable 槽，用于注入 qrc:/ 模块与源码目录回退导入路径。
class Setup : public QObject
{
    Q_OBJECT
public:
    Setup() = default;
public slots:
    void qmlEngineAvailable(QQmlEngine *engine)
    {
        // 确保 Qt 自带 QML 模块（QtQuick / QtTest）可解析。
        engine->addImportPath(QLibraryInfo::path(QLibraryInfo::Qml2ImportsPath));
        // 模块经 qrc 编译进本测试可执行文件，同时保留源码目录作为回退。
        engine->addImportPath(QStringLiteral("qrc:/"));
        engine->addImportPath(QStringLiteral(DS_DESIGN_SYSTEM_SRC));
    }
};

QUICK_TEST_MAIN_WITH_SETUP(tst_controls, Setup)

#include "tst_controls_main.moc"
