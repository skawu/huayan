/// Huayan V0.4.1.0 — Modbus TCP Gateway implementation.
///
/// Bridges Modbus TCP slaves to MQTT via Sparkplug B protocol.
/// Device scan → DBIRTH → periodic poll → NDATA/DDATA → NDEATH/DDEATH.

#include "modbus_gateway.h"
#include "sparkplug_contract.h"

#include <modbus.h>

#include <algorithm>
#include <chrono>
#include <csignal>
#include <cstdlib>
#include <mqtt/async_client.h>
#include <spdlog/spdlog.h>
#include <sstream>
#include <thread>

using namespace huayan::sparkplug;
using namespace huayan::modbus_gateway;

// ── Global state for signal handling ────────────────────────────
static std::atomic<bool> g_running{false};
static int g_modbusCtxFd = -1; // for fd-based signal wakeup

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
    // Rebuild connect options with or without LWT.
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
        auto log = spdlog::get("modbus");
        if (log) log->info("Connected to {}", m_brokerUri);
        return true;
    } catch (const mqtt::exception& e) {
        auto log = spdlog::get("modbus");
        if (log) log->error("Connect failed: {}", e.what());
        connected_.store(false, std::memory_order_release);
        return false;
    }
}

void MqttForwarder::disconnect()
{
    if (!connected_.load(std::memory_order_acquire)) return;
    try { m_client->disconnect()->wait(); }
    catch (const mqtt::exception& e) {
        auto log = spdlog::get("modbus");
        if (log) log->error("Disconnect error: {}", e.what());
    }
    connected_.store(false, std::memory_order_release);
}

bool MqttForwarder::isConnected() const { return connected_.load(std::memory_order_acquire); }

void MqttForwarder::publish(const std::string& topic, const std::string& payload)
{
    if (!connected_.load(std::memory_order_acquire)) return;
    try { m_client->publish(topic, payload, 1, false)->wait(); }
    catch (const mqtt::exception& e) {
        auto log = spdlog::get("modbus");
        if (log) log->error("Publish error on {}: {}", topic, e.what());
    }
}

void MqttForwarder::subscribe(const std::string& topicFilter, int qos)
{
    try { m_client->subscribe(topicFilter, qos)->wait(); }
    catch (const mqtt::exception& e) {
        auto log = spdlog::get("modbus");
        if (log) log->error("Subscribe error: {}", e.what());
    }
}

void MqttForwarder::setMessageCallback(MqttMessageCallback cb) { m_messageCallback = std::move(cb); }

void MqttForwarder::setHealthTopics(const std::string& subscribeTopic, const std::string& responseTopic)
{
    m_healthSubscribeTopic = subscribeTopic;
    m_healthResponseTopic = responseTopic;
}

void MqttForwarder::onConnected()
{
    connected_.store(true, std::memory_order_release);
    m_reconnectDelaySec = BASE_RECONNECT_DELAY_SEC;
    auto log = spdlog::get("modbus");
    if (log) log->info("Connection established.");
    if (!m_healthSubscribeTopic.empty()) {
        subscribe(m_healthSubscribeTopic);
        if (log) log->info("Subscribed to health topic: {}", m_healthSubscribeTopic);
    }
}

void MqttForwarder::onConnectionLost(const std::string& cause)
{
    connected_.store(false, std::memory_order_release);
    auto log = spdlog::get("modbus");
    if (log) log->error("Connection lost: {}", cause);

    if (log) log->warn("Reconnecting in {}s...", m_reconnectDelaySec);
    std::this_thread::sleep_for(std::chrono::seconds(m_reconnectDelaySec));
    try { m_client->reconnect(); }
    catch (const mqtt::exception& e) {
        if (log) log->error("Reconnect failed: {}", e.what());
        m_reconnectDelaySec = std::min(m_reconnectDelaySec * 2, MAX_RECONNECT_DELAY_SEC);
    }
}

