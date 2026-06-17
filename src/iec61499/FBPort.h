#ifndef HUAYAN_IEC61499_FBPORT_H
#define HUAYAN_IEC61499_FBPORT_H

#include <QJsonArray>
#include <QJsonObject>
#include <QJsonValue>
#include <QString>
#include <QVariant>
#include <type_traits>

/// @brief 事件端口
///
/// 事件端口仅携带事件信号，不携带数据。
/// 事件端口之间的连接不传递数据值，只传递触发事件。
struct EventPort
{
    QString name;       ///< 端口名称
    bool isInput;       ///< true = 输入端口，false = 输出端口

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("isInput")] = isInput;
        return obj;
    }

    static EventPort fromJson(const QJsonObject &json)
    {
        EventPort p;
        p.name = json.value(QStringLiteral("name")).toString();
        p.isInput = json.value(QStringLiteral("isInput")).toBool();
        return p;
    }
};

/// @brief 数据端口模板类
///
/// 支持泛型数据类型（int, float, bool, QString 等）。
/// 每个数据端口携带一个类型化的当前值和默认值。
///
/// @tparam T 数据类型（int, float, bool, QString, QVariant 等）
template<typename T>
struct DataPort
{
    QString name;       ///< 端口名称
    T value{};          ///< 当前值
    T defaultValue{};   ///< 默认值（重置时使用）
    bool isInput;       ///< true = 输入端口，false = 输出端口

    /// @brief 序列化为 JSON
    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("isInput")] = isInput;
        if constexpr (std::is_same_v<T, int> || std::is_same_v<T, float> ||
                      std::is_same_v<T, double>)
        {
            obj[QStringLiteral("value")] = QJsonValue(static_cast<double>(value));
            obj[QStringLiteral("defaultValue")] = QJsonValue(static_cast<double>(defaultValue));
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            obj[QStringLiteral("value")] = QJsonValue(value);
            obj[QStringLiteral("defaultValue")] = QJsonValue(defaultValue);
        }
        else
        {
            // QString and others: store as string
            obj[QStringLiteral("value")] = QJsonValue(QString::fromStdString(std::string(value)));
            obj[QStringLiteral("defaultValue")] = QJsonValue(QString::fromStdString(std::string(defaultValue)));
        }
        return obj;
    }

    /// @brief 从 JSON 反序列化
    static DataPort<T> fromJson(const QJsonObject &json)
    {
        DataPort<T> p;
        p.name = json.value(QStringLiteral("name")).toString();
        p.isInput = json.value(QStringLiteral("isInput")).toBool();
        QJsonValue v = json.value(QStringLiteral("value"));
        QJsonValue dv = json.value(QStringLiteral("defaultValue"));
        if constexpr (std::is_same_v<T, int>)
        {
            p.value = static_cast<int>(v.toDouble());
            p.defaultValue = static_cast<int>(dv.toDouble());
        }
        else if constexpr (std::is_same_v<T, float>)
        {
            p.value = static_cast<float>(v.toDouble());
            p.defaultValue = static_cast<float>(dv.toDouble());
        }
        else if constexpr (std::is_same_v<T, double>)
        {
            p.value = v.toDouble();
            p.defaultValue = dv.toDouble();
        }
        else if constexpr (std::is_same_v<T, bool>)
        {
            p.value = v.toBool();
            p.defaultValue = dv.toBool();
        }
        else
        {
            p.value = T(v.toString().toStdString());
            p.defaultValue = T(dv.toString().toStdString());
        }
        return p;
    }
};

/// @brief QVariant 特化：DataPort<QVariant> 直接使用 QVariant 序列化
template<>
struct DataPort<QVariant>
{
    QString name;
    QVariant value;
    QVariant defaultValue;
    bool isInput;

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")] = name;
        obj[QStringLiteral("isInput")] = isInput;
        obj[QStringLiteral("value")] = QJsonValue::fromVariant(value);
        obj[QStringLiteral("defaultValue")] = QJsonValue::fromVariant(defaultValue);
        return obj;
    }

    static DataPort<QVariant> fromJson(const QJsonObject &json)
    {
        DataPort<QVariant> p;
        p.name = json.value(QStringLiteral("name")).toString();
        p.isInput = json.value(QStringLiteral("isInput")).toBool();
        p.value = json.value(QStringLiteral("value")).toVariant();
        p.defaultValue = json.value(QStringLiteral("defaultValue")).toVariant();
        return p;
    }
};

/// @brief 常用数据端口类型别名
using BoolDataPort   = DataPort<bool>;
using IntDataPort    = DataPort<int>;
using FloatDataPort  = DataPort<float>;
using StringDataPort = DataPort<QString>;
using VariantDataPort = DataPort<QVariant>;

/// @brief IEC 61499 WITH 约束
///
/// 在 IEC 61499 中，WITH 约束将事件端口与其关联的数据端口链接起来。
/// 当事件到达时，关联的数据端口同时有效。
struct With
{
    QStringList dataPortNames;  ///< 与此事件端口关联的数据端口名称列表

    QJsonObject toJson() const
    {
        QJsonObject obj;
        QJsonArray arr;
        for (const auto &name : dataPortNames)
            arr.append(name);
        obj[QStringLiteral("dataPortNames")] = arr;
        return obj;
    }

    static With fromJson(const QJsonObject &json)
    {
        With w;
        const QJsonArray arr = json.value(QStringLiteral("dataPortNames")).toArray();
        for (const auto &v : arr)
            w.dataPortNames.append(v.toString());
        return w;
    }
};

#endif // HUAYAN_IEC61499_FBPORT_H
