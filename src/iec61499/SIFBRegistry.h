#ifndef HUAYAN_IEC61499_SIFBREGISTRY_H
#define HUAYAN_IEC61499_SIFBREGISTRY_H

#include "huayan_iec61499_model_export.h"

#include "FBTypeDefinition.h"
#include "FunctionBlock.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

/// @brief 服务接口功能块（SIFB）注册表
///
/// 单例工厂模式，管理 SIFB 类型的注册与创建。
/// 预定义 3 种 SIFB 模板（MQTTInput / MQTTOutput / InternalAdapter），
/// 在 registerPredefinedTypes() 中一次性注册。
///
/// V0.4+ 会接入实际协议驱动，当前仅为骨架。
class SIFBRegistry
{
public:
    using FactoryFunc = std::function<ServiceInterfaceFunctionBlock *()>;

    /// @brief 单例访问
    static SIFBRegistry &instance();

    /// @brief 注册一个 SIFB 类型
    /// @param typeName  类型唯一标识（如 "MQTTInputSIFB"）
    /// @param factory   工厂函数，返回新创建的 SIFB 实例
    void registerType(const QString &typeName, FactoryFunc factory);

    /// @brief 按类型名创建 SIFB 实例
    /// @param typeName 类型标识
    /// @param parent   QObject 父对象
    /// @return 新创建的 SIFB 实例，未注册返回 nullptr
    ServiceInterfaceFunctionBlock *create(const QString &typeName, QObject *parent = nullptr);

    /// @brief 获取所有已注册的类型名列表
    QStringList availableTypes() const;

    /// @brief 检查某个类型是否已注册
    bool contains(const QString &typeName) const;

    /// @brief 注册 3 个预定义的 SIFB 模板
    ///
    /// 建议在应用启动初期调用一次。
    static void registerPredefinedTypes();

    /// @brief 获取内置 SIFB 的类型定义
    ///
    /// 返回所有硬编码内置 SIFB（AIBlock、AOBlock、DIBlock、DOBlock）的
    /// FBTypeDefinition 列表，用于 JSON 导出。
    /// @return 内置 SIFB 类型定义列表
    QVector<FBTypeDefinition> builtInTypes() const;

private:
    SIFBRegistry() = default;
    ~SIFBRegistry() = default;
    SIFBRegistry(const SIFBRegistry &) = delete;
    SIFBRegistry &operator=(const SIFBRegistry &) = delete;

    QMap<QString, FactoryFunc> m_factories; ///< 类型名 → 工厂函数映射
};

// ═══════════════════════════════════════════════════════════════
//  预定义 SIFB 类型
// ═══════════════════════════════════════════════════════════════

/// @brief MQTT 输入 SIFB
///
/// 接收来自 MQTT 通道的数据，触发 DATA_RECEIVED 输出事件。
/// 数据输入：topic（QString）、payload（QVariant）
/// 数据输出：receivedPayload（QVariant）、timestamp（qint64）
/// V0.4+ 才会接入实际 MQTT 客户端。
class HUAYAN_IEC61499_MODEL_EXPORT MQTTInputSIFB : public ServiceInterfaceFunctionBlock
{
    Q_OBJECT
public:
    explicit MQTTInputSIFB(QObject *parent = nullptr);
};

/// @brief MQTT 输出 SIFB
///
/// SEND 输入事件触发 → 向 MQTT 主题发布数据。
/// 数据输入：topic（QString）、payload（QVariant）
/// 数据输出：resultCode（int）、errorMessage（QString）
/// V0.4+ 才会接入实际 MQTT 客户端。
class HUAYAN_IEC61499_MODEL_EXPORT MQTTOutputSIFB : public ServiceInterfaceFunctionBlock
{
    Q_OBJECT
public:
    explicit MQTTOutputSIFB(QObject *parent = nullptr);
};

/// @brief 内部适配器 SIFB
///
/// 桥接到现存的 C++ ProtocolAdapter。
/// REQUEST 输入事件触发 → ProtocolAdapter 处理 → RESPONSE / ERROR 输出事件。
/// 数据输入：adapterType（QString）、requestData（QVariantMap）
/// 数据输出：responseData（QVariantMap）、statusCode（int）
/// V0.4+ 才会实现实际桥接逻辑。
class HUAYAN_IEC61499_MODEL_EXPORT InternalAdapterSIFB : public ServiceInterfaceFunctionBlock
{
    Q_OBJECT
public:
    explicit InternalAdapterSIFB(QObject *parent = nullptr);
};

#endif // HUAYAN_IEC61499_SIFBREGISTRY_H
