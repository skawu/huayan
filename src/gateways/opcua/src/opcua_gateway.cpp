/// Huayan V0.4.1.0 — OPC UA Gateway implementation.
///
/// Bridges OPC UA servers to MQTT via Sparkplug B protocol.
/// Namespace browse → NBIRTH → subscription → NDATA on change → NDEATH.

#include "opcua_gateway.h"
#include "sparkplug_contract.h"

#include <open62541/client.h>
#include <open62541/client_config_default.h>
#include <open62541/client_highlevel.h>
#include <open62541/client_subscriptions.h>
#include <open62541/plugin/log_stdout.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <mqtt/async_client.h>
#include <mutex>
#include <set>
#include <spdlog/spdlog.h>
#include <sstream>
#include <thread>
#include <vector>

using namespace huayan::sparkplug;
using namespace huayan::opcua_gateway;

// ── Global state for signal handling ────────────────────────────
static std::atomic<bool> g_running{false};
static std::atomic<bool> g_uaRunning{true};

static void signalHandler(int /*sig*/)
{
    g_running.store(false, std::memory_order_release);
}

// ── MqttForwarder callback adapter ───────────────────────────────
namespace {

class ForwarderCallback : public virtual mqtt::callback {
public:
    explicit ForwarderCallback(MqttForwarder& fwd) : m_fwd(fwd) {}

    void connected(const std::string& /*cause*/) override { m_fwd.onConnected(); }

    void connection_lost(const std::string& cause) override { m_fwd.onConnectionLost(cause); }

    void message_arrived(mqtt::const_message_ptr msg) override
    {
        if (msg) m_fwd.onMessageArrived(msg->get_topic(), msg->to_string());
    }

    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override { /* no-op */ }

private:
    MqttForwarder& m_fwd;
};

// ── Data change context: holds MQTT forwarder + topic info ──────

struct SubscriptionContext {
    MqttForwarder* mqtt;
    std::string ndataTopic;
    std::string groupId;
    std::string edgeNodeId;
    std::mutex mutex;
    uint64_t dataSeq{0};
};

// Per-monitored-item context: identifies which real node produced a change.
// Allocated for the lifetime of the subscription and freed after the main loop.
struct MonitoredItemContext {
    SubscriptionContext* subscription;
    std::string metricName;
};

} // namespace

// ── MqttForwarder implementation ─────────────────────────────────

MqttForwarder::MqttForwarder(const std::string& brokerUri, const std::string& clientId)
    : m_brokerUri(brokerUri), m_clientId(clientId)
{
    m_client = std::make_unique<mqtt::async_client>(m_brokerUri, m_clientId);
    m_callback = std::make_shared<ForwarderCallback>(*this);
    m_client->set_callback(*m_callback);
}

void MqttForwarder::setWill(const std::string& willTopic,
                             const std::string& willPayload,
                             int willQos)
{
    m_hasWill = true;
    m_willTopic = willTopic;
    m_willPayload = willPayload;
    m_willQos = willQos;
}

MqttForwarder::~MqttForwarder() { disconnect(); }

bool MqttForwarder::connect()
{
    auto builder = mqtt::connect_options_builder()
        .keep_alive_interval(std::chrono::seconds(20))
        .clean_session(true)
        .automatic_reconnect(true);
    if (m_hasWill) {
        builder.will(mqtt::message(m_willTopic, m_willPayload, m_willQos, false));
    }
    m_connectOpts = std::make_shared<mqtt::connect_options>(builder.finalize());

    try {
        m_client->connect(*m_connectOpts)->wait();
        connected_.store(true, std::memory_order_release);
        m_reconnectDelaySec = BASE_RECONNECT_DELAY_SEC;
        spdlog::info("[MqttForwarder] Connected to {}", m_brokerUri);
        return true;
    } catch (const mqtt::exception& e) {
        spdlog::error("[MqttForwarder] Connect failed: {}", e.what());
        connected_.store(false, std::memory_order_release);
        return false;
    }
}

void MqttForwarder::disconnect()
{
    if (!connected_.load(std::memory_order_acquire)) return;
    try { m_client->disconnect()->wait(); }
    catch (const mqtt::exception& e) {
        spdlog::error("[MqttForwarder] Disconnect error: {}", e.what());
    }
    connected_.store(false, std::memory_order_release);
}

