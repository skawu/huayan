# codegraph-index Specification

## Purpose
TBD - created by archiving change v0-1-1-0-supplement. Update Purpose after archive.
## Requirements
### Requirement: Three-stage code query pipeline
The system SHALL provide a three-stage code query pipeline for AI Agent codebase navigation: AST-based file search (Stage 1), symbol-level lookup (Stage 2), and cross-reference navigation (Stage 3). Each stage SHALL be independently invocable and SHALL output structured results that feed into subsequent stages.
Rationale: Design decision §1 defines the layered query architecture where each stage scopes results for the next, avoiding one-shot over-querying.

#### Scenario: Stage 1 AST-based file search
- **WHEN** the Agent issues an AST grep query with a pattern and language filter
- **THEN** the system SHALL return matching file paths and code snippets from `ast_grep_search`
- **THEN** the result SHALL include the total hit count for Agent to decide whether to refine or proceed

#### Scenario: Stage 2 symbol-level lookup
- **WHEN** the Agent issues a symbol query with scope (document/workspace) and optional limit
- **THEN** the system SHALL return symbol names, types, and locations (file:line:column) via `lsp_symbols`
- **THEN** the result SHALL be filterable by the file paths returned from Stage 1

#### Scenario: Stage 3 cross-reference navigation
- **WHEN** the Agent provides a symbol position (filePath, line, character)
- **THEN** the system SHALL return all reference locations with call chain context via `lsp_find_references`
- **THEN** the result SHALL include the declaration site as well as all usage sites

#### Scenario: Agent-driven stage selection
- **WHEN** the Agent already knows the target symbol name
- **THEN** the Agent SHALL skip Stage 1 and directly invoke Stage 2 or Stage 3
- **THEN** the pipeline SHALL not enforce a fixed query order

### Requirement: Unified result aggregation
The system SHALL aggregate multi-stage query results into a unified metadata-enhanced result object. Each stage result SHALL carry stage number, timestamp, and total hit count metadata.
Rationale: Design decision §1 specifies "tool native + unified metadata" for accuracy with aggregation capability.

#### Scenario: Result aggregation across stages
- **WHEN** the Agent completes a multi-stage query
- **THEN** the system SHALL produce an aggregated result object containing the output of each executed stage with its metadata
- **THEN** the Agent SHALL use the aggregated result to make informed decisions about next steps

### Requirement: Skill file exposure
The system SHALL expose the code query pipeline through a `.opencode/skills/codegraph/SKILL.md` skill file, defining the following operations: `pre_search`, `find_symbols`, `trace_references`, and `codegraph_query`.
Rationale: Design decision §1 defines the skill file as the Agent-facing interface to the pipeline.

#### Scenario: pre_search operation
- **WHEN** the Agent calls `pre_search` with pattern, lang, and paths parameters
- **THEN** the system SHALL execute an AST grep search and return matching file paths and code snippets

#### Scenario: find_symbols operation
- **WHEN** the Agent calls `find_symbols` with query, scope, and limit parameters
- **THEN** the system SHALL execute an LSP symbol lookup and return symbol name, type, and location

#### Scenario: trace_references operation
- **WHEN** the Agent calls `trace_references` with filePath, line, and character parameters
- **THEN** the system SHALL execute an LSP reference lookup and return all reference locations

#### Scenario: codegraph_query combined operation
- **WHEN** the Agent calls `codegraph_query` with a natural language query and a stage selection mask (1/2/3/12/123)
- **THEN** the system SHALL parse the query, invoke the selected stages in dependency order, and return aggregated results

### Requirement: Cross-file context on demand
The system SHALL support on-demand cross-file context expansion, including include graph traversal, but SHALL NOT execute it by default.
Rationale: Design decision §1 specifies "on-demand" for include graph to avoid deep queries by default.

#### Scenario: On-demand include graph
- **WHEN** the Agent explicitly requests cross-file context for a given source file
- **THEN** the system SHALL resolve and return the file's include/import graph
- **WHEN** the Agent does not request cross-file context
- **THEN** the system SHALL NOT execute include graph traversal

### Requirement: CodeGraph skill documentation
The system SHALL produce `docs/05-ai-project-os/codegraph-index.md` documenting the three-stage pipeline architecture, operation reference, and usage examples for AI Workers.

#### Scenario: Documentation coverage
- **WHEN** the codegraph-index capability is delivered
- **THEN** the documentation SHALL cover: pipeline architecture diagram, each operation's parameters and return format, and at least one complete query example per stage combination

