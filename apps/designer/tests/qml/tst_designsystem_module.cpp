// AT-01 模块/导入链路与样式散值检查（C++）。
// 1) 校验 Huayan.DesignSystem 可经 qrc:/ 导入链路解析；
// 2) 校验冻结令牌值（含冻结字号 PanelTitle=14 / Control=12）与工业语义完整集；
// 3) 校验除 HyTokens.qml 外全部 DesignSystem QML 不得包含样式散值：
//    颜色、字号、间距、圆角、边框/描边宽度、阴影/透明度、焦点样式、控件尺寸与内边距；
//    非样式几何常量必须携带 "hy-allow-geometry:" 白名单注释并给出理由。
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
#include <QSet>

#ifndef DS_DESIGN_SYSTEM_DIR
#define DS_DESIGN_SYSTEM_DIR ""
#endif

class DesignSystemModuleCheck : public QObject
{
    Q_OBJECT
private slots:
    void importResolvesViaQrc();
    void tokensHaveFrozenValues();
    void industrialSemanticsComplete();
    void controlsHaveNoStyleScatter();
};

static QObject *createQrcComponent(QQmlEngine &engine, const QString &url)
{
    QQmlComponent comp(&engine, QUrl(url));
    for (int i = 0; i < 100 && comp.isLoading(); ++i)
        QCoreApplication::processEvents(QEventLoop::AllEvents, 20);
    if (!comp.isReady()) {
        qWarning() << comp.errorString();
        return nullptr;
    }
    return comp.create();
}

void DesignSystemModuleCheck::importResolvesViaQrc()
{
    QQmlEngine engine;
    engine.addImportPath("qrc:/");
    QObject *obj = createQrcComponent(engine, "qrc:/Huayan/DesignSystem/HyTokens.qml");
    QVERIFY(obj != nullptr);
    QCOMPARE(obj->property("brandPrimary").toString().toLower(), "#2563eb");
    delete obj;
}

void DesignSystemModuleCheck::tokensHaveFrozenValues()
{
    QQmlEngine engine;
    engine.addImportPath("qrc:/");

    // 冻结颜色与冻结字号（G2 基线）。
    QObject *tokens = createQrcComponent(engine, "qrc:/Huayan/DesignSystem/HyTokens.qml");
    QVERIFY(tokens != nullptr);
    QCOMPARE(tokens->property("brandPrimary").toString().toLower(), "#2563eb");
    QCOMPARE(tokens->property("brandPrimaryHover").toString().toLower(), "#1e55c9");
    QCOMPARE(tokens->property("selectionBackground").toString().toLower(), "#eaf2ff");
    QCOMPARE(tokens->property("surfaceCanvas").toString().toLower(), "#f3f5f7");
    QCOMPARE(tokens->property("surfacePanel").toString().toLower(), "#ffffff");
    QCOMPARE(tokens->property("textPrimary").toString().toLower(), "#1b2633");
    QCOMPARE(tokens->property("textSecondary").toString().toLower(), "#647386");
    QCOMPARE(tokens->property("fontSizeWorkspaceTitle").toInt(), 20);
    QCOMPARE(tokens->property("fontSizePanelTitle").toInt(), 14); // 冻结：PanelTitle 14px
    QCOMPARE(tokens->property("fontSizeControl").toInt(), 12);    // 冻结：Control 12px
    QCOMPARE(tokens->property("fontSizeBody").toInt(), 13);
    delete tokens;

    QObject *theme = createQrcComponent(engine, "qrc:/Huayan/DesignSystem/HyTheme.qml");
    QVERIFY(theme != nullptr);
    QCOMPARE(theme->property("isDark").toBool(), false);
    QCOMPARE(theme->property("name").toString(), "designer-light");
    QCOMPARE(theme->property("stateGood").toString().toLower(), "#1e9e68");
    QCOMPARE(theme->property("stateCritical").toString().toLower(), "#d94343");
    QCOMPARE(theme->property("fontSizePanelTitle").toInt(), 14);
    QCOMPARE(theme->property("fontSizeControl").toInt(), 12);
    delete theme;
}

void DesignSystemModuleCheck::industrialSemanticsComplete()
{
    QQmlEngine engine;
    engine.addImportPath("qrc:/");
    QObject *theme = createQrcComponent(engine, "qrc:/Huayan/DesignSystem/HyTheme.qml");
    QVERIFY(theme != nullptr);

    // 工业语义完整集：Good / Uncertain / Bad / Warning / Critical / Stale / Simulated / Offline。
    const QStringList semantics = {
        "stateGood", "stateUncertain", "stateBad", "stateWarning",
        "stateCritical", "stateStale", "stateSimulated", "stateOffline"
    };
    // 冻结基线四色必须精确；其余为实现映射但必须有效且互不相同。
    QCOMPARE(theme->property("stateGood").toString().toLower(), "#1e9e68");
    QCOMPARE(theme->property("stateWarning").toString().toLower(), "#d88700");
    QCOMPARE(theme->property("stateCritical").toString().toLower(), "#d94343");
    QCOMPARE(theme->property("stateOffline").toString().toLower(), "#7a8794");

    QSet<QString> uniqueColors;
    for (const QString &name : semantics) {
        const QVariant v = theme->property(name.toUtf8().constData());
        QVERIFY2(v.isValid(), qPrintable(name + " 必须在 HyTheme 上暴露"));
        const QString c = v.toString().toLower();
        QVERIFY2(c.startsWith('#'), qPrintable(name + " 必须解析为颜色"));
        QVERIFY2(!uniqueColors.contains(c),
                 qPrintable(name + " 颜色不得与其他语义状态重复: " + c));
        uniqueColors.insert(c);
    }
    delete theme;
}

