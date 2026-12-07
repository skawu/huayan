#ifndef HUAYAN_IEC61499_FUNCTIONBLOCK_H
#define HUAYAN_IEC61499_FUNCTIONBLOCK_H

#include "huayan_iec61499_model_export.h"

#include "CompositeFBTypeDefinition.h"
#include "Connection.h"
#include "FBPort.h"
#include "FbTypes.h"

#include <QJsonArray>
#include <QJsonObject>
#include <QList>
#include <QObject>
#include <QString>
#include <QVariantMap>
#include <QVector>

/// @brief 功能块基类
///
/// 对应 IEC 61499 功能块模型的公共抽象。
/// 所有功能块子类共享端口定义、名称和序列化接口。
///
/// 子类：
/// - BasicFunctionBlock：基本功能块（含 ECC）
/// - CompositeFunctionBlock：复合功能块（含子功能块网络）
/// - ServiceInterfaceFunctionBlock：服务接口功能块（适配外部协议）
class HUAYAN_IEC61499_MODEL_EXPORT FunctionBlock : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QString name READ name WRITE setName NOTIFY nameChanged)
    Q_PROPERTY(int fbType READ fbTypeInt WRITE setFbTypeInt NOTIFY fbTypeChanged)
    Q_PROPERTY(QString typeVersion READ typeVersion WRITE setTypeVersion NOTIFY typeVersionChanged)

public:
    explicit FunctionBlock(QObject *parent = nullptr)
        : QObject(parent), m_name(QStringLiteral("FB")), m_fbType(FBType::BASIC) {}
    ~FunctionBlock() override = default;

    // ── 属性访问器 ──────────────────────────────────────────

    QString name() const { return m_name; }
    void setName(const QString &n) { m_name = n; emit nameChanged(); }

    FBType fbType() const { return m_fbType; }
    void setFbType(FBType t) { m_fbType = t; emit fbTypeChanged(); }

    /// @brief fbType 的 int 适配（Q_PROPERTY 需要）
    int fbTypeInt() const { return static_cast<int>(m_fbType); }
    void setFbTypeInt(int t) { m_fbType = static_cast<FBType>(t); emit fbTypeChanged(); }

    QString typeVersion() const { return m_version; }
    void setTypeVersion(const QString &v) { m_version = v; emit typeVersionChanged(); }

    // ── 端口定义 ────────────────────────────────────────────

    QList<EventPort> eventInputs;       ///< 事件输入端口列表
    QList<EventPort> eventOutputs;      ///< 事件输出端口列表
    QList<VariantDataPort> dataInputs;  ///< 数据输入端口列表（QVariant 承载）
    QList<VariantDataPort> dataOutputs; ///< 数据输出端口列表（QVariant 承载）

    // ── 元数据 ──────────────────────────────────────────────

    QString comment;                    ///< 功能块注释/描述
    QVariantMap customProperties;       ///< 扩展属性（key-value）

    // ── 序列化 ──────────────────────────────────────────────

    /// @brief 序列化为 JSON
    virtual QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = m_name;
        obj[QStringLiteral("fbType")] = fbTypeToString(m_fbType);
        obj[QStringLiteral("typeVersion")] = m_version;
        obj[QStringLiteral("comment")] = comment;

        QJsonArray eiArr, eoArr, diArr, doArr;
        for (const auto &p : eventInputs)   eiArr.append(p.toJson());
        for (const auto &p : eventOutputs)  eoArr.append(p.toJson());
        for (const auto &p : dataInputs)    diArr.append(p.toJson());
        for (const auto &p : dataOutputs)   doArr.append(p.toJson());
        obj[QStringLiteral("eventInputs")]   = eiArr;
        obj[QStringLiteral("eventOutputs")]  = eoArr;
        obj[QStringLiteral("dataInputs")]    = diArr;
        obj[QStringLiteral("dataOutputs")]   = doArr;
        return obj;
    }

    /// @brief 从 JSON 反序列化（工厂模式基类复用）
    virtual void fromJson(const QJsonObject &json)
    {
        m_name    = json.value(QStringLiteral("name")).toString(QStringLiteral("FB"));
        m_fbType  = fbTypeFromString(json.value(QStringLiteral("fbType")).toString());
        m_version = json.value(QStringLiteral("typeVersion")).toString(QStringLiteral("1.0.0"));
        comment  = json.value(QStringLiteral("comment")).toString();

        auto fromArray = [](const QJsonArray &arr, auto &list) {
            list.clear();
            for (const auto &v : arr)
                list.append(std::remove_reference_t<decltype(list)>::value_type::fromJson(v.toObject()));
        };

        fromArray(json.value(QStringLiteral("eventInputs")).toArray(),  eventInputs);
        fromArray(json.value(QStringLiteral("eventOutputs")).toArray(), eventOutputs);
        fromArray(json.value(QStringLiteral("dataInputs")).toArray(),   dataInputs);
        fromArray(json.value(QStringLiteral("dataOutputs")).toArray(),  dataOutputs);
    }

