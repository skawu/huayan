#ifndef HUAYAN_IEC61499_FBTYPEREGISTRY_H
#define HUAYAN_IEC61499_FBTYPEREGISTRY_H

#include "CompositeFBTypeDefinition.h"
#include "FBTypeDefinition.h"
#include "FbTypes.h"
#include "FunctionBlock.h"

#include <QMap>
#include <QString>
#include <QStringList>
#include <QVector>
#include <functional>

/// @brief 功能块类型注册中心
///
/// 通用单例工厂模式，支持所有 FB 类型（BASIC、COMPOSITE、SERVICE_INTERFACE、SUBAPPLICATION），
/// 按类型名注册和查找 FB 类型定义。
///
/// 用法：
/// @code
/// FBTypeRegistry::instance().registerType("MyBFB", []() { return new MyBasicFB(); });
/// auto *fb = FBTypeRegistry::instance().create("MyBFB");
/// @endcode
///
/// FBTypeRegistry 与 SIFBRegistry 不同：
/// - 通用工厂函数类型为 std::function<FunctionBlock*()>（非 SIFB 专用）
/// - 支持任意 FunctionBlock 子类的注册和创建
/// - 提供 unregisterType 方法
class FBTypeRegistry
{
public:
    /// @brief 工厂函数类型：返回 FunctionBlock 子类的无参工厂
    using FactoryFunc = std::function<FunctionBlock *()>;

    /// @brief 单例访问
    static FBTypeRegistry &instance();

    /// @brief 注册一个 FB 类型
    /// @param typeName 类型唯一标识（如 "MyBasicFB", "MyCompositeFB"）
    /// @param factory  工厂函数，返回新创建的 FunctionBlock 子类实例
    void registerType(const QString &typeName, FactoryFunc factory);

    /// @brief 通过类型定义注册一个 FB 类型
    ///
    /// 存储定义用于导出，并注册一个工厂函数。
    /// 工厂函数创建 BasicFunctionBlock 并根据定义填充端口。
    /// @param def 功能块类型定义
    void registerType(const FBTypeDefinition &def);

    /// @brief 按类型名创建 FB 实例
    /// @param typeName 类型标识
    /// @param parent   QObject 父对象（可选）
    /// @return 新创建的 FB 实例，未注册返回 nullptr
    FunctionBlock *create(const QString &typeName, QObject *parent = nullptr);

    /// @brief 获取所有已注册的类型名列表
    QStringList availableTypes() const;

    /// @brief 检查某个类型是否已注册
    bool contains(const QString &typeName) const;

    /// @brief 注销一个 FB 类型
    /// @param typeName 要注销的类型标识
    /// @return true 注销成功，false 类型不存在
    bool unregisterType(const QString &typeName);

    /// @brief 获取所有已注册的类型定义
    /// @return 所有已通过 registerType(FBTypeDefinition) 注册的类型定义列表
    QVector<FBTypeDefinition> registeredTypes() const;

    /// @brief 注册一个复合 FB 类型
    ///
    /// 存储 CompositeFBTypeDefinition 用于导出，并注册工厂函数。
    /// 工厂函数创建 CompositeFunctionBlock 并根据定义填充子 FB 实例和连接。
    /// @param def 复合功能块类型定义
    void registerType(const CompositeFBTypeDefinition &def);

    /// @brief 获取所有已注册的复合类型定义
    /// @return 所有已通过 registerType(CompositeFBTypeDefinition) 注册的复合类型定义列表
    QVector<CompositeFBTypeDefinition> compositeDefinitions() const;

    /// @brief 批量加载类型定义
    ///
    /// 对每个定义调用 registerType(const FBTypeDefinition &)。
    /// @param types 要加载的类型定义列表
    void loadFromDefinitions(const QVector<FBTypeDefinition> &types);

private:
    FBTypeRegistry() = default;
    ~FBTypeRegistry() = default;
    FBTypeRegistry(const FBTypeRegistry &) = delete;
    FBTypeRegistry &operator=(const FBTypeRegistry &) = delete;

    QMap<QString, FactoryFunc> m_factories;           ///< 类型名 → 工厂函数映射
    QMap<QString, FBTypeDefinition> m_definitions;    ///< 类型名 → 类型定义映射（用于导出）
    QMap<QString, CompositeFBTypeDefinition> m_compositeDefs; ///< 类型名 → 复合类型定义映射
};

#endif // HUAYAN_IEC61499_FBTYPEREGISTRY_H
