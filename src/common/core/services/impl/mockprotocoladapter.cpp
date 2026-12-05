#include "mockprotocoladapter.h"

#include "../tagquality.h"

#include <QDateTime>
#include <QtMath>
#include <QTimer>

// ══════════════════════════════════════════════════════════════════
//  MockProtocolAdapter — 构造 / 析构
// ══════════════════════════════════════════════════════════════════

MockProtocolAdapter::MockProtocolAdapter(QObject *parent)
    : IProtocolAdapter(parent)
    , m_pollTimer(new QTimer(this))
{
    m_pollTimer->setTimerType(Qt::CoarseTimer);
    QObject::connect(m_pollTimer, &QTimer::timeout, this, &MockProtocolAdapter::pollCycle);
}

MockProtocolAdapter::~MockProtocolAdapter() = default;

// ══════════════════════════════════════════════════════════════════
//  IProtocolAdapter — 生命周期
// ══════════════════════════════════════════════════════════════════

bool MockProtocolAdapter::connect()
{
    if (m_connected)
        return true;

    m_connected = true;
    emit connected();
    startPolling();
    return true;
}

void MockProtocolAdapter::disconnect()
{
    if (!m_connected)
        return;

    m_connected = false;
    emit disconnected();
    stopPolling();
}

bool MockProtocolAdapter::isConnected() const
{
    return m_connected;
}

// ══════════════════════════════════════════════════════════════════
//  IProtocolAdapter — 数据操作
// ══════════════════════════════════════════════════════════════════

bool MockProtocolAdapter::readTag(const QString &tagName)
{
    if (!m_connected)
        return false;

    auto it = m_tags.find(tagName);
    if (it == m_tags.end())
        return false;

    MockTagConfig &cfg = it.value();
    QVariant value;

    switch (cfg.mode) {
    case SimulationMode::Fixed:
        value = cfg.value;
        break;

    case SimulationMode::Cyclic: {
        // 用启动以来的毫秒数作为时间基准
        qint64 now = QDateTime::currentMSecsSinceEpoch();
        value = generateCyclicValue(cfg, now);
        break;
    }

    case SimulationMode::QualityChange: {
        value = generateQualityChangeValue(tagName, cfg);
        break;
    }
    }

    m_lastValues[tagName] = value;
    emit tagValueReceived(tagName, value);
    return true;
}

bool MockProtocolAdapter::writeTag(const QString &tagName, const QVariant &value)
{
    if (!m_connected)
        return false;

    auto it = m_tags.find(tagName);
    if (it == m_tags.end())
        return false;

    // 更新缓存值和配置中的初始值
    it.value().value = value;
    m_lastValues[tagName] = value;
    emit tagValueWritten(tagName, true);
    return true;
}

// ══════════════════════════════════════════════════════════════════
//  IProtocolAdapter — 配置 / 类型
// ══════════════════════════════════════════════════════════════════

void MockProtocolAdapter::configure(const QVariantMap &config)
{
    // 轮询间隔
    if (config.contains(QStringLiteral("pollIntervalMs"))) {
        m_pollIntervalMs = config.value(QStringLiteral("pollIntervalMs")).toInt();
        if (m_pollTimer->isActive()) {
            m_pollTimer->setInterval(m_pollIntervalMs);
        }
    }

    // 解析 tags 列表
    const QVariantList tags = config.value(QStringLiteral("tags")).toList();
    for (const QVariant &tv : tags) {
        const QVariantMap tm = tv.toMap();
        MockTagConfig cfg;
        cfg.name = tm.value(QStringLiteral("name")).toString();
        cfg.value = tm.value(QStringLiteral("value"));
        cfg.dataType = tm.value(QStringLiteral("dataType")).toString();
        cfg.description = tm.value(QStringLiteral("description")).toString();

        const QString modeStr = tm.value(QStringLiteral("mode")).toString();
        if (modeStr == QStringLiteral("cyclic"))
            cfg.mode = SimulationMode::Cyclic;
        else if (modeStr == QStringLiteral("quality-change"))
            cfg.mode = SimulationMode::QualityChange;
        else
            cfg.mode = SimulationMode::Fixed;

        cfg.minValue = tm.value(QStringLiteral("minValue"), 0.0).toDouble();
        cfg.maxValue = tm.value(QStringLiteral("maxValue"), 100.0).toDouble();
        // Clamp at the configuration boundary: a zero/negative period is an
        // invalid cyclic mode setting and must not reach the modulo below.
        cfg.cyclePeriodMs = qMax(1, tm.value(QStringLiteral("cyclePeriodMs"), 1000).toInt());

        addTag(cfg);
    }
}