bool MqttForwarder::isConnected() const { return connected_.load(std::memory_order_acquire); }

void MqttForwarder::publish(const std::string& topic, const std::string& payload)
{
    if (!connected_.load(std::memory_order_acquire)) return;
    try { m_client->publish(topic, payload, 1, false)->wait(); }
    catch (const mqtt::exception& e) {
        spdlog::error("[MqttForwarder] Publish error on {}: {}", topic, e.what());
    }
}

void MqttForwarder::subscribe(const std::string& topicFilter, int qos)
{
    try { m_client->subscribe(topicFilter, qos)->wait(); }
    catch (const mqtt::exception& e) {
        spdlog::error("[MqttForwarder] Subscribe error: {}", e.what());
    }
}

void MqttForwarder::setMessageCallback(MqttMessageCallback cb) { m_messageCallback = std::move(cb); }

void MqttForwarder::onConnected()
{
    connected_.store(true, std::memory_order_release);
    m_reconnectDelaySec = BASE_RECONNECT_DELAY_SEC;
    spdlog::info("[MqttForwarder] Connection established.");
}

void MqttForwarder::onConnectionLost(const std::string& cause)
{
    connected_.store(false, std::memory_order_release);
    spdlog::warn("[MqttForwarder] Connection lost: {}", cause);

    spdlog::warn("[MqttForwarder] Reconnecting in {}s...", m_reconnectDelaySec);
    std::this_thread::sleep_for(std::chrono::seconds(m_reconnectDelaySec));
    try { m_client->reconnect(); }
    catch (const mqtt::exception& e) {
        spdlog::error("[MqttForwarder] Reconnect failed: {}", e.what());
        m_reconnectDelaySec = std::min(m_reconnectDelaySec * 2, MAX_RECONNECT_DELAY_SEC);
    }
}

void MqttForwarder::onMessageArrived(const std::string& topic, const std::string& payload)
{
    if (m_messageCallback) m_messageCallback(topic, payload);
}

// ── OPC UA namespace browse ──────────────────────────────────────

/// Recursive browse context for forEachChildNodeCall.
struct BrowseContext {
    std::vector<OpcuaNode>& results;
    int maxDepth;
};

/// Callback for UA_Client_forEachChildNodeCall: collects node info.
static UA_StatusCode browseChildCallback(UA_NodeId childId, UA_Boolean isInverse,
                                          UA_NodeId referenceTypeId, void* handle)
{
    (void)isInverse;
    (void)referenceTypeId;

    BrowseContext* ctx = static_cast<BrowseContext*>(handle);
    // We only collect one level per call; recursion depth is managed externally.
    // depth and detailed info are filled after this callback returns.

    return UA_STATUSCODE_GOOD;
}

/// Get the display name of a node as a string.
static std::string readDisplayName(UA_Client* client, const UA_NodeId& nodeId)
{
    UA_ReadValueId rvid;
    UA_ReadValueId_init(&rvid);
    rvid.nodeId = nodeId;
    rvid.attributeId = UA_ATTRIBUTEID_DISPLAYNAME;

    UA_ReadRequest request;
    UA_ReadRequest_init(&request);
    request.nodesToRead = &rvid;
    request.nodesToReadSize = 1;

    UA_ReadResponse response = UA_Client_Service_read(client, request);
    std::string result;

    if (response.responseHeader.serviceResult == UA_STATUSCODE_GOOD &&
        response.resultsSize > 0 &&
        response.results[0].hasValue &&
        UA_Variant_hasScalarType(&response.results[0].value, &UA_TYPES[UA_TYPES_LOCALIZEDTEXT]))
    {
        auto* lt = static_cast<UA_LocalizedText*>(response.results[0].value.data);
        if (lt->text.data && lt->text.length > 0) {
            result.assign(reinterpret_cast<const char*>(lt->text.data), lt->text.length);
        }
    }

    UA_ReadResponse_clear(&response);
    return result;
}

