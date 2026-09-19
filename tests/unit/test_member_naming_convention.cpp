/// test_member_naming_convention.cpp — 成员命名约定零容忍门禁（#2751-b，裁定 D38=统一 m_）
///
/// 判据（**判据 A+**，与 `#2751` b1 报告一致，可复现）：
///   1. 先做字符串/注释感知剥离（`//`、`/* */`、`"…"`、`'…'`，保留换行）；
///   2. 以 `class`/`struct` 行**前向寻找 `{`** 定位类体，记录类体深度；
///   3. 只统计**类体深度上**的成员声明 `<类型> m_x;` / `<类型> x_;`（含 `= 初始值;`），
///      要求行内无 `(`；允许 `static`/`const`/`mutable`；排除 `^_` 标识符。
///
/// 断言：
///   ① **零容忍**：`apps/`、`src/`、`services/` 下类体成员**不得**使用尾下划线形式；
///   ② **非真空**：扫描文件数与 `m_` 成员数不得低于下限（防"扫描失效即通过"）；
///   ③ **判据自证**：合成样本必须能被检出（负向）、注释/字符串内的同名文本不得误报（正向）。
///
/// 本轮（b2）已完成 108 处尾下划线成员 → `m_` 的归一（44 文件），故本门禁无需基线。
#include <QtTest/QtTest>

#include <QDir>
#include <QDirIterator>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>
#include <QStringList>
#include <QTextStream>

namespace {

struct MemberDecl
{
    QString file;
    int line = 0;
    QString name;
};

/// 字符串/注释感知剥离：保留换行以保证行号稳定。
QString stripCommentsAndStrings(const QString &source)
{
    QString out;
    out.reserve(source.size());
    enum Mode { Code, LineComment, BlockComment, DoubleQuote, SingleQuote };
    int mode = Code;
    for (int i = 0; i < source.size(); ++i) {
        const QChar c = source.at(i);
        const QChar n = (i + 1 < source.size()) ? source.at(i + 1) : QChar();
        if (mode == Code) {
            if (c == QLatin1Char('/') && n == QLatin1Char('/')) { mode = LineComment; ++i; continue; }
            if (c == QLatin1Char('/') && n == QLatin1Char('*')) { mode = BlockComment; ++i; continue; }
            if (c == QLatin1Char('"')) { mode = DoubleQuote; out.append(QLatin1Char(' ')); continue; }
            if (c == QLatin1Char('\'')) { mode = SingleQuote; out.append(QLatin1Char(' ')); continue; }
            out.append(c);
            continue;
        }
        if (mode == LineComment) {
            if (c == QLatin1Char('\n')) { mode = Code; out.append(c); }
            continue;
        }
        if (mode == BlockComment) {
            if (c == QLatin1Char('*') && n == QLatin1Char('/')) { mode = Code; ++i; continue; }
            if (c == QLatin1Char('\n')) out.append(c);
            continue;
        }
        if (mode == DoubleQuote) {
            if (c == QLatin1Char('\\')) { ++i; continue; }
            if (c == QLatin1Char('"')) mode = Code;
            continue;
        }
        // SingleQuote
        if (c == QLatin1Char('\\')) { ++i; continue; }
        if (c == QLatin1Char('\'')) mode = Code;
    }
    return out;
}

const QRegularExpression &classRe()
{
    static const QRegularExpression re(QStringLiteral("^[ \\t]*(class|struct)[ \\t]+[A-Za-z_][A-Za-z0-9_:]*"));
    return re;
}

const QRegularExpression &memberRe()
{
    static const QRegularExpression re(QStringLiteral(
        "^[ \\t]*(?:(?:static|const|mutable)[ \\t]+)*"
        "[A-Za-z_][A-Za-z0-9_:<> ,*&]*[ \\t]+"
        "(m_[a-z][A-Za-z0-9_]*|[a-z][A-Za-z0-9]*_)[ \\t]*(?:=[^;()]*)?;[ \\t]*$"));
    return re;
}

/// 扫描单个文件内容，返回类体深度上的尾下划线成员声明（以及 m_ 计数）。
QList<MemberDecl> scanContent(const QString &file, const QString &raw, int *mCount = nullptr)
{
    const QString stripped = stripCommentsAndStrings(raw);
    const QStringList lines = stripped.split(QLatin1Char('\n'));
    QList<MemberDecl> found;
    QList<int> classDepths;
    bool pendingClass = false;
    int depth = 0;
    int m = 0;
    for (int i = 0; i < lines.size(); ++i) {
        const QString &l = lines.at(i);
        if (classRe().match(l).hasMatch())
            pendingClass = true;
        if (pendingClass && l.contains(QLatin1Char('{'))) {
            classDepths.append(depth + 1);
            pendingClass = false;
        }
        if (!classDepths.isEmpty() && depth == classDepths.last()) {
            const QRegularExpressionMatch mm = memberRe().match(l);
            if (mm.hasMatch()) {
                const QString name = mm.captured(1);
                if (name.startsWith(QLatin1String("m_")))
                    ++m;
                else
                    found.append({file, i + 1, name});
            }
        }
        depth += l.count(QLatin1Char('{')) - l.count(QLatin1Char('}'));
        while (!classDepths.isEmpty() && depth < classDepths.last())
            classDepths.removeLast();
    }
    if (mCount)
        *mCount += m;
    return found;
}

} // namespace

