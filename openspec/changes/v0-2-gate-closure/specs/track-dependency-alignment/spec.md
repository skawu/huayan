## ADDED Requirements

### Requirement: V0.2.0.0 dependency matrix reviewed

The system SHALL review the parallel-track dependency matrix in `docs/02-roadmap/v0.2.0.0-roadmap.md` and verify that all inter-track dependency declarations are consistent with the actual V0.3.x and V0.4.x roadmap documents.

#### Scenario: Dependencies cross-referenced

- **WHEN** comparing `docs/02-roadmap/v0.2.0.0-roadmap.md` with `docs/02-roadmap/v1.0.0.0-roadmap.md`
- **THEN** any dependency declared from V0.2.0.0 to a later version SHALL be confirmed to exist in the later version's roadmap
- **THEN** any dependency declared from a later version back to V0.2.0.0 SHALL be confirmed to exist in V0.2.0.0's roadmap

### Requirement: V0.4.0.0 dependency on #19 confirmed

The document SHALL verify that V0.4.0.0 (微服务系列) depends on the CTest baseline checkpoint (#19), and that this dependency is correctly declared in both V0.2.0.0 and V0.4.0.0 roadmap documents.

#### Scenario: CTest baseline dependency declared

- **WHEN** reading V0.4.0.0 roadmap section
- **THEN** it SHALL reference checkpoint #19 (CTest baseline) as a prerequisite
- **AND** the V0.2.0.0 roadmap SHALL list #19 as a prerequisite of V0.4.0.0

### Requirement: Discrepancies documented

If any discrepancies between dependency declarations are found, they SHALL be documented in a `DEPENDENCY_ALIGNMENT_NOTES.md` file or inline in the roadmap document.

#### Scenario: Discrepancy found and documented

- **WHEN** a dependency declaration inconsistency is found
- **THEN** it SHALL be documented with the specific inconsistency, the current state in each document, and a suggested fix