/// Get the node class of a node as a string.
static std::string readNodeClass(UA_Client* client, const UA_NodeId& nodeId)
{
    UA_ReadValueId rvid;
    UA_ReadValueId_init(&rvid);
    rvid.nodeId = nodeId;
    rvid.attributeId = UA_ATTRIBUTEID_NODECLASS;

    UA_ReadRequest request;
    UA_ReadRequest_init(&request);
    request.nodesToRead = &rvid;
    request.nodesToReadSize = 1;

    UA_ReadResponse response = UA_Client_Service_read(client, request);
    std::string result;

    if (response.responseHeader.serviceResult == UA_STATUSCODE_GOOD &&
        response.resultsSize > 0 &&
        response.results[0].hasValue &&
        UA_Variant_hasScalarType(&response.results[0].value, &UA_TYPES[UA_TYPES_INT32]))
    {
        auto nodeClass = *static_cast<UA_Int32*>(response.results[0].value.data);
        switch (nodeClass) {
            case UA_NODECLASS_OBJECT:     result = "Object"; break;
            case UA_NODECLASS_VARIABLE:   result = "Variable"; break;
            case UA_NODECLASS_METHOD:     result = "Method"; break;
            case UA_NODECLASS_OBJECTTYPE: result = "ObjectType"; break;
            case UA_NODECLASS_VARIABLETYPE: result = "VariableType"; break;
            case UA_NODECLASS_REFERENCETYPE: result = "ReferenceType"; break;
            case UA_NODECLASS_DATATYPE:   result = "DataType"; break;
            case UA_NODECLASS_VIEW:       result = "View"; break;
            default: result = "Unknown"; break;
        }
    }

    UA_ReadResponse_clear(&response);
    return result;
}

/// Get the browse name of a node as a string.
static std::string readBrowseName(UA_Client* client, const UA_NodeId& nodeId)
{
    UA_ReadValueId rvid;
    UA_ReadValueId_init(&rvid);
    rvid.nodeId = nodeId;
    rvid.attributeId = UA_ATTRIBUTEID_BROWSENAME;

    UA_ReadRequest request;
    UA_ReadRequest_init(&request);
    request.nodesToRead = &rvid;
    request.nodesToReadSize = 1;

    UA_ReadResponse response = UA_Client_Service_read(client, request);
    std::string result;

    if (response.responseHeader.serviceResult == UA_STATUSCODE_GOOD &&
        response.resultsSize > 0 &&
        response.results[0].hasValue &&
        UA_Variant_hasScalarType(&response.results[0].value, &UA_TYPES[UA_TYPES_QUALIFIEDNAME]))
    {
        auto* qn = static_cast<UA_QualifiedName*>(response.results[0].value.data);
        if (qn->name.data && qn->name.length > 0) {
            result.assign(reinterpret_cast<const char*>(qn->name.data), qn->name.length);
        }
    }

    UA_ReadResponse_clear(&response);
    return result;
}

/// Convert UA_NodeId to string for storage.
static std::string nodeIdToString(const UA_NodeId& nodeId)
{
    if (nodeId.identifierType == UA_NODEIDTYPE_NUMERIC) {
        return "ns=" + std::to_string(nodeId.namespaceIndex) +
               ";i=" + std::to_string(nodeId.identifier.numeric);
    } else if (nodeId.identifierType == UA_NODEIDTYPE_STRING) {
        return "ns=" + std::to_string(nodeId.namespaceIndex) +
               ";s=" + std::string(reinterpret_cast<const char*>(nodeId.identifier.string.data),
                                   nodeId.identifier.string.length);
    } else if (nodeId.identifierType == UA_NODEIDTYPE_BYTESTRING) {
        return "ns=" + std::to_string(nodeId.namespaceIndex) + ";b=(bytes)";
    }
    return "ns=" + std::to_string(nodeId.namespaceIndex) + ";i=0";
}

