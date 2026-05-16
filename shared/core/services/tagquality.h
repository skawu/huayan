#ifndef HUAYAN_CORE_SERVICES_TAGQUALITY_H
#define HUAYAN_CORE_SERVICES_TAGQUALITY_H

#include <QString>

/// @brief Tag 数据质量状态枚举
///
/// 描述一个 tag 当前的数据质量状态，贯穿协议层 → 数据层 → 绑定层 → UI。
///
/// Good：        数据正常
/// Stale：       数据未更新超过预期时间
/// Bad：         数据源回报错或无效
/// Unknown：     初始状态，从未接收到数据
/// Disconnected：数据源连接断开
///
enum class TagQuality : quint8 {
    Good = 0,
    Stale = 1,
    Bad = 2,
    Unknown = 3,
    Disconnected = 4
};

/// @brief 将 TagQuality 转为可读字符串
inline QString tagQualityToString(TagQuality q) {
    switch (q) {
        case TagQuality::Good:         return QStringLiteral("good");
        case TagQuality::Stale:        return QStringLiteral("stale");
        case TagQuality::Bad:          return QStringLiteral("bad");
        case TagQuality::Unknown:      return QStringLiteral("unknown");
        case TagQuality::Disconnected: return QStringLiteral("disconnected");
    }
    return QStringLiteral("unknown");
}

/// @brief 从字符串解析 TagQuality
inline TagQuality tagQualityFromString(const QString &s) {
    if (s == QStringLiteral("good")) return TagQuality::Good;
    if (s == QStringLiteral("stale")) return TagQuality::Stale;
    if (s == QStringLiteral("bad")) return TagQuality::Bad;
    if (s == QStringLiteral("disconnected")) return TagQuality::Disconnected;
    return TagQuality::Unknown;
}

/// @brief Tag 数据质量变化事件
struct TagQualityEvent {
    QString tagName;          ///< 发生变化的 tag 名称
    TagQuality oldQuality;    ///< 变化前质量
    TagQuality newQuality;    ///< 变化后质量
    QString source;           ///< 触发源（协议类型或服务名称）
};

#endif // HUAYAN_CORE_SERVICES_TAGQUALITY_H
