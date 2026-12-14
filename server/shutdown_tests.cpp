#include "scheduler.h"
int main() {
    using namespace rcc;
    JobManager jobs(3);
    auto a=jobs.create(), b=jobs.create(), c=jobs.create();
    if (!a || !b || !c || !jobs.start(*a) || !jobs.start(*b)) return 1;
    Scheduler q(jobs, 4);
    if (!q.enqueue(*a,"return 1") || !q.enqueue(*b,"return 2") || !q.enqueue(*a,"return 3")) return 2;
    if (q.cancel(*a)!=2 || q.cancel(*a)!=0 || q.pending()!=1) return 3;
    auto d=q.dispatch();
    if (!d || d->job!=*b || !d->result || d->result->number!=2) return 4;
    if (!q.enqueue(*a,"error('must not execute')") || !q.shutdown()) return 5;
    if (!q.closed() || !jobs.closed() || q.pending()!=0 || q.dispatch() || q.enqueue(*a,"return 1") || jobs.create() || jobs.start(*c)) return 6;
    if (jobs.state(*a)!=JobState::stopped || jobs.state(*b)!=JobState::stopped || jobs.state(*c)!=JobState::stopped) return 7;
    if (!q.shutdown() || !jobs.shutdown() || !jobs.remove(*a) || !jobs.remove(*b) || !jobs.remove(*c) || jobs.size()!=0) return 8;
    return 0;
    return 0;
}
