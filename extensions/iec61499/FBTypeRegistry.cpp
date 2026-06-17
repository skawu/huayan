#include "FBTypeRegistry.h"

#include "CompositeFBTypeDefinition.h"
#include "FunctionBlock.h"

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
    definitions_.remove(typeName);
    return true;
}

// ═══════════════════════════════════════════════════════════════
//  JSON 导入/导出
// ═══════════════════════════════════════════════════════════════

void FBTypeRegistry::registerType(const CompositeFBTypeDefinition &def)
{
    if (def.meta.typeName.isEmpty())
        return;

    compositeDefs_.insert(def.meta.typeName, def);
    definitions_.insert(def.meta.typeName, def.meta);
    factories_.insert(def.meta.typeName, [this, typeName = def.meta.typeName]() -> FunctionBlock * {
        auto it = compositeDefs_.constFind(typeName);
        if (it != compositeDefs_.constEnd()) {
            return new CompositeFunctionBlock(it.value());
        }
        return nullptr;
    });
}

QVector<CompositeFBTypeDefinition> FBTypeRegistry::compositeDefinitions() const
{
    return compositeDefs_.values();
}

void FBTypeRegistry::registerType(const FBTypeDefinition &def)
{
    if (def.typeName.isEmpty())
        return;

    // 存储定义用于导出
    definitions_.insert(def.typeName, def);

    // 注册工厂：创建 BasicFunctionBlock 并根据定义填充端口
    factories_.insert(def.typeName, [def]() -> FunctionBlock * {
        auto *fb = new BasicFunctionBlock();
        fb->setName(def.typeName);

        for (const auto &p : def.eventInputs)
            fb->eventInputs.append({p.name, true});

        for (const auto &p : def.eventOutputs)
            fb->eventOutputs.append({p.name, false});

        for (const auto &p : def.dataInputs) {
            QVariant defaultVal;
            if (p.dataType == QStringLiteral("BOOL"))
                defaultVal = QVariant(false);
            else if (p.dataType == QStringLiteral("INT"))
                defaultVal = QVariant(0);
            else if (p.dataType == QStringLiteral("REAL"))
                defaultVal = QVariant(0.0);
            else
                defaultVal = QVariant(QString());
            fb->dataInputs.append({p.name, defaultVal, defaultVal, true});
        }

        for (const auto &p : def.dataOutputs) {
            QVariant defaultVal;
            if (p.dataType == QStringLiteral("BOOL"))
                defaultVal = QVariant(false);
            else if (p.dataType == QStringLiteral("INT"))
                defaultVal = QVariant(0);
            else if (p.dataType == QStringLiteral("REAL"))
                defaultVal = QVariant(0.0);
            else
                defaultVal = QVariant(QString());
            fb->dataOutputs.append({p.name, defaultVal, defaultVal, false});
        }

        return fb;
    });
}

QVector<FBTypeDefinition> FBTypeRegistry::registeredTypes() const
{
    return definitions_.values();
}

void FBTypeRegistry::loadFromDefinitions(const QVector<FBTypeDefinition> &types)
{
    for (const auto &def : types)
        registerType(def);
}

// ═══════════════════════════════════════════════════════════════
//  Serialization
// ═══════════════════════════════════════════════════════════════
