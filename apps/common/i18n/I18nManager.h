#ifndef HUAYAN_I18NMANAGER_H
#define HUAYAN_I18NMANAGER_H

#include <QHash>
#include <QJsonDocument>
#include <QJsonObject>
#include <QMutex>
#include <QReadWriteLock>
#include <QString>
#include <QDir>
#include <QFile>
#include <QDebug>

namespace huayan {

/// I18nManager — thread-safe internationalization manager.
///
/// Loads JSON language files from a configurable base directory and provides
/// `tr(key)` translation lookups. Falls back to the key itself when the
/// translation is missing.
class I18nManager {
public:
    /// Returns the global singleton instance.
    static I18nManager &instance();

    /// Load a language file by locale code (e.g. "zh-CN", "en").
    /// Returns true on success, false if the file cannot be read.
    /// Thread-safe: acquires a write lock.
    bool loadLanguage(const QString &locale);

    /// Translate a key to the currently loaded language.
    /// Returns the translated string, or the key itself if not found.
    /// Thread-safe: acquires a read lock.
    QString tr(const QString &key) const;

    /// Returns the currently active locale code (e.g. "zh-CN", "en").
    QString currentLocale() const;

    /// Set the base directory for language files.
    /// Defaults to "apps/common/i18n/" relative to the application dir.
    void setBaseDir(const QString &path);

    /// Returns the base directory path.
    QString baseDir() const;

    /// Returns all supported locale codes (discovered on startup or set manually).
    QStringList availableLocales() const;

private:
    I18nManager();
    ~I18nManager() = default;
    I18nManager(const I18nManager &) = delete;
    I18nManager &operator=(const I18nManager &) = delete;

    mutable QReadWriteLock m_rwLock;
    QString m_baseDir;
    QString m_currentLocale;
    QHash<QString, QString> m_translations;
    QStringList m_availableLocales;
};

} // namespace huayan

#endif // HUAYAN_I18NMANAGER_H
