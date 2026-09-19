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
    m_factories.insert(typeName, std::move(factory));
}

FunctionBlock *FBTypeRegistry::create(const QString &typeName, QObject *parent)
{
    auto it = m_factories.constFind(typeName);
    if (it == m_factories.constEnd())
        return nullptr;

    auto *fb = it.value()();
    if (fb && parent)
        fb->setParent(parent);
    return fb;
}

QStringList FBTypeRegistry::availableTypes() const
{
    return m_factories.keys();
}

bool FBTypeRegistry::contains(const QString &typeName) const
{
    return m_factories.contains(typeName);
}

bool FBTypeRegistry::unregisterType(const QString &typeName)
{
    if (!m_factories.contains(typeName))
        return false;
    m_factories.remove(typeName);
    m_definitions.remove(typeName);
    return true;
}

// ═══════════════════════════════════════════════════════════════
//  JSON 导入/导出
// ═══════════════════════════════════════════════════════════════

void FBTypeRegistry::registerType(const CompositeFBTypeDefinition &def)
{
    if (def.meta.typeName.isEmpty())
        return;

    m_compositeDefs.insert(def.meta.typeName, def);
    m_definitions.insert(def.meta.typeName, def.meta);
    m_factories.insert(def.meta.typeName, [this, typeName = def.meta.typeName]() -> FunctionBlock * {
        auto it = m_compositeDefs.constFind(typeName);
        if (it != m_compositeDefs.constEnd()) {
            return new CompositeFunctionBlock(it.value());
        }
        return nullptr;
    });
}

QVector<CompositeFBTypeDefinition> FBTypeRegistry::compositeDefinitions() const
{
    return m_compositeDefs.values();
}

void FBTypeRegistry::registerType(const FBTypeDefinition &def)
{
    if (def.typeName.isEmpty())
        return;

    // 存储定义用于导出
    m_definitions.insert(def.typeName, def);

    // 注册工厂：创建 BasicFunctionBlock 并根据定义填充端口
    m_factories.insert(def.typeName, [def]() -> FunctionBlock * {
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
    return m_definitions.values();
}

void FBTypeRegistry::loadFromDefinitions(const QVector<FBTypeDefinition> &types)
{
    for (const auto &def : types)
        registerType(def);
}

// ═══════════════════════════════════════════════════════════════
//  Serialization
// ═══════════════════════════════════════════════════════════════
