#include "local_fs_rustfs.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QProcessEnvironment>
#include <QDirIterator>

#include <QtLogging>

LocalFileSystemRustFS::LocalFileSystemRustFS()
{
    const auto env = QProcessEnvironment::systemEnvironment();
    if (env.contains(QStringLiteral("RUSTFS_ROOT"))) {
        m_rootDir = env.value(QStringLiteral("RUSTFS_ROOT"));
    } else {
        m_rootDir = QCoreApplication::applicationDirPath();
    }
    m_rootDir = QDir::cleanPath(m_rootDir) + QStringLiteral("/.rustfs");
}

LocalFileSystemRustFS::LocalFileSystemRustFS(const QString &rootDir)
    : m_rootDir(QDir::cleanPath(rootDir) + QStringLiteral("/.rustfs"))
{
}

QString LocalFileSystemRustFS::keyToPath(const QString &key) const
{
    // 防止路径穿越：将 ".." 替换为 "__"
    QString safeKey = key;
    safeKey.replace(QStringLiteral(".."), QStringLiteral("__"));
    return m_rootDir + QStringLiteral("/") + safeKey;
}

bool LocalFileSystemRustFS::put(const QString &key, const QByteArray &data)
{
    const QString path = keyToPath(key);
    QFileInfo fi(path);
    QDir dir = fi.absoluteDir();
    if (!dir.exists()) {
        if (!dir.mkpath(QStringLiteral("."))) {
            qWarning() << "LocalFileSystemRustFS::put: failed to create directory for" << path;
            return false;
        }
    }

    QFile file(path);
    if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
        qWarning() << "LocalFileSystemRustFS::put: failed to open" << path << file.errorString();
        return false;
    }

    qint64 written = file.write(data);
    file.close();

    if (written != data.size()) {
        qWarning() << "LocalFileSystemRustFS::put: partial write" << written << "!=" << data.size();
        return false;
    }

    return true;
}

QByteArray LocalFileSystemRustFS::get(const QString &key)
{
    const QString path = keyToPath(key);
    QFile file(path);
    if (!file.exists()) {
        return QByteArray();
    }

    if (!file.open(QIODevice::ReadOnly)) {
        qWarning() << "LocalFileSystemRustFS::get: failed to open" << path << file.errorString();
        return QByteArray();
    }

    QByteArray data = file.readAll();
    file.close();
    return data;
}

bool LocalFileSystemRustFS::remove(const QString &key)
{
    const QString path = keyToPath(key);
    QFile file(path);
    if (!file.exists()) {
        return true; // 不存在视为成功（幂等）
    }

    if (!file.remove()) {
        qWarning() << "LocalFileSystemRustFS::remove: failed to remove" << path << file.errorString();
        return false;
    }

    return true;
}

QStringList LocalFileSystemRustFS::list(const QString &prefix)
{
    QStringList result;
    const QString searchDir = m_rootDir + QStringLiteral("/") + prefix;

    QFileInfo fi(searchDir);
    QString baseDir;
    QString filterPrefix;

    if (fi.isDir()) {
        // prefix 本身是一个目录，列出该目录下所有内容
        baseDir = m_rootDir;
        filterPrefix = prefix;
    } else {
        // prefix 是部分路径前缀，在根目录下搜索
        baseDir = m_rootDir;
        filterPrefix = prefix;
    }

    QDirIterator it(m_rootDir, QDir::Files | QDir::NoDotAndDotDot, QDirIterator::Subdirectories);
    while (it.hasNext()) {
        it.next();
        QString filePath = it.filePath();
        // 转换为相对路径
        QString relativePath = filePath.mid(m_rootDir.length() + 1);

        if (prefix.isEmpty() || relativePath.startsWith(prefix)) {
            result.append(relativePath);
        }
    }

    result.sort();
    return result;
}

bool LocalFileSystemRustFS::exists(const QString &key)
{
    const QString path = keyToPath(key);
    return QFile::exists(path);
}
