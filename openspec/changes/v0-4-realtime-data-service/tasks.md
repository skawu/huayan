## 1. Dependency: Paho MQTT C++ Integration

- [x] 1.1 Add `FetchContent` declaration for `paho.mqtt.cpp` v1.5.0+ to `cmake/Dependencies.cmake` with Paho C and C++ libraries
- [x] 1.2 Add linkage target `hy_messaging_mqtt` in `src/messaging/CMakeLists.txt` depending on Paho MQTT C++

## 2. Core: HyEmbeddedBus Topic Upgrade

- [x] 2.1 Add subscription map and topic matching to `HyEmbeddedBus`: `std::unordered_multimap<std::string, HyBusListener*>` for topic subscriptions
- [x] 2.2 Add `subscribe(const std::string& topic, HyBusListener* listener)` method — registers topic subscription
- [x] 2.3 Add `unsubscribe(const std::string& topic, HyBusListener* listener)` method — removes topic subscription
- [x] 2.4 Implement MQTT-style wildcard matching: `+` (single level) and `#` (multi level) in TopicMatcher utility
- [x] 2.5 Modify `publish(const HyBusMessage& msg)` to route messages by topic — subscribed listeners receive filtered messages, `addListener` listeners receive all
- [x] 2.6 Write unit tests for topic pub/sub + wildcard matching (spec: embedded-bus)

## 3. Core: Sparkplug B Topic Parser

- [x] 3.1 Implement `HySparkplugTopic` class with constructor taking topic string; parse into namespace/groupId/edgeId/deviceId/metricName components (spec: sparkplug-codec)
- [x] 3.2 Add validation: throw on invalid topic format; handle NBIRTH/NDEATH/DDATA/DBIRTH/DDEATH message types
- [x] 3.3 Write unit tests for Sparkplug B topic parsing — various valid and invalid formats

## 4. Core: Sparkplug B Payload Codec

- [x] 4.1 Add Sparkplug B protobuf definition (`.proto` file) with `Payload`, `Metric`, `Template` messages matching v1.0 spec
- [x] 4.2 Generate C++ protobuf headers via CMake `protobuf_generate()`; add protobuf dependency to `cmake/Dependencies.cmake`
- [x] 4.3 Implement `HySparkplugPayload` class: `encodeBirth()`/`decodeBirth()` for NBIRTH/DBIRTH, `encodeData()`/`decodeData()` for DDATA
- [x] 4.4 Encode/decode test: write round-trip tests for NBIRTH and DDATA payloads; verify invalid bytes return error (spec: sparkplug-codec)

## 5. Core: MQTT Client Interface

- [x] 5.1 Define `HyMqttClient` abstract interface in `src/messaging/mqtt/client/HyMqttClient.h`: `connect`/`disconnect`/`isConnected`/`publish`/`subscribe`/`setCallbacks` (spec: mqtt-client)
- [x] 5.2 Implement `HyMqttPahoClient` using Paho MQTT C++: connect with `MqttClientOptions` (broker URI, clientId), auto-reconnect with exponential backoff
- [x] 5.3 Implement publish (QoS 0/1) and subscribe with message callback; invoke registered `onMessage` callback on incoming messages
- [x] 5.4 Implement MQTT-to-embedded-bus bridge: incoming MQTT messages are published to `HyEmbeddedBus` on matching topics (spec: mqtt-client)
- [x] 5.5 Write unit tests: connect/disconnect flow, pub/sub round-trip (using mock broker or Paho test broker), auto-reconnect trigger

## 6. Core: Tag Service Implementation

- [x] 6.1 Implement `HyTagService` core: `registerTag`/`unregisterTag`/`hasTag`/`listTags`/`findTags` with tag metadata storage (spec: tag-service)
- [x] 6.2 Implement `updateTagValue(id, value, timestamp)` — update internal value map, notify `HyTagValueListener` instances, publish tag value message to embedded bus
- [x] 6.3 Implement embedded bus listener in `HyTagService`: subscribe to tag topic pattern, parse incoming messages, update tag values
- [x] 6.4 Write unit tests: tag registration, value update + listener notification, findTags pattern matching, bus message → tag update flow

## 7. Service: Tag REST API

- [x] 7.1 Create `services/hy-tag-service/main.cpp` entry point with Qt `QHttpServer` (or standalone httplib); accept config port from command line
- [x] 7.2 Implement `POST /api/v1/tags` — parse JSON body, register tag, return 201 with tag metadata
- [x] 7.3 Implement `GET /api/v1/tags` — return list of all registered tags (JSON array)
- [x] 7.4 Implement `GET /api/v1/tags/:id` — return single tag value (JSON with id, value, timestamp)
- [x] 7.5 Implement WebSocket endpoint `/api/v1/tags/stream` — push tag value updates as JSON messages to connected WebSocket clients

## 8. Integration: HyTagService ↔ HyEmbeddedBus Wiring

- [x] 8.1 Wire tag service bus listener: `HyTagService` subscribes to `tags/#` on `HyEmbeddedBus`; parse update messages and apply to tag store
- [x] 8.2 Wire tag value publish: `updateTagValue()` publishes to `tags/<tag-id>` on embedded bus; verify hy-tag-service REST API reflects changes

## 9. Agent QA: Build Verification

- [x] 9.1 Build verification: `cmake -B build -G Ninja && cmake --build build` — zero errors
- [x] 9.2 CTest verification: `ctest --output-on-failure` — all tests pass (existing + new)
- [x] 9.3 Encoding check: `python tools/ai-governance/check_text_encoding.py` — pass