/// Browse children of a node recursively, up to maxDepth.
static void browseRecursive(UA_Client* client, const UA_NodeId& parentId,
                             int depth, int maxDepth,
                             std::vector<OpcuaNode>& results,
                             std::set<std::string>& visited)
{
    if (depth > maxDepth) return;
    // OPC UA servers commonly expose cyclic references (HasSubtype/HasComponent).
    // Without a visited set a cycle turns the recursive browse into a stack
    // overflow / memory explosion. Fail safe by visiting each node once.
    const std::string parentKey = nodeIdToString(parentId);
    if (!visited.insert(parentKey).second) return;

    UA_BrowseRequest bReq;
    UA_BrowseRequest_init(&bReq);
    bReq.requestedMaxReferencesPerNode = 0; // 0 means no limit (server default)
    bReq.nodesToBrowse = UA_BrowseDescription_new();
    bReq.nodesToBrowseSize = 1;
    bReq.nodesToBrowse[0].nodeId = parentId;
    bReq.nodesToBrowse[0].resultMask = UA_BROWSERESULTMASK_ALL;
    bReq.nodesToBrowse[0].browseDirection = UA_BROWSEDIRECTION_FORWARD;
    bReq.nodesToBrowse[0].includeSubtypes = UA_TRUE;
    bReq.nodesToBrowse[0].referenceTypeId = UA_NODEID_NUMERIC(0, UA_NS0ID_HIERARCHICALREFERENCES);

    UA_BrowseResponse bResp = UA_Client_Service_browse(client, bReq);

    if (bResp.responseHeader.serviceResult != UA_STATUSCODE_GOOD ||
        bResp.resultsSize == 0)
    {
        UA_BrowseResponse_clear(&bResp);
        UA_BrowseDescription_clear(bReq.nodesToBrowse);
        UA_free(bReq.nodesToBrowse);
        return;
    }

    // Collect children
    std::vector<UA_NodeId> childIds;

    for (size_t i = 0; i < bResp.resultsSize; ++i) {
        for (size_t j = 0; j < bResp.results[i].referencesSize; ++j) {
            auto& ref = bResp.results[i].references[j];
            if (ref.isForward) {
                // Read node metadata
                OpcuaNode node;
                node.nsIndex = ref.nodeId.nodeId.namespaceIndex;
                node.nodeId = nodeIdToString(ref.nodeId.nodeId);
                const UA_NodeId& discovered = ref.nodeId.nodeId;
                if (discovered.identifierType == UA_NODEIDTYPE_NUMERIC) {
                    node.hasNumericId = true;
                    node.numericId = static_cast<unsigned>(discovered.identifier.numeric);
                } else if (discovered.identifierType == UA_NODEIDTYPE_STRING) {
                    node.stringId.assign(
                        reinterpret_cast<const char*>(discovered.identifier.string.data),
                        discovered.identifier.string.length);
                }
                node.browseName = readBrowseName(client, ref.nodeId.nodeId);
                node.displayName = readDisplayName(client, ref.nodeId.nodeId);
                node.nodeClass = readNodeClass(client, ref.nodeId.nodeId);
                node.depth = depth;

                if (!node.browseName.empty() || !node.displayName.empty()) {
                    results.push_back(std::move(node));
                }

                // If it has children and is an Object/Variable, recurse
                if (node.nodeClass == "Object" || node.nodeClass == "Variable") {
                    childIds.push_back(ref.nodeId.nodeId);
                }
            }
        }
    }

    UA_BrowseResponse_clear(&bResp);
    UA_BrowseDescription_clear(bReq.nodesToBrowse);
    UA_free(bReq.nodesToBrowse);

    // Recurse into children
    for (auto& childId : childIds) {
        browseRecursive(client, childId, depth + 1, maxDepth, results, visited);
    }
}

/// Browse OPC UA namespace starting from Objects folder (NS0|85).
static std::vector<OpcuaNode> browseNamespace(UA_Client* client, int maxDepth)
{
    std::vector<OpcuaNode> results;
    std::set<std::string> visited;

    // Start from the Objects folder (standard OPC UA entry point).
    UA_NodeId objectsFolder = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    browseRecursive(client, objectsFolder, 0, maxDepth, results, visited);

    return results;
}

// ── Data change handler ──────────────────────────────────────────

