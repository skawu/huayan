#include "tagservicefactory.h"

#include "mocktagservice.h"
#include "statictagservice.h"

ITagService *TagServiceFactory::create(const QString &backend,
                                       const QString &sourcePath,
                                       QObject *parent,
                                       QString *errorMessage)
{
    const QString normalizedBackend = backend.trimmed().toLower();

    if (normalizedBackend.isEmpty()) {
        if (errorMessage) {
            *errorMessage = QStringLiteral(
                "Tag backend is not selected. Mock data is never selected implicitly; "
                "use --tag-backend mock only for an explicit simulation run.");
        }
        return nullptr;
    }

    if (normalizedBackend == "mock") {
        return new MockTagService(parent);
    }

    if (normalizedBackend == "static") {
        auto *service = new StaticTagService(parent);
        if (sourcePath.isEmpty()) {
            if (errorMessage) {
                *errorMessage = QStringLiteral("Static tag backend requires a --tag-file path.");
            }
            delete service;
            return nullptr;
        }

        QString loadError;
        if (!service->loadFromFile(sourcePath, &loadError)) {
            if (errorMessage) {
                *errorMessage = loadError;
            }
            delete service;
            return nullptr;
        }

        return service;
    }

    if (errorMessage) {
        *errorMessage = QString("Unsupported tag backend: %1").arg(backend);
    }
    return nullptr;
}
