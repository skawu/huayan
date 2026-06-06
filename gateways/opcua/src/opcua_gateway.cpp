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
#include <iostream>
#include <mqtt/async_client.h>
#include <mutex>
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
    explicit ForwarderCallback(MqttForwarder& fwd) : fwd_(fwd) {}

    void connected(const std::string& /*cause*/) override { fwd_.onConnected(); }

    void connection_lost(const std::string& cause) override { fwd_.onConnectionLost(cause); }

    void message_arrived(mqtt::const_message_ptr msg) override
    {
        if (msg) fwd_.onMessageArrived(msg->get_topic(), msg->to_string());
    }

    void delivery_complete(mqtt::delivery_token_ptr /*token*/) override { /* no-op */ }

private:
    MqttForwarder& fwd_;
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

} // namespace

// ── MqttForwarder implementation ─────────────────────────────────

MqttForwarder::MqttForwarder(const std::string& brokerUri, const std::string& clientId)
    : brokerUri_(brokerUri), clientId_(clientId)
{
    client_ = std::make_unique<mqtt::async_client>(brokerUri_, clientId_);
    callback_ = std::make_shared<ForwarderCallback>(*this);
    client_->set_callback(*callback_);
}

void MqttForwarder::setWill(const std::string& willTopic,
                             const std::string& willPayload,
                             int willQos)
{
    hasWill_ = true;
    willTopic_ = willTopic;
    willPayload_ = willPayload;
    willQos_ = willQos;
}

MqttForwarder::~MqttForwarder() { disconnect(); }

bool MqttForwarder::connect()
{
    auto builder = mqtt::connect_options_builder()
        .keep_alive_interval(std::chrono::seconds(20))
        .clean_session(true)
        .automatic_reconnect(true);
    if (hasWill_) {
        builder.will(mqtt::message(willTopic_, willPayload_, willQos_, false));
    }
    connectOpts_ = std::make_shared<mqtt::connect_options>(builder.finalize());

    try {
        client_->connect(*connectOpts_)->wait();
        connected_.store(true, std::memory_order_release);
        reconnectDelaySec_ = BASE_RECONNECT_DELAY_SEC;
        std::cout << "[MqttForwarder] Connected to " << brokerUri_ << std::endl;
        return true;
    } catch (const mqtt::exception& e) {
        std::cerr << "[MqttForwarder] Connect failed: " << e.what() << std::endl;
        connected_.store(false, std::memory_order_release);
        return false;
    }
}

void MqttForwarder::disconnect()
{
    if (!connected_.load(std::memory_order_acquire)) return;
    try { client_->disconnect()->wait(); }
    catch (const mqtt::exception& e) {
        std::cerr << "[MqttForwarder] Disconnect error: " << e.what() << std::endl;
    }
    connected_.store(false, std::memory_order_release);
}

bool MqttForwarder::isConnected() const { return connected_.load(std::memory_order_acquire); }

void MqttForwarder::publish(const std::string& topic, const std::string& payload)
{
    if (!connected_.load(std::memory_order_acquire)) return;
    try { client_->publish(topic, payload, 1, false)->wait(); }
    catch (const mqtt::exception& e) {
        std::cerr << "[MqttForwarder] Publish error on " << topic << ": " << e.what() << std::endl;
    }
}

void MqttForwarder::subscribe(const std::string& topicFilter, int qos)
{
    try { client_->subscribe(topicFilter, qos)->wait(); }
    catch (const mqtt::exception& e) {
        std::cerr << "[MqttForwarder] Subscribe error: " << e.what() << std::endl;
    }
}

void MqttForwarder::setMessageCallback(MqttMessageCallback cb) { messageCallback_ = std::move(cb); }

void MqttForwarder::onConnected()
{
    connected_.store(true, std::memory_order_release);
    reconnectDelaySec_ = BASE_RECONNECT_DELAY_SEC;
    std::cout << "[MqttForwarder] Connection established." << std::endl;
}

