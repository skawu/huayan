#include "FBTypeRegistry.h"

// ═══════════════════════════════════════════════════════════════
//  FBTypeRegistry
// ═══════════════════════════════════════════════════════════════

FBTypeRegistry &FBTypeRegistry::instance()
{
    static FBTypeRegistry reg;
    return reg;
}

void FBTypeRegistry::registerType(const QString &typeName, FactoryFunc factory)
{
    factories_.insert(typeName, std::move(factory));
}

FunctionBlock *FBTypeRegistry::create(const QString &typeName, QObject *parent)
{
    auto it = factories_.constFind(typeName);
    if (it == factories_.constEnd())
        return nullptr;

    auto *fb = it.value()();
    if (fb && parent)
        fb->setParent(parent);
    return fb;
}

QStringList FBTypeRegistry::availableTypes() const
{
    return factories_.keys();
}

bool FBTypeRegistry::contains(const QString &typeName) const
{
    return factories_.contains(typeName);
}

bool FBTypeRegistry::unregisterType(const QString &typeName)
{
    if (!factories_.contains(typeName))
        return false;
    factories_.remove(typeName);
    return true;
}
