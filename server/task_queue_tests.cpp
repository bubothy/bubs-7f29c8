#include "task_queue.h"
int main(){
    rcc::TaskQueue q(3), other(1);
    auto a=q.schedule(2),b=q.schedule(0),c=q.schedule(1);
    if(!a||!b||!c||q.schedule(1)||q.pending()!=3) return 1;
    if(q.advance()!=std::vector<rcc::TaskQueue::Id>{*b,*c}||q.tick()!=1||other.tick()!=0) return 2;
    auto d=q.schedule(1);
    if(!d||*d<=*c||q.schedule(std::numeric_limits<std::uint64_t>::max())) return 3;
    if(q.advance()!=std::vector<rcc::TaskQueue::Id>{*a,*d}||q.pending()!=0) return 4;
    auto e=q.schedule(3);
    if(!e||!q.cancel(*e)||q.cancel(*e)||!q.advance().empty()) return 5;
    if(!q.schedule(1)) return 6;
    q.close(); q.close();
    if(q.pending()||q.schedule(1)||!q.advance().empty()||q.tick()!=3) return 7;
    rcc::TaskQueue empty(0);
    return empty.schedule(1)?8:0;
    return 0;
}