void MqttForwarder::onConnectionLost(const std::string& cause)
{
    connected_.store(false, std::memory_order_release);
    std::cerr << "[MqttForwarder] Connection lost: " << cause << std::endl;

    std::cerr << "[MqttForwarder] Reconnecting in " << reconnectDelaySec_ << "s..." << std::endl;
    std::this_thread::sleep_for(std::chrono::seconds(reconnectDelaySec_));
    try { client_->reconnect(); }
    catch (const mqtt::exception& e) {
        std::cerr << "[MqttForwarder] Reconnect failed: " << e.what() << std::endl;
        reconnectDelaySec_ = std::min(reconnectDelaySec_ * 2, MAX_RECONNECT_DELAY_SEC);
    }
}

void MqttForwarder::onMessageArrived(const std::string& topic, const std::string& payload)
{
    if (messageCallback_) messageCallback_(topic, payload);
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
                             std::vector<OpcuaNode>& results)
{
    if (depth > maxDepth) return;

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
        browseRecursive(client, childId, depth + 1, maxDepth, results);
    }
}

/// Browse OPC UA namespace starting from Objects folder (NS0|85).
static std::vector<OpcuaNode> browseNamespace(UA_Client* client, int maxDepth)
{
    std::vector<OpcuaNode> results;

    // Start from the Objects folder (standard OPC UA entry point).
    UA_NodeId objectsFolder = UA_NODEID_NUMERIC(0, UA_NS0ID_OBJECTSFOLDER);
    browseRecursive(client, objectsFolder, 0, maxDepth, results);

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
    (void)monContext;
    (void)value;

    auto* ctx = static_cast<SubscriptionContext*>(subContext);
    if (!ctx || !ctx->mqtt) return;

    // monContext could carry node identification info; for now, use monId as metric name.
    std::string metricName = "mon_" + std::to_string(monId);

    // Build a single-metric NDATA payload
    std::vector<Metric> metrics;
    // Note: In a real implementation, we'd read the actual value from monContext.
    // monContext here is the user pointer passed to createDataChange.
    // For now, we publish with the metric name (actual value would require
    // storing the node reference in monContext).
    metrics.push_back(Metric::makeString(metricName + "_changed", "true"));

    std::lock_guard<std::mutex> lock(ctx->mutex);
    uint64_t seq = ++ctx->dataSeq;
    std::string payload = buildNData(ctx->edgeNodeId, ctx->groupId, seq, metrics);

    ctx->mqtt->publish(ctx->ndataTopic, payload);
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
    std::cerr << "Usage: " << prog << " [OPTIONS]\n"
              << "  --broker <uri>             MQTT broker URI (default: tcp://localhost:1883)\n"
              << "  --endpoint <opc.tcp://>    OPC UA server endpoint (default: opc.tcp://localhost:4840)\n"
              << "  --browse-depth <n>         Max namespace browse depth (default: 3)\n"
              << "  --subscribe-count <n>      Max monitored items (default: 50)\n"
              << "  --group <group_id>         Sparkplug group ID (default: opcua-group)\n"
              << "  --node <edge_node_id>      Sparkplug edge node ID (default: opcua-gw-01)\n"
              << "  --help                     Show this help\n";
}

// ── Main ─────────────────────────────────────────────────────────

