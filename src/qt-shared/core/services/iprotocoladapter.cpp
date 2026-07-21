#include "iprotocoladapter.h"

#include <QMutex>
#include <QMap>
#include <QMutexLocker>
#include <QStringList>

// ── ProtocolAdapterRegistry ───────────────────────────────────────

static QMap<QString, ProtocolAdapterFactory> s_factories;
static QMutex s_mutex;

void ProtocolAdapterRegistry::registerAdapter(const QString &type, ProtocolAdapterFactory factory)
{
    QMutexLocker locker(&s_mutex);
    s_factories.insert(type, std::move(factory));
}

IProtocolAdapter *ProtocolAdapterRegistry::createAdapter(const QString &type)
{
    QMutexLocker locker(&s_mutex);
    auto it = s_factories.constFind(type);
    if (it != s_factories.constEnd()) {
        return it.value()();
    }
    return nullptr;
}

QStringList ProtocolAdapterRegistry::availableAdapters()
{
    QMutexLocker locker(&s_mutex);
    return s_factories.keys();
}