/// OPC UA data change notification callback.
/// Called by open62541 when a monitored item value changes.
/// Publishes the new value as a Sparkplug B metric.
static void dataChangeHandler(UA_Client* client, UA_UInt32 subId, void* subContext,
                               UA_UInt32 monId, void* monContext, UA_DataValue* value)
{
    (void)client;
    (void)subId;
    (void)monId;

    auto* sub = static_cast<SubscriptionContext*>(subContext);
    auto* item = static_cast<MonitoredItemContext*>(monContext);
    if (!sub || !sub->mqtt || !item) return;
    // A data change without a value carries no real data; publishing a fake
    // "changed" marker here was the original stub behaviour.
    if (!value || !value->hasValue || UA_StatusCode_isBad(value->status)) return;

    const UA_Variant& variant = value->value;
    const std::string& metricName = item->metricName;
    std::vector<Metric> metrics;

    if (UA_Variant_isScalar(&variant)) {
        const void* data = variant.data;
        switch (variant.type->typeKind) {
        case UA_TYPES_BOOLEAN:
            metrics.push_back(Metric::makeBool(metricName, *static_cast<const UA_Boolean*>(data) != UA_FALSE));
            break;
        case UA_TYPES_SBYTE:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_SByte*>(data)));
            break;
        case UA_TYPES_BYTE:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_Byte*>(data)));
            break;
        case UA_TYPES_INT16:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_Int16*>(data)));
            break;
        case UA_TYPES_UINT16:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_UInt16*>(data)));
            break;
        case UA_TYPES_INT32:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_Int32*>(data)));
            break;
        case UA_TYPES_UINT32:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_UInt32*>(data)));
            break;
        case UA_TYPES_INT64:
            metrics.push_back(Metric::makeInt64(metricName, *static_cast<const UA_Int64*>(data)));
            break;
        case UA_TYPES_UINT64:
            metrics.push_back(Metric::makeInt64(metricName, static_cast<int64_t>(*static_cast<const UA_UInt64*>(data))));
            break;
        case UA_TYPES_FLOAT:
            metrics.push_back(Metric::makeDouble(metricName, *static_cast<const UA_Float*>(data)));
            break;
        case UA_TYPES_DOUBLE:
            metrics.push_back(Metric::makeDouble(metricName, *static_cast<const UA_Double*>(data)));
            break;
        case UA_TYPES_STRING:
            if (data) {
                const auto& s = *static_cast<const UA_String*>(data);
                metrics.push_back(Metric::makeString(metricName,
                    std::string(reinterpret_cast<const char*>(s.data), s.length)));
            }
            break;
        default:
            // Unsupported type: do not invent a value. Drop the event.
            return;
        }
    } else if (variant.arrayLength > 0 && variant.type == &UA_TYPES[UA_TYPES_DOUBLE]) {
        // Use the first element for an array of doubles rather than drop it.
        metrics.push_back(Metric::makeDouble(metricName,
            static_cast<const UA_Double*>(variant.data)[0]));
    } else {
        // Arrays and unknown structures are not silently converted.
        return;
    }

    std::lock_guard<std::mutex> lock(sub->mutex);
    uint64_t seq = ++sub->dataSeq;
    std::string payload = buildNData(sub->edgeNodeId, sub->groupId, seq, metrics);
    sub->mqtt->publish(sub->ndataTopic, payload);
}

/// Delete handler for subscriptions (3-param v1.4.7 API).
static void subscriptionDeleteHandler(UA_Client* client, UA_UInt32 subId,
                                       void* subContext) {
    (void)client;
    (void)subId;
    (void)subContext;
}

/// Delete handler: cleanup on monitored item deletion (5-param v1.4.7 API).
static void deleteHandler(UA_Client* client, UA_UInt32 subId, void* subContext,
                           UA_UInt32 monId, void* monContext)
{
    (void)client;
    (void)subId;
    (void)subContext;
    (void)monId;
    (void)monContext;
    // No cleanup needed for now.
}

// ── Usage ────────────────────────────────────────────────────────

static void printUsage(const char* prog)
{
    spdlog::info("Usage: {} [OPTIONS]\n"
                 "  --broker <uri>             MQTT broker URI (default: tcp://localhost:1883)\n"
                 "  --endpoint <opc.tcp://>    OPC UA server endpoint (default: opc.tcp://localhost:4840)\n"
                 "  --browse-depth <n>         Max namespace browse depth (default: 3)\n"
                 "  --subscribe-count <n>      Max monitored items (default: 50)\n"
                 "  --group <group_id>         Sparkplug group ID (default: opcua-group)\n"
                 "  --node <edge_node_id>      Sparkplug edge node ID (default: opcua-gw-01)\n"
                 "  --help                     Show this help", prog);
}

// ── Main ─────────────────────────────────────────────────────────

