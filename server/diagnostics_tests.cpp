#include "diagnostics.h"
#include <sstream>
int main() {
    using namespace rcc;
    Diagnostics diag;
    JobManager jobs(2); Scheduler q(jobs,4);
    auto a=jobs.create(), b=jobs.create();
    if (!a || !b || !jobs.start(*a) || !jobs.start(*b)) return 1;
    if (q.enqueue(999,"return 0") || !q.enqueue(*a,"error('test')") ||
        !q.enqueue(*a,"return 1") || !q.enqueue(*b,"return 2") || !q.enqueue(*b,"return 3")) return 2;
    if (!q.dispatch() || !q.dispatch() || !q.dispatch() || q.cancel(*b)!=1) return 3;
    auto j=jobs.stats(); auto s=q.stats();
    if (j.running!=1 || j.failed!=1 || j.executions!=2 || j.errors!=1 || !j.largestObservedVmPeak ||
        s.accepted!=4 || s.rejected!=1 || s.dispatched!=3 || s.skipped!=1 || s.cancelled!=1 || s.pending!=0) return 4;
    if (!q.shutdown()) return 5;
    std::ostringstream out; diag.write(out,jobs,q);
    if (out.str().find("closed=1 created=0 running=0 stopped=1 failed=1")==std::string::npos) return 6;
    return 0;
    return 0;
}
