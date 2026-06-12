# composite-fb Specification

## Purpose
TBD - created by archiving change composite-fb-nesting. Update Purpose after archive.
## Requirements
### Requirement: CompositeFBTypeDefinition data model
The system SHALL provide a `CompositeFBTypeDefinition` data structure that extends `FBTypeDefinition` with an internal FB network topology.

The `InternalFBNetwork` SHALL contain:
- `children`: list of child FB instances (instanceName + typeName referencing registered FBTypeDefinition)
- `eventConnections`: list of event connections between child FB instances
- `dataConnections`: list of data connections between child FB instances

Each `CompositeFBTypeDefinition` SHALL include:
- `meta`: the inherited FBTypeDefinition (typeName + event/data port definitions)
- `internalNetwork`: the InternalFBNetwork topology

#### Scenario: Create valid CompositeFBTypeDefinition
- **WHEN** creating a CompositeFBTypeDefinition with typeName "MotorControl" with 2 event inputs (START, STOP) and 1 event output (DONE), and an InternalFBNetwork with 2 child FBs
- **THEN** the type SHALL be valid (isValid() returns true)
- **AND** toJson() SHALL produce a QJsonObject containing both meta fields and internalNetwork

#### Scenario: Invalid CompositeFBTypeDefinition
- **WHEN** creating a CompositeFBTypeDefinition with an empty typeName
- **THEN** isValid() SHALL return false

#### Scenario: CompositeFBTypeDefinition JSON roundtrip
- **WHEN** serializing a CompositeFBTypeDefinition via toJson() and deserializing via fromJson()
- **THEN** the result SHALL equal the original (operator== returns true)

### Requirement: InternalFBNetwork connection validation
The system SHALL validate that connections in InternalFBNetwork reference child instances that exist.

An event connection SHALL specify:
- `sourceInstance`: child instance name
- `sourcePort`: event output name on the source FB
- `targetInstance`: child instance name
- `targetPort`: event input name on the target FB

A data connection SHALL specify the same fields with data ports.

#### Scenario: Valid connections pass validation
- **WHEN** creating an InternalFBNetwork with 2 children ("fb1" of type "AIBlock", "fb2" of type "AOBlock") and a connection from fb1.DO1 to fb2.DI1
- **THEN** isValid() SHALL return true

#### Scenario: Invalid connection to missing child
- **WHEN** creating an InternalFBNetwork with a connection referencing a child instance name that does not exist in the children list
- **THEN** isValid() SHALL return false

### Requirement: CompositeFB runtime class
The system SHALL provide a `CompositeFB` runtime class that inherits from `FunctionBlock`.

`CompositeFB` SHALL:
- Accept a `CompositeFBTypeDefinition` in its constructor
- Implement `initialize()` to create child FB instances and wire internal connections
- Hold a vector of child `FunctionBlock*` instances

#### Scenario: CompositeFB creates child instances
- **WHEN** creating a CompositeFB with a type definition that has 2 children ("fb1" of type "AIBlock", "fb2" of type "AOBlock")
- **AND** calling initialize()
- **THEN** the CompositeFB SHALL have 2 child FunctionBlock instances
- **AND** each child SHALL have the correct type

#### Scenario: CompositeFB ports match definition
- **WHEN** creating a CompositeFB from a valid CompositeFBTypeDefinition
- **THEN** the CompositeFB's eventInputs/eventOutputs/dataInputs/dataOutputs SHALL match the definition's meta ports

### Requirement: CompositeFB serialization
The system SHALL serialize and deserialize CompositeFB type definitions as JSON.

`Serializer` SHALL add methods:
- `serializeCompositeFBTypeDefinitions(QVector<CompositeFBTypeDefinition>)` → QJsonArray
- `deserializeCompositeFBTypeDefinitions(QJsonArray)` → QVector<CompositeFBTypeDefinition>

The JSON format SHALL be backward-compatible with existing FBTypeDefinition JSON, with an additional `internalNetwork` object.

#### Scenario: CompositeFB type definition serialization
- **WHEN** serializing a CompositeFBTypeDefinition via Serializer::serializeCompositeFBTypeDefinitions()
- **THEN** the JSON output SHALL contain both standard FBTypeDefinition fields (typeName, eventInputs, eventOutputs, dataInputs, dataOutputs) AND an internalNetwork field

#### Scenario: CompositeFB type definition deserialization
- **WHEN** deserializing the JSON output back via Serializer::deserializeCompositeFBTypeDefinitions()
- **THEN** the result SHALL equal the original

### Requirement: FBTypeRegistry Composite support
The system SHALL support Composite FB type registration and creation in FBTypeRegistry.

The FBTypeRegistry SHALL:
- Accept registration of CompositeFBTypeDefinition types
- Create CompositeFB instances via create() (polymorphic dispatch based on whether the type is Composite or Basic)
- The factory function pattern SHALL remain generic (std::function<FunctionBlock*()>)

#### Scenario: Register and create Composite type
- **WHEN** registering a CompositeFBTypeDefinition "MotorControl" in FBTypeRegistry
- **AND** calling create("MotorControl")
- **THEN** the result SHALL be a non-null FunctionBlock*
- **AND** dynamic_cast to CompositeFB SHALL succeed

### Requirement: Adapter Composite branch
`ProjectDocumentModelAdapter` SHALL support CompositeFB type definitions in its fbTypesToJson/fbTypesFromJson methods.

- `fbTypesToJson()` SHALL include Composite type definitions alongside Basic/SIFB types
- `fbTypesFromJson()` SHALL reconstruct both Basic and Composite type definitions

#### Scenario: Adapter Composite roundtrip
- **WHEN** serializing a registry containing both Basic and Composite types via fbTypesToJson()
- **AND** deserializing via fbTypesFromJson()
- **THEN** both Basic and Composite types SHALL be preserved