QString MockProtocolAdapter::adapterType() const
{
    return QStringLiteral("mock");
}

// ══════════════════════════════════════════════════════════════════
//  测试辅助方法
// ══════════════════════════════════════════════════════════════════

void MockProtocolAdapter::setTagConfig(const QString &name, const QVariant &fixedValue)
{
    auto it = m_tags.find(name);
    if (it != m_tags.end()) {
        it.value().value = fixedValue;
        it.value().mode = SimulationMode::Fixed;
    } else {
        MockTagConfig cfg;
        cfg.name = name;
        cfg.value = fixedValue;
        cfg.mode = SimulationMode::Fixed;
        addTag(cfg);
    }
}

void MockProtocolAdapter::setSimulationMode(const QString &name, SimulationMode mode)
{
    auto it = m_tags.find(name);
    if (it != m_tags.end())
        it.value().mode = mode;
}

void MockProtocolAdapter::addTag(const MockTagConfig &config)
{
    m_tags.insert(config.name, config);
    m_lastValues[config.name] = config.value;
}

void MockProtocolAdapter::stepSimulation()
{
    // 手动触发一轮模拟（等价于 QTimer 到期）
    pollCycle();
}

QVariant MockProtocolAdapter::lastValue(const QString &name) const
{
    return m_lastValues.value(name);
}

// ══════════════════════════════════════════════════════════════════
//  内部方法
// ══════════════════════════════════════════════════════════════════

void MockProtocolAdapter::startPolling()
{
    if (m_pollTimer)
        m_pollTimer->start(m_pollIntervalMs);
}

void MockProtocolAdapter::stopPolling()
{
    if (m_pollTimer)
        m_pollTimer->stop();
}

void MockProtocolAdapter::pollCycle()
{
    if (!m_connected)
        return;

    // 用迭代器遍历 m_tags 的一份拷贝，防止 readTag 内部修改 m_tags
    const QStringList names = m_tags.keys();
    for (const QString &name : names)
        readTag(name);
}

QVariant MockProtocolAdapter::generateCyclicValue(const MockTagConfig &cfg, qint64 elapsedMs)
{
    // Use the same guarded value for both the modulo and the divisor.
    // % 0 is undefined behaviour (SIGFPE); the guard must cover both operands.
    const int periodMs = qMax(1, cfg.cyclePeriodMs);
    const double period = static_cast<double>(periodMs);
    const double phase = (static_cast<double>(elapsedMs % periodMs)) / period;
    const double sine = qSin(2.0 * M_PI * phase);            // [-1, 1]
    const double range = cfg.maxValue - cfg.minValue;
    const double result = cfg.minValue + (sine + 1.0) * 0.5 * range;

    // 按 dataType 截取合适精度
    if (cfg.dataType == QStringLiteral("int") || cfg.dataType == QStringLiteral("int32"))
        return QVariant(static_cast<int>(qRound(result)));
    if (cfg.dataType == QStringLiteral("float"))
        return QVariant(static_cast<float>(result));

    return QVariant(result); // double / 默认
}

QVariant MockProtocolAdapter::generateQualityChangeValue(const QString &name, MockTagConfig &cfg)
{
    // 质量轮转索引
    int idx = m_qualityIndices.value(name, 0);

    // 定义质量轮转序列：Good → Stale → Bad → Disconnected
    static const struct {
        int quality;       // TagQuality 的 int 值
        const char *desc;
    } kQualityCycle[] = {
        { 0, "good" },         // TagQuality::Good
        { 1, "stale" },        // TagQuality::Stale
        { 2, "bad" },          // TagQuality::Bad
        { 4, "disconnected" }, // TagQuality::Disconnected
    };
    static constexpr int kCycleLen = 4;

    const auto &entry = kQualityCycle[idx % kCycleLen];
    emit tagQualityReceived(name, entry.quality, QString::fromLatin1(entry.desc));

    // 推进索引
    m_qualityIndices[name] = (idx + 1) % kCycleLen;

    return cfg.value; // value 不变，仅质量变化
}

int MockProtocolAdapter::currentQualityIndex(const QString &name) const
{
    return m_qualityIndices.value(name, 0);
}

// ══════════════════════════════════════════════════════════════════
//  ProtocolAdapterRegistry 自动注册
// ══════════════════════════════════════════════════════════════════

namespace {
bool registerMockAdapter()
{
    ProtocolAdapterRegistry::registerAdapter(QStringLiteral("mock"), []() -> IProtocolAdapter* {
        return new MockProtocolAdapter();
    });
    return true;
}
const bool s_mockRegistered = registerMockAdapter();
}
