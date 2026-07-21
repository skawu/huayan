#ifndef HUAYAN_IEC61499_FBTYPES_H
#define HUAYAN_IEC61499_FBTYPES_H

#include <QJsonObject>
#include <QString>
#include <QVariant>

/// @brief IEC 61499 功能块类型枚举
///
/// 对应 IEC 61499 标准中定义的功能块类型：
/// - BASIC：基本功能块，内含 ECC（执行控制图）
/// - COMPOSITE：复合功能块，由子功能块网络组成
/// - SERVICE_INTERFACE：服务接口功能块，适配外部服务接口
/// - SUBAPPLICATION：子应用功能块，嵌套在资源内部的功能块网络
enum class FBType {
    BASIC,
    COMPOSITE,
    SERVICE_INTERFACE,
    SUBAPPLICATION
};

/// @brief FBType 序列化/反序列化
inline QString fbTypeToString(FBType type)
{
    switch (type) {
    case FBType::BASIC:             return QStringLiteral("BASIC");
    case FBType::COMPOSITE:         return QStringLiteral("COMPOSITE");
    case FBType::SERVICE_INTERFACE: return QStringLiteral("SERVICE_INTERFACE");
    case FBType::SUBAPPLICATION:    return QStringLiteral("SUBAPPLICATION");
    }
    return QStringLiteral("BASIC");
}

inline FBType fbTypeFromString(const QString &s)
{
    if (s == QStringLiteral("COMPOSITE"))         return FBType::COMPOSITE;
    if (s == QStringLiteral("SERVICE_INTERFACE")) return FBType::SERVICE_INTERFACE;
    if (s == QStringLiteral("SUBAPPLICATION"))    return FBType::SUBAPPLICATION;
    return FBType::BASIC;
}

/// @brief 事件标识符
///
/// 描述一个功能块事件端口的元数据。
/// 事件端口携带方向（输入/输出）和逻辑名称，不携带数据类型。
struct EventIdentifier
{
    QString name;       ///< 事件名称（如 "INIT", "REQ", "CNF"）
    bool isInput;       ///< true = 输入事件，false = 输出事件

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("isInput")] = isInput;
        return obj;
    }

    static EventIdentifier fromJson(const QJsonObject &json)
    {
        EventIdentifier e;
        e.name = json.value(QStringLiteral("name")).toString();
        e.isInput = json.value(QStringLiteral("isInput")).toBool();
        return e;
    }
};

/// @brief 数据标识符
///
/// 描述一个功能块数据端口的元数据。
/// 数据端口携带数据类型信息（如 "INT", "REAL", "BOOL", "STRING"）。
struct DataIdentifier
{
    QString name;       ///< 数据端口名称（如 "QI", "QO", "IN", "OUT"）
    QString dataType;   ///< 数据类型标识（"INT", "REAL", "BOOL", "STRING" 等）
    bool isInput;       ///< true = 输入数据，false = 输出数据

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("dataType")] = dataType;
        obj[QStringLiteral("isInput")] = isInput;
        return obj;
    }

    static DataIdentifier fromJson(const QJsonObject &json)
    {
        DataIdentifier d;
        d.name = json.value(QStringLiteral("name")).toString();
        d.dataType = json.value(QStringLiteral("dataType")).toString(QStringLiteral("ANY"));
        d.isInput = json.value(QStringLiteral("isInput")).toBool();
        return d;
    }
};

/// @brief 端口方向枚举
enum class PortDirection {
    INPUT,
    OUTPUT
};

#endif // HUAYAN_IEC61499_FBTYPES_H
