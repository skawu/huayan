## ADDED Requirements

### Requirement: FB type inheritance hierarchy documented

The system SHALL document the IEC 61499 function block (FB) type inheritance hierarchy in `src/iec61499/docs/fb-type-hierarchy.md`, covering the relationships between `BasicFunctionBlock`, `ServiceInterfaceFunctionBlock`, and `CompositeFunctionBlock`.

#### Scenario: Hierarchy document exists

- **WHEN** the file `src/iec61499/docs/fb-type-hierarchy.md` is created
- **THEN** it SHALL describe the inheritance relationships among `BasicFunctionBlock`, `ServiceInterfaceFunctionBlock`, and `CompositeFunctionBlock`

#### Scenario: Base class relationship documented

- **WHEN** reading the document
- **THEN** it SHALL specify which class is the base type and which classes inherit from it

#### Scenario: Composition constraints documented

- **WHEN** reading the document
- **THEN** it SHALL specify which FB types can contain other FB types (composition) and what constraints apply

#### Scenario: Registry relationship documented

- **WHEN** reading the document
- **THEN** it SHALL describe how `FBTypeRegistry` manages type registration and lookup

### Requirement: No code changes to existing FB types

The spec SHALL NOT require modifications to existing C++ headers or source files of `BasicFunctionBlock`, `ServiceInterfaceFunctionBlock`, `CompositeFunctionBlock`, or `FBTypeRegistry`.

#### Scenario: Document-only change

- **WHEN** the implementation is complete
- **THEN** the only new file SHALL be `src/iec61499/docs/fb-type-hierarchy.md`
- **THEN** no existing C++ files SHALL be modified

### Requirement: Examples included

The document SHALL include at least one example illustrating how the inheritance and composition rules apply to a concrete FB type scenario.

#### Scenario: Example present

- **WHEN** reading the document
- **THEN** it SHALL contain at least one concrete code or diagram example
