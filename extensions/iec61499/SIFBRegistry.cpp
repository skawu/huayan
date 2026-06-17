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
//  内置 SIFB 类型定义（用于 JSON 导出）
// ═══════════════════════════════════════════════════════════════

QVector<FBTypeDefinition> SIFBRegistry::builtInTypes() const
{
    QVector<FBTypeDefinition> types;

    // ── AIBlock ───────────────────────────────────────────────
    {
        FBTypeDefinition ai;
        ai.typeName = QStringLiteral("AIBlock");
        ai.category = QStringLiteral("basic");

        ai.eventInputs.append({QStringLiteral("UPDATE"),  QStringLiteral("event"), QStringLiteral()});
        ai.eventOutputs.append({QStringLiteral("UPDATED"), QStringLiteral("event"), QStringLiteral()});
        ai.eventOutputs.append({QStringLiteral("ERROR"),   QStringLiteral("event"), QStringLiteral()});

        ai.dataInputs.append({QStringLiteral("SCALING_MIN"), QStringLiteral("data"), QStringLiteral("REAL")});
        ai.dataInputs.append({QStringLiteral("SCALING_MAX"), QStringLiteral("data"), QStringLiteral("REAL")});
        ai.dataInputs.append({QStringLiteral("FILTER_TC"),   QStringLiteral("data"), QStringLiteral("REAL")});

        ai.dataOutputs.append({QStringLiteral("VALUE"),     QStringLiteral("data"), QStringLiteral("REAL")});
        ai.dataOutputs.append({QStringLiteral("RAW_VALUE"), QStringLiteral("data"), QStringLiteral("REAL")});
        ai.dataOutputs.append({QStringLiteral("QUALITY"),   QStringLiteral("data"), QStringLiteral("BOOL")});

        types.append(ai);
    }

    // ── AOBlock ───────────────────────────────────────────────
    {
        FBTypeDefinition ao;
        ao.typeName = QStringLiteral("AOBlock");
        ao.category = QStringLiteral("basic");

        ao.eventInputs.append({QStringLiteral("WRITE"),  QStringLiteral("event"), QStringLiteral()});
        ao.eventOutputs.append({QStringLiteral("WRITTEN"), QStringLiteral("event"), QStringLiteral()});
        ao.eventOutputs.append({QStringLiteral("ERROR"),   QStringLiteral("event"), QStringLiteral()});

        ao.dataInputs.append({QStringLiteral("VALUE"),       QStringLiteral("data"), QStringLiteral("REAL")});
        ao.dataInputs.append({QStringLiteral("RANGE_MIN"),   QStringLiteral("data"), QStringLiteral("REAL")});
        ao.dataInputs.append({QStringLiteral("RANGE_MAX"),   QStringLiteral("data"), QStringLiteral("REAL")});
        ao.dataInputs.append({QStringLiteral("OUTPUT_TYPE"), QStringLiteral("data"), QStringLiteral("STRING")});

        ao.dataOutputs.append({QStringLiteral("CURRENT_OUTPUT"), QStringLiteral("data"), QStringLiteral("REAL")});
        ao.dataOutputs.append({QStringLiteral("QUALITY"),        QStringLiteral("data"), QStringLiteral("BOOL")});

        types.append(ao);
    }

    // ── DIBlock ───────────────────────────────────────────────
    {
        FBTypeDefinition di;
        di.typeName = QStringLiteral("DIBlock");
        di.category = QStringLiteral("basic");

        di.eventInputs.append({QStringLiteral("UPDATE"),  QStringLiteral("event"), QStringLiteral()});
        di.eventOutputs.append({QStringLiteral("UPDATED"), QStringLiteral("event"), QStringLiteral()});
        di.eventOutputs.append({QStringLiteral("ERROR"),   QStringLiteral("event"), QStringLiteral()});

        di.dataInputs.append({QStringLiteral("DEBOUNCE_MS"), QStringLiteral("data"), QStringLiteral("INT")});
        di.dataInputs.append({QStringLiteral("INVERT"),      QStringLiteral("data"), QStringLiteral("BOOL")});

        di.dataOutputs.append({QStringLiteral("VALUE"),     QStringLiteral("data"), QStringLiteral("BOOL")});
        di.dataOutputs.append({QStringLiteral("RAW_VALUE"), QStringLiteral("data"), QStringLiteral("BOOL")});
        di.dataOutputs.append({QStringLiteral("QUALITY"),   QStringLiteral("data"), QStringLiteral("BOOL")});

        types.append(di);
    }

    // ── DOBlock ───────────────────────────────────────────────
    {
        FBTypeDefinition dout;
        dout.typeName = QStringLiteral("DOBlock");
        dout.category = QStringLiteral("basic");

        dout.eventInputs.append({QStringLiteral("WRITE"),  QStringLiteral("event"), QStringLiteral()});
        dout.eventOutputs.append({QStringLiteral("WRITTEN"), QStringLiteral("event"), QStringLiteral()});
        dout.eventOutputs.append({QStringLiteral("ERROR"),   QStringLiteral("event"), QStringLiteral()});

        dout.dataInputs.append({QStringLiteral("VALUE"),         QStringLiteral("data"), QStringLiteral("BOOL")});
        dout.dataInputs.append({QStringLiteral("INVERT"),        QStringLiteral("data"), QStringLiteral("BOOL")});
        dout.dataInputs.append({QStringLiteral("INITIAL_STATE"), QStringLiteral("data"), QStringLiteral("BOOL")});

        dout.dataOutputs.append({QStringLiteral("CURRENT_OUTPUT"), QStringLiteral("data"), QStringLiteral("BOOL")});
        dout.dataOutputs.append({QStringLiteral("QUALITY"),        QStringLiteral("data"), QStringLiteral("BOOL")});

        types.append(dout);
    }

    return types;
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
