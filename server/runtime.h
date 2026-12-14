#pragma once
#include <cstddef>
#include <optional>
#include <string_view>
namespace rcc {
struct Config {
    std::size_t memoryBytes = 4 * 1024 * 1024;
    unsigned interrupts = 100;
};
struct ExecutionResult {
    std::string_view category = "vm_init";
    int status = -1;
    std::optional<double> number;
    std::size_t vmBytes = 0, peakBytes = 0;
    unsigned remaining = 0;
    bool accountingOk = false;
};
// Trusted embedded source only; not an isolation boundary.
ExecutionResult executeTrusted(const char* source, Config config = {});
}
