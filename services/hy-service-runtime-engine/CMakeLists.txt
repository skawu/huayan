add_executable(hy-service-runtime-engine
    src/main.cpp
    src/schema_wiring.cpp
    src/RuntimeServiceImpl.cpp
    # #2836 片 b1：应用层端口（IEngineService + IRuleService）的显式适配实现
    src/RuntimePortService.cpp
    # #1437：独立 RuntimePackage admission / environment / activation consumer
    src/RuntimePackageAdmission.cpp
    src/RuntimePackageIntegrity.cpp
    src/EnvironmentBindingResolver.cpp
    src/EnvironmentBindingStore.cpp
    src/RuntimeActivation.cpp
    src/RuntimePackageStore.cpp
    src/RuntimePackageLifecycle.cpp
    src/RuntimeRootOperationLock.cpp
    src/RuntimeRootOperationLock.h
    src/RuntimePackageOperatorCli.cpp
    src/RuntimeS0ExecutionPlan.cpp
    ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp
)
target_include_directories(hy-service-runtime-engine PRIVATE src
    ${CMAKE_SOURCE_DIR}/src/domain/include
    ${CMAKE_SOURCE_DIR}/src/application/include)
target_compile_features(hy-service-runtime-engine PRIVATE cxx_std_20)
target_link_libraries(hy-service-runtime-engine PRIVATE hy_foundation hy_infrastructure)
if(WIN32)
    # CommandLineToArgvW is implemented by Shell32. The operator uses the
    # Unicode Windows command line so non-ASCII site-local paths survive the
    # Qt QProcess -> Qt-free RuntimePackage boundary.
    target_link_libraries(hy-service-runtime-engine PRIVATE shell32)
