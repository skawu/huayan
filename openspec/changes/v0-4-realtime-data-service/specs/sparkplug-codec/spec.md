## ADDED Requirements

### Requirement: Sparkplug B topic parsing
The system SHALL parse Sparkplug B v1.0 topic strings into structured components.

#### Scenario: Parse NBIRTH topic
- **WHEN** topic "spBv1.0/MyGroup/MyEdge/MyDevice/NBIRTH" is parsed
- **THEN** namespace = "spBv1.0", groupId = "MyGroup", edgeId = "MyEdge", deviceId = "MyDevice", messageType = "NBIRTH"

#### Scenario: Parse DDATA metric topic
- **WHEN** topic "spBv1.0/MyGroup/MyEdge/MyDevice/DDATA/Temperature" is parsed
- **THEN** metricName = "Temperature"
- **AND** messageType = "DDATA"

### Requirement: Sparkplug B payload encoding
The system SHALL encode Sparkplug B payloads into protobuf bytes.

#### Scenario: Encode NBIRTH payload
- **WHEN** a NBIRTH payload is created with seq=1, bdSeq=0
- **THEN** the encoded protobuf bytes SHALL decode back to the same seq and bdSeq values

#### Scenario: Encode DDATA payload
- **WHEN** a DDATA payload is created with a metric name="Temperature", value=25.5, type=Double, timestamp=1234567890
- **THEN** the encoded protobuf SHALL contain the metric with correct name, value, type, and timestamp
- **AND** SHALL decode back to identical values

### Requirement: Sparkplug B payload decoding
The system SHALL decode Sparkplug B protobuf bytes into structured payload objects.

#### Scenario: Decode invalid bytes returns error
- **WHEN** invalid (non-protobuf) bytes are decoded
- **THEN** the system SHALL return an error or throw an exception
- **AND** SHALL NOT crash
