#include "scheduler.h"
int main() {
    using namespace rcc;
    JobManager jobs(2);
    auto a = jobs.create(), b = jobs.create();
    if (!a || !b || !jobs.start(*a) || !jobs.start(*b)) return 1;
    Scheduler q(jobs, 3);
    if (q.dispatch() || q.enqueue(999, "return 1") || q.enqueue(*a, "") ||
        q.enqueue(*a, std::string(4097, 'x')) || q.enqueue(*a, std::string_view("x\0y", 3))) return 2;
    if (!q.enqueue(*a, "x=40; return x") || !q.enqueue(*b, "return 7") ||
        !q.enqueue(*a, "x+=2; return x") || q.enqueue(*a, "return 0") || q.pending()!=3) return 3;
    auto x=q.dispatch(), y=q.dispatch(), z=q.dispatch();
    if (!x || !y || !z || x->job!=*a || y->job!=*b || z->job!=*a ||
        !x->result || !y->result || !z->result || x->result->number!=40 ||
        y->result->number!=7 || z->result->number!=42 || q.pending()!=0) return 4;
    if (!q.enqueue(*a, "error('test')") || !q.enqueue(*a, "return 1") || !q.enqueue(*b, "return 9")) return 5;
    x=q.dispatch(); y=q.dispatch(); z=q.dispatch();
    if (!x || !x->result || x->result->category!="runtime_error" || !y || y->result ||
        !z || !z->result || z->result->number!=9 || q.dispatch()) return 6;
    if (!jobs.finish(*b,true) || !jobs.remove(*a) || !jobs.remove(*b)) return 7;
    return 0;
    return 0;
}
