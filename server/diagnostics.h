#pragma once
#include "scheduler.h"
#include <chrono>
#include <ostream>
namespace rcc {
class Diagnostics {
public:
    void write(std::ostream& out, const JobManager& jobs, const Scheduler& queue) const {
        auto j=jobs.stats(); auto q=queue.stats();
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-start_).count();
        out << "event=status uptime_ms=" << ms << " closed=" << (jobs.closed()?1:0)
            << " created=" << j.created << " running=" << j.running << " stopped=" << j.stopped
            << " failed=" << j.failed << " executions=" << j.executions << " errors=" << j.errors
            << " largest_vm_peak_bytes=" << j.largestObservedVmPeak
            << " accepted=" << q.accepted << " rejected=" << q.rejected << " dispatched=" << q.dispatched
            << " skipped=" << q.skipped << " cancelled=" << q.cancelled << " pending=" << q.pending << '\n';
    }
private:
    std::chrono::steady_clock::time_point start_=std::chrono::steady_clock::now();
};
}
