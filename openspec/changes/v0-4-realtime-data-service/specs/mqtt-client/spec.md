## ADDED Requirements

### Requirement: MQTT 5.0 connection management
The MQTT client SHALL support connect, disconnect, and auto-reconnect to an MQTT broker.

#### Scenario: Connect to broker
- **WHEN** the client connects to broker at "tcp://localhost:1883" with clientId "huayan-runtime"
- **THEN** `isConnected()` returns true
- **AND** the client appears in the broker's connected clients list

#### Scenario: Disconnect from broker
- **WHEN** the client is connected
- **AND** `disconnect()` is called
- **THEN** `isConnected()` returns false
- **AND** the broker SHALL receive a DISCONNECT packet

#### Scenario: Auto-reconnect on connection loss
- **WHEN** the client is connected with auto-reconnect enabled
- **AND** the broker becomes unreachable
- **THEN** the client SHALL attempt to reconnect with exponential backoff
- **AND** `onConnectionLost` callback SHALL be invoked during disconnection
- **AND** `onConnected` callback SHALL be invoked after successful reconnection

### Requirement: MQTT publish and subscribe
The MQTT client SHALL support publishing and subscribing to topics with configurable QoS.

#### Scenario: Publish message
- **WHEN** a message "hello" is published to topic "test/hello" with QoS=1
- **THEN** the broker receives the message on topic "test/hello"

#### Scenario: Subscribe and receive
- **WHEN** the client subscribes to topic "test/#" with callback
- **AND** a message "world" is published to "test/world"
- **THEN** the registered callback is invoked with topic="test/world" and payload="world"

### Requirement: MQTT-to-embedded-bus bridge
The MQTT client SHALL bridge incoming MQTT messages to the embedded bus for internal routing.

#### Scenario: Incoming MQTT message routed to embedded bus
- **WHEN** the client receives an MQTT message on topic "sensors/temp" with value "30.5"
- **THEN** the embedded bus SHALL publish an internal message on topic "sensors/temp"
- **AND** any HyBusListener subscribed to "sensors/temp" SHALL receive it
