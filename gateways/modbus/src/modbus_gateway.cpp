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
#include <iostream>
#include <mqtt/async_client.h>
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
    // Rebuild connect options with or without LWT.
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
        std::cerr << "[ModbusGW] Failed to create Modbus TCP context" << std::endl;
        return false;
    }

    // Set response timeout to 1 second.
    modbus_set_response_timeout(ctx, 1, 0);

    if (modbus_connect(ctx) == -1) {
        std::cerr << "[ModbusGW] Connection to " << ip << ":" << port
                  << " failed: " << modbus_strerror(errno) << std::endl;
        modbus_free(ctx);
        ctx = nullptr;
        return false;
    }

    std::cout << "[ModbusGW] Connected to Modbus TCP slave at " << ip << ":" << port << std::endl;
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
    std::cerr << "Usage: " << prog << " [OPTIONS]\n"
              << "  --broker <uri>           MQTT broker URI (default: tcp://localhost:1883)\n"
              << "  --device <ip:port>       Modbus TCP slave (default: 127.0.0.1:502)\n"
              << "  --scan-range <s>-<e>     Register scan range (default: 0-100)\n"
              << "  --rate <hz>              Poll rate in Hz (default: 10)\n"
              << "  --group <group_id>       Sparkplug group ID (default: modbus-group)\n"
              << "  --node <edge_node_id>    Sparkplug edge node ID (default: modbus-gw-01)\n"
              << "  --help                   Show this help\n";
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
    // ── Parse CLI args ───────────────────────────────────────────
    MqttConfig mqtt{"tcp://localhost:1883", "modbus-group", "modbus-gw-01"};
    ModbusDeviceConfig dev{"127.0.0.1", 502, 0, 100, 10.0};

    for (int i = 1; i < argc; ++i) {
        std::string arg(argv[i]);
        if (arg == "--help" || arg == "-h") { printUsage(argv[0]); return 0; }
        else if (arg == "--broker" && i + 1 < argc)   mqtt.brokerUri = argv[++i];
        else if (arg == "--device" && i + 1 < argc) {
            if (!parseHostPort(argv[++i], dev.ip, dev.port)) {
                std::cerr << "Invalid --device format: use ip:port\n";
                return 1;
            }
        }
        else if (arg == "--scan-range" && i + 1 < argc) {
            if (!parseRange(argv[++i], dev.scanStart, dev.scanEnd)) {
                std::cerr << "Invalid --scan-range format: use start-end\n";
                return 1;
            }
        }
        else if (arg == "--rate" && i + 1 < argc) {
            try { dev.rateHz = std::stod(argv[++i]); }
            catch (...) { std::cerr << "Invalid --rate value\n"; return 1; }
        }
        else if (arg == "--group" && i + 1 < argc)  mqtt.groupId = argv[++i];
        else if (arg == "--node" && i + 1 < argc)   mqtt.edgeNodeId = argv[++i];
        else { std::cerr << "Unknown option: " << arg << "\n"; printUsage(argv[0]); return 1; }
    }

    if (dev.rateHz <= 0) {
        std::cerr << "Rate must be positive\n";
        return 1;
    }

    std::cout << "╔══════════════════════════════════════════════╗\n"
              << "║  Huayan Modbus TCP Gateway  V0.4.1.0       ║\n"
              << "╠══════════════════════════════════════════════╣\n"
              << "║  Broker  : " << mqtt.brokerUri;
    for (size_t pad = mqtt.brokerUri.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Device  : " << dev.ip << ":" << dev.port;
    std::string devStr = dev.ip + ":" + std::to_string(dev.port);
    for (size_t pad = devStr.size(); pad < 32; ++pad) std::cout << ' ';
    std::cout << "║\n"
              << "║  Scan    : " << dev.scanStart << "-" << dev.scanEnd
              << " @ " << dev.rateHz << "Hz";
    std::string scanStr = std::to_string(dev.scanStart) + "-" + std::to_string(dev.scanEnd)
                          + " @ " + std::to_string((int)dev.rateHz) + "Hz";
    for (size_t pad = scanStr.size(); pad < 32; ++pad) std::cout << ' ';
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

    // ── Connect Modbus TCP ───────────────────────────────────────
    modbus_t* modbusCtx = nullptr;
    if (!modbusReconnect(modbusCtx, dev.ip, dev.port)) {
        std::cerr << "[ModbusGW] Failed to connect to Modbus device. Exiting." << std::endl;
        return 1;
    }

    // ── Scan registers ───────────────────────────────────────────
    std::cout << "[ModbusGW] Scanning registers " << dev.scanStart << "-" << dev.scanEnd << "..." << std::endl;
    auto registers = scanRegisters(modbusCtx, 1, dev.scanStart, dev.scanEnd);
    std::cout << "[ModbusGW] Discovered " << registers.size() << " registers." << std::endl;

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
        std::cerr << "[ModbusGW] Failed to connect to MQTT broker. Exiting." << std::endl;
        modbus_close(modbusCtx);
        modbus_free(modbusCtx);
        return 1;
    }

    // Publish NBIRTH
    {
        std::string topic = buildTopic(mqtt.groupId, MessageType::NBIRTH, mqtt.edgeNodeId);
        std::string payload = buildNBirth(mqtt.edgeNodeId, mqtt.groupId, nbirthSeq, nodeBirthMetrics);
        mqttForwarder.publish(topic, payload);
        std::cout << "[ModbusGW] NBIRTH published (seq=" << nbirthSeq << ", "
                  << registers.size() << " registers)" << std::endl;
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
        std::cout << "[ModbusGW] DBIRTH published for " << deviceId << " (seq=" << dbirthSeq << ")" << std::endl;
    }

    // ── Main polling loop ────────────────────────────────────────
    uint64_t dataSeq = 0;
    auto pollInterval = std::chrono::microseconds(static_cast<int64_t>(1'000'000.0 / dev.rateHz));

    std::cout << "[ModbusGW] Starting poll loop at " << dev.rateHz << " Hz ("
              << std::chrono::duration_cast<std::chrono::milliseconds>(pollInterval).count()
              << "ms interval)" << std::endl;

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
    std::cout << "\n[ModbusGW] Shutting down..." << std::endl;

    // Publish DDEATH (device death, bdSeq continues past NDEATH)
    {
        std::string deviceId = "modbus_dev_1";
        uint64_t ddeathSeq = bdSeq.next();
        std::string topic = buildTopic(mqtt.groupId, MessageType::DDEATH, mqtt.edgeNodeId, deviceId);
        std::string payload = buildDDeath(mqtt.edgeNodeId, mqtt.groupId, deviceId, ddeathSeq);
        mqttForwarder.publish(topic, payload);
        std::cout << "[ModbusGW] DDEATH published (seq=" << ddeathSeq << ")" << std::endl;
    }

    // Publish NDEATH — MUST use the same bdSeq as the LWT.
    {
        std::string topic = buildTopic(mqtt.groupId, MessageType::NDEATH, mqtt.edgeNodeId);
        std::string payload = buildNDeath(mqtt.edgeNodeId, mqtt.groupId, ndeathSeq);
        mqttForwarder.publish(topic, payload);
        std::cout << "[ModbusGW] NDEATH published (seq=" << ndeathSeq << ")" << std::endl;
    }

    // Disconnect MQTT
    mqttForwarder.disconnect();

    // Close Modbus
    modbus_close(modbusCtx);
    modbus_free(modbusCtx);

    std::cout << "[ModbusGW] Done." << std::endl;
    return 0;
}
