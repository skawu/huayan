#include "I18nManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

namespace huayan {

I18nManager::I18nManager()
    : baseDir_("apps/common/i18n")
    , currentLocale_("zh-CN")
{
    // Discover available locale files on initialization
    QDir dir(baseDir_);
    if (dir.exists()) {
        const auto files = dir.entryList({"*.json"}, QDir::Files, QDir::Name);
        for (const auto &file : files) {
            QString locale = QFileInfo(file).completeBaseName();
            if (!locale.isEmpty()) {
                availableLocales_.append(locale);
            }
        }
    }
    // Always load the default locale
    loadLanguage(currentLocale_);
}

I18nManager &I18nManager::instance() {
    static I18nManager inst;
    return inst;
}

bool I18nManager::loadLanguage(const QString &locale) {
    // Try multiple candidate paths
    QStringList candidates = {
        QDir::cleanPath(baseDir_ + "/" + locale + ".json"),
        QDir::cleanPath(QCoreApplication::applicationDirPath() + "/" + baseDir_ + "/" + locale + ".json"),
    };

    QString filePath;
    for (const auto &candidate : candidates) {
        if (QFile::exists(candidate)) {
            filePath = candidate;
            break;
        }
    }

    if (filePath.isEmpty()) {
        qWarning() << "I18nManager: language file not found for locale:" << locale << "searched in" << candidates;
        return false;
    }

    QFile file(filePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "I18nManager: cannot open file:" << filePath;
        return false;
    }

    QByteArray data = file.readAll();
    file.close();

    QJsonParseError parseError;
    QJsonDocument doc = QJsonDocument::fromJson(data, &parseError);
    if (parseError.error != QJsonParseError::NoError) {
        qWarning() << "I18nManager: JSON parse error in" << filePath << ":" << parseError.errorString();
        return false;
    }

    if (!doc.isObject()) {
        qWarning() << "I18nManager: JSON root is not an object in" << filePath;
        return false;
    }

    QJsonObject obj = doc.object();

    // Acquire write lock and update translations atomically
    QWriteLocker locker(&rwLock_);
    translations_.clear();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        translations_.insert(it.key(), it.value().toString());
    }
    currentLocale_ = locale;

    qInfo() << "I18nManager: loaded" << translations_.size() << "translations for locale:" << locale;
    return true;
}

QString I18nManager::tr(const QString &key) const {
    QReadLocker locker(&rwLock_);
    auto it = translations_.constFind(key);
    if (it != translations_.constEnd()) {
        return it.value();
    }
    return key;
}

QString I18nManager::currentLocale() const {
    QReadLocker locker(&rwLock_);
    return currentLocale_;
}

void I18nManager::setBaseDir(const QString &path) {
    QWriteLocker locker(&rwLock_);
    baseDir_ = path;
    // Re-discover available locales
    QDir dir(baseDir_);
    availableLocales_.clear();
    if (dir.exists()) {
        const auto files = dir.entryList({"*.json"}, QDir::Files, QDir::Name);
        for (const auto &file : files) {
            QString locale = QFileInfo(file).completeBaseName();
            if (!locale.isEmpty()) {
                availableLocales_.append(locale);
            }
        }
    }
}

QString I18nManager::baseDir() const {
    QReadLocker locker(&rwLock_);
    return baseDir_;
}

QStringList I18nManager::availableLocales() const {
    QReadLocker locker(&rwLock_);
    return availableLocales_;
}

} // namespace huayan