void MqttForwarder::onMessageArrived(const std::string& topic, const std::string& payload)
{
    if (m_messageCallback) m_messageCallback(topic, payload);
}

// ── Modbus device scan and register discovery ────────────────────

/// Scan a range of holding registers on the connected Modbus TCP slave.
/// Returns a list of ModbusRegister descriptors with their initial values.
static std::vector<ModbusRegister> scanRegisters(modbus_t* ctx, int slaveId,
                                                  int scanStart, int scanEnd)
{
    std::vector<ModbusRegister> registers;

    modbus_set_slave(ctx, slaveId);

    for (int addr = scanStart; addr <= scanEnd; ++addr) {
        // Try holding register first
        {
            uint16_t buf[1] = {0};
            int rc = modbus_read_registers(ctx, addr, 1, buf);
            if (rc == 1) {
                ModbusRegister reg;
                reg.address = addr;
                reg.isInput = false;
                reg.slaveId = slaveId;
                reg.name = "HR_" + std::to_string(addr);
                reg.value = buf[0];
                reg.valid = true;
                registers.push_back(std::move(reg));
                continue;
            }
        }

        // Try input register
        {
            uint16_t buf[1] = {0};
            int rc = modbus_read_input_registers(ctx, addr, 1, buf);
            if (rc == 1) {
                ModbusRegister reg;
                reg.address = addr;
                reg.isInput = true;
                reg.slaveId = slaveId;
                reg.name = "IR_" + std::to_string(addr);
                reg.value = buf[0];
                reg.valid = true;
                registers.push_back(std::move(reg));
            }
            // else: register not available at this address — skip
        }
    }

    return registers;
}

/// Reconnect the Modbus TCP connection.
static bool modbusReconnect(modbus_t*& ctx, const std::string& ip, int port)
{
    if (ctx) {
        modbus_close(ctx);
        modbus_free(ctx);
    }

    ctx = modbus_new_tcp(ip.c_str(), port);
    if (!ctx) {
        auto log = spdlog::get("modbus");
        if (log) log->error("Failed to create Modbus TCP context");
        return false;
    }

    // Set response timeout to 1 second.
    modbus_set_response_timeout(ctx, 1, 0);

    if (modbus_connect(ctx) == -1) {
        auto log = spdlog::get("modbus");
        if (log) log->error("Connection to {}:{} failed: {}", ip, port, modbus_strerror(errno));
        modbus_free(ctx);
        ctx = nullptr;
        return false;
    }

    {
        auto log = spdlog::get("modbus");
        if (log) log->info("Connected to Modbus TCP slave at {}:{}", ip, port);
    }
    return true;
}

/// Poll a single register and update its value.
static bool pollRegister(modbus_t* ctx, ModbusRegister& reg)
{
    uint16_t buf[1] = {0};
    int rc;

    modbus_set_slave(ctx, reg.slaveId);

    if (reg.isInput) {
        rc = modbus_read_input_registers(ctx, reg.address, 1, buf);
    } else {
        rc = modbus_read_registers(ctx, reg.address, 1, buf);
    }

    if (rc == 1) {
        reg.value = buf[0];
        reg.valid = true;
        return true;
    }

    reg.valid = false;
    return false;
}

// ── Usage ────────────────────────────────────────────────────────

static void printUsage(const char* prog)
{
    auto log = spdlog::get("modbus");
    if (log) log->error("Usage: {} [OPTIONS]", prog);
    else {
        spdlog::error("Usage: {} [OPTIONS]", prog);
    }
}

// ── Helper: parse "ip:port" string ───────────────────────────────
static bool parseHostPort(const std::string& s, std::string& ip, int& port)
{
    size_t colon = s.find(':');
    if (colon == std::string::npos || colon == s.size() - 1) {
        ip = s;
        port = 502;
        return true;
    }
    ip = s.substr(0, colon);

    std::string portStr = s.substr(colon + 1);
    try { port = std::stoi(portStr); }
    catch (...) { return false; }
    return true;
}

