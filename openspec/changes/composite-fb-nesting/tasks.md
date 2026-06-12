## 1. Data Model Layer

- [x] 1.1 Add `InternalFBNetwork` struct with `FBChildInstance` (instanceName + typeName), `eventConnections` and `dataConnections` (`QVector<Connection>`), plus `toJson()`, `fromJson()`, `isValid()`, `operator==`
- [x] 1.2 Add `CompositeFBTypeDefinition` struct with `meta` (`FBTypeDefinition`) + `internalNetwork` (`InternalFBNetwork`), plus `toJson()`, `fromJson()`, `isValid()`
- [x] 1.3 Build verification: `cmake --build build` passes with 0 errors

## 2. CompositeFB Runtime

- [x] 2.1 Add `CompositeFB` class inheriting `FunctionBlock`, constructor accepting `CompositeFBTypeDefinition`, `m_definition` + `m_children` members
- [x] 2.2 Implement `CompositeFB::initialize()` — iterate internalNetwork.children, create child FB instances via FBTypeRegistry::create(), wire event+data connections
- [x] 2.3 Build verification: `cmake --build build` passes with 0 errors

## 3. FBTypeRegistry Integration

- [x] 3.1 Extend `FBTypeRegistry::registerType()` to accept `CompositeFBTypeDefinition` alongside basic factory function
- [x] 3.2 Implement `registry.compositeDefinitions()` and factory dispatch (return CompositeFB for composite types, BasicFunctionBlock for basic types)
- [x] 3.3 Build verification: `cmake --build build` passes with 0 errors

## 4. Serialization

- [x] 4.1 Add `Serializer::serializeCompositeFBTypeDefinitions()` / `deserializeCompositeFBTypeDefinitions()` methods with backward-compatible JSON format (`internalNetwork` field alongside standard FBTypeDefinition fields)
- [x] 4.2 Build verification: `cmake --build build` passes with 0 errors

## 5. Adapter Integration

- [x] 5.1 Extend `ProjectDocumentModelAdapter::fbTypesToJson()` to include Composite type definitions alongside Basic/SIFB types
- [x] 5.2 Extend `ProjectDocumentModelAdapter::fbTypesFromJson()` to reconstruct both Basic and Composite type definitions
- [x] 5.3 Build verification: `cmake --build build` passes with 0 errors

## 6. Tests

- [x] 6.1 Add `test_composite_fb_type.cpp` — CompositeFBTypeDefinition creation, toJson/fromJson roundtrip, isValid(), operator==, JSON backward compatibility
- [x] 6.2 Add `test_composite_fb_runtime.cpp` — CompositeFB child instance creation via initialize(), connection validation, port matching
- [x] 6.3 Add `test_composite_fb_registry.cpp` — register/create Composite type in FBTypeRegistry, dynamic_cast check, basic+composite coexistence
- [x] 6.4 Add `test_composite_fb_adapter.cpp` — adapter fbTypesToJson/fbTypesFromJson with Composite types
- [x] 6.5 Full verification: `cd build && ctest --output-on-failure` — all existing + new tests pass

## 7. Agent QA

- [x] 7.1 Register all new test files via `huayan_add_iec61499_test()` in `tests/iec61499/CMakeLists.txt`
- [x] 7.2 Run full test suite: `cmake --build build && cd build && ctest --output-on-failure`
