# batch-pipeline Specification

## Purpose
TBD - created by archiving change v0-1-1-0-supplement. Update Purpose after archive.
## Requirements
### Requirement: Five-stage batch execution model
The system SHALL define a five-stage batch execution model for AI Agent task scheduling: Task Queue Manager, Dependency Resolver, Parallel Executor, Result Collector, and Verification Aggregator. Stages SHALL execute sequentially, with internal parallelism controlled by configurable limits.
Rationale: Design decision §4 establishes the five-stage architecture for parallel task execution with dependency management.

#### Scenario: Task Queue Manager
- **WHEN** a batch execution request is received
- **THEN** the Task Queue Manager SHALL receive, validate, and order the input task list
- **THEN** it SHALL output a validated, ordered task list ready for dependency resolution

#### Scenario: Dependency Resolver
- **WHEN** tasks are submitted to the Dependency Resolver
- **THEN** it SHALL analyze inter-task dependencies and produce a Directed Acyclic Graph (DAG)
- **THEN** tasks with no dependencies SHALL be placed in the first parallel layer
- **WHEN** circular dependencies are detected
- **THEN** the resolver SHALL reject the batch with an error identifying the circular dependency

#### Scenario: Parallel Executor
- **WHEN** the DAG is ready
- **THEN** the Parallel Executor SHALL execute tasks by dependency layer, with all tasks in the same layer running concurrently
- **THEN** concurrency SHALL be bounded by a configurable `maxParallel` parameter
- **WHEN** a task in a layer fails
- **THEN** tasks in the same layer SHALL continue execution unaffected

#### Scenario: Result Collector
- **WHEN** all tasks complete execution
- **THEN** the Result Collector SHALL gather results from every task
- **THEN** each result SHALL include: taskId, status (success/failure/skipped), output, and duration

#### Scenario: Verification Aggregator
- **WHEN** all results are collected
- **THEN** the Verification Aggregator SHALL produce a final report: pass/fail/partial-pass status
- **THEN** the report SHALL be in JSON format with per-task status and aggregate summary

### Requirement: Dependency-driven execution with configurable concurrency
The system SHALL use a DAG-based dependency-driven execution model. Concurrency SHALL be configurable per batch via the `maxParallel` parameter.
Rationale: Design decision §4 selects DAG-based execution for maximum parallelism with dependency correctness.

#### Scenario: Default concurrency limit
- **WHEN** `maxParallel` is not explicitly configured
- **THEN** the system SHALL use a default of 5 concurrent tasks

#### Scenario: Concurrency adaptation
- **WHEN** the Agent configures `maxParallel` for a batch
- **THEN** the system SHALL respect the configured limit
- **WHEN** the task count exceeds `maxParallel`
- **THEN** the system SHALL queue excess tasks and execute them as slots become available

### Requirement: Task-level error isolation
The system SHALL isolate task failures at the task level. A single task failure SHALL NOT affect other tasks in the same dependency layer. Downstream tasks that depend on a failed task SHALL be skipped.
Rationale: Design decision §4 selects task-level isolation for partial-pass business scenarios.

#### Scenario: Failed task isolation
- **WHEN** a task fails execution
- **THEN** the failed task's status SHALL be recorded as "failed" with error details
- **THEN** all other tasks in the same layer SHALL continue execution

#### Scenario: Downstream task skip
- **WHEN** a task fails and other tasks depend on it
- **THEN** all downstream dependent tasks SHALL be marked "skipped" with the dependency failure reason
- **THEN** the final report SHALL indicate the dependency chain that caused the skip

### Requirement: Exponential backoff retry strategy
The system SHALL implement exponential backoff retry for transient failures. The retry strategy SHALL distinguish between retryable failures (tool timeout, network failure) and non-retryable failures (compile error, assertion failure).
Rationale: Design decision §4 defines the retry strategy matrix for different failure types.

#### Scenario: Tool timeout retry
- **WHEN** a task fails due to tool call timeout
- **THEN** the system SHALL retry up to 2 times with backoff: 1s, then 3s
- **WHEN** all retries fail
- **THEN** the task SHALL be marked "failed" with timeout error

#### Scenario: Network failure retry
- **WHEN** a task fails due to network or connection error
- **THEN** the system SHALL retry up to 3 times with backoff: 1s, 4s, then 9s
- **WHEN** all retries fail
- **THEN** the task SHALL be marked "failed" with network error

#### Scenario: Non-retryable failure
- **WHEN** a task fails due to compile/syntax error or assertion/validation failure
- **THEN** the system SHALL NOT retry
- **THEN** the task SHALL be immediately marked "failed" with the error details

### Requirement: Batch size limit
The system SHALL limit single batch execution to a maximum of 20 tasks. Batches exceeding this limit SHALL be split into multiple sub-batches.
Rationale: Risk mitigation §4 keeps DAG complexity manageable.

#### Scenario: Batch limit enforcement
- **WHEN** a batch request contains more than 20 tasks
- **THEN** the system SHALL reject the batch and advise splitting into sub-batches of at most 20 tasks each

### Requirement: Batch pipeline documentation
The system SHALL produce `docs/05-ai-project-os/batch-pipeline.md` documenting the five-stage execution model, DAG dependency resolution, parallel execution strategy, error handling and retry policies, and result aggregation format.

#### Scenario: Documentation coverage
- **WHEN** the batch pipeline documentation is delivered
- **THEN** it SHALL cover: five-stage architecture diagram with data flow, DAG dependency resolution with examples, parallel execution with configurable maxParallel, error handling and retry decision matrix, and result report JSON schema

