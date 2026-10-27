#include "runtimeprojectloader.h"

#include "project/runtimecanonicalload.h"
#include "project/runtimeprojectview.h"

#include <filesystem>

namespace huayan::runtime {

RuntimeProjectLoader::RuntimeProjectLoader(QObject* parent)
    : QObject(parent)
{
}

std::filesystem::path RuntimeProjectLoader::toFilesystemPath(const QString& path)
{
#ifdef Q_OS_WIN
    return std::filesystem::path(path.toStdWString());
#else
    return std::filesystem::path(path.toUtf8().constData());
#endif
}

QVariantMap RuntimeProjectLoader::loadFromPath(const QString& path)
{
    const RuntimeProjectLoadResult load = loadRuntimeProjectFromCanonicalPath(toFilesystemPath(path));
    m_loadState = QString::fromUtf8(runtimeProjectLoadStateToken(load.state));
    m_loadMessage = QString::fromUtf8(runtimeProjectPrimaryMessage(load.state));
    m_loadDetail = QString::fromStdString(load.detail);
    m_ok = load.ok();
    if (m_ok) {
        m_projectDocument = runtimeProjectView(load.document);
    } else {
        m_projectDocument.clear();
    }
    emit projectDocumentChanged();
    emit stateChanged();
    return m_projectDocument;
}

}  // namespace huayan::runtime
