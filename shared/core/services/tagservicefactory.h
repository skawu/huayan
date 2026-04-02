#ifndef HUAYAN_CORE_SERVICES_TAGSERVICEFACTORY_H
#define HUAYAN_CORE_SERVICES_TAGSERVICEFACTORY_H

#include <QString>

class QObject;
class ITagService;

class TagServiceFactory
{
public:
    static ITagService *create(const QString &backend,
                               const QString &sourcePath,
                               QObject *parent,
                               QString *errorMessage = nullptr);
};

#endif // HUAYAN_CORE_SERVICES_TAGSERVICEFACTORY_H
