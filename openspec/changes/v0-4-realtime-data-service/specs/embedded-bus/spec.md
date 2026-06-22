## ADDED Requirements

### Requirement: Topic-based publish/subscribe
The embedded bus SHALL support topic-based message routing in addition to the existing broadcast mode.

#### Scenario: Publish message to a topic
- **WHEN** a message is published with topic "sensors/temperature"
- **THEN** only listeners subscribed to "sensors/temperature" or a matching wildcard pattern receive the message
- **AND** listeners registered via `addListener` (broadcast mode) SHALL also receive the message

#### Scenario: Subscribe to exact topic
- **WHEN** a listener subscribes to "sensors/temperature"
- **AND** a message is published to "sensors/temperature"
- **THEN** the subscribed listener receives the message

#### Scenario: Unsubscribe from topic
- **WHEN** a listener subscribes to "sensors/temperature"
- **AND** later unsubscribes
- **AND** a message is published to "sensors/temperature"
- **THEN** the unsubscribed listener does NOT receive the message

### Requirement: Wildcard topic matching
The bus SHALL support MQTT-style wildcards: `+` (single level) and `#` (multi level).

#### Scenario: Single-level wildcard match
- **WHEN** a listener subscribes to "sensors/+/temperature"
- **AND** a message is published to "sensors/device1/temperature"
- **THEN** the subscribed listener receives the message

#### Scenario: Multi-level wildcard match
- **WHEN** a listener subscribes to "sensors/#"
- **AND** a message is published to "sensors/device1/temperature/celsius"
- **THEN** the subscribed listener receives the message

### Requirement: Topic filtering for broadcast listeners
Listeners registered via `addListener` without topic subscription SHALL receive all messages regardless of topic.

#### Scenario: Broadcast listener receives all
- **WHEN** a listener is registered via `addListener`
- **AND** messages are published to topics "a", "b", "c"
- **THEN** the broadcast listener receives all three messages
