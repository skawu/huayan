#include "SparkplugCodec.h"

#include "sparkplug/proto/sparkplug_b.pb.h"

#include <algorithm>
#include <cstring>
#include <sstream>
#include <stdexcept>
#include <vector>

namespace Huayan::Messaging {

// ═══════════════════════════════════════════════════════════
//  Internal helpers
// ═══════════════════════════════════════════════════════════

namespace {

/// Convert a protobuf Metric to our internal SparkplugMetric.
SparkplugMetric fromProto(const huayan::sparkplug::Metric& proto)
{
    SparkplugMetric m;
    m.name      = proto.name();
    m.timestamp = proto.timestamp();
    m.datatype  = static_cast<SparkplugDataType>(proto.datatype());
    m.isNull    = proto.is_null();

    if (proto.has_int_value())     { m.value.int32_value.push_back(proto.int_value()); }
    if (proto.has_long_value())    { m.value.int64_value.push_back(proto.long_value()); }
    if (proto.has_float_value())   { m.value.float_value.push_back(proto.float_value()); }
    if (proto.has_double_value())  { m.value.double_value.push_back(proto.double_value()); }
    if (proto.has_boolean_value()) { m.value.boolean_value.push_back(proto.boolean_value()); }
    if (proto.has_string_value())  { m.value.string_value = proto.string_value(); }
    if (proto.has_bytes_value())   {
        const auto& b = proto.bytes_value();
        m.value.bytes_value.assign(b.begin(), b.end());
    }

    return m;
}

/// Fill a protobuf Metric from our internal SparkplugMetric.
void toProto(const SparkplugMetric& src, huayan::sparkplug::Metric* proto)
{
    proto->set_name(src.name);
    proto->set_timestamp(src.timestamp);
    proto->set_datatype(static_cast<int32_t>(src.datatype));
    proto->set_is_null(src.isNull);

    if (!src.value.int32_value.empty())   { proto->set_int_value(src.value.int32_value.front()); }
    if (!src.value.int64_value.empty())   { proto->set_long_value(src.value.int64_value.front()); }
    if (!src.value.float_value.empty())   { proto->set_float_value(src.value.float_value.front()); }
    if (!src.value.double_value.empty())  { proto->set_double_value(src.value.double_value.front()); }
    if (!src.value.boolean_value.empty()) { proto->set_boolean_value(src.value.boolean_value.front()); }
    if (!src.value.string_value.empty())  { proto->set_string_value(src.value.string_value); }
    if (!src.value.bytes_value.empty())   { proto->set_bytes_value(src.value.bytes_value.data(), src.value.bytes_value.size()); }
}

/// Build a SparkplugPayload from a protobuf Payload.
SparkplugPayload fromProtoPayload(const huayan::sparkplug::Payload& proto)
{
    SparkplugPayload out;
    out.timestamp = proto.timestamp();
    out.seq       = proto.seq();
    out.bdSeq     = proto.bdseq();
    out.uuid      = proto.uuid();

    out.metrics.reserve(proto.metrics_size());
    for (const auto& m : proto.metrics()) {
        out.metrics.push_back(fromProto(m));
    }
    return out;
}

/// Fill a protobuf Payload from a SparkplugPayload.
void toProtoPayload(const SparkplugPayload& src, huayan::sparkplug::Payload* proto)
{
    proto->set_timestamp(src.timestamp);
    proto->set_seq(src.seq);
    proto->set_bdseq(src.bdSeq);
    if (!src.uuid.empty()) {
        proto->set_uuid(src.uuid);
    }

    for (const auto& m : src.metrics) {
        auto* mp = proto->add_metrics();
        toProto(m, mp);
    }
}

} // anonymous namespace

// ═══════════════════════════════════════════════════════════
//  SparkplugMetricValue helpers
// ═══════════════════════════════════════════════════════════

double SparkplugMetricValue::asDouble() const
{
    if (!double_value.empty())  return double_value.front();
    if (!float_value.empty())   return static_cast<double>(float_value.front());
    if (!int32_value.empty())   return static_cast<double>(int32_value.front());
    if (!int64_value.empty())   return static_cast<double>(int64_value.front());
    return 0.0;
}

int64_t SparkplugMetricValue::asInt64() const
{
    if (!int64_value.empty())   return int64_value.front();
    if (!int32_value.empty())   return int32_value.front();
    if (!uint64_value.empty())  return static_cast<int64_t>(uint64_value.front());
    return 0;
}

bool SparkplugMetricValue::asBool() const
{
    return !boolean_value.empty() && boolean_value.front();
}

std::string SparkplugMetricValue::asString() const
{
    return string_value;
}

// ═══════════════════════════════════════════════════════════
//  SparkplugCodec
// ═══════════════════════════════════════════════════════════

std::vector<uint8_t> SparkplugCodec::encode(const SparkplugPayload& payload)
{
    huayan::sparkplug::Payload proto;
    toProtoPayload(payload, &proto);

    std::vector<uint8_t> bytes(proto.ByteSizeLong());
    if (!bytes.empty()) {
        proto.SerializeToArray(bytes.data(), static_cast<int>(bytes.size()));
    }
    return bytes;
}

SparkplugPayload SparkplugCodec::decode(const std::vector<uint8_t>& bytes)
{
    huayan::sparkplug::Payload proto;
    if (!proto.ParseFromArray(bytes.data(), static_cast<int>(bytes.size()))) {
        throw std::runtime_error("SparkplugCodec: failed to parse protobuf payload");
    }
    return fromProtoPayload(proto);
}

std::vector<uint8_t> SparkplugCodec::encodeBirth(const SparkplugPayload& payload)
{
    return encode(payload);
}

SparkplugPayload SparkplugCodec::decodeBirth(const std::vector<uint8_t>& bytes)
{
    return decode(bytes);
}

std::vector<uint8_t> SparkplugCodec::encodeData(const SparkplugPayload& payload)
{
    return encode(payload);
}

SparkplugPayload SparkplugCodec::decodeData(const std::vector<uint8_t>& bytes)
{
    return decode(bytes);
}

} // namespace Huayan::Messaging
