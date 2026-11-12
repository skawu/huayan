#ifndef HUAYAN_I18NMANAGER_H
#define HUAYAN_I18NMANAGER_H

#include <QObject>
#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QReadWriteLock>
#include <QString>
#include <QStringList>

namespace huayan {

/// I18nManager — thread-safe internationalization manager (QObject singleton).
///
/// Loads JSON language files from a configurable base directory and provides
/// `translate(key)` lookups. Falls back to the key itself when the translation
/// is missing. Exposed to QML as the context property `i18n`
/// (see apps/runtime/src/main.cpp): use `i18n.translate("key")` inside bindings
/// and reference `i18n.translationVersion` so they re-evaluate on language change.
class I18nManager : public QObject {
    Q_OBJECT
    Q_PROPERTY(QString language READ language NOTIFY languageChanged)
    Q_PROPERTY(int translationVersion READ translationVersion NOTIFY languageChanged)

public:
    /// Returns the global singleton instance.
    static I18nManager &instance();

    /// Load a language file by locale code (e.g. "zh-CN", "en").
    /// Returns true on success, false if the file cannot be read.
    /// Thread-safe: acquires a write lock. Emits languageChanged().
    Q_INVOKABLE bool loadLanguage(const QString &locale);

    /// Translate a key to the currently loaded language.
    /// Returns the translated string, or the key itself if not found.
    /// Thread-safe: acquires a read lock.
    Q_INVOKABLE QString translate(const QString &key) const;

    /// All supported locale codes (discovered from the base directory).
    Q_INVOKABLE QStringList availableLocales() const;

    /// Returns the currently active locale code (e.g. "zh-CN", "en").
    QString currentLocale() const;

    /// Set the base directory for language files.
    void setBaseDir(const QString &path);

    /// Returns the base directory path.
    QString baseDir() const;

signals:
    /// Emitted after a successful loadLanguage(); bumps translationVersion.
    void languageChanged();

private:
    explicit I18nManager(QObject *parent = nullptr);
    ~I18nManager() override = default;
    I18nManager(const I18nManager &) = delete;
    I18nManager &operator=(const I18nManager &) = delete;

    QString language() const;
    int translationVersion() const;

    mutable QReadWriteLock m_rwLock;
    QString m_baseDir;
    QString m_currentLocale;
    QHash<QString, QString> m_translations;
    QStringList m_availableLocales;
    int m_version = 0;
};

} // namespace huayan

#endif // HUAYAN_I18NMANAGER_H