signals:
    void nameChanged();
    void fbTypeChanged();
    void typeVersionChanged();

protected:
    QString m_name;
    FBType m_fbType;
    QString m_version = QStringLiteral("1.0.0");
};

/// @brief ECC 状态
///
/// 基本功能块内部执行控制图（ECC）的一个状态节点。
/// 每个状态关联一组算法/动作。完整 ECC 执行逻辑由 Task 4 实现。
struct ECState
{
    QString name;                       ///< 状态名称（如 "START", "INIT", "RUN"）
    QStringList actions;                ///< 该状态下执行的算法标识列表

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = name;
        QJsonArray actArr;
        for (const auto &a : actions)
            actArr.append(a);
        obj[QStringLiteral("actions")] = actArr;
        return obj;
    }

    static ECState fromJson(const QJsonObject &json)
    {
        ECState s;
        s.name = json.value(QStringLiteral("name")).toString();
        const QJsonArray arr = json.value(QStringLiteral("actions")).toArray();
        for (const auto &v : arr)
            s.actions.append(v.toString());
        return s;
    }
};

/// @brief ECC 转移条件
///
/// 定义 ECC 中从一个状态到另一个状态的转移条件。
/// 由事件输入和可选守卫条件组成。
struct ECTransition
{
    QString sourceState;                ///< 源状态名称
    QString targetState;                ///< 目标状态名称
    QString eventInput;                 ///< 触发事件名称（与 eventInputs 中的端口对应）
    QString guardCondition;             ///< 守卫条件（空 = 无条件转换）

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("sourceState")]   = sourceState;
        obj[QStringLiteral("targetState")]   = targetState;
        obj[QStringLiteral("eventInput")]    = eventInput;
        obj[QStringLiteral("guardCondition")] = guardCondition;
        return obj;
    }

    static ECTransition fromJson(const QJsonObject &json)
    {
        ECTransition t;
        t.sourceState   = json.value(QStringLiteral("sourceState")).toString();
        t.targetState   = json.value(QStringLiteral("targetState")).toString();
        t.eventInput    = json.value(QStringLiteral("eventInput")).toString();
        t.guardCondition = json.value(QStringLiteral("guardCondition")).toString();
        return t;
    }
};

/// @brief ECC（执行控制图）资源
///
/// 基本功能块内部的状态机定义。
/// 包含状态列表和状态转移表。完整执行逻辑由 Task 4 实现。
struct ECCResource
{
    QList<ECState> states;              ///< 状态列表
    QList<ECTransition> transitions;    ///< 状态转移表
    QString initialState;               ///< 初始状态名称

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("initialState")] = initialState;
        QJsonArray sArr, tArr;
        for (const auto &s : states)       sArr.append(s.toJson());
        for (const auto &t : transitions)  tArr.append(t.toJson());
        obj[QStringLiteral("states")]      = sArr;
        obj[QStringLiteral("transitions")] = tArr;
        return obj;
    }

    static ECCResource fromJson(const QJsonObject &json)
    {
        ECCResource ecc;
        ecc.initialState = json.value(QStringLiteral("initialState")).toString();
        const QJsonArray sArr = json.value(QStringLiteral("states")).toArray();
        const QJsonArray tArr = json.value(QStringLiteral("transitions")).toArray();
        for (const auto &v : sArr) ecc.states.append(ECState::fromJson(v.toObject()));
        for (const auto &v : tArr) ecc.transitions.append(ECTransition::fromJson(v.toObject()));
        return ecc;
    }
};

/// @brief 基本功能块（Basic Function Block）
///
/// 含 ECC 执行控制图的基本功能块。
/// IEC 61499 Level 1 中，基本功能块是最小的可执行单元。
/// ECC 状态机执行逻辑由 Task 4 实现。
class HUAYAN_IEC61499_MODEL_EXPORT BasicFunctionBlock : public FunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(QString initialState READ initialState WRITE setInitialState NOTIFY initialStateChanged)

