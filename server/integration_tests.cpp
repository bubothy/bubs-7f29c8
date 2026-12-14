#include "diagnostics.h"
int main() {
    using namespace rcc;
    JobManager jobs(8);
    Scheduler q(jobs,16);
    for (int cycle=0; cycle<32; ++cycle) {
        JobManager::Id ids[8]{};
        for (auto& id:ids) {
            auto created=jobs.create();
            if (!created || !jobs.start(*created)) return 1;
            id=*created;
            if (!q.enqueue(id,"assert(x == nil); x=40; return x") ||
                !q.enqueue(id,"x+=2; return x")) return 2;
        }
        if (jobs.create() || q.enqueue(ids[0],"return 0")) return 3;
        for (auto id:ids) {
            for (double expected:{40.0,42.0}) {
                auto done=q.dispatch();
                if (!done || done->job!=id || !done->result ||
                    !done->result->accountingOk || done->result->number!=expected) return 4;
            }
        }
        if (!q.enqueue(ids[0],"error('expected')") || !q.enqueue(ids[0],"return 0") ||
            !q.enqueue(ids[1],"return x")) return 5;
        auto bad=q.dispatch(), skipped=q.dispatch(), good=q.dispatch();
        if (!bad || !bad->result || bad->result->category!="runtime_error" ||
            !skipped || skipped->result || !good || !good->result || good->result->number!=42) return 6;
        for (int i=1;i<8;++i) if (!jobs.finish(ids[i],true)) return 7;
        for (auto id:ids) if (!jobs.remove(id)) return 8;
        if (jobs.size()!=0 || q.pending()!=0) return 9;
    }
    auto j=jobs.stats(); auto s=q.stats();
    if (j.executions!=576 || j.errors!=32 || s.accepted!=608 ||
        s.dispatched!=608 || s.skipped!=32 || s.rejected!=32) return 10;
    return q.shutdown() && q.shutdown() ? 0 : 11;
    return 0;
}
