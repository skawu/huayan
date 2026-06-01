# Huayan Product Definition

> Status: scoped-reference
> Language: EN
> Last updated: 2026-06-01
> Pair: docs/01-product/product-definition.md

## Project Definition

Huayan is a **model-driven industrial application platform**, not a traditional SCADA / HMI platform.

SCADA / HMI is only one form of runtime visualization and monitoring interaction in Huayan, not the project boundary itself.

## Target Users

| User role | Description |
|---|---|
| Industrial application developer | Builds industrial monitoring applications using Huayan models and component libraries |
| Automation engineer | Configures data sources, defines data flow and event flow, debugs runtime |
| Project delivery personnel | Rapidly delivers engineering projects based on industry templates |
| Field commissioning engineer | Deploys Runtime on site, connects devices, verifies data links |
| Industry template developer | Creates reusable industry application templates for coal, power, water, etc. |
| Platform extension developer | Extends protocol adapters, custom components, service plugins |

## Core Values

- **Engineering model driven**: ProjectDocument, DataFlow, EventFlow, ProtocolAdapter form a unified model. Designer and Runtime share the same fact source.
- **Runtime First**: Runtime is the product core. Designer serves Runtime, not an isolated demo tool.
- **Local first**: Engineering files stored locally, no cloud dependency, suitable for edge and field deployment.
- **Cross-platform**: Based on Qt 6 / QML, supports Windows and Linux, extensible to ARM64.
- **Industry application reusability**: Scenario templates for coal, power, water and more are reusable, avoiding starting from scratch.
- **Protocol adapter extensibility**: Access Modbus, MQTT, OPC UA and other protocols through the IProtocolAdapter interface.
- **Verifiable and deliverable**: Every Issue is verifiable, every PR has a gate, every release is rollbackable.

## First Core Usage Path

```text
Create engineering model → Define data sources and tags → Establish DataFlow / EventFlow → Runtime loads → Industry scenario validation
```

1. Create a project in Designer, define pages and component layouts.
2. Configure data sources (Static / Mock / Modbus TCP), define tag mappings.
3. Establish DataFlow: tag → BindingModel → UI property.
4. Establish EventFlow: UI signal → ActionModel → tag write.
5. Runtime loads the project, connects data sources, drives UI in real time.
6. Validate link integrity through industry scenario validation.

## Out of Scope

- Not a traditional Web SCADA replacement (Huayan is a local-first model-driven platform, not a browser SCADA).
- Not a cloud platform (no cloud dependency, no online requirement).
- Not a pure visual editor (Designer serves the Runtime model, not a standalone drawing tool).
- Not a comprehensive all-protocol platform (protocol adapters are extended on demand, not aiming to support all industrial protocols).

## Related Issues

- #247: Product architecture baseline.
- #259: Business architecture and model-driven mainline.
- #260: Technical architecture and component directory.
