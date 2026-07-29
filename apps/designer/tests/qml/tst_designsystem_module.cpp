// AT-01 模块/导入链路与样式散值检查（C++）。
// 1) 校验 Huayan.DesignSystem 可经 qrc:/ 导入链路解析；
// 2) 校验冻结令牌值；
// 3) 校验基础控件 QML 不得包含十六进制颜色、字面量圆角/字号/间距/边框宽度散值。
#include <QTest>
#include <QGuiApplication>
#include <QCoreApplication>
#include <QEventLoop>
#include <QQmlEngine>
#include <QQmlComponent>
#include <QQmlContext>
#include <QObject>
#include <QFile>
#include <QTextStream>
#include <QRegularExpression>
#include <QDir>

#ifndef DS_DESIGN_SYSTEM_DIR
#define DS_DESIGN_SYSTEM_DIR ""
#endif

class DesignSystemModuleCheck : public QObject
{
    Q_OBJECT
private slots:
    void importResolvesViaQrc();
    void tokensHaveFrozenValues();
    void controlsHaveNoStyleScatter();
};

void DesignSystemModuleCheck::importResolvesViaQrc()
{
    QQmlEngine engine;
    engine.addImportPath("qrc:/");
    QQmlComponent comp(&engine, QUrl("qrc:/Huayan/DesignSystem/HyTokens.qml"));
    for (int i = 0; i < 100 && comp.isLoading(); ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QVERIFY2(comp.isReady(), qPrintable(comp.errorString()));
    QObject *obj = comp.create();
    QVERIFY(obj != nullptr);
    QCOMPARE(obj->property("brandPrimary").toString().toLower(), "#2563eb");
    delete obj;
}

void DesignSystemModuleCheck::tokensHaveFrozenValues()
{
    QQmlEngine engine;
    engine.addImportPath("qrc:/");
    QQmlComponent comp(&engine, QUrl("qrc:/Huayan/DesignSystem/HyTheme.qml"));
    for (int i = 0; i < 100 && comp.isLoading(); ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    QVERIFY2(comp.isReady(), qPrintable(comp.errorString()));
    QObject *obj = comp.create();
    QVERIFY(obj != nullptr);
    // 浅色主题门面断言
    QCOMPARE(obj->property("isDark").toBool(), false);
    QCOMPARE(obj->property("name").toString(), "designer-light");
    // 语义状态色透传（颜色值大小写不敏感比较）
    QCOMPARE(obj->property("stateGood").toString().toLower(), "#1e9e68");
    QCOMPARE(obj->property("stateCritical").toString().toLower(), "#d94343");
    delete obj;
}

void DesignSystemModuleCheck::controlsHaveNoStyleScatter()
{
    const QString dir = QStringLiteral(DS_DESIGN_SYSTEM_DIR);
    QVERIFY2(!dir.isEmpty(), "DS_DESIGN_SYSTEM_DIR 必须由 CMake 注入");

    const QStringList controls = {
        "HyButton.qml", "HyToolButton.qml", "HyTextField.qml",
        "HyListItemDelegate.qml", "HyTableCellDelegate.qml", "HyTabItem.qml",
        "HyTag.qml", "HyBadge.qml", "HyPanel.qml", "HyDialogSurface.qml"
    };

    // 仅检查构成“样式散值”的类别；几何坐标（PathArc 等）不在检查范围。
    const QList<QPair<QString, QRegularExpression>> rules = {
        {"十六进制颜色", QRegularExpression(QStringLiteral("#[0-9a-fA-F]{6}\\b"))},
        {"字面量圆角 radius:N", QRegularExpression(QStringLiteral("radius\\s*:\\s*\\d"))},
        {"字面量字号 pixelSize:N", QRegularExpression(QStringLiteral("pixelSize\\s*:\\s*\\d"))},
        {"字面量间距 spacing:N", QRegularExpression(QStringLiteral("spacing\\s*:\\s*\\d"))},
        {"字面量边框宽度 border.width:N", QRegularExpression(QStringLiteral("border\\.width\\s*:\\s*\\d"))},
    };

    for (const QString &file : controls) {
        QFile f(dir + "/" + file);
        QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text),
                 qPrintable("无法读取 " + file));
        QTextStream stream(&f);
        const QString content = stream.readAll();
        f.close();
        for (const auto &rule : rules) {
            QRegularExpressionMatch m = rule.second.match(content);
            QVERIFY2(!m.hasMatch(),
                     qPrintable(QStringLiteral("在 %1 中发现%2: \"%3\"")
                                .arg(file, rule.first, m.captured())));
        }
    }
}

QTEST_MAIN(DesignSystemModuleCheck)
#include "tst_designsystem_module.moc"
