/// Huayan 受控运行契约严格失败关闭测试（Issue #1188）。
///
/// 覆盖：
/// - Tag Sample / Source Status 必填字段缺失一律失败；
/// - 拒绝 NaN / Inf；
/// - double -> int64 前检查整数性与范围；
/// - 拒绝非法质量码、状态码、明显无效时间戳；
/// - 不得用默认值掩盖格式错误；
/// - 每个失败路径都有明确诊断。

#include <QObject>
#include <QTest>

#include "messaging/ports/HyRuntimeContracts.h"

#include <cmath>
#include <limits>
#include <string>

using namespace Huayan::Messaging;

namespace {

constexpr std::int64_t kGoodTimestamp = 1700000000000LL;

HyBusMessage validTagMessage()
{
    HyRuntimeTagSample sample;
    sample.tagPath = "Area/Device/Tag";
    sample.value = 12.5;
    sample.quality = HyRuntimeQuality::Good;
    sample.timestampMs = kGoodTimestamp;
    sample.source = "mqtt-broker";
    return makeTagSampleMessage(sample);
}

HyBusMessage validStatusMessage()
{
    HyRuntimeSourceStatus status;
    status.source = "mqtt-broker";
    status.kind = "mqtt";
    status.state = HyRuntimeSourceState::Connected;
    status.timestampMs = kGoodTimestamp;
    return makeSourceStatusMessage(status);
}

/// 移除指定字段后返回消息副本。
HyBusMessage without(const HyBusMessage& source, const std::string& key)
{
    HyBusMessage copy = source;
    copy.payload.erase(key);
    return copy;
}

/// 替换指定字段后返回消息副本。
HyBusMessage with(const HyBusMessage& source, const std::string& key, Huayan::Core::HyValue value)
{
    HyBusMessage copy = source;
    copy.payload[key] = std::move(value);
    return copy;
}

} // namespace

class TestHyRuntimeContracts : public QObject {
    Q_OBJECT

private slots:
    void roundTripKeepsAllFields();

    void tagSampleRejectsMissingRequiredFields();
    void tagSampleRejectsWrongSchema();
    void tagSampleRejectsNonFiniteValue();
    void tagSampleRejectsInvalidQualityCode();
    void tagSampleRejectsFractionalIntegerField();
    void tagSampleRejectsOutOfRangeIntegerField();
    void tagSampleRejectsInvalidTimestamp();
    void tagSampleRejectsEmptySource();
    void tagSampleRecoversTagPathFromTopicOnly();

    void sourceStatusRejectsMissingRequiredFields();
    void sourceStatusRejectsInvalidStateCode();
    void sourceStatusRejectsInvalidTimestamp();
    void sourceStatusAllowsMissingDetail();
    void sourceStatusRejectsNonStringDetail();

    void validatorsRejectMalformedStructs();
    void timestampBoundsAreEnforced();
};

void TestHyRuntimeContracts::roundTripKeepsAllFields()
{
    HyRuntimeTagSample sample;
    sample.tagPath = "Ventilation/Fans/F101";
    sample.value = 1450.5;
    sample.quality = HyRuntimeQuality::Uncertain;
    sample.timestampMs = kGoodTimestamp;
    sample.source = "mqtt-broker";

    HyRuntimeTagSample decoded;
    std::string error;
    QVERIFY2(tryReadTagSample(makeTagSampleMessage(sample), &decoded, &error),
             error.c_str());
    QCOMPARE(QString::fromStdString(decoded.tagPath), QStringLiteral("Ventilation/Fans/F101"));
    QCOMPARE(decoded.value, 1450.5);
    QCOMPARE(static_cast<int>(decoded.quality), static_cast<int>(HyRuntimeQuality::Uncertain));
    QCOMPARE(decoded.timestampMs, kGoodTimestamp);
    QCOMPARE(QString::fromStdString(decoded.source), QStringLiteral("mqtt-broker"));

    HyRuntimeSourceStatus status;
    status.source = "mqtt-broker";
    status.kind = "mqtt";
    status.state = HyRuntimeSourceState::Error;
    status.detail = "broker closed";
    status.timestampMs = kGoodTimestamp;

    HyRuntimeSourceStatus decodedStatus;
    QVERIFY2(tryReadSourceStatus(makeSourceStatusMessage(status), &decodedStatus, &error),
             error.c_str());
    QCOMPARE(QString::fromStdString(decodedStatus.detail), QStringLiteral("broker closed"));
    QCOMPARE(static_cast<int>(decodedStatus.state), static_cast<int>(HyRuntimeSourceState::Error));
}

void TestHyRuntimeContracts::tagSampleRejectsMissingRequiredFields()
{
    const HyBusMessage base = validTagMessage();

    for (const char* key : {"value", "quality", "timestampMs", "source"}) {
        HyRuntimeTagSample sample;
        std::string error;
        QVERIFY2(!tryReadTagSample(without(base, key), &sample, &error),
                 (std::string("缺少 ") + key + " 时必须失败").c_str());
        QVERIFY2(!error.empty(), "失败必须给出明确诊断");
    }
}

