#include "SIFBRegistry.h"

// ═══════════════════════════════════════════════════════════════
//  SIFBRegistry
// ═══════════════════════════════════════════════════════════════

SIFBRegistry &SIFBRegistry::instance()
{
    static SIFBRegistry reg;
    return reg;
}

void SIFBRegistry::registerType(const QString &typeName, FactoryFunc factory)
{
    factories_.insert(typeName, std::move(factory));
}

ServiceInterfaceFunctionBlock *SIFBRegistry::create(const QString &typeName, QObject *parent)
{
    auto it = factories_.constFind(typeName);
    if (it == factories_.constEnd())
        return nullptr;

    auto *fb = it.value()();
    if (fb && parent)
        fb->setParent(parent);
    return fb;
}

QStringList SIFBRegistry::availableTypes() const
{
    return factories_.keys();
}

bool SIFBRegistry::contains(const QString &typeName) const
{
    return factories_.contains(typeName);
}

void SIFBRegistry::registerPredefinedTypes()
{
    auto &reg = instance();

    reg.registerType(QStringLiteral("MQTTInputSIFB"), []() -> ServiceInterfaceFunctionBlock * {
        return new MQTTInputSIFB();
    });

    reg.registerType(QStringLiteral("MQTTOutputSIFB"), []() -> ServiceInterfaceFunctionBlock * {
        return new MQTTOutputSIFB();
    });

    reg.registerType(QStringLiteral("InternalAdapterSIFB"), []() -> ServiceInterfaceFunctionBlock * {
        return new InternalAdapterSIFB();
    });
}

// ═══════════════════════════════════════════════════════════════
//  MQTTInputSIFB
// ═══════════════════════════════════════════════════════════════

MQTTInputSIFB::MQTTInputSIFB(QObject *parent)
    : ServiceInterfaceFunctionBlock(parent)
{
    adapterType_ = QStringLiteral("mqtt_input");

    // 输出事件：DATA_RECEIVED（无输入事件，由外部 MQTT 数据到达触发）
    eventOutputs.append({QStringLiteral("DATA_RECEIVED"), false /* isInput */});

    // 数据输入：topic（QString）、payload（QVariant）
    dataInputs.append({QStringLiteral("topic"),        QVariant(QString()), QVariant(QString()), true /* isInput */});
    dataInputs.append({QStringLiteral("payload"),      QVariant(),          QVariant(),          true /* isInput */});

    // 数据输出：receivedPayload（QVariant）、timestamp（qint64 → QVariant）
    dataOutputs.append({QStringLiteral("receivedPayload"), QVariant(),                              QVariant(),                            false /* isInput */});
    dataOutputs.append({QStringLiteral("timestamp"),       QVariant(static_cast<qlonglong>(0)),     QVariant(static_cast<qlonglong>(0)),   false /* isInput */});
}

// ═══════════════════════════════════════════════════════════════
//  MQTTOutputSIFB
// ═══════════════════════════════════════════════════════════════

MQTTOutputSIFB::MQTTOutputSIFB(QObject *parent)
    : ServiceInterfaceFunctionBlock(parent)
{
    adapterType_ = QStringLiteral("mqtt_output");

    // 输入事件：SEND
    eventInputs.append({QStringLiteral("SEND"), true /* isInput */});

    // 输出事件：SENT, ERROR
    eventOutputs.append({QStringLiteral("SENT"),  false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"), false /* isInput */});

    // 数据输入：topic（QString）、payload（QVariant）
    dataInputs.append({QStringLiteral("topic"),   QVariant(QString()), QVariant(QString()), true /* isInput */});
    dataInputs.append({QStringLiteral("payload"), QVariant(),          QVariant(),          true /* isInput */});

    // 数据输出：resultCode（int → QVariant）、errorMessage（QString）
    dataOutputs.append({QStringLiteral("resultCode"),   QVariant(0),           QVariant(0),           false /* isInput */});
    dataOutputs.append({QStringLiteral("errorMessage"), QVariant(QString()),  QVariant(QString()),  false /* isInput */});
}

// ═══════════════════════════════════════════════════════════════
//  InternalAdapterSIFB
// ═══════════════════════════════════════════════════════════════

InternalAdapterSIFB::InternalAdapterSIFB(QObject *parent)
    : ServiceInterfaceFunctionBlock(parent)
{
    adapterType_ = QStringLiteral("internal_adapter");

    // 输入事件：REQUEST
    eventInputs.append({QStringLiteral("REQUEST"), true /* isInput */});

    // 输出事件：RESPONSE, ERROR
    eventOutputs.append({QStringLiteral("RESPONSE"), false /* isInput */});
    eventOutputs.append({QStringLiteral("ERROR"),    false /* isInput */});

    // 数据输入：adapterType（QString）、requestData（QVariantMap → QVariant）
    dataInputs.append({QStringLiteral("adapterType"),  QVariant(QString()), QVariant(QString()), true /* isInput */});
    dataInputs.append({QStringLiteral("requestData"),  QVariant(),          QVariant(),          true /* isInput */});

    // 数据输出：responseData（QVariantMap → QVariant）、statusCode（int）
    dataOutputs.append({QStringLiteral("responseData"), QVariant(),  QVariant(),  false /* isInput */});
    dataOutputs.append({QStringLiteral("statusCode"),    QVariant(0), QVariant(0), false /* isInput */});
}
