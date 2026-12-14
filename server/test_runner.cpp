#include <string_view>
#include <iostream>
int rcc_job_tests();
int rcc_runtime_tests();
int rcc_scheduler_tests();
int rcc_shutdown_tests();
int rcc_diagnostics_tests();
int rcc_integration_tests();
int rcc_datamodel_tests();
int rcc_hierarchy_tests();
int rcc_lifetime_tests();
int rcc_property_tests();
int rcc_service_tests();
int rcc_job_world_tests();
int rcc_world_integration_tests();
int rcc_binding_tests();
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string_view name = argv[1];
    if (name == "job_tests") return rcc_job_tests();
    if (name == "runtime_tests") return rcc_runtime_tests();
    if (name == "scheduler_tests") return rcc_scheduler_tests();
    if (name == "shutdown_tests") return rcc_shutdown_tests();
    if (name == "diagnostics_tests") return rcc_diagnostics_tests();
    if (name == "integration_tests") return rcc_integration_tests();
    if (name == "datamodel_tests") return rcc_datamodel_tests();
    if (name == "hierarchy_tests") return rcc_hierarchy_tests();
    if (name == "lifetime_tests") return rcc_lifetime_tests();
    if (name == "property_tests") return rcc_property_tests();
    if (name == "service_tests") return rcc_service_tests();
    if (name == "job_world_tests") return rcc_job_world_tests();
    if (name == "world_integration_tests") return rcc_world_integration_tests();
    if (name == "binding_tests") return rcc_binding_tests();
    std::cerr << "Unknown test\n";
    return 2;
}
