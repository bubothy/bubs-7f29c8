#include <string_view>
#include <iostream>
int rcc_job_tests();
int rcc_runtime_tests();
int rcc_scheduler_tests();
int rcc_shutdown_tests();
int rcc_diagnostics_tests();
int rcc_integration_tests();
int main(int argc, char** argv) {
    if (argc != 2) return 2;
    const std::string_view name = argv[1];
    if (name == "job_tests") return rcc_job_tests();
    if (name == "runtime_tests") return rcc_runtime_tests();
    if (name == "scheduler_tests") return rcc_scheduler_tests();
    if (name == "shutdown_tests") return rcc_shutdown_tests();
    if (name == "diagnostics_tests") return rcc_diagnostics_tests();
    if (name == "integration_tests") return rcc_integration_tests();
    std::cerr << "Unknown test\n";
    return 2;
}
