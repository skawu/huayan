#include <QObject>
#include <QTest>

#include "sparkplug/codec/SparkplugCodec.h"

using namespace Huayan::Messaging;

class TestSparkplugCodec : public QObject
{
    Q_OBJECT

private slots:
    // ── Round-trip: NBIRTH payload ─────────────────────────

    void encodeDecodeBirthRoundTrip()
    {
        SparkplugPayload original;
        original.timestamp = 1000;
        original.seq = 1;
        original.bdSeq = 0;

        SparkplugMetric metric;
        metric.name = "bdSeq";
        metric.timestamp = 1000;
        metric.datatype = SparkplugDataType::Int64;
        metric.value.int64_value.push_back(0);
        original.metrics.push_back(metric);

        const auto encoded = SparkplugCodec::encodeBirth(original);
        QVERIFY(!encoded.empty());

        const auto decoded = SparkplugCodec::decodeBirth(encoded);
        QCOMPARE(decoded.timestamp, original.timestamp);
        QCOMPARE(decoded.seq, original.seq);
        QCOMPARE(decoded.bdSeq, original.bdSeq);
        QCOMPARE(decoded.metrics.size(), size_t{1});
        QCOMPARE(decoded.metrics[0].name, "bdSeq");
    }

    // ── Round-trip: DDATA metric payload ───────────────────

    void encodeDecodeDataRoundTrip()
    {
        SparkplugPayload original;
        original.timestamp = 1234567890;
        original.seq = 42;

        SparkplugMetric metric;
        metric.name = "Temperature";
        metric.timestamp = 1234567890;
        metric.datatype = SparkplugDataType::Double;
        metric.value.double_value.push_back(25.5);
        original.metrics.push_back(metric);

        const auto encoded = SparkplugCodec::encodeData(original);
        QVERIFY(!encoded.empty());

        const auto decoded = SparkplugCodec::decodeData(encoded);
        QCOMPARE(decoded.timestamp, original.timestamp);
        QCOMPARE(decoded.seq, original.seq);
        QCOMPARE(decoded.metrics.size(), size_t{1});
        QCOMPARE(decoded.metrics[0].name, "Temperature");
        QCOMPARE(decoded.metrics[0].value.asDouble(), 25.5);
        QCOMPARE(static_cast<int>(decoded.metrics[0].datatype),
                 static_cast<int>(SparkplugDataType::Double));
    }

    // ── Round-trip: multiple metric types ──────────────────

    void encodeDecodeMultipleMetrics()
    {
        SparkplugPayload original;
        original.timestamp = 2000;
        original.seq = 7;

        // Int32 metric
        SparkplugMetric intMetric;
        intMetric.name = "Counter";
        intMetric.timestamp = 2000;
        intMetric.datatype = SparkplugDataType::Int32;
        intMetric.value.int32_value.push_back(42);
        original.metrics.push_back(intMetric);

        // String metric
        SparkplugMetric strMetric;
        strMetric.name = "Status";
        strMetric.timestamp = 2000;
        strMetric.datatype = SparkplugDataType::String;
        strMetric.value.string_value = "running";
        original.metrics.push_back(strMetric);

        // Boolean metric
        SparkplugMetric boolMetric;
        boolMetric.name = "Alarm";
        boolMetric.timestamp = 2000;
        boolMetric.datatype = SparkplugDataType::Boolean;
        boolMetric.value.boolean_value.push_back(true);
        original.metrics.push_back(boolMetric);

        const auto encoded = SparkplugCodec::encode(original);
        const auto decoded = SparkplugCodec::decode(encoded);

        QCOMPARE(decoded.metrics.size(), size_t{3});
        QCOMPARE(decoded.metrics[0].value.asInt64(), 42);
        QCOMPARE(decoded.metrics[1].value.asString(), "running");
        QCOMPARE(decoded.metrics[2].value.asBool(), true);
    }

    // ── Decode invalid bytes throws ────────────────────────

    void decodeInvalidBytesThrows()
    {
        const std::vector<uint8_t> garbage = {0xDE, 0xAD, 0xBE, 0xEF};

        try {
            SparkplugCodec::decode(garbage);
            QFAIL("Expected std::runtime_error for invalid bytes");
        } catch (const std::runtime_error&) {
            // Expected
        }
    }

    // ── Encode/decode empty payload ────────────────────────

    void encodeDecodeEmptyPayload()
    {
        SparkplugPayload original;
        original.timestamp = 0;
        original.seq = 0;

        const auto encoded = SparkplugCodec::encode(original);
        // Empty payload should still produce valid protobuf bytes
        QVERIFY(!encoded.empty());

        const auto decoded = SparkplugCodec::decode(encoded);
        QCOMPARE(decoded.timestamp, uint64_t{0});
        QCOMPARE(decoded.seq, uint64_t{0});
        QVERIFY(decoded.metrics.empty());
    }

    // ── SparkplugMetricValue accessors ─────────────────────

    void metricValueAccessors()
    {
        SparkplugMetricValue v;

        // Default values
        QCOMPARE(v.asDouble(), 0.0);
        QCOMPARE(v.asInt64(), int64_t{0});
        QCOMPARE(v.asBool(), false);
        QVERIFY(v.asString().empty());

        // Double
        v.double_value.push_back(3.14);
        QCOMPARE(v.asDouble(), 3.14);

        // Boolean
        v.boolean_value.push_back(true);
        QCOMPARE(v.asBool(), true);

        // String
        v.string_value = "hello";
        QCOMPARE(v.asString(), "hello");
    }
};

QTEST_MAIN(TestSparkplugCodec)
#include "test_sparkplugcodec.moc"