// ── Helper: parse "start-end" range ──────────────────────────────
static bool parseRange(const std::string& s, int& start, int& end)
{
    size_t dash = s.find('-');
    if (dash == std::string::npos) return false;
    try {
        start = std::stoi(s.substr(0, dash));
        end = std::stoi(s.substr(dash + 1));
    } catch (...) {
        return false;
    }
    if (start < 0 || end < start || end > 65535) return false;
    return true;
}

// ── Main ─────────────────────────────────────────────────────────

int main(int argc, char* argv[])
{
    // ── Setup structured logging ─────────────────────────────────
    auto logger = spdlog::stdout_color_mt("modbus");
    if (logger) {
        logger->set_pattern(
            "{\"timestamp\":\"%Y-%m-%dT%H:%M:%S.%eZ\","
            "\"level\":\"%^%l%$\","
            "\"logger\":\"%n\","
            "\"message\":\"%v\","
            "\"service\":\"huayan-modbus-gateway\","
            "\"version\":\"0.8.0.0\"}");
        logger->set_level(spdlog::level::trace);
    }

    auto log = spdlog::get("modbus");
    if (log) log->info("=== Huayan Modbus TCP Gateway V0.4.1.0 ===");

    // ── Parse CLI args ───────────────────────────────────────────
    ModbusMqttConfig mqtt{"tcp://localhost:1883", "modbus-group", "modbus-gw-01"};
    ModbusDeviceConfig dev{"127.0.0.1", 502, 0, 100, 10.0};

    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--help" || arg == "-h") { printUsage(argv[0]); return 0; }
        else if (arg == "--broker" && i + 1 < argc)   mqtt.brokerUri = argv[++i];
        else if (arg == "--device" && i + 1 < argc) {
            if (!parseHostPort(argv[++i], dev.ip, dev.port)) {
                if (log) log->error("Invalid --device format: use ip:port");
                return 1;
            }
        }
        else if (arg == "--scan-range" && i + 1 < argc) {
            if (!parseRange(argv[++i], dev.scanStart, dev.scanEnd)) {
                if (log) log->error("Invalid --scan-range format: use start-end");
                return 1;
            }
        }
        else if (arg == "--rate" && i + 1 < argc) {
            try { dev.rateHz = std::stod(argv[++i]); }
            catch (...) { if (log) log->error("Invalid --rate value"); return 1; }
        }
        else if (arg == "--group" && i + 1 < argc)  mqtt.groupId = argv[++i];
        else if (arg == "--node" && i + 1 < argc)   mqtt.edgeNodeId = argv[++i];
        else { if (log) log->error("Unknown option: {}", arg); printUsage(argv[0]); return 1; }
    }

    if (dev.rateHz <= 0) {
        if (log) log->error("Rate must be positive");
        return 1;
    }

    if (log) log->info("Starting — broker={} device={}:{} scan={}-{}@{}Hz group={} node={}",
        mqtt.brokerUri, dev.ip, dev.port, dev.scanStart, dev.scanEnd, dev.rateHz,
        mqtt.groupId, mqtt.edgeNodeId);

    // ── Signal handling ──────────────────────────────────────────
    signal(SIGINT, signalHandler);
    signal(SIGTERM, signalHandler);
    g_running.store(true, std::memory_order_release);

    // ── Connect Modbus TCP ───────────────────────────────────────
    modbus_t* modbusCtx = nullptr;
    if (!modbusReconnect(modbusCtx, dev.ip, dev.port)) {
        if (log) log->error("Failed to connect to Modbus device. Exiting.");
        return 1;
    }

    // ── Scan registers ───────────────────────────────────────────
    if (log) log->info("Scanning registers {}-{}...", dev.scanStart, dev.scanEnd);
    auto registers = scanRegisters(modbusCtx, 1, dev.scanStart, dev.scanEnd);
    if (log) log->info("Discovered {} registers.", registers.size());

    // ── Connect MQTT + publish births ────────────────────────────
    //
    // Sparkplug B birth/death sequence (bdSeq):
    //   NBIRTH uses bdSeq N, NDEATH uses bdSeq N+1.
    //   The LWT (last will) and graceful shutdown NDEATH MUST use the same bdSeq.
    SeqManager bdSeq;

    // Pre-compute the NDEATH payload before connecting.
    // bdSeq starts at 0; first next() gives 1 for NBIRTH, second gives 2 for NDEATH.
    uint64_t nbirthSeq = bdSeq.next();   // = 1
    uint64_t ndeathSeq = bdSeq.next();   // = 2 — used for LWT AND clean shutdown

    // Build NDEATH LWT payload (pre-computed before connect).
    auto will = buildNodeWill(mqtt.groupId, mqtt.edgeNodeId, ndeathSeq);

    // Create forwarder and set Last Will Testament before connecting.
    MqttForwarder mqttForwarder(mqtt.brokerUri, mqtt.edgeNodeId);
    mqttForwarder.setWill(will.topic, will.payload);

    // Setup health subscription
    {
        std::string healthTopic = "_sys/health/" + mqtt.edgeNodeId;
        mqttForwarder.setHealthTopics(healthTopic, healthTopic);
    }

    // Set message callback to handle health requests
    mqttForwarder.setMessageCallback([&mqttForwarder](const std::string& topic, const std::string&) {
        if (topic == mqttForwarder.m_healthSubscribeTopic) {
            bool connected = mqttForwarder.isConnected();
            std::string response = R"({"status":")" + std::string(connected ? "ok" : "degraded") +
                R"(","service":"huayan-modbus-gateway","version":"0.8.0.0",)"
                R"("dependencies":{"mqtt":)" + (connected ? "true" : "false") + "}}";
            mqttForwarder.publish(mqttForwarder.m_healthResponseTopic, response);
        }
    });

    // Build NBIRTH metrics: node metadata.
    std::vector<Metric> nodeBirthMetrics;
    nodeBirthMetrics.push_back(Metric::makeString("gateway_type", "modbus-tcp"));
    nodeBirthMetrics.push_back(Metric::makeString("device_ip", dev.ip));
    nodeBirthMetrics.push_back(Metric::makeInt64("device_port", dev.port));
    nodeBirthMetrics.push_back(Metric::makeInt64("scan_start", dev.scanStart));
    nodeBirthMetrics.push_back(Metric::makeInt64("scan_end", dev.scanEnd));
    nodeBirthMetrics.push_back(Metric::makeDouble("poll_rate_hz", dev.rateHz));
    nodeBirthMetrics.push_back(Metric::makeInt64("registered_count", registers.size()));

    if (!mqttForwarder.connect()) {
        if (log) log->error("Failed to connect to MQTT broker. Exiting.");
        modbus_close(modbusCtx);
        modbus_free(modbusCtx);
        return 1;
    }

    // Publish NBIRTH
    {
        std::string topic = buildTopic(mqtt.groupId, MessageType::NBIRTH, mqtt.edgeNodeId);
        std::string payload = buildNBirth(mqtt.edgeNodeId, mqtt.groupId, nbirthSeq, nodeBirthMetrics);
        mqttForwarder.publish(topic, payload);
        if (log) log->info("NBIRTH published (seq={}, {} registers)", nbirthSeq, registers.size());
    }

    // Publish DBIRTH for the Modbus device
    {
        std::string deviceId = "modbus_dev_1";
        std::vector<Metric> deviceMetrics;
        for (const auto& reg : registers) {
            deviceMetrics.push_back(Metric::makeString(reg.name + "_type",
                reg.isInput ? "input_register" : "holding_register"));
            deviceMetrics.push_back(Metric::makeInt64(reg.name + "_address", reg.address));
            deviceMetrics.push_back(Metric::makeInt64(reg.name + "_slave_id", reg.slaveId));
        }

        uint64_t dbirthSeq = bdSeq.next();
        std::string topic = buildTopic(mqtt.groupId, MessageType::DBIRTH, mqtt.edgeNodeId, deviceId);
        std::string payload = buildDBirth(mqtt.edgeNodeId, mqtt.groupId, deviceId, dbirthSeq, deviceMetrics);
        mqttForwarder.publish(topic, payload);
        if (log) log->info("DBIRTH published for {} (seq={})", deviceId, dbirthSeq);
    }

    // ── Main polling loop ────────────────────────────────────────
    uint64_t dataSeq = 0;
    auto pollInterval = std::chrono::microseconds(static_cast<int64_t>(1'000'000.0 / dev.rateHz));

    if (log) log->info("Starting poll loop at {} Hz ({}ms interval)",
        dev.rateHz, std::chrono::duration_cast<std::chrono::milliseconds>(pollInterval).count());

    std::string ndataTopic = buildTopic(mqtt.groupId, MessageType::NDATA, mqtt.edgeNodeId);
    std::string ddataTopic = buildTopic(mqtt.groupId, MessageType::DDATA, mqtt.edgeNodeId, "modbus_dev_1");

    while (g_running.load(std::memory_order_acquire)) {
        auto cycleStart = std::chrono::steady_clock::now();

        // Poll all registers
        std::vector<Metric> nodeMetrics;  // NDATA metrics go here

        for (auto& reg : registers) {
            if (pollRegister(modbusCtx, reg)) {
                nodeMetrics.push_back(Metric::makeDouble(reg.name, static_cast<double>(reg.value)));
            }
        }

        // Publish NDATA with all register values
        if (!nodeMetrics.empty()) {
            ++dataSeq;
            std::string payload = buildNData(mqtt.edgeNodeId, mqtt.groupId, dataSeq, nodeMetrics);
            mqttForwarder.publish(ndataTopic, payload);
        }

        // Also publish DDATA (can be filtered/subset per device)
        if (!nodeMetrics.empty()) {
            // DDATA shares the same metrics for the single-device case
            mqttForwarder.publish(ddataTopic,
                buildDData(mqtt.edgeNodeId, mqtt.groupId, "modbus_dev_1", dataSeq, nodeMetrics));
        }

        // Maintain poll rate
        auto cycleEnd = std::chrono::steady_clock::now();
        auto elapsed = cycleEnd - cycleStart;
        if (elapsed < pollInterval) {
            std::this_thread::sleep_for(pollInterval - elapsed);
        }
    }

    // ── Shutdown: publish deaths and disconnect ──────────────────
    if (log) log->info("Shutting down...");

    // Publish DDEATH (device death, bdSeq continues past NDEATH)
    {
        std::string deviceId = "modbus_dev_1";
        uint64_t ddeathSeq = bdSeq.next();
        std::string topic = buildTopic(mqtt.groupId, MessageType::DDEATH, mqtt.edgeNodeId, deviceId);
        std::string payload = buildDDeath(mqtt.edgeNodeId, mqtt.groupId, deviceId, ddeathSeq);
        mqttForwarder.publish(topic, payload);
        if (log) log->info("DDEATH published (seq={})", ddeathSeq);
    }

    // Publish NDEATH — MUST use the same bdSeq as the LWT.
    {
        std::string topic = buildTopic(mqtt.groupId, MessageType::NDEATH, mqtt.edgeNodeId);
        std::string payload = buildNDeath(mqtt.edgeNodeId, mqtt.groupId, ndeathSeq);
        mqttForwarder.publish(topic, payload);
        if (log) log->info("NDEATH published (seq={})", ndeathSeq);
    }

    // Disconnect MQTT
    mqttForwarder.disconnect();

    // Close Modbus
    modbus_close(modbusCtx);
    modbus_free(modbusCtx);

    if (log) log->info("Done.");
    spdlog::drop("modbus");
    return 0;
}
