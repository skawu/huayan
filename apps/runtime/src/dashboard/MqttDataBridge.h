#pragma once
/// Huayan Runtime — 运行投影桥（Issue #1187）。
///
/// 本类是 Runtime 的 **Qt 投影层**，不是 MQTT 客户端封装。
///
/// 边界约束（架构裁决 D）：
/// - 只订阅受控消息端口（Huayan::Messaging::HyEmbeddedBus）与命令端口
///   （Huayan::Messaging::IHyRuntimeCommandPort）；
/// - 不得包含 paho 头文件、不得创建 Broker Client、不得拥有连接重试、
///   不得直接 publish/subscribe MQTT Topic；
/// - 只负责 Tag 值/质量/诊断/命令结果投影到 QML，以及 Qt 线程切换与信号通知。
///
/// TODO(#1187 后续): 类名保留为 MqttDataBridge 以避免一次性大规模 QML/上下文
/// 变更，后续独立 Atomic Task 更名为 RuntimeDataProjection。名称中的 "Mqtt"
/// 已不再代表协议归属。

#include <QObject>
#include <QString>
#include <QTimer>
#include <QHash>
#include <QMutex>
#include <QVector>
#include <QVariantList>
#include <QVariantMap>

#include <memory>

namespace Huayan::Messaging {
class HyEmbeddedBus;
class IHyRuntimeCommandPort;
} // namespace Huayan::Messaging

namespace huayan {
namespace dashboard {

/// Huayan 归一化质量码（Issue #1188）。
///
/// 注意：这是 **Huayan 平台内部归一化** 的三态质量，**不等同于** OPC UA
/// StatusCode，也 **不等同于** Sparkplug B 的质量语义。外部协议数值到本枚举
/// 的映射由 Adapter 层显式完成（见 HyMqttPayloadCodec::mapExternalQualityCode）。
enum class TagQuality : int {
    Good       = 0,
    Bad        = 1,
    Uncertain  = 2
};

/// Device source health status
enum class SourceStatus : int {
    Disconnected = 0,
    Connecting   = 1,
    Connected    = 2,
    Error        = 3
};

/// Single tag data point
struct TagDataPoint {
    double value = 0.0;
    TagQuality quality = TagQuality::Bad;
    qint64 timestamp = 0;
};

/// Device source diagnostic info
struct SourceDiagnostic {
    QString name;
    QString type;          // "mqtt", "modbus", "opcua", "mock"
    SourceStatus status = SourceStatus::Disconnected;
    QString lastHeartbeat;
    QString detail;
    int messageCount = 0;
};

class MqttDataBridge : public QObject {
    Q_OBJECT
    Q_PROPERTY(bool mockMode READ mockMode NOTIFY mockModeChanged)
    Q_PROPERTY(bool connected READ isConnected NOTIFY connectionChanged)
    Q_PROPERTY(QString brokerUrl READ brokerUrl NOTIFY brokerUrlChanged)
    Q_PROPERTY(QVariantList diagnostics READ diagnostics NOTIFY diagnosticsChanged)

public:
    explicit MqttDataBridge(QObject *parent = nullptr);
    ~MqttDataBridge() override;

    MqttDataBridge(const MqttDataBridge&) = delete;
    MqttDataBridge& operator=(const MqttDataBridge&) = delete;

    // ── 组合根装配接口（非 QML 可见）────────────────────────────

    /// 订阅受控运行投影总线。只允许由组合根调用。
    void attachRuntimeBus(Huayan::Messaging::HyEmbeddedBus *bus);

    /// 取消订阅并断开与总线的关联。
    void detachRuntimeBus();

    /// 绑定写侧端口（由 Adapter 实现）。为空表示当前无可用写通道。
    void setCommandPort(Huayan::Messaging::IHyRuntimeCommandPort *port);

    /// 显式声明 **主 MQTT 会话** 的来源标识（Issue #1188）。
    ///
    /// `connected` 属性只能由该来源（且 kind 为 "mqtt"）的状态驱动。
    /// 未配置主会话来源时，`connected` 恒为 false —— 失败关闭，绝不猜测。
    /// Modbus / OPC UA / mock / `<source>/protocol` 诊断一律不得改变连接状态。
    void setPrimarySourceName(const QString &sourceName);

