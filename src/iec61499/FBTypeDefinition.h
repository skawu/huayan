#ifndef HUAYAN_IEC61499_FBTYPEDEFINITION_H
#define HUAYAN_IEC61499_FBTYPEDEFINITION_H

#include <QJsonArray>
#include <QJsonObject>
#include <QString>
#include <QVector>

/// @brief 功能块端口定义
///
/// 描述功能块类型定义中的端口元数据，
/// 包含端口名称、端口类别（event/data）及数据类型（数据端口专用）。
struct FBPortDefinition
{
    QString name;       ///< 端口名称（如 "INIT", "REQ", "QI", "QO"）
    QString type;       ///< 端口类别："event" 或 "data"
    QString dataType;   ///< 数据类型标识（如 "INT", "REAL", "BOOL"；事件端口为空）

    bool operator==(const FBPortDefinition &other) const
    {
        return name == other.name
            && type == other.type
            && dataType == other.dataType;
    }

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("name")]     = name;
        obj[QStringLiteral("type")]     = type;
        obj[QStringLiteral("dataType")] = dataType;
        return obj;
    }

    static FBPortDefinition fromJson(const QJsonObject &json)
    {
        FBPortDefinition p;
        p.name     = json.value(QStringLiteral("name")).toString();
        p.type     = json.value(QStringLiteral("type")).toString();
        p.dataType = json.value(QStringLiteral("dataType")).toString();
        return p;
    }
};

/// @brief 功能块类型定义
///
/// 功能块类型的可序列化表示。
/// 包含类型名称、类别（basic/service/composite/subapp）及端口定义。
/// 不包含 ECC（执行控制图）或 Composite 子模板等深层模型——这些由运行时模型承载。
struct FBTypeDefinition
{
    QString typeName;                           ///< 类型名称（如 "R_TRIG", "CTUD", "PID"）
    QString category;                           ///< 类型类别："basic", "service", "composite", "subapp"
    QVector<FBPortDefinition> eventInputs;      ///< 事件输入端口定义
    QVector<FBPortDefinition> eventOutputs;     ///< 事件输出端口定义
    QVector<FBPortDefinition> dataInputs;       ///< 数据输入端口定义
    QVector<FBPortDefinition> dataOutputs;      ///< 数据输出端口定义

    // ── 有效性验证 ──────────────────────────────────────────

    /// @brief 判断类型定义是否有效
    ///
    /// 有效条件：类型名称非空。
    bool isValid() const;

    // ── 比较运算符 ──────────────────────────────────────────

    bool operator==(const FBTypeDefinition &other) const;

    // ── 序列化 ──────────────────────────────────────────────

    QJsonObject toJson() const
    {
        QJsonObject obj;
        obj[QStringLiteral("typeName")] = typeName;
        obj[QStringLiteral("category")] = category;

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

    static FBTypeDefinition fromJson(const QJsonObject &json)
    {
        FBTypeDefinition def;
        def.typeName = json.value(QStringLiteral("typeName")).toString();
        def.category = json.value(QStringLiteral("category")).toString();

        auto fromArray = [](const QJsonArray &arr, QVector<FBPortDefinition> &list) {
            list.clear();
            list.reserve(arr.size());
            for (const auto &v : arr)
                list.append(FBPortDefinition::fromJson(v.toObject()));
        };

        fromArray(json.value(QStringLiteral("eventInputs")).toArray(),  def.eventInputs);
        fromArray(json.value(QStringLiteral("eventOutputs")).toArray(), def.eventOutputs);
        fromArray(json.value(QStringLiteral("dataInputs")).toArray(),   def.dataInputs);
        fromArray(json.value(QStringLiteral("dataOutputs")).toArray(),  def.dataOutputs);
        return def;
    }
};

Q_DECLARE_METATYPE(FBPortDefinition)
Q_DECLARE_METATYPE(FBTypeDefinition)

#endif // HUAYAN_IEC61499_FBTYPEDEFINITION_H