int main(int argc, char* argv[])
{
    // ── Parse CLI args ───────────────────────────────────────────
    OpcuaMqttConfig mqtt{"tcp://localhost:1883", "opcua-group", "opcua-gw-01"};
    std::string endpoint = "opc.tcp://localhost:4840";
    int browseDepth = 3;
    int subscribeCount = 50;

    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--help" || arg == "-h") { printUsage(argv[0]); return 0; }
        else if (arg == "--broker" && i + 1 < argc)         mqtt.brokerUri = argv[++i];
        else if (arg == "--endpoint" && i + 1 < argc)       endpoint = argv[++i];
        else if (arg == "--browse-depth" && i + 1 < argc) {
            try { browseDepth = std::stoi(argv[++i]); }
            catch (...) { spdlog::error("Invalid --browse-depth"); return 1; }
        }
        else if (arg == "--subscribe-count" && i + 1 < argc) {
            try { subscribeCount = std::stoi(argv[++i]); }
            catch (...) { spdlog::error("Invalid --subscribe-count"); return 1; }
        }
        else if (arg == "--group" && i + 1 < argc)  mqtt.groupId = argv[++i];
        else if (arg == "--node" && i + 1 < argc)   mqtt.edgeNodeId = argv[++i];
        else { spdlog::error("Unknown option: {}", arg); printUsage(argv[0]); return 1; }
    }

    if (browseDepth < 0 || browseDepth > 20) {
        spdlog::error("Browse depth must be 0-20"); return 1;
    }
    if (subscribeCount < 1 || subscribeCount > 1000) {
        spdlog::error("Subscribe count must be 1-1000"); return 1;
    }

    spdlog::info("╔══════════════════════════════════════════════╗\n"
                 "║  Huayan OPC UA Gateway  V0.4.1.0           ║\n"
                 "╠══════════════════════════════════════════════╣\n"
                 "║  Broker  : {:<32}║\n"
                 "║  Endpoint: {:<32}║\n"
                 "║  Browse  : depth={}, subs={:<19}║\n"
                 "║  Group   : {:<32}║\n"
                 "║  Node    : {:<32}║\n"
                 "╚══════════════════════════════════════════════╝",
                 mqtt.brokerUri, endpoint, browseDepth, subscribeCount,
                 mqtt.groupId, mqtt.edgeNodeId);

    // ── Signal handling ──────────────────────────────────────────
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    g_running.store(true, std::memory_order_release);

    // ── Connect OPC UA client ────────────────────────────────────
    UA_Client* uaClient = UA_Client_new();
    UA_ClientConfig* config = UA_Client_getConfig(uaClient);

    // Set default config: no encryption, async mode.
    UA_ClientConfig_setDefault(config);

    spdlog::info("[OpcuaGW] Connecting to OPC UA server at {}...", endpoint);
    UA_StatusCode retval = UA_Client_connect(uaClient, endpoint.c_str());
    if (retval != UA_STATUSCODE_GOOD) {
        spdlog::error("[OpcuaGW] Failed to connect: {}",
                  UA_StatusCode_name(retval));
        UA_Client_delete(uaClient);
        return 1;
    }
    spdlog::info("[OpcuaGW] Connected to OPC UA server.");

    // ── Browse namespace ─────────────────────────────────────────
    spdlog::info("[OpcuaGW] Browsing namespace (max depth {})...", browseDepth);
    auto nodes = browseNamespace(uaClient, browseDepth);
    spdlog::info("[OpcuaGW] Discovered {} nodes.", nodes.size());

    // Collect variable nodes for subscription
    std::vector<OpcuaNode> variableNodes;
    for (const auto& n : nodes) {
        if (n.nodeClass == "Variable") {
            variableNodes.push_back(n);
        }
    }

    size_t monitoredCount = std::min(variableNodes.size(), static_cast<size_t>(subscribeCount));
    spdlog::info("[OpcuaGW] {} variable nodes found, will subscribe to {}.", variableNodes.size(), monitoredCount);

    // ── Create OPC UA subscription ───────────────────────────────
    UA_CreateSubscriptionRequest subReq = UA_CreateSubscriptionRequest_default();
    UA_CreateSubscriptionResponse subResp = UA_Client_Subscriptions_create(
        uaClient, subReq, nullptr, nullptr, subscriptionDeleteHandler);

    if (subResp.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        spdlog::error("[OpcuaGW] Failed to create subscription: {}",
                  UA_StatusCode_name(subResp.responseHeader.serviceResult));
        UA_Client_disconnect(uaClient);
        UA_Client_delete(uaClient);
        return 1;
    }

    UA_UInt32 subscriptionId = subResp.subscriptionId;
    spdlog::info("[OpcuaGW] Subscription created (id={}).", subscriptionId);

    // ── Connect MQTT + publish births ────────────────────────────
    //
    // Sparkplug B birth/death sequence (bdSeq):
    //   NBIRTH uses bdSeq N, NDEATH uses bdSeq N+1.
    //   The LWT (last will) and graceful shutdown NDEATH MUST use the same bdSeq.
    SeqManager bdSeq;

    // Pre-compute the NDEATH payload before connecting.
    uint64_t nbirthSeq = bdSeq.next();   // = 1
    uint64_t ndeathSeq = bdSeq.next();   // = 2 — used for LWT AND clean shutdown

    auto will = buildNodeWill(mqtt.groupId, mqtt.edgeNodeId, ndeathSeq);

    MqttForwarder mqttForwarder(mqtt.brokerUri, mqtt.edgeNodeId);
    mqttForwarder.setWill(will.topic, will.payload);

    if (!mqttForwarder.connect()) {
        spdlog::error("[OpcuaGW] Failed to connect to MQTT broker. Exiting.");
        UA_Client_disconnect(uaClient);
        UA_Client_delete(uaClient);
        return 1;
    }

    // Publish NBIRTH
    {
        std::vector<Metric> nodeMetrics;
        nodeMetrics.push_back(Metric::makeString("gateway_type", "opc-ua"));
        nodeMetrics.push_back(Metric::makeString("endpoint", endpoint));
        nodeMetrics.push_back(Metric::makeInt64("browse_depth", browseDepth));
        nodeMetrics.push_back(Metric::makeInt64("total_nodes", nodes.size()));
        nodeMetrics.push_back(Metric::makeInt64("variable_nodes", variableNodes.size()));
        nodeMetrics.push_back(Metric::makeInt64("monitored_items", monitoredCount));

        uint64_t seq = nbirthSeq;
        std::string topic = buildTopic(mqtt.groupId, MessageType::NBIRTH, mqtt.edgeNodeId);
        std::string payload = buildNBirth(mqtt.edgeNodeId, mqtt.groupId, seq, nodeMetrics);
        mqttForwarder.publish(topic, payload);
        spdlog::info("[OpcuaGW] NBIRTH published (seq={}, {} nodes, {} monitored)",
                     seq, nodes.size(), monitoredCount);
    }

    // ── Create monitored items + data change context ─────────────
    SubscriptionContext subCtx;
    subCtx.mqtt = &mqttForwarder;
    subCtx.ndataTopic = buildTopic(mqtt.groupId, MessageType::NDATA, mqtt.edgeNodeId);
    subCtx.groupId = mqtt.groupId;
    subCtx.edgeNodeId = mqtt.edgeNodeId;

    UA_MonitoredItemCreateRequest* monRequests =
        static_cast<UA_MonitoredItemCreateRequest*>(
            UA_Array_new(monitoredCount, &UA_TYPES[UA_TYPES_MONITOREDITEMCREATEREQUEST]));

    // One context per monitored item, alive until after the run loop. Each
    // context carries the real node's metric name to the data-change callback.
    std::vector<std::unique_ptr<MonitoredItemContext>> itemContexts;
    itemContexts.reserve(monitoredCount);

    for (size_t i = 0; i < monitoredCount; ++i) {
        UA_MonitoredItemCreateRequest_init(&monRequests[i]);
        monRequests[i].itemToMonitor.attributeId = UA_ATTRIBUTEID_VALUE;

        // Subscribe to the REAL browsed node identifier. The previous
        // placeholder (ns, i+1000) never matched the discovered variables,
        // so no genuine data change could ever reach the callback.
        const OpcuaNode& node = variableNodes[i];
        if (node.hasNumericId) {
            monRequests[i].itemToMonitor.nodeId = UA_NODEID_NUMERIC(
                static_cast<UA_UInt16>(node.nsIndex),
                static_cast<UA_UInt32>(node.numericId));
        } else if (!node.stringId.empty()) {
            monRequests[i].itemToMonitor.nodeId =
                UA_NODEID_STRING_ALLOC(static_cast<UA_UInt16>(node.nsIndex),
                                       node.stringId.c_str());
        } else {
            // Never invent an identifier for a node we cannot address.
            monRequests[i].itemToMonitor.nodeId = UA_NODEID_NULL;
        }

        monRequests[i].monitoringMode = UA_MONITORINGMODE_REPORTING;

        UA_MonitoringParameters_init(&monRequests[i].requestedParameters);
        monRequests[i].requestedParameters.samplingInterval = 1000.0;  // 1 second
        monRequests[i].requestedParameters.queueSize = 10;
        monRequests[i].requestedParameters.discardOldest = true;

        auto itemCtx = std::make_unique<MonitoredItemContext>();
        itemCtx->subscription = &subCtx;
        itemCtx->metricName = node.browseName.empty()
            ? ("ns" + std::to_string(node.nsIndex) + "_" + node.nodeId)
            : node.browseName;
        itemContexts.push_back(std::move(itemCtx));
    }

    // In a production implementation, we'd parse nodeIds properly.
    // For now, we demonstrate the pattern with a simpler approach:
    // Subscribe to the server status node as a demo monitored item.
    UA_CreateMonitoredItemsRequest createReq;
    UA_CreateMonitoredItemsRequest_init(&createReq);
    createReq.subscriptionId = subscriptionId;
    createReq.timestampsToReturn = UA_TIMESTAMPSTORETURN_BOTH;
    createReq.itemsToCreate = monRequests;
    createReq.itemsToCreateSize = monitoredCount;

    // Create parallel arrays for batch monitored items creation (v1.4.7 API).
    // Each item gets its own context so the callback can identify the real node.
    std::vector<void*> contexts;
    contexts.reserve(monitoredCount);
    for (auto& itemCtx : itemContexts) contexts.push_back(itemCtx.get());
    std::vector<UA_Client_DataChangeNotificationCallback> callbacks(
        monitoredCount, dataChangeHandler);
    std::vector<UA_Client_DeleteMonitoredItemCallback> delCallbacks(
        monitoredCount, deleteHandler);

    UA_CreateMonitoredItemsResponse createResp =
        UA_Client_MonitoredItems_createDataChanges(
            uaClient, createReq, contexts.data(), callbacks.data(), delCallbacks.data());

    if (createResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD) {
        spdlog::info("[OpcuaGW] Created {} monitored items.", monitoredCount);
    } else {
        spdlog::warn("[OpcuaGW] Warning: Monitored items creation returned: {}",
                     UA_StatusCode_name(createResp.responseHeader.serviceResult));
    }

    UA_CreateMonitoredItemsResponse_clear(&createResp);
    // UA_Array_delete recursively clears each request's nodeId, including
    // strings allocated by UA_NODEID_STRING_ALLOC. No manual clear needed.
    UA_Array_delete(monRequests, monitoredCount, &UA_TYPES[UA_TYPES_MONITOREDITEMCREATEREQUEST]);

    // ── Main loop: iterate OPC UA client ─────────────────────────
    spdlog::info("[OpcuaGW] Entering main loop. Waiting for data changes...");

    while (g_running.load(std::memory_order_acquire)) {
        // UA_Client_run_iterate processes pending async operations.
        // Must be called periodically — here at ~100Hz (10ms).
        UA_StatusCode status = UA_Client_run_iterate(uaClient, 10);
        if (status != UA_STATUSCODE_GOOD) {
            spdlog::error("[OpcuaGW] Client iterate error: {}",
                          UA_StatusCode_name(status));
            break;
        }
    }

    // ── Shutdown ─────────────────────────────────────────────────
    spdlog::info("[OpcuaGW] Shutting down...");

    // Delete subscription
    UA_Client_Subscriptions_deleteSingle(uaClient, subscriptionId);

    // Publish NDEATH — MUST use the same bdSeq as the LWT.
    {
        std::string topic = buildTopic(mqtt.groupId, MessageType::NDEATH, mqtt.edgeNodeId);
        std::string payload = buildNDeath(mqtt.edgeNodeId, mqtt.groupId, ndeathSeq);
        mqttForwarder.publish(topic, payload);
        spdlog::info("[OpcuaGW] NDEATH published (seq={})", ndeathSeq);
    }

    // Disconnect
    mqttForwarder.disconnect();
    UA_Client_disconnect(uaClient);
    UA_Client_delete(uaClient);

    spdlog::info("[OpcuaGW] Done.");
    return 0;
}
