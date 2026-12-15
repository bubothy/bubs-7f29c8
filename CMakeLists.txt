cmake_minimum_required(VERSION 3.25)
project(RCCService VERSION 0.5.20 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
include(FetchContent)
include(cmake/LuauRevision.cmake)
include(cmake/JoltRevision.cmake)
set(LUAU_BUILD_CLI OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(LUAU_BUILD_WEB OFF CACHE BOOL "" FORCE)
FetchContent_Declare(luau GIT_REPOSITORY https://github.com/luau-lang/luau.git GIT_TAG ${RCC_LUAU_REVISION})
FetchContent_MakeAvailable(luau)
# Build only dependencies reachable from RCC targets.
set_property(DIRECTORY "${luau_SOURCE_DIR}" PROPERTY EXCLUDE_FROM_ALL TRUE)
add_executable(rccservice server/main.cpp)
add_library(rcc_runtime STATIC server/runtime.cpp)
target_link_libraries(rcc_runtime PRIVATE Luau.Compiler Luau.VM)
target_link_libraries(rccservice PRIVATE rcc_runtime)
enable_testing()
add_test(NAME version COMMAND rccservice --version)
set_tests_properties(version PROPERTIES PASS_REGULAR_EXPRESSION "0.5.20-alpha")
add_test(NAME self_test COMMAND rccservice --self-test)
set_tests_properties(self_test PROPERTIES TIMEOUT 10)

add_test(NAME config_valid COMMAND rccservice --check-config --memory-mib 8 --interrupt-budget 200)
set_tests_properties(config_valid PROPERTIES PASS_REGULAR_EXPRESSION "memory_bytes=8388608 interrupt_budget=200" TIMEOUT 10)
add_test(NAME config_invalid COMMAND rccservice --check-config --memory-mib 0)
add_test(NAME config_duplicate COMMAND rccservice --check-config --interrupt-budget 20 --interrupt-budget 30)
add_test(NAME config_overflow COMMAND rccservice --check-config --memory-mib 999999999999999999999)
set_tests_properties(config_invalid config_duplicate config_overflow PROPERTIES WILL_FAIL TRUE TIMEOUT 10)

install(TARGETS rccservice RUNTIME DESTINATION bin)
install(FILES README.md SECURITY.md DESTINATION .)
install(FILES "${luau_SOURCE_DIR}/LICENSE.txt" DESTINATION licenses RENAME Luau-LICENSE.txt)
file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/version.txt" "RCCService ${PROJECT_VERSION}-alpha\n")
install(FILES "${CMAKE_CURRENT_BINARY_DIR}/version.txt" DESTINATION .)

add_test(NAME config_min COMMAND rccservice --check-config --memory-mib 2 --interrupt-budget 10)
add_test(NAME config_max COMMAND rccservice --check-config --memory-mib 64 --interrupt-budget 10000)
add_test(NAME config_missing COMMAND rccservice --check-config --memory-mib)
add_test(NAME config_unknown COMMAND rccservice --check-config --unknown 1)
add_test(NAME config_negative COMMAND rccservice --check-config --memory-mib -1)
add_test(NAME config_trailing COMMAND rccservice --check-config --memory-mib 4x)
set_tests_properties(config_min config_max PROPERTIES TIMEOUT 10)
set_tests_properties(config_missing config_unknown config_negative config_trailing PROPERTIES WILL_FAIL TRUE TIMEOUT 10)

add_test(NAME job_lifecycle COMMAND rcc_test_runner job_tests)
set_tests_properties(job_lifecycle PROPERTIES TIMEOUT 10)
add_test(NAME job_demo COMMAND rccservice --job-demo)
set_tests_properties(job_demo PROPERTIES TIMEOUT 10)

add_test(NAME runtime_interface COMMAND rcc_test_runner runtime_tests)
set_tests_properties(runtime_interface PROPERTIES TIMEOUT 10)

add_test(NAME scheduler_queue COMMAND rcc_test_runner scheduler_tests)
add_test(NAME scheduler_demo COMMAND rccservice --scheduler-demo)
set_tests_properties(scheduler_queue scheduler_demo PROPERTIES TIMEOUT 10)

add_test(NAME graceful_shutdown COMMAND rcc_test_runner shutdown_tests)
set_tests_properties(graceful_shutdown PROPERTIES TIMEOUT 10)

add_test(NAME diagnostics_metrics COMMAND rcc_test_runner diagnostics_tests)
add_test(NAME status_demo COMMAND rccservice --status-demo)
set_tests_properties(diagnostics_metrics status_demo PROPERTIES TIMEOUT 10)

add_test(NAME phase1_integration COMMAND rcc_test_runner integration_tests)
set_tests_properties(phase1_integration PROPERTIES TIMEOUT 60)

add_test(NAME datamodel_foundation COMMAND rcc_test_runner datamodel_tests)
set_tests_properties(datamodel_foundation PROPERTIES TIMEOUT 10)
add_test(NAME datamodel_demo COMMAND rccservice --datamodel-demo)
set_tests_properties(datamodel_demo PROPERTIES TIMEOUT 10)

add_test(NAME datamodel_hierarchy COMMAND rcc_test_runner hierarchy_tests)
set_tests_properties(datamodel_hierarchy PROPERTIES TIMEOUT 10)

add_test(NAME datamodel_lifetime COMMAND rcc_test_runner lifetime_tests)
set_tests_properties(datamodel_lifetime PROPERTIES TIMEOUT 10)

add_test(NAME datamodel_properties COMMAND rcc_test_runner property_tests)
set_tests_properties(datamodel_properties PROPERTIES TIMEOUT 10)

add_test(NAME datamodel_services COMMAND rcc_test_runner service_tests)
set_tests_properties(datamodel_services PROPERTIES TIMEOUT 10)

add_test(NAME job_world_isolation COMMAND rcc_test_runner job_world_tests)
set_tests_properties(job_world_isolation PROPERTIES TIMEOUT 10)

add_test(NAME phase2_integration COMMAND rcc_test_runner world_integration_tests)
set_tests_properties(phase2_integration PROPERTIES TIMEOUT 60)

add_test(NAME native_binding COMMAND rcc_test_runner binding_tests)
set_tests_properties(native_binding PROPERTIES TIMEOUT 10)

add_test(NAME instance_handles COMMAND rcc_test_runner handle_tests)
set_tests_properties(instance_handles PROPERTIES TIMEOUT 10)

add_test(NAME instance_globals COMMAND rcc_test_runner globals_tests)
set_tests_properties(instance_globals PROPERTIES TIMEOUT 10)

add_test(NAME instance_creation COMMAND rcc_test_runner creation_tests)
set_tests_properties(instance_creation PROPERTIES TIMEOUT 10)

add_test(NAME binding_properties COMMAND rcc_test_runner binding_property_tests)
set_tests_properties(binding_properties PROPERTIES TIMEOUT 10)

add_test(NAME binding_methods COMMAND rcc_test_runner binding_method_tests)
set_tests_properties(binding_methods PROPERTIES TIMEOUT 10)

add_test(NAME spatial_values COMMAND rcc_test_runner value_tests)
set_tests_properties(spatial_values PROPERTIES TIMEOUT 10)

add_test(NAME phase3_integration COMMAND rcc_test_runner bridge_integration_tests)
set_tests_properties(phase3_integration PROPERTIES TIMEOUT 60)

add_test(NAME engine_service_discovery COMMAND rcc_test_runner engine_service_tests)
set_tests_properties(engine_service_discovery PROPERTIES TIMEOUT 10)

add_test(NAME engine_signal_foundation COMMAND rcc_test_runner signal_tests)
set_tests_properties(engine_signal_foundation PROPERTIES TIMEOUT 10)

add_test(NAME script_signal_lifecycle COMMAND rcc_test_runner script_signal_tests)
set_tests_properties(script_signal_lifecycle PROPERTIES TIMEOUT 10)

add_test(NAME native_event_bridge COMMAND rcc_test_runner native_event_tests)
set_tests_properties(native_event_bridge PROPERTIES TIMEOUT 10)

add_test(NAME job_event_delivery COMMAND rcc_test_runner job_event_tests)
set_tests_properties(job_event_delivery PROPERTIES TIMEOUT 10)

add_test(NAME engine_clock COMMAND rcc_test_runner engine_clock_tests)
set_tests_properties(engine_clock PROPERTIES TIMEOUT 10)

add_test(NAME run_service_heartbeat COMMAND rcc_test_runner run_service_tests)
set_tests_properties(run_service_heartbeat PROPERTIES TIMEOUT 10)

add_test(NAME task_queue_foundation COMMAND rcc_test_runner task_queue_tests)
set_tests_properties(task_queue_foundation PROPERTIES TIMEOUT 10)

add_test(NAME clock_task_integration COMMAND rcc_test_runner clock_task_tests)
set_tests_properties(clock_task_integration PROPERTIES TIMEOUT 10)

add_test(NAME coroutine_lifecycle COMMAND rcc_test_runner coroutine_lifecycle_tests)
set_tests_properties(coroutine_lifecycle PROPERTIES TIMEOUT 10)

add_test(NAME coroutine_budget COMMAND rcc_test_runner coroutine_budget_tests)
set_tests_properties(coroutine_budget PROPERTIES TIMEOUT 10)

add_test(NAME host_coroutine_ownership COMMAND rcc_test_runner host_coroutine_tests)
set_tests_properties(host_coroutine_ownership PROPERTIES TIMEOUT 10)

add_test(NAME multi_coroutine_ownership COMMAND rcc_test_runner multi_coroutine_tests)
set_tests_properties(multi_coroutine_ownership PROPERTIES TIMEOUT 10)

add_test(NAME job_coroutine_dispatch COMMAND rcc_test_runner job_coroutine_tests)
set_tests_properties(job_coroutine_dispatch PROPERTIES TIMEOUT 10)

add_test(NAME clock_coroutine_dispatch COMMAND rcc_test_runner clock_coroutine_tests)
set_tests_properties(clock_coroutine_dispatch PROPERTIES TIMEOUT 10)

add_test(NAME script_task_registry COMMAND rcc_test_runner script_task_tests)
set_tests_properties(script_task_registry PROPERTIES TIMEOUT 10)

add_test(NAME task_dispatch COMMAND rcc_test_runner task_dispatch_tests)
set_tests_properties(task_dispatch PROPERTIES TIMEOUT 10)

add_test(NAME player_integration COMMAND rcc_test_runner player_integration_tests)
set_tests_properties(player_integration PROPERTIES TIMEOUT 10)

add_executable(rcc_test_runner server/test_runner.cpp server/job_tests.cpp server/runtime_tests.cpp server/scheduler_tests.cpp server/shutdown_tests.cpp server/diagnostics_tests.cpp server/integration_tests.cpp)
target_link_libraries(rcc_test_runner PRIVATE rcc_runtime)
set_source_files_properties(server/job_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_job_tests")
set_source_files_properties(server/runtime_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_runtime_tests")
set_source_files_properties(server/scheduler_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_scheduler_tests")
set_source_files_properties(server/shutdown_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_shutdown_tests")
set_source_files_properties(server/diagnostics_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_diagnostics_tests")
set_source_files_properties(server/integration_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_integration_tests")

target_sources(rcc_test_runner PRIVATE server/datamodel_tests.cpp server/hierarchy_tests.cpp server/lifetime_tests.cpp server/property_tests.cpp server/service_tests.cpp server/job_world_tests.cpp server/world_integration_tests.cpp server/binding_tests.cpp)
set_source_files_properties(server/datamodel_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_datamodel_tests")
set_source_files_properties(server/hierarchy_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_hierarchy_tests")
set_source_files_properties(server/lifetime_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_lifetime_tests")
set_source_files_properties(server/property_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_property_tests")
set_source_files_properties(server/service_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_service_tests")
set_source_files_properties(server/job_world_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_job_world_tests")
set_source_files_properties(server/world_integration_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_world_integration_tests")
set_source_files_properties(server/binding_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_binding_tests")

target_sources(rcc_test_runner PRIVATE server/handle_tests.cpp server/globals_tests.cpp server/creation_tests.cpp server/binding_property_tests.cpp server/binding_method_tests.cpp server/value_tests.cpp server/bridge_integration_tests.cpp server/engine_service_tests.cpp)
set_source_files_properties(server/handle_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_handle_tests")
set_source_files_properties(server/globals_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_globals_tests")
set_source_files_properties(server/creation_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_creation_tests")
set_source_files_properties(server/binding_property_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_binding_property_tests")
set_source_files_properties(server/binding_method_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_binding_method_tests")
set_source_files_properties(server/value_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_value_tests")
set_source_files_properties(server/bridge_integration_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_bridge_integration_tests")
set_source_files_properties(server/engine_service_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_engine_service_tests")

target_sources(rcc_test_runner PRIVATE server/signal_tests.cpp server/script_signal_tests.cpp server/native_event_tests.cpp server/job_event_tests.cpp server/engine_clock_tests.cpp server/run_service_tests.cpp server/task_queue_tests.cpp server/clock_task_tests.cpp)
set_source_files_properties(server/signal_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_signal_tests")
set_source_files_properties(server/script_signal_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_script_signal_tests")
set_source_files_properties(server/native_event_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_native_event_tests")
set_source_files_properties(server/job_event_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_job_event_tests")
set_source_files_properties(server/engine_clock_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_engine_clock_tests")
set_source_files_properties(server/run_service_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_run_service_tests")
set_source_files_properties(server/task_queue_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_task_queue_tests")
set_source_files_properties(server/clock_task_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_clock_task_tests")

target_sources(rcc_test_runner PRIVATE server/coroutine_lifecycle_tests.cpp server/coroutine_budget_tests.cpp server/host_coroutine_tests.cpp server/multi_coroutine_tests.cpp server/job_coroutine_tests.cpp server/clock_coroutine_tests.cpp server/script_task_tests.cpp server/task_dispatch_tests.cpp server/player_integration_tests.cpp)
set_source_files_properties(server/coroutine_lifecycle_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_coroutine_lifecycle_tests")
set_source_files_properties(server/coroutine_budget_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_coroutine_budget_tests")
set_source_files_properties(server/host_coroutine_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_host_coroutine_tests")
set_source_files_properties(server/multi_coroutine_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_multi_coroutine_tests")
set_source_files_properties(server/job_coroutine_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_job_coroutine_tests")
set_source_files_properties(server/clock_coroutine_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_clock_coroutine_tests")
set_source_files_properties(server/script_task_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_script_task_tests")
set_source_files_properties(server/task_dispatch_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_task_dispatch_tests")
set_source_files_properties(server/player_integration_tests.cpp PROPERTIES COMPILE_DEFINITIONS "main=rcc_player_integration_tests")

# Test-only linker tuning: retain production Release flags unchanged.
if(MSVC)
  target_link_options(rcc_test_runner PRIVATE /INCREMENTAL:NO /OPT:NOREF /OPT:NOICF)
endif()

# Pinned upstream physics dependency; portable CPU baseline.
set(INTERPROCEDURAL_OPTIMIZATION OFF CACHE BOOL "" FORCE)
set(ENABLE_ALL_WARNINGS OFF CACHE BOOL "" FORCE)
set(USE_AVX OFF CACHE BOOL "" FORCE)
set(USE_AVX2 OFF CACHE BOOL "" FORCE)
set(USE_AVX512 OFF CACHE BOOL "" FORCE)
set(USE_F16C OFF CACHE BOOL "" FORCE)
set(USE_FMADD OFF CACHE BOOL "" FORCE)
set(USE_LZCNT OFF CACHE BOOL "" FORCE)
set(USE_TZCNT OFF CACHE BOOL "" FORCE)
set(USE_STATIC_MSVC_RUNTIME_LIBRARY OFF CACHE BOOL "" FORCE)
FetchContent_Declare(jolt GIT_REPOSITORY https://github.com/jrouwe/JoltPhysics.git GIT_TAG ${RCC_JOLT_REVISION} SOURCE_SUBDIR Build)
FetchContent_MakeAvailable(jolt)
add_executable(rcc_physics_probe server/physics_probe.cpp)
target_link_libraries(rcc_physics_probe PRIVATE Jolt)
add_test(NAME physics_dependency COMMAND rcc_physics_probe)
set_tests_properties(physics_dependency PROPERTIES TIMEOUT 30)
install(FILES "${jolt_SOURCE_DIR}/LICENSE" DESTINATION licenses RENAME Jolt-LICENSE.txt)

add_executable(rcc_physics_simulation_tests server/physics_simulation_tests.cpp)
target_link_libraries(rcc_physics_simulation_tests PRIVATE Jolt)
add_test(NAME physics_simulation COMMAND rcc_physics_simulation_tests)
set_tests_properties(physics_simulation PROPERTIES TIMEOUT 30)

add_executable(rcc_world_physics_tests server/world_physics_tests.cpp)
target_link_libraries(rcc_world_physics_tests PRIVATE Jolt rcc_runtime)
add_test(NAME world_physics COMMAND rcc_world_physics_tests)
set_tests_properties(world_physics PROPERTIES TIMEOUT 30)

add_executable(rcc_query_tests server/query_tests.cpp)
target_link_libraries(rcc_query_tests PRIVATE rcc_runtime)
add_test(NAME luau_physics_queries COMMAND rcc_query_tests)
set_tests_properties(luau_physics_queries PROPERTIES TIMEOUT 30)

add_executable(rcc_assembly_tests server/assembly_tests.cpp)
target_link_libraries(rcc_assembly_tests PRIVATE Jolt rcc_runtime)
add_test(NAME luau_assemblies COMMAND rcc_assembly_tests)
set_tests_properties(luau_assemblies PROPERTIES TIMEOUT 30)

function(rcc_physics_case name)
  add_executable(rcc_${name}_tests server/${name}_tests.cpp)
  target_link_libraries(rcc_${name}_tests PRIVATE rcc_runtime ${ARGN})
  add_test(NAME luau_${name} COMMAND rcc_${name}_tests)
  set_tests_properties(luau_${name} PROPERTIES TIMEOUT 30)
endfunction()
rcc_physics_case(frame)
rcc_physics_case(mechanism Jolt)
rcc_physics_case(inertia Jolt)
rcc_physics_case(mover Jolt)
rcc_physics_case(contact Jolt)
