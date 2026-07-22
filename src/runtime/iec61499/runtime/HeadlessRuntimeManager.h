#ifndef HUAYAN_RUNTIME_HEADLESS_RUNTIMEMANAGER_H
#define HUAYAN_RUNTIME_HEADLESS_RUNTIMEMANAGER_H

#include "ECCEngine.h"

#include <QMap>
#include <QObject>
#include <QSet>
#include <QString>
#include <QVariant>

#include <memory>

class DeviceModel;
class BasicFunctionBlock;
class QTimer;

/// @brief 无界面 IEC 61499 Runtime 管理器（硬 seam）
///
/// 为 hy-runtime-service 等无界面进程提供 headless 运行时编排：
///   - 直接装入 DeviceModel（绕过 JSON / ProjectDocument，避免引入 Qt GUI）
///   - 初始化 ECCEngine，提供事件驱动的功能块执行、跨块事件路由与数据传播
///   - 周期事件源（QTimer，由 QCoreApplication 事件循环驱动）
///
/// 与 apps/runtime 的 IEC61499RuntimeManager 共用同一套引擎与模型，
/// 仅不依赖 ProjectDocument / HuayanShared，保持 HEADLESS。
class HeadlessRuntimeManager : public QObject
{
    Q_OBJECT

public:
    explicit HeadlessRuntimeManager(QObject *parent = nullptr);
    ~HeadlessRuntimeManager() override;

    /// @brief 从 DeviceModel 直接加载（调用者转移所有权）
    /// @return true 加载成功
    bool loadFromDeviceModel(DeviceModel *model);

    /// @brief 启动 ECCEngine 和周期事件定时器
    void start();

    /// @brief 停止 ECCEngine 和周期事件定时器
    void stop();

    /// @brief 获取已加载基础功能块数量
    int blockCount() const;

    /// @brief 设置周期事件间隔（毫秒），0 表示禁用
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

    std::unique_ptr<DeviceModel> deviceModel_;
    ECCEngine engine_;
    QMap<QString, BasicFunctionBlock *> blocks_;
    QTimer *m_cycleTimer = nullptr;

    QSet<QString> m_visitedBlocks;
    int m_currentRoutingDepth = 0;
};

#endif // HUAYAN_RUNTIME_HEADLESS_RUNTIMEMANAGER_H
