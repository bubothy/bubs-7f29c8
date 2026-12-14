#include "job_manager.h"
#include <iostream>
int main() {
    using namespace rcc;
    JobManager jobs(2);
    auto a = jobs.create(), b = jobs.create();
    if (!a || !b || a == b || jobs.create() || jobs.size() != 2) return 1;
    if (jobs.state(*a) != JobState::created || jobs.finish(*a, true)) return 2;
    if (!jobs.start(*a) || jobs.start(*a) || jobs.remove(*a)) return 3;
    if (!jobs.finish(*a, true) || jobs.state(*a) != JobState::stopped || jobs.start(*a)) return 4;
    if (!jobs.start(*b) || !jobs.finish(*b, false) || jobs.state(*b) != JobState::failed) return 5;
    if (!jobs.remove(*a) || jobs.remove(*a) || jobs.state(*a)) return 6;
    auto c = jobs.create();
    if (!c || *c <= *b || !jobs.remove(*c) || !jobs.remove(*b) || jobs.size() != 0) return 7;
    JobManager empty(0);
    if (empty.create() || empty.start(1) || empty.finish(1, false) || empty.remove(1)) return 8;
    JobManager persistent(2);
    auto x = persistent.create(), y = persistent.create();
    if (!x || !y || !persistent.start(*x) || !persistent.start(*y)) return 9;
    auto first = persistent.execute(*x, "counter = 40; return counter");
    auto second = persistent.execute(*x, "counter += 2; return counter");
    auto other = persistent.execute(*y, "assert(counter == nil); return 7");
    if (!first || first->number != 40 || !second || second->number != 42 || !other || other->number != 7) return 10;
    auto bad = persistent.execute(*y, "error('test')");
    if (!bad || bad->category != "runtime_error" || persistent.state(*y) != JobState::failed || persistent.execute(*y, "return 1")) return 11;
    if (!persistent.finish(*x, true) || !persistent.remove(*x) || !persistent.remove(*y)) return 12;
    std::cout << "Job lifecycle tests passed\n";
    return 0;
}