endif()
install(TARGETS hy-service-runtime-engine RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/config/default.json")
    install(FILES config/default.json DESTINATION ${CMAKE_INSTALL_SYSCONFDIR}/huayan/hy-service-runtime-engine)
endif()
if(HUAYAN_BUILD_TESTS)
  add_executable(test_runtime_engine_domain tests/unit/test_RuntimeEngineDomain.cpp)
  target_include_directories(test_runtime_engine_domain PRIVATE ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_runtime_engine_domain PRIVATE cxx_std_20)
  add_test(NAME test_runtime_engine_domain COMMAND test_runtime_engine_domain)
  add_executable(test_runtime_engine_service tests/unit/test_RuntimeEngineService.cpp)
  target_include_directories(test_runtime_engine_service PRIVATE src ${CMAKE_SOURCE_DIR}/src/domain/include)
  target_compile_features(test_runtime_engine_service PRIVATE cxx_std_20)
  add_test(NAME test_runtime_engine_service COMMAND test_runtime_engine_service)

  # #2836 片 b1 — 应用层端口（IEngineService + IRuleService）适配器
  add_executable(test_runtime_port_service
      tests/unit/test_RuntimePortService.cpp
      src/RuntimePortService.cpp)
  target_include_directories(test_runtime_port_service PRIVATE src
      ${CMAKE_SOURCE_DIR}/src/domain/include
      ${CMAKE_SOURCE_DIR}/src/application/include)
  target_compile_features(test_runtime_port_service PRIVATE cxx_std_20)
  add_test(NAME test_runtime_port_service COMMAND test_runtime_port_service)

  # S0 Human-approved per-root single writer: OS-native lock contention,
  # cross-process refusal, canonical aliases, owner exit and safe re-acquisition.
  # This deterministic test needs no Qt, MQTT broker or hardware.
  add_executable(test_runtime_root_operation_lock
      tests/unit/test_RuntimeRootOperationLock.cpp
      src/RuntimeRootOperationLock.cpp)
  target_include_directories(test_runtime_root_operation_lock PRIVATE src)
  target_compile_features(test_runtime_root_operation_lock PRIVATE cxx_std_20)
  if(WIN32)
      # Unicode child probe uses CommandLineToArgvW like production CLI.
      target_link_libraries(test_runtime_root_operation_lock PRIVATE shell32)
  endif()
  add_test(NAME test_runtime_root_operation_lock
           COMMAND test_runtime_root_operation_lock)

  # #1437 — RuntimePackage independent admission: real bytes, SHA-256 and
  # deterministic fail-closed negatives; no Qt/QML/network dependency.
  add_executable(test_runtime_package_admission
      tests/unit/test_RuntimePackageAdmission.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp)
  target_include_directories(test_runtime_package_admission PRIVATE src)
  target_link_libraries(test_runtime_package_admission PRIVATE hy_foundation)
  target_compile_features(test_runtime_package_admission PRIVATE cxx_std_20)
  add_test(NAME test_runtime_package_admission COMMAND test_runtime_package_admission)

  # #1437 / #1402 — installed dependency + Adapter capability exact-match.
  add_executable(test_runtime_package_admission_target
      tests/unit/test_RuntimePackageAdmissionTarget.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp)
  target_include_directories(test_runtime_package_admission_target PRIVATE src)
  target_link_libraries(test_runtime_package_admission_target PRIVATE hy_foundation)
  target_compile_features(test_runtime_package_admission_target PRIVATE cxx_std_20)
  add_test(NAME test_runtime_package_admission_target COMMAND test_runtime_package_admission_target)

  # V0.1 S0 — verify the *shipped* immutable Reference Pump fixture can be
  # independently admitted and projected into one site-bound read-only plan.
  # No Qt/QML or broker connection is required for this deterministic gate.
  add_executable(test_runtime_s0_execution_plan
      tests/unit/test_RuntimeS0ExecutionPlan.cpp
      src/RuntimeS0ExecutionPlan.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp
      src/EnvironmentBindingResolver.cpp)
  target_include_directories(test_runtime_s0_execution_plan PRIVATE src)
  target_link_libraries(test_runtime_s0_execution_plan PRIVATE hy_foundation)
  target_compile_features(test_runtime_s0_execution_plan PRIVATE cxx_std_20)
  target_compile_definitions(test_runtime_s0_execution_plan PRIVATE
      HUAYAN_S0_REFERENCE_PACKAGE_DIR="${CMAKE_SOURCE_DIR}/apps/runtime/trialbundle/reference-pump")
  add_test(NAME test_runtime_s0_execution_plan COMMAND test_runtime_s0_execution_plan)

  # #1437 / #1404 — explicit Local Runtime EnvironmentBindingSet resolution.
  add_executable(test_environment_binding_resolver
      tests/unit/test_EnvironmentBindingResolver.cpp
      src/EnvironmentBindingResolver.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp)
  target_include_directories(test_environment_binding_resolver PRIVATE src)
  target_link_libraries(test_environment_binding_resolver PRIVATE hy_foundation)
  target_compile_features(test_environment_binding_resolver PRIVATE cxx_std_20)
  add_test(NAME test_environment_binding_resolver COMMAND test_environment_binding_resolver)

  # #1437 / #1404 — Local Runtime binding-set persistence with exact revision
  # conflict control and the repository's canonical physical commit primitive.
  add_executable(test_environment_binding_store
      tests/unit/test_EnvironmentBindingStore.cpp
      src/EnvironmentBindingStore.cpp
      src/EnvironmentBindingResolver.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp
      ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp)
  target_include_directories(test_environment_binding_store PRIVATE src
      ${CMAKE_SOURCE_DIR}/src/infrastructure/include)
  target_link_libraries(test_environment_binding_store PRIVATE hy_foundation hy_infrastructure)
  target_compile_features(test_environment_binding_store PRIVATE cxx_std_20)
  add_test(NAME test_environment_binding_store COMMAND test_environment_binding_store)

  # #1437 / #1403 — CandidateReadyInactive + durable activation commit / recovery / rollback.
  # Reuses the repository's unique PhysicalFileCommit fault seams so P6/P7 prove
  # actual physical commit semantics rather than an activation-local simulation.
  add_executable(test_runtime_activation
      tests/unit/test_RuntimeActivation.cpp
      src/RuntimeActivation.cpp
      ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp)
  target_include_directories(test_runtime_activation PRIVATE src)
  target_link_libraries(test_runtime_activation PRIVATE hy_foundation hy_infrastructure)
  target_compile_features(test_runtime_activation PRIVATE cxx_std_20)
  add_test(NAME test_runtime_activation COMMAND test_runtime_activation)

  # #1437 P1/P2/P3/P8/P9 + #1404 environment lifecycle proof.
  add_executable(test_runtime_package_lifecycle
      tests/unit/test_RuntimePackageLifecycle.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp
      src/EnvironmentBindingResolver.cpp
      src/EnvironmentBindingStore.cpp
      src/RuntimeActivation.cpp
      src/RuntimePackageStore.cpp
      src/RuntimePackageLifecycle.cpp
      ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp)
  target_include_directories(test_runtime_package_lifecycle PRIVATE src)
  target_link_libraries(test_runtime_package_lifecycle PRIVATE hy_foundation hy_infrastructure)
  target_compile_features(test_runtime_package_lifecycle PRIVATE cxx_std_20)
  add_test(NAME test_runtime_package_lifecycle COMMAND test_runtime_package_lifecycle)

  # #1437 / #1404 / V0.1 S0 — operator configures broker once; subsequent
  # activation/restart resolves the Runtime-owned profile store without a path.
  add_executable(test_runtime_stored_environment_lifecycle
      tests/unit/test_RuntimeStoredEnvironmentLifecycle.cpp
      src/RuntimePackageAdmission.cpp
      src/RuntimePackageIntegrity.cpp
      src/EnvironmentBindingResolver.cpp
      src/EnvironmentBindingStore.cpp
      src/RuntimeActivation.cpp
      src/RuntimePackageStore.cpp
      src/RuntimePackageLifecycle.cpp
      ${CMAKE_SOURCE_DIR}/src/infrastructure/src/storage/PhysicalFileCommit.cpp)
  target_include_directories(test_runtime_stored_environment_lifecycle PRIVATE src)
  target_link_libraries(test_runtime_stored_environment_lifecycle PRIVATE hy_foundation hy_infrastructure)
  target_compile_features(test_runtime_stored_environment_lifecycle PRIVATE cxx_std_20)
  add_test(NAME test_runtime_stored_environment_lifecycle COMMAND test_runtime_stored_environment_lifecycle)
endif()

# ── schema 接线自检（T6-4）─────────────────────────────
if(HUAYAN_BUILD_TESTS)
    add_executable(test_runtime_engine_schema_wiring
        tests/unit/test_schema_wiring.cpp
        src/schema_wiring.cpp
    )
    target_include_directories(test_runtime_engine_schema_wiring PRIVATE src)
    target_link_libraries(test_runtime_engine_schema_wiring PRIVATE
        hy_foundation
    )
    target_compile_features(test_runtime_engine_schema_wiring PRIVATE cxx_std_20)
    target_compile_definitions(test_runtime_engine_schema_wiring PRIVATE
        SCHEMA_DIR="${CMAKE_SOURCE_DIR}/schemas")
    add_test(NAME test_runtime_engine_schema_wiring
        COMMAND test_runtime_engine_schema_wiring
    )
endif()
