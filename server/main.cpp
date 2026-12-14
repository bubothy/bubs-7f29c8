#include <iostream>
#include "job_manager.h"
#include "scheduler.h"
#include "diagnostics.h"
#include "datamodel.h"
#include <string_view>
#include <cstddef>
#include <chrono>
#include <charconv>
#include <cstdint>

#include "runtime.h"

namespace {
using rcc::Config;
bool parseNumber(std::string_view value, unsigned& out, unsigned low, unsigned high) {
    if (value.empty()) return false;
    unsigned n = 0;
    auto result = std::from_chars(value.data(), value.data() + value.size(), n);
    if (result.ec != std::errc{} || result.ptr != value.data() + value.size() || n < low || n > high) return false;
    out = n;
    return true;
}
bool parseConfig(int argc, char** argv, Config& config) {
    bool memorySeen = false, interruptsSeen = false;
    for (int i = 2; i < argc; i += 2) {
        if (i + 1 >= argc) return false;
        std::string_view key = argv[i];
        unsigned n = 0;
        if (key == "--memory-mib" && !memorySeen && parseNumber(argv[i+1], n, 2, 64)) {
            config.memoryBytes = std::size_t(n) * 1024 * 1024;
            memorySeen = true;
        } else if (key == "--interrupt-budget" && !interruptsSeen && parseNumber(argv[i+1], n, 10, 10000)) {
            config.interrupts = n;
            interruptsSeen = true;
        } else return false;
    }
    return true;
}
bool check(const char* source, std::string_view expectedCategory, double expected = 0, Config config = {}) {
    const auto result = rcc::executeTrusted(source, config);
    const auto now = std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::system_clock::now().time_since_epoch()).count();
    const bool passed = result.accountingOk && result.category == expectedCategory &&
        (result.status != 0 || (result.number && *result.number == expected));
    std::cout << "timestamp_ms=" << now << " level=" << (passed ? "info" : "error")
              << " category=" << result.category << " status=" << result.status
              << " vm_bytes=" << result.vmBytes << " peak_bytes=" << result.peakBytes
              << " interrupt_remaining=" << result.remaining
              << " test_passed=" << (passed ? "true" : "false") << '\n';
    return passed;
}
}
int main(int argc, char** argv) {
    if (argc == 2 && std::string_view(argv[1]) == "--version") {
        std::cout << "RCCService 0.4.14-alpha\n";
        return 0;
    }
    if (argc >= 2 && std::string_view(argv[1]) == "--check-config") {
        Config config;
        if (!parseConfig(argc, argv, config)) {
            std::cerr << "Invalid runtime configuration\n";
            return 2;
        }
        std::cout << "memory_bytes=" << config.memoryBytes << " interrupt_budget=" << config.interrupts << '\n';
        return check("return 42", "ok", 42, config) ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--job-demo") {
        rcc::JobManager jobs(1);
        auto id = jobs.create();
        if (!id || !jobs.start(*id)) return 1;
        const auto result = jobs.execute(*id, "return 42");
        const bool ok = result && result->accountingOk && result->number == 42;
        if (jobs.state(*id) == rcc::JobState::running && !jobs.finish(*id, ok)) return 1;
        if (!jobs.remove(*id)) return 1;
        return ok ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--scheduler-demo") {
        rcc::JobManager jobs(2);
        auto a = jobs.create(), b = jobs.create();
        if (!a || !b || !jobs.start(*a) || !jobs.start(*b)) return 1;
        rcc::Scheduler queue(jobs, 3);
        if (!queue.enqueue(*a, "x=40; return x") || !queue.enqueue(*b, "return 7") ||
            !queue.enqueue(*a, "x+=2; return x")) return 1;
        for (double expected : {40.0, 7.0, 42.0}) {
            auto done = queue.dispatch();
            if (!done || !done->result || !done->result->accountingOk || done->result->number != expected) return 1;
            std::cout << "job_id=" << done->job << " result=" << expected << '\n';
        }
        return queue.shutdown() ? 0 : 1;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--status-demo") {
        rcc::Diagnostics diagnostics;
        rcc::JobManager jobs(1);
        rcc::Scheduler queue(jobs, 2);
        auto id=jobs.create();
        if (!id || !jobs.start(*id) || !queue.enqueue(*id,"return 42")) return 1;
        diagnostics.write(std::cout,jobs,queue);
        auto done=queue.dispatch();
        if (!done || !done->result || !done->result->accountingOk || done->result->number!=42) return 1;
        if (!queue.shutdown()) return 1;
        diagnostics.write(std::cout,jobs,queue);
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--datamodel-demo") {
        using D=rcc::DataModel;
        D world(4);
        auto folder=world.create(D::Kind::folder,"World",world.root());
        if (!folder) return 1;
        auto model=world.create(D::Kind::model,"Building",*folder);
        if (!model) return 1;
        auto part=world.create(D::Kind::part,"Wall",*model);
        if (!part) return 1;
        for (auto id:{world.root(),*folder,*model,*part}) {
            auto node=world.get(id);
            if (!node) return 1;
            std::cout << "id=" << id << " parent=" << node->parent.value_or(0) << " name=" << node->name << '\n';
        }
        return 0;
    }
    if (argc == 2 && std::string_view(argv[1]) == "--self-test") {
        bool ok = true;
        ok &= check("return 6 * 7", "ok", 42);
        ok &= check("local =", "load_error");
        ok &= check("error('test')", "runtime_error");
        ok &= check("assert(io == nil and package == nil and loadfile == nil); return 1", "ok", 1);
        ok &= check("while true do end", "execution_budget");
        ok &= check("return string.rep(\'x\', 8 * 1024 * 1024)", "memory_quota");
        std::cout << (ok ? "Luau smoke tests passed\n" : "Luau smoke tests failed\n");
        return ok ? 0 : 1;
    }
    std::cerr << "Usage: rccservice --version | --job-demo | --scheduler-demo | --status-demo | --datamodel-demo | --self-test | --check-config [--memory-mib N] [--interrupt-budget N]\n";
    return 2;
}
