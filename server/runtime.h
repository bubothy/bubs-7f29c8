#pragma once
#include <cstddef>
#include <cstdint>
#include <optional>
#include <memory>
#include <string_view>
namespace rcc {
class DataModel;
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
// Single-threaded persistent VM for trusted embedded source.
class RuntimeSession {
public:
    explicit RuntimeSession(Config config = {}, DataModel* world = nullptr);
    ~RuntimeSession();
    RuntimeSession(const RuntimeSession&) = delete;
    RuntimeSession& operator=(const RuntimeSession&) = delete;
    ExecutionResult execute(const char* source);
    ExecutionResult emit(double value);
    ExecutionResult emitPlayer(std::uint64_t id,bool removing);
    // One host-owned coroutine per session; explicit resume, no arguments.
    ExecutionResult resumeCoroutine(const char* source = nullptr);
    // IDs 1..UINT64_MAX are host-selected; zero is reserved for the legacy API.
    ExecutionResult resumeCoroutineById(std::uint64_t id, const char* source = nullptr);
    std::optional<std::uint64_t> coroutineGeneration(std::uint64_t id) const;
    bool close();
private:
    struct Impl;
    std::unique_ptr<Impl> impl_;
};
// Trusted embedded source only; not an isolation boundary.
ExecutionResult executeTrusted(const char* source, Config config = {});
}
