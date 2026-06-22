## ADDED Requirements

### Requirement: Tag registration
The tag service SHALL allow registering new tags with metadata.

#### Scenario: Register a tag
- **WHEN** tag "sensor.temp.001" is registered with type=Double, unit="°C", description="Temperature sensor 1"
- **THEN** `hasTag("sensor.temp.001")` returns true
- **AND** the tag metadata SHALL be retrievable

#### Scenario: Unregister a tag
- **WHEN** a tag is registered
- **AND** `unregisterTag("sensor.temp.001")` is called
- **THEN** `hasTag("sensor.temp.001")` returns false

### Requirement: Tag value update and notification
The tag service SHALL support updating tag values and notifying registered listeners.

#### Scenario: Update tag value notifies listeners
- **WHEN** `updateTagValue("sensor.temp.001", 30.5, timestamp)` is called
- **THEN** `value("sensor.temp.001")` returns 30.5
- **AND** all registered `HyTagValueListener` instances receive `onTagValueChanged` with the updated value

#### Scenario: Bus message triggers tag update
- **WHEN** a message with topic "tags/sensor.temp.001" and payload "value=25.0" arrives on the embedded bus
- **THEN** the tag's value is updated to 25.0
- **AND** tag value listeners are notified

### Requirement: Tag query API
The tag service SHALL support querying tags by name and pattern.

#### Scenario: List all tags
- **WHEN** 5 tags are registered
- **AND** `listTags()` is called
- **THEN** all 5 tag IDs are returned

#### Scenario: Find tags by pattern
- **WHEN** tags "sensor.temp.001", "sensor.temp.002", "sensor.pressure.001" are registered
- **AND** `findTags("sensor.temp.*")` is called
- **THEN** only "sensor.temp.001" and "sensor.temp.002" are returned

### Requirement: REST API for tag management
The tag service SHALL expose a REST API for tag registration, query, and value access.

#### Scenario: POST /api/v1/tags creates tag
- **WHEN** a POST request is sent to "/api/v1/tags" with body {"id":"sensor.temp.001","type":"Double","unit":"°C"}
- **THEN** response status is 201 Created
- **AND** response body contains the created tag metadata

#### Scenario: GET /api/v1/tags returns tag list
- **WHEN** tags are registered
- **AND** GET request is sent to "/api/v1/tags"
- **THEN** response status is 200 OK
- **AND** response body contains a list of all registered tags

#### Scenario: WebSocket /api/v1/tags/stream pushes value updates
- **WHEN** a WebSocket connection is established to "/api/v1/tags/stream"
- **AND** a tag value is updated
- **THEN** the WebSocket receives a JSON message with the updated tag ID and value
