#ifndef HUAYAN_CORE_SERVICES_DATASOURCEMANAGER_H
#define HUAYAN_CORE_SERVICES_DATASOURCEMANAGER_H

#include "huayanshared_export.h"

#include <QObject>
#include <QHash>
#include <QList>
#include <QString>
#include <QVariant>
#include <QVariantMap>
#include <vector>

#include "iprotocoladapter.h"
#include "huayan/infrastructure/engineering/CanonicalProjectReader.h"

// CanonicalDataSourceNode（定义于 huayan::infrastructure::engineering）作为本管理器
// 的公共入参类型，在此引入到当前翻译单元作用域，供 .h/.cpp 共同引用（#973 S1）。
using huayan::infrastructure::engineering::CanonicalDataSourceNode;

class RuntimeDataBridge;
class QTimer;

/// @brief 数据源管理器
///
/// 管理多个协议适配器的生命周期和轮询调度。
/// 从 CanonicalDataSourceNode 列表创建适配器，管理 connect/polling/disconnect。
///
/// 架构位置：
///   RuntimeDataBridge ← DataSourceManager → IProtocolAdapter (×N)
class HUAYANSHARED_EXPORT DataSourceManager : public QObject
{
    Q_OBJECT

public:
    explicit DataSourceManager(RuntimeDataBridge *bridge, QObject *parent = nullptr);
    ~DataSourceManager() override;

    /// @brief 从数据源节点列表加载适配器
    /// @param nodes 数据源节点列表（来自 ProjectModel::dataSources）
    /// @return 至少成功加载一个适配器
    bool loadFromNodes(const std::vector<CanonicalDataSourceNode> &nodes);

    /// @brief 启动所有适配器（连接 + 轮询）
    bool startAll();

    /// @brief 停止所有适配器
    void stopAll();

    /// @brief 启动单个适配器
    bool startAdapter(const QString &dsId);

    /// @brief 停止单个适配器
    void stopAdapter(const QString &dsId);

    /// @brief 获取所有适配器指针列表
    QList<IProtocolAdapter *> adapters() const;

    /// @brief 按数据源 ID 查找适配器
    IProtocolAdapter *adapterById(const QString &dsId) const;

    /// @brief 获取当前所有 tag 值快照（用于 --datasource CLI）
    QVariantMap currentValues() const;

signals:
    /// @brief 所有适配器已启动
    void allStarted();

    /// @brief 所有适配器已停止
    void allStopped();

    /// @brief 适配器错误
    void adapterError(const QString &dsId, const QString &error);

private:
    struct AdapterEntry {
        CanonicalDataSourceNode node;
        IProtocolAdapter *adapter = nullptr;
        QTimer *pollTimer = nullptr;
    };

    void setupAdapterSignals(AdapterEntry &entry);

    QList<AdapterEntry> m_entries;
    RuntimeDataBridge *m_bridge = nullptr;
    QHash<QString, QVariant> m_currentValues;  ///< tagName → 最新值
};

#endif // HUAYAN_CORE_SERVICES_DATASOURCEMANAGER_H