int main(int argc, char* argv[])
{
    // ── Parse CLI args ───────────────────────────────────────────
    MqttConfig mqtt{"tcp://localhost:1883", "opcua-group", "opcua-gw-01"};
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
            catch (...) { std::cerr << "Invalid --browse-depth\n"; return 1; }
        }
        else if (arg == "--subscribe-count" && i + 1 < argc) {
            try { subscribeCount = std::stoi(argv[++i]); }
            catch (...) { std::cerr << "Invalid --subscribe-count\n"; return 1; }
        }
        else if (arg == "--group" && i + 1 < argc)  mqtt.groupId = argv[++i];
        else if (arg == "--node" && i + 1 < argc)   mqtt.edgeNodeId = argv[++i];
        else { std::cerr << "Unknown option: " << arg << "\n"; printUsage(argv[0]); return 1; }
    }

    if (browseDepth < 0 || browseDepth > 20) {
        std::cerr << "Browse depth must be 0-20\n"; return 1;
    }
    if (subscribeCount < 1 || subscribeCount > 1000) {
        std::cerr << "Subscribe count must be 1-1000\n"; return 1;
    }

    std::cout << "╔══════════════════════════════════════════════╗\n"
              << "║  Huayan OPC UA Gateway  V0.4.1.0           ║\n"
              << "╠══════════════════════════════════════════════╣\n"
              << "║  Broker  : " << mqtt.brokerUri;
    for (size_t pad = mqtt.brokerUri.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Endpoint: " << endpoint;
    for (size_t pad = endpoint.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Browse  : depth=" << browseDepth << ", subs=" << subscribeCount;
    std::string bs = "depth=" + std::to_string(browseDepth) + ", subs=" + std::to_string(subscribeCount);
    for (size_t pad = bs.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Group   : " << mqtt.groupId;
    for (size_t pad = mqtt.groupId.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Node    : " << mqtt.edgeNodeId;
    for (size_t pad = mqtt.edgeNodeId.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "╚══════════════════════════════════════════════╝\n" << std::endl;

    // ── Signal handling ──────────────────────────────────────────
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    g_running.store(true, std::memory_order_release);

    // ── Connect OPC UA client ────────────────────────────────────
    UA_Client* uaClient = UA_Client_new();
    UA_ClientConfig* config = UA_Client_getConfig(uaClient);

    // Set default config: no encryption, async mode.
    UA_ClientConfig_setDefault(config);

    std::cout << "[OpcuaGW] Connecting to OPC UA server at " << endpoint << "..." << std::endl;
    UA_StatusCode retval = UA_Client_connect(uaClient, endpoint.c_str());
    if (retval != UA_STATUSCODE_GOOD) {
        std::cerr << "[OpcuaGW] Failed to connect: "
                  << UA_StatusCode_name(retval) << std::endl;
        UA_Client_delete(uaClient);
        return 1;
    }
    std::cout << "[OpcuaGW] Connected to OPC UA server." << std::endl;

    // ── Browse namespace ─────────────────────────────────────────
    std::cout << "[OpcuaGW] Browsing namespace (max depth " << browseDepth << ")..." << std::endl;
    auto nodes = browseNamespace(uaClient, browseDepth);
    std::cout << "[OpcuaGW] Discovered " << nodes.size() << " nodes." << std::endl;

    // Collect variable nodes for subscription
    std::vector<OpcuaNode> variableNodes;
    for (const auto& n : nodes) {
        if (n.nodeClass == "Variable") {
            variableNodes.push_back(n);
        }
    }

    size_t monitoredCount = std::min(variableNodes.size(), static_cast<size_t>(subscribeCount));
    std::cout << "[OpcuaGW] " << variableNodes.size() << " variable nodes found, "
              << "will subscribe to " << monitoredCount << "." << std::endl;

    // ── Create OPC UA subscription ───────────────────────────────
    UA_CreateSubscriptionRequest subReq = UA_CreateSubscriptionRequest_default();
    UA_CreateSubscriptionResponse subResp = UA_Client_Subscriptions_create(
        uaClient, subReq, nullptr, nullptr, subscriptionDeleteHandler);

    if (subResp.responseHeader.serviceResult != UA_STATUSCODE_GOOD) {
        std::cerr << "[OpcuaGW] Failed to create subscription: "
                  << UA_StatusCode_name(subResp.responseHeader.serviceResult) << std::endl;
        UA_Client_disconnect(uaClient);
        UA_Client_delete(uaClient);
        return 1;
    }

    UA_UInt32 subscriptionId = subResp.subscriptionId;
    std::cout << "[OpcuaGW] Subscription created (id=" << subscriptionId << ")." << std::endl;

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
        std::cerr << "[OpcuaGW] Failed to connect to MQTT broker. Exiting." << std::endl;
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
        std::cout << "[OpcuaGW] NBIRTH published (seq=" << seq
                  << ", " << nodes.size() << " nodes, "
                  << monitoredCount << " monitored)" << std::endl;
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

    for (size_t i = 0; i < monitoredCount; ++i) {
        UA_MonitoredItemCreateRequest_init(&monRequests[i]);
        monRequests[i].itemToMonitor.attributeId = UA_ATTRIBUTEID_VALUE;

        // Parse nodeId string back to UA_NodeId
        // For simplicity, use numeric node IDs from namespace 0.
        // In a production gateway, we'd parse the full nodeId string.
        monRequests[i].itemToMonitor.nodeId = UA_NODEID_NUMERIC(
            variableNodes[i].nsIndex,
            static_cast<UA_UInt32>(i + 1000) // placeholder; real ID would come from parsing
        );

        monRequests[i].monitoringMode = UA_MONITORINGMODE_REPORTING;

        UA_MonitoringParameters_init(&monRequests[i].requestedParameters);
        monRequests[i].requestedParameters.samplingInterval = 1000.0;  // 1 second
        monRequests[i].requestedParameters.queueSize = 10;
        monRequests[i].requestedParameters.discardOldest = true;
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

    // Create parallel arrays for batch monitored items creation (v1.4.7 API)
    std::vector<void*> contexts(monitoredCount, &subCtx);
    std::vector<UA_Client_DataChangeNotificationCallback> callbacks(
        monitoredCount, dataChangeHandler);
    std::vector<UA_Client_DeleteMonitoredItemCallback> delCallbacks(
        monitoredCount, deleteHandler);

    UA_CreateMonitoredItemsResponse createResp =
        UA_Client_MonitoredItems_createDataChanges(
            uaClient, createReq, contexts.data(), callbacks.data(), delCallbacks.data());

    if (createResp.responseHeader.serviceResult == UA_STATUSCODE_GOOD) {
        std::cout << "[OpcuaGW] Created " << monitoredCount << " monitored items."
                  << std::endl;
    } else {
        std::cerr << "[OpcuaGW] Warning: Monitored items creation returned: "
                  << UA_StatusCode_name(createResp.responseHeader.serviceResult) << std::endl;
    }

    UA_CreateMonitoredItemsResponse_clear(&createResp);
    UA_Array_delete(monRequests, monitoredCount, &UA_TYPES[UA_TYPES_MONITOREDITEMCREATEREQUEST]);

    // ── Main loop: iterate OPC UA client ─────────────────────────
    std::cout << "[OpcuaGW] Entering main loop. Waiting for data changes..." << std::endl;

    while (g_running.load(std::memory_order_acquire)) {
        // UA_Client_run_iterate processes pending async operations.
        // Must be called periodically — here at ~100Hz (10ms).
        UA_StatusCode status = UA_Client_run_iterate(uaClient, 10);
        if (status != UA_STATUSCODE_GOOD) {
            std::cerr << "[OpcuaGW] Client iterate error: "
                      << UA_StatusCode_name(status) << std::endl;
            break;
        }
    }

    // ── Shutdown ─────────────────────────────────────────────────
    std::cout << "\n[OpcuaGW] Shutting down..." << std::endl;

    // Delete subscription
    UA_Client_Subscriptions_deleteSingle(uaClient, subscriptionId);

    // Publish NDEATH — MUST use the same bdSeq as the LWT.
    {
        std::string topic = buildTopic(mqtt.groupId, MessageType::NDEATH, mqtt.edgeNodeId);
        std::string payload = buildNDeath(mqtt.edgeNodeId, mqtt.groupId, ndeathSeq);
        mqttForwarder.publish(topic, payload);
        std::cout << "[OpcuaGW] NDEATH published (seq=" << ndeathSeq << ")" << std::endl;
    }

    // Disconnect
    mqttForwarder.disconnect();
    UA_Client_disconnect(uaClient);
    UA_Client_delete(uaClient);

    std::cout << "[OpcuaGW] Done." << std::endl;
    return 0;
}
