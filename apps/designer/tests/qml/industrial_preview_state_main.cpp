// #1177 / #3109：工业预览缺值语义反例（隔离 Qt，不抢桌面）。
// 合法 0% 与缺失/非法值必须区分；缺失不得推断为正常或开启。
#include <QColor>
#include <QCoreApplication>
#include <QGuiApplication>
#include <QQmlComponent>
#include <QQmlEngine>
#include <QQuickItem>
#include <QQuickWindow>
#include <QSGRendererInterface>
#include <QString>
#include <QUrl>
#include <QVariantList>
#include <cstdio>

namespace {
int failures = 0;
void check(bool ok, const char* what)
{
    std::printf("%s: %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok) ++failures;
}
QObject* loadPreview(QQmlEngine& engine, const QString& name)
{
    QQmlComponent component(&engine,
        QUrl(QStringLiteral("qrc:/huayan/designer/components/%1.qml").arg(name)));
    QObject* object = component.create();
    if (!object) std::printf("LOAD ERROR: %s\n", qPrintable(component.errorString()));
    return object;
}
} // namespace

int main(int argc, char* argv[])
{
    QCoreApplication::setAttribute(Qt::AA_UseSoftwareOpenGL);
    QQuickWindow::setGraphicsApi(QSGRendererInterface::Software);
    qputenv("QT_QPA_PLATFORM", QByteArrayLiteral("offscreen"));
    qputenv("QT_QPA_PLATFORM_PLUGIN_PATH", QByteArrayLiteral(HUAYAN_QT_OFFSCREEN_PLUGIN_DIR));
    QGuiApplication app(argc, argv);
    QQmlEngine engine;
    engine.addImportPath(QStringLiteral("qrc:/"));

    {
        QObject* tank = loadPreview(engine, QStringLiteral("HyIndustrialTankPreview"));
        check(tank != nullptr, "tank preview loads");
        if (!tank) return 1;
        check(!tank->property("hasLevel").toBool() && tank->property("neverObserved").toBool(),
              "missing tank level is unobserved");
        const QColor missing = tank->property("statusColor").value<QColor>();
        tank->setProperty("level", 0);
        check(tank->property("hasLevel").toBool() && !tank->property("neverObserved").toBool(),
              "legal zero tank level is observed");
        check(tank->property("statusColor").value<QColor>() != missing,
              "legal zero tank level does not keep the missing-data neutral color");
        tank->setProperty("level", 150);
        check(!tank->property("hasLevel").toBool(),
              "out-of-range tank level is rejected, not clamped to normal");
        delete tank;
    }

    {
        QObject* valve = loadPreview(engine, QStringLiteral("HyIndustrialValvePreview"));
        check(valve != nullptr, "valve preview loads");
        if (!valve) return 1;
        check(!valve->property("hasOpen").toBool(), "missing valve opening is unobserved");
        const QColor missing = valve->property("statusColor").value<QColor>();
        valve->setProperty("openPercent", 0);
        check(valve->property("hasOpen").toBool()
              && valve->property("statusColor").value<QColor>() != missing,
              "legal zero opening is real closed, not missing");
        valve->setProperty("openPercent", -5);
        check(!valve->property("hasOpen").toBool(),
              "negative valve opening is rejected, not clamped to closed");
        const QVariantList invalidOpenings{
            QVariant(false), QVariant(true), QVariant(QStringLiteral("0x10")),
            QVariant(QStringLiteral("42.5")), QVariant(QVariantList{42.5})};
        for (const QVariant& value : invalidOpenings) {
            valve->setProperty("openPercent", value);
            check(!valve->property("hasOpen").toBool()
                  && valve->property("openInvalid").toBool(),
                  "non-double valve opening is rejected without Number coercion");
        }
        valve->setProperty("openPercent", QVariant());
        valve->setProperty("hasAlarm", true);
        QObject* status = valve->findChild<QObject*>(QStringLiteral("valveStatusText"));
        check(status && status->property("text").toString().contains(QStringLiteral("报警"))
              && status->property("text").toString().contains(QStringLiteral("开度未知")),
              "known alarm remains explicit when opening is unknown");
        valve->setProperty("hasAlarm", false);
        valve->setProperty("openPercent", 42.5);
        QObject* badge = valve->findChild<QObject*>(QStringLiteral("valveSourceBadge"));
        check(valve->property("hasOpen").toBool() && badge
              && badge->property("text").toString().contains(QStringLiteral("设计/模拟")),
              "valid design/simulation value is labelled as non-field data");
        delete valve;
    }

    std::printf(failures == 0 ? "PREVIEW-STATE PASS\n" : "PREVIEW-STATE FAIL (%d)\n", failures);
    return failures == 0 ? 0 : 1;
}
