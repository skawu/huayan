#include "I18nManager.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QDebug>

namespace huayan {

I18nManager::I18nManager(QObject *parent)
    : QObject(parent)
    , m_baseDir("apps/common/i18n")
    , m_currentLocale("zh-CN")
{
    // Discover available locale files on initialization. The runtime install
    // path is set via setBaseDir() from main.cpp before the first loadLanguage().
    QDir dir(m_baseDir);
    if (dir.exists()) {
        const auto files = dir.entryList({"*.json"}, QDir::Files, QDir::Name);
        for (const auto &file : files) {
            QString locale = QFileInfo(file).completeBaseName();
            if (!locale.isEmpty()) {
                m_availableLocales.append(locale);
            }
        }
    }
}

I18nManager &I18nManager::instance() {
    static I18nManager inst;
    return inst;
}

bool I18nManager::loadLanguage(const QString &locale) {
    // Try multiple candidate paths (relative base dir + alongside the binary).
    QStringList candidates = {
        QDir::cleanPath(m_baseDir + "/" + locale + ".json"),
        QDir::cleanPath(QCoreApplication::applicationDirPath() + "/" + m_baseDir + "/" + locale + ".json"),
    };

    QString filePath;
    for (const auto &candidate : candidates) {
        if (QFile::exists(candidate)) {
            filePath = candidate;
            break;
        }
    }

    if (filePath.isEmpty()) {
        qWarning() << "I18nManager: language file not found for locale:" << locale
                   << "searched in" << candidates;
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
        qWarning() << "I18nManager: JSON parse error in" << filePath << ":"
                   << parseError.errorString();
        return false;
    }

    if (!doc.isObject()) {
        qWarning() << "I18nManager: JSON root is not an object in" << filePath;
        return false;
    }

    QJsonObject obj = doc.object();

    QWriteLocker locker(&m_rwLock);
    m_translations.clear();
    for (auto it = obj.begin(); it != obj.end(); ++it) {
        m_translations.insert(it.key(), it.value().toString());
    }
    m_currentLocale = locale;
    ++m_version;
    qInfo() << "I18nManager: loaded" << m_translations.size()
            << "translations for locale:" << locale;
    locker.unlock();
    emit languageChanged();
    return true;
}

QString I18nManager::translate(const QString &key) const {
    QReadLocker locker(&m_rwLock);
    auto it = m_translations.constFind(key);
    if (it != m_translations.constEnd()) {
        return it.value();
    }
    return key;
}

QStringList I18nManager::availableLocales() const {
    QReadLocker locker(&m_rwLock);
    return m_availableLocales;
}

QString I18nManager::currentLocale() const {
    QReadLocker locker(&m_rwLock);
    return m_currentLocale;
}

void I18nManager::setBaseDir(const QString &path) {
    QWriteLocker locker(&m_rwLock);
    m_baseDir = path;
    m_availableLocales.clear();
    QDir dir(m_baseDir);
    if (dir.exists()) {
        const auto files = dir.entryList({"*.json"}, QDir::Files, QDir::Name);
        for (const auto &file : files) {
            QString locale = QFileInfo(file).completeBaseName();
            if (!locale.isEmpty()) {
                m_availableLocales.append(locale);
            }
        }
    }
}

QString I18nManager::baseDir() const {
    QReadLocker locker(&m_rwLock);
    return m_baseDir;
}

QString I18nManager::language() const {
    QReadLocker locker(&m_rwLock);
    return m_currentLocale;
}

int I18nManager::translationVersion() const {
    QReadLocker locker(&m_rwLock);
    return m_version;
}

} // namespace huayan
