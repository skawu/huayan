#pragma once

#include <QObject>
#include <QTranslator>
#include <QPointer>
#include <QString>
#include <QGuiApplication>

class I18nManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString language READ language WRITE setLanguage NOTIFY languageChanged)

public:
    explicit I18nManager(QGuiApplication* app, QObject* parent = nullptr);

    QString language() const { return m_language; }
    Q_INVOKABLE void setLanguage(const QString& lang);
    Q_INVOKABLE QString trText(const QString& key) const;

signals:
    void languageChanged();

private:
    QPointer<QGuiApplication> m_app;
    QTranslator m_translator;
    QString m_language = QStringLiteral("zh_CN");
};