class MemberNamingConventionTest : public QObject
{
    Q_OBJECT

private slots:
    /// ③ 判据自证（负向）：合成样本中的尾下划线成员必须被检出。
    void criterion_detects_negative_sample()
    {
        const QString sample = QStringLiteral(
            "class Sample {\n"
            "public:\n"
            "    int value_ = 0;\n"
            "    int m_ok = 1;\n"
            "};\n");
        int m = 0;
        const QList<MemberDecl> found = scanContent(QStringLiteral("<sample>"), sample, &m);
        QCOMPARE(m, 1);
        QCOMPARE(found.size(), 1);
        QCOMPARE(found.first().name, QStringLiteral("value_"));
        QCOMPARE(found.first().line, 3);
    }

    /// ③ 判据自证（正向）：注释/字符串内的同名文本不得误报，字符串内花括号不得影响深度。
    void criterion_ignores_comments_and_strings()
    {
        const QString sample = QStringLiteral(
            "class Sample {\n"
            "public:\n"
            "    // int commented_ = 0;\n"
            "    QString s = QStringLiteral(\"int inString_; }\");\n"
            "    /* int block_ = 1; */\n"
            "    int m_real = 2;\n"
            "};\n");
        int m = 0;
        const QList<MemberDecl> found = scanContent(QStringLiteral("<sample>"), sample, &m);
        QVERIFY2(found.isEmpty(), qPrintable(QStringLiteral("unexpected: %1").arg(found.size())));
        QCOMPARE(m, 1);
    }

    /// ① 零容忍：活动代码根内不得存在尾下划线形式的类体成员声明。
    void repo_has_no_trailing_underscore_class_members()
    {
        const QString root = QStringLiteral(HUAYAN_SOURCE_ROOT);
        const QStringList roots = {QStringLiteral("apps"), QStringLiteral("src"), QStringLiteral("services")};
        const QStringList skipNames = {QStringLiteral("build"), QStringLiteral("depends"),
                                       QStringLiteral("thirdpart"), QStringLiteral("third_party"),
                                       QStringLiteral(".git"), QStringLiteral("archive")};
        int files = 0;
        int mMembers = 0;
        QList<MemberDecl> violations;

        for (const QString &r : roots) {
            QDirIterator it(root + QLatin1Char('/') + r, QDir::Files, QDirIterator::Subdirectories);
            while (it.hasNext()) {
                const QString path = it.next();
                const QString suffix = QFileInfo(path).suffix().toLower();
                if (!(suffix == QLatin1String("h") || suffix == QLatin1String("hpp")
                      || suffix == QLatin1String("hh") || suffix == QLatin1String("hxx")
                      || suffix == QLatin1String("c") || suffix == QLatin1String("cc")
                      || suffix == QLatin1String("cpp")))
                    continue;
                bool skipped = false;
                for (const QString &s : skipNames) {
                    if (path.contains(QStringLiteral("/") + s + QLatin1Char('/'))) {
                        skipped = true;
                        break;
                    }
                }
                if (skipped)
                    continue;
                QFile f(path);
                if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
                    continue;
                ++files;
                const QString rel = QDir(root).relativeFilePath(path).replace(QLatin1Char('\\'), QLatin1Char('/'));
                violations += scanContent(rel, QString::fromUtf8(f.readAll()), &mMembers);
            }
        }

        // ② 非真空守卫（防扫描失效即通过）
        QVERIFY2(files >= 300, qPrintable(QStringLiteral("scanned files=%1 (<300)").arg(files)));
        QVERIFY2(mMembers >= 200, qPrintable(QStringLiteral("m_ members=%1 (<200)").arg(mMembers)));

        if (!violations.isEmpty()) {
            QString detail;
            for (int i = 0; i < qMin(12, violations.size()); ++i)
                detail += QStringLiteral("\n  %1:%2  %3")
                              .arg(violations.at(i).file)
                              .arg(violations.at(i).line)
                              .arg(violations.at(i).name);
            QFAIL(qPrintable(QStringLiteral("发现 %1 处尾下划线成员（应统一为 m_，裁定 D38）：%2")
                                 .arg(violations.size())
                                 .arg(detail)));
        }
        qInfo().noquote() << QStringLiteral("[OK] 成员命名约定：files=%1, m_=%2, 尾下划线=0")
                                 .arg(files)
                                 .arg(mMembers);
    }
};

QTEST_MAIN(MemberNamingConventionTest)
#include "test_member_naming_convention.moc"