void TestHyRuntimeContracts::tagSampleRejectsWrongSchema()
{
    HyBusMessage message = validTagMessage();
    message.schema = "some.other.schema";

    HyRuntimeTagSample sample;
    std::string error;
    QVERIFY(!tryReadTagSample(message, &sample, &error));
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::tagSampleRejectsNonFiniteValue()
{
    const HyBusMessage base = validTagMessage();

    HyRuntimeTagSample sample;
    std::string error;

    QVERIFY(!tryReadTagSample(
        with(base, "value", std::numeric_limits<double>::quiet_NaN()), &sample, &error));
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY(!tryReadTagSample(
        with(base, "value", std::numeric_limits<double>::infinity()), &sample, &error));
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY(!tryReadTagSample(
        with(base, "value", -std::numeric_limits<double>::infinity()), &sample, &error));
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::tagSampleRejectsInvalidQualityCode()
{
    const HyBusMessage base = validTagMessage();

    for (std::int64_t code : {std::int64_t(-1), std::int64_t(3), std::int64_t(64),
                              std::int64_t(192), std::int64_t(255)}) {
        HyRuntimeTagSample sample;
        std::string error;
        QVERIFY2(!tryReadTagSample(with(base, "quality", code), &sample, &error),
                 "受控消息只接受 Huayan 归一化质量码 0/1/2");
        QVERIFY(!error.empty());
    }

    for (std::int64_t code : {std::int64_t(0), std::int64_t(1), std::int64_t(2)}) {
        HyRuntimeTagSample sample;
        std::string error;
        QVERIFY2(tryReadTagSample(with(base, "quality", code), &sample, &error), error.c_str());
        QCOMPARE(static_cast<std::int64_t>(sample.quality), code);
    }
}

void TestHyRuntimeContracts::tagSampleRejectsFractionalIntegerField()
{
    const HyBusMessage base = validTagMessage();

    HyRuntimeTagSample sample;
    std::string error;
    QVERIFY2(!tryReadTagSample(with(base, "timestampMs", 1700000000000.5), &sample, &error),
             "double 承载的整型字段含小数部分必须失败");
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY(!tryReadTagSample(with(base, "quality", 0.5), &sample, &error));
    QVERIFY(!error.empty());

    // 整数值的 double 表示是允许的。
    error.clear();
    QVERIFY2(tryReadTagSample(with(base, "timestampMs", 1700000000000.0), &sample, &error),
             error.c_str());
    QCOMPARE(sample.timestampMs, kGoodTimestamp);
}

void TestHyRuntimeContracts::tagSampleRejectsOutOfRangeIntegerField()
{
    const HyBusMessage base = validTagMessage();

    HyRuntimeTagSample sample;
    std::string error;
    QVERIFY2(!tryReadTagSample(with(base, "timestampMs", 1.0e300), &sample, &error),
             "超出 int64 范围的 double 必须失败");
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY(!tryReadTagSample(with(base, "timestampMs", -1.0e300), &sample, &error));
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::tagSampleRejectsInvalidTimestamp()
{
    const HyBusMessage base = validTagMessage();

    for (std::int64_t ts : {std::int64_t(0), std::int64_t(-1), std::int64_t(1234),
                            std::int64_t(9999999999999999LL)}) {
        HyRuntimeTagSample sample;
        std::string error;
        QVERIFY2(!tryReadTagSample(with(base, "timestampMs", ts), &sample, &error),
                 "明显无效的时间戳必须被拒绝");
        QVERIFY(!error.empty());
    }
}

void TestHyRuntimeContracts::tagSampleRejectsEmptySource()
{
    const HyBusMessage base = validTagMessage();

    HyRuntimeTagSample sample;
    std::string error;
    QVERIFY(!tryReadTagSample(with(base, "source", std::string()), &sample, &error));
    QVERIFY(!error.empty());

    error.clear();
    QVERIFY2(!tryReadTagSample(with(base, "source", std::int64_t(7)), &sample, &error),
             "类型不符必须失败，不得静默转换");
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::tagSampleRecoversTagPathFromTopicOnly()
{
    const HyBusMessage base = validTagMessage();

    HyRuntimeTagSample sample;
    std::string error;
    QVERIFY2(tryReadTagSample(without(base, "tagPath"), &sample, &error), error.c_str());
    QCOMPARE(QString::fromStdString(sample.tagPath), QStringLiteral("Area/Device/Tag"));

    // 主题也无法提供 tagPath 时必须失败。
    HyBusMessage broken = without(base, "tagPath");
    broken.topic = "unrelated/topic";
    error.clear();
    QVERIFY(!tryReadTagSample(broken, &sample, &error));
    QVERIFY(!error.empty());

    // tagPath 存在但为空同样失败。
    error.clear();
    QVERIFY(!tryReadTagSample(with(base, "tagPath", std::string()), &sample, &error));
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::sourceStatusRejectsMissingRequiredFields()
{
    const HyBusMessage base = validStatusMessage();

    for (const char* key : {"source", "kind", "state", "timestampMs"}) {
        HyRuntimeSourceStatus status;
        std::string error;
        QVERIFY2(!tryReadSourceStatus(without(base, key), &status, &error),
                 (std::string("缺少 ") + key + " 时必须失败").c_str());
        QVERIFY(!error.empty());
    }
}

void TestHyRuntimeContracts::sourceStatusRejectsInvalidStateCode()
{
    const HyBusMessage base = validStatusMessage();

    for (std::int64_t code : {std::int64_t(-1), std::int64_t(4), std::int64_t(99)}) {
        HyRuntimeSourceStatus status;
        std::string error;
        QVERIFY(!tryReadSourceStatus(with(base, "state", code), &status, &error));
        QVERIFY(!error.empty());
    }
}

void TestHyRuntimeContracts::sourceStatusRejectsInvalidTimestamp()
{
    const HyBusMessage base = validStatusMessage();

    HyRuntimeSourceStatus status;
    std::string error;
    QVERIFY(!tryReadSourceStatus(with(base, "timestampMs", std::int64_t(0)), &status, &error));
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::sourceStatusAllowsMissingDetail()
{
    const HyBusMessage base = validStatusMessage();

    HyRuntimeSourceStatus status;
    std::string error;
    QVERIFY2(tryReadSourceStatus(without(base, "detail"), &status, &error), error.c_str());
    QVERIFY(status.detail.empty());
}

void TestHyRuntimeContracts::sourceStatusRejectsNonStringDetail()
{
    const HyBusMessage base = validStatusMessage();

    HyRuntimeSourceStatus status;
    std::string error;
    QVERIFY(!tryReadSourceStatus(with(base, "detail", std::int64_t(3)), &status, &error));
    QVERIFY(!error.empty());
}

void TestHyRuntimeContracts::validatorsRejectMalformedStructs()
{
    std::string error;

    HyRuntimeTagSample sample;
    sample.tagPath = "Area/Device/Tag";
    sample.value = 1.0;
    sample.quality = HyRuntimeQuality::Good;
    sample.timestampMs = kGoodTimestamp;
    sample.source = "mqtt-broker";
    QVERIFY2(validateTagSample(sample, &error), error.c_str());

    HyRuntimeTagSample noPath = sample;
    noPath.tagPath.clear();
    QVERIFY(!validateTagSample(noPath, &error));

    HyRuntimeTagSample nan = sample;
    nan.value = std::numeric_limits<double>::quiet_NaN();
    QVERIFY(!validateTagSample(nan, &error));

    HyRuntimeTagSample badQuality = sample;
    badQuality.quality = static_cast<HyRuntimeQuality>(42);
    QVERIFY(!validateTagSample(badQuality, &error));

    HyRuntimeTagSample badTime = sample;
    badTime.timestampMs = 5;
    QVERIFY(!validateTagSample(badTime, &error));

    HyRuntimeTagSample noSource = sample;
    noSource.source.clear();
    QVERIFY(!validateTagSample(noSource, &error));

    HyRuntimeSourceStatus status;
    status.source = "mqtt-broker";
    status.kind = "mqtt";
    status.state = HyRuntimeSourceState::Connected;
    status.timestampMs = kGoodTimestamp;
    QVERIFY2(validateSourceStatus(status, &error), error.c_str());

    HyRuntimeSourceStatus noKind = status;
    noKind.kind.clear();
    QVERIFY(!validateSourceStatus(noKind, &error));

    HyRuntimeSourceStatus badState = status;
    badState.state = static_cast<HyRuntimeSourceState>(9);
    QVERIFY(!validateSourceStatus(badState, &error));
}

void TestHyRuntimeContracts::timestampBoundsAreEnforced()
{
    QVERIFY(!isValidTimestampMs(HyRuntimeSchema::kMinValidTimestampMs - 1));
    QVERIFY(isValidTimestampMs(HyRuntimeSchema::kMinValidTimestampMs));
    QVERIFY(isValidTimestampMs(HyRuntimeSchema::kMaxValidTimestampMs));
    QVERIFY(!isValidTimestampMs(HyRuntimeSchema::kMaxValidTimestampMs + 1));
    QVERIFY(isValidTimestampMs(nowMillisSinceEpoch()));

    QVERIFY(isValidQualityCode(0));
    QVERIFY(isValidQualityCode(2));
    QVERIFY(!isValidQualityCode(3));
    QVERIFY(!isValidQualityCode(-1));

    QVERIFY(isValidSourceStateCode(0));
    QVERIFY(isValidSourceStateCode(3));
    QVERIFY(!isValidSourceStateCode(4));
}

QTEST_GUILESS_MAIN(TestHyRuntimeContracts)
#include "test_hy_runtime_contracts.moc"
