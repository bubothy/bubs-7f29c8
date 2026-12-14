#pragma once
#include <map>
#include <optional>
#include <vector>
#include <cstdint>
#include <limits>
#include <cstddef>
namespace rcc {
// Per-owner logical tick queue. Payload execution belongs to the runtime.
class TaskQueue {
public:
    using Id=std::uint64_t;
    explicit TaskQueue(std::size_t capacity=128):capacity_(capacity){}
    std::optional<Id> schedule(std::uint64_t delayTicks) {
        if(closed_||entries_.size()>=capacity_||next_==std::numeric_limits<Id>::max()) return {};
        if(delayTicks==0) delayTicks=1;
        if(delayTicks>std::numeric_limits<Id>::max()-tick_) return {};
        const auto id=next_;
        entries_.emplace(id,tick_+delayTicks);
        ++next_;
        return id;
    }
    bool cancel(Id id) { return entries_.erase(id)!=0; }
    std::vector<Id> advance() {
        if(closed_||tick_==std::numeric_limits<Id>::max()) return {};
        std::vector<Id> ready;
        const auto target=tick_+1;
        for(const auto& [id,due]:entries_) if(due<=target) ready.push_back(id);
        tick_=target;
        for(auto id:ready) entries_.erase(id);
        return ready;
    }
    void close() { closed_=true; entries_.clear(); }
    std::size_t pending() const { return entries_.size(); }
    std::uint64_t tick() const { return tick_; }
private:
    std::size_t capacity_;
    Id next_=1,tick_=0;
    bool closed_=false;
    std::map<Id,Id> entries_;
};
}