public:
    explicit BasicFunctionBlock(QObject *parent = nullptr)
        : FunctionBlock(parent) { m_fbType = FBType::BASIC; }

    ECCResource ecc; ///< 执行控制图资源

    /// @brief ECC 当前状态名称（由 ECCEngine 跟踪）
    QString m_currentState;

    /// @brief 最近触发的输出事件名称（由 ECCEngine 设置）
    QString m_lastOutputEvent;

    QString initialState() const { return ecc.initialState; }
    void setInitialState(const QString &s) { ecc.initialState = s; emit initialStateChanged(); }

    /// @brief 执行关联算法（由 ECCEngine 调用）
    ///
    /// 针对该功能块执行指定的算法。
    /// 具体功能块子类重载此方法以实现特定算法逻辑。
    /// 基类实现为空操作（无操作功能块）。
    virtual void executeAlgorithm(const QString &name)
    {
        Q_UNUSED(name);
    }

    /// @brief 触发输出事件（由 ECCEngine 调用）
    ///
    /// 设置 m_lastOutputEvent 并发射 outputEventTriggered 信号。
    void triggerOutputEvent(const QString &eventName)
    {
        m_lastOutputEvent = eventName;
        emit outputEventTriggered(eventName);
    }

    QJsonObject toJson() const override
    {
        QJsonObject obj = FunctionBlock::toJson();
        obj[QStringLiteral("ecc")] = ecc.toJson();
        return obj;
    }

    void fromJson(const QJsonObject &json) override
    {
        FunctionBlock::fromJson(json);
        if (json.contains(QStringLiteral("ecc")))
            ecc = ECCResource::fromJson(json.value(QStringLiteral("ecc")).toObject());
    }

    /// @brief 设置数据输出端口值并发射变更信号
        void setDataOutput(const QString &name, const QVariant &value)
        {
            for (auto &d : dataOutputs) {
                if (d.name == name) {
                    d.value = value;
                    emit dataOutputChanged(name, value);
                    return;
                }
            }
        }

        /// @brief 设置数据输入端口值（无信号，用于数据传播接收端）
        void setDataInput(const QString &name, const QVariant &value)
        {
            for (auto &d : dataInputs) {
                if (d.name == name) {
                    d.value = value;
                    return;
                }
            }
        }

    signals:
        void initialStateChanged();
        void outputEventTriggered(const QString &eventName);
        void dataOutputChanged(const QString &portName, const QVariant &value);
    };

/// @brief 复合功能块（Composite Function Block）
///
/// 由子功能块网络组成的功能块。
/// 内部包含子 FB 列表及子 FB 之间的事件/数据连接。
/// 当前仅提供子网络构建与拓扑存储；运行调度不属于当前产品能力（见 ADR-HY-010）。
class HUAYAN_IEC61499_MODEL_EXPORT CompositeFunctionBlock : public FunctionBlock
{
    Q_OBJECT

public:
    explicit CompositeFunctionBlock(QObject *parent = nullptr)
        : FunctionBlock(parent) { m_fbType = FBType::COMPOSITE; }

    explicit CompositeFunctionBlock(const CompositeFBTypeDefinition &def, QObject *parent = nullptr);

    bool initialize();

    QList<FunctionBlock *> children;            ///< 子功能块列表（由外部管理生命周期）
    QList<EventConnection> eventConnections;    ///< 内部事件连接
    QList<DataConnection> dataConnections;      ///< 内部数据连接

    QJsonObject toJson() const override
    {
        QJsonObject obj = FunctionBlock::toJson();
        QJsonArray chArr, ecArr, dcArr;
        for (const auto *child : children)
            if (child) chArr.append(child->toJson());
        for (const auto &c : eventConnections)  ecArr.append(c.toJson());
        for (const auto &c : dataConnections)   dcArr.append(c.toJson());
        obj[QStringLiteral("children")]         = chArr;
        obj[QStringLiteral("eventConnections")] = ecArr;
        obj[QStringLiteral("dataConnections")]  = dcArr;
        return obj;
    }

