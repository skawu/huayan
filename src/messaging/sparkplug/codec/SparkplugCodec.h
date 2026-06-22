#pragma once

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace Huayan::Messaging {

// ── Sparkplug B data type constants ────────────────────────
// Matches the DataType enum in the Sparkplug B specification.

enum class SparkplugDataType : int32_t {
    Unknown           = 0,
    Int8              = 1,
    Int16             = 2,
    Int32             = 3,
    Int64             = 4,
    UInt8             = 5,
    UInt16            = 6,
    UInt32            = 7,
    UInt64            = 8,
    Float             = 9,
    Double            = 10,
    Boolean           = 11,
    String            = 12,
    DateTime          = 13,
    Text              = 14,
    Uuid              = 15,
    DataSet           = 16,
    Bytes             = 17,
    File              = 18,
    Template          = 19,
    PropertySet       = 20,
    PropertySetList   = 21,
};

// ── Metric value variant ───────────────────────────────────

struct SparkplugMetricValue {
    // Only one of these is active, determined by `dataType`.
    std::vector<int8_t>    int8_value;
    std::vector<int16_t>   int16_value;
    std::vector<int32_t>   int32_value;
    std::vector<int64_t>   int64_value;
    std::vector<uint8_t>   uint8_value;
    std::vector<uint16_t>  uint16_value;
    std::vector<uint32_t>  uint32_value;
    std::vector<uint64_t>  uint64_value;
    std::vector<float>     float_value;
    std::vector<double>    double_value;
    std::vector<bool>      boolean_value;
    std::string            string_value;
    std::vector<uint8_t>   bytes_value;

    // For scalar access helpers:
    double asDouble() const;
    int64_t asInt64() const;
    bool asBool() const;
    std::string asString() const;
};

// ── Decoded metric ─────────────────────────────────────────

struct SparkplugMetric {
    std::string         name;
    uint64_t            timestamp = 0;
    SparkplugDataType   datatype = SparkplugDataType::Unknown;
    bool                isNull = false;
    SparkplugMetricValue value;
};

// ── Decoded payload ────────────────────────────────────────

struct SparkplugPayload {
    uint64_t timestamp = 0;
    uint64_t seq = 0;
    uint64_t bdSeq = 0;
    std::string uuid;
    std::vector<SparkplugMetric> metrics;
};

// ── SparkplugCodec ─────────────────────────────────────────

/// Encode / decode Sparkplug B payloads using protobuf.
class SparkplugCodec {
public:
    /// Encode a Sparkplug B NBIRTH (birth) payload.
    /// @return Serialised protobuf bytes.
    static std::vector<uint8_t> encodeBirth(const SparkplugPayload& payload);

    /// Decode a Sparkplug B NBIRTH (birth) payload.
    /// @throws std::runtime_error on invalid bytes.
    static SparkplugPayload decodeBirth(const std::vector<uint8_t>& bytes);

    /// Encode a Sparkplug B DDATA (data) payload.
    static std::vector<uint8_t> encodeData(const SparkplugPayload& payload);

    /// Decode a Sparkplug B DDATA (data) payload.
    /// @throws std::runtime_error on invalid bytes.
    static SparkplugPayload decodeData(const std::vector<uint8_t>& bytes);

    /// Encode a generic Sparkplug B payload.
    static std::vector<uint8_t> encode(const SparkplugPayload& payload);

    /// Decode a generic Sparkplug B payload from protobuf bytes.
    /// @throws std::runtime_error on invalid bytes.
    static SparkplugPayload decode(const std::vector<uint8_t>& bytes);
};

} // namespace Huayan::Messaging