    /// 当前主会话来源标识。
    QString primarySourceName() const { return primarySource_; }

    /// 展示用的数据源地址；仅用于诊断显示，不触发任何连接动作。
    void setBrokerUrl(const QString &url);

    /// 显式启用/停用模拟数据源。生产默认关闭；只能由启动参数、构建选项
    /// 或测试 fixture 打开，绝不因为“连不上 Broker”而自动开启。
    void setMockEnabled(bool enabled);

    // ── QML-accessible methods ──────────────────────────────────

    /// Get current value for a tag path "area/device/tag"
    Q_INVOKABLE double tagValue(const QString &tagPath) const;

    /// Get quality for a tag path: 0=Good, 1=Bad, 2=Uncertain
    Q_INVOKABLE int tagQuality(const QString &tagPath) const;

    /// Get display string for tag quality
    Q_INVOKABLE QString tagQualityLabel(const QString &tagPath) const;

    /// 下发写命令。经命令端口执行；端口不可用时返回 false 并给出诊断，
    /// 不得静默成功。
    Q_INVOKABLE bool publishTag(const QString &area, const QString &device,
                                const QString &tag, double value);

    /// 请求观测某个 Tag。经命令端口执行。
    Q_INVOKABLE bool subscribeTag(const QString &area, const QString &device,
                                  const QString &tag);

    /// 生成一轮模拟数据（仅在显式启用模拟数据源时有效）。
    Q_INVOKABLE void generateMockData();

    /// Source health by index
    Q_INVOKABLE QVariantMap diagnosticAt(int index) const;

    // ── Properties ──────────────────────────────────────────────

    bool mockMode() const { return mockMode_; }

    bool isConnected() const { return connected_; }

    QString brokerUrl() const { return brokerUrl_; }

    QVariantList diagnostics() const;

signals:
    /// Emitted when any tag value or quality changes
    void tagUpdated(const QString &tagPath, double value, int quality, qint64 timestamp);

    /// Connection status changed
    void connectionChanged();

    /// Mock mode toggled
    void mockModeChanged();

    /// Broker URL changed
    void brokerUrlChanged();

    /// Diagnostics info updated (for diagnostic panel refresh)
    void diagnosticsChanged();

    /// Individual tag signal for QML binding
    void tagValueChanged(const QString &tagPath);

    /// 命令下发失败（写/订阅），供 QML 提示与诊断面板使用。
    void commandFailed(const QString &tagPath, const QString &reason);

private slots:
    void onMockTimerTick();

    /// 受控采样投影入口。总线可能在协议线程回调，统一以队列连接切回 Qt 线程。
    void applyTagSample(const QString &tagPath, double value, int quality, qint64 timestampMs);

    /// 受控数据源状态投影入口。
    void applySourceStatus(const QString &source, const QString &kind,
                           int state, const QString &detail,
                           int authority);

private:
    class BusListener;
    friend class BusListener;

    void updateSourceDiagnostic(const QString &sourceName, const QString &type,
                                SourceStatus status, const QString &detail);

    // ── Mock data helpers ───────────────────────────────────────
    void initMockTags();
    void updateMockTag(const QString &tagPath);

    // ── State ───────────────────────────────────────────────────
    QString brokerUrl_;
    /// 主 MQTT 会话来源标识；空表示未装配主会话，connected 恒为 false。
    QString primarySource_;
    bool mockMode_ = false;     // 生产默认不进入 mock
    bool connected_ = false;

    Huayan::Messaging::HyEmbeddedBus *bus_ = nullptr;
    Huayan::Messaging::IHyRuntimeCommandPort *commandPort_ = nullptr;
    std::unique_ptr<BusListener> listener_;

    // Tag data store: tagPath -> TagDataPoint
    mutable QMutex dataMutex_;
    QHash<QString, TagDataPoint> tagData_;

    // Device diagnostics
    mutable QMutex diagMutex_;
    QVector<SourceDiagnostic> diagnostics_;

    // Mock data timer
    QTimer *mockTimer_ = nullptr;

    // Mock tag state (area/device/tag -> current value)
    struct MockTagState {
        double value;
        double trend;   // per-tick delta
        double min;
        double max;
        int tick;
    };
    QHash<QString, MockTagState> mockTags_;
};

} // namespace dashboard
} // namespace huayan
