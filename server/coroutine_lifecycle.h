#pragma once
#include <cstdint>
#include <cstddef>
#include <map>
#include <optional>
#include <limits>
namespace rcc {
// Host-side lifecycle bookkeeping; does not own or resume VM threads.
class CoroutineLifecycle {
public:
    using Id=std::uint64_t;
    enum class State { ready, running, suspended };
    explicit CoroutineLifecycle(std::size_t capacity=128):capacity_(capacity){}
    std::optional<Id> create(){
        if(closed_||states_.size()>=capacity_||next_==std::numeric_limits<Id>::max()) return {};
        auto id=next_; states_.emplace(id,State::ready); ++next_; return id;
    }
    std::optional<State> state(Id id) const {
        auto it=states_.find(id); if(it==states_.end()) return {}; return it->second;
    }
    bool resume(Id id){
        auto it=states_.find(id);
        if(closed_||it==states_.end()||it->second==State::running||running_) return false;
        it->second=State::running; running_=id; return true;
    }
    bool suspend(Id id){
        if(running_!=id) return false;
        states_.at(id)=State::suspended; running_.reset(); return true;
    }
    bool finish(Id id){
        if(running_!=id) return false;
        states_.erase(id); running_.reset(); return true;
    }
    bool cancel(Id id){
        if(running_==id) return false;
        return states_.erase(id)!=0;
    }
    bool close(){
        if(running_) return false;
        states_.clear(); closed_=true; return true;
    }
    std::size_t size() const { return states_.size(); }
private:
    std::size_t capacity_;
    Id next_=1;
    bool closed_=false;
    std::optional<Id> running_;
    std::map<Id,State> states_;
};
}