void DesignSystemModuleCheck::controlsHaveNoStyleScatter()
{
    const QString dirPath = QStringLiteral(DS_DESIGN_SYSTEM_DIR);
    QVERIFY2(!dirPath.isEmpty(), "DS_DESIGN_SYSTEM_DIR 必须由 CMake 注入");

    // 扫描除 HyTokens.qml 外全部 DesignSystem QML（含 HyTheme.qml），不缩小范围。
    QDir dir(dirPath);
    QStringList files = dir.entryList(QStringList() << "*.qml", QDir::Files, QDir::Name);
    files.removeAll(QStringLiteral("HyTokens.qml"));
    QVERIFY2(files.size() >= 11, "DesignSystem 扫描文件集不完整（应含 HyTheme 与全部控件）");

    // 样式散值规则：颜色、字号、间距、圆角、border.width、strokeWidth、
    // 阴影/透明度、控件尺寸与内边距（含 Math.max(<字面量>…) 形式的最小尺寸）。
    const QList<QPair<QString, QRegularExpression>> rules = {
        {"十六进制颜色", QRegularExpression(QStringLiteral("#[0-9a-fA-F]{3,8}\\b"))},
        {"字面量字号 pixelSize/pointSize", QRegularExpression(QStringLiteral("(pixelSize|pointSize)\\s*:\\s*\\d"))},
        {"字面量间距 spacing:N", QRegularExpression(QStringLiteral("spacing\\s*:\\s*\\d"))},
        {"字面量圆角 radius:N", QRegularExpression(QStringLiteral("\\bradius\\s*:\\s*\\d"))},
        {"字面量边框宽度 border.width:N", QRegularExpression(QStringLiteral("border\\.width\\s*:\\s*\\d"))},
        {"字面量描边宽度 strokeWidth:N", QRegularExpression(QStringLiteral("strokeWidth\\s*:\\s*\\d"))},
        {"字面量透明度 opacity:N", QRegularExpression(QStringLiteral("opacity\\s*:\\s*[0-9.]"))},
        {"字面量内边距/外边距", QRegularExpression(QStringLiteral("(margins|leftMargin|rightMargin|topMargin|bottomMargin|padding)\\s*:\\s*\\d"))},
        {"字面量控件尺寸", QRegularExpression(QStringLiteral("(implicitWidth|implicitHeight|\\bwidth|\\bheight)\\s*:\\s*(\\d|Math\\.max\\(\\s*\\d)"))},
        {"字面量字重 font.weight:N", QRegularExpression(QStringLiteral("font\\.weight\\s*:\\s*\\d"))},
        {"字面量动画时长 duration:N", QRegularExpression(QStringLiteral("duration\\s*:\\s*\\d"))},
    };

    for (const QString &file : files) {
        QFile f(dirPath + "/" + file);
        QVERIFY2(f.open(QIODevice::ReadOnly | QIODevice::Text),
                 qPrintable("无法读取 " + file));
        QTextStream stream(&f);
        int lineNo = 0;
        while (!stream.atEnd()) {
            const QString line = stream.readLine();
            ++lineNo;
            // 行级白名单：仅携带 "hy-allow-geometry:<理由>" 注释的单行放行；
            // 白名单不缩小扫描范围，且必须给出理由文字。
            if (line.contains(QStringLiteral("hy-allow-geometry:"))) {
                const QString reason = line.section(QStringLiteral("hy-allow-geometry:"), 1).trimmed();
                QVERIFY2(!reason.isEmpty(),
                         qPrintable(QStringLiteral("%1:%2 白名单必须给出理由").arg(file).arg(lineNo)));
                continue;
            }
            for (const auto &rule : rules) {
                const QRegularExpressionMatch m = rule.second.match(line);
                QVERIFY2(!m.hasMatch(),
                         qPrintable(QStringLiteral("在 %1:%2 中发现%3: \"%4\"")
                                    .arg(file).arg(lineNo)
                                    .arg(rule.first, line.trimmed())));
            }
        }
        f.close();
    }
}

QTEST_MAIN(DesignSystemModuleCheck)
#include "tst_designsystem_module.moc"
