## ADDED Requirements

### Requirement: IModelValidator interface defined

The system SHALL define an `IModelValidator` abstract interface in `src/common/core/validation/IModelValidator.h` that declares a pure virtual `validate` method. The interface SHALL be independent of any concrete model type.

#### Scenario: Interface header created

- **WHEN** the file `src/common/core/validation/IModelValidator.h` is created
- **THEN** it SHALL declare a class `IModelValidator` with a pure virtual method `validate`
- **THEN** the `validate` method SHALL accept a model parameter and return a validation result collection
- **THEN** the interface SHALL NOT include any model-specific types (e.g., `ProjectModel`)

### Requirement: ProjectValidator implements IModelValidator

The existing `ProjectValidator` SHALL implement the `IModelValidator` interface, keeping its existing 7 validation rules unchanged.

#### Scenario: ProjectValidator inherits IModelValidator

- **WHEN** reading `src/common/core/validation/ProjectValidator.h`
- **THEN** `ProjectValidator` SHALL publicly inherit from `IModelValidator`
- **THEN** `ProjectValidator` SHALL implement the `validate` method declared in the interface
- **THEN** the 7 existing validation rules SHALL remain unchanged in logic

### Requirement: No logic changes to validation rules

The abstraction SHALL NOT modify or restructure the 7 validation rules currently implemented in `ProjectValidator`.

#### Scenario: Existing tests still pass

- **WHEN** existing validation tests are run
- **THEN** all tests that passed before the change SHALL continue to pass

### Requirement: Minimal include impact

The abstraction SHALL minimize disruption to existing include paths and forward declarations.

#### Scenario: Compatible includes

- **WHEN** any existing code includes `ProjectValidator.h`
- **THEN** it SHALL continue to compile without modification
