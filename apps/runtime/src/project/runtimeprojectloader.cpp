#include "runtimeprojectloader.h"

#include "project/runtimecanonicalload.h"
#include "project/runtimeprojectview.h"

#include <filesystem>
#include <QUrl>

namespace huayan::runtime {

RuntimeProjectLoader::RuntimeProjectLoader(QObject* parent, bool allowCanonicalPreview)
    : QObject(parent), m_allowCanonicalPreview(allowCanonicalPreview)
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
    if (!m_allowCanonicalPreview) {
        m_loadState = QStringLiteral("package-admission-required");
        m_loadMessage = QStringLiteral("正式运行仅允许加载已签发的 RuntimePackage，不能直接打开 .hy 工程。");
        m_loadDetail = QStringLiteral("PRODUCTION trust domain requires --package-dir native admission");
        m_ok = false;
        m_projectDocument.clear();
        emit projectDocumentChanged();
        emit stateChanged();
        return {};
    }
    // QML FileDialog.selectedFile is a QUrl (file:///C:/...), whereas the
    // canonical repository accepts native filesystem paths. Decode at this
    // boundary, not with manual file:// stripping (spaces, Unicode, UNC).
    // Direct CLI/native paths remain untouched; remote URI schemes are denied.
    QString nativePath = path;
    if (path.startsWith(QStringLiteral("file:"), Qt::CaseInsensitive)) {
        const QUrl fileUrl(path);
        nativePath = fileUrl.isLocalFile() ? fileUrl.toLocalFile() : QString();
    } else if (path.contains(QStringLiteral("://"))) {
        nativePath.clear();
    }
    const RuntimeProjectLoadResult load =
        loadRuntimeProjectFromCanonicalPath(toFilesystemPath(nativePath));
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
