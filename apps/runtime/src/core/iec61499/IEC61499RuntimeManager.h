#ifndef HUAYAN_RUNTIME_IEC61499_RUNTIMEMANAGER_H
#define HUAYAN_RUNTIME_IEC61499_RUNTIMEMANAGER_H

#include "ECCEngine.h"

#include <QMap>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVariant>

#include <memory>

class DeviceModel;
class BasicFunctionBlock;
class ProjectDocument;
class QTimer;

/// @brief IEC 61499 Runtime 管理器
///
/// 负责从 ProjectDocument 中加载 DeviceModel，初始化 ECCEngine，
/// 提供事件驱动的功能块执行接口，包括跨块事件路由、数据传播和周期事件源。
///
/// 生命周期由 QObject 父子关系管理，适合 QML 注入。
class IEC61499RuntimeManager : public QObject
{
    Q_OBJECT

public:
    explicit IEC61499RuntimeManager(QObject *parent = nullptr);
    ~IEC61499RuntimeManager() override;

    /// @brief 从 ProjectDocument 加载 DeviceModel + 初始化 ECCEngine
    /// @param document 已加载的 ProjectDocument
    /// @return true 加载成功，false 加载失败
    bool loadFromProject(const ProjectDocument &document);

    /// @brief 从 DeviceModel 直接加载（绕过 JSON 序列化，用于测试）
    /// @param model 已构建的 DeviceModel（调用者转移所有权）
    /// @return true 加载成功
    bool loadFromDeviceModel(DeviceModel *model);

    /// @brief 启动 ECCEngine 和周期事件定时器
    void start();

    /// @brief 停止 ECCEngine 和周期事件定时器
    void stop();

    /// @brief 获取加载的 DeviceModel（只读）
    DeviceModel *deviceModel() const;

    /// @brief 向指定块发送事件（顶层入口，初始化路由链）
    /// @param blockName  FB 实例名
    /// @param eventName  事件名（如 "EI1"）
    void sendEvent(const QString &blockName, const QString &eventName);

    /// @brief 设置块的周期事件间隔（毫秒）
    /// @param ms 间隔，0 表示禁用周期事件
    void setCycleInterval(int ms);

signals:
    void deviceLoaded(bool success);
    void blockEvent(const QString &blockName, const QString &eventName);

private slots:
    void onCycleTick();

private:
    void sendEventInternal(const QString &blockName, const QString &eventName);
    void setBlockDataInput(const QString &blockName, const QString &portName,
                           const QVariant &value);
    void routeEventToTargets(const QString &sourceBlock, const QString &sourcePort);
    void propagateDataToTargets(const QString &sourceBlock, const QString &sourcePort,
                                const QVariant &value);
    void connectBlockSignals(BasicFunctionBlock *block);
    void disconnectBlockSignals(BasicFunctionBlock *block);

    static constexpr int kMaxRoutingDepth = 1000;

    std::unique_ptr<DeviceModel> m_deviceModel;
    ECCEngine m_engine;
    QMap<QString, BasicFunctionBlock *> m_blocks;
    QTimer *m_cycleTimer = nullptr;

    QSet<QString> m_visitedBlocks;
    int m_currentRoutingDepth = 0;
};

#endif // HUAYAN_RUNTIME_IEC61499_RUNTIMEMANAGER_H
