#pragma once

#include <QAccessibilityHints>
#include <QEvent>
#include <QFont>
#include <QGuiApplication>
#include <QObject>
#include <QPalette>
#include <QSettings>
#include <QStyleHints>
#include <QTimer>
#include <QVariantMap>
#include <QtGlobal>

// Designer application chrome only. The project presentation.theme contract is
// deliberately untouched; the Runtime engine never receives this object.
class HyDesignerAppearance final : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString desired READ desired WRITE setDesired NOTIFY desiredChanged)
    Q_PROPERTY(QString effective READ effective NOTIFY appearanceChanged)
    Q_PROPERTY(QVariantMap systemColors READ systemColors NOTIFY appearanceChanged)
    Q_PROPERTY(bool reducedMotion READ reducedMotion NOTIFY appearanceChanged)
    Q_PROPERTY(qreal textScale READ textScale NOTIFY appearanceChanged)
public:
    explicit HyDesignerAppearance(QGuiApplication &app, QObject *parent = nullptr)
        : QObject(parent), m_app(app)
    {
        const QString saved = QSettings().value(QStringLiteral("Designer.Appearance/desiredTheme"),
                                                QStringLiteral("System")).toString();
        m_desired = valid(saved) ? saved : QStringLiteral("System");
        m_app.installEventFilter(this);
        const auto *hints = QGuiApplication::styleHints();
        connect(hints, &QStyleHints::colorSchemeChanged, this, [this] { scheduleRefresh(); });
        if (const auto *accessibility = hints->accessibility()) {
            connect(accessibility, &QAccessibilityHints::contrastPreferenceChanged, this,
                    [this] { scheduleRefresh(); });
            connect(accessibility, &QAccessibilityHints::motionPreferenceChanged, this,
                    [this] { scheduleRefresh(); });
        }
        refresh();
    }
    ~HyDesignerAppearance() override { m_app.removeEventFilter(this); }
    QString desired() const { return m_desired; }
    QString effective() const { return m_effective; }
    QVariantMap systemColors() const { return m_systemColors; }
    bool reducedMotion() const { return m_reducedMotion; }
    qreal textScale() const { return m_textScale; }
    // Pure policy contract testable without pretending to toggle real OS hints.
    static QString resolveEffective(const QString &desired, bool highContrast, bool systemDark)
    {
        if (highContrast) return QStringLiteral("HighContrast");
        if (desired == QStringLiteral("Light") || desired == QStringLiteral("Dark")) return desired;
        return systemDark ? QStringLiteral("Dark") : QStringLiteral("Light");
    }

public slots:
    void setDesired(const QString &value)
    {
        if (!valid(value) || value == m_desired)
            return;
        m_desired = value;
        QSettings settings;
        settings.setValue(QStringLiteral("Designer.Appearance/desiredTheme"), value);
        settings.sync();
        emit desiredChanged();
        refresh();
    }

signals:
    void desiredChanged();
    void appearanceChanged();

protected:
    bool eventFilter(QObject *object, QEvent *event) override
    {
        if (object == &m_app && (event->type() == QEvent::ApplicationPaletteChange
                                 || event->type() == QEvent::ApplicationFontChange))
            scheduleRefresh();
        return QObject::eventFilter(object, event);
    }

private:
    static bool valid(const QString &value)
    { return value == QStringLiteral("Light") || value == QStringLiteral("Dark") || value == QStringLiteral("System"); }
    void scheduleRefresh()
    {
        if (m_refreshPending) return;
        m_refreshPending = true;
        // On colorSchemeChanged Qt can still expose the previous palette. Read
        // the effective platform palette after the event, and again on its
        // ApplicationPaletteChange; do not impose a synthetic platform palette.
        QTimer::singleShot(0, this, [this] { m_refreshPending = false; refresh(); });
    }
    void refresh()
    {
        const QPalette p = QGuiApplication::palette();
        const auto *hints = QGuiApplication::styleHints();
        const auto *accessibility = hints->accessibility();
        const bool contrast = accessibility && accessibility->contrastPreference() == Qt::ContrastPreference::HighContrast;
        const bool reduced = accessibility && accessibility->motionPreference() == Qt::MotionPreference::ReducedMotion;
        const bool systemDark = p.color(QPalette::Active, QPalette::Window).lightnessF()
                              < p.color(QPalette::Active, QPalette::WindowText).lightnessF();
        const QString effective = resolveEffective(m_desired, contrast, systemDark);
        const auto role = [&p](QPalette::ColorRole r, QPalette::ColorGroup g = QPalette::Active) {
            return p.color(g, r).name(QColor::HexRgb);
        };
        const QVariantMap colors{
            {QStringLiteral("window"), role(QPalette::Window)}, {QStringLiteral("windowText"), role(QPalette::WindowText)},
            {QStringLiteral("base"), role(QPalette::Base)}, {QStringLiteral("text"), role(QPalette::Text)},
            {QStringLiteral("button"), role(QPalette::Button)}, {QStringLiteral("buttonText"), role(QPalette::ButtonText)},
            {QStringLiteral("highlight"), role(QPalette::Highlight)}, {QStringLiteral("highlightedText"), role(QPalette::HighlightedText)},
            {QStringLiteral("disabledText"), role(QPalette::Text, QPalette::Disabled)},
            {QStringLiteral("disabledBase"), role(QPalette::Base, QPalette::Disabled)}
        };
        const QFont font = QGuiApplication::font();
        // Qt font preferences are independent from logical screen DPI. Preserve
        // the historical minimum and grow when the actual application font is
        // larger. Windows text-scaling behavior remains a real-machine gate.
        const qreal pt = font.pointSizeF();
        const qreal scale = pt > 0 ? qMax<qreal>(1.0, pt / 9.0)
            : qMax<qreal>(1.0, font.pixelSize() / 12.0);
        if (m_effective == effective && m_systemColors == colors && m_reducedMotion == reduced
            && qFuzzyCompare(m_textScale, scale)) return;
        m_effective = effective; m_systemColors = colors; m_reducedMotion = reduced; m_textScale = scale;
        emit appearanceChanged();
    }
    QGuiApplication &m_app;
    QString m_desired;
    QString m_effective;
    QVariantMap m_systemColors;
    bool m_reducedMotion = false;
    bool m_refreshPending = false;
    qreal m_textScale = 1.0;
};