    void fromJson(const QJsonObject &json) override
    {
        FunctionBlock::fromJson(json);
        // children_ 需要外部工厂来创建，这里只反序列化连接
        const QJsonArray ecArr = json.value(QStringLiteral("eventConnections")).toArray();
        const QJsonArray dcArr = json.value(QStringLiteral("dataConnections")).toArray();
        eventConnections.clear();
        dataConnections.clear();
        for (const auto &v : ecArr) eventConnections.append(EventConnection::fromJson(v.toObject()));
        for (const auto &v : dcArr) dataConnections.append(DataConnection::fromJson(v.toObject()));
    }

private:
    CompositeFBTypeDefinition m_definition;
};

/// @brief 服务接口功能块（Service Interface Function Block）
///
/// 适配外部协议服务的功能块。
/// 通过 IProtocolAdapter 接口与外部设备或系统通信。
/// 适配器配置由外部注入，不在此类型中实例化具体协议驱动。
class HUAYAN_IEC61499_MODEL_EXPORT ServiceInterfaceFunctionBlock : public FunctionBlock
{
    Q_OBJECT
    Q_PROPERTY(QString adapterType READ adapterType WRITE setAdapterType NOTIFY adapterTypeChanged)

public:
    explicit ServiceInterfaceFunctionBlock(QObject *parent = nullptr)
        : FunctionBlock(parent) { m_fbType = FBType::SERVICE_INTERFACE; }

    QString m_adapterType;           ///< 适配器类型标识（"modbus", "mqtt", "opcua" 等）
    QVariantMap adapterConfig;      ///< 适配器配置参数（ModbusConfig / MqttConfig 等）

    QString adapterType() const { return m_adapterType; }
    void setAdapterType(const QString &t) { m_adapterType = t; emit adapterTypeChanged(); }

    QJsonObject toJson() const override
    {
        QJsonObject obj = FunctionBlock::toJson();
        obj[QStringLiteral("adapterType")] = m_adapterType;
        obj[QStringLiteral("adapterConfig")] = QJsonObject::fromVariantMap(adapterConfig);
        return obj;
    }

    void fromJson(const QJsonObject &json) override
    {
        FunctionBlock::fromJson(json);
        m_adapterType = json.value(QStringLiteral("adapterType")).toString();
        adapterConfig = json.value(QStringLiteral("adapterConfig")).toObject().toVariantMap();
    }

signals:
    void adapterTypeChanged();
};

/// @brief 子应用功能块（Subapplication）
///
/// 嵌套在资源内部的功能块网络，与复合功能块结构类似，
/// 但没有独立的类型定义 — 直接嵌套在资源中。
/// 内部包含子 FB 列表及子 FB 之间的事件/数据连接。
class HUAYAN_IEC61499_MODEL_EXPORT SubapplicationBlock : public FunctionBlock
{
    Q_OBJECT

public:
    explicit SubapplicationBlock(QObject *parent = nullptr)
        : FunctionBlock(parent) { m_fbType = FBType::SUBAPPLICATION; }

    QList<FunctionBlock *> children;            ///< 子功能块列表（由外部管理生命周期）
    QList<EventConnection> eventConnections;    ///< 内部事件连接
    QList<DataConnection> dataConnections;      ///< 内部数据连接

    QJsonObject toJson() const override
    {
        QJsonObject obj = FunctionBlock::toJson();
        QJsonArray chArr, ecArr, dcArr;
        for (const auto *child : children)
            if (child) chArr.append(child->toJson());
        for (const auto &c : eventConnections)  ecArr.append(c.toJson());
        for (const auto &c : dataConnections)   dcArr.append(c.toJson());
        obj[QStringLiteral("children")]         = chArr;
        obj[QStringLiteral("eventConnections")] = ecArr;
        obj[QStringLiteral("dataConnections")]  = dcArr;
        return obj;
    }

    void fromJson(const QJsonObject &json) override
    {
        FunctionBlock::fromJson(json);
        // children 需要外部工厂来创建，这里只反序列化连接
        const QJsonArray ecArr = json.value(QStringLiteral("eventConnections")).toArray();
        const QJsonArray dcArr = json.value(QStringLiteral("dataConnections")).toArray();
        eventConnections.clear();
        dataConnections.clear();
        for (const auto &v : ecArr) eventConnections.append(EventConnection::fromJson(v.toObject()));
        for (const auto &v : dcArr) dataConnections.append(DataConnection::fromJson(v.toObject()));
    }
};

#endif // HUAYAN_IEC61499_FUNCTIONBLOCK_H
